// With SeatLog = 1: what became of each press of the jump button on foot, and what the game had in force.
struct JumpLog {
    ULONGLONG at=0;bool held=false,moved=false;unsigned shown=0;float z=0,rise=0;int seen=0,ways=0;unsigned gate=0,changes=0;WORD last=0,all=0;bool said=false;float push=0;
    static bool is(uint64_t hash,uint64_t a,uint64_t b){vise_native_ctx_v1 c{};return invoke(c,hash,1,a,b)&&(c.returns[0]&0xff);}
    static bool on(unsigned id){vise_native_ctx_v1 c{};return invoke(c,0x6a8da5b50c5de432ull,1,0u,id)&&(c.returns[0]&0xff);}
    void tick(gear::Entity e,const float (&p)[3],const Buttons& b,bool space,Story story,ULONGLONG now,float stick=0){
        if(!seatLog||!e.valid()||shown>=150)return;
        vise_native_ctx_v1 c{};
        // The game's own jump request counts too, whichever device or button it came from.
        const bool x=b.has(XINPUT_GAMEPAD_X)||space||on(0xd9d0e1c0u),edge=x&&!held;held=x;
        if(WORD any=b.down[0]|b.down[1]|b.down[2]|b.down[3];any&&any!=last&&changes<40){      // proves whether the pad is seen at all
            ++changes;char s[90];snprintf(s,sizeof s,"pad buttons: %04X %04X %04X %04X",b.down[0],b.down[1],b.down[2],b.down[3]);
            contexts::equip::seatUse::write(s);
        }
        last=b.down[0]|b.down[1]|b.down[2]|b.down[3];
        if(!said){said=true;char s[90];snprintf(s,sizeof s,"pad routes answering: %d %d %d %d",b.there[0],b.there[1],b.there[2],b.there[3]);contexts::equip::seatUse::write(s);}
        if(edge&&!at){
            if(invoke(c,0xe2da35f466854298ull,1,e.a,e.b,0,0,1)&&(c.returns[0]&0xff))return;
            at=now;seen=0;moved=false;rise=0;gate=jumpGate::gates();z=p[2];ways=b.which(XINPUT_GAMEPAD_X)|(space?16:0);all=0;
            push=stick;
        }
        if(!at)return;
        ways|=b.which(XINPUT_GAMEPAD_X);all|=last;
        int k=0;for(unsigned id:{0xd9d0e1c0u,0xfbd7b3e6u,0xa4db0458u,0x6db8c62fu}){if(on(id))seen|=1<<k;++k;}
        moved|=is(0xff5f4068312543a6ull,e.a,e.b)||is(0xb74019dcac1734b0ull,e.a,e.b)||is(0x0a8cf4a1ee838f2eull,e.a,e.b);
        rise=std::max(rise,p[2]-z);
        if(now-at<1200)return;
        at=0;++shown;
        char s[420];
        snprintf(s,sizeof s,"jump press: stick %.1f, asked %u yes %u lifted %u refused %u causes %02X last %02X, climb asked %u yes %u areas %u scan %03X want %X height %.2f, rise=%.2f task=%d, read by=%X buttons=%04X, game actions=%X, gates=%X, club=%d mod on=%d story=%d at %.0f %.0f %.0f",
                 push,jumpMark::asked.exchange(0),jumpMark::plain.exchange(0),jumpMark::lifted.exchange(0),jumpMark::refused.exchange(0),jumpMark::causes.exchange(0),jumpMark::last.load(),clubClimb::asked.exchange(0),clubClimb::yes.exchange(0),clubClimb::areas.exchange(0),clubClimb::seen.exchange(0),clubClimb::wanted.load(),clubClimb::height.load(),rise,int(moved),ways,all,seen,gate,int(ClubJump::club(e)),int(g_active.load()),int(story),p[0],p[1],p[2]);
        contexts::equip::seatUse::write(s);
        snprintf(s,sizeof s,"  scan: dropped %u kept %u why %X kinds %X surface %08X %08X",clubClimb::dropped.exchange(0),clubClimb::kept.exchange(0),
                 clubClimb::reasons.exchange(0),clubClimb::kinds.exchange(0),clubClimb::surface.exchange(0),clubClimb::surface2.exchange(0));
        contexts::equip::seatUse::write(s);
    }
} jumpLog;
