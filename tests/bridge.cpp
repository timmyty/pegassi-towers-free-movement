#include "../src/SprintJumpMantle.cpp"
#include <cassert>
namespace {
int mission=0,weapon=1,enables=0,actions=0;
vise_status_t VISE_CALL mock(void*,uint64_t hash,vise_native_ctx_v1* c){
    const auto* a=c->args;
    c->return_count=1;
    switch(hash){
        case 0x5649534553544f02ull:
            assert(!c->arg_count);
            if(mission<0)return VISE_ERR_UNAVAILABLE;
            c->returns[0]=mission;break;
        case 0x1dcc2c16feaff6bfull:
        case 0xf3ec1be581569450ull:
            assert(c->arg_count==2&&a[0]==11&&a[1]==22);
            if(hash==0x1dcc2c16feaff6bfull)c->returns[0]=weapon;
            else ++enables;
            break;
        case 0xa29b3eaacaeddfdaull:
            assert(c->arg_count==3&&a[0]==0&&a[2]==1);
            assert(a[1]==(actions%2?0xd9d0e1c0u:0x8ffc75d6u));++actions;break;
        default:assert(false);
    }
    return VISE_OK;
}
int hooks=0,unhooks=0,adds=0,drops=0;
uint64_t put(uint32_t,uint32_t,uint32_t){return ++adds;}
uint64_t drop(uint32_t,uint32_t){return ++drops;}
vise_status_t VISE_CALL target(void*,vise_target_image_info_v1* i){
    i->base_address=0x10000;i->image_size=0x10000000;return VISE_OK;
}
vise_status_t VISE_CALL reg(void*,const vise_hook_desc_v1* d,vise_handle_t* id){
    const bool first=d->target_rva==0x2a1dfc0;
    assert(first||d->target_rva==0x2a1f2f0);
    assert(d->expected_len==(first?19:16));
    *d->original=first?(void*)&put:(void*)&drop;
    id->id=++hooks;return VISE_OK;
}
vise_status_t VISE_CALL unreg(void*,vise_handle_t){++unhooks;return VISE_OK;}
float pixels=0;int boxes=0;
void VISE_CALL measure(void*,vise_str_view_t t,float px,int32_t weight,float* w,float* h){
    assert(weight==VISE_TEXT_WEIGHT_REGULAR);*w=px*float(t.len)*.5f;*h=px;
}
void VISE_CALL draw(void*,float,float,vise_str_view_t,float px,int32_t weight,float,float,float,float,int32_t){
    assert(weight==VISE_TEXT_WEIGHT_REGULAR);pixels=px;
}
void VISE_CALL box(void*,float x,float y,float w,float h,float,float,float,float,float rounding){
    assert(x>=0&&y>=0&&w>0&&h>0&&rounding>=0);++boxes;
}
}
int main(){
    SetErrorMode(SEM_NOGPFAULTERRORBOX);
    vise_host_api_v1 api{};
    api.target_image=target;api.register_hook=reg;api.unregister_hook=unreg;
    hostApi=&api;api.invoke_native=mock;
    InitializeCriticalSection(&rulesLock);
    registerRules();registerRules();assert(hooks==2);
    constexpr unsigned key=0xde5b19a5;
    ruleAdd(1,key,1);assert(adds==1);
    filterMode(true);assert(drops==1);
    ruleAdd(2,key,1);ruleRemove(1,key);
    filterMode(false);assert(adds==2&&drops==2);
    filterMode(true);assert(drops==3);
    stopRules();assert(unhooks==2&&adds==3);
    DeleteCriticalSection(&rulesLock);
    assert(permitted(readStory()));
    mission=1;assert(!permitted(readStory()));
    missions=true;assert(permitted(readStory()));
    missions=false;mission=-1;assert(!permitted(readStory()));
    mission=0;assert(permitted(readStory()));
    // A synthetic empty component table lets the real pause path run
    // without reading or patching a game process.
    std::vector<uint32_t> fake((0xABBEEF0-RVA_ENGINE_SPRINT_MASK)/4+8);
    g_base=reinterpret_cast<uintptr_t>(fake.data())-RVA_ENGINE_SPRINT_MASK;
    g_ready=true;
    alignas(16) uint32_t words[24]{};
    auto record=reinterpret_cast<uintptr_t>(words);
    words[7]=0x21186e;
    toggle_movement(true,record,permitted(readStory()));
    fix_record(record,true);
    assert(g_active&&words[7]!=0x21186e);
    mission=1;
    toggle_movement(true,record,permitted(readStory()));
    assert(!g_active&&words[7]==0x21186e);
    mission=0;
    toggle_movement(true,record,permitted(readStory()));
    assert(g_active);
    toggle_movement(false,record,true);
    assert(!g_active);
    applyControls({11,22});assert(!enables&&!actions);
    g_active=true;applyControls({11,22});assert(enables==1&&actions==2);
    weapon=0;applyControls({11,22});assert(enables==1&&actions==4);
    weapon=1;controls=false;weaponSelection=false;applyControls({11,22});
    assert(enables==1&&actions==4);
    on_key(nullptr,VK_F9,1,0);assert(!g_togglePressed);
    on_key(nullptr,VK_F9,1,VISE_KEY_MOD_CTRL|VISE_KEY_MOD_SHIFT);assert(!g_togglePressed);
    on_key(nullptr,VK_F9,1,VISE_KEY_MOD_CTRL);assert(g_togglePressed);
    vise_draw_api_v1 ui{};ui.size=sizeof ui;
    ui.viewport_width=1920;ui.viewport_height=1080;
    ui.draw_text_px=draw;ui.measure_text_px=measure;ui.draw_rect=box;
    ui.draw_text=[](void*,float,float,vise_str_view_t,float,float,float,float,float,int32_t){assert(false);};
    // 2.1.2: the notice box of ViceHook, a panel and its accent bar. Text is .019 of the height.
    notify("Test");render(nullptr,&ui);
    assert(boxes==2&&fabsf(pixels-20.52f)<.01f&&expiry>GetTickCount64()+notificationMs-500);
    notificationSize=1.5f;render(nullptr,&ui);assert(boxes==4&&fabsf(pixels-30.78f)<.01f);
    expiry=0;render(nullptr,&ui);assert(boxes==4);
    puts("VISE bridge passed: rule hooks, missions, weapons, controls, shortcuts and HUD.");
}
