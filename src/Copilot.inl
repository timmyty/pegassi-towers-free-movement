// The game's own binocular view exists in the passenger seats of an aircraft, not in the pilot's. So while the
// helicopter hovers, LT with binoculars in hand moves the pilot to a free seat, with the helicopter frozen in
// place and its engine running. Putting the binoculars away moves him back. With no free seat, Scope is used.
struct Copilot {
    enum State{Idle,Going,There,Leaving};
    State state=Idle;
    Entity car{},me{};
    static inline uint64_t without[16]{};static inline unsigned withoutCount=0;   // models where it did not work
    static uint64_t kind(Entity car){vise_native_ctx_v1 c{};return invoke(c,0x6def2c9a2589560cull,1,car.a,car.b)?c.returns[0]:0;}
    int seat=-1,home=-1,best=-1;                 // best: a seat of this aircraft that had the view
    unsigned tried=0;
    bool useless=false,full=false,held=true;     // for this ride: no seat had the view; no seat was free
    ULONGLONG at=0,next=0,right=0,wrong=0,aim=0,gone=0,engine=0;
    bool active()const{return state!=Idle;}
    static bool in(Entity car,int seat,Entity who){
        vise_native_ctx_v1 c{};
        return invoke(c,0x8f49ac9944bf22ddull,2,car.a,car.b,unsigned(seat))&&same({c.returns[0],c.returns[1]},who);
    }
    static bool empty(Entity car,int seat){return (read(0x355b131b1fad3e4eull,car.a,car.b,unsigned(seat))&255)!=0;}
    // The first one holds it in place, the second only lets the engine run meanwhile.
    static void freeze(Entity car,bool on){
        vise_native_ctx_v1 c{};
        invoke(c,0xb9cc3597cc6ed20cull,0,car.a,car.b,unsigned(on));
        invoke(c,0x294e68ab82610485ull,0,car.a,car.b,unsigned(on));
    }
    static void turning(Entity car){
        vise_native_ctx_v1 c{};
        invoke(c,0x3465d18749b305ebull,0,car.a,car.b,1u,1u,0u);
        invoke(c,0xef04cb3267a60b06ull,0,car.a,car.b);
    }
    static void put(Entity who,Entity car,int seat){vise_native_ctx_v1 c{};invoke(c,0x61e3f9c208a4f29dull,0,who.a,who.b,car.a,car.b,unsigned(seat));}
    // Only the seat beside the pilot has the view, and not in aircraft that hand it the controls.
    int freeSeat(Entity car)const{
        const int n=std::clamp(int(read(0xea19d1f9563aa0e3ull,car.a,car.b)),0,12);
        auto good=[&](int i){return i!=home&&!(tried>>i&1)&&empty(car,i)&&!(read(0x8e42f445123dfa25ull,car.a,car.b,unsigned(i))&255);};
        return n>0&&good(0)?0:-1;
    }
    void sit(int to,ULONGLONG now){
        seat=to;state=Going;at=next=now;right=wrong=aim=gone=0;
        equip::seatUse::lifted=0;
        put(me,car,seat);
        char s[80];snprintf(s,sizeof s,"binoculars: pilot moved to seat %d",seat);equip::seatUse::write(s);
    }
    // This seat is no good. Try the next one, then give up for this ride.
    void another(const char* why,ULONGLONG now){
        equip::seatUse::write(why);tried|=1u<<seat;
        const int to=freeSeat(car);
        if(to>=0){sit(to,now);return;}
        useless=true;if(withoutCount<16)without[withoutCount++]=kind(car);notify("No seat here has that view, using the pilot's");
        leave("binoculars: no seat left to try",now);
    }
    // Gives the helicopter back. It is only ever left frozen while the state says so.
    void release(){
        if(car.valid())freeze(car,false);
        state=Idle;car={};seat=-1;held=true;
    }
    void stop(){
        if(active()&&me.valid()&&in(car,seat,me)&&empty(car,home))put(me,car,home);
        if(active())release();
        *this={};
    }
    void leave(const char* why,ULONGLONG now){
        equip::seatUse::write(why);
        state=Leaving;at=next=now;
    }
    void tick(Entity e,bool riding,bool wheelOpen,unsigned w,bool hovering,ULONGLONG now){
        const bool pull=PilotFire::pad().lt>90;
        const bool glasses=Hover::tool(w)==1;
        if(state==Idle){
            if(!riding){*this={};return;}
            // A pull that comes before the helicopter has stopped counts once it has.
            if(!pull){held=false;return;}
            if(held||!hovering||!glasses||wheelOpen||useless)return;
            const Entity craft=Hover::piloted(e,false,true);
            if(!craft.valid())return;
            const auto model=kind(craft);
            for(unsigned i=0;i<withoutCount;++i)if(without[i]==model){useless=true;return;}
            held=true;home=Hover::controlsSeat(craft);tried=0;
            const int to=freeSeat(craft);
            if(to<0){if(!full){full=true;notify("No free seat, looking from the pilot's seat");}return;}
            full=false;car=craft;me=e;engine=now+1000;
            freeze(car,true);turning(car);
            sit(to,now);
            return;
        }
        if(!same(e,me)){release();return;}
        const bool here=in(car,seat,e),driving=!here&&in(car,Hover::controlsSeat(car),e);
        if(state==Leaving){
            if(driving){turning(car);release();return;}
            if(now>=next&&now-at<1500){next=now+300;if(here&&empty(car,home))put(e,car,home);}
            if(now-at>1500||!riding){equip::seatUse::write("binoculars: could not take the pilot's seat back");release();}
            return;
        }
        if(driving){if(now-at>600){equip::seatUse::write("binoculars: already back at the controls");release();}return;}
        if(!here){
            // Got out, was pulled out or changed seats.
            if(!gone)gone=now;
            if(now-gone>900)release();
            return;
        }
        gone=0;
        if(seat==0&&home!=0&&now-at>150&&Hover::controlsSeat(car)==0){another("binoculars: seat 0 got the controls",now);return;}
        if(now>=engine){engine=now+1000;turning(car);}
        if(glasses){wrong=0;if(!right)right=now;}
        else{right=0;if(!wrong)wrong=now;}
        if(state==Going){
            if(right&&now-right>=200){state=There;at=now;notify("Put the binoculars away to fly");return;}
            if(now-at>2500){another("binoculars: they could not be held in that seat",now);return;}
            if(!glasses&&now-at>150&&now>=next){
                next=now+350;vise_native_ctx_v1 c{};
                invoke(c,0xab6883f352096d4dull,0,e.a,e.b,0xa120af7bu,1u,0u,0u,0u,0u);
            }
            return;
        }
        if(wrong&&!wheelOpen&&now-wrong>=250){leave("binoculars: put away, pilot goes back",now);return;}
        if(!pull||wheelOpen)aim=0;
        else if(read(0x46f61f889670ba90ull)&255){
            if(aim!=~0ull&&best!=seat){best=seat;char s[80];snprintf(s,sizeof s,"binoculars: the game's own view works in seat %d",seat);equip::seatUse::write(s);}
            aim=~0ull;
        }
        else if(!aim)aim=now;
        else if(aim!=~0ull&&now-aim>1300)another("binoculars: no aiming in that seat",now);
    }
} copilot;
