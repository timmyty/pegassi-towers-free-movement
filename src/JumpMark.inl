// The game decides about every jump at title+40D8C00 (intent, input) -> yes/no; on yes it starts its own jump, standing
// or moving. In the 919 club it says no for reasons that do not come up outside:
//   mark    the obstacle scan left 0x100 on intent+410, without 0x80 or 0x10
//   wait    a press while walking is held back (up to 0.3 s) in case it turns into a climb, and runs out
//   area    a spot just ahead of him lies in one of the building's own volumes (40DF7C0)
//   others  the rule set of something he is close to does not list jumping (9F4CB0)
// Only in a club, only for the player, only while a press is waiting (intent+420): the question is asked again with
// these out of the way. Everything else that can say no still does.
namespace jumpMark {
constexpr uintptr_t rva=0x40D8C00;
constexpr uint8_t head[16]={0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x56,0x57,0x55,0x53,0x48,0x83,0xEC,0x58};
using Fn=uint64_t(*)(uintptr_t,uintptr_t);
Fn game=nullptr;
enum Cause:unsigned{Mark=1,Wait=2,Area=4,Others=8,Tag=16,Rule9=32,Jumping=64,Held=128};
unsigned ask(uintptr_t intent,uintptr_t ped,uint32_t h){             // the game's own questions, none of them changes anything
    unsigned c=0;const uintptr_t b=g_base;auto yes=[](uint64_t v){return (v&0xff)!=0;};
    if(yes(((uint64_t(*)(uintptr_t))(b+0x40DF7C0))(intent)))c|=Area;
    if(!yes(((uint64_t(*)(uintptr_t))(b+0x9F4CB0))(ped)))c|=Others;
    if(yes(((uint64_t(*)(uint32_t))(b+0x217770))(h)))c|=Tag;
    if(yes(((uint64_t(*)(uintptr_t,uint32_t))(b+0x9F4BE0))(ped,9)))c|=Rule9;
    const uintptr_t t=((uintptr_t(*)(uint32_t))(b+0x4DA10F0))(h),list=t?*(const uintptr_t*)(t+0x668):0;
    if(!list||((uintptr_t(*)(uintptr_t,uint32_t))(b+0x4F3EA40))(list,0x1b5))c|=Jumping;
    if(yes(((uint64_t(*)(uint32_t))(b+0x4F874E0))(h)))c|=Held;
    if(const uintptr_t p=((uintptr_t(*)(uint32_t))(b+0x4FA1860))(h);!p||(*(const uint8_t*)(p+0xe30)&1))c|=Held;
    return c;
}
unsigned (*questions)(uintptr_t,uintptr_t,uint32_t)=ask;
std::atomic<bool> inClub{false};
std::atomic<unsigned> asked{0},plain{0},lifted{0},refused{0},causes{0},last{0};   // since the last line in the log
uint64_t decide(uintptr_t intent,uintptr_t input){
    const uint64_t r=game(intent,input);
    const uintptr_t ped=*(const uintptr_t*)(intent+0x450);
    if(!ped||*(const uint32_t*)(ped+0x9C)!=g_playerHandle.load(std::memory_order_relaxed))return r;
    ++asked;
    if(r&0xff){++plain;return r;}
    if(!inClub.load(std::memory_order_relaxed)||!g_active.load(std::memory_order_relaxed)||!*(const volatile uint32_t*)(intent+0x420)){++refused;return r;}
    auto& mark=*(volatile uint16_t*)(intent+0x410);auto& waited=*(volatile uint32_t*)(intent+0x41c);auto& skip=*(volatile uint8_t*)(intent+0x443);
    const uint16_t m=mark;const uint32_t w=waited;const uint8_t s=skip;
    unsigned c=questions(intent,ped,*(const uint32_t*)(ped+0x9C));
    if((m&0x190)==0x100)c|=Mark;
    if(!(*(const volatile uint8_t*)(input+0x21)&2)&&!(w&0x18000))c|=Wait;
    causes|=c;last=c;
    if(c&Mark)mark=uint16_t(m&~0x100);
    waited=w|0x10000;skip=uint8_t(s|0x10);
    const uint64_t again=game(intent,input);
    skip=s;
    if(again&0xff){++lifted;return again;}
    if((c&Others)&&!(c&(Tag|Rule9|Jumping|Held))){++lifted;return (again&~0xffull)|1;}
    mark=m;waited=w;++refused;
    return r;
}
bool install(){
    uint8_t* target=(uint8_t*)(g_base+rva);
    if(memcmp(target,head,16)!=0)return false;
    uint8_t* t=(uint8_t*)VirtualAlloc(nullptr,64,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE);if(!t)return false;
    memcpy(t,target,16);t[16]=0xFF;t[17]=0x25;*(uint32_t*)(t+18)=0;*(uint64_t*)(t+22)=(uint64_t)(target+16);
    FlushInstructionCache(GetCurrentProcess(),t,64);game=(Fn)t;
    uint8_t jmp[16];memset(jmp,0x90,16);jmp[0]=0xFF;jmp[1]=0x25;*(uint32_t*)(jmp+2)=0;*(uint64_t*)(jmp+6)=(uint64_t)&decide;
    DWORD old;VirtualProtect(target,16,PAGE_EXECUTE_READWRITE,&old);save_orig(target,16);memcpy(target,jmp,16);VirtualProtect(target,16,old,&old);
    FlushInstructionCache(GetCurrentProcess(),target,16);
    return true;
}
}
