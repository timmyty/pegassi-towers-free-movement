// SprintJumpMantle 2.0.0, local source reconstruction based on v1.3.0.
// Single-player VODKA 1.0.2.1 and VISE 0.8.0. Build using build.cmd or build.sh.
// See RECONSTRUCTION.md for provenance and in-game test requirements.
#define NOMINMAX
#include <windows.h>
#include "Gear.h"
#include "../sdk/vise.h"
#include <algorithm>
#include <string>
#include <cmath>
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
const uintptr_t RVA_HAS_TAG = 0x66B50;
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
bool missions=false,weaponSelection=true,controls=true,logRules=true;
float notificationSize=1.0f;
gear::Filter filter;
uintptr_t ruleBase=0;
struct Zone { float x0, y0, z0, x1, y1, z1; char name[64]; };
std::vector<Zone> g_zones;
bool g_everywhere = true, g_notifyOn = true;
std::atomic<bool> g_enabled{true};
int g_toggleKey = VK_F9;   // beta.5: F6 is VODKA's own cursor-lock hotkey
uint64_t g_block[16]; int g_nBlock = 0;

uintptr_t g_base = 0;
FILE* g_log = nullptr;
CRITICAL_SECTION g_cs;
wchar_t g_dir[MAX_PATH];
HMODULE g_self;

std::atomic<uintptr_t> g_playerSet{0};
std::atomic<bool> g_inZone{false};
std::atomic<uint32_t> g_suppressed{0};

// Keys queried on the player's set: key -> seen present (in/out zone), seen absent.
const int kKeys = 1024;
struct KeyRec { std::atomic<uint64_t> key; std::atomic<uint32_t> presIn, presOut, absIn, absOut; std::atomic<int> logged; };
KeyRec g_keys[kKeys];

const vise_host_api_v1* hostApi=nullptr;
vise_handle_t tickId{}, hudId{}, keyId{};
bool live=false, initialized=false;
HANDLE instanceGuard=nullptr;
SRWLOCK hudLock=SRWLOCK_INIT;
char message[192]{};
ULONGLONG expiry=0;
vise_str_view_t view(const char* p){return {p,strlen(p)};}
void VISE_CALL render(void*,const vise_draw_api_v1* draw){
    if(!draw)return;
    char copy[sizeof message]{};
    AcquireSRWLockShared(&hudLock);
    if(GetTickCount64()<expiry) memcpy(copy,message,sizeof copy);
    ReleaseSRWLockShared(&hudLock);
    if(!*copy || draw->viewport_width<=0 || draw->viewport_height<=0)return;
    float w=draw->viewport_width,h=draw->viewport_height;
    const float x=w*.5f,y=h*.82f;
    const bool px=draw->size>=offsetof(vise_draw_api_v1,measure_text_px)+sizeof(draw->measure_text_px)
                    && draw->draw_text_px && draw->measure_text_px;
    if(!px && !draw->draw_text)return;
    float size=std::clamp(h/22.f*notificationSize,14.f,150.f);
    float tw=0,th=0;
    auto measure=[&]{
        if(px)draw->measure_text_px(draw->ctx,view(copy),size,VISE_TEXT_WEIGHT_BOLD,&tw,&th);
        else if(draw->measure_text)draw->measure_text(draw->ctx,view(copy),size/16.f,&tw,&th);
        else {tw=float(strlen(copy))*size*.56f;th=size;}
    };
    measure();
    if(tw+size*1.2f>w*.94f){
        size*=w*.94f/(tw+size*1.2f);
        measure();
    }
    if(draw->draw_rect)
        draw->draw_rect(draw->ctx,x-tw/2-size*.6f,y-th/2-size*.28f,tw+size*1.2f,th+size*.56f,
                        .035f,.045f,.06f,.88f,size*.32f);
    if(px)draw->draw_text_px(draw->ctx,x,y-th/2,view(copy),size,VISE_TEXT_WEIGHT_BOLD,1,1,1,1,VISE_TEXT_ALIGN_CENTER);
    else draw->draw_text(draw->ctx,x,y-th/2,view(copy),size/16.f,1,1,1,1,VISE_TEXT_ALIGN_CENTER);
}
void logf(const char* fmt, ...) {
    if (!g_log) return;
    EnterCriticalSection(&g_cs);
    SYSTEMTIME st; GetLocalTime(&st);
    fprintf(g_log, "[%02d:%02d:%02d.%03d] ", st.wHour, st.wMinute, st.wSecond, st.wMilliseconds);
    va_list ap; va_start(ap, fmt); vfprintf(g_log, fmt, ap); va_end(ap);
    fputc('\n', g_log); fflush(g_log);
    LeaveCriticalSection(&g_cs);
}
// ---- patch registry: original bytes of every site we patch, restored on unload ----------------
struct Patch { uint8_t* at; uint8_t orig[24]; size_t n; };
Patch g_patches[32]; int g_nPatches = 0;
void save_orig(uint8_t* at, size_t n) {
    if (g_nPatches < 32 && n <= 24) { g_patches[g_nPatches].at = at; memcpy(g_patches[g_nPatches].orig, at, n); g_patches[g_nPatches].n = n; ++g_nPatches; }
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
// a jmp / mov rax,imm at a site we expected to be original code usually means another mod hooked it
const char* taken_hint(const uint8_t* p) {
    return (p[0] == 0xE9 || p[0] == 0xE8 || (p[0] == 0xFF && p[1] == 0x25) || (p[0] == 0x48 && p[1] == 0xB8)) ? " (looks hooked by another mod; left alone)" : "";
}
void notify(const char* s){
    if(!g_notifyOn)return;
    AcquireSRWLockExclusive(&hudLock);
    snprintf(message,sizeof message,"%s",s);
    expiry=GetTickCount64()+3500;
    ReleaseSRWLockExclusive(&hudLock);
}

template<class... Args>
bool invoke(vise_native_ctx_v1& call,uint64_t hash,unsigned required,Args... args){
    static_assert(sizeof...(args)<=VISE_NATIVE_MAX_ARGS);
    call={};call.size=sizeof call;
    ((call.args[call.arg_count++]=static_cast<uint64_t>(args)),...);
    auto status=hostApi->invoke_native(hostApi->ctx,hash,&call);
    if(status==VISE_OK && call.return_count>=required)return true;
    static ULONGLONG report=0;
    if(GetTickCount64()>=report){
        logf("VISE native %llx failed: %s, returns=%u",(unsigned long long)hash,vise_status_name(status),call.return_count);
        report=GetTickCount64()+5000;
    }
    return false;
}

void write_default_ini(const wchar_t* path){
    if(FILE* f=_wfopen(path,L"w")){
        fputs(R"INI(; SprintJumpMantle.ini - Sprint, Jump, Mantle, Weapons, Gear Everywhere 2.0.0 (VISE)
; Read at game start.
[General]
Enabled = 1
; Ctrl + this key turns the mod on/off, Ctrl + Shift + this key logs your position (0x78 = F9).
ToggleKey = 0x78
; 1 = everywhere (default). 0 = only inside the [Zones] boxes below.
Everywhere = 1
; 0 = hand control back to the game while a story mission runs (default); 1 = stay active in missions too.
Missions = 0
; On-screen messages (1 = on) and their size (1.0 = default, 1.5 = half again as big).
Notifications = 1
NotificationSize = 1.00
; mask = lift only the movement limits (default); street = also copy the street's whole movement settings.
Settings = mask
; 1 = allow weapons where the game forbids them (safehouse rule areas, weapon-selection lock).
Weapons = 1
; 1 = keep the game's 'weapon selection disabled' flag off for the player.
WeaponSelection = 1
; 1 = lift gear restrictions (Show/Hide parachute and armor, wearables) wherever the game sets them.
Gear = 1
; Restriction keys to hold back (hex). DE5B19A5 = gear (mask 0x2000), FF04A867 = wearables.
BlockKeys = DE5B19A5 FF04A867
; 1 = switch the sprint and jump controls back on when a script turns them off.
Controls = 1
; 1 = write every distinct restriction the game sets to SprintJumpMantle-rules.log.
LogRules = 1

[Tags]
; Tags on the player that the game's movement code treats as restrictions. Space-separated hex keys.
Block = 0x120E0DDB 0x23C6D38E0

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
            logf("INI migration skipped: backup unavailable");return;
        }
    }
    auto tmp=std::wstring(path)+L".migrating";
    if(!CopyFileW(path,tmp.c_str(),TRUE)){logf("INI migration skipped: staging file unavailable");return;}
    const wchar_t* settings[][2]={{L"Everywhere",L"1"},{L"Missions",L"0"},{L"NotificationSize",L"1.00"},
        {L"WeaponSelection",L"1"},{L"Controls",L"1"},{L"BlockKeys",L"DE5B19A5 FF04A867"},{L"LogRules",L"1"}};
    for(auto& item:settings){
        if(wcscmp(item[0],L"Everywhere")&&has(item[0]))continue;
        if(!WritePrivateProfileStringW(L"General",item[0],item[1],tmp.c_str())){
            logf("INI migration failed: original retained");return;
        }
    }
    if(!MoveFileExW(tmp.c_str(),path,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))
        logf("INI migration failed: original retained");
    else logf("settings upgraded to 2.0, original INI backed up");
}

void load_config() {
    wchar_t path[MAX_PATH];
    swprintf(path, MAX_PATH, L"%lsSprintJumpMantle.ini", g_dir);
    if (GetFileAttributesW(path) == INVALID_FILE_ATTRIBUTES) {   // 1.1.3: keep the settings of an older freemove.ini
        wchar_t old[MAX_PATH]; swprintf(old, MAX_PATH, L"%lsfreemove.ini", g_dir);
        if (GetFileAttributesW(old) != INVALID_FILE_ATTRIBUTES && CopyFileW(old, path, TRUE)) logf("copied freemove.ini to SprintJumpMantle.ini");
    }
    // FreeMove 0.1/0.2 INIs have no [Tags] section: keep their zones, add the tags.
    migrate(path);
    bool hasTags = false;
    if (FILE* f0 = _wfopen(path, L"r")) {
        char l[512]; while (fgets(l, sizeof l, f0)) if (strstr(l, "[Tags]")) hasTags = true;
        fclose(f0);
    } else write_default_ini(path), hasTags = true;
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
            else if (!_stricmp(key, "Gear")) g_gearOn = strtol(val, nullptr, 0) != 0;
            else if (!_stricmp(key,"Controls")) controls=strtol(val,nullptr,0)!=0;
            else if (!_stricmp(key,"Missions")) missions=strtol(val,nullptr,0)!=0;
            else if (!_stricmp(key,"WeaponSelection")) weaponSelection=strtol(val,nullptr,0)!=0;
            else if (!_stricmp(key,"LogRules")) logRules=strtol(val,nullptr,0)!=0;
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
        } else if (!_stricmp(sect, "Tags") && !_stricmp(key, "Block")) {
            char* s = val; g_nBlock = 0;
            while (*s && g_nBlock < 16) {
                char* e; unsigned long long v = strtoull(s, &e, 0);
                if (e == s) break;
                g_block[g_nBlock++] = v; s = e;
                while (*s == ' ' || *s == ',') ++s;
            }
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
    if (!hasTags) { g_block[0] = 0x120E0DDBull; g_block[1] = 0x23C6D38E0ull; g_nBlock = 2; }
    logf("config: enabled=%d everywhere=%d toggle=0x%X zones=%zu blocked tags=%d", (int)g_enabled, g_everywhere, g_toggleKey, g_zones.size(), g_nBlock);
    for (int i = 0; i < g_nBlock; ++i) logf("  block tag 0x%llX", (unsigned long long)g_block[i]);
    for (auto& z : g_zones) logf("  zone '%s' x[%.1f,%.1f] y[%.1f,%.1f] z[%.1f,%.1f]", z.name, z.x0, z.x1, z.y0, z.y1, z.z0, z.z1);
}

// ---- the hook ----------------------------------------------------------------------------
using HasTagFn = bool (*)(void*, uint64_t);
HasTagFn g_hasTagTramp = nullptr;

KeyRec* key_rec(uint64_t key) {
    uint32_t h = (uint32_t)((key * 0x9E3779B97F4A7C15ull) >> 54) & (kKeys - 1);
    for (int i = 0; i < 64; ++i) {
        KeyRec& r = g_keys[(h + i) & (kKeys - 1)];
        uint64_t cur = r.key.load(std::memory_order_relaxed);
        if (cur == key + 1) return &r;
        if (cur == 0) { uint64_t z = 0; if (r.key.compare_exchange_strong(z, key + 1) || z == key + 1) return &r; }
    }
    return nullptr;
}

bool has_tag_hook(void* set, uint64_t key) {
    bool r = g_hasTagTramp(set, key);
    if ((uintptr_t)set != g_playerSet.load(std::memory_order_relaxed)) return r;
    bool zone = g_inZone.load(std::memory_order_relaxed);
    if (KeyRec* k = key_rec(key)) {
        if (r) (zone ? k->presIn : k->presOut).fetch_add(1, std::memory_order_relaxed);
        else (zone ? k->absIn : k->absOut).fetch_add(1, std::memory_order_relaxed);
    }
    if (r && zone && g_enabled.load(std::memory_order_relaxed)) {
        for (int i = 0; i < g_nBlock; ++i)
            if (g_block[i] == key) { g_suppressed.fetch_add(1, std::memory_order_relaxed); return false; }
    }
    return r;
}

bool install_hook() {
    uint8_t* target = (uint8_t*)(g_base + RVA_HAS_TAG);
    uint8_t* t = (uint8_t*)VirtualAlloc(nullptr, 64, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    if (!t) return false;
    memcpy(t, target, 16);
    t[16] = 0xFF; t[17] = 0x25; *(uint32_t*)(t + 18) = 0; *(uint64_t*)(t + 22) = (uint64_t)(target + 16);
    FlushInstructionCache(GetCurrentProcess(), t, 64);
    g_hasTagTramp = (HasTagFn)t;
    uint8_t jmp[16]; memset(jmp, 0x90, 16);
    jmp[0] = 0xFF; jmp[1] = 0x25; *(uint32_t*)(jmp + 2) = 0; *(uint64_t*)(jmp + 6) = (uint64_t)&has_tag_hook;
    DWORD old;
    if (!VirtualProtect(target, 16, PAGE_EXECUTE_READWRITE, &old)) return false;
    memcpy(target, jmp, 16);
    VirtualProtect(target, 16, old, &old);
    FlushInstructionCache(GetCurrentProcess(), target, 16);
    return true;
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
            if (h != g_playerHandle.load()) logf("player handle %08x ped %llx", h, (unsigned long long)ped);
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

void log_tags(const char* why) {
    char buf[2048]; int len = 0;
    for (int i = 0; i < kKeys; ++i) {
        uint64_t k = g_keys[i].key.load(); if (!k) continue;
        uint32_t pi = g_keys[i].presIn, po = g_keys[i].presOut;
        if (!pi && !po) continue;
        if (len < (int)sizeof buf - 48)
            len += snprintf(buf + len, sizeof buf - len, " 0x%llX(in %u, out %u)", (unsigned long long)(k - 1), pi, po);
    }
    buf[len] = 0;
    logf("%s: player tags seen present:%s", why, len ? buf : " none");
}

volatile LONG g_togglePressed = 0, g_logPressed = 0;
void VISE_CALL on_key(void*,uint32_t key,int32_t down,uint32_t mods){
    if(!down || (mods&VISE_KEY_MOD_REPEAT) || key!=unsigned(g_toggleKey)) return;
    // Ctrl + key toggles the mod, Ctrl + Shift + key logs the position. The key on its
    // own does nothing, so it cannot clash with VODKA hotkeys (F6 = cursor lock there).
    if(!(mods&VISE_KEY_MOD_CTRL) || (mods&VISE_KEY_MOD_ALT))return;
    if(mods&VISE_KEY_MOD_SHIFT)InterlockedExchange(&g_logPressed,1);
    else InterlockedExchange(&g_togglePressed,1);
}

struct Settings { uint32_t id, flags, flags2; };
// ---- volume filter --------------------------------------------------------------------------
std::atomic<uintptr_t> g_playerRec{0};
const int kVol = 64;
std::atomic<uintptr_t> g_outVols[kVol];
std::atomic<uint32_t> g_skipped{0}, g_kept{0};
std::atomic<uintptr_t> g_newSkipped[16];
std::atomic<int> g_nNewSkipped{0};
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
            g_skipped++;
            int n = g_nNewSkipped.load();
            bool seen = false; for (int i = 0; i < n && i < 16; ++i) if (g_newSkipped[i].load() == (uintptr_t)vol) seen = true;
            if (!seen && n < 16) { g_newSkipped[n] = (uintptr_t)vol; g_nNewSkipped = n + 1; }
            return 0;                                                   // skip this volume
        } else g_kept++;
    }
    return g_volTramp(ctx, vol);
}
bool install_vol_hook() {
    uint8_t* target = (uint8_t*)(g_base + RVA_VOLCB);
    if (memcmp(target, kVolCb, 15) != 0) { logf("volume callback bytes differ; filter not installed%s", taken_hint(target)); return false; }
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
    logf("volume filter installed at title+%llx", (unsigned long long)RVA_VOLCB);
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
std::atomic<uint32_t> g_hookHits{0};
const uintptr_t RVA_APPLY = 0x9F4F90;
const uint8_t kApply[14] = {0x41, 0x57, 0x41, 0x56, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53, 0x48, 0x83, 0xEC, 0x20};
using ApplyFn = uint64_t (*)(void*);
ApplyFn g_applyTramp = nullptr;
std::atomic<uint32_t> g_bitsHits{0};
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
                if((*b441&3)!=3)g_bitsHits++;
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
            if (rec) { fix_record(rec); g_hookHits++; }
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
    if (memcmp(target, kApply, 14) != 0) { logf("apply bytes differ; hook not installed%s", taken_hint(target)); return false; }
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
    logf("apply hook installed at title+%llx", (unsigned long long)RVA_APPLY);
    return true;
}
// ---- rebuild hook ---------------------------------------------------------------------------
std::atomic<uint32_t> g_rebuildHits{0};
extern "C" void rebuild_fix(uintptr_t rec) {
    if (rec && rec == g_playerRec.load(std::memory_order_relaxed) && g_active.load(std::memory_order_relaxed)) {
        fix_record(rec,true);
        g_rebuildHits.fetch_add(1, std::memory_order_relaxed);
    }
}
const uintptr_t RVA_REBUILD = 0x40F2FD7;
const uint8_t kRebuild[16] = {0x8B, 0x4C, 0x24, 0x38, 0x48, 0x8B, 0x44, 0x24, 0x30, 0x49, 0x33, 0x07, 0x41, 0x33, 0x4F, 0x08};
bool install_rebuild_hook() {
    uint8_t* target = (uint8_t*)(g_base + RVA_REBUILD);
    if (memcmp(target, kRebuild, 16) != 0) { logf("rebuild bytes differ; rebuild hook not installed%s", taken_hint(target)); return false; }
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
    logf("rebuild hook installed at title+%llx", (unsigned long long)RVA_REBUILD);
    return true;
}
// ---- movement profile hook ------------------------------------------------------------------
const uintptr_t RVA_PROFILE = 0x575910;
const uint8_t kProfile[17] = {0x56, 0x57, 0x48, 0x83, 0xEC, 0x28, 0x48, 0x8D, 0x7C, 0x24, 0x24, 0x48, 0x89, 0xCE, 0x48, 0x89, 0xF9};
using ProfFn = uintptr_t (*)(void*, uint32_t);
ProfFn g_profTramp = nullptr;
std::atomic<uint32_t> g_profHits{0};
std::atomic<uintptr_t> g_lastInProf{0}, g_lastDefProf{0};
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
            if (r != d) { g_lastInProf = r; g_profHits.fetch_add(1, std::memory_order_relaxed); }
            g_lastDefProf = d;
            return d;
        }
    }
    return r;
}
bool install_profile_hook() {
    uint8_t* target = (uint8_t*)(g_base + RVA_PROFILE);
    if (memcmp(target, kProfile, 17) != 0) { logf("profile bytes differ; profile hook not installed%s", taken_hint(target)); return false; }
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
    logf("profile hook installed at title+%llx", (unsigned long long)RVA_PROFILE);
    return true;
}
// ---- metadata filter --------------------------------------------------------------------------
struct MetaFix { uint32_t key; bool present; uint32_t street; std::atomic<uint32_t> hits; };
MetaFix g_meta[] = {
    {0xEACEA4DEu, true, 0xE4DF46D5u, {0}},   // movement profile
    {0xED508E35u, true, 0x4298D405u, {0}},
    {0x15D8971Au, true, 0x2F7405B4u, {0}},
    {0xC303D231u, false, 0, {0}},
    {0x79DE6FE2u, false, 0, {0}},
    {0xD8B85B92u, false, 0, {0}},
    {0xB0206D3Du, false, 0, {0}},
};
std::atomic<uintptr_t> g_metaStore{0};
using MetaFn = uint64_t (*)(void*, uint32_t, void*);
MetaFn g_metaTramp = nullptr;
uint64_t meta_hook(void* store, uint32_t key, void* out) {
    if ((uintptr_t)store == g_metaStore.load(std::memory_order_relaxed) && g_active.load(std::memory_order_relaxed)) {
        for (auto& m : g_meta) if (m.key == key) {
            m.hits.fetch_add(1, std::memory_order_relaxed);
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
    if (memcmp(target, kMeta, 16) != 0) { logf("metadata query bytes differ; metadata filter not installed%s", taken_hint(target)); return false; }
    uint8_t* t = (uint8_t*)VirtualAlloc(nullptr, 64, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    memcpy(t, target, 16); t[16] = 0xFF; t[17] = 0x25; *(uint32_t*)(t + 18) = 0; *(uint64_t*)(t + 22) = (uint64_t)(target + 16);
    FlushInstructionCache(GetCurrentProcess(), t, 64); g_metaTramp = (MetaFn)t;
    uint8_t jmp[16]; memset(jmp, 0x90, 16); jmp[0] = 0xFF; jmp[1] = 0x25; *(uint32_t*)(jmp + 2) = 0; *(uint64_t*)(jmp + 6) = (uint64_t)&meta_hook;
    DWORD old; VirtualProtect(target, 16, PAGE_EXECUTE_READWRITE, &old); save_orig(target, 16); memcpy(target, jmp, 16); VirtualProtect(target, 16, old, &old);
    FlushInstructionCache(GetCurrentProcess(), target, 16);
    logf("metadata filter installed at title+140130");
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
        logf("interior gate title+%llx %s: %s", (unsigned long long)g.rva, g.what, g.ok ? "found" : "bytes differ, not used");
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
    logf("interior gates %s", on ? "opened" : "restored");
}
// ---- interior-test bypass (test) ---------------------------------------------------------------
const int kBy = 256;
uint64_t g_byList[kBy]; std::atomic<int> g_byN{0};
std::atomic<uint32_t> g_byHits{0};
const int kCnt = 512;
std::atomic<uint64_t> g_cAddr[kCnt]; std::atomic<uint32_t> g_cN[kCnt];
std::atomic<bool> g_counting{false};
void count_caller(uint64_t ca) {
    uint32_t h = (uint32_t)((ca >> 1) * 2654435761u) % kCnt;
    for (int k = 0; k < kCnt; ++k) {
        int i = (h + k) % kCnt;
        uint64_t cur = g_cAddr[i].load(std::memory_order_relaxed);
        if (cur == 0) { uint64_t z = 0; if (g_cAddr[i].compare_exchange_strong(z, ca) || z == ca) { g_cN[i]++; return; } cur = z; }
        if (cur == ca) { g_cN[i]++; return; }
    }
}
void dump_counts() {
    logf("interior-test callers answering yes for the player's location:");
    int n = 0;
    for (int i = 0; i < kCnt; ++i) {
        uint64_t a = g_cAddr[i].load(); uint32_t c = g_cN[i].exchange(0);
        if (a && c) { logf("   %llx %u", (unsigned long long)a, c); ++n; }
    }
    logf("   (%d callers)", n);
}
uint64_t it_hook(uint32_t loc, uint32_t hi) {
    uint64_t r = g_itTramp(loc, hi);
    if ((r & 0xFF) && g_counting.load(std::memory_order_relaxed)) {
        uintptr_t ped = g_playerPed.load(std::memory_order_relaxed);
        if (ped && loc == *(const uint32_t*)(ped + 0xA0)) count_caller((uint64_t)SJM_RETURN_ADDRESS() - g_base);
    }
    if ((r & 0xFF) && g_active.load(std::memory_order_relaxed)) {
        uintptr_t ped = g_playerPed.load(std::memory_order_relaxed);
        if (ped && loc == *(const uint32_t*)(ped + 0xA0)) {
            uint64_t ca = (uint64_t)SJM_RETURN_ADDRESS() - g_base;
            int n = g_byN.load(std::memory_order_acquire);
            for (int i = 0; i < n; ++i) if (g_byList[i] == ca) { g_byHits.fetch_add(1, std::memory_order_relaxed); return 0; }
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
    logf("interior-test bypass list: %d return addresses", n);
}
bool install_it_hook() {
    uint8_t* target = (uint8_t*)(g_base + 0x4D9D7A0);
    const uint8_t exp[14] = {0x56, 0x48, 0x83, 0xEC, 0x30, 0x66, 0x85, 0xC9, 0x79, 0x0A, 0x31, 0xF6, 0x89, 0xF0};
    if (memcmp(target, exp, 14) != 0) { logf("interior test bytes differ; bypass not installed%s", taken_hint(target)); return false; }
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
    logf("interior test hooked at title+4d9d7a0 (12 bytes)");
    return true;
}
void dump_player(int n) {
    wchar_t path[MAX_PATH]; swprintf(path, MAX_PATH, L"%lsSprintJumpMantle-dump-%d.bin", g_dir, n);
    FILE* f = _wfopen(path, L"wb"); if (!f) return;
    auto put = [&](uint32_t tag, uintptr_t a, uint32_t sz) {
        if (!a) return;
        MEMORY_BASIC_INFORMATION mi;
        if (!VirtualQuery((void*)a, &mi, sizeof mi) || mi.State != MEM_COMMIT) return;
        if (a + sz > (uintptr_t)mi.BaseAddress + mi.RegionSize) sz = (uint32_t)((uintptr_t)mi.BaseAddress + mi.RegionSize - a);
        fwrite(&tag, 4, 1, f); fwrite(&sz, 4, 1, f); uint64_t aa = a; fwrite(&aa, 8, 1, f); fwrite((const void*)a, 1, sz, f);
    };
    uintptr_t tbl = *(volatile uintptr_t*)(g_base + 0xABBEED8), P = *(volatile uintptr_t*)(g_base + 0xABBEEE8);
    uint32_t stride = *(volatile uint32_t*)(g_base + 0xABBEECC), ei = g_playerHandle.load() & 0x1FFFF;
    for (uint32_t s = 0; s < stride && s < 0x60; ++s) {
        uint16_t idx = *(volatile uint16_t*)(tbl + 2 * (stride * ei + s));
        if (idx == 0xFFFF) continue;
        uintptr_t b = *(volatile uintptr_t*)(P + s * 0x10), sz = *(volatile uintptr_t*)(P + s * 0x10 + 8);
        if (b && sz && sz <= 0x8000) put(s, b + idx * sz, (uint32_t)sz);
    }
    uintptr_t ped = g_playerPed.load();
    put(0x100, ped, 0x600);
    uintptr_t c51 = player_comp(0x33);
    if (c51) { put(0x101, *(const uintptr_t*)(c51 + 0x1078), 0x400); put(0x102, *(const uintptr_t*)(c51 + 0x1080), 0x80); }
    fclose(f);
    logf("dumped player components to SprintJumpMantle-dump-%d.bin", n);
}
// ---- locomotion tuning ------------------------------------------------------------------------
using LocoFn = uint64_t (*)(void*, void*, uint64_t, uint64_t);
LocoFn g_locoTramp = nullptr;
std::atomic<uint32_t> g_locoHits{0};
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
            if (*(const uint32_t*)p == 0xC64C984Fu && *(const uint32_t*)(p + 0x40) == 0x40400000u) { logf("found sprint tuning %llx by scan", (unsigned long long)p); return p; }
        a = re;
    }
    logf("sprint tuning not found by scan");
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
            if (g) { remember_tuning((uintptr_t)comp,t,g); tuning = (void*)g; a3 = 0; g_locoHits++; }
        }
    }
    return g_locoTramp(comp, tuning, a3, a4);
}
const uint8_t kLoco[14] = {0x41, 0x57, 0x41, 0x56, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53, 0x48, 0x83, 0xEC, 0x60};
bool install_loco_hook() {
    uint8_t* target = (uint8_t*)(g_base + 0x863EA0);
    if (memcmp(target, kLoco, 14) != 0) { logf("locomotion tuning bytes differ; not installed%s", taken_hint(target)); return false; }
    uint8_t* t = (uint8_t*)VirtualAlloc(nullptr, 64, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    memcpy(t, target, 14); t[14] = 0xFF; t[15] = 0x25; *(uint32_t*)(t + 16) = 0; *(uint64_t*)(t + 20) = (uint64_t)(target + 14);
    FlushInstructionCache(GetCurrentProcess(), t, 64); g_locoTramp = (LocoFn)t;
    uint8_t jmp[14]; jmp[0] = 0xFF; jmp[1] = 0x25; *(uint32_t*)(jmp + 2) = 0; *(uint64_t*)(jmp + 6) = (uint64_t)&loco_hook;
    DWORD old; VirtualProtect(target, 14, PAGE_EXECUTE_READWRITE, &old); save_orig(target, 14); memcpy(target, jmp, 14); VirtualProtect(target, 14, old, &old);
    FlushInstructionCache(GetCurrentProcess(), target, 14);
    logf("locomotion tuning hook installed at title+863ea0");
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
    logf("applying sprint locomotion tuning %llx (was %llx, max %.1f)", (unsigned long long)g, (unsigned long long)cur, tuning_max(cur));
    remember_tuning(c34,cur,g);
    g_locoTramp((void*)c34, (void*)g, 0, 0);
}
// ---- zone log (diagnostic) ----------------------------------------------------------------------
using ZFn = uint64_t (*)(uint32_t, void**, uint32_t);
ZFn g_zTramp = nullptr;
std::atomic<bool> g_zWin{false};
struct ZEnt { std::atomic<uint64_t> key; uint64_t arr; uint32_t type, n, found, cnt; uint64_t caller; uint32_t types[8]; int nt; };
const int kZ = 1024;
ZEnt g_z[kZ];
std::atomic<uint32_t> g_zOverflow{0};
const uint32_t kHideTypes[] = {0, 0xA3};
const int kHideN = sizeof(kHideTypes) / sizeof(kHideTypes[0]);
std::atomic<int> g_hide{1};   // 0xA3 hidden by default (penthouse sprint)
// weapons test: extra zone types found only near the home tower's doors (Ctrl+F5 cycles, diagnostics)
const uint32_t kWeapTypes[] = {0, 0x2D, 0x8C, 0xB9, 0x75, 0x8E, 0x91, 0xA0, 0xB3, 0xFFFFFFFF};
const int kWeapN = sizeof(kWeapTypes) / sizeof(kWeapTypes[0]);
std::atomic<int> g_hideW{0};
std::atomic<uint32_t> g_hideHits{0};
bool hidden_type(uint32_t type) {
    if (!g_active.load(std::memory_order_relaxed)) return false;
    if (g_hide.load(std::memory_order_relaxed) && type == 0xA3) return true;
    if (g_weaponsOn && type == 0x8C) return true;   // 1.1.2: the home tower's no-weapons zones
    int w = g_hideW.load(std::memory_order_relaxed);
    if (!w) return false;
    if (kWeapTypes[w] == 0xFFFFFFFF) { for (int i = 1; i < kWeapN - 1; ++i) if (kWeapTypes[i] == type) return true; return false; }
    return kWeapTypes[w] == type;
}
uint64_t zone_hook(uint32_t count, void** arr, uint32_t type) {
    if (hidden_type(type)) { g_hideHits.fetch_add(1, std::memory_order_relaxed); return 0; }
    uint64_t r = g_zTramp(count, arr, type);
    if (g_zWin.load(std::memory_order_relaxed) && arr && count) {
        uint64_t key = ((uint64_t)(uintptr_t)arr << 16) ^ type;
        if (!key) key = 1;
        uint32_t h = (uint32_t)((key >> 3) * 2654435761u) % kZ;
        for (int k = 0; k < kZ; ++k) {
            ZEnt& e = g_z[(h + k) % kZ];
            uint64_t cur = e.key.load(std::memory_order_acquire);
            if (cur == key) { e.cnt++; if (r) e.found++; return r; }
            if (cur == 0) {
                uint64_t z = 0;
                if (!e.key.compare_exchange_strong(z, key)) { if (z == key) { e.cnt++; if (r) e.found++; return r; } continue; }
                e.arr = (uint64_t)(uintptr_t)arr; e.type = type; e.n = count; e.cnt = 1; e.found = r ? 1 : 0;
                e.caller = (uint64_t)SJM_RETURN_ADDRESS() - g_base; e.nt = 0;
                uintptr_t stub = g_base + 0x53E3EA0;
                for (uint32_t i = 0; i < count && e.nt < 8; ++i) {
                    void* c = arr[i]; if (!c) continue;
                    uintptr_t f = *(const uintptr_t*)(*(const uintptr_t*)c + 0x20);
                    e.types[e.nt++] = (f == stub) ? 0x9C : ((uint32_t (*)(void*))f)(c);
                }
                return r;
            }
        }
        g_zOverflow++;
    }
    return r;
}
void dump_zones() {
    logf("zone log: volumes searched in this window (arr | types in volume | asked type -> found/calls | caller):");
    int n = 0;
    for (int i = 0; i < kZ; ++i) {
        ZEnt& e = g_z[i]; if (!e.key.load()) continue;
        char tb[96]; int l = 0;
        for (int k = 0; k < e.nt; ++k) l += snprintf(tb + l, sizeof tb - l, "%s%x", k ? "," : "", e.types[k]);
        logf("   %llx | %s | %x -> %u/%u | %llx", (unsigned long long)e.arr, tb, e.type, e.found, e.cnt, (unsigned long long)e.caller);
        ++n;
    }
    logf("   (%d entries, %u overflow)", n, g_zOverflow.exchange(0));
    for (int i = 0; i < kZ; ++i) g_z[i].key.store(0);
}
bool install_zone_hook() {
    uint8_t* target = (uint8_t*)(g_base + 0x4F93D60);
    const uint8_t exp[15] = {0x41, 0x57, 0x41, 0x56, 0x41, 0x54, 0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x28, 0x85, 0xC9};
    if (memcmp(target, exp, 15) != 0) { logf("zone lookup bytes differ; zone log not installed%s", taken_hint(target)); return false; }
    uint8_t* t = (uint8_t*)VirtualAlloc(nullptr, 64, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    memcpy(t, target, 15); t[15] = 0xFF; t[16] = 0x25; *(uint32_t*)(t + 17) = 0; *(uint64_t*)(t + 21) = (uint64_t)(target + 15);
    FlushInstructionCache(GetCurrentProcess(), t, 64); g_zTramp = (ZFn)t;
    uint8_t jmp[15]; memset(jmp, 0x90, 15); jmp[0] = 0xFF; jmp[1] = 0x25; *(uint32_t*)(jmp + 2) = 0; *(uint64_t*)(jmp + 6) = (uint64_t)&zone_hook;
    DWORD old; VirtualProtect(target, 15, PAGE_EXECUTE_READWRITE, &old); save_orig(target, 15); memcpy(target, jmp, 15); VirtualProtect(target, 15, old, &old);
    FlushInstructionCache(GetCurrentProcess(), target, 15);
    logf("zone log hook installed at title+4f93d60 (Ctrl+F11)");
    return true;
}
// ---- 0x66 zone ---------------------------------------------------------------------------------
using Z66Fn = uint64_t (*)(void*);
Z66Fn g_z66Tramp = nullptr;
std::atomic<bool> g_z66On{true};
std::atomic<uint32_t> g_z66Hits{0};
uint64_t z66_hook(void* ped) {
    uint64_t r = g_z66Tramp(ped);
    if ((r & 0xFF) && g_z66On.load(std::memory_order_relaxed) && g_active.load(std::memory_order_relaxed) &&
        (uintptr_t)ped == g_playerPed.load(std::memory_order_relaxed)) { g_z66Hits++; return 0; }
    return r;
}
bool install_z66_hook() {
    uint8_t* target = (uint8_t*)(g_base + 0xB41F40);
    const uint8_t exp[16] = {0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x40, 0x8B, 0xB9, 0x9C, 0x00, 0x00, 0x00, 0x48, 0x89, 0xCE};
    if (memcmp(target, exp, 16) != 0) { logf("0x66-zone check bytes differ; not installed%s", taken_hint(target)); return false; }
    uint8_t* t = (uint8_t*)VirtualAlloc(nullptr, 64, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    memcpy(t, target, 16); t[16] = 0xFF; t[17] = 0x25; *(uint32_t*)(t + 18) = 0; *(uint64_t*)(t + 22) = (uint64_t)(target + 16);
    FlushInstructionCache(GetCurrentProcess(), t, 64); g_z66Tramp = (Z66Fn)t;
    uint8_t jmp[16]; memset(jmp, 0x90, 16); jmp[0] = 0xFF; jmp[1] = 0x25; *(uint32_t*)(jmp + 2) = 0; *(uint64_t*)(jmp + 6) = (uint64_t)&z66_hook;
    DWORD old; VirtualProtect(target, 16, PAGE_EXECUTE_READWRITE, &old); save_orig(target, 16); memcpy(target, jmp, 16); VirtualProtect(target, 16, old, &old);
    FlushInstructionCache(GetCurrentProcess(), target, 16);
    logf("0x66-zone check hooked at title+b41f40");
    return true;
}
const bool kDiagnostics = false;   // release build: diagnostic hotkeys and per-3-second stats off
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
    unsigned words=0;bool flags=false,cap=false,tuned=false,intent=false;
    if(motion){
        UndoGuard lock;
        if(forced.owner==motion+0x1730)
            intent=forced.restore(forced.owner,*(volatile uint8_t*)(forced.owner+0x441));
    }
    if(rec && rec==u.record){
        for(int i=0;i<(g_streetMode?7:3);++i)
            words+=u.rules[i].undo(*(volatile uint32_t*)(rec+ruleOffsets[i]));
    }
    if(motion && motion==u.motion)
        flags=u.flags.undo(*(volatile uint32_t*)(motion+0x16c));
    if(motion && motion==u.capOwner && u.capEnabled &&
       !*(volatile uint8_t*)(motion+0x1628) &&
       *(volatile uint32_t*)(motion+0x162c)==u.capValue){
        *(volatile uint8_t*)(motion+0x1628)=u.capEnabled;
        cap=true;
    }
    if(loco && loco==u.tuningOwner && g_locoTramp && is_player_comp((void*)loco) &&
       !*(const uintptr_t*)(loco+0x128) && *(const uintptr_t*)(loco+0x138)==u.modTune &&
       readable_mem(u.gameTune,0x44) && *(const uint32_t*)u.gameTune==u.tuneId){
        g_locoTramp((void*)loco,(void*)u.gameTune,0,0);
        tuned=*(const uintptr_t*)(loco+0x138)==u.gameTune;
    }
    logf("toggle-off restore: rules=%u motion=%d jump/mantle=%d cap=%d tuning=%d",words,int(flags),int(intent),int(cap),int(tuned));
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
Story lastStory=Story::Unknown;
void script_frame() {
    static bool lastIn=false;
    static uintptr_t lastRec=0;
    static Settings outside{};
    static bool haveOutside=false;
    static DWORD lastSec=GetTickCount(),writes=0,fought=0;
    {
        if (InterlockedExchange(&g_togglePressed, 0)) {
            g_enabled = !g_enabled;
            notify(!g_enabled ? "SprintJumpMantle: OFF" : (!missions && lastStory==Story::Mission) ? "SprintJumpMantle paused for the mission" : "SprintJumpMantle: ON");
            logf("toggled %s", g_enabled ? "on" : "off");
        }

        float p[3]{}; uintptr_t rec = 0;
        gear::Entity current{};
        bool have = player(p, &rec, &current);

        if (rec != lastRec) { logf("movement-settings record %llx", (unsigned long long)rec); lastRec = rec; }
        if (rec) g_playerRec = rec;
        if (rec) { uintptr_t c12 = player_comp(0x0C); g_metaStore = c12 ? c12 + 0x40 : 0; }
        const Zone* z = have ? zone_at(p) : nullptr;
        bool in = have && (g_everywhere || z);
        const auto story=readStory();
        if(story!=lastStory){
            logf("story mission %s",story==Story::Free?"not active":story==Story::Mission?"active":"unknown");
            if(g_enabled&&!missions && (lastStory!=Story::Unknown || story==Story::Mission))
                notify(story==Story::Free?"SprintJumpMantle active again":
                       story==Story::Mission?"SprintJumpMantle paused for the mission":"Waiting for mission status");
            lastStory=story;
        }
        toggle_movement(in,rec,permitted(story));
        filterMode(g_active.load());
        applyControls(current);
        mapSample(have?p:nullptr);
        if(have)apply_default_tuning();
        {   // one log line ~2 s after entering a zone, to confirm what the record looks like
            static DWORD enteredAt = 0; static bool logged = false;
            if (!g_active.load()) { enteredAt = 0; logged = false; }
            else if (!enteredAt) enteredAt = GetTickCount();
            else if (!logged && GetTickCount() - enteredAt > 2000 && rec) {
                uintptr_t c44l = player_comp(0x2C);
                logf("in zone (%s mode, weapons %s): record %08x %08x %08x, motion flags %08x", g_streetMode ? "street" : "mask", g_weaponsOn ? "on" : "off",
                     *(const uint32_t*)(rec + 0x18), *(const uint32_t*)(rec + 0x1C), *(const uint32_t*)(rec + 0x20),
                     c44l ? *(const uint32_t*)(c44l + 0x16C) : 0);
                logged = true;
            }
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
        if (rec) {
            Settings cur{*(const uint32_t*)(rec + 0x18), *(const uint32_t*)(rec + 0x1C), *(const uint32_t*)(rec + 0x20)};
            if (!in) {
                if (!haveOutside || cur.id != outside.id || cur.flags != outside.flags || cur.flags2 != outside.flags2)
                    logf("outside settings: id %08x flags %08x flags2 %08x", cur.id, cur.flags, cur.flags2);
                outside = cur; haveOutside = true;
                if (cur.id) { g_outId = cur.id; g_outFlags = cur.flags; g_outFlags2 = cur.flags2; g_haveOut = true; }
            }
        }
        if (in != lastIn) {
            logf("%s %s at %.2f %.2f %.2f", in ? "entered" : "left", in ? (g_everywhere ? "(everywhere)" : z->name) : "zone", p[0], p[1], p[2]);
            if (in && g_active) notify("SprintJumpMantle active");
            lastIn = in;
        }
        if (InterlockedExchange(&g_logPressed, 0) && have) {
            static int dumpN = 0; if (kDiagnostics) dump_player(++dumpN);
            logf("position %.2f %.2f %.2f (zone: %s) record %llx id %08x flags %08x flags2 %08x", p[0], p[1], p[2], z ? z->name : "none",
                 (unsigned long long)rec, rec ? *(const uint32_t*)(rec + 0x18) : 0, rec ? *(const uint32_t*)(rec + 0x1C) : 0, rec ? *(const uint32_t*)(rec + 0x20) : 0);
            char msg[160]; snprintf(msg, sizeof msg, "SprintJumpMantle: %.1f %.1f %.1f logged", p[0], p[1], p[2]);
            notify(msg);
        }
        DWORD now = GetTickCount();
        if (kDiagnostics && now - lastSec >= 3000) {
            uint32_t sk = g_skipped.exchange(0), kp = g_kept.exchange(0);
            int nn = g_nNewSkipped.exchange(0);
            for (int i = 0; i < nn && i < 16; ++i) {
                uintptr_t v = g_newSkipped[i].load();
                logf("skipping tower volume %llx (fields +0x14 %08x +0x24 %08x)", (unsigned long long)v, *(const uint32_t*)(v + 0x14), *(const uint32_t*)(v + 0x24));
            }
            if (sk || kp) logf("volume filter: skipped %u, kept %u (street volumes) in 3 s", sk, kp);
            uint32_t hh = g_hookHits.exchange(0);
            {
                char mb[400]; int ml = 0;
                for (auto& m : g_meta) { uint32_t h = m.hits.exchange(0); if (h) ml += snprintf(mb + ml, sizeof mb - ml, " %08x:%u", m.key, h); }
                if (ml) logf("metadata filter answers in 3 s:%s", mb);
            }
            uint32_t byh = g_byHits.exchange(0);
            if (byh) logf("interior-test bypass answered %u calls in 3 s", byh);
            uint32_t hh2 = g_hideHits.exchange(0);
            if (hh2) logf("hidden zone lookups: %u in 3 s", hh2);
            uint32_t zh = g_z66Hits.exchange(0);
            if (zh) logf("0x66-zone check answered 'no' %u times in 3 s", zh);
            uint32_t lh = g_locoHits.exchange(0);
            if (lh) logf("locomotion tuning: game's choice replaced %u times in 3 s", lh);
            uint32_t bh = g_bitsHits.exchange(0);
            if (bh) logf("interior free-movement bits set %u times in 3 s", bh);
            uint32_t ph = g_profHits.exchange(0);
            if (ph) logf("profile hook: replaced indoor profile %llx with street profile %llx (%u calls in 3 s)",
                         (unsigned long long)g_lastInProf.load(), (unsigned long long)g_lastDefProf.load(), ph);
            uint32_t rh = g_rebuildHits.exchange(0);
            if (rh) logf("rebuild hook: %u street-settings writes in 3 s (record now %08x %08x %08x, second set %08x %08x %08x %08x)", rh,
                         rec ? *(const uint32_t*)(rec + 0x18) : 0, rec ? *(const uint32_t*)(rec + 0x1C) : 0, rec ? *(const uint32_t*)(rec + 0x20) : 0,
                         rec ? *(const uint32_t*)(rec + 0x48) : 0, rec ? *(const uint32_t*)(rec + 0x4C) : 0, rec ? *(const uint32_t*)(rec + 0x50) : 0, rec ? *(const uint32_t*)(rec + 0x54) : 0);
            if (writes || hh) logf("override: %u script writes (%u undone by the game), %u writes at the apply hook in 3 s", writes, fought, hh);
            writes = 0; fought = 0; lastSec = now;
        }

    }
}

bool start_game(){
    vise_target_image_info_v1 image{};
    image.size=sizeof image;
    auto known=(uintptr_t)GetModuleHandleW(kModule);
    if(hostApi->target_image && hostApi->target_image(hostApi->ctx,&image)==VISE_OK){
        if(!image.base_address || image.image_size < 0xABBEEF0ull){
            logf("VISE target image too small for build 1.0.2.1");
            initialized=true;
            return false;
        }
        if(known && known!=image.base_address){logf("VISE image mismatch");initialized=true;return false;}
        g_base=image.base_address;
    }else g_base=known;
    if(!g_base)return false;
    if (memcmp((void*)(g_base + RVA_ENTITY_TO_PTR), kEntToPtr, 5) || memcmp((void*)(g_base + RVA_COMP33), kComp33, 6) ||
        memcmp((void*)(g_base + RVA_SETTINGS_USE), kSettingsUse, 8)) {
        logf("game bytes differ from build 1.0.2.1; idle (nothing patched)");
        return 0;
    }
    instanceGuard=CreateMutexW(nullptr,FALSE,L"Local\\VIFreeMove");
    if(!instanceGuard || GetLastError()==ERROR_ALREADY_EXISTS){
        if(instanceGuard){CloseHandle(instanceGuard);instanceGuard=nullptr;}
        logf("Another SprintJumpMantle instance is active or guard unavailable. No changes applied.");
        notify("SprintJumpMantle duplicate - remove the older ASI and restart");
        return false;
    }
    registerRules();
    if(g_gearOn && !removeId.id)logf("Gear filter unavailable, movement only");
    install_rebuild_hook();
    install_apply_hook();
    install_profile_hook();
    check_gates();
    load_bypass();
    install_it_hook();
    install_loco_hook();
    install_zone_hook();
    install_z66_hook();
    g_ready = true;
    logf("ready: Sprint, Jump, Mantle, Weapons, Gear Everywhere 2.0.0 (VISE reconstruction), base %llx", (unsigned long long)g_base);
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
        logf("VISE natives available");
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
    *info={sizeof(*info),VISE_ABI_MAJOR,VISE_ABI_MINOR,view("SprintJumpMantle"),view("2.0.0"),view("timmyty")};
    // Acquire the gameplay guard only after matching the title.
    hostApi=host;
    auto status=host->register_tick(host->ctx,tick,nullptr,&tickId);
    if(status!=VISE_OK){
        hostApi=nullptr;
        return status;
    }
    InitializeCriticalSection(&g_cs);
    InitializeCriticalSection(&rulesLock);
    GetModuleFileNameW(g_self,g_dir,MAX_PATH);
    wchar_t* slash=wcsrchr(g_dir,L'\\');if(slash)slash[1]=0;
    wchar_t path[MAX_PATH]{};
    swprintf(path,MAX_PATH,L"%lsSprintJumpMantle.log",g_dir);
    g_log=_wfopen(path,L"w");
    load_config();
    if(logRules){
        swprintf(path,MAX_PATH,L"%lsSprintJumpMantle-rules.log",g_dir);
        rulesLog=_wfopen(path,L"a");
    }
    swprintf(path,MAX_PATH,L"%lsSprintJumpMantle-map.log",g_dir);
    mapLog=_wfopen(path,L"a");
    // Capture restrictions applied during loading, before the first playable frame.
    registerRules();
    if(host->register_key && host->unregister_key &&
       host->register_key(host->ctx,on_key,nullptr,&keyId)!=VISE_OK)keyId={};
    if(g_notifyOn && host->register_hud && host->unregister_hud &&
       host->register_hud(host->ctx,render,nullptr,&hudId)!=VISE_OK)hudId={};
    logf("SprintJumpMantle 2.0.0 reconstruction VISE %u.%u, keyboard=%s HUD=%s gear=%d weapons=%d missions=%d controls=%d weapon-selection=%d blocked keys=%zu, waiting for natives",
        host->abi_major,host->abi_minor,keyId.id?"VISE":"poll",hudId.id?"on":"off",int(g_gearOn),int(g_weaponsOn),int(missions),int(controls),int(weaponSelection),filter.nkeys);
    if(host->log)host->log(host->ctx,VISE_LOG_INFO,view("SprintJumpMantle 2.0.0 initialized for VISE"));
    return VISE_OK;
}

VISE_PLUGIN_SHUTDOWN(const vise_host_api_v1* host){
    if(!hostApi || host!=hostApi)return;
    host->unregister_tick(host->ctx,tickId);
    if(keyId.id)host->unregister_key(host->ctx,keyId);
    if(hudId.id)host->unregister_hud(host->ctx,hudId);
    g_enabled=false;
    stopRules();
    g_active=false;
    if(g_ready.exchange(false)){
        set_sprint_patch(false);
        restore_all_patches();
    }
    logf("VISE shutdown");
    if(g_log){fclose(g_log);g_log=nullptr;}
    DeleteCriticalSection(&rulesLock);
    DeleteCriticalSection(&g_cs);
    if(instanceGuard){CloseHandle(instanceGuard);instanceGuard=nullptr;}
    hostApi=nullptr;live=initialized=false;g_base=0;
    tickId={};hudId={};keyId={};lastStory=Story::Unknown;g_zones.clear();
}
