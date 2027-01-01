// Clubs slow the player down in two ways of their own: a highest pace set on the character, and a control layout without
// sprint in it. Both are lifted only while the mod is active, and not during a story mission. The pace is not put back
// afterwards: the script may have dropped it itself in the meantime, and the player would then be stuck at a walk.
struct Pace {
    static constexpr unsigned sprint=0x8ffc75d6u;
    static constexpr uint64_t clearCap=0x213b0a1d34b279b2ull;
    gear::Entity who{};float lifted=0;bool have=false;       // the cap this mod took off
    ULONGLONG since=0,noted=0,ran=0;unsigned lines=0,sent=0;
#ifdef SJM_TEST_PAD
    static inline bool testOn=false;static inline float testCap=0;
#endif
    // The movement component's highest pace: +14E8 set, +14E0 value (0 stand, 1 walk, 2 run, 3 sprint).
    static bool cap(float& v){
#ifdef SJM_TEST_PAD
        v=testCap;return testOn;
#else
        const uintptr_t at=player_comp(0x2c);
        if(!at||!*(volatile uint8_t*)(at+0x14e8))return false;
        v=*(volatile float*)(at+0x14e0);return std::isfinite(v);
#endif
    }
    static bool ask(uint64_t hash,gear::Entity e){vise_native_ctx_v1 c{};return invoke(c,hash,1,e.a,e.b)&&(c.returns[0]&0xff);}
    void tick(gear::Entity e,bool on,bool passOn,bool button,float stick,ULONGLONG now){
        vise_native_ctx_v1 c{};
        if(have&&(!e.valid()||e.a!=who.a||e.b!=who.b))have=false;       // another character: nothing of ours on him
        if(!e.valid())return;
        float v=0;
        const bool capped=cap(v)&&v<3.f;
        if(!on){have=false;since=0;return;}
        if(capped){
            if(!have||fabsf(v-lifted)>.01f)note("walking pace %.2f lifted",v);
            lifted=v;who=e;have=true;
            invoke(c,clearCap,0,e.a,e.b);
        }
        const bool want=button&&stick>.5f&&!(invoke(c,0xe2da35f466854298ull,1,e.a,e.b,0,0,1)&&(c.returns[0]&0xff));
        if(!want){since=0;return;}
        if(!since)since=now;
        const bool pressed=invoke(c,0x6a8da5b50c5de432ull,1,0u,sprint)&&(c.returns[0]&0xff);
        if(passOn&&now-since>=50&&(!pressed||now-ran<100)){invoke(c,0x045c4fa1175da798ull,0,0u,sprint,0x3f800000u);ran=now;++sent;}
        if(seatLog&&now-since>900&&now-noted>5000){
            noted=now;
            const bool fast=ask(0xd3f03e97a81ba832ull,e);
            char s[120];snprintf(s,sizeof s,"sprint: running=%d action seen=%d passed on=%u",fast,pressed,sent);
            if(++lines<200)contexts::equip::seatUse::write(s);
        }
    }
    void note(const char* f,float v){if(++lines>200)return;char s[80];snprintf(s,sizeof s,f,v);contexts::equip::seatUse::write(s);}
} pace;
