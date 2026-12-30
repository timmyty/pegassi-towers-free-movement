// The game's own scoped view, asked for from a seat. FB9C70 decides once a frame whether the player looks through a
// scope: it asks FBAA50 whether he aims and the gun whether its scope is a first-person one. B794E0 then allows or
// refuses the first-person camera. In a seat both say no, so while the sight is open they say yes. Everything the
// game hangs on that state (focus, sound, the scope's own parts) follows by itself. Nothing is changed otherwise.
namespace gameAim {
inline std::atomic<ULONGLONG> until{0};
inline std::atomic<unsigned> asked{0},allowed{0};
bool wanted(){return GetTickCount64()<until.load(std::memory_order_relaxed);}
using Aim=uint64_t(*)(uintptr_t,uint8_t*);
using Allow=uint64_t(*)(uintptr_t,uint8_t*,uint8_t*);
using Mark=void(*)(uintptr_t);
void* aimOrig=nullptr;void* allowOrig=nullptr;void* markOrig=nullptr;
void* frameOrig=nullptr;void* inputOrig=nullptr;
vise_handle_t aimId{},allowId{},markId{},frameId{},inputId{};
inline std::atomic<unsigned> frames{0},pressed{0},posed{0},missed{0};   // of the present look, for the log
uint64_t aim(uintptr_t ped,uint8_t* out){
    const auto r=reinterpret_cast<Aim>(aimOrig)(ped,out);
    if(out&&ped&&wanted()&&ped==g_playerPed.load(std::memory_order_relaxed)){out[0]=1;out[3]=0;++asked;}
    return r;
}
// FB9C70 itself reads two inputs through pointers: aim (+18) and the one beside it (+68). On foot LT gives both. In a
// seat they come late, or go on and off, since LT also belongs to the vehicle, and the picture changes with them. They
// are shown as pressed for the length of the call.
using Input=void(*)(uintptr_t);
void input(uintptr_t view){
    if(!view||!wanted()){reinterpret_cast<Input>(inputOrig)(view);return;}
    static const uint8_t down[16]={1};
    auto* m=reinterpret_cast<uintptr_t*>(view);
    const uintptr_t was[4]={m[2],m[3],m[12],m[13]};
    ++frames;if(was[0]&&was[1]&&*reinterpret_cast<const uint8_t*>(was[1]))++pressed;
    for(int i:{2,12}){if(!m[i])m[i]=1;m[i+1]=uintptr_t(down);}
    reinterpret_cast<Input>(inputOrig)(view);
    m[2]=was[0];m[3]=was[1];m[12]=was[2];m[13]=was[3];
}
uint64_t allow(uintptr_t director,uint8_t* a,uint8_t* b){
    const auto r=reinterpret_cast<Allow>(allowOrig)(director,a,b);
    if(!wanted())return r;
    ++allowed;return 1;
}
// 20B81E0 writes the four marks the renderer reads. The last ones also ask that the first-person camera is the one in the
// picture. In a seat the mod's own camera is, in its place, so they are completed once the game has set the first.
void mark(uintptr_t director){
    reinterpret_cast<Mark>(markOrig)(director);
    if(!wanted()||!director)return;
    auto* m=reinterpret_cast<volatile uint8_t*>(director+0xc2b);
    if(m[0]==1)m[1]=m[2]=m[3]=1;
}
// The game's own first-person camera makes the picture: its focus, its mask for binoculars and everything else is then
// the real thing. It only does not know where to look from in such a seat. 187DEB0 is the last step of a camera's
// frame and hands it on. There the place, direction and zoom are put in, fixed to the vehicle as it stands at that moment.
// A place is x, y, z and in the fourth value two whole numbers of 32 m steps for x and y.
struct Pose{uintptr_t car=0;float at[3]{},right[3]{},ahead[3]{},up[3]{};float fov=0;};
Pose pose;SRWLOCK poseLock=SRWLOCK_INIT;
inline std::atomic<ULONGLONG> poseUntil{0},shownAt{0};
inline uintptr_t directorSlot=0,pictureSlot=0,firstPerson=0;     // set in attach
bool peek(uintptr_t p,void* to,size_t len){SIZE_T got=0;return p>0x10000&&ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<const void*>(p),to,len,&got)&&got==len;}
void put(uintptr_t to,const float (&row)[3][3],const float* at,float fov){
    auto* m=reinterpret_cast<float*>(to);
    for(int i=0;i<3;++i)for(int k=0;k<3;++k)m[i*4+k]=row[i][k];
    memcpy(m+12,at,16);m[20]=fov;
}
using Frame=void(*)(uintptr_t,uintptr_t);
void frame(uintptr_t cam,uintptr_t out){
    reinterpret_cast<Frame>(frameOrig)(cam,out);
    const auto now=GetTickCount64();
    if(now>=poseUntil.load(std::memory_order_relaxed)||!wanted()||!cam||!out)return;
    const auto director=*reinterpret_cast<const uintptr_t*>(directorSlot);
    if(!director||*reinterpret_cast<const uintptr_t*>(director+0x910)!=cam||*reinterpret_cast<const uintptr_t*>(cam)!=firstPerson)return;
    if(!TryAcquireSRWLockShared(&poseLock)){++missed;return;}
    const Pose p=pose;ReleaseSRWLockShared(&poseLock);
    float car[16];
    if(!p.car||!peek(p.car+0x40,car,sizeof car))return;
    float row[3][3],at[4];const float* local[3]={p.right,p.ahead,p.up};
    for(int k=0;k<3;++k){
        for(int i=0;i<3;++i)row[i][k]=local[i][0]*car[k]+local[i][1]*car[4+k]+local[i][2]*car[8+k];
        at[k]=car[12+k]+p.at[0]*car[k]+p.at[1]*car[4+k]+p.at[2]*car[8+k];
    }
    memcpy(at+3,car+15,4);
    for(auto& r:row){const float n=r[0]*r[0]+r[1]*r[1]+r[2]*r[2];if(!(fabsf(n-1)<.02f))return;}
    // +20 is what others see of this camera until its next frame is finished.
    put(cam+0x20,row,at,p.fov);put(cam+0xd0,row,at,p.fov);put(out,row,at,p.fov);++posed;
    if(*reinterpret_cast<const uintptr_t*>(pictureSlot)==cam)shownAt=now;
}
bool canShow(){return aimId.id&&allowId.id&&frameId.id;}
bool showing(){return GetTickCount64()-shownAt.load()<200;}
void show(const Pose* p){
    if(!p){poseUntil=0;return;}
    AcquireSRWLockExclusive(&poseLock);pose=*p;ReleaseSRWLockExclusive(&poseLock);
    poseUntil=GetTickCount64()+150;
}
void attach(){
    if(!vehicleMode||!g_weaponsOn||!weaponSelection)return;
    static constexpr uint8_t a[]={0x56,0x57,0x53,0x48,0x83,0xec,0x20,0x48,0x89,0xcf,0x8b,0x89,0x9c,0,0,0,0x48,0x89,0xd6,0xe8,0xb8,0x6a,0x12,0x04};
    static constexpr uint8_t b[]={0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x56,0x57,0x55,0x53,0x48,0x81,0xec,0xb8,0,0,0,0xc5,0xf8,0x29,0xb4,0x24,0xa0,0,0,0,
        0x41,0xc6,0,0};
    static constexpr uint8_t m[]={0x41,0x57,0x41,0x56,0x56,0x57,0x55,0x53,0x48,0x83,0xec,0x28,0x48,0x89,0xce,0xe8,0x6c,0x86,0xdf,0x02};
    static_assert(sizeof a<=VISE_HOOK_MAX_EXPECTED_BYTES&&sizeof b<=VISE_HOOK_MAX_EXPECTED_BYTES&&sizeof m<=VISE_HOOK_MAX_EXPECTED_BYTES);
    const bool one=equip::seatUse::hook(0xfbaa50,(void*)&aim,&aimOrig,a,sizeof a,aimId);
    const bool two=equip::seatUse::hook(0xb794e0,(void*)&allow,&allowOrig,b,sizeof b,allowId);
    const bool three=equip::seatUse::hook(0x20b81e0,(void*)&mark,&markOrig,m,sizeof m,markId);
    static constexpr uint8_t i[]={0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x56,0x57,0x55,0x53,0x48,0x81,0xec,0x98,0,0,0,0xc5,0xf8,0x29,0xb4,0x24,0x80,0,0,0,0x48,0x89,0xce,0xe8};
    static_assert(sizeof i<=VISE_HOOK_MAX_EXPECTED_BYTES);
    if(one&&two&&three)equip::seatUse::hook(0xfb9c70,(void*)&input,&inputOrig,i,sizeof i,inputId);
    static constexpr uint8_t f[]={0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x56,0x57,0x55,0x53,0x48,0x83,0xec,0x38,0x48,0x8b,0x81,0x48,0x02,0,0,0x48,0x89,0xd6,0x48,0x89,0xcf,0x80,0x78,0x2c};
    static_assert(sizeof f<=VISE_HOOK_MAX_EXPECTED_BYTES);
    directorSlot=g_base+0x99fece8;pictureSlot=g_base+0x98c1580;firstPerson=g_base+0x65b5f10;
    if(one&&two&&three&&signature(0x5073c10,"\x48\x8b\x05\xd1\xb0\x98\x04\xc3",8))
        equip::seatUse::hook(0x187deb0,(void*)&frame,&frameOrig,f,sizeof f,frameId);
    if(!frameId.id)equip::seatUse::write("the game's first-person camera: off");
    equip::seatUse::write(one&&two&&three?"the game's scoped view: ready":"the game's scoped view: off");
}
void detach(){until=poseUntil=0;for(auto* id:{&inputId,&frameId,&aimId,&allowId,&markId})if(id->id){hostApi->unregister_hook(hostApi->ctx,*id);*id={};}}
void ask(bool on){until=on&&aimId.id&&allowId.id?GetTickCount64()+150:0;}
// How far the game has gone from a scope's wide view (0) to its close one (1), or -1. R3 changes it.
#ifdef SJM_TEST_PAD
inline float testZoom=-1;
float zoom(){return testZoom;}
#else
float zoom(){
    static const bool known=signature(0x4eb0860,"\xe9\x0b\x00\x00\x00",5);float f=-1;
    if(!known||!peek(reinterpret_cast<uintptr_t(*)()>(g_base+0x4eb0860)()+0x104,&f,4)||!(f>=0&&f<=1))return -1;
    return f;
}
#endif
// What the game made of it, for the log.
void state(char* s,size_t n){
    s[0]=0;
#ifndef SJM_TEST_PAD
    if(!aimId.id)return;
    static const bool known=signature(0x5073c10,"\x48\x8b\x05\xd1\xb0\x98\x04\xc3",8)&&signature(0x4eb0860,"\xe9\x0b\x00\x00\x00",5);
    if(!known)return;
    auto get=[](uintptr_t p,void* to,size_t len){SIZE_T got=0;return p>0x10000&&ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<const void*>(p),to,len,&got)&&got==len;};
    uintptr_t director=0,cam=0,type=0,meta=0,shown=0,shownType=0,shownMeta=0;unsigned name=0,shownName=0;unsigned place=0;uint8_t f[4]{},g[4]{},v[6]{};float zoom=0;
    get(g_base+0x99fece8,&director,8);get(director+0xc2b,f,4);get(director+0xbec,g,4);get(director+0x288,&place,4);
    get(director+0x910,&cam,8);get(cam,&type,8);get(cam+0x10,&meta,8);get(meta+8,&name,4);
    // The camera in the picture, which can be another one.
    get(g_base+0x98c1580,&shown,8);get(shown,&shownType,8);get(shown+0x10,&shownMeta,8);get(shownMeta+8,&shownName,4);
    const auto view=reinterpret_cast<uintptr_t(*)()>(g_base+0x4eb0860)();
    get(view+0x154,v,6);get(view+0x104,&zoom,4);
    snprintf(s,n,"scoped %u%u%u%u, first person %02X%02X%02X%02X, place %u, camera %llX %08X, in the picture %llX %08X, view %02X%02X%02X%02X%02X%02X zoom %.2f, asked %u/%u",
        f[0],f[1],f[2],f[3],g[0],g[1],g[2],g[3],place,type>g_base?(unsigned long long)(type-g_base):0ull,name,shownType>g_base?(unsigned long long)(shownType-g_base):0ull,shownName,v[0],v[1],v[2],v[3],v[4],v[5],zoom,asked.load(),allowed.load());
#endif
}
}
