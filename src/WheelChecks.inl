// Filter only the script-facing boolean result during a held wheel selection.
// Do not change swimming, seat state, physics, or calls originating in other plugins.
namespace wheel {
struct Call {uint64_t* args;uint64_t* result;int count;};
struct Hook {void* orig=nullptr;vise_handle_t id{};};
Hook hooks[6];
std::atomic_bool gearWheel{false};
std::atomic<unsigned> mask{0};
std::atomic<uint64_t> a{0},b{0},expiry{0};
void publish(Entity e,unsigned mode){
    mask.store(0);
    if(!mode)return;
    a=e.a;b=e.b;expiry=GetTickCount64()+150;
    mask.store(mode);
}
bool eligible(unsigned i,Call* c,uintptr_t from){
    if((i>=4&&!gearWheel.load())||!(mask.load()&(i<2||i>=4?1u:2u))||!g_active.load()||
       from<g_base+0x1000||from>=g_base+0x5f40000||
       !c||c->count<0||!c->args||!c->result||!(*c->result&255)||
       GetTickCount64()>expiry.load())return false;
    return c->args[0]==a.load()&&c->args[1]==b.load();
}
template<unsigned I> void detour(Call* c){
    auto caller=reinterpret_cast<uintptr_t>(SJM_RETURN_ADDRESS());
    auto& h=hooks[I];
    const bool check=mask.load()&&c&&c->count>=0&&c->args&&c->result;
    uint64_t args[2]{};
    if(check)memcpy(args,c->args,sizeof args);
    reinterpret_cast<void(*)(Call*)>(h.orig)(c);
    if(!check)return;
    Call snapshot{args,c->result,c->count};
    if(eligible(I,&snapshot,caller)){
        *c->result=0;
    }
}
#include "GearWheel.inl"
void attach(){
    if(!wheelChecks||!hostApi->register_hook||!hostApi->unregister_hook)return;
    prompts::attach();
    static constexpr uint8_t swim[]={0x56,0x48,0x83,0xec,0x30,0x83,0x79,0x10,0,0x48,0x89,0xce,0x78,0x56};
    static constexpr uint8_t vehicle[]={0x56,0x57,0x48,0x83,0xec,0x38,0x83,0x79,0x10,0,0x48,0x89,0xce,0x78};
    static constexpr uint8_t water[]={0x56,0x57,0x48,0x83,0xec,0x38,0x83,0x79,0x10,0,0x48,0x89,0xce,0x78,0x3c};
    constexpr unsigned offsets[]={0x4bd1a30,0x4bd1ab0,0x4bf5e90,0x4bf6260,0x3c0e0a0,0x3c0e040};
    void* fns[]={(void*)&detour<0>,(void*)&detour<1>,(void*)&detour<2>,(void*)&detour<3>,(void*)&detour<4>,(void*)&detour<5>};
    for(unsigned i=0;i<6;i++){
        if(!(i<2?waterMode:i<4?vehicleMode:waterMode&&g_gearOn))continue;
        auto& h=hooks[i];
        if(h.id.id)continue;
        vise_hook_desc_v1 d{sizeof d,0,offsets[i],fns[i],&h.orig,i<2?swim:i<4?vehicle:water,14,0};
        auto status=hostApi->register_hook(hostApi->ctx,&d,&h.id);
        if(status!=VISE_OK)h.id={};

    }
}
void detach(){
    prompts::scope=0;
    if(prompts::listener.id.id)hostApi->unregister_hook(hostApi->ctx,prompts::listener.id);
    prompts::listener.id={};
    mask=0;
    for(auto& h:hooks)if(h.id.id){hostApi->unregister_hook(hostApi->ctx,h.id);h.id={};}
}
bool padButtons(WORD buttons){
    static auto get=[](){
        auto dll=GetModuleHandleW(L"xinput1_4.dll");
        return dll?reinterpret_cast<DWORD(WINAPI*)(DWORD,XINPUT_STATE*)>(
            GetProcAddress(dll,"XInputGetState")):nullptr;
    }();
    // Avoid polling disconnected controllers on every gameplay tick.
    static ULONGLONG retry[4]{};
    auto now=GetTickCount64();
    if(get)for(unsigned i=0;i<4;i++){
        if(now<retry[i])continue;
        XINPUT_STATE s{};
        if(get(i,&s)!=ERROR_SUCCESS){retry[i]=now+500;continue;}
        if((s.Gamepad.wButtons&buttons)==buttons)return true;
    }
    return false;
}
bool held(){return (GetAsyncKeyState(VK_TAB)&0x8000)||padButtons(XINPUT_GAMEPAD_LEFT_SHOULDER);}
#include "Wardrobe.inl"
unsigned previous=0,releaseMode=0;
ULONGLONG release=0;
void reset(){wear={};prompts::scope=0;prompts::flush(true);previous=releaseMode=0;release=0;publish({},0);}
bool follow(unsigned mode,ULONGLONG now){return mode&&mode==releaseMode&&now<release;}
void refresh(Entity e,unsigned mode,bool active,bool use=false,bool rod=false){
    bool down=wheelChecks&&active&&(held()||(read(pressed,0u,0xac4bd4f1u)&255)||(read(pressed,0u,0x1f6d95e5u)&255));
    unsigned state=down?mode+1:0;
    auto now=GetTickCount64();
    if(!active||!wheelChecks||mode!=releaseMode)release=0;
    if(down){releaseMode=mode;release=now+1900;}
    prompts::scope=0;
    if(g_gearOn&&waterMode&&wheelChecks&&active&&mode<2&&(down||(mode==1&&follow(mode,now)&&release-now>1650))){
        prompts::expires=now+150;
        prompts::scope=mode+1;
    }
    if(down&&!previous)prompts::accessoryItem=0;
    if(active&&g_gearOn&&waterMode&&wheelChecks&&mode<2){
        auto focus=prompts::accessoryItem.load();
        if(focus!=prompts::focusItem.load()||now-prompts::focusAt.load()>5000)focus=0;
        wear.tick(e,down,mode==1,focus,prompts::accessoryCategory.load(),
            down&&padButtons(XINPUT_GAMEPAD_LEFT_SHOULDER|XINPUT_GAMEPAD_A),now);
    }else wear={};
    bool accessory=prompts::accessoryItem.load()&&mode==1&&active&&g_gearOn&&waterMode&&wheelChecks&&
        (down||follow(mode,now));
    gearWheel=(down&&mode==1&&g_gearOn&&waterMode)||accessory;
    if(accessory&&controls){
        vise_native_ctx_v1 ctx{};
        for(auto id:{0xb73bca77u,0xf19be385u,0xb28318c0u,0xb38b30fbu,0xb9e15b6eu,0x733901f3u,0x8ec57d08u})
            invoke(ctx,enable,0,0u,id,1u);
    }
    bool live=active&&wheelChecks&&mode==1&&!rod&&use;
    bool watch=down||follow(mode,now)||(!mode&&release&&now<release);
    bool ended=release&&now>=release;
    equip::promptsWater=mode==1&&(watch||live);
    if(ended)release=0;
    previous=state;
    unsigned phase=0;

    if(wheelChecks&&active&&(waterMode||vehicleMode)){
        if((follow(mode,now)&&(!rod||down))||live)phase=2;
        else if(!mode)phase=1; // learn on foot even when the wheel is closed
    }
    equip::ownerA=e.a;equip::ownerB=e.b;
    equip::scope(phase);
    publish(e,(down||live||accessory||(!rod&&follow(mode,now)&&release-now>1500))?mode:0);
}
}
