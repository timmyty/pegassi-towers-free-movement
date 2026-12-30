// Scanning and tagging through binoculars in a seat or in the water. The game keeps a list of what the player can do
// right now; every frame its aiming code puts "tag", "study" and "study vehicle" for whatever is in the middle of the
// picture on it, and the list then draws the prompt, reads the button and does the rest. In a seat the aiming code never
// gets there: C24E30, which says how he aims, answers "not at all". While the binoculars are up here it answers "through
// a scope", and what the picture shows is put on the list the same way D77B50 does it. If the game still does not take a
// tag, the person gets a mark on the map from the mod, so the button is never without effect.
namespace spotting {
using V=PilotFire::V;
constexpr unsigned tag=0x2b991c0d,person=0xdb7c11da,study=0xbd00aea7,studyCar=0xa4f6f7fe;
constexpr unsigned actions[]={tag,person,study,studyCar};
inline std::atomic<ULONGLONG> until{0};
inline std::atomic<uintptr_t> targeting{0};
inline std::atomic<int> answered{-9};
inline std::atomic<unsigned> asked{0},changed{0};
vise_handle_t modeId{};void* modeOrig=nullptr;
bool wanted(){return GetTickCount64()<until.load(std::memory_order_relaxed);}
using Mode=int(*)(uintptr_t,uintptr_t,uintptr_t);
int mode(uintptr_t self,uintptr_t ped,uintptr_t weapon){
    const int r=reinterpret_cast<Mode>(modeOrig)(self,ped,weapon);
    if(!ped||ped!=g_playerPed.load(std::memory_order_relaxed))return r;
    targeting.store(self,std::memory_order_relaxed);
    if(!weapon||!wanted())return r;
    answered.store(r,std::memory_order_relaxed);++asked;
    if(r!=-1)return r;
    ++changed;return 2;
}
#ifdef SJM_TEST_PAD
inline unsigned offers=0;inline bool gameTakes=false;
bool ready(){return true;}
bool offer(const Entity&,unsigned){++offers;return true;}
int state(unsigned a){return a==tag&&gameTakes?7:-1;}
void describe(){}
#else
bool ready(){
    static const bool ok=signature(0x417e80,"\x41\x57\x41\x56\x41\x54\x56\x57\x55\x53\x48\x83\xec\x30\x48\x8d\xb1\x88\x01\x04\x00",21)&&
        signature(0x5224aa0,"\x56\x48\x83\xec\x20\xc5\xf8\x57\xc0\x45\x31\xc0\x48\x89\xce",15)&&signature(0x7ba630,"\x56\x48\x83\xec\x20",5)&&
        signature(0x7c33d0,"\x44\x8b\x81\xac\x00\x00\x00\x4d\x85\xc0",10)&&signature(0x417e10,"\x56\x0f\xb7\x15\xa8\xc0\x59\x0a",8);
    return ok;
}
uintptr_t list(){uintptr_t m=0;return gameAim::peek(g_base+0xa9b3e18,&m,8)&&m>0x10000?m:0;}
bool offer(const Entity& e,unsigned action){
    const auto m=list();if(!m)return false;
    const auto object=reinterpret_cast<uintptr_t(*)(const Entity*)>(g_base+0x7ba630)(&e);
    uint8_t type=0;
    if(!object||!gameAim::peek(object+0x30,&type,1)||type<2||type>3)return false;
    alignas(16) uint8_t about[0x60]{};
    reinterpret_cast<uintptr_t(*)(void*,uintptr_t)>(g_base+0x5224aa0)(about,object);
    return reinterpret_cast<uintptr_t(*)(uintptr_t,unsigned,void*)>(g_base+0x417e80)(m,action,about)!=0;
}
// What stage the action is at in the game's list, or -1. 7 and 8 mean it is being done.
int state(unsigned action){
    const auto m=list();unsigned n=0;if(!m||!gameAim::peek(m+0xac,&n,4))return -1;
    int best=-1;
    for(unsigned i=0;i<std::min(n,128u);++i){
        uintptr_t a=0;unsigned name=0;int s=0;
        if(gameAim::peek(m+0xb0+i*8,&a,8)&&gameAim::peek(a+0x24,&name,4)&&name==action&&gameAim::peek(a+0x70,&s,4))best=std::max(best,s);
    }
    return best;
}
// The rules the game has for these actions, once, for the log.
void describe(){
    static bool done=false;if(done)return;done=true;
    for(unsigned a:actions){
        const auto rule=reinterpret_cast<uintptr_t(*)(unsigned)>(g_base+0x417e10)(a);uint8_t b[0x148];
        char s[760];int n=snprintf(s,sizeof s,"rule %08X: ",a);
        if(rule&&gameAim::peek(rule,b,sizeof b))for(auto x:b)n+=snprintf(s+n,sizeof s-n,"%02X",x);
        else snprintf(s+n,sizeof s-n,"none");
        equip::seatUse::write(s);
    }
}
#endif
void attach(){
    if(!g_gearOn||(!vehicleMode&&!waterMode))return;
    static constexpr uint8_t b[]={0x56,0x57,0x55,0x53,0x48,0x83,0xec,0x28,0x4c,0x89,0xc3,0x48,0x89,0xd6,0x48,0x89,0xcf,0xe8,0xba,0x13,0x25,0x04};
    static_assert(sizeof b<=VISE_HOOK_MAX_EXPECTED_BYTES);
    const bool ok=equip::seatUse::hook(0xc24e30,(void*)&mode,&modeOrig,b,sizeof b,modeId);
    equip::seatUse::write(ok?"scanning through binoculars: ready":"scanning through binoculars: off");
}
void detach(){until=0;if(modeId.id){hostApi->unregister_hook(hostApi->ctx,modeId);modeId={};}}

struct Marks {
    struct One{Entity who{};unsigned blip=0;};
    One list[12]{};unsigned next=0;ULONGLONG checked=0;
    static void drop(One& o){
        if(o.blip){alignas(16) uint64_t b[2]{o.blip,0};vise_native_ctx_v1 c{};invoke(c,0xb8555ab50d3c3625ull,0,uintptr_t(b));}
        o={};
    }
    One* find(Entity e){for(auto& o:list)if(o.blip&&same(o.who,e))return &o;return nullptr;}
    bool add(Entity e){
        vise_native_ctx_v1 c{};
        if(!invoke(c,0x2591839edc08b3d0ull,1,unsigned(-2128635591),e.a,e.b,0xea2be367u,0u,0ull,0ull,1u)||!unsigned(c.returns[0]))return false;
        auto& o=list[next++%12];drop(o);o={e,unsigned(c.returns[0])};return true;
    }
    void tick(ULONGLONG now){
        if(now-checked<500)return;checked=now;
        for(auto& o:list)if(o.blip&&(!(read(0xd1f0e9882bd42914ull,o.who.a,o.who.b)&255)||(read(0x18afb44582a4e077ull,o.who.a,o.who.b,0u)&255)))drop(o);
    }
    void clear(){for(auto& o:list)drop(o);}
} marks;

struct Spotter {
    Entity target{};bool people=false;ULONGLONG seen=0,scanned=0,press=0,logged=0;Entity pressed{};
    bool down=false,taken=false,on=false,told=false;unsigned lines=0;int peak[4]{-1,-1,-1,-1};
    static bool isPed(Entity e){return read(0xd225b15a307e896eull,e.a,e.b)&255;}
    static bool isCar(Entity e){return read(0xa03313b33c26950bull,e.a,e.b)&255;}
    static Entity driver(Entity car){vise_native_ctx_v1 c{};return invoke(c,0x8f49ac9944bf22ddull,2,car.a,car.b,unsigned(-1))?Entity{c.returns[0],c.returns[1]}:Entity{};}
    // What the middle of the picture shows. People are thin at a distance, so a small ring around it counts too.
    void scan(Entity me,Entity skip,V from,V d,float fov,ULONGLONG now){
        const float wide=std::clamp(fov,2.f,50.f)*.00035f;
        const float flat=std::max(1e-3f,sqrtf(d.x*d.x+d.y*d.y));
        const V r{d.y/flat,-d.x/flat,0},u=ScopeView::cross(r,d);
        Entity car{};
        for(int i=0;i<9;++i){
            const float a=i?(i-1)*.7853982f:0,k=i?wide:0,x=cosf(a)*k,y=sinf(a)*k;
            Scope::near8(from,{d.x+r.x*x+u.x*y,d.y+r.y*x+u.y*y,d.z+r.z*x+u.z*y},skip,400.f);
            const Entity hit=Scope::struck;
            if(!Scope::reached||!hit.valid()||same(hit,me))continue;
            if(isPed(hit)){target=hit;people=true;seen=now;return;}
            if(!i&&isCar(hit))car=hit;
        }
        if(car.valid()){target=car;people=false;seen=now;}
        else if(now-seen>350)target={};
    }
    void line(const char* what,Entity who){
        if(lines>=60)return;++lines;
        char s[420];int f30=-1;unsigned aim=0;const auto t=targeting.load();
#ifndef SJM_TEST_PAD
        gameAim::peek(t+0xf30,&f30,4);gameAim::peek(t+0xfc0,&aim,4);
#endif
        snprintf(s,sizeof s,"%s: %s, tag stage %d, person %d, study %d, vehicle %d; the game's own aim %d (asked %u, changed %u), kind %d, its target %05X",
            what,!who.valid()?"nothing":isPed(who)?"a person or animal":"a vehicle",peak[0],peak[1],peak[2],peak[3],answered.load(),asked.load(),changed.load(),f30,aim&0x1ffff);
        equip::seatUse::write(s);
    }
    void stop(){
        if(on)line("binoculars down, last seen",target);
        const bool t=told;const unsigned l=lines;until=0;*this={};told=t;lines=l;
    }
    // skip: what he sits in, or himself.
    void tick(Entity me,bool looking,Entity skip,ULONGLONG now){
        marks.tick(now);
        if(!looking||!ready()){if(on||press)finish(now,true);if(on)stop();until=0;return;}
        if(!on){on=true;describe();}
        until=now+150;
        vise_native_ctx_v1 c{};
        // The buttons of these actions. A vehicle and the water switch them off.
        for(unsigned id:{0x953b1c10u,0xb73bca77u,0xf19be385u,0xb28318c0u,0x53296b75u,0xf8982f00u,0xf63a17f9u,0x26a18f47u,0x09a92b8bu})
            invoke(c,0xa29b3eaacaeddfdaull,0,0u,id,1u);
        V from=Scope::viewAt,d=Scope::viewTo;float fov=Scope::viewFov;
        if(!Scope::shown.load()){
            float y,p;
            if(!Scope::angles(0x7a22d9359fd97a42ull,y,p)||!invoke(c,0x13d4be90acad1fdaull,2))return;
            from={Scope::real(c.returns[0]),Scope::real(c.returns[0],true),Scope::real(c.returns[1])};d=Scope::along(y,p);fov=12;
        }
        if(now-scanned>=50){scanned=now;const Entity was=target;scan(me,skip,from,d,fov,now);
            if(target.valid()&&!same(target,was)){for(int& v:peak)v=-1;logged=now+900;}}
        if(target.valid()&&(read(0xd1f0e9882bd42914ull,target.a,target.b)&255)){
            if(people){offer(target,tag);offer(target,person);offer(target,study);}
            else{
                offer(target,studyCar);
                const Entity at=driver(target);if(at.valid()&&!same(at,me))offer(at,tag);
            }
        }
        for(int i=0;i<4;++i)peak[i]=std::max(peak[i],state(actions[i]));
        if(logged&&now>=logged){logged=0;line("in the binoculars",target);}
        const Pad p=PilotFire::pad();const bool right=(p.buttons&XINPUT_GAMEPAD_DPAD_RIGHT)!=0;
        if(right&&!down&&!press&&target.valid()){
            pressed=people?target:driver(target);
            if(pressed.valid()&&!same(pressed,me)){press=now;taken=false;}
        }
        down=right;
        finish(now,false);
    }
    void finish(ULONGLONG now,bool ending){
        if(!press)return;
        if(state(tag)>=7)taken=true;
        if(!ending&&now-press<500)return;
        press=0;line(taken?"tag, done by the game":"tag, not taken by the game",pressed);
        if(taken)return;
        if(auto* o=marks.find(pressed)){Marks::drop(*o);notify("Tag removed");}
        else if(marks.add(pressed))notify("Tagged on the map");
    }
} spotter;
}
