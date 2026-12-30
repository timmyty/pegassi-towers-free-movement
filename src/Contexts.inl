// 1.0.2.1. Runs on the VISE gameplay tick only. No key listener or light hook.
namespace contexts {
using gear::Entity;
bool same(Entity a,Entity b){return a.a==b.a && a.b==b.b;}
constexpr uint64_t anyVehicle=0xe2da35f466854298ull;
constexpr uint64_t dive=0xAC66D0CB3FDB7965ull, seat=0x124601077D955A79ull,
 permission=0x6442E99B24BDFAB4ull, enable=0xA29B3EAACAEDDFDAull,
 launched=0x45C31B9F8782A497ull, timer=0x582C0998B0981713ull,
 inWater=0x53BB98DC221A3EDAull, selected=0xA8FED2547BDA3A0Full,
 highlight=0x4406F5C340A186E4ull, pressed=0x6A8DA5B50C5DE432ull;
constexpr unsigned grenade=0xc24e18bf, detonate=0x73846677;
template<class... A> unsigned read(uint64_t hash,A... a){
    vise_native_ctx_v1 c{};
    return invoke(c,hash,1,a...)?unsigned(c.returns[0]):0;
}
bool query(uint64_t hash,Entity e){return (read(hash,e.a,e.b)&255)!=0;}
bool signature(uintptr_t off,const char* bytes,size_t len){
    return g_base && !memcmp(reinterpret_cast<void*>(g_base+off),bytes,len);
}
// The underwater native changes bit 29 of the player's component 0x20.
// Capture only changes we made. Never force a preexisting permission off.
int flag(Entity e){
    if(!e.valid() || !signature(0x4abd9ed,"\xba\xff\xff\xff\xdf\x23\x56\x10",8))return -1;
    auto ped=reinterpret_cast<uintptr_t(*)(const Entity*)>(g_base+RVA_ENTITY_TO_PTR)(&e);
    if(!ped)return -1;
    auto h=*reinterpret_cast<uint32_t*>(ped+0x9c);
    auto slot=reinterpret_cast<uintptr_t(*)(uint32_t)>(g_base+0x4eda820)(h);
    return slot?int((*reinterpret_cast<volatile uint32_t*>(slot+0x10)>>29)&1):-1;
}
struct Grant{
    Entity owner{};
    ULONGLONG retry=0;
    template<class Get,class Set> void sync(Entity target,Get get,Set set,ULONGLONG now){
        if(owner.valid()&&!same(owner,target)){
            int prior=get(owner);
            if(prior==1&&!set(owner,false))return;
            owner={};retry=0;
        }
        if(!target.valid()||now<retry)return;
        int bit=get(target);
        if(bit==0){
            if(set(target,true)&&get(target)==1)owner=target;
            else retry=now+1000;
        }
    }
} grant;
bool setPermission(Entity e,bool on){
    vise_native_ctx_v1 c{};
    bool ok=invoke(c,permission,0,e.a,e.b,unsigned(on));
    int after=flag(e);
    return ok&&after==int(on);
}

#include "WaterGrenades.inl"
namespace gameAim{void attach();void detach();}
namespace spotting{void attach();void detach();}
#include "WeaponCheck.inl"
#include "WheelChecks.inl"
#include "Spawn.inl"
#include "Hover.inl"
#include "Fire.inl"
#include "GameAim.inl"
#include "ScopeView.inl"
#include "ScopeBook.inl"
#include "Scope.inl"
#include "Glide.inl"
#include "Spotting.inl"
#include "Copilot.inl"

unsigned lastMode=0;
// A shot nobody pulled the trigger for is worth a line in the log.
struct ShotWatch {
    bool was=false;unsigned lines=0;ULONGLONG calm=0,quiet=0;
    void tick(Entity e,bool riding,bool wet,ULONGLONG now){
        const bool shot=(read(0x32f80e5ecb9e97d7ull,e.a,e.b)&255)!=0;
        const Pad p=PilotFire::pad();
        const bool key=(GetAsyncKeyState(VK_LBUTTON)&0x8000)!=0,rb=(p.buttons&XINPUT_GAMEPAD_RIGHT_SHOULDER)!=0;
        // Bursts go on a little after letting go.
        if(key||rb||(p.rt>30&&(!riding||p.lt>90)))calm=now+400;
        if(shot&&!was&&now>calm&&now>quiet&&lines<30){
            ++lines;quiet=now+1000;char s[160];
            snprintf(s,sizeof s,"shot without a trigger: %08X, %s, LT %u RT %u, buttons %04X, aim camera=%u",read(selected,e.a,e.b),
                riding?"in a vehicle":wet?"in water":"on foot",p.lt,p.rt,p.buttons,read(0x46f61f889670ba90ull)&255);
            equip::seatUse::write(s);
        }
        was=shot;
    }
} shotWatch;
Entity lastPlayer{};
struct SwimFallback {
    ULONGLONG until=0;
    bool armed=false;
    bool check(unsigned w,bool swimming,bool manual,ULONGLONG now){
        if(swimming&&w==0x362c337e){armed=true;until=now+5000;}
        if(!armed)return false;
        if(swimming)until=now+5000;
        if(now>=until){armed=false;return false;}
        if(w!=SpawnGuard::saw)return false;
        armed=false;
        return !manual;
    }
} fallback;
struct DrawCheck {
    static constexpr unsigned pistol=0x362c337e;
    ULONGLONG closed=0,next=0;
    unsigned start=0;
    bool attempted=false;
    void tick(Entity e,bool before,bool down,bool riding,ULONGLONG now){
        if(!g_weaponsOn||!weaponSelection||riding){*this={};return;}
        if(down){
            if(!before){*this={};start=read(selected,e.a,e.b);}
            return;
        }
        if(before){closed=now;next=now+100;}
        if(!closed||now<next)return;
        auto elapsed=now-closed;
        if(elapsed>2000){*this={};return;}
        next=now+200;
        unsigned choice=read(selected,e.a,e.b);
        alignas(16) uint64_t held[2]{};
        vise_native_ctx_v1 ctx{};
        bool valid=invoke(ctx,0x465fe2abc5781bb4ull,1,e.a,e.b,uintptr_t(held),0u,0u);
        bool found=valid&&(ctx.returns[0]&255);
        Entity obj{};
        if(invoke(ctx,0x650f4a03c4c6f56cull,2,e.a,e.b,0u))obj={ctx.returns[0],ctx.returns[1]};
        bool prop=obj.valid()&&!same(obj,e);
        if(choice!=pistol&&!(lastMode==1&&equip::swimUse::longarm(choice))){if(choice&&choice!=start)attempted=true;return;}
        if(prop||(found&&unsigned(held[0])==choice)){attempted=true;return;}
        if(!valid||attempted||start==choice||elapsed<600||elapsed>1300||
           (found&&held[0]&&held[0]!=SpawnGuard::hands&&held[0]!=0xa2719263))return;
        attempted=true;
        if(read(0x0742f4121381b7f0ull,e.a,e.b,0u)&255)return;
        invoke(ctx,0xab6883f352096d4dull,0,e.a,e.b,choice,1u,0u,0u,0u,0u);
    }
} drawCheck;
bool torchPressed=false;
void torch(Entity e,bool button){
    const bool edge=button&&!torchPressed;
    torchPressed=button;
    if(!edge)return;
    vise_native_ctx_v1 c{};
    if(!invoke(c,0x650f4a03c4c6f56cull,2,e.a,e.b,0u))return;
    Entity obj{c.returns[0],c.returns[1]};
    if(!obj.valid()||!invoke(c,0x0edaf24c4f42011dull,1,obj.a,obj.b))return;
    unsigned next=!(c.returns[0]&255);
    invoke(c,0xf293ff178df6cd4bull,0,obj.a,obj.b,next);
}

void stop(){
    drawCheck={};fallback={};torchPressed=false;equip::swimUse::reset();equip::seatUse::tick(false,false,0);hover={};bike={};copilot.stop();scope.stop();seatTorch={};seatAim={};pilotFire.stop();glide={};equip::seatUse::gliding=false;spotting::spotter.stop();spotting::marks.clear();
    wheel::reset();
    if(lastPlayer.valid())equip::clear();
    grant.sync({},flag,setPermission,0);
    lastMode=0;
    lastPlayer={};pool={};
}
void update(Entity e){
    if(!g_active.load()||!e.valid()||(!g_weaponsOn&&!g_gearOn)){stop();return;}
    if(!same(e,lastPlayer)){stop();lastPlayer=e;}
    const bool wet=waterMode&&query(dive,e);
    const bool swimming=wet||(waterMode&&query(0xed6a4b3d621cd89cull,e));
    const bool inside=vehicleMode&&(query(seat,e)||(read(anyVehicle,e.a,e.b,0u,0u,1u)&255));
    const bool gliding=vehicleMode&&!inside&&!swimming&&Glide::open(e),riding=inside||gliding;   // an open parachute counts as a seat
    equip::seatUse::gliding=gliding;
    grant.sync(swimming&&g_weaponsOn?e:Entity{},flag,setPermission,GetTickCount64());
    if(g_weaponsOn&&waterMode&&wetGrenades)pool.tick(e,wet);
    else pool={};
    unsigned mode=unsigned(swimming)+2u*unsigned(riding);

    const auto now=GetTickCount64();
    unsigned w=(mode||fallback.armed)?read(selected,e.a,e.b):0;
    if(!g_weaponsOn||!weaponSelection||riding)fallback={};
    else if(mode||fallback.armed){
        bool manual=wheel::previous||wheel::held()||wheel::release>now+600||
            (read(pressed,0u,0xac4bd4f1u)&255)||(read(pressed,0u,0x1f6d95e5u)&255);
        if(fallback.check(w,swimming,manual,now)){
            vise_native_ctx_v1 change{};
            invoke(change,0xab6883f352096d4dull,0,e.a,e.b,SpawnGuard::hands,1u,0u,0u,0u,0u);
            w=read(selected,e.a,e.b);
        }
    }
    if(g_weaponsOn&&weaponSelection&&waterMode)equip::swimUse::classify();
    if(!mode)w=0;
    const bool equipped=mode==1&&w&&w!=0xa2719263;
    const bool rod=equipped&&(read(0x1bbef7cf5a536b85ull,w)&255);
    const bool use=equipped&&!rod&&(g_gearOn||g_weaponsOn);
    const bool showWheel=g_gearOn||(g_weaponsOn&&weaponSelection);
    vise_native_ctx_v1 c{};
    auto allow=[&](unsigned id){invoke(c,enable,0,0u,id,1u);};
    if(mode&&controls){
        if(showWheel){allow(0xac4bd4f1);allow(0x1f6d95e5);} // Open wheel menu, select item wheel
        if(g_weaponsOn){
            allow(detonate);
            if(swimming&&!riding&&!rod){allow(0x07ce1e61);allow(0xf84fa74f);allow(0xe30cd707);}
            if(riding){
                // Driver aim, reload, passenger aim. The attacks only while aiming: RT is also the accelerator, and
                // the passenger's or the aircraft's attack switched on for a driver can fire a gun just taken out.
                for(auto id:{0xd7cafcefu,0xe3b41daeu,0xee2804d0u})allow(id);
                if(PilotFire::pad().lt>90||(GetAsyncKeyState(VK_RBUTTON)&0x8000))
                    for(auto id:{0xf4330038u,0x27ad4433u,0x1d71d7aau})allow(id);
                if(weaponSelection)for(auto id:{0x889a626fu,0x0c97bac7u,0x24e94299u})allow(id);
            }
        }
    }
    const bool wasOpen=wheel::previous!=0;
    wheel::refresh(e,mode,showWheel,use,rod);
    equip::seatUse::tick(riding,wheel::previous!=0||wheel::follow(mode,now),riding?read(selected,e.a,e.b):0);
    if(!Scope::shown.load()&&(riding||PilotFire::pad().lt>90))Scope::learnFlip(PilotFire::pad());
    scopeBook.tick(e,!mode||(riding&&!swimming&&!Scope::shown.load()&&Hover::tool(read(selected,e.a,e.b))==1),now);
    copilot.tick(e,(Scope::gameOff||!gameAim::canShow())&&riding&&!swimming&&g_gearOn&&weaponSelection&&controls,wheel::previous!=0,riding?read(selected,e.a,e.b):0,hover.active&&hover.placed,now);
    if(!copilot.active())hover.tick(e,riding&&!swimming,riding?read(selected,e.a,e.b):0,equip::seatUse::chosen.load(),now);
    bike.tick(e,riding&&!swimming,wheel::previous!=0,riding?read(selected,e.a,e.b):0,equip::seatUse::chosen.load());
    Entity carrier{};bool onRoad=false,landed=false;
    {
        const bool seated=riding&&!swimming&&g_weaponsOn&&weaponSelection&&controls;
        const unsigned now_=riding?read(selected,e.a,e.b):0;
        Entity craft{};
        if(seated&&now_&&now_!=SpawnGuard::hands){
            craft=bike.parked?bike.car:Hover::piloted(e,false,false);
            if(!bike.parked&&!hover.active&&Hover::piloted(e,false,true).valid())craft={};   // flying: LT is needed for that
        }
        const bool glasses=Hover::tool(now_)==1;
        if(glasses&&hover.active&&(Scope::gameOff||!gameAim::canShow())&&!copilot.useless&&!copilot.full)craft={};   // the game's own view, from a passenger seat
        if(copilot.active())craft={};
        int asked=-1;
        if(gliding){craft=seated?e:Entity{};onRoad=true;const bool down=seated&&glide.landing(e,now_,now);asked=glide.look(seated&&!down,wheel::previous!=0,now_);}   // he is his own vehicle
        else glide.look(false,false,0);
        if(!gliding&&!copilot.active()&&seated&&now_&&now_!=SpawnGuard::hands&&!craft.valid()){
            // In a passenger seat the game aims most small guns itself. This is for what it cannot aim there.
            static ULONGLONG since=0;
            static ULONGLONG pulled_=0;static bool ours=false;   // binoculars as a passenger: the game first
            if(!glasses||PilotFire::pad().lt<=90){pulled_=0;ours=false;}
            if(!glasses)carrier=Hover::carried(e);
            if(!carrier.valid()&&(glasses||Hover::twoHanded(now_))){
                // A longarm in a car: LT is its sight, not the brake or reverse. Always for the driver, whom the game lets
                // take one in some vehicles and then neither aims nor fires it. For others only if this mod allowed it.
                carrier=Hover::road(e);
                if(carrier.valid()&&glasses&&!Copilot::in(carrier,-1,e)){
                    if(PilotFire::pad().lt>90){
                        if(!pulled_)pulled_=now;
                        if(!ours&&now-pulled_>500&&!(read(0xb4913ded09cecb3aull)&255))ours=true;
                    }
                    if(!ours)carrier={};
                }else if(carrier.valid()&&!glasses&&equip::seatUse::lifted.load()!=now_&&!Copilot::in(carrier,-1,e))carrier={};
                onRoad=carrier.valid();
                if(onRoad){
                    craft=carrier;vise_native_ctx_v1 c2{};
                    for(auto pedal:{Hover::id("input_veh_brake"),Hover::id("input_veh_car_brake"),Hover::id("input_veh_boat_brake"),Hover::id("input_veh_draft_brake")})
                        invoke(c2,0xf863094301664992ull,0,0u,pedal,1u);
                    // The game would aim along its own camera, so while the sight is open its shots are ours.
                    if(Scope::shown.load())for(auto id:{0xf4330038u,0x27ad4433u})invoke(c2,0xf863094301664992ull,0,0u,id,1u);
                    if(Scope::standing.load())for(auto pedal:{Hover::id("input_veh_accelerate"),Hover::id("input_veh_car_accelerate"),Hover::id("input_veh_boat_accelerate")})
                        invoke(c2,0xf863094301664992ull,0,0u,pedal,1u);
                }
            }
            if(carrier.valid()&&!onRoad&&(read(0xe4070d404d3f7933ull,e.a,e.b)&255))carrier={};
            if(!carrier.valid()||PilotFire::pad().lt<=90||(read(0x46f61f889670ba90ull)&255))since=0;
            else if(!since)since=now;
            if(!onRoad&&since&&now-since>450&&Hover::twoHanded(now_))craft=carrier;
        }
        // On the ground the pilot's RT is free as well, as long as it does not lift off.
        landed=craft.valid()&&!onRoad&&!carrier.valid()&&!hover.active&&!bike.parked&&Scope::shown.load()&&PilotFire::scoped;
        if(landed){vise_native_ctx_v1 c3{};invoke(c3,0xf863094301664992ull,0,0u,Hover::id("input_veh_fly_throttle_up"),1u);}
        scope.tick(e,seated&&(g_gearOn||now_!=0xa120af7b),wheel::previous!=0,now_,craft,now,onRoad,asked);
        if(asked==1&&scope.wait)glide.looking=false;     // it ended by itself: a new press is needed
        seatTorch.tick(e,seated,now_,craft,hover.active,now);
        seatAim.tick(e,seated&&!gliding&&!Scope::shown.load()&&!hover.active,now_,now);
    }
    const unsigned pulled=PilotFire::pulls;
    const bool glideFire=glide.tick(e,gliding&&g_weaponsOn&&weaponSelection&&controls,wheel::previous!=0,gliding?read(selected,e.a,e.b):0,now,Scope::shown.load()!=0);
    if(glideFire){vise_native_ctx_v1 c4{};invoke(c4,0xf863094301664992ull,0,0u,0x07ce1e61u,1u);}   // one shot, not the game's as well
    else if(gliding&&controls&&g_weaponsOn&&!wheel::previous)allow(0x07ce1e61);
    if(gliding)carrier=glideFire?e:Entity{};
    pilotFire.tick(e,riding&&!swimming,wheel::previous!=0,riding?read(selected,e.a,e.b):0,
        hover.active||landed||bike.parked||(carrier.valid()&&PilotFire::scoped&&(!onRoad||Scope::standing)),now,carrier.valid()?carrier:bike.car,carrier.valid());
    {   // The trigger was pulled in the sight and nothing came of it: say why.
        static bool was=false;static ULONGLONG since=0;static unsigned lines=0;
        const Pad p=PilotFire::pad();const bool now_=Scope::shown.load()&&(p.rt>90||(p.buttons&XINPUT_GAMEPAD_RIGHT_SHOULDER));
        if(PilotFire::pulls!=pulled)since=0;else if(now_&&!was)since=now;
        const bool tapped=!now_&&since!=0;       // let go again without a shot
        was=now_;
        if(since&&std::max(pilotFire.next,pilotFire.quiet)>since)since=0;    // the gun was not ready yet, nothing odd
        if(since&&(tapped||now-since>250)&&lines<40){
            since=0;++lines;alignas(16) uint64_t gun[2]{},g[2]{};vise_native_ctx_v1 q{};char s[260];
            invoke(q,0x465fe2abc5781bb4ull,1,e.a,e.b,uintptr_t(gun),0u,0u);const bool known=PilotFire::guid(e,g);
            snprintf(s,sizeof s,"trigger pulled, no shot: selected %08X, in hand %08X, RT %u, buttons %04X, hovering=%d landed=%d road=%d, blocked=%d, loading=%d, rounds %d, wait %lld ms",
                read(selected,e.a,e.b),unsigned(gun[0]),p.rt,p.buttons,hover.active,landed,onRoad,PilotFire::blocked.load(),PilotFire::loading.load(),known?PilotFire::clip(e,g):-1,
                (long long)std::max(pilotFire.next,pilotFire.quiet)-(long long)now);
            equip::seatUse::write(s);
        }
        if(tapped)since=0;
    }
    shotWatch.tick(e,riding,swimming,now);
    static ULONGLONG checkHeld=0;
    if(riding&&wheel::previous)checkHeld=now+900;
    else if(checkHeld&&(now>=checkHeld||!riding)){
        checkHeld=0;alignas(16) uint64_t gun[2]{};vise_native_ctx_v1 look{};
        if(riding&&invoke(look,0x465fe2abc5781bb4ull,1,e.a,e.b,uintptr_t(gun),0u,0u)){
            char line[80];snprintf(line,sizeof line,"after the wheel: selected %08X, held %08X",read(selected,e.a,e.b),unsigned(gun[0]));
            equip::seatUse::write(line);
        }
    }
    drawCheck.tick(e,wasOpen,wheel::previous!=0,riding,now);
    if(g_gearOn&&binocularScan){   // people and vehicles in the binoculars can be tagged and studied here as well
        const unsigned in=mode?read(selected,e.a,e.b):0;
        const bool up=in&&(in==0xa120af7b||(read(0x895ead2037acdcf1ull,in)&255))&&!wheel::previous&&
            (Scope::shown.load()?Scope::shown.load()==Scope::Binoculars:PilotFire::pad().lt>90&&(read(0xb4913ded09cecb3aull)&255));
        Entity skip=e;
        if(up&&riding){vise_native_ctx_v1 v{};if(invoke(v,0xe5d157829f6b52feull,2,e.a,e.b,0u)&&(v.returns[0]||v.returns[1]))skip={v.returns[0],v.returns[1]};}
        spotting::spotter.tick(e,up,skip,now);
    }
    // Let the native firearm task handle ammunition, firing rate and projectiles.
    bool trigger=swimming&&controls&&use&&!wheel::previous&&
        w!=0x9c7767fe&&((read(pressed,0u,0xf84fa74fu)|read(pressed,0u,0x07ce1e61u))&255);
    bool binocular=trigger&&g_gearOn&&w==0xa120af7b;
    torch(e,trigger&&g_gearOn&&w==0xeba4bbde&&(read(pressed,0u,0x07ce1e61u)&255));
    bool gun=trigger&&g_weaponsOn&&w!=0xeba4bbde&&!binocular&&(w==0x362c337e||equip::swimUse::longarm(w)||(read(0x114246a28fa41d68ull,w)&255));
    bool permitted=(w==0x362c337e||w==0x9c7767fe||equip::swimUse::longarm(w))?(g_weaponsOn&&weaponSelection):g_gearOn;
    bool scoped=mode==1&&permitted&&controls&&wheelChecks&&!wheel::previous;
    equip::swimUse::selectKey(scoped?w:0,now);
    if(gun)allow(0x0283c582u);
    if(controls&&rod&&!wheel::previous){
        for(auto id:{0x07ce1e61u,0x0283c582u,0xf84fa74fu,0x39a4436eu,0xda8c7153u})
            invoke(c,0xf863094301664992ull,0,0u,id,1u);
    }
    if(controls&&use&&!wheel::previous&&g_gearOn){
        for(auto id:{0xb73bca77u,0xf19be385u,0xb28318c0u,0xb38b30fbu,0xb9e15b6eu,0x733901f3u,0x8ec57d08u})allow(id);
        if(w==0xa120af7b||(read(0x895ead2037acdcf1ull,w)&255)){allow(0x2e864a4d);allow(0x31466c30);}
    }
    if(controls&&g_gearOn&&!rod&&wheel::follow(mode,GetTickCount64())&&!wheel::previous){
        // Enable game prompts after release. Do not synthesize a press.
        for(auto id:{0xb73bca77u,0xf19be385u,0xb28318c0u})allow(id);
    }
    lastMode=mode;
}
}
