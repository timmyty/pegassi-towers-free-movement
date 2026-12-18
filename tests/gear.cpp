#include "../src/Gear.h"
#include <cstdio>
#include <cassert>
#include <initializer_list>
using namespace gear;
int main(){
    Entity e{1,2},other{3,4};
    assert(home(lobby,{-27,-941,9.67f}));
    assert(home(penthouse,{3.45f,-954.22f,189.36f}));
    assert(home(penthouse,{4.65f,-950.67f,184.76f}));
    assert(!home(0,{-27,-941,9})&&!home(lobby,{60,-1080,9}));
    assert(!home(penthouse,{0,-950,10})&&!home(lobby,{0,-950,190}));
    Vector3 balcony{-21.76f,-925.53f,184.36f},spawn{-12.12f,-943.19f,189.16f};
    assert(zone(0,balcony)==penthouse&&zone(0,spawn)==penthouse);
    assert(zone(penthouse,spawn)==penthouse&&zone(lobby,{-12,-943,9})==lobby);
    assert(!zone(0,{-21,-925,9})&&!zone(0,{48,-1080,184})&&!zone(0,{0,-950,200}));
    assert(!zone(123,balcony)&&!zone(0,{0,0,0}));
    Window outside{};
    assert(outside.step(e,zone(0,balcony),false,100,100)==None);
    assert(outside.step(e,zone(0,balcony),true,2000,2000)==None);
    assert(outside.step(e,zone(0,balcony),true,2150,2150)==Clear);
    assert(outside.step(e,zone(penthouse,spawn),true,2300,2300)==None);
    assert(outside.step(e,zone(0,balcony),false,2950,2950)==Restore);
    puts("Current zero-ID location, spawn, floor transition and street exclusions passed");
    for(auto i:{lobby,penthouse}){
        Window w{};
        assert(w.step(e,0,true,100,0)==None);
        assert(w.step(e,i,false,500,20)==None);
        assert(w.step(e,i,true,2500,2020)==None);
        assert(w.step(e,i,false,2590,2110)==None);
        assert(w.step(e,i,true,2600,2120)==None);
        assert(w.step(e,i,true,2740,2250)==Clear);
        for(unsigned t=2750;t<15000;t+=10)assert(w.step(e,i,true,t,t)==None);
        assert(w.step(e,i,false,15100,15100)==None);
        assert(w.step(e,i,true,15200,15200)==None);
        assert(w.step(e,i,false,15799,15799)==None);
        assert(w.step(e,i,false,15800,15800)==Restore);
        assert(w.step(e,i,false,16000,16000)==None);
        assert(w.step(e,i,true,18000,17000)==None);
        assert(w.step(e,i,true,18200,17200)==Clear);
        assert(w.step(e,0,false,19000,0)==None&&!w.active);
        assert(w.step(e,i,true,20000,200)==None);
        assert(w.step(e,i,true,20150,215)==Clear);
        assert(w.step(e,i,true,22500,450)==Retry);
        assert(w.step(e,i,true,26000,800)==Retry);
        assert(w.step(e,i,true,32000,1400)==Retry);
        assert(w.step(e,i,true,37000,1900)==None);
        assert(w.step(other,i,false,38000,2900)==None&&!w.active);
        assert(w.step({},i,true,40000,3100)==None);
    }
    unsigned calls=0;
    Action current=None;
    auto check=[&](uint64_t h,unsigned s,unsigned k,auto... flags){
        assert(s==0x4017164cu);
        assert(k==((calls%2)?0xff04a867u:0xde5b19a5u));
        if(current==Clear||current==Retry){
            assert(h==0x98681d8aad9781c2ull && sizeof...(flags)==0);
        }else{
            assert(current==Restore && h==0xb08642659114809dull);
            assert(sizeof...(flags)==1 && (0u+...+flags)==1);
        }
        ++calls;
    };
    for(auto a:{None,Clear,Retry,Restore}){
        current=a;calls=0;apply(a,check);assert(calls==(a==None?0u:2u));
    }
    Window integrated{};
    auto tick=[&](bool on,unsigned pad,unsigned t,Action expected){
        current=expected;calls=0;
        auto result=update(integrated,e,penthouse,on,pad,t,t,check);
        assert(result==expected && calls==(expected==None?0u:2u));
    };
    tick(false,256,50,None);
    tick(true,0,100,None);
    tick(true,256,2000,None);
    tick(true,0x1100,2140,Clear);
    tick(false,256,2150,Restore);
    tick(false,256,2600,None);
    tick(true,256,3000,None);
    tick(true,256,3200,Clear);
    tick(true,0,3800,Restore);
    puts("Scope, LB timing, owner, exit, paired clears, retries and restores passed");
}
