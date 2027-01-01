// Firing from a helicopter's or plane's pilot seat. The game has no aiming animation there, so its own
// aiming never starts. _SHOOT_TRIGGER_AT_COORDS (4BDE9F0) pulls the trigger of the weapon in hand and
// does not look at the seat: same gun, sound, flash and bullet. Shots go to the middle of the view.
struct Pad{WORD buttons=0;BYTE rt=0,lt=0;float rx=0,ry=0,ly=0,lx=0;};
#ifdef SJM_TEST_PAD
Pad testPad;
const float* testView=nullptr;
#endif
using ReadPad=DWORD(WINAPI*)(DWORD,XINPUT_STATE*);
// The import the runner reads the pad through. Freecam and menus hide input there when it is theirs,
// so reading the same slot keeps their button presses from firing a gun.
ReadPad* padSlot(HMODULE module){
    auto* base=reinterpret_cast<unsigned char*>(module);
    if(!base||reinterpret_cast<IMAGE_DOS_HEADER*>(base)->e_magic!=IMAGE_DOS_SIGNATURE)return nullptr;
    auto* nt=reinterpret_cast<IMAGE_NT_HEADERS64*>(base+reinterpret_cast<IMAGE_DOS_HEADER*>(base)->e_lfanew);
    auto& dir=nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if(!dir.VirtualAddress)return nullptr;
    for(auto* d=reinterpret_cast<IMAGE_IMPORT_DESCRIPTOR*>(base+dir.VirtualAddress);d->Name;++d){
        if(_stricmp(reinterpret_cast<char*>(base+d->Name),"xinput1_4.dll")||!d->OriginalFirstThunk)continue;
        auto* names=reinterpret_cast<IMAGE_THUNK_DATA64*>(base+d->OriginalFirstThunk);
        auto* slots=reinterpret_cast<IMAGE_THUNK_DATA64*>(base+d->FirstThunk);
        for(;names->u1.AddressOfData;++names,++slots)
            if(!IMAGE_SNAP_BY_ORDINAL64(names->u1.Ordinal)&&
               !strcmp(reinterpret_cast<char*>(reinterpret_cast<IMAGE_IMPORT_BY_NAME*>(base+names->u1.AddressOfData)->Name),"XInputGetState"))
                return reinterpret_cast<ReadPad*>(&slots->u1.Function);
    }
    return nullptr;
}
// The runner's exe, or the library that holds its code in the native versions of Tequila and VODKA.
inline ReadPad* runnerPadSlot(){
    for(const wchar_t* part:{(const wchar_t*)nullptr,L"tequila_native.dll",L"hustler_game.dll"}){
        HMODULE m=GetModuleHandleW(part);
        if(ReadPad* s=m?padSlot(m):nullptr)return s;
    }
    return nullptr;
}
struct PilotFire {
    struct V{float x=0,y=0,z=0;};
    static inline std::atomic<ULONGLONG> mark{0};   // aiming mark shown until
    static inline std::atomic_bool loading{false};
    static inline unsigned pulls=0;          // times the gun was really told to fire
    static inline std::atomic_bool scoped{false},blocked{false};   // Scope: looking from the seat, and the vehicle is in the way
    ULONGLONG hint=0;
    unsigned weapon=0;
    unsigned interval=0;
    bool automatic=false,held=false,told=false,owed=false,dry=false,logged=false;
    int before=0;
    struct Shot{float range=400,yaw=0,pitch=0;bool hit=false,exact=false;};
    Shot last;
    ULONGLONG next=0,reload=0,quiet=0;
    static float real(uint64_t v,bool high=false){return Hover::real(v,high);}
    static bool is(uint64_t hash,unsigned w){return (read(hash,w)&255)!=0;}
    void learn(unsigned w){
        weapon=w;held=true;owed=dry=logged=false;reload=0;
        automatic=false;
        if(is(0xc6f47cef4b193234ull,w))interval=1800;        // launcher
        else if(is(0x7bfb8d1a95299ab7ull,w))interval=1100;   // sniper
        else if(is(0xb1316a2a38ac79e8ull,w))interval=750;    // shotgun
        else if(is(0xa57dcd443ded0e2full,w))interval=330;    // revolver
        else if(is(0xce1125492239b0a1ull,w))interval=150;    // pistol
        else{automatic=true;interval=is(0xa3a19f618e10f58dull,w)?80:110;}   // SMG, others
    }
    static Pad pad(){
#ifdef SJM_TEST_PAD
        return testPad;
#endif
        static ReadPad* slot=runnerPadSlot();
        static auto direct=[](){auto d=GetModuleHandleW(L"xinput1_4.dll");
            return d?reinterpret_cast<ReadPad>(GetProcAddress(d,"XInputGetState")):nullptr;}();
        const ReadPad get=slot&&*slot?*slot:direct;
        static ULONGLONG retry[4]{};
        Pad p{};const auto now=GetTickCount64();
        if(get)for(unsigned i=0;i<4;i++){
            if(now<retry[i])continue;
            XINPUT_STATE s{};
            if(get(i,&s)!=ERROR_SUCCESS){retry[i]=now+2000;continue;}
            p.buttons|=s.Gamepad.wButtons;p.rt=std::max(p.rt,s.Gamepad.bRightTrigger);p.lt=std::max(p.lt,s.Gamepad.bLeftTrigger);
            auto most=[](float& a,SHORT v){const float f=v/32767.f;if(fabsf(f)>fabsf(a))a=f;};
            most(p.rx,s.Gamepad.sThumbRX);most(p.ry,s.Gamepad.sThumbRY);most(p.ly,s.Gamepad.sThumbLY);most(p.lx,s.Gamepad.sThumbLX);
        }
        return p;
    }
    // The published view, with Freecam's changes in it: rows right, forward, up at 0xA02CF40.
    static bool forward(V& d){
        uintptr_t from=g_base+0xa02cf50;
#ifdef SJM_TEST_PAD
        if(!testView)return false;
        from=uintptr_t(testView);const bool known=true;
#else
        static const bool known=signature(0x520bd90,"\xc5\xf9\x6f\x15\xd8\x11\xe2\x04\xc5\xfc\x10\x05\xb0\x11\xe2\x04",16);
#endif
        float f[3]{};SIZE_T got=0;
        if(!known||!ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<const void*>(from),f,12,&got)||got!=12)return false;
        const float n=f[0]*f[0]+f[1]*f[1]+f[2]*f[2];
        if(!(fabsf(n-1.f)<.01f)||f[0]*d.x+f[1]*d.y+f[2]*d.z<.9f)return false;
        d={f[0],f[1],f[2]};return true;
    }
    // Where the middle of the view lands. The ray starts level with the aircraft and skips it.
    static bool target(Entity car,V& out,Shot& shot){
        vise_native_ctx_v1 c{};
        if(!invoke(c,0x13d4be90acad1fdaull,2))return false;
        const V cam{real(c.returns[0]),real(c.returns[0],true),real(c.returns[1])};
        if(!invoke(c,0x7a22d9359fd97a42ull,2,2u))return false;
        const float pitch=real(c.returns[0]),yaw=real(c.returns[1]);   // radians in this game, not degrees
        V d{-sinf(yaw)*cosf(pitch),cosf(yaw)*cosf(pitch),sinf(pitch)};
        shot={};shot.yaw=yaw;shot.pitch=pitch;shot.exact=forward(d);
        if(!invoke(c,0x6c660bb25792a0f9ull,2,car.a,car.b,0u))return false;
        const V at{real(c.returns[0]),real(c.returns[0],true),real(c.returns[1])};
        const float ahead=std::max(scoped.load()?1.5f:0.f,(at.x-cam.x)*d.x+(at.y-cam.y)*d.y+(at.z-cam.z)*d.z);
        if(!(ahead<200.f)||!std::isfinite(d.x+d.y+d.z+cam.x+cam.y+cam.z))return false;
        const V from{cam.x+d.x*ahead,cam.y+d.y*ahead,cam.z+d.z*ahead};
        out={from.x+d.x*400.f,from.y+d.y*400.f,from.z+d.z*400.f};
        auto z=[](float f){unsigned u;memcpy(&u,&f,4);return uint64_t(u);};
        // World, vehicles, people, ragdolls and objects.
        if(!invoke(c,0x5ce1aa79c886f927ull,1,Hover::pack(from.x,from.y),z(from.z),Hover::pack(out.x,out.y),z(out.z),31u,car.a,car.b,4u))return true;
        const auto ray=c.returns[0];
        alignas(16) uint64_t hit[2]{},where[2]{},normal[2]{},what[2]{};
        if(!ray||!invoke(c,0xaef704e212175383ull,1,ray,uintptr_t(hit),uintptr_t(where),uintptr_t(normal),uintptr_t(what),0u)||
           unsigned(c.returns[0])!=2||!(hit[0]&255))return true;
        const V p{real(where[0]),real(where[0],true),real(where[1])};
        const V v{p.x-from.x,p.y-from.y,p.z-from.z};
        const float along=v.x*d.x+v.y*d.y+v.z*d.z,all=v.x*v.x+v.y*v.y+v.z*v.z;
        if(along>3.f&&along<401.f&&all-along*along<4.f){out=p;shot.range=along;shot.hit=true;}   // only a point that really is on the ray
        return true;
    }
    static bool guid(Entity e,uint64_t* g){
        vise_native_ctx_v1 c{};
        return invoke(c,0xa71add9a96d61ddeull,1,e.a,e.b,uintptr_t(g),0u,0u)&&(c.returns[0]&255);
    }
    static int clip(Entity e,uint64_t* g){
        vise_native_ctx_v1 c{};
        return invoke(c,0xde0ae69bb7dc0ec5ull,1,e.a,e.b,uintptr_t(g))?int(c.returns[0]):-1;
    }
    static void setClip(Entity e,uint64_t* g,int n){vise_native_ctx_v1 c{};invoke(c,0x29a34b68232d56cbull,0,e.a,e.b,uintptr_t(g),unsigned(n));}
    void stop(){const bool t=told;*this={};told=t;mark=0;loading=false;}
    void tick(Entity e,bool riding,bool wheelOpen,unsigned selectedNow,bool hovering,ULONGLONG now,Entity ridden={},bool passenger=false){
        if(!riding){stop();told=false;return;}
        Entity car{};unsigned inHand=0;
        if(g_weaponsOn&&weaponSelection&&controls&&selectedNow&&selectedNow!=SpawnGuard::hands&&selectedNow!=SpawnGuard::saw&&
           selectedNow!=0xa2719263&&(is(0x114246a28fa41d68ull,selectedNow)||is(0xc6f47cef4b193234ull,selectedNow))){
            car=Hover::piloted(e,true,false);
            // On a motorcycle the game's own aiming is used wherever it exists.
            if(!car.valid()&&ridden.valid()&&(hovering||passenger||equip::seatUse::lifted.load()==selectedNow))car=ridden;
        }
        if(car.valid()){
            alignas(16) uint64_t gun[2]{};vise_native_ctx_v1 c{};
            if(invoke(c,0x465fe2abc5781bb4ull,1,e.a,e.b,uintptr_t(gun),0u,0u)&&(c.returns[0]&255))inHand=unsigned(gun[0]);
        }
        if(!car.valid()||inHand!=selectedNow){stop();return;}
        if(weapon!=inHand)learn(inHand);
        // RB is the trigger, so the aircraft does not yaw at all while a gun is out. Banking still turns it.
        for(auto yaw:{Hover::id("input_veh_fly_yaw_left"),Hover::id("input_veh_fly_yaw_right"),Hover::id("input_veh_handbrake")}){
            vise_native_ctx_v1 c{};invoke(c,0xf863094301664992ull,0,0u,yaw,1u);
        }
        if(wheelOpen||(read(0x7030af245d52aa90ull,e.a,e.b)&255)){quiet=now+500;held=true;mark=0;return;}
        const Pad p=pad();
        const bool free=!(p.buttons&((scoped.load()?0:XINPUT_GAMEPAD_DPAD_DOWN)|XINPUT_GAMEPAD_LEFT_SHOULDER));   // in the sight the D-pad zooms
        const bool pull=(hovering&&p.rt>90)||(free&&(p.buttons&XINPUT_GAMEPAD_RIGHT_SHOULDER));
        mark=now+200;
        if(!told&&!hovering){told=true;notify("RB fires at the middle of the view");}
        alignas(16) uint64_t g[2]{};
        const bool known=guid(e,g);
        int rounds=known?clip(e,g):-1;
        if(owed){
            owed=false;
            const bool endless=(read(0xa4b340bdb0255de6ull,e.a,e.b)&255)||(read(0xba8d5afa8221d032ull,e.a,e.b)&255);
            const bool charged=rounds<before;
            if(!charged&&!endless&&rounds>0){setClip(e,g,before-1);rounds=before-1;}
            if(!logged){
                logged=true;char s[176];
                snprintf(s,sizeof s,"fired %08X: rounds %d, game counted the shot=%d, aimed at %s %.0f m, view=%s, yaw %.0f pitch %.0f",weapon,rounds,charged,
                    last.hit?"a surface":"open air",last.range,last.exact?"exact":"angles",last.yaw*57.29578f,last.pitch*57.29578f);
                equip::seatUse::write(s);
            }
        }
        const bool pressed=pull&&!held;
        held=pull;
        if(rounds==0){
            loading=true;
            vise_native_ctx_v1 c{};
            if(!reload){reload=now+2000;invoke(c,0xbac7810a17f0fd26ull,0,e.a,e.b,uintptr_t(g));}
            else if(now>=reload){
                reload=now+2000;
                const unsigned type=read(0xcd94608b80152c74ull,e.a,e.b,weapon);
                const int have=int(read(0xaa86b93ec62ddfceull,e.a,e.b,type)),room=int(read(0x15769d055c723003ull,e.a,e.b,weapon));
                if(have>0&&room>0){setClip(e,g,std::min(have,room));dry=false;}
                else if(pull&&!dry){dry=true;notify("Out of ammo");}
            }
            return;
        }
        reload=0;loading=false;
        if(now<quiet||now<next||!(automatic?pull:pressed))return;
        if(blocked.load()){if(now>hint){hint=now+6000;notify("The vehicle is in the way");}return;}
        V to;
        if(!target(car,to,last))return;
        vise_native_ctx_v1 c{};
        unsigned zbits;memcpy(&zbits,&to.z,4);
        // The last value is the damage: -1 is the gun's own (E0A370), 0 would be none at all. The one after the 1 is its
        // accuracy, again -1 for the gun's own.
        ++pulls;
        invoke(c,0xeaab194fb3a80d82ull,0,e.a,e.b,Hover::pack(to.x,to.y),uint64_t(zbits),1u,0xbf800000u,0u,0xbf800000u);
        next=now-next<interval?next+interval:now+interval;
        if(rounds>0){owed=true;before=rounds;}
        else{static int lines=0;if(lines<12){++lines;equip::seatUse::write("fired, but the game does not know the gun in his hand");}}
    }
} pilotFire;
void drawMark(const vise_draw_api_v1* d){
    if(!d->draw_rect||GetTickCount64()>=PilotFire::mark.load())return;
    const float x=d->viewport_width*.5f,y=d->viewport_height*.5f,s=std::max(1.f,d->viewport_height/1080.f);
    const float a=PilotFire::loading.load()?.35f:.95f,other=PilotFire::blocked.load()?.15f:1.f;
    auto box=[&](float cx,float cy,float w,float h){
        d->draw_rect(d->ctx,x+(cx-w*.5f-1)*s,y+(cy-h*.5f-1)*s,(w+2)*s,(h+2)*s,0,0,0,a*.6f,0);
        d->draw_rect(d->ctx,x+(cx-w*.5f)*s,y+(cy-h*.5f)*s,w*s,h*s,1,other,other,a,0);
    };
    box(0,0,3,3);box(-11,0,8,2);box(11,0,8,2);box(0,-11,2,8);box(0,11,2,8);
}
