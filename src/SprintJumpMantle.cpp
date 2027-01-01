// SprintJumpMantle 2.2.2, local source reconstruction based on v1.3.0.
// Single-player VODKA 1.0.2.1 and VISE 0.8.0. Build using build.cmd or build.sh.
// See README.md for compatibility and build instructions.
#define NOMINMAX
#include <windows.h>
#include <xinput.h>
#include "Gear.h"
#include "../sdk/vise.h"
#include <algorithm>
#include <string>
#include <cmath>
#if !defined(_MSC_VER) && !defined(__clang__)
// MinGW: same compare-exchange as the MSVC intrinsic (destination, exchange, comparand).
static inline char _InterlockedCompareExchange8(volatile char* d,char x,char c){return __sync_val_compare_and_swap(d,c,x);}
#endif
#ifdef _MSC_VER
#include <intrin.h>
#define SJM_RETURN_ADDRESS() _ReturnAddress()
#else
#define SJM_RETURN_ADDRESS() __builtin_return_address(0)
#endif
#include <atomic>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cwchar>
#include <vector>

namespace {

const wchar_t* kModule = L"larp-image-b99f876b74d4a77f.dll";
const uint8_t kHasTagEntry[16] = {0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53, 0x48, 0x83, 0xEC, 0x28};
const uintptr_t RVA_ENTITY_TO_PTR = 0x526E340;   // (const Entity16*) -> entity pointer (as natives use)
const uint8_t kEntToPtr[5] = {0x56, 0x48, 0x83, 0xEC, 0x20};
const uintptr_t RVA_TAGCOMP = 0x4E6EA40;         // (ecs handle) -> tag component (slot 0xC)
const uint8_t kTagComp[6] = {0x89, 0xC8, 0x25, 0x00, 0x00, 0x3E};
const uintptr_t RVA_JUMP_DECISION = 0x5293F0;    // checked only to confirm the build
const uint8_t kJumpDec[6] = {0x41, 0x56, 0x56, 0x57, 0x53, 0x48};
const uintptr_t RVA_COMP33 = 0x4DA6540;          // (ecs handle) -> component slot 0x33 (holds the settings ptr at +0x1080)
const uint8_t kComp33[6] = {0x89, 0xC8, 0x25, 0x00, 0x00, 0x3E};
const uintptr_t RVA_SETTINGS_USE = 0x9F4FD6;     // mov r14, [rax+0x1080]  (confirms the offset)
const uint8_t kSettingsUse[8] = {0x4C, 0x8B, 0xB0, 0x80, 0x10, 0x00, 0x00, 0x89};

// 1.1: default = clear only the movement bits; "Settings = street" in freemove.ini = 1.0 behaviour
bool g_streetMode = false;
// 1.1.1: Weapons = 1 also drops every tower-only rule bit (bits the street record does not have),
// which is where the home tower keeps its no-weapons rule; 0 keeps the game's indoor weapon rules
bool g_weaponsOn = true;
bool g_gearOn = true;
bool wheelChecks=true,waterMode=true,vehicleMode=true,wetGrenades=false;
bool seatLog=false;       // SprintJumpMantle-seat.log, for finding faults
bool binocularScan=true;  // tag and study through binoculars in a seat and in the water
bool holdScopeUp=false;   // hold the gun's scope up to the eye although the game's own camera is used
bool missions=false,weaponSelection=true,controls=true;
float notificationSize=1.0f;
ULONGLONG notificationMs=2000;   // 2.1.1: was 3500 ms
gear::Filter filter;
struct Zone { float x0, y0, z0, x1, y1, z1; char name[64]; };
std::vector<Zone> g_zones;
bool g_everywhere = true, g_notifyOn = true;
std::atomic<bool> g_enabled{true};
int g_toggleKey = VK_F9;   // beta.5: F6 is VODKA's own cursor-lock hotkey

uintptr_t g_base = 0;
wchar_t g_dir[MAX_PATH];
HMODULE g_self;

const vise_host_api_v1* hostApi=nullptr;
vise_handle_t tickId{}, hudId{}, keyId{};
bool live=false, initialized=false;
HANDLE instanceGuard=nullptr;
SRWLOCK hudLock=SRWLOCK_INIT;
char message[192]{};
ULONGLONG expiry=0;
vise_str_view_t view(const char* p){return {p,strlen(p)};}
namespace contexts{void drawMark(const vise_draw_api_v1*);void drawScope(const vise_draw_api_v1*);}
void VISE_CALL render(void*,const vise_draw_api_v1* draw){
    if(!draw)return;
    if(draw->viewport_width>0&&draw->viewport_height>0){contexts::drawScope(draw);contexts::drawMark(draw);}
    char copy[sizeof message]{};
    const ULONGLONG now=GetTickCount64();ULONGLONG until=0;
    AcquireSRWLockShared(&hudLock);
    if(now<expiry){memcpy(copy,message,sizeof copy);until=expiry;}
    ReleaseSRWLockShared(&hudLock);
    if(!*copy || draw->viewport_width<=0 || draw->viewport_height<=0)return;
    // 2.1.2: bottom left, where other mods put their notices. Text is .019 of the screen height,
    // in a box .040 tall. Its bottom edge is at .79, clear of the minimap and of other mods'
    // notices, which end at .90. Drawn here, with no other mod involved.
    const float w=draw->viewport_width,h=draw->viewport_height;
    const bool px=draw->size>=offsetof(vise_draw_api_v1,measure_text_px)+sizeof(draw->measure_text_px)
                    && draw->draw_text_px && draw->measure_text_px;
    if(!px && !draw->draw_text)return;
    const ULONGLONG left=until>now?until-now:0;
    const float fade=left<400?float(left)/400.f:1.f;
    const float size=.019f*h*notificationSize,tall=(.021f+.019f*notificationSize)*h,y=.79f*h-tall;
    float tw=0,th=0;
    if(px)draw->measure_text_px(draw->ctx,view(copy),size,VISE_TEXT_WEIGHT_REGULAR,&tw,&th);
    const float wide=std::max(.30f*w,tw+.022f*w);
    if(draw->draw_rect){
        draw->draw_rect(draw->ctx,.015f*w,y,wide,tall,.055f,.067f,.094f,.91f*fade,0);
        draw->draw_rect(draw->ctx,.015f*w,y,.004f*w,tall,1,.243f,.604f,fade,0);
    }
    if(px)draw->draw_text_px(draw->ctx,.026f*w,y+.009f*h,view(copy),size,VISE_TEXT_WEIGHT_REGULAR,.949f,.949f,.969f,fade,VISE_TEXT_ALIGN_LEFT);
    else draw->draw_text(draw->ctx,.026f*w,y+.009f*h,view(copy),size/16.f,.949f,.949f,.969f,fade,VISE_TEXT_ALIGN_LEFT);
}
// ---- patch registry: original bytes of every site we patch, restored on unload ----------------
struct Patch { uint8_t* at; uint8_t orig[24]; size_t n; };
Patch g_patches[80]; int g_nPatches = 0;
void save_orig(uint8_t* at, size_t n) {
    if (g_nPatches < 80 && n <= 24) { g_patches[g_nPatches].at = at; memcpy(g_patches[g_nPatches].orig, at, n); g_patches[g_nPatches].n = n; ++g_nPatches; }
}
void restore_all_patches() {
    for (int i = g_nPatches - 1; i >= 0; --i) {
        DWORD old; VirtualProtect(g_patches[i].at, g_patches[i].n, PAGE_EXECUTE_READWRITE, &old);
        memcpy(g_patches[i].at, g_patches[i].orig, g_patches[i].n);
        VirtualProtect(g_patches[i].at, g_patches[i].n, old, &old);
        FlushInstructionCache(GetCurrentProcess(), g_patches[i].at, g_patches[i].n);
    }
    g_nPatches = 0;
}
void notify(const char* s,ULONGLONG atLeast=0){
    if(!g_notifyOn)return;
    AcquireSRWLockExclusive(&hudLock);
    snprintf(message,sizeof message,"%s",s);
    expiry=GetTickCount64()+std::max(notificationMs,atLeast);
    ReleaseSRWLockExclusive(&hudLock);
}

template<class... Args>
bool invoke(vise_native_ctx_v1& call,uint64_t hash,unsigned required,Args... args){
    static_assert(sizeof...(args)<=VISE_NATIVE_MAX_ARGS);
    call={};call.size=sizeof call;
    ((call.args[call.arg_count++]=static_cast<uint64_t>(args)),...);
    auto status=hostApi->invoke_native(hostApi->ctx,hash,&call);
    return status==VISE_OK && call.return_count>=required;
}

void write_default_ini(const wchar_t* path){
    if(FILE* f=_wfopen(path,L"w")){
        fputs(R"INI(; SprintJumpMantle.ini - Sprint, Jump, Mantle, Weapons, Gear Everywhere 2.2.2 (VISE)
; Read at game start.
[General]
Enabled = 1
; Ctrl + this key turns the mod on/off (0x78 = F9).
ToggleKey = 0x78
; 1 = everywhere (default). 0 = only inside the [Zones] boxes below.
Everywhere = 1
; 0 = hand control back to the game while a story mission runs (default); 1 = stay active in missions too.
Missions = 0
; On-screen messages at bottom left (1 = on), their size (1.0 = default, 1.5 = half again as big)
; and how long each stays on screen, in seconds.
Notifications = 1
NotificationSize = 1.00
NotificationSeconds = 2.0
; mask = lift only the movement limits (default); street = also copy the street's whole movement settings.
Settings = mask
; 1 = allow weapons where the game forbids them (safehouse rule areas, weapon-selection lock).
Weapons = 1
; 1 = keep the game's 'weapon selection disabled' flag off for the player.
WeaponSelection = 1
; Automatic context support. Requires the corresponding Weapons or Gear option.
Underwater = 1
Vehicles = 1
; Use the original item and weapon wheel while swimming and riding.
WheelChecks = 1
; Try the original grenade event for a submerged player grenade still live after 4 game seconds.
WaterGrenades = 0
; Scopes in a seat: 0 = only the game's own scope view (default); 1 = also hold the gun up to the camera.
HoldScopeUp = 0
; Tag and study people and vehicles through binoculars while riding or swimming (1 = on).
BinocularScan = 1
; 1 = write what happens in seats and under the parachute to SprintJumpMantle-seat.log, for bug reports.
SeatLog = 0
; 1 = lift gear restrictions (Show/Hide parachute and armor, wearables) wherever the game sets them.
Gear = 1
; Restriction keys to hold back (hex). DE5B19A5 = gear (mask 0x2000), FF04A867 = wearables.
BlockKeys = DE5B19A5 FF04A867
; 1 = switch the sprint and jump controls back on when a script turns them off.
Controls = 1

; Zones (used only with Everywhere = 0): Zone<N> = minX minY minZ maxX maxY maxZ ; name
[Zones]
Zone1 = -55 -1015 -5 60 -880 300 ; Pegassi Tower (home)
Zone2 = 20 -1100 -5 100 -1025 300 ; Pegassi Tower (south)
)INI",f);
        fclose(f);
    }
}

// Migrate a copy, then replace the old INI only after all writes succeed.
// Custom zone boxes and unrelated keys are retained. Never overwrite a prior backup.
void migrate(const wchar_t* path){
    if(GetFileAttributesW(path)==INVALID_FILE_ATTRIBUTES)return;
    wchar_t val[128]{};
    auto has=[&](const wchar_t* key){
        return GetPrivateProfileStringW(L"General",key,L"",val,128,path)>0;
    };
    if(has(L"Missions") || has(L"BlockKeys") || has(L"NotificationSize"))return;
    if(!has(L"Everywhere")&&!has(L"WheelKey"))return;
    auto root=std::wstring(g_dir);
    if(!root.empty()&&root.back()==L'\\')root.pop_back();
    if(!_wcsicmp(root.substr(root.find_last_of(L'\\')+1).c_str(),L"plugins"))
        root=root.substr(0,root.find_last_of(L'\\'));
    auto backup=root+L"\\SprintJumpMantle.ini.v130-before-200";
    if(!CopyFileW(path,backup.c_str(),TRUE)){
        if(GetLastError()!=ERROR_FILE_EXISTS || !CopyFileW(path,(std::wstring(path)+L".before-200").c_str(),TRUE)){
            return;
        }
    }
    auto tmp=std::wstring(path)+L".migrating";
    if(!CopyFileW(path,tmp.c_str(),TRUE)){return;}
    const wchar_t* settings[][2]={{L"Everywhere",L"1"},{L"Missions",L"0"},{L"NotificationSize",L"1.00"},
        {L"WeaponSelection",L"1"},{L"Controls",L"1"},{L"BlockKeys",L"DE5B19A5 FF04A867"}};
    for(auto& item:settings){
        if(wcscmp(item[0],L"Everywhere")&&has(item[0]))continue;
        if(!WritePrivateProfileStringW(L"General",item[0],item[1],tmp.c_str())){
            return;
        }
    }
    MoveFileExW(tmp.c_str(),path,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH);
}

void load_config() {
    wchar_t path[MAX_PATH];
    swprintf(path, MAX_PATH, L"%lsSprintJumpMantle.ini", g_dir);
    if (GetFileAttributesW(path) == INVALID_FILE_ATTRIBUTES) {   // 1.1.3: keep the settings of an older freemove.ini
        wchar_t old[MAX_PATH]; swprintf(old, MAX_PATH, L"%lsfreemove.ini", g_dir);
        if (GetFileAttributesW(old) != INVALID_FILE_ATTRIBUTES) CopyFileW(old, path, TRUE);
    }
    migrate(path);
    if(GetFileAttributesW(path)==INVALID_FILE_ATTRIBUTES)write_default_ini(path);
    FILE* f = _wfopen(path, L"r");
    if (!f) return;
    char line[512], sect[64] = "";
    while (fgets(line, sizeof line, f)) {
        char* p = line; while (*p == ' ' || *p == '\t') ++p;
        if (*p == ';' || *p == '#' || *p == '\n' || *p == '\r' || !*p) continue;
        if (*p == '[') { sscanf(p, "[%63[^]]", sect); continue; }
        char key[64], val[400];
        if (sscanf(p, "%63[^= \t] = %399[^\r\n]", key, val) != 2) continue;
        if (!_stricmp(sect, "General")) {
            if (!_stricmp(key, "Enabled")) g_enabled = strtol(val, nullptr, 0) != 0;
            else if (!_stricmp(key, "ToggleKey")) g_toggleKey = (int)strtol(val, nullptr, 0);
            else if (!_stricmp(key, "Everywhere")) g_everywhere = strtol(val, nullptr, 0) != 0;
            else if (!_stricmp(key, "Notifications")) g_notifyOn = strtol(val, nullptr, 0) != 0;
            else if (!_stricmp(key, "Settings")) g_streetMode = (_strnicmp(val, "street", 6) == 0);
            else if (!_stricmp(key, "Underwater")) waterMode=strtol(val,nullptr,0)!=0;
            else if (!_stricmp(key, "WheelChecks")) wheelChecks=strtol(val,nullptr,0)!=0;
            else if (!_stricmp(key, "Vehicles")) vehicleMode=strtol(val,nullptr,0)!=0;
            else if (!_stricmp(key, "WaterGrenades")) wetGrenades=strtol(val,nullptr,0)!=0;
            else if (!_stricmp(key, "SeatLog")) seatLog=strtol(val,nullptr,0)!=0;
            else if (!_stricmp(key, "BinocularScan")) binocularScan=strtol(val,nullptr,0)!=0;
            else if (!_stricmp(key, "HoldScopeUp")) holdScopeUp=strtol(val,nullptr,0)!=0;
            else if (!_stricmp(key, "Gear")) g_gearOn = strtol(val, nullptr, 0) != 0;
            else if (!_stricmp(key,"Controls")) controls=strtol(val,nullptr,0)!=0;
            else if (!_stricmp(key,"Missions")) missions=strtol(val,nullptr,0)!=0;
            else if (!_stricmp(key,"WeaponSelection")) weaponSelection=strtol(val,nullptr,0)!=0;
            else if (!_stricmp(key,"NotificationSeconds")){
                float v=strtof(val,nullptr);
                if(std::isfinite(v)&&v>0)notificationMs=ULONGLONG(std::clamp(v,0.5f,10.f)*1000.f);
            }
            else if (!_stricmp(key,"NotificationSize")){
                float v=strtof(val,nullptr);
                if(std::isfinite(v)&&v>0)notificationSize=std::clamp(v,0.25f,4.f);
            }else if(!_stricmp(key,"BlockKeys")){
                filter.nkeys=0;
                char* token=val;
                while(filter.nkeys<32){
                    token+=strspn(token," ,\t");
                    char* end=nullptr;
                    auto v=strtoull(token,&end,16);
                    if(end==token||!v||v>UINT32_MAX)break;
                    filter.keys[filter.nkeys++]=uint32_t(v);
                    token=end;
                }
            }
            else if (!_stricmp(key, "Weapons")) g_weaponsOn = strtol(val, nullptr, 0) != 0;
        } else if (!_stricmp(sect, "Zones")) {
            Zone z{}; char* semi = strchr(val, ';');
            if (semi) { *semi = 0; const char* nm = semi + 1; while (*nm == ' ') ++nm; snprintf(z.name, sizeof z.name, "%s", nm); }
            else snprintf(z.name, sizeof z.name, "%s", key);
            float a[6];
            if (sscanf(val, "%f %f %f %f %f %f", &a[0], &a[1], &a[2], &a[3], &a[4], &a[5]) == 6) {
                z.x0 = a[0] < a[3] ? a[0] : a[3]; z.x1 = a[0] < a[3] ? a[3] : a[0];
                z.y0 = a[1] < a[4] ? a[1] : a[4]; z.y1 = a[1] < a[4] ? a[4] : a[1];
                z.z0 = a[2] < a[5] ? a[2] : a[5]; z.z1 = a[2] < a[5] ? a[5] : a[2];
                g_zones.push_back(z);
            }
        }
    }
    fclose(f);
}

// ---- script --------------------------------------------------------------------------------
const uint64_t N_PLAYER_PED_ID = 0x6471F11FF69D8A77ull;
const uint64_t N_GET_ENTITY_COORDS = 0x6C660BB25792A0F9ull;
std::atomic<bool> g_ready{false};

std::atomic<uintptr_t> g_playerPed{0};
std::atomic<uint32_t> g_playerHandle{0x00460001u};
bool player(float pos[3], uintptr_t* set, gear::Entity* current=nullptr) {
    *set=0;
    if(current)*current={};
    vise_native_ctx_v1 call{};
    if(!invoke(call,N_PLAYER_PED_ID,2)) return false;
    uint64_t ent[2]={call.returns[0],call.returns[1]};
    if(!ent[0]&&!ent[1])return false;
    if(!invoke(call,N_GET_ENTITY_COORDS,2,ent[0],ent[1],0))return false;
    memcpy(pos,call.returns,3*sizeof(float));
    for(int i=0;i<3;++i)if(!std::isfinite(pos[i]))return false;
    if(current)*current={ent[0],ent[1]};
    if (g_ready) {
        using E2P = uintptr_t (*)(const uint64_t*);
        using TC = uintptr_t (*)(uint32_t);
        uintptr_t ped = ((E2P)(g_base + RVA_ENTITY_TO_PTR))(ent);
        if(!ped)return false;
        {
            uint32_t h = *(const uint32_t*)(ped + 0x9C);
            g_playerHandle = h; g_playerPed = ped;
            uintptr_t c33 = ((TC)(g_base + RVA_COMP33))(h);
            if (c33) *set = *(const uintptr_t*)(c33 + 0x1080);   // movement-settings record
        }
    }
    return true;
}

const Zone* zone_at(const float p[3]) {
    for (auto& z : g_zones)
        if (p[0] >= z.x0 && p[0] <= z.x1 && p[1] >= z.y0 && p[1] <= z.y1 && p[2] >= z.z0 && p[2] <= z.z1) return &z;
    return nullptr;
}

volatile LONG g_togglePressed = 0;
void VISE_CALL on_key(void*,uint32_t key,int32_t down,uint32_t mods){
    if(!down || (mods&VISE_KEY_MOD_REPEAT) || key!=unsigned(g_toggleKey)) return;
    if(!(mods&VISE_KEY_MOD_CTRL) || (mods&VISE_KEY_MOD_ALT))return;
    if(!(mods&VISE_KEY_MOD_SHIFT))InterlockedExchange(&g_togglePressed,1);
}

struct Settings { uint32_t id, flags, flags2; };
// ---- volume filter --------------------------------------------------------------------------
std::atomic<uintptr_t> g_playerRec{0};
const int kVol = 64;
std::atomic<uintptr_t> g_outVols[kVol];
bool vol_known(uintptr_t v) { for (int i = 0; i < kVol; ++i) if (g_outVols[i].load(std::memory_order_relaxed) == v) return true; return false; }
void vol_learn(uintptr_t v) {
    if (vol_known(v)) return;
    for (int i = 0; i < kVol; ++i) { uintptr_t z = 0; if (g_outVols[i].compare_exchange_strong(z, v)) return; }
}
const uintptr_t RVA_VOLCB = 0x40F3260;
const uint8_t kVolCb[15] = {0x56, 0x57, 0x48, 0x83, 0xEC, 0x28, 0x48, 0x89, 0xCE, 0x8B, 0x4A, 0x14, 0x48, 0x89, 0xD7};
using VolFn = uint64_t (*)(void*, void*);
VolFn g_volTramp = nullptr;
extern std::atomic<bool> g_active;
uint64_t vol_hook(void* ctx, void* vol) {
    uintptr_t recField = *(const uintptr_t*)((uintptr_t)ctx + 0x10);   // = record + 0x18
    uintptr_t prec = g_playerRec.load(std::memory_order_relaxed);
    if (prec && recField == prec + 0x18) {
        if (!g_active.load(std::memory_order_relaxed)) vol_learn((uintptr_t)vol);
        else if (!vol_known((uintptr_t)vol)) {
            return 0;                                                   // skip this volume
        }
    }
    return g_volTramp(ctx, vol);
}
bool install_vol_hook() {
    uint8_t* target = (uint8_t*)(g_base + RVA_VOLCB);
    if (memcmp(target, kVolCb, 15) != 0) { return false; }
    uint8_t* t = (uint8_t*)VirtualAlloc(nullptr, 64, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    memcpy(t, target, 15);
    t[15] = 0xFF; t[16] = 0x25; *(uint32_t*)(t + 17) = 0; *(uint64_t*)(t + 21) = (uint64_t)(target + 15);
    FlushInstructionCache(GetCurrentProcess(), t, 64);
    g_volTramp = (VolFn)t;
    uint8_t jmp[15]; memset(jmp, 0x90, 15); jmp[0] = 0xFF; jmp[1] = 0x25; *(uint32_t*)(jmp + 2) = 0; *(uint64_t*)(jmp + 6) = (uint64_t)&vol_hook;
    DWORD old; VirtualProtect(target, 15, PAGE_EXECUTE_READWRITE, &old);
    save_orig(target, 15);
    memcpy(target, jmp, 15); VirtualProtect(target, 15, old, &old);
    FlushInstructionCache(GetCurrentProcess(), target, 15);

    return true;
}
uint32_t g_streetId = 0x10EE4E63, g_streetFlags = 0x03800000, g_streetFlags2 = 0x00000009;
const uint32_t kMoveMaskBase[3] = {0x00000000, 0x0021186E, 0x00200080};   // sprint / walk-cap / jump bits
const uintptr_t RVA_ENGINE_SPRINT_MASK = 0x99AA0D4;                        // engine's own 96-bit sprint mask
const uint32_t kMotionCapMask = 0x00010CE0;                                // mirrored into comp44 +0x16C
void move_mask(uint32_t m[3]) {
    const uint32_t* e = (const uint32_t*)(g_base + RVA_ENGINE_SPRINT_MASK);
    for (int i = 0; i < 3; ++i) m[i] = kMoveMaskBase[i] | (e[i] == 0xFFFFFFFFu ? 0 : e[i]);
}
// Ctrl+F9 restoration. Keep the game's current values before overriding them.
// A fresh volume rebuild supersedes the previous snapshot. Repeated apply
// calls must not replace a snapshot with the mod's own values.
extern std::atomic<bool> g_active;
struct SavedWord {
    uint32_t original=0, applied=0;
    void write(volatile uint32_t& word,uint32_t value,bool fresh=false) {
        const uint32_t old=word;
        if(fresh || old!=applied) original=old;
        applied=value;
        if(old!=value) word=value;
    }
    bool undo(volatile uint32_t& word) const {
        if(original==applied || word!=applied) return false;
        word=original;return true;
    }
};
constexpr unsigned ruleOffsets[]={0x18,0x1c,0x20,0x48,0x4c,0x50,0x54};
struct Undo {
    uint32_t handle=0;
    uintptr_t record=0,motion=0,capOwner=0,tuningOwner=0,gameTune=0,modTune=0;
    uint32_t tuneId=0, capValue=0;
    uint8_t capEnabled=0;
    SavedWord rules[7]{},flags{};
};
Undo pending;
SRWLOCK undoLock=SRWLOCK_INIT;
struct UndoGuard {
    UndoGuard(){AcquireSRWLockExclusive(&undoLock);}
    ~UndoGuard(){ReleaseSRWLockExclusive(&undoLock);}
};
bool tracking(){
    return g_active.load() && pending.handle==g_playerHandle.load();
}
void fix_record(uintptr_t rec,bool rebuilt=false) {
    UndoGuard lock;
    if(!tracking())return;
    const bool fresh=rebuilt || pending.record!=rec;
    pending.record=rec;
    uint32_t m[3]{};if(!g_streetMode)move_mask(m);
    const uint32_t street[3]={g_streetId,g_streetFlags,g_streetFlags2};
    for(int i=0;i<(g_streetMode?7:3);++i) {
        auto& word=*(volatile uint32_t*)(rec+ruleOffsets[i]);
        uint32_t next=0;
        if(i<3){
            next=g_streetMode?street[i]:(word & ~m[i]);
            if(g_weaponsOn)next&=street[i];
        }
        pending.rules[i].write(word,next,fresh);
    }
}
std::atomic<uint32_t> g_outId{0}, g_outFlags{0}, g_outFlags2{0};
std::atomic<bool> g_haveOut{false};
std::atomic<bool> g_active{false};
const uintptr_t RVA_APPLY = 0x9F4F90;
const uint8_t kApply[14] = {0x41, 0x57, 0x41, 0x56, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53, 0x48, 0x83, 0xEC, 0x20};
using ApplyFn = uint64_t (*)(void*);
ApplyFn g_applyTramp = nullptr;
struct IntentBits {
    uintptr_t owner=0;
    uint8_t added=0;
    void allow(uintptr_t who, volatile uint8_t& value) {
        if(owner!=who){owner=who;added=0;}
        added|=uint8_t(~value & 3);
        if(added) value|=3;
    }
    bool restore(uintptr_t who,volatile uint8_t& value) {
        bool changed=who==owner && (value&added);
        if(changed)value&=uint8_t(~added);
        owner=0;added=0;return changed;
    }
};
IntentBits forced;
using ITFn = uint64_t (*)(uint32_t, uint32_t);
ITFn g_itTramp = nullptr;
uint64_t apply_hook(void* intent) {
    {
        uintptr_t ped = *(const uintptr_t*)((uintptr_t)intent + 0x450);
        if (ped && *(const uint32_t*)(ped + 0x9C) == g_playerHandle.load(std::memory_order_relaxed)) {
            volatile uint8_t* b441 = (volatile uint8_t*)((uintptr_t)intent + 0x441);
            // only inside an interior: elsewhere title+0x9F4E30 clears them again every frame
            // (and signals "left interior mode" each time), which kept sprint from starting
            bool inInterior = false;
            if (g_itTramp && ((~*(const uint32_t*)(ped + 0xA4)) & 0x7FFE)) {
                uint32_t loc = *(const uint32_t*)(ped + 0xA0);
                inInterior = (g_itTramp(loc, loc >> 16) & 0xFF) != 0;
            }
            UndoGuard lock;
            if(tracking() && inInterior){
                forced.allow((uintptr_t)intent,*b441);
            }else if(forced.owner)forced.restore((uintptr_t)intent,*b441);
        }
    }
    if (g_active.load(std::memory_order_relaxed)) {
        uintptr_t ped = *(const uintptr_t*)((uintptr_t)intent + 0x450);
        if (ped && *(const uint32_t*)(ped + 0x9C) == g_playerHandle.load(std::memory_order_relaxed)) {
            using TC = uintptr_t (*)(uint32_t);
            uintptr_t c33 = ((TC)(g_base + RVA_COMP33))(g_playerHandle.load(std::memory_order_relaxed));
            uintptr_t rec = c33 ? *(const uintptr_t*)(c33 + 0x1080) : 0;
            if (rec) { fix_record(rec);  }
        }
    }
    uint64_t r = g_applyTramp(intent);
    if (g_active.load(std::memory_order_relaxed) && !g_streetMode) {
        // 0x9F4F90 mirrors the record into the motion flags at comp44 +0x16C (intent = comp44 + 0x1730)
        uintptr_t ped = *(const uintptr_t*)((uintptr_t)intent + 0x450);
        if (ped && *(const uint32_t*)(ped + 0x9C) == g_playerHandle.load(std::memory_order_relaxed)) {
            volatile uint32_t* f = (volatile uint32_t*)((uintptr_t)intent - 0x1730 + 0x16C);
            UndoGuard lock;
            if(tracking()){
                const uintptr_t motion=(uintptr_t)intent-0x1730;
                pending.flags.write(*f,*f & ~kMotionCapMask,pending.motion!=motion);
                pending.motion=motion;
            }
        }
    }
    return r;
}
bool install_apply_hook() {
    uint8_t* target = (uint8_t*)(g_base + RVA_APPLY);
    if (memcmp(target, kApply, 14) != 0) { return false; }
    uint8_t* t = (uint8_t*)VirtualAlloc(nullptr, 64, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    memcpy(t, target, 14);
    t[14] = 0xFF; t[15] = 0x25; *(uint32_t*)(t + 16) = 0; *(uint64_t*)(t + 20) = (uint64_t)(target + 14);
    FlushInstructionCache(GetCurrentProcess(), t, 64);
    g_applyTramp = (ApplyFn)t;
    uint8_t jmp[14]; jmp[0] = 0xFF; jmp[1] = 0x25; *(uint32_t*)(jmp + 2) = 0; *(uint64_t*)(jmp + 6) = (uint64_t)&apply_hook;
    DWORD old; VirtualProtect(target, 14, PAGE_EXECUTE_READWRITE, &old);
    save_orig(target, 14);
    memcpy(target, jmp, 14); VirtualProtect(target, 14, old, &old);
    FlushInstructionCache(GetCurrentProcess(), target, 14);

    return true;
}
#include "JumpMark.inl"
#include "ClubClimb.inl"
// ---- rebuild hook ---------------------------------------------------------------------------
extern "C" void rebuild_fix(uintptr_t rec) {
    if (rec && rec == g_playerRec.load(std::memory_order_relaxed) && g_active.load(std::memory_order_relaxed)) {
        fix_record(rec,true);
    }
}
const uintptr_t RVA_REBUILD = 0x40F2FD7;
const uint8_t kRebuild[16] = {0x8B, 0x4C, 0x24, 0x38, 0x48, 0x8B, 0x44, 0x24, 0x30, 0x49, 0x33, 0x07, 0x41, 0x33, 0x4F, 0x08};
bool install_rebuild_hook() {
    uint8_t* target = (uint8_t*)(g_base + RVA_REBUILD);
    if (memcmp(target, kRebuild, 16) != 0) { return false; }
    uint8_t* t = (uint8_t*)VirtualAlloc(nullptr, 128, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    int n = 0;
    auto put = [&](std::initializer_list<uint8_t> b) { for (uint8_t x : b) t[n++] = x; };
    put({0x50, 0x51, 0x52, 0x41, 0x50, 0x41, 0x51, 0x41, 0x52, 0x41, 0x53});   // save volatiles
    put({0x48, 0x83, 0xEC, 0x28});                                             // sub rsp,28h (keeps 16-byte alignment)
    put({0x49, 0x8D, 0x4F, 0xE8});                                             // lea rcx,[r15-18h] = record
    put({0x48, 0xB8}); *(uint64_t*)(t + n) = (uint64_t)&rebuild_fix; n += 8;   // mov rax, rebuild_fix
    put({0xFF, 0xD0});                                                         // call rax
    put({0x48, 0x83, 0xC4, 0x28});                                             // add rsp,28h
    put({0x41, 0x5B, 0x41, 0x5A, 0x41, 0x59, 0x41, 0x58, 0x5A, 0x59, 0x58});   // restore
    memcpy(t + n, target, 16); n += 16;                                        // displaced compare setup
    put({0xFF, 0x25, 0, 0, 0, 0}); *(uint64_t*)(t + n) = (uint64_t)(target + 16); n += 8;
    FlushInstructionCache(GetCurrentProcess(), t, 128);
    uint8_t jmp[16]; memset(jmp, 0x90, 16); jmp[0] = 0xFF; jmp[1] = 0x25; *(uint32_t*)(jmp + 2) = 0; *(uint64_t*)(jmp + 6) = (uint64_t)t;
    DWORD old; VirtualProtect(target, 16, PAGE_EXECUTE_READWRITE, &old);
    save_orig(target, 16);
    memcpy(target, jmp, 16); VirtualProtect(target, 16, old, &old);
    FlushInstructionCache(GetCurrentProcess(), target, 16);

    return true;
}
// ---- movement profile hook ------------------------------------------------------------------
const uintptr_t RVA_PROFILE = 0x575910;
const uint8_t kProfile[17] = {0x56, 0x57, 0x48, 0x83, 0xEC, 0x28, 0x48, 0x8D, 0x7C, 0x24, 0x24, 0x48, 0x89, 0xCE, 0x48, 0x89, 0xF9};
using ProfFn = uintptr_t (*)(void*, uint32_t);
ProfFn g_profTramp = nullptr;
uintptr_t default_profile(void* obj) {
    // same as the game's fallback at title+0x5759C9
    uint8_t idx = *(const uint8_t*)(g_base + 0x8010BC9);
    uintptr_t tbl = *(const uintptr_t*)((uintptr_t)obj + 0x158);
    if (!tbl) return 0;
    uint16_t w = *(const uint16_t*)(tbl + idx * 2);
    if (w == 0xFFFF) return 0;
    uintptr_t arr = *(const uintptr_t*)(g_base + 0x8010BB0);
    return arr ? *(const uintptr_t*)(arr + (uintptr_t)w * 8) : 0;
}
uintptr_t prof_hook(void* obj, uint32_t h) {
    uintptr_t r = g_profTramp(obj, h);
    if (h == g_playerHandle.load(std::memory_order_relaxed) && g_active.load(std::memory_order_relaxed)) {
        uintptr_t d = default_profile(obj);
        if (d) {
            return d;
        }
    }
    return r;
}
bool install_profile_hook() {
    uint8_t* target = (uint8_t*)(g_base + RVA_PROFILE);
    if (memcmp(target, kProfile, 17) != 0) { return false; }
    uint8_t* t = (uint8_t*)VirtualAlloc(nullptr, 64, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    memcpy(t, target, 17);
    t[17] = 0xFF; t[18] = 0x25; *(uint32_t*)(t + 19) = 0; *(uint64_t*)(t + 23) = (uint64_t)(target + 17);
    FlushInstructionCache(GetCurrentProcess(), t, 64);
    g_profTramp = (ProfFn)t;
    uint8_t jmp[17]; memset(jmp, 0x90, 17); jmp[0] = 0xFF; jmp[1] = 0x25; *(uint32_t*)(jmp + 2) = 0; *(uint64_t*)(jmp + 6) = (uint64_t)&prof_hook;
    DWORD old; VirtualProtect(target, 17, PAGE_EXECUTE_READWRITE, &old);
    save_orig(target, 17);
    memcpy(target, jmp, 17); VirtualProtect(target, 17, old, &old);
    FlushInstructionCache(GetCurrentProcess(), target, 17);

    return true;
}
// ---- metadata filter --------------------------------------------------------------------------
struct MetaFix { uint32_t key; bool present; uint32_t street; };
MetaFix g_meta[] = {
    {0xEACEA4DEu, true, 0xE4DF46D5u},   // movement profile
    {0xED508E35u, true, 0x4298D405u},
    {0x15D8971Au, true, 0x2F7405B4u},
    {0xC303D231u, false, 0},
    {0x79DE6FE2u, false, 0},
    {0xD8B85B92u, false, 0},
    {0xB0206D3Du, false, 0},
};
std::atomic<uintptr_t> g_metaStore{0};
using MetaFn = uint64_t (*)(void*, uint32_t, void*);
MetaFn g_metaTramp = nullptr;
uint64_t meta_hook(void* store, uint32_t key, void* out) {
    if ((uintptr_t)store == g_metaStore.load(std::memory_order_relaxed) && g_active.load(std::memory_order_relaxed)) {
        for (auto& m : g_meta) if (m.key == key) {
            if (!m.present) return 0;
            if (out) *(uint32_t*)out = m.street;
            return 1;
        }
    }
    return g_metaTramp(store, key, out);
}
const uint8_t kMeta[16] = {0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53, 0x48, 0x83, 0xEC, 0x38};
bool install_meta_hook() {
    uint8_t* target = (uint8_t*)(g_base + 0x140130);
    if (memcmp(target, kMeta, 16) != 0) { return false; }
    uint8_t* t = (uint8_t*)VirtualAlloc(nullptr, 64, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    memcpy(t, target, 16); t[16] = 0xFF; t[17] = 0x25; *(uint32_t*)(t + 18) = 0; *(uint64_t*)(t + 22) = (uint64_t)(target + 16);
    FlushInstructionCache(GetCurrentProcess(), t, 64); g_metaTramp = (MetaFn)t;
    uint8_t jmp[16]; memset(jmp, 0x90, 16); jmp[0] = 0xFF; jmp[1] = 0x25; *(uint32_t*)(jmp + 2) = 0; *(uint64_t*)(jmp + 6) = (uint64_t)&meta_hook;
    DWORD old; VirtualProtect(target, 16, PAGE_EXECUTE_READWRITE, &old); save_orig(target, 16); memcpy(target, jmp, 16); VirtualProtect(target, 16, old, &old);
    FlushInstructionCache(GetCurrentProcess(), target, 16);

    return true;
}
uintptr_t player_comp(int slot) {
    uintptr_t tbl = *(volatile uintptr_t*)(g_base + 0xABBEED8), P = *(volatile uintptr_t*)(g_base + 0xABBEEE8);
    uint32_t stride = *(volatile uint32_t*)(g_base + 0xABBEECC);
    if (!tbl || !P || !stride) return 0;
    uint32_t ei = g_playerHandle.load() & 0x1FFFF;
    uint16_t idx = *(volatile uint16_t*)(tbl + 2 * (stride * ei + slot));
    if (idx == 0xFFFF) return 0;
    uintptr_t b = *(volatile uintptr_t*)(P + slot * 0x10), sz = *(volatile uintptr_t*)(P + slot * 0x10 + 8);
    return (b && sz) ? b + idx * sz : 0;
}
// ---- interior gates ---------------------------------------------------------------------------
// each: "test al,al (84 C0); jne rel8" after a call to the interior test title+0x4D9D7A0
struct Gate { uintptr_t rva; uint8_t jne[2]; const char* what; bool ok; };
Gate g_gates[] = {
    {0x40DFA60, {0x75, 0x30}, "intention may-sprint (0x40DF9E0)", false},
    {0xBC2096,  {0x75, 0x3E}, "ped may-sprint (0xBC2050)", false},
};
bool g_sprintPatched = false;
void check_gates() {
    for (auto& g : g_gates) {
        g.ok = memcmp((void*)(g_base + g.rva - 2), "\x84\xC0", 2) == 0 && memcmp((void*)(g_base + g.rva), g.jne, 2) == 0;

    }
}
void set_sprint_patch(bool on) {
    if (on == g_sprintPatched) return;
    // Release in reverse order to keep the saved patch list balanced.
    const int total=int(sizeof(g_gates)/sizeof(g_gates[0]));
    for(int i=0;i<total;++i){
        auto& g=g_gates[on?i:total-1-i];
        if (!g.ok) continue;
        uint8_t* p = (uint8_t*)(g_base + g.rva);
        DWORD old; VirtualProtect(p, 2, PAGE_EXECUTE_READWRITE, &old);
        if (on) { save_orig(p, 2); *(volatile uint16_t*)p = 0x9090; } else { memcpy(p, g.jne, 2); if (g_nPatches && g_patches[g_nPatches - 1].at == p) --g_nPatches; }
        VirtualProtect(p, 2, old, &old); FlushInstructionCache(GetCurrentProcess(), p, 2);
    }
    g_sprintPatched = on;

}
// ---- interior-test bypass ---------------------------------------------------------------
const int kBy = 256;
uint64_t g_byList[kBy]; std::atomic<int> g_byN{0};
uint64_t it_hook(uint32_t loc, uint32_t hi) {
    uint64_t r = g_itTramp(loc, hi);
    if ((r & 0xFF) && g_active.load(std::memory_order_relaxed)) {
        uintptr_t ped = g_playerPed.load(std::memory_order_relaxed);
        if (ped && loc == *(const uint32_t*)(ped + 0xA0)) {
            uint64_t ca = (uint64_t)SJM_RETURN_ADDRESS() - g_base;
            int n = g_byN.load(std::memory_order_acquire);
            for (int i = 0; i < n; ++i) if (g_byList[i] == ca) { return 0; }
        }
    }
    return r;
}
void load_bypass() {
    wchar_t path[MAX_PATH]; swprintf(path, MAX_PATH, L"%lsSprintJumpMantle-bypass.txt", g_dir);
    FILE* f = _wfopen(path, L"r");
    int n = 0; uint64_t tmp[kBy];
    tmp[n++] = 0x2BFAEFF;   // game-wide "player is in an interior" byte
    tmp[n++] = 0xC97209;    // ped movement code
    if (f) {
        char l[256];
        while (fgets(l, sizeof l, f) && n < kBy) {
            char* p = l; while (*p == ' ' || *p == '\t') ++p;
            if (*p == '#' || *p == ';') continue;
            unsigned long long v = 0;
            if (sscanf(p, "%llx", &v) == 1 && v && v != 0x2BFAEFF && v != 0xC97209) tmp[n++] = v;
        }
        fclose(f);
    }
    g_byN.store(0, std::memory_order_release);
    memcpy(g_byList, tmp, sizeof(uint64_t) * n);
    g_byN.store(n, std::memory_order_release);

}
bool install_it_hook() {
    uint8_t* target = (uint8_t*)(g_base + 0x4D9D7A0);
    const uint8_t exp[14] = {0x56, 0x48, 0x83, 0xEC, 0x30, 0x66, 0x85, 0xC9, 0x79, 0x0A, 0x31, 0xF6, 0x89, 0xF0};
    if (memcmp(target, exp, 14) != 0) { return false; }
    uint8_t* t = (uint8_t*)VirtualAlloc(nullptr, 64, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    int n = 0;
    memcpy(t, target, 8); n = 8;
    t[n++] = 0x79; t[n++] = 2 + 14;
    t[n++] = 0x31; t[n++] = 0xF6;
    t[n++] = 0xFF; t[n++] = 0x25; *(uint32_t*)(t + n) = 0; n += 4; *(uint64_t*)(t + n) = (uint64_t)(target + 0x0C); n += 8;
    t[n++] = 0xFF; t[n++] = 0x25; *(uint32_t*)(t + n) = 0; n += 4; *(uint64_t*)(t + n) = (uint64_t)(target + 0x14); n += 8;
    FlushInstructionCache(GetCurrentProcess(), t, 64); g_itTramp = (ITFn)t;
    uint8_t jmp[12]; jmp[0] = 0x48; jmp[1] = 0xB8; *(uint64_t*)(jmp + 2) = (uint64_t)&it_hook; jmp[10] = 0xFF; jmp[11] = 0xE0;
    DWORD old; VirtualProtect(target, 12, PAGE_EXECUTE_READWRITE, &old); save_orig(target, 12); memcpy(target, jmp, 12); VirtualProtect(target, 12, old, &old);
    FlushInstructionCache(GetCurrentProcess(), target, 12);

    return true;
}
// ---- locomotion tuning ------------------------------------------------------------------------
using LocoFn = uint64_t (*)(void*, void*, uint64_t, uint64_t);
LocoFn g_locoTramp = nullptr;
uintptr_t default_tuning() { return *(const uintptr_t*)(g_base + 0x87BA1D0); }
bool is_player_comp(void* comp) {
    uintptr_t ped = g_playerPed.load(std::memory_order_relaxed);
    return comp && ped && (*(const uintptr_t*)((uintptr_t)comp + 8) & ~(uintptr_t)0xF) == ped;
}
float tuning_max(uintptr_t t) { return t ? *(const float*)(t + 0x40) : 0.f; }
std::atomic<uintptr_t> g_goodTuning{0};
bool readable_mem(uintptr_t a, size_t n) {
    MEMORY_BASIC_INFORMATION mi;
    if (!a || !VirtualQuery((void*)a, &mi, sizeof mi) || mi.State != MEM_COMMIT || (mi.Protect & (PAGE_NOACCESS | PAGE_GUARD))) return false;
    return a + n <= (uintptr_t)mi.BaseAddress + mi.RegionSize;
}
uintptr_t find_sprint_tuning() {   // read-only scan near the default entry
    uintptr_t d = default_tuning(); if (!d) return 0;
    uintptr_t lo = d > 0x20000000 ? d - 0x20000000 : 0, hi = d + 0x20000000;
    for (uintptr_t a = lo; a < hi;) {
        MEMORY_BASIC_INFORMATION mi;
        if (!VirtualQuery((void*)a, &mi, sizeof mi)) break;
        uintptr_t rb = (uintptr_t)mi.BaseAddress, re = rb + mi.RegionSize;
        bool ok = mi.State == MEM_COMMIT && !(mi.Protect & (PAGE_NOACCESS | PAGE_GUARD)) &&
                  (mi.Protect & (PAGE_READONLY | PAGE_READWRITE | PAGE_WRITECOPY | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE));
        if (ok) for (uintptr_t p = (rb + 7) & ~(uintptr_t)7; p + 0x48 <= re; p += 8)
            if (*(const uint32_t*)p == 0xC64C984Fu && *(const uint32_t*)(p + 0x40) == 0x40400000u) { return p; }
        a = re;
    }

    return 0;
}
uintptr_t sprint_tuning() {
    uintptr_t g = g_goodTuning.load();
    if (g) return g;
    static bool scanned = false;
    if (!scanned) { scanned = true; g = find_sprint_tuning(); if (g) g_goodTuning = g; }
    return g;
}
void remember_tuning(uintptr_t component,uintptr_t original,uintptr_t replacement) {
    UndoGuard lock;
    if(!tracking() || !original || original==replacement)return;
    pending.tuningOwner=component;
    pending.gameTune=original;
    pending.modTune=replacement;
    pending.tuneId=*(const uint32_t*)original;
}
uint64_t loco_hook(void* comp, void* tuning, uint64_t a3, uint64_t a4) {
    if (is_player_comp(comp)) {
        uintptr_t t = (uintptr_t)tuning;
        if (t && tuning_max(t) >= 3.0f) g_goodTuning = t;                  // learn
        else if (g_active.load(std::memory_order_relaxed)) {
            uintptr_t g = g_goodTuning.load();
            if (g) { remember_tuning((uintptr_t)comp,t,g); tuning = (void*)g; a3 = 0;  }
        }
    }
    return g_locoTramp(comp, tuning, a3, a4);
}
const uint8_t kLoco[14] = {0x41, 0x57, 0x41, 0x56, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53, 0x48, 0x83, 0xEC, 0x60};
bool install_loco_hook() {
    uint8_t* target = (uint8_t*)(g_base + 0x863EA0);
    if (memcmp(target, kLoco, 14) != 0) { return false; }
    uint8_t* t = (uint8_t*)VirtualAlloc(nullptr, 64, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    memcpy(t, target, 14); t[14] = 0xFF; t[15] = 0x25; *(uint32_t*)(t + 16) = 0; *(uint64_t*)(t + 20) = (uint64_t)(target + 14);
    FlushInstructionCache(GetCurrentProcess(), t, 64); g_locoTramp = (LocoFn)t;
    uint8_t jmp[14]; jmp[0] = 0xFF; jmp[1] = 0x25; *(uint32_t*)(jmp + 2) = 0; *(uint64_t*)(jmp + 6) = (uint64_t)&loco_hook;
    DWORD old; VirtualProtect(target, 14, PAGE_EXECUTE_READWRITE, &old); save_orig(target, 14); memcpy(target, jmp, 14); VirtualProtect(target, 14, old, &old);
    FlushInstructionCache(GetCurrentProcess(), target, 14);

    return true;
}
// on the script fiber (game thread): player in a zone with a no-sprint tuning gets the sprint tuning
void apply_default_tuning() {
    if (!g_locoTramp) return;
    uintptr_t c34 = player_comp(0x22);
    if (!c34 || !is_player_comp((void*)c34)) return;
    uintptr_t cur = *(const uintptr_t*)(c34 + 0x138), ovr = *(const uintptr_t*)(c34 + 0x128);
    if (cur && tuning_max(cur) >= 3.0f && !g_goodTuning.load()) g_goodTuning = cur;   // learn outside/lobby
    if (!g_active.load() || ovr || !cur || tuning_max(cur) >= 3.0f) return;
    static DWORD lastTry = 0; DWORD now = GetTickCount();
    if (now - lastTry < 2000) return;
    lastTry = now;
    uintptr_t g = sprint_tuning();
    if (!g) return;

    remember_tuning(c34,cur,g);
    g_locoTramp((void*)c34, (void*)g, 0, 0);
}
using ZFn = uint64_t (*)(uint32_t, void**, uint32_t);
ZFn g_zTramp = nullptr;
bool hidden_type(uint32_t type) {
    if (!g_active.load(std::memory_order_relaxed)) return false;
    return type==0xA3||(g_weaponsOn&&type==0x8C);
}
uint64_t zone_hook(uint32_t count, void** arr, uint32_t type) {
    return hidden_type(type)?0:g_zTramp(count,arr,type);
}
bool install_zone_hook() {
    uint8_t* target = (uint8_t*)(g_base + 0x4F93D60);
    const uint8_t exp[15] = {0x41, 0x57, 0x41, 0x56, 0x41, 0x54, 0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x28, 0x85, 0xC9};
    if (memcmp(target, exp, 15) != 0) { return false; }
    uint8_t* t = (uint8_t*)VirtualAlloc(nullptr, 64, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    memcpy(t, target, 15); t[15] = 0xFF; t[16] = 0x25; *(uint32_t*)(t + 17) = 0; *(uint64_t*)(t + 21) = (uint64_t)(target + 15);
    FlushInstructionCache(GetCurrentProcess(), t, 64); g_zTramp = (ZFn)t;
    uint8_t jmp[15]; memset(jmp, 0x90, 15); jmp[0] = 0xFF; jmp[1] = 0x25; *(uint32_t*)(jmp + 2) = 0; *(uint64_t*)(jmp + 6) = (uint64_t)&zone_hook;
    DWORD old; VirtualProtect(target, 15, PAGE_EXECUTE_READWRITE, &old); save_orig(target, 15); memcpy(target, jmp, 15); VirtualProtect(target, 15, old, &old);
    FlushInstructionCache(GetCurrentProcess(), target, 15);

    return true;
}
// ---- 0x66 zone ---------------------------------------------------------------------------------
using Z66Fn = uint64_t (*)(void*);
Z66Fn g_z66Tramp = nullptr;
std::atomic<bool> g_z66On{true};
uint64_t z66_hook(void* ped) {
    uint64_t r = g_z66Tramp(ped);
    if ((r & 0xFF) && g_z66On.load(std::memory_order_relaxed) && g_active.load(std::memory_order_relaxed) &&
        (uintptr_t)ped == g_playerPed.load(std::memory_order_relaxed)) { return 0; }
    return r;
}
bool install_z66_hook() {
    uint8_t* target = (uint8_t*)(g_base + 0xB41F40);
    const uint8_t exp[16] = {0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x40, 0x8B, 0xB9, 0x9C, 0x00, 0x00, 0x00, 0x48, 0x89, 0xCE};
    if (memcmp(target, exp, 16) != 0) { return false; }
    uint8_t* t = (uint8_t*)VirtualAlloc(nullptr, 64, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    memcpy(t, target, 16); t[16] = 0xFF; t[17] = 0x25; *(uint32_t*)(t + 18) = 0; *(uint64_t*)(t + 22) = (uint64_t)(target + 16);
    FlushInstructionCache(GetCurrentProcess(), t, 64); g_z66Tramp = (Z66Fn)t;
    uint8_t jmp[16]; memset(jmp, 0x90, 16); jmp[0] = 0xFF; jmp[1] = 0x25; *(uint32_t*)(jmp + 2) = 0; *(uint64_t*)(jmp + 6) = (uint64_t)&z66_hook;
    DWORD old; VirtualProtect(target, 16, PAGE_EXECUTE_READWRITE, &old); save_orig(target, 16); memcpy(target, jmp, 16); VirtualProtect(target, 16, old, &old);
    FlushInstructionCache(GetCurrentProcess(), target, 16);

    return true;
}
#include "Restrictions.inl"

enum class Story { Unknown, Free, Mission };
Story readStory(){
    vise_native_ctx_v1 call{};
    // VISE's story.mission_active builtin.
    if(!invoke(call,0x5649534553544f02ull,1))return Story::Unknown;
    return (call.returns[0]&0xff)?Story::Mission:Story::Free;
}
bool permitted(Story state){
    return missions || state==Story::Free;
}
void applyControls(gear::Entity e){
    if(!g_active.load()||!e.valid())return;
    vise_native_ctx_v1 call{};
    if(g_weaponsOn&&weaponSelection&&invoke(call,0x1dcc2c16feaff6bfull,1,e.a,e.b)&&(call.returns[0]&0xff))
        invoke(call,0xf3ec1be581569450ull,0,e.a,e.b);
    if(controls){
        // ENABLE_CONTROL_ACTION, player input group 0, sprint and jump.
        for(auto control:{0x8ffc75d6u,0xd9d0e1c0u})
            invoke(call,0xa29b3eaacaeddfdaull,0,0u,control,1u);
    }
}

// Called on the script thread with the movement overrides already disabled.
// Compare live component identities before using snapshots. Never replay a
// previous player's data or a previous zone's data on a new player.
void undo_movement(const Undo& u,uintptr_t rec,uintptr_t motion,uintptr_t loco) {
    if(!u.handle || u.handle!=g_playerHandle.load())return;
    if(motion){
        UndoGuard lock;
        if(forced.owner==motion+0x1730)
            forced.restore(forced.owner,*(volatile uint8_t*)(forced.owner+0x441));
    }
    if(rec && rec==u.record){
        for(int i=0;i<(g_streetMode?7:3);++i)
            u.rules[i].undo(*(volatile uint32_t*)(rec+ruleOffsets[i]));
    }
    if(motion && motion==u.motion)
        u.flags.undo(*(volatile uint32_t*)(motion+0x16c));
    if(motion && motion==u.capOwner && u.capEnabled &&
       !*(volatile uint8_t*)(motion+0x1628) &&
       *(volatile uint32_t*)(motion+0x162c)==u.capValue){
        *(volatile uint8_t*)(motion+0x1628)=u.capEnabled;
    }
    if(loco && loco==u.tuningOwner && g_locoTramp && is_player_comp((void*)loco) &&
       !*(const uintptr_t*)(loco+0x128) && *(const uintptr_t*)(loco+0x138)==u.modTune &&
       readable_mem(u.gameTune,0x44) && *(const uint32_t*)u.gameTune==u.tuneId){
        g_locoTramp((void*)loco,(void*)u.gameTune,0,0);
    }

}
void toggle_movement(bool in,uintptr_t rec,bool allowed=true){
    const bool active=in && allowed && g_enabled.load() && g_ready.load();
    Undo restore{};
    {
        UndoGuard lock;
        const auto handle=g_playerHandle.load();
        if(active && (!g_active.load()||pending.handle!=handle)){
            pending={};pending.handle=handle;
        } else if(!active && g_active.load()){
            if(in && (!allowed || !g_enabled.load()) && pending.handle==handle)restore=pending;
            pending={};
        }
        g_active=active;
    }
    set_sprint_patch(active);
    if(restore.handle)undo_movement(restore,rec,player_comp(0x2c),player_comp(0x22));
}
#include "Contexts.inl"
#include "JumpGate.inl"
#include "ClubJump.inl"
#include "ClubNotice.inl"
#include "Pace.inl"
#include "Buttons.inl"
#include "JumpLog.inl"
Story lastStory=Story::Unknown;
void script_frame() {
    static bool lastIn=false;
    {
        if (InterlockedExchange(&g_togglePressed, 0)) {
            g_enabled = !g_enabled;
            notify(!g_enabled ? "SprintJumpMantle: OFF" : (!missions && lastStory==Story::Mission) ? "SprintJumpMantle paused for the mission" : "SprintJumpMantle: ON");

        }

        float p[3]{}; uintptr_t rec = 0;
        gear::Entity current{};
        bool have = player(p, &rec, &current);

        if (rec) g_playerRec = rec;
        if (rec) { uintptr_t c12 = player_comp(0x0C); g_metaStore = c12 ? c12 + 0x40 : 0; }
        const Zone* z = have && !g_everywhere ? zone_at(p) : nullptr;
        bool in = have && (g_everywhere || z);
        const auto story=readStory();
        if(story!=lastStory){
            if(g_enabled&&!missions && (lastStory!=Story::Unknown || story==Story::Mission))
                notify(story==Story::Free?"SprintJumpMantle active again":
                       story==Story::Mission?"SprintJumpMantle paused for the mission":"Waiting for mission status");
            lastStory=story;
        }
        toggle_movement(in,rec,permitted(story));
        filterMode(g_active.load());
        applyControls(current);
        contexts::spawn.update(have?current:gear::Entity{});
        contexts::update(have?current:gear::Entity{});
        if(have)apply_default_tuning();
        {
            DWORD pid=0;GetWindowThreadProcessId(GetForegroundWindow(),&pid);
            const bool front=pid==GetCurrentProcessId();
            auto key=[front](int k){return front&&(GetAsyncKeyState(k)&0x8000)!=0;};
            const auto who=have?current:gear::Entity{};
            const bool on=g_active.load()&&controls,free=on&&!contexts::wheel::previous;
            const auto now=GetTickCount64();
            Buttons pad;pad.read(now);
            const float stick=std::max(pad.stick,key('W')||key('A')||key('S')||key('D')?1.f:0.f);
            const bool space=key(VK_SPACE),asked=who.valid()&&JumpLog::on(ClubJump::jump);
            // Jump and sprint sit on different buttons in the game's control presets. A counts as jump once the
            // game has taken it as one; until then it is sprint. L3 runs until the stick is let go.
            static bool jumpOnA=false,running=false;
            const bool a=pad.has(XINPUT_GAMEPAD_A),xb=pad.has(XINPUT_GAMEPAD_X);
            if(asked&&a!=xb)jumpOnA=a;
            const bool x=jumpOnA?a:xb;
            if(pad.has(XINPUT_GAMEPAD_LEFT_THUMB))running=true;else if(stick<.3f)running=false;
            // Clubs only, and not during a story mission: the pace and the moves are the mission's to set.
            const bool inClub=who.valid()&&ClubJump::club(who)&&story!=Story::Mission;
            jumpMark::inClub=on&&inClub;
            clubNotice.tick(inClub,g_active.load(),now);
            pace.tick(who,on&&inClub,free&&inClub,running||(a&&!jumpOnA)||key(VK_SHIFT)||(who.valid()&&JumpLog::on(Pace::sprint)),stick,now);
            if(have)jumpLog.tick(current,p,pad,space,story,now,stick);
        }
        if (g_active.load()) {   // scripted walk-speed cap on the player's motion data (comp44 +0x1628 on, +0x162C m/s)
            uintptr_t c44 = player_comp(0x2C);
            if (c44 && *(volatile uint8_t*)(c44 + 0x1628)) {
                float cap = *(volatile float*)(c44 + 0x162C);
                if (cap == cap && cap < 3.0f) {
                    UndoGuard lock;
                    if(tracking()){
                        pending.capOwner=c44;
                        pending.capEnabled=*(volatile uint8_t*)(c44+0x1628);
                        pending.capValue=*(volatile uint32_t*)(c44+0x162c);
                        *(volatile uint8_t*)(c44+0x1628)=0;
                    }
                }
            }
        }
        if (rec && !in) {
            Settings cur{*(const uint32_t*)(rec + 0x18), *(const uint32_t*)(rec + 0x1C), *(const uint32_t*)(rec + 0x20)};
            if (!in) {
                if (cur.id) { g_outId = cur.id; g_outFlags = cur.flags; g_outFlags2 = cur.flags2; g_haveOut = true; }
            }
        }
        if (in != lastIn) {
            if (in && g_active) notify("SprintJumpMantle active");
            lastIn = in;
        }

    }
}

void say(const char* text){if(hostApi&&hostApi->log)hostApi->log(hostApi->ctx,VISE_LOG_INFO,view(text));}
bool start_game(){
    vise_target_image_info_v1 image{};
    image.size=sizeof image;
    auto known=(uintptr_t)GetModuleHandleW(kModule);
    if(hostApi->target_image && hostApi->target_image(hostApi->ctx,&image)==VISE_OK){
        if(!image.base_address || image.image_size < 0xABBEEF0ull){
            say("SprintJumpMantle off: VISE reports an unexpected game image");
            initialized=true;
            return false;
        }
        g_base=image.base_address;
    }else g_base=known;
    if(!g_base)return false;
    if (memcmp((void*)(g_base + RVA_ENTITY_TO_PTR), kEntToPtr, 5) || memcmp((void*)(g_base + RVA_COMP33), kComp33, 6) ||
        memcmp((void*)(g_base + RVA_SETTINGS_USE), kSettingsUse, 8)) {
        say("SprintJumpMantle off: the game code is not the one it was made for (another build, or changed by another mod)");
        return 0;
    }
    instanceGuard=CreateMutexW(nullptr,FALSE,L"Local\\VIFreeMove");
    if(!instanceGuard || GetLastError()==ERROR_ALREADY_EXISTS){
        if(instanceGuard){CloseHandle(instanceGuard);instanceGuard=nullptr;}

        notify("SprintJumpMantle duplicate - remove the older ASI and restart");
        return false;
    }
    registerRules();
    contexts::wheel::attach();
    contexts::equip::install();
    
    install_rebuild_hook();
    install_apply_hook();
    install_profile_hook();
    jumpMark::install();
    clubClimb::install();
    check_gates();
    load_bypass();
    install_it_hook();
    install_loco_hook();
    install_zone_hook();
    install_z66_hook();
    g_ready = true;
    {
        wchar_t exe[MAX_PATH]{};GetModuleFileNameW(nullptr,exe,MAX_PATH);
        const wchar_t* name=wcsrchr(exe,L'\\');char line[160];
        snprintf(line,sizeof line,"SprintJumpMantle active on %ls",name?name+1:exe);say(line);
    }
    return true;
}

void VISE_CALL tick(void*,double){
    if(!hostApi)return;
    if(!live){
        static ULONGLONG next=0;
        if(GetTickCount64()<next)return;
        next=GetTickCount64()+2000;
        int32_t present=0;
        if(!hostApi->invoke_native || !hostApi->query_capability ||
           hostApi->query_capability(hostApi->ctx,view("natives"),&present)!=VISE_OK || !present)return;
        live=true;

    }
    if(!initialized){
        static ULONGLONG nextCheck=0;
        if(GetTickCount64()<nextCheck)return;
        nextCheck=GetTickCount64()+1000;
        if(!start_game()){
            if(g_base) initialized=true; // recognized image but incompatible build
            return;
        }
        initialized=true;
    }
    if(!g_ready.load())return;
    if(!vise_handle_valid(keyId)){
        static bool last=false;
        DWORD pid=0;GetWindowThreadProcessId(GetForegroundWindow(),&pid);
        bool down=(GetAsyncKeyState(g_toggleKey)&0x8000)!=0;
        if(pid==GetCurrentProcessId() && down && !last)
            on_key(nullptr,g_toggleKey,1,((GetAsyncKeyState(VK_CONTROL)&0x8000)?VISE_KEY_MOD_CTRL:0)|((GetAsyncKeyState(VK_SHIFT)&0x8000)?VISE_KEY_MOD_SHIFT:0)|((GetAsyncKeyState(VK_MENU)&0x8000)?VISE_KEY_MOD_ALT:0));
        last=down;
    }
    script_frame();
}
} // namespace

BOOL WINAPI DllMain(HINSTANCE inst,DWORD reason,LPVOID){
    if(reason==DLL_PROCESS_ATTACH)g_self=inst;
    return TRUE;
}

VISE_PLUGIN_ENTRY(const vise_host_api_v1* host,vise_plugin_info_v1* info){
    if(!vise_host_compatible(host))return VISE_ERR_ABI_MISMATCH;
    if(!info || !host->register_tick || !host->unregister_tick)return VISE_ERR_INVALID_ARG;
    if(hostApi)return VISE_ERR_ALREADY_REGISTERED;
    *info={sizeof(*info),VISE_ABI_MAJOR,VISE_ABI_MINOR,view("SprintJumpMantle"),view("2.2.2"),view("timmyty")};
    // Acquire the gameplay guard only after matching the title.
    hostApi=host;
    auto status=host->register_tick(host->ctx,tick,nullptr,&tickId);
    if(status!=VISE_OK){
        hostApi=nullptr;
        return status;
    }
    InitializeCriticalSection(&rulesLock);
    GetModuleFileNameW(g_self,g_dir,MAX_PATH);
    wchar_t* slash=wcsrchr(g_dir,L'\\');if(slash)slash[1]=0;
    // VISE can run a copy from plugins\\.vise-hot; the settings the player edits are one folder up.
    {const size_t n=wcslen(g_dir);if(n>11&&!_wcsicmp(g_dir+n-11,L"\\.vise-hot\\"))g_dir[n-10]=0;}
    load_config();
    // Capture restrictions applied during loading, before the first playable frame.
    registerRules();
    if(host->register_key && host->unregister_key &&
       host->register_key(host->ctx,on_key,nullptr,&keyId)!=VISE_OK)keyId={};
    if((g_notifyOn||(g_weaponsOn&&vehicleMode)) && host->register_hud && host->unregister_hud &&
       host->register_hud(host->ctx,render,nullptr,&hudId)!=VISE_OK)hudId={};
    if(host->log)host->log(host->ctx,VISE_LOG_INFO,view("SprintJumpMantle 2.2.2 initialized for VISE"));
    return VISE_OK;
}

VISE_PLUGIN_SHUTDOWN(const vise_host_api_v1* host){
    if(!hostApi || host!=hostApi)return;
    host->unregister_tick(host->ctx,tickId);
    if(keyId.id)host->unregister_key(host->ctx,keyId);
    if(hudId.id)host->unregister_hud(host->ctx,hudId);
    g_enabled=false;
    contexts::stop();
    contexts::wheel::detach();
    contexts::equip::detach();
    stopRules();
    g_active=false;
    if(g_ready.exchange(false)){
        set_sprint_patch(false);
        restore_all_patches();
    }
    DeleteCriticalSection(&rulesLock);
    if(instanceGuard){CloseHandle(instanceGuard);instanceGuard=nullptr;}
    hostApi=nullptr;live=initialized=false;g_base=0;
    tickId={};hudId={};keyId={};lastStory=Story::Unknown;g_zones.clear();
}
