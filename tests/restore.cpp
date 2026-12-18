#include "../src/SprintJumpMantle.cpp"
#include <cassert>
namespace {
int calls=0;
uint64_t tune(void* obj,void* value,uint64_t,uint64_t){
    ++calls;*(uintptr_t*)((uintptr_t)obj+0x138)=(uintptr_t)value;return 0;
}
}
int main(){
    for(unsigned i=0;i<256;++i){
        uint8_t bits=uint8_t(i);
        forced.allow(10,bits);forced.allow(10,bits);
        assert(bits==(i|3));
        forced.restore(10,bits);
        assert(bits==i);
        forced.allow(10,bits);
        assert(!forced.restore(20,bits)&&bits==(i|3));
    }
    puts("Jump and mantle restoration: all 256 initial bit patterns and owner changes passed");
    alignas(16) uint32_t rec[24]{},motion[1600]{},loco[120]{},base[24]{},fast[24]{};
    uint32_t engine[3]{};
    g_base=(uintptr_t)engine-RVA_ENGINE_SPRINT_MASK;
    g_ready=true;g_playerHandle=44;g_playerPed=0x1000;
    const uintptr_t r=(uintptr_t)rec,m=(uintptr_t)motion,c=(uintptr_t)loco;
    *(uintptr_t*)(c+8)=0x1000;
    g_locoTramp=tune;
    base[0]=0x111;fast[0]=0x222;
    for(int n=0;n<50;n++){
        g_streetMode=n%2!=0;
        g_enabled=true;
        toggle_movement(true,r);
        assert(g_active.load());
        rec[6]=0x87654321;rec[7]=0x0021186e;rec[8]=0x00200080;rec[19]=0x100;
        fix_record(r,true);fix_record(r);fix_record(r);
        assert((rec[7]&0x0021186e)==0);
        pending.motion=m;motion[0x16c/4]=0x10ce0;
        pending.flags.write(motion[0x16c/4],0,true);
        pending.capOwner=m;pending.capValue=1;pending.capEnabled=1;
        motion[0x1628/4]=0;motion[0x162c/4]=1;
        *(uintptr_t*)(c+0x138)=(uintptr_t)fast;
        remember_tuning(c,(uintptr_t)base,(uintptr_t)fast);
        Undo snap=pending;
        g_enabled=false;g_active=false;
        undo_movement(snap,r,m,c);
        assert(calls==n+1&&*(uintptr_t*)(c+0x138)==(uintptr_t)base);
        assert(rec[6]==0x87654321&&rec[7]==0x0021186e&&rec[8]==0x00200080&&rec[19]==0x100);
        assert(motion[0x16c/4]==0x10ce0&&motion[0x1628/4]==1);
        rec[7]=0x55555555;motion[0x16c/4]=0xa;motion[0x162c/4]=2;motion[0x1628/4]=0;
        *(uintptr_t*)(c+0x138)=(uintptr_t)fast;
        *(uintptr_t*)(c+0x128)=1;
        undo_movement(snap,r,m,c);
        assert(rec[7]==0x55555555&&motion[0x16c/4]==0xa&&motion[0x1628/4]==0&&calls==n+1);
        *(uintptr_t*)(c+0x128)=0;
        g_playerHandle=45;undo_movement(snap,r,m,c);assert(calls==n+1);g_playerHandle=44;
    }
    puts("50 restoration cycles passed, including both settings modes, updated state, new player and tuning override");
}
