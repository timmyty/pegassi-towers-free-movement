// Guns under an open parachute. It is treated like a seat: what may be picked on the ground may be picked here. The game
// fires the small guns it knows there by itself with RB. For everything else, or if nothing happens while RB is held,
// PilotFire pulls the trigger towards the middle of the view, as it does for a pilot.
struct Glide {
    bool was=false,ours=false,shot=false;
    unsigned weapon=0;int tried=0,before=-1;ULONGLONG since=0,press=0;
    static inline bool told=false;
    // L3 looks through the scope and a second press ends it. LT is a sharp turn here.
    bool looking=false,clicked=true;
    bool look(bool gliding,bool wheelOpen,unsigned w){
        if(!gliding){looking=false;clicked=true;return false;}
        const WORD b=PilotFire::pad().buttons;
        const bool click=(b&XINPUT_GAMEPAD_LEFT_THUMB)&&!(b&XINPUT_GAMEPAD_RIGHT_THUMB);     // both together are the game's Focus
        if(click&&!clicked)looking=!looking;
        clicked=(b&XINPUT_GAMEPAD_LEFT_THUMB)!=0;
        if(wheelOpen||!w||w==SpawnGuard::hands||!(Hover::twoHanded(w)||Hover::tool(w)==1))looking=false;
        return looking;
    }
    static bool open(Entity e){return int(read(0x833686498630267dull,e.a,e.b))==2;}
    static unsigned inHand(Entity e){
        alignas(16) uint64_t gun[2]{};vise_native_ctx_v1 c{};
        return invoke(c,0x465fe2abc5781bb4ull,1,e.a,e.b,uintptr_t(gun),0u,0u)&&(c.returns[0]&255)?unsigned(gun[0]):0;
    }
    static int rounds(Entity e){alignas(16) uint64_t g[2]{};return PilotFire::guid(e,g)?PilotFire::clip(e,g):-1;}
    // A second before he touches down the gun goes away and the scope closes, so the game lands him with empty hands.
    bool down=false;ULONGLONG probed=0,clear=0,put=0;
    static float gap(Entity e,PilotFire::V from,PilotFire::V d,float far_){
        const unsigned all=Scope::kinds;Scope::kinds=3;      // ground, buildings and vehicles, not his gun or canopy
        const float n=Scope::near8(from,d,e,far_);Scope::kinds=all;return Scope::reached?n:1e6f;
    }
    // His speed comes from where he was a moment ago. The game's own velocity never warned in time under a canopy.
    struct Mark {PilotFire::V at{};ULONGLONG when=0;};
    Mark marks[6]{};int kept=0;
    float sink=0,speed=0,ground=1e6f;       // what was measured last, for the log
    void mark(PilotFire::V at,ULONGLONG now){
        if(kept&&now-marks[kept-1].when>400)kept=0;       // paused or loading
        if(kept==6){for(int i=0;i<5;++i)marks[i]=marks[i+1];kept=5;}
        marks[kept++]={at,now};
    }
    bool close(Entity e,ULONGLONG now){
        vise_native_ctx_v1 c{};
        if(!invoke(c,0x6c660bb25792a0f9ull,2,e.a,e.b,0u))return false;
        const PilotFire::V at{Hover::real(c.returns[0]),Hover::real(c.returns[0],true),Hover::real(c.returns[1])};
        if(!std::isfinite(at.x+at.y+at.z))return false;
        mark(at,now);
        const float s=(now-marks[0].when)/1000.f;
        PilotFire::V go{};
        if(s>.09f)go={(at.x-marks[0].at.x)/s,(at.y-marks[0].at.y)/s,(at.z-marks[0].at.z)/s};
        speed=sqrtf(go.x*go.x+go.y*go.y+go.z*go.z);sink=-go.z;ground=1e6f;
        if(!(speed<200)){kept=0;return false;}
        const float drop=std::max(0.f,sink)*1.2f+2.2f;      // his middle is about a metre above his feet
        const float probe=gap(e,at,{0,0,-1},drop+20);
        if(probe<1e5f)ground=probe;
        if(invoke(c,0x5f709c16f2c4a451ull,1,e.a,e.b,0u)){    // the game's own height, in case the probe finds nothing
            const float own=Hover::real(c.returns[0]);
            if(std::isfinite(own)&&own>.05f&&own<ground)ground=own;
        }
        if(ground<=drop)return true;
        const float path=speed*1.2f+1.2f;                    // a slope, a roof or a wall ahead
        if(speed>2&&gap(e,at,{go.x/speed,go.y/speed,go.z/speed},path)<=path)return true;
        alignas(16) uint64_t h[2]{};unsigned z;memcpy(&z,&at.z,4);
        return invoke(c,0x5d9d3fc0230c96f5ull,1,Hover::pack(at.x,at.y),uint64_t(z),uintptr_t(h))&&(c.returns[0]&255)&&at.z-Hover::real(h[0])<=drop&&at.z>Hover::real(h[0]);
    }
    void measured(const char* what){
        char s[160];snprintf(s,sizeof s,"parachute: %s, ground %.1f m, sinking %.1f m/s, speed %.1f m/s",what,ground<1e5f?ground:-1.f,sink,speed);equip::seatUse::write(s);
    }
    static void empty(Entity e){
        vise_native_ctx_v1 c{};invoke(c,0xab6883f352096d4dull,0,e.a,e.b,SpawnGuard::hands,1u,0u,0u,0u,0u);
    }
    bool landing(Entity e,unsigned w,ULONGLONG now){
        if(now-probed>=50){
            probed=now;const bool is=close(e,now);
            if(is){clear=0;if(!down){down=true;put=0;measured("about to land, weapon away");}}
            else if(down){if(!clear)clear=now;else if(now-clear>1500)down=false;}      // flew on over an edge
        }
        if(down&&w&&w!=SpawnGuard::hands&&now-put>=250){put=now;empty(e);}
        return down;
    }
    void say(const char* what,unsigned w,unsigned hand){
        char s[160];snprintf(s,sizeof s,"parachute: %s, selected %08X, in hand %08X, fired by %s",what,w,hand,ours?"the mod":"the game");equip::seatUse::write(s);
    }
    // True while the mod has to pull the trigger.
    bool tick(Entity e,bool gliding,bool wheelOpen,unsigned w,ULONGLONG now,bool aiming=false){
        if(!gliding){
            if(was){
                measured("closed or landed");
                if(!down&&weapon&&weapon!=SpawnGuard::hands)empty(e);      // at the latest now
            }
            *this={};return false;
        }
        if(!was){was=true;say("open",w,inHand(e));}
        if(!down&&!wheelOpen&&w&&w!=weapon&&Hover::tool(w)==1)notify("L3 looks through the binoculars");
        if(down||!w||w==SpawnGuard::hands||w==0xa2719263||Hover::tool(w)){weapon=down?0:w;ours=false;press=0;return false;}
        if(wheelOpen){since=now;press=0;return false;}
        if(w!=weapon){
            weapon=w;since=now;tried=0;press=0;shot=false;ours=Hover::twoHanded(w)||equip::seatUse::lifted.load()==w;
            say("weapon",w,inHand(e));
            if(Hover::twoHanded(w))notify("L3 aims through the scope, RB fires");      // each time one is taken out
            else if(!told){told=true;notify("RB fires at the middle of the view");}
        }
        if(now-since>700&&tried<3){
            const unsigned hand=inHand(e);
            if(hand!=w){
                ++tried;since=now;say("not in the hand, taken out again",w,hand);
                vise_native_ctx_v1 c{};invoke(c,0xab6883f352096d4dull,0,e.a,e.b,w,1u,0u,0u,0u,0u);
            }
        }
        if(!ours){
            const bool pull=(PilotFire::pad().buttons&XINPUT_GAMEPAD_RIGHT_SHOULDER)!=0;
            if(aiming)return true;      // the game would fire along its own view
            if(!pull){press=0;shot=false;return false;}
            if(!press){press=now;before=rounds(e);}
            if((read(0x32f80e5ecb9e97d7ull,e.a,e.b)&255)||(before>0&&rounds(e)<before))shot=true;
            if(!shot&&now-press>450&&before>0){ours=true;say("RB held and nothing fired",w,inHand(e));}
        }
        return ours;
    }
} glide;
