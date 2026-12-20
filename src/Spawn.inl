// The standalone BBC chainsaw uses the machete specification. Only holster it
// during a spawn window and never after a manual wheel selection.
struct SpawnGuard {
    static constexpr unsigned saw=0xed6e6008, hands=0x5595784f;
    Entity last{};
    ULONGLONG until=0,retry=0;
    bool dark=false,initial=true;
    unsigned attempts=0;
    void arm(Entity e,ULONGLONG now){
        last=e;until=now+4000;retry=0;attempts=0;
    }
    bool shouldHolster(unsigned weapon,bool manual,ULONGLONG now){
        if(!until||now>=until||manual||(weapon&&weapon!=hands&&weapon!=saw&&weapon!=0xa2719263)){
            until=0;return false;
        }
        if(weapon!=saw||now<retry||attempts>=3)return false;
        ++attempts;retry=now+500;return true;
    }
    void update(Entity e){
        if(!e.valid()){last={};until=0;dark=false;return;}
        auto now=GetTickCount64();
        bool faded=(read(0x20d007b80ab8d37full)&255)!=0;
        if(faded){dark=true;return;}
        if(!same(last,e)||dark){
            arm(e,now);dark=false;
            // A save can take over a minute to finish loading after the ped first exists.
            if(initial)until=now+180000;
        }
        if(!until)return;
        if(!g_active.load()||!g_weaponsOn||!weaponSelection)return;
        unsigned weapon=read(selected,e.a,e.b);
        bool manual=wheel::held()||(read(pressed,0u,0xac4bd4f1u)&255)||(read(pressed,0u,0x1f6d95e5u)&255);
        bool act=shouldHolster(weapon,manual,now);
        if(!until)initial=false;
        if(!act)return;
        if(initial){initial=false;until=now+2500;}
        vise_native_ctx_v1 c{};
        invoke(c,0xab6883f352096d4dull,0,e.a,e.b,hands,1u,0u,0u,0u,0u);
    }
} spawn;
