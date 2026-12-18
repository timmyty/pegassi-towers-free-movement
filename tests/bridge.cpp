// Offline simulation of the VISE calls used by the merged script.
#include "../src/SprintJumpMantle.cpp"
#include <cassert>
namespace {
unsigned raw,testButtons,writes;
bool restoring,badResult=false,failRestore=false;
vise_status_t VISE_CALL mock(void*,uint64_t op,vise_native_ctx_v1* c){
    assert(c->size==sizeof *c);
    auto args=c->args;auto ret=c->returns;auto n=c->arg_count;
    c->return_count=1;
    if(op==N_PLAYER_PED_ID){
        assert(!n);ret[0]=11;ret[1]=22;c->return_count=badResult?1:2;return VISE_OK;
    }
    if(op==N_GET_ENTITY_COORDS){
        assert(n==3&&args[0]==11&&args[1]==22&&args[2]==0);
        float xyz[]={3,-945,185};memcpy(ret,xyz,sizeof xyz);c->return_count=2;return VISE_OK;
    }
    if(op==0xA89B909E4BE89767ull){
        assert(n==2&&args[0]==11&&args[1]==22);ret[0]=raw;
    }else if(op==0x582C0998B0981713ull){assert(n==0);ret[0]=3000;}
    else{
        assert(op==(restoring?0xb08642659114809dull:0x98681d8aad9781c2ull));
        assert(args[0]==0x4017164c&&args[1]==(writes%2?0xff04a867u:0xde5b19a5u));
        assert(n==(restoring?3u:2u));
        if(restoring)assert(args[2]==1);
        ++writes;
        if(failRestore)return VISE_ERR_UNAVAILABLE;
    }
    return VISE_OK;
}
DWORD WINAPI pad_mock(DWORD slot,XINPUT_STATE* p) noexcept{
    if(slot!=1)return ERROR_DEVICE_NOT_CONNECTED;
    p->Gamepad.wButtons=WORD(testButtons);return ERROR_SUCCESS;
}
}
int main(){
    vise_host_api_v1 h{};vise_plugin_info_v1 info{};
    assert(vise_plugin_init(&h,&info)==VISE_ERR_ABI_MISMATCH);
    h.invoke_native=mock;hostApi=&h;readPad=pad_mock;
    float xyz[3]{};uintptr_t rec=0;gear::Entity e{};
    badResult=true;assert(!player(xyz,&rec,&e)&&!e.valid());
    badResult=false;assert(player(xyz,&rec,&e)&&e.a==11&&e.b==22&&xyz[2]==185&&xyz[1]==-945);
    on_key(nullptr,VK_F9,1,VISE_KEY_MOD_REPEAT|VISE_KEY_MOD_CTRL);assert(!g_togglePressed);
    on_key(nullptr,VK_F9,1,0);assert(!g_togglePressed&&!g_logPressed);              // plain F9: nothing
    on_key(nullptr,VK_F9,1,VISE_KEY_MOD_CTRL|VISE_KEY_MOD_SHIFT);assert(g_logPressed&&!g_togglePressed);
    on_key(nullptr,VK_F9,1,VISE_KEY_MOD_CTRL);assert(g_togglePressed);

    g_ready=true;
    for(unsigned id:{432385u,395777u,0u}){
        gear::Window w{};
        float pos[]={-21.76f,-925.53f,id==432385?9.67f:184.36f};
        raw=id;testButtons=256;writes=0;restoring=false;g_enabled=true;
        auto step=[&](){update_gear(w,{11,22},pos);};
        g_gearOn=false;step();assert(!w.active&&writes==0);
        g_gearOn=true;step();assert(w.active&&writes==2);   // beta.3: cleared on entry, no LB wait
        step();assert(writes==2);                            // LB still held, no new press
        Sleep(510);step();assert(writes==4);                 // 500 ms refresh
        restoring=true;g_enabled=false;failRestore=true;step();assert(w.active);
        failRestore=false;step();step();assert(!w.active&&writes==8);
        g_enabled=true;raw=0;pos[2]=9.67f;step();assert(!w.active&&writes==8);
    }
    puts("Merged VISE bridge: disabled Gear, clear on entry, 500 ms refresh, native arguments, F6 restore and street exclusions passed");
}
