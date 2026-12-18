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
    assert(!zone(0,{-21,-925,9})&&!zone(0,{48,-1080,184})&&!zone(0,{0,-950,240}));
    assert(zone(0,{-0.90f,-904.74f,184.36f})==penthouse&&zone(0,{-9.66f,-957.32f,196.25f})==penthouse);
    assert(!zone(123,balcony)&&!zone(0,{0,0,0}));
    // beta.3: cleared as soon as the player is in the home lobby or penthouse, kept cleared
    // (refresh every 500 ms and when the wheel opens), never touched outside.
    Window outside{};
    assert(outside.step(e,zone(0,{-21,-925,9}),true,100,100)==None&&!outside.active);
    assert(outside.step(e,zone(0,balcony),false,200,200)==Clear&&outside.active);
    assert(outside.step(e,zone(penthouse,spawn),false,300,300)==None);   // same penthouse, raw 0 or 395777
    assert(outside.step(e,zone(0,balcony),false,699,699)==None);
    assert(outside.step(e,zone(0,balcony),false,700,700)==Retry);
    assert(outside.step(e,zone(0,balcony),true,750,750)==Retry);         // wheel opened
    assert(outside.step(e,zone(0,balcony),true,800,800)==None);          // still held
    assert(outside.step(e,zone(0,{-21,-925,9}),false,900,900)==None&&!outside.active);  // left: no restore
    puts("Penthouse zero-ID location, spawn, refresh, wheel press and street exclusions passed");
    for(auto i:{lobby,penthouse}){
        Window w{};
        assert(w.step(e,0,true,100,0)==None);
        assert(w.step(e,i,false,500,20)==Clear);
        for(unsigned t=510;t<1000;t+=10)assert(w.step(e,i,false,t,t)==None);
        assert(w.step(e,i,false,1000,1000)==Retry);
        assert(w.step(e,i,true,1100,1100)==Retry);
        assert(w.step(e,i,true,1200,1200)==None);
        assert(w.step(e,i,true,1600,1600)==Retry);
        assert(w.step(e,i,false,1650,1650)==None);
        assert(w.step(other,i,false,1700,1700)==Clear&&w.owner.a==3);   // new player: fresh clear for them
        assert(w.step({},i,true,1800,1800)==None&&!w.active);
        Window x{}; x.step(e,lobby,false,0,0); assert(x.step(e,penthouse,false,10,10)==Clear);  // floor change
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
    auto tick=[&](bool on,unsigned pad,unsigned t,Action expected,unsigned id=penthouse){
        current=expected;calls=0;
        auto result=update(integrated,e,id,on,pad,t,t,check);
        assert(result==expected && calls==(expected==None?0u:2u));
    };
    tick(false,256,50,None);       // F6 off before anything: nothing to restore
    tick(true,0,100,Clear);
    tick(true,0,300,None);
    tick(true,0x100,400,Retry);    // wheel opened
    tick(true,0x1100,450,None);
    tick(true,0,900,Retry);        // refresh
    tick(false,0,950,Restore);     // F6 off: entries back
    tick(false,0,1000,None);
    tick(true,0,1100,Clear);       // F6 on again
    tick(true,0,1200,Clear,lobby); // lobby: new room, fresh clear
    puts("F6 restore, wheel press, refresh, paired clears and restores passed");
}
