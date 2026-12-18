// Offline simulation of the ViceHook calls used by the merged script.
#include "../src/SprintJumpMantle.cpp"
#include <cassert>
namespace {
uint64_t op, args[8], ret[4];
unsigned n, raw, buttons, writes;
bool restoring;
void init_mock(uint64_t h){op=h;n=0;}
void push_mock(uint64_t value){assert(n<8);args[n++]=value;}
uint64_t* call_mock(){
    if(op==0xA89B909E4BE89767ull){
        assert(n==2&&args[0]==11&&args[1]==22);ret[0]=raw;
    }else if(op==0x582C0998B0981713ull){assert(n==0);ret[0]=3000;}
    else{
        assert(op==(restoring?0xb08642659114809dull:0x98681d8aad9781c2ull));
        assert(args[0]==0x4017164c&&args[1]==(writes%2?0xff04a867u:0xde5b19a5u));
        assert(n==(restoring?3u:2u));
        if(restoring)assert(args[2]==1);
        ++writes;
    }
    return ret;
}
BOOL pad_mock(ControllerState* p){p->buttons=WORD(buttons);return TRUE;}
}
int main(){
    vhInit=init_mock;vhPush=push_mock;vhCall=call_mock;vhPad=pad_mock;
    g_ready=true;
    for(unsigned id:{432385u,395777u,0u}){
        gear::Window w{};
        float pos[]={-21.76f,-925.53f,id==432385?9.67f:184.36f};
        raw=id;buttons=256;writes=0;restoring=false;g_enabled=true;
        auto step=[&](){update_gear(w,{11,22},pos);};
        g_gearOn=false;step();assert(!w.heldSince);
        g_gearOn=true;step();assert(w.heldSince&&writes==0);
        Sleep(155);step();assert(writes==2);
        restoring=true;g_enabled=false;step();step();assert(writes==4);
        g_enabled=true;raw=0;pos[2]=9.67f;step();assert(!w.active&&!w.heldSince);
    }
    puts("Merged ViceHook bridge: pad input, disabled Gear, native arguments, F6 and street exclusions passed");
}
