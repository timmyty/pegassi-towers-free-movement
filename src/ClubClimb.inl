// The clubs are laid out with areas that are off limits to climbing and jumping, and the game asks for them (5414F10) all
// along the way: when the climb scan decides which surfaces to keep (18FAC50), twice in the climb decision (40DF3E0: the
// edge to hold, the spot to stand on), and in the jump itself (2FDF990), which ends at once when the spot is in one. In a
// club those four questions are answered with no for the player. Objects marked as not for climbing (tables among them) are
// kept in the scan there as well. How he climbs, and whether there is room, stays the game's.
namespace clubClimb {
constexpr uintptr_t decision=0x40DF3E0,sites[4]={0x40DF589,0x40DF707,0x18FACA0,0x2FDFC98},areaTest=0x5414F10;
constexpr uint8_t head[17]={0x56,0x57,0x53,0x48,0x81,0xEC,0x80,0x00,0x00,0x00,0xC5,0xF8,0x29,0x74,0x24,0x70,0xF6};
using Area=uint64_t(*)(uint32_t,uintptr_t,uint8_t);
using Decide=uint64_t(*)(uintptr_t,uintptr_t);
Area area=nullptr;Decide game=nullptr;
std::atomic<unsigned> asked{0},yes{0},areas{0},seen{0},wanted{0};      // since the last line in the log
std::atomic<float> height{0};
uint64_t areaHook(uint32_t who,uintptr_t spot,uint8_t flag){
    const uint64_t r=area(who,spot,flag);
    if((r&0xff)&&who==g_playerHandle.load(std::memory_order_relaxed)&&jumpMark::inClub.load(std::memory_order_relaxed)
       &&g_active.load(std::memory_order_relaxed)){++areas;return r&~0xffull;}
    return r;
}
uint64_t decide(uintptr_t intent,uintptr_t found){
    const uint64_t r=game(intent,found);
    const uintptr_t ped=*(const uintptr_t*)(intent+0x450);
    if(ped&&*(const uint32_t*)(ped+0x9C)==g_playerHandle.load(std::memory_order_relaxed)){
        ++asked;if(r&0xff)++yes;
        seen|=*(const volatile uint16_t*)(intent+0x410);wanted=*(const volatile uint32_t*)(intent+0x400);height=*(const volatile float*)(found+0x1c4);
    }
    return r;
}
// A page a 32-bit jump from the two calls can reach.
uint8_t* nearby(uintptr_t at){
    for(uintptr_t d=0x10000;d<0x70000000;d+=0x10000)
        for(uintptr_t p:{at-d,at+d+0xC000000})
            if(void* m=VirtualAlloc((void*)(p&~uintptr_t(0xFFFF)),0x2000,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE)){
                const auto off=intptr_t(m)-intptr_t(at);
                if(off>-0x7f000000ll&&off<0x7f000000ll)return (uint8_t*)m;
                VirtualFree(m,0,MEM_RELEASE);
            }
    return nullptr;
}
void jump(uint8_t* t,uintptr_t to){t[0]=0xFF;t[1]=0x25;*(uint32_t*)(t+2)=0;*(uint64_t*)(t+6)=to;}
// The scan looks at each surface it was given and keeps or drops it (18FAC50).
constexpr uintptr_t keepSite=0x18FAB9A,keepTest=0x18FAC50,entityOf=0xAAAEC0;
using Keep=uint64_t(*)(uintptr_t,uintptr_t);using Entity=uintptr_t(*)(uint32_t);
Keep keep=nullptr;Entity entity=nullptr;
std::atomic<unsigned> dropped{0},kept{0},reasons{0},kinds{0},surface{0},surface2{0};
uint64_t keepHook(uintptr_t scan,uintptr_t hit){
    const uint64_t r=keep(scan,hit);
    if((r&0xff)||!jumpMark::inClub.load(std::memory_order_relaxed)||!g_active.load(std::memory_order_relaxed))return r;
    const uintptr_t ped=*(const uintptr_t*)(scan+0x828);
    if(!ped||*(const uint32_t*)(ped+0x9C)!=g_playerHandle.load(std::memory_order_relaxed))return r;
    const uintptr_t e=entity(*(const uint32_t*)(hit+0x20));const unsigned kind=e?*(const uint8_t*)(e+0x30):0;
    ++dropped;kinds|=1u<<(kind&31);
    reasons|=(*(const uint8_t*)(hit+0x1f)&2?1:0)|(e&&(*(const uint8_t*)(e+0xb2)&0x10)?2:0)|(e&&(*(const uint8_t*)(e+0xed)&0x40)?4:0)|(e&&(*(const uint8_t*)(e+0xb2)&8)?8:0)|(*(const uint8_t*)(hit+0xe)&1?16:0);
    surface|=*(const uint32_t*)(hit+0xc);surface2|=*(const uint32_t*)(hit+0x1c);
    if(kind!=4)return r;                                // objects only, not people, vehicles or the building itself
    ++kept;return (r&~0xffull)|1;
}
bool his(uintptr_t scan){
    if(!jumpMark::inClub.load(std::memory_order_relaxed)||!g_active.load(std::memory_order_relaxed))return false;
    const uintptr_t ped=*(const uintptr_t*)(scan+0x828);
    return ped&&*(const uint32_t*)(ped+0x9C)==g_playerHandle.load(std::memory_order_relaxed);
}
// The same question about a surface is asked again where the scan groups them (3A2ADF0) and where it feels for the top of
// an edge (1BB5C70), through 1BB5D90. A table let in at the first and turned away there has no top, so nothing to climb.
// An object is kept there too. 3A2BDC0 asks as well, to mark what is in the way.
constexpr uintptr_t surfaceSites[2]={0x3A2AF67,0x1BB5CDD},surfaceTest=0x1BB5D90,wayKeepSite=0x3A2C1F8;
using Surface=uint64_t(*)(uintptr_t,uintptr_t,uint8_t);
Surface surfaceOf=nullptr;
uint64_t surfaceHook(uintptr_t scan,uintptr_t hit,uint8_t flag){
    const uint64_t r=surfaceOf(scan,hit,flag);
    if(!his(scan)||!entity)return r;
    const uintptr_t e=entity(*(const uint32_t*)(hit+0x20));if(!e)return r;
    const bool was=r&0xff,now=was||*(const uint8_t*)(e+0x30)==4;      // objects only, as in the scan
    return now?(r&~0xffull)|1:r;
}
void redirect(uintptr_t at,uintptr_t stub){
    uint8_t* p=(uint8_t*)(g_base+at);const int32_t rel=int32_t(intptr_t(stub)-intptr_t(p+5));DWORD old;
    VirtualProtect(p,5,PAGE_EXECUTE_READWRITE,&old);save_orig(p,5);memcpy(p+1,&rel,4);VirtualProtect(p,5,old,&old);
    FlushInstructionCache(GetCurrentProcess(),p,5);
}
bool goes(uintptr_t at,uintptr_t to){const uint8_t* p=(const uint8_t*)(g_base+at);int32_t rel;memcpy(&rel,p+1,4);return p[0]==0xE8&&at+5+rel==to;}
bool install(){
    uint8_t* fn=(uint8_t*)(g_base+decision);
    if(memcmp(fn,head,sizeof head)!=0)return false;
    for(auto s:sites){const uint8_t* p=(const uint8_t*)(g_base+s);int32_t rel;memcpy(&rel,p+1,4);if(p[0]!=0xE8||s+5+rel!=areaTest)return false;}
    uint8_t* page=nearby(g_base+decision);if(!page)return false;
    area=(Area)(g_base+areaTest);
    memcpy(page,fn,16);jump(page+16,uintptr_t(fn+16));game=(Decide)page;         // the displaced start, then on
    jump(page+64,uintptr_t(&areaHook));
    FlushInstructionCache(GetCurrentProcess(),page,0x1000);
    DWORD old;
    for(auto s:sites){const auto d=intptr_t(page+64)-intptr_t(g_base+s+5);if(d!=int32_t(d))return false;}
    for(auto s:sites){
        uint8_t* p=(uint8_t*)(g_base+s);const int32_t rel=int32_t(intptr_t(page+64)-intptr_t(p+5));
        VirtualProtect(p,5,PAGE_EXECUTE_READWRITE,&old);save_orig(p,5);memcpy(p+1,&rel,4);VirtualProtect(p,5,old,&old);
        FlushInstructionCache(GetCurrentProcess(),p,5);
    }
    uint8_t to[16];memset(to,0x90,16);jump(to,uintptr_t(&decide));
    VirtualProtect(fn,16,PAGE_EXECUTE_READWRITE,&old);save_orig(fn,16);memcpy(fn,to,16);VirtualProtect(fn,16,old,&old);
    FlushInstructionCache(GetCurrentProcess(),fn,16);
    if(goes(keepSite,keepTest)){
        keep=(Keep)(g_base+keepTest);entity=(Entity)(g_base+entityOf);jump(page+96,uintptr_t(&keepHook));
        FlushInstructionCache(GetCurrentProcess(),page+96,14);redirect(keepSite,uintptr_t(page+96));
    }
    if(keep&&goes(surfaceSites[0],surfaceTest)&&goes(surfaceSites[1],surfaceTest)){
        surfaceOf=(Surface)(g_base+surfaceTest);jump(page+0xF40,uintptr_t(&surfaceHook));
        FlushInstructionCache(GetCurrentProcess(),page+0xF40,14);
        for(auto at:surfaceSites)redirect(at,uintptr_t(page+0xF40));
        if(goes(wayKeepSite,keepTest))redirect(wayKeepSite,uintptr_t(page+96));
    }
    return true;
}
}
