// Looking through binoculars or a sight from a seat. The game has no aiming animation there, so a scripted
// camera is put at the pilot's eyes while LT is held. It is only used while the vehicle is kept in place, or
// a helicopter stands on the ground, so LT is not needed for flying.
struct Scope {
    using V=PilotFire::V;
    enum Kind{Off,Binoculars,Sniper,Sight,Lamp};
    static inline std::atomic<int> shown{Off};
    static inline std::atomic<float> power{1};
    static inline std::atomic<ULONGLONG> until{0};
    static inline std::atomic_bool standing{false};  // in a car that stood still when LT was pulled: RT fires
    static inline std::atomic_bool real_{false};   // the gun's own scope is in the picture, nothing is drawn over it
    static inline V lampAt{},lampTo{};          // for the flashlight: eyes and direction
    static inline V viewAt{},viewTo{};static inline float viewFov=16;   // for scanning: what the picture shows
    static inline float lampWall=99;            // distance to the inside of the vehicle
    static constexpr float wide=50.f,deg=.01745329252f;
    unsigned cam=0,weapon=0,before=0;
    float low=4,high=35;         // zoom range, from the real scope when it was seen on foot
    Kind kind=Off,previous=Off;
    float yaw=0,pitch=0,fov=wide,want=wide;
    float gameYaw=0,gamePitch=0;
    V eye;                       // from the vehicle, smoothed
    int ticks=0,foreign=0;
    static inline bool gameOff=false;static inline int failures=0;   // the game's own camera did not come up in a seat, so the mod's is used
    bool byGame=false,confirmed=false,skipGame=false;ULONGLONG began=0,lost=0;
    ScopeView own;Entity rider{};bool hinted=false,reported=false,anchored=false;   // anchored: the camera is fastened to the vehicle
    ULONGLONG clickAt=0,opened=0;float clickZoom=0;bool touched=false;   // R3 and the game's own two zoom steps
    bool road=false,clicked=true;   // in a moving car: fixed to it, R3 changes the zoom because the left stick steers
    V local;
    static inline bool flipped=false;bool wait=true,check=true,told=false,warned=false;
    ULONGLONG last=0,warn=0;
    static uint64_t z(float f){unsigned u;memcpy(&u,&f,4);return u;}
    static float wrap(float a){while(a>3.14159265f)a-=6.2831853f;while(a<-3.14159265f)a+=6.2831853f;return a;}
    static float real(uint64_t v,bool high=false){return Hover::real(v,high);}
    static bool angles(uint64_t hash,float& y,float& p){
        vise_native_ctx_v1 c{};
        if(!invoke(c,hash,2,2u))return false;
        p=real(c.returns[0]);y=real(c.returns[1]);return std::isfinite(y+p);
    }
    static bool where(uint64_t hash,Entity e,V& v){
        vise_native_ctx_v1 c{};
        if(!invoke(c,hash,2,e.a,e.b,0u))return false;
        v={real(c.returns[0]),real(c.returns[0],true),real(c.returns[1])};return std::isfinite(v.x+v.y+v.z);
    }
    // Between the world and the vehicle's own axes.
    static bool turn(uint64_t hash,Entity car,V in,V& out){
        vise_native_ctx_v1 c{};
        if(!invoke(c,hash,2,car.a,car.b,Hover::pack(in.x,in.y),z(in.z)))return false;
        out={real(c.returns[0]),real(c.returns[0],true),real(c.returns[1])};return std::isfinite(out.x+out.y+out.z);
    }
    static constexpr uint64_t toLocal=0xd3651963b68394e5ull,toWorld=0x4f1ed7b7e7660cd7ull;
    static bool head(Entity e,V& v){
        vise_native_ctx_v1 c{};
        if(!invoke(c,0xbf1794b1e83f8039ull,2,e.a,e.b,21030u,0ull,0ull))return false;
        v={real(c.returns[0]),real(c.returns[0],true),real(c.returns[1])};return std::isfinite(v.x+v.y+v.z);
    }
    static V along(float y,float p){return {-sinf(y)*cosf(p),cosf(y)*cosf(p),sinf(p)};}
    static bool genuine(Kind k){return k==Sniper||k==Binoculars;}   // seen through a real part, not over the barrel
    static float limitLow(Kind k){return k==Sight?18.f:k==Lamp?25.f:4.f;}
    static float limitHigh(Kind k){return k==Sight?42.f:k==Lamp?60.f:k==Sniper?25.f:35.f;}
    // Distance to the first thing within 8 m, or 99. Glass lets it through. What was hit is kept in struck.
    static inline unsigned kinds=31;
    static inline bool reached=false;
    static inline Entity struck{},lifted{};      // lifted: the gun held up to the eye. It is never in its own way.
    static float near8(V from,V d,Entity skip,float far_=8.f){
        const V to{from.x+d.x*far_,from.y+d.y*far_,from.z+d.z*far_};struck={};reached=false;
        vise_native_ctx_v1 c{};
        if(!invoke(c,0x5ce1aa79c886f927ull,1,Hover::pack(from.x,from.y),z(from.z),Hover::pack(to.x,to.y),z(to.z),lifted.valid()?kinds&~16u:kinds,skip.a,skip.b,7u))return 99;
        const auto ray=c.returns[0];
        alignas(16) uint64_t hit[2]{},at[2]{},normal[2]{},what[2]{};
        if(!ray||!invoke(c,0xaef704e212175383ull,1,ray,uintptr_t(hit),uintptr_t(at),uintptr_t(normal),uintptr_t(what),0u)||
           unsigned(c.returns[0])!=2||!(hit[0]&255))return 99;
        const float x=real(at[0])-from.x,y=real(at[0],true)-from.y,w=real(at[1])-from.z;
        const float n=sqrtf(x*x+y*y+w*w);
        struck={what[0],what[1]};reached=true;
        return n<far_+.1f?n:99;
    }
    // Distance to the vehicle itself, or 99. It is the vehicle if the same probe goes on when the vehicle is left out.
    // Leaving out the player instead also leaves out the vehicle he sits in, so nothing is left out in the first probe,
    // and his own hands or gun are stepped over.
    static float body(V from,V d,Entity car){
        float gone=0;
        for(int i=0;i<4;++i){
            const V p{from.x+d.x*gone,from.y+d.y*gone,from.z+d.z*gone};
            const float all=near8(p,d,{});
            if(all>98.f)return 99;
            if(lifted.valid()&&same(struck,lifted)){gone=std::max(gone+all+.1f,1.4f);continue;}
            if(near8(p,d,car)>all+.25f)return gone+all;
            gone+=all+.1f;
            if(gone>8.f)return 99;
        }
        return 99;
    }
    // For any camera mod that wants to make way. A plain process variable, so neither needs the other.
    static void announce(bool on){
        static bool said=false;
        if(!on){if(said)SetEnvironmentVariableW(L"VI_AIM_VIEW",nullptr);said=false;return;}
        wchar_t v[32];swprintf(v,32,L"%llu",GetTickCount64()+250);
        SetEnvironmentVariableW(L"VI_AIM_VIEW",v);said=true;
    }
    float focus=0;bool stopped=false;
    // How long the gun has been in his hands. Straight after the wheel the game is still busy handing it over, and that
    // never ends when the gun is taken away from the hand in the middle of it: it cannot be fired then.
    static inline unsigned quick=500,slow=1500;
    unsigned handGun=0;ULONGLONG handSince=0;
    bool handed(Entity e,unsigned w,ULONGLONG now){
        alignas(16) uint64_t gun[2]{},g[2]{};vise_native_ctx_v1 c{};
        const unsigned in=invoke(c,0x465fe2abc5781bb4ull,1,e.a,e.b,uintptr_t(gun),0u,0u)?unsigned(gun[0]):0;
        if(in!=w||!in){handGun=0;return false;}
        if(handGun!=w){handGun=w;handSince=now;}
        const auto ms=now-handSince;
        return ms>=quick&&(ms>=slow||((read(0x0d0d98b647f35d6bull,e.a,e.b)&255)&&PilotFire::guid(e,g)));
    }
    void close(){
        if(byGame&&confirmed){
            char s[200];snprintf(s,sizeof s,"look ended: %u frames, the game's own aim input on in %u, camera placed in %u, missed %u",
                gameAim::frames.load(),gameAim::pressed.load(),gameAim::posed.load(),gameAim::missed.load());
            equip::seatUse::write(s);
        }
        gameAim::frames=gameAim::pressed=gameAim::posed=gameAim::missed=0;
        shown=Off;until=0;lifted={};focus=0;stopped=false;
        announce(false);gameAim::ask(false);gameAim::show(nullptr);byGame=confirmed=false;began=lost=0;own.end(rider);real_=standing=false;reported=anchored=false;
        if(cam){
            vise_native_ctx_v1 c{};
            invoke(c,0x1b6bd1b0ccd7ee98ull,0,0u,0u,0u,1u,0u,0u);
            invoke(c,0x9ec7ff3778d6a435ull,0,cam,0u);
            invoke(c,0x2802aebab1981f49ull,0,cam,0u);
        }
        cam=0;kind=Off;ticks=foreign=0;last=0;shown=Off;until=0;PilotFire::scoped=PilotFire::blocked=false;
    }
    void stop(){close();const bool h=hinted;*this={};hinted=h;}
    static bool settles(unsigned w){return Hover::twoHanded(w);}
    bool open(Entity e,Entity car,Kind k,unsigned w){
        V h,at;float y,p;
        if(!head(e,h)||!where(0x6c660bb25792a0f9ull,car,at)||!angles(0x7a22d9359fd97a42ull,y,p))return false;
        eye={h.x-at.x,h.y-at.y,h.z-at.z};
        if(eye.x*eye.x+eye.y*eye.y+eye.z*eye.z>400.f)return false;
        yaw=y;pitch=std::clamp(p,-1.45f,1.45f);fov=wide;
        low=limitLow(k);high=limitHigh(k);
        unsigned parts=0;const ScopeBook::Page* seen=nullptr;const Entity held=k==Lamp?Entity{}:ScopeBook::inHand(e,w);
        if(k!=Lamp){
            unsigned list[40],n=0;
            parts=ScopeBook::fitted(held,list,n);
            if(const auto* page=scopeBook.find(w,parts)){
                low=page->low;high=page->high;seen=page;
                if(k!=Binoculars)k=page->first&&low<26.f?Sniper:Sight;
                if(before!=(w^parts)){before=w^parts;previous=k;want=high;}
            }
        }
        want=std::clamp(want,low,high);
        if(previous!=k)want=k==Sniper?14.f:k==Binoculars?16.f:k==Lamp?55.f:30.f;
        vise_native_ctx_v1 c{};
        byGame=genuine(k)&&!gameOff&&!skipGame&&gameAim::canShow();
        if(!byGame){
        if(!invoke(c,0xd81d29f467466460ull,1,26379945u,Hover::pack(h.x,h.y),z(h.z),Hover::pack(pitch,0),z(yaw),z(fov),0u,2u))return false;
        cam=unsigned(c.returns[0]);
        if(!cam||!invoke(c,0x89b028fbeac52ba8ull,1,cam)||!(c.returns[0]&255)){cam=0;return false;}
        }
        rider=e;
        if(genuine(k)){
            // With the game's own camera nothing is held up: it draws its scope itself and leaves the gun out, as it does with
            // binoculars. The gun in front of it was a second scope, and taken from his hand the game stops using it.
            if(seen&&seen->placed()&&k!=Binoculars&&(!byGame||holdScopeUp)&&!own.begin(e,held,car,seen->eye,seen->ahead,seen->up))equip::seatUse::write("scope: the gun could not be held up");
            if(!hinted&&!byGame&&k!=Binoculars&&(!seen||seen->drawn<0)){hinted=true;notify("Aim this scope on foot for 2 seconds to get its real view here");}
        }
        if(cam){
        invoke(c,0x8d59ec9b56dbfd7dull,0,cam,z(own.on?seen->near_:.05f));
        invoke(c,0x9be7e061ba0276ecull,0,cam,0u);
        invoke(c,0x9ec7ff3778d6a435ull,0,cam,1u);
        invoke(c,0x1b6bd1b0ccd7ee98ull,0,1u,0u,0u,1u,0u,0u);
        }
        want=std::clamp(want,low,high);kind=previous=k;ticks=foreign=0;angles(0xa7d6a859fdad2d4aull,gameYaw,gamePitch);
        if(k!=Binoculars){
            // An airframe whose collision has no openings at all would stop every shot. Then it is not used.
            int free=0,all=0;
            for(unsigned group:{31u,511u}){
                kinds=group;free=all=0;
                for(int a=0;a<12;++a)for(float b:{-.6f,-.25f,.1f}){
                    const V d=along(a*.5235988f,b);++all;
                    free+=body({h.x+d.x*.2f,h.y+d.y*.2f,h.z+d.z*.2f},d,car)>98.f;
                }
                if(free<all)break;
            }
            check=k!=Lamp&&free*20>=all&&free<all;
            char s[128];snprintf(s,sizeof s,"sight: %d of %d directions leave the vehicle (probe %u), body check %s",free,all,kinds,check?"on":"off");
            equip::seatUse::write(s);
        }else check=false;
        return true;
    }
    // The game's camera did not come up: the next pull uses the mod's.
    void fallBack(const char* why,ULONGLONG now){
        char s[420];int n=snprintf(s,sizeof s,"sight: the game's own camera is not used, %s; ",why);
        gameAim::state(s+n,sizeof s-n);equip::seatUse::write(s);
        if(++failures>=3)gameOff=true;
        close();skipGame=true;
    }
    // Hands the camera's place to the game, in the vehicle's axes.
    bool pose(Entity car,V fixed,V f){
        ScopeView::Axes c;if(!ScopeView::axes(car,c))return false;
        gameAim::Pose p;
#ifdef SJM_TEST_PAD
        p.car=testCar;
#else
        // 526E340 only answers for people. 7BA630 is the one for anything that can move, as the attach native uses it.
        static const bool known=signature(0x7ba630,"\x56\x48\x83\xec\x20",5);
        if(!known)return false;
        p.car=reinterpret_cast<uintptr_t(*)(const Entity*)>(g_base+0x7ba630)(&car);
#endif
        float m[12];
        if(!gameAim::peek(p.car+0x40,m,sizeof m))return false;
        // The object has to agree with what the script side says about the vehicle.
        if(fabsf(m[0]-c.x.x)+fabsf(m[1]-c.x.y)+fabsf(m[4]-c.y.x)+fabsf(m[5]-c.y.y)+fabsf(m[8]-c.z.x)+fabsf(m[10]-c.z.z)>.25f)return false;
        const float flat=std::max(1e-4f,sqrtf(f.x*f.x+f.y*f.y));
        const V r{f.y/flat,-f.x/flat,0},u=ScopeView::cross(r,f);
        const V lr=ScopeView::inside(c,r),lf=ScopeView::inside(c,f),lu=ScopeView::inside(c,u);
        auto set=[](float* to,V v){to[0]=v.x;to[1]=v.y;to[2]=v.z;};
        set(p.at,fixed);set(p.right,lr);set(p.ahead,lf);set(p.up,lu);p.fov=fov;
        gameAim::show(&p);return true;
    }
#ifdef SJM_TEST_PAD
    static inline uintptr_t testCar=0;
#endif
    // Which way up is up for the player, seen while the game's camera follows the stick.
    static void learnFlip(const Pad& p){
        static float last=0;static bool known=false;float y,x;
        if(fabsf(p.ry)<=.45f){known=false;return;}
        const bool ok=angles(0xa7d6a859fdad2d4aull,y,x);const float d=x-last;
        if(ok&&known&&fabsf(d)>1e-3f&&fabsf(d)<.2f)flipped=d*p.ry<0;
        known=ok;last=x;
    }
    void look(const Pad& p,float dt){
        auto dead=[](float v){return fabsf(v)<.16f?0.f:(v-(v>0?.16f:-.16f))/.84f;};
        const float x=dead(p.rx),y=dead(p.ry),scale=tanf(fov*.5f*deg)/tanf(wide*.5f*deg);
        float gy,gp;const bool known=!byGame&&angles(0xa7d6a859fdad2d4aull,gy,gp);   // the game's camera is this one then
        // The game's own camera still turns with the stick, with the player's speed and inversion settings.
        // It can also stop at a limit or turn back by itself, so it only counts while the stick is moved.
        const float dy=known?wrap(gy-gameYaw):0,dp=known?gp-gamePitch:0;
        if(known){gameYaw=gy;gamePitch=gp;}
        if(x)yaw+=(dy*-x>1e-5f&&fabsf(dy)<.3f?dy:-x*fabsf(x)*2.4f*dt)*scale;
        if(y){
            const bool moved=fabsf(dp)>1e-4f&&fabsf(dp)<.3f;
            if(moved&&fabsf(y)>.3f)flipped=dp*y<0;
            pitch+=(moved?dp:(flipped?-y:y)*fabsf(y)*1.6f*dt)*scale;
        }
        yaw=wrap(yaw);pitch=std::clamp(pitch,-1.45f,1.45f);
        if(road){
            const bool click=(p.buttons&XINPUT_GAMEPAD_RIGHT_THUMB)!=0;
            // The game has the same two steps for its scopes and R3 changes them as well. Its picture is only right when
            // the zoom is the one of its step, so its step decides. Where it has none R3 changes the zoom here.
            const float step=byGame?gameAim::zoom():-1;const auto now=GetTickCount64();
            if(click&&!clicked){touched=true;clickAt=now;clickZoom=step;if(step<0){want=want>sqrtf(low*high)?low:high;clickAt=0;}}
            if(clickAt){
                if(fabsf(step-clickZoom)>.04f){want=step>clickZoom?low:high;clickAt=0;}
                else if(now-clickAt>300){want=want>sqrtf(low*high)?low:high;clickAt=0;}
            }else if(!touched&&step>=0&&now-opened<900)want=step>.5f?low:high;
            clicked=click;
        }else want=want*expf(-dead(p.ly)*1.3f*dt);
        // The D-pad zooms everywhere, up is closer.
        const int pad=((p.buttons&XINPUT_GAMEPAD_DPAD_UP)!=0)-((p.buttons&XINPUT_GAMEPAD_DPAD_DOWN)!=0);
        if(pad){want=want*expf(-pad*1.8f*dt);touched=true;}
        want=std::clamp(want,low,high);
        fov+=(want-fov)*std::min(1.f,dt*14.f);
    }
    static Kind kindOf(unsigned w){
        if(!w||w==SpawnGuard::hands||w==SpawnGuard::saw||w==0xa2719263)return Off;
        if(w==0xeba4bbde)return Lamp;
        if(w==0xa120af7b||(read(0x895ead2037acdcf1ull,w)&255))return Binoculars;
        if(!Hover::twoHanded(w)||(read(0xc6f47cef4b193234ull,w)&255))return Hover::twoHanded(w)?Sight:Off;
        return read(0x7bfb8d1a95299ab7ull,w)&255?Sniper:Sight;
    }
    // asked: 1 or 0 instead of LT, which steers a parachute.
    void tick(Entity e,bool riding,bool wheelOpen,unsigned w,Entity car,ULONGLONG now,bool driving=false,int asked=-1){
        const Pad p=riding&&car.valid()&&w?PilotFire::pad():Pad{};
        const bool pull=asked<0?p.lt>90:asked!=0&&riding&&car.valid()&&w,settled=!riding||!w||!settles(w)||handed(e,w,now);
        if(!pull)wait=skipGame=false;
        if(!pull||wait||wheelOpen||w!=(cam||byGame?weapon:w)||(read(0x7030af245d52aa90ull,e.a,e.b)&255)){
            if(cam||byGame){close();wait=pull;}
            return;
        }
        if(!cam&&!byGame){
            const Kind k=kindOf(w);
            if(!k){wait=true;return;}
            // Only a gun that is taken up to the eye.
            const auto* page=settled||(gameAim::canShow()&&!gameOff&&!skipGame)?nullptr:scopeBook.find(w,0);
            if(!settled&&!(gameAim::canShow()&&!gameOff&&!skipGame)&&(k==Sniper||(page&&page->first)))return;
            alignas(16) uint64_t gun[2]{};vise_native_ctx_v1 c{};
            if(k!=Binoculars&&k!=Lamp&&(!invoke(c,0x465fe2abc5781bb4ull,1,e.a,e.b,uintptr_t(gun),0u,0u)||unsigned(gun[0])!=w))return;
            road=driving;clicked=true;touched=false;clickAt=0;opened=GetTickCount64();
            if(!open(e,car,k,w)){close();wait=true;equip::seatUse::write("sight: the camera could not be made");return;}
            began=now;
            weapon=w;last=now;
            V first;const bool based=head(e,first)&&turn(toLocal,car,first,local);
            if(!based){road=false;own.end(e);}
            if(byGame&&!based){fallBack("the eyes could not be found",now);return;}
            anchored=road||own.on||byGame;
            if(road&&kind!=Binoculars){
                vise_native_ctx_v1 v{};
                if(invoke(v,0x27306b56b7fa2d4eull,2,car.a,car.b,unsigned(-1))){
                    const float x=real(v.returns[0]),y=real(v.returns[0],true),u=real(v.returns[1]);standing=x*x+y*y+u*u<1.f;
                }
            }
            if(!told){told=true;notify(kind==Binoculars?"Right stick looks, D-pad up and down zoom":standing?"Right stick looks, D-pad up and down zoom, RT or RB fires":road?"Right stick looks, D-pad up and down zoom, RB fires":"Right stick looks, D-pad up and down or left stick zoom");}
        }
        const float dt=std::min(.1f,std::max(.001f,float(now-last)/1000.f));last=now;
        announce(true);gameAim::ask(genuine(kind));
        // What the game has on the D-pad waits until he looks up again.
        for(const char* name:{"input_phone","input_character_wheel","input_multiplayer_info","input_hud_special","input_veh_headlight"}){
            vise_native_ctx_v1 n{};invoke(n,0xf863094301664992ull,0,0u,Hover::id(name),1u);
        }
        look(p,dt);
        V h,at;
        if(!head(e,h)||!where(0x6c660bb25792a0f9ull,car,at)){close();wait=true;return;}
        // Breathing and other small movements of the head are smoothed out, the vehicle's own are kept.
        const float ease=std::min(1.f,dt*6.f);
        eye.x+=(h.x-at.x-eye.x)*ease;eye.y+=(h.y-at.y-eye.y)*ease;eye.z+=(h.z-at.z-eye.z)*ease;
        const V d=along(yaw,pitch);
        V from{at.x+eye.x+d.x*.2f,at.y+eye.y+d.y*.2f,at.z+eye.z+d.z*.2f+.04f},fixed;
        bool attached=false;
        if(anchored){
            V l,w1;
            if(turn(toLocal,car,h,l)){
                local.x+=(l.x-local.x)*ease;local.y+=(l.y-local.y)*ease;local.z+=(l.z-local.z)*ease;
                if(turn(toWorld,car,local,w1)){
                    from={w1.x+d.x*.2f,w1.y+d.y*.2f,w1.z+d.z*.2f+.04f};
                    attached=turn(toLocal,car,from,fixed);
                }
            }
        }
        viewAt=from;viewTo=d;viewFov=fov;
        // Freecam puts its own view on top. Then this one cannot be seen.
        V seen;vise_native_ctx_v1 c{};
        if(++ticks>6&&(!byGame||confirmed)&&invoke(c,0x13d4be90acad1fdaull,2)){
            seen={real(c.returns[0]),real(c.returns[0],true),real(c.returns[1])};
            const float x=seen.x-from.x,y=seen.y-from.y,u=seen.z-from.z;
            foreign=x*x+y*y+u*u>(road?49.f:9.f)?foreign+1:0;
            if(foreign>10){
                close();wait=true;
                if(!warned){warned=true;notify("Another camera is active. Leave Freecam to use the sight");equip::seatUse::write("sight: another camera is active");}
                return;
            }
        }
        if(byGame){
            if(!attached||!pose(car,fixed,d)){fallBack("the vehicle's place is not known",now);return;}
            if(own.on&&!own.place(e,fixed,d,true)){own.end(e);equip::seatUse::write("scope: the gun did not stay in front of the camera");}
            const bool seen_=gameAim::showing();
            if(seen_){confirmed=true;lost=0;failures=0;}else if(!lost)lost=now;
            if(!confirmed&&now-began>900){fallBack("the game did not switch to it",now);return;}
            if(confirmed&&lost&&now-lost>700){close();wait=true;equip::seatUse::write("sight: the game's camera went away");return;}
            real_=true;
        }else if(attached){
            // Fixed to the car, so it does not lag behind at speed. The direction stays the player's.
            invoke(c,0x904f5a6d023f2080ull,0,cam,car.a,car.b,Hover::pack(fixed.x,fixed.y),z(fixed.z),1u);
            invoke(c,0xf52878e69c20597eull,0,cam,Hover::pack(pitch,0),z(yaw),2u,1u);
            invoke(c,0x77262bd6d89991a6ull,0,cam,z(fov));
            if(own.on){
                const bool ok=own.place(e,fixed,d);real_=ok;
                if(!ok){own.end(e);equip::seatUse::write("scope: the gun did not stay in front of the camera");}
            }
        }else invoke(c,0x47c2b2f55b844000ull,0,cam,Hover::pack(from.x,from.y),z(from.z),Hover::pack(pitch,0),z(yaw),z(fov),0u,21u,21u,2u,1u,0u);
        lifted=own.on?own.gun:Entity{};
        // Focus on what the middle of the view shows. Left alone the camera focuses on the nearest thing, the scope itself.
        if(kind!=Lamp&&cam){
            const float skip=own.on?1.5f:.3f,ahead=near8({from.x+d.x*skip,from.y+d.y*skip,from.z+d.z*skip},d,car,300.f);
            const float want_=reached?skip+ahead:300.f;
            focus=focus>0?focus*powf(want_/focus,std::min(1.f,dt*12.f)):want_;
            invoke(c,0xe48a98cdee0cd449ull,0,cam,z(focus));
        }
        PilotFire::scoped=true;
        const bool closed=check&&!road;      // out of a car's window the game itself lets him shoot
        const float wall=closed||kind==Lamp?body(from,d,car):99;
        PilotFire::blocked=closed&&wall<98.f;
        if(PilotFire::blocked&&!stopped&&(p.rt>90||p.buttons&XINPUT_GAMEPAD_RIGHT_SHOULDER)){
            stopped=true;char s[96];snprintf(s,sizeof s,"shot held back: the vehicle is %.2f m in front of the eye",wall);equip::seatUse::write(s);
        }
        if(kind==Lamp){lampAt=from;lampTo=d;lampWall=wall;}
        if(genuine(kind)&&!reported&&ticks>45){
            reported=true;char s[440];int n=snprintf(s,sizeof s,"scope %08X in the seat, camera of the %s: gun held up=%d, right place=%d, view %.1f, scoped aim=%u, ready=%u; ",w,byGame?"game":"mod",own.on,own.good,fov,read(0xb4913ded09cecb3aull)&255,read(0x0d0d98b647f35d6bull,e.a,e.b)&255);
            gameAim::state(s+n,sizeof s-n);equip::seatUse::write(s);
        }
        shown=kind;power=tanf(wide*.5f*deg)/tanf(fov*.5f*deg);until=GetTickCount64()+200;
    }
} scope;

// The flashlight lights up by itself in a seat. While hovering RT switches it, and what the middle of the view
// points at is lit too, because the hand does not follow the view there.
struct SeatTorch {
    static constexpr unsigned item=0xeba4bbde;
    bool on=true,held=true,logged=false;
    ULONGLONG since=0,next=0;
    void tick(Entity e,bool riding,unsigned w,Entity car,bool hovering,ULONGLONG now){
        if(!riding||w!=item||!g_gearOn){*this={};return;}
        if(!since)since=now;
        if(hovering){
            const bool pull=PilotFire::pad().rt>90;
            if(pull&&!held){on=!on;next=0;}
            held=pull;
        }
        vise_native_ctx_v1 c{};
        if(now-since>300&&now>=next){
            next=now+300;
            Entity obj{};alignas(16) uint64_t gun[2]{};
            const bool hand=invoke(c,0x465fe2abc5781bb4ull,1,e.a,e.b,uintptr_t(gun),0u,0u)&&unsigned(gun[0])==item;
            if(hand&&invoke(c,0x650f4a03c4c6f56cull,2,e.a,e.b,0u))obj={c.returns[0],c.returns[1]};
            bool lit=false;
            if(obj.valid()&&!same(obj,e)&&invoke(c,0x0edaf24c4f42011dull,1,obj.a,obj.b)){
                lit=(c.returns[0]&255)!=0;
                if(lit!=on)invoke(c,0xf293ff178df6cd4bull,0,obj.a,obj.b,unsigned(on));
            }
            if(!logged&&(lit||now-since>3000)){
                logged=true;char s[80];snprintf(s,sizeof s,"flashlight: in hand=%d, object=%d, lit=%d",hand,obj.valid(),lit);equip::seatUse::write(s);
            }
        }
        if(!on||!hovering||!car.valid()||now-since<300)return;
        auto light=[&](float x,float y,float u,float range,float power){
            vise_native_ctx_v1 l{};
            invoke(l,0xf206d80b2d261fb3ull,0,Hover::pack(x,y),Scope::z(u),255u,244u,225u,Scope::z(range),Scope::z(power));
        };
        const bool looking=Scope::shown.load()==Scope::Lamp;
        if(looking){
            // Inside the cabin. Where its wall is not known, a small light a little ahead of the eyes does it.
            const bool wall=Scope::lampWall<98.f;
            const float at=wall?std::max(.15f,Scope::lampWall-.25f):.55f;
            const auto& o=Scope::lampAt;const auto& d=Scope::lampTo;
            light(o.x+d.x*at,o.y+d.y*at,o.z+d.z*at,wall?1.8f:1.3f,wall?5.f:2.5f);
            if(wall)return;
        }
        PilotFire::V to;PilotFire::Shot shot;
        if(!PilotFire::target(car,to,shot)||!shot.hit||shot.range>90.f)return;
        vise_native_ctx_v1 v{};
        if(!invoke(v,0x6c660bb25792a0f9ull,2,car.a,car.b,0u))return;
        // Put the lamp a little back from the surface, towards the vehicle.
        float x=Hover::real(v.returns[0])-to.x,y=Hover::real(v.returns[0],true)-to.y,u=Hover::real(v.returns[1])-to.z;
        const float n=std::max(.1f,sqrtf(x*x+y*y+u*u)),back=std::min(2.5f,n*.5f)/n;
        light(to.x+x*back,to.y+y*back,to.z+u*back,std::min(14.f,5.f+shot.range*.12f),24.f*(1.f-shot.range/120.f));
    }
} seatTorch;

// What the game itself does in a seat where it has its own aiming. Only a log line for each weapon and seat.
struct SeatAim {
    unsigned weapon=0,seen=0;ULONGLONG since=0;
    void tick(Entity e,bool riding,unsigned w,ULONGLONG now){
        if(!riding||!w||w==SpawnGuard::hands||w==0xa2719263){*this={};return;}
        if(w!=weapon){*this={};weapon=w;}
        if(PilotFire::pad().lt<=90){since=0;return;}
        if(!since)since=now;
        if(seen&1||now-since<700)return;
        seen=1;
        vise_native_ctx_v1 c{};
        if(!invoke(c,0xe5d157829f6b52feull,2,e.a,e.b,0u))return;
        const Entity car{c.returns[0],c.returns[1]};int seat=-9;
        for(int i=-1;i<8&&seat==-9;++i)if(invoke(c,0x8f49ac9944bf22ddull,2,car.a,car.b,unsigned(i))&&same({c.returns[0],c.returns[1]},e))seat=i;
        char s[128];snprintf(s,sizeof s,"seat %d, LT with %08X: aim camera=%u, first person aim=%u, drive-by=%u, lifted by this mod=%d",seat,w,
            read(0x46f61f889670ba90ull)&255,read(0xb4913ded09cecb3aull)&255,read(0xe4070d404d3f7933ull,e.a,e.b)&255,equip::seatUse::lifted.load()==w);
        equip::seatUse::write(s);
    }
} seatAim;

void drawScope(const vise_draw_api_v1* d){
    const int k=Scope::shown.load();
    if(!k||!d->draw_rect||GetTickCount64()>=Scope::until.load())return;
    const float w=d->viewport_width,h=d->viewport_height,cx=w*.5f,cy=h*.5f;
    auto black=[&](float x,float y,float a,float b){if(a>0)d->draw_rect(d->ctx,x,y,a,b,0,0,0,1,0);};
    if(k==Scope::Lamp||Scope::real_.load())return;
    if(k!=Scope::Sight){
        const float r=h*(k==Scope::Binoculars?.44f:.46f),apart=k==Scope::Binoculars?h*.27f:0;
        constexpr int rows=360;
        const float tall=h/rows;
        for(int i=0;i<rows;++i){
            const float y=(i+.5f)*tall-cy,half=r*r>y*y?sqrtf(r*r-y*y)+apart:0;
            // Between two circles the notch above and below stays black.
            const float notch=half>apart?std::max(0.f,apart-(half-apart)):0;
            if(!half){black(0,i*tall-.5f,w,tall+1);continue;}
            black(0,i*tall-.5f,cx-half,tall+1);black(cx+half,i*tall-.5f,w-cx-half,tall+1);
            if(notch>0)black(cx-notch,i*tall-.5f,notch*2,tall+1);
        }
    }
    const bool stop=PilotFire::blocked.load();
    if(k==Scope::Sniper){
        const float t=std::max(1.f,h/1080.f),r=h*.46f,gap=h*.018f,red=stop?.9f:0;
        d->draw_rect(d->ctx,cx-r,cy-t*.5f,r-gap,t,red,0,0,.9f,0);d->draw_rect(d->ctx,cx+gap,cy-t*.5f,r-gap,t,red,0,0,.9f,0);
        d->draw_rect(d->ctx,cx-t*.5f,cy-r,t,r-gap,red,0,0,.9f,0);d->draw_rect(d->ctx,cx-t*.5f,cy+gap,t,r-gap,red,0,0,.9f,0);
    }
    if(d->draw_text){
        char s[24];const int n=snprintf(s,sizeof s,"%.1fx",Scope::power.load());
        vise_str_view_t text=view(s);(void)n;
        d->draw_text(d->ctx,cx,h*.85f,text,1.f,1,1,1,.85f,VISE_TEXT_ALIGN_CENTER);
    }
}
