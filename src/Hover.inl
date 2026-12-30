// A longarm takes both hands: while the pilot holds one picked from the wheel, the helicopter's flight
// controls are off and it is slowed to a stop and kept where it is. The game still levels it by itself.
struct Hover {
    bool active=false,placed=false,started=false;
    float ax=0,ay=0,az=0;   // where to stay
    float vx=0,vy=0,vz=0;   // planned speed while braking, so sinking or wind does not add up
    ULONGLONG last=0;
    static float real(uint64_t v,bool high=false){float f;unsigned u=high?unsigned(v>>32):unsigned(v);memcpy(&f,&u,4);return f;}
    static uint64_t pack(float x,float y){unsigned a,b;memcpy(&a,&x,4);memcpy(&b,&y,4);return a|uint64_t(b)<<32;}
    static constexpr unsigned id(const char* name){
        unsigned h=0;while(*name){h+=unsigned(*name++);h+=h<<10;h^=h>>6;}
        h+=h<<3;h^=h>>11;return h+(h<<15);
    }
    static bool twoHanded(unsigned w){
        return (read(0xdca728e5a6798c28ull,w)&255)||(read(0xc0bfa362bbc41735ull,w)&255)||(read(0xc6f47cef4b193234ull,w)&255);
    }
    // Things that are aimed with both hands on them, like a longarm: 1 binoculars, 2 flashlight.
    static int tool(unsigned w){
        if(!g_gearOn||!w)return 0;
        return w==0xeba4bbde?2:w==0xa120af7b||(read(0x895ead2037acdcf1ull,w)&255)?1:0;
    }
    // Some aircraft can be flown from the seat beside the pilot's as well. The game keeps which of the two it is.
    static int controlsSeat(Entity car){
        vise_native_ctx_v1 c{};
        return invoke(c,0x6cab093019d8ab2full,1,car.a,car.b)&&int(c.returns[0])==0?0:-1;
    }
    // The aircraft this person pilots with its engine running, or nothing.
    static Entity piloted(Entity e,bool planes,bool airborne){
        vise_native_ctx_v1 c{};
        if(!invoke(c,0xe5d157829f6b52feull,2,e.a,e.b,0u))return {};
        const Entity car{c.returns[0],c.returns[1]};
        if(!car.valid()||!invoke(c,0x8f49ac9944bf22ddull,2,car.a,car.b,unsigned(controlsSeat(car)))||!same({c.returns[0],c.returns[1]},e))return {};
        if(!invoke(c,0x6def2c9a2589560cull,1,car.a,car.b))return {};
        const auto model=c.returns[0];
        if(!(read(0x6241eb3f464a92e9ull,model)&255)&&!(planes&&(read(0x535078529427c5e3ull,model)&255)))return {};
        if(!query(0xd33613cfe552cf8aull,car)||query(0x18afb44582a4e077ull,car)||
           (airborne&&!query(0xb68dff497791c813ull,car)))return {};
        return car;
    }
    // A car, truck, boat or anything else that is not flown or straddled, from any seat.
    static Entity road(Entity e){
        vise_native_ctx_v1 c{};
        if(!invoke(c,0xe5d157829f6b52feull,2,e.a,e.b,0u))return {};
        const Entity car{c.returns[0],c.returns[1]};
        if(!car.valid()||!invoke(c,0x6def2c9a2589560cull,1,car.a,car.b))return {};
        const auto model=c.returns[0];
        for(auto kind:{0x6241eb3f464a92e9ull,0x535078529427c5e3ull,0xdeda33888cce42e0ull,0xeafceb0e8164eabfull})
            if(read(kind,model)&255)return {};
        return car;
    }
    // The plane or helicopter this person rides in without flying it, or nothing.
    static Entity carried(Entity e){
        vise_native_ctx_v1 c{};
        if(!invoke(c,0xe5d157829f6b52feull,2,e.a,e.b,0u))return {};
        const Entity car{c.returns[0],c.returns[1]};
        if(!car.valid()||!invoke(c,0x8f49ac9944bf22ddull,2,car.a,car.b,unsigned(controlsSeat(car)))||same({c.returns[0],c.returns[1]},e)||
           !invoke(c,0x6def2c9a2589560cull,1,car.a,car.b))return {};
        const auto model=c.returns[0];
        return (read(0x6241eb3f464a92e9ull,model)&255)||(read(0x535078529427c5e3ull,model)&255)?car:Entity{};
    }
    void tick(Entity e,bool riding,unsigned w,unsigned chosen,ULONGLONG now){
        Entity car{};
        if(riding&&g_weaponsOn&&weaponSelection&&w&&w==chosen&&w!=SpawnGuard::saw&&w!=SpawnGuard::hands&&(twoHanded(w)||tool(w)))car=piloted(e,false,true);
        if(!car.valid()){
            if(active)notify("Flight controls back on");
            *this={};return;
        }
        if(!active){active=true;last=now;const int t=tool(w);
            notify(t==1?"Hovering. LT looks through the binoculars":t==2?"Hovering. LT aims the flashlight, RT switches it":"Hovering. LT aims, RT fires");}
        static constexpr unsigned stick[]={id("input_veh_fly_throttle_up"),id("input_veh_fly_throttle_down"),id("input_veh_fly_yaw_left"),
            id("input_veh_fly_yaw_right"),id("input_veh_fly_pitch_ud"),id("input_veh_fly_roll_lr"),id("input_veh_move_lr"),id("input_veh_move_ud")};
        vise_native_ctx_v1 c{};
        for(auto control:stick)invoke(c,0xf863094301664992ull,0,0u,control,1u);
        const float dt=std::min(.1f,std::max(.001f,float(now-last)/1000.f));last=now;
        if(!invoke(c,0x27306b56b7fa2d4eull,2,car.a,car.b,unsigned(-1)))return;
        float x=real(c.returns[0]),y=real(c.returns[0],true),z=real(c.returns[1]);
        const float speed=sqrtf(x*x+y*y+z*z);
        if(!(speed<400.f))return;
        if(!invoke(c,0x6c660bb25792a0f9ull,2,car.a,car.b,0u))return;
        const float px=real(c.returns[0]),py=real(c.returns[0],true),pz=real(c.returns[1]);
        if(!(fabsf(px)+fabsf(py)+fabsf(pz)<1e6f))return;
        if(!started){started=true;vx=x;vy=y;vz=z;}
        if(!placed){
            const float plan=sqrtf(vx*vx+vy*vy+vz*vz);
            const float keep=std::max(0.f,1.f-(plan*1.6f+1.f)*dt/std::max(plan,.01f));
            x=vx*=keep;y=vy*=keep;z=vz*=keep;
            if(plan*keep<.5f){placed=true;ax=px;ay=py;az=pz;}
        }
        if(placed){
            x=(ax-px)*1.5f;y=(ay-py)*1.5f;z=(az-pz)*1.5f;
            const float back=sqrtf(x*x+y*y+z*z);
            if(back>2.f){x*=2.f/back;y*=2.f/back;z*=2.f/back;}
        }
        unsigned zbits;memcpy(&zbits,&z,4);
        invoke(c,0x91692e90e3664484ull,0,car.a,car.b,pack(x,y),uint64_t(zbits));
    }
} hover;

// Motorcycles: a longarm can only be taken out while standing still, and the bike stays put until it is away.
struct Bike {
    Entity car{};           // the bike the player drives
    bool parked=false,told=false;
    static Entity driven(Entity e){
        vise_native_ctx_v1 c{};
        if(!invoke(c,0xe5d157829f6b52feull,2,e.a,e.b,0u))return {};
        const Entity v{c.returns[0],c.returns[1]};
        if(!v.valid()||!invoke(c,0x8f49ac9944bf22ddull,2,v.a,v.b,unsigned(-1))||!same({c.returns[0],c.returns[1]},e)||
           !invoke(c,0x6def2c9a2589560cull,1,v.a,v.b))return {};
        const auto model=c.returns[0];
        return (read(0xdeda33888cce42e0ull,model)&255)||(read(0xeafceb0e8164eabfull,model)&255)?v:Entity{};   // bike, quad
    }
    void tick(Entity e,bool riding,bool wheelOpen,unsigned w,unsigned chosen){
        namespace su=equip::seatUse;
        car=riding&&g_weaponsOn&&weaponSelection?driven(e):Entity{};
        if(!car.valid()){
            if(parked)notify("Riding controls back on");
            su::moving=false;*this={};return;
        }
        su::sort(&Hover::twoHanded);
        vise_native_ctx_v1 c{};
        const bool known=invoke(c,0x27306b56b7fa2d4eull,2,car.a,car.b,unsigned(-1));
        const float x=Hover::real(c.returns[0]),y=Hover::real(c.returns[0],true),z=Hover::real(c.returns[1]);
        const bool still=known&&x*x+y*y+z*z<1.f;
        su::moving=!still;
        if(wheelOpen&&!still&&!told){told=true;notify("Stop the bike to take out a longarm");}
        const bool out=w&&w==chosen&&w!=SpawnGuard::saw&&Hover::twoHanded(w);
        if(out!=parked){parked=out;notify(out?"RT fires, put the longarm away to ride":"Riding controls back on");}
        if(!parked)return;
        // The brake stays on until it has stopped. After that it would be reverse.
        for(auto control:{Hover::id("input_veh_accelerate"),Hover::id("input_veh_brake"),Hover::id("input_veh_handbrake")})
            if(still||control!=Hover::id("input_veh_brake"))invoke(c,0xf863094301664992ull,0,0u,control,1u);
    }
} bike;
