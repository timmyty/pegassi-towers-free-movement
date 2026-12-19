#include "../src/Gear.h"
#include <cassert>
#include <cstdio>
int main(){
    gear::Filter f;
    constexpr unsigned k=0xde5b19a5,wear=0xff04a867,home=0x4017164c,other=0x2d1c6082;
    int added=0,removed=0;
    auto drop=[&](unsigned,unsigned){removed++;};
    auto add=[&](unsigned s,unsigned key,unsigned value){
        assert(s==other&&key==k&&value==7);added++;
    };
    assert(!f.add(home,k,1)&&!f.add(home,wear,1));
    f.set(true,add,drop);f.set(true,add,drop);
    assert(removed==2&&!added);
    assert(f.add(other,k,1)&&f.add(other,k,7));
    assert(!f.add(k,k,1)&&!f.add(home,123,1));
    f.remove(home,k);
    assert(!f.add(home,wear,0));
    f.set(false,add,drop);f.set(false,add,drop);
    assert(added==1&&removed==2);
    f.remove(other,k);
    f.set(true,add,drop);
    assert(f.count==0&&removed==2);
    for(unsigned i=0;i<512;i++) assert(f.add(i,k,1));
    assert(!f.add(512,k,1));
    f.remove(55,k);
    assert(f.add(512,k,1));
    puts("Gear passed: multiple sources, replacement, removal, zero, capacity, replay.");
}
