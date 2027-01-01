// The buttons for jump and sprint, read in every way there is. The runner's own XInput hookup can come back empty
// (another mod's menu, or a pad the runner reads through SDL), and then a press would go unnoticed.
struct Buttons {
    enum { Runner, Old, System, Sdl, Ways };
    WORD down[Ways]{};bool there[Ways]{};float stick=0;bool l2=false;
    using Read=DWORD(WINAPI*)(DWORD,XINPUT_STATE*);
    static Read from(HMODULE m){return m?reinterpret_cast<Read>(GetProcAddress(m,"XInputGetState")):nullptr;}
    void add(int way,const XINPUT_GAMEPAD& p){
        there[way]=true;down[way]|=p.wButtons;l2|=p.bLeftTrigger>60;
        const float x=p.sThumbLX/32767.f,y=p.sThumbLY/32767.f;stick=std::max(stick,sqrtf(x*x+y*y));
    }
    void xinput(int way,Read get,ULONGLONG now){
        static ULONGLONG retry[Ways][4]{};
        if(get)for(unsigned i=0;i<4;i++){
            if(now<retry[way][i])continue;
            XINPUT_STATE s{};
            if(get(i,&s)!=ERROR_SUCCESS)retry[way][i]=now+2000;else add(way,s.Gamepad);
        }
    }
    // Only pads the runner already has open; nothing is opened or changed.
    void sdl(ULONGLONG now){
        static unsigned(*wasInit)(unsigned)=nullptr;static unsigned*(*list)(int*)=nullptr;static void(*release)(void*)=nullptr;
        static void*(*fromId)(unsigned)=nullptr;static SHORT(*axis)(void*,int)=nullptr;static bool(*button)(void*,int)=nullptr;
        static unsigned ids[8]{};static int count=0;static ULONGLONG next=0;static bool ready=false;
        if(now>=next){
            next=now+1000;count=0;
            if(!ready){
                HMODULE m=GetModuleHandleW(L"SDL3.dll");if(!m)return;
                auto get=[m](auto& f,const char* n){FARPROC p=GetProcAddress(m,n);memcpy(&f,&p,sizeof f);return p!=nullptr;};
                ready=get(wasInit,"SDL_WasInit")&&get(list,"SDL_GetGamepads")&&get(release,"SDL_free")&&
                      get(fromId,"SDL_GetGamepadFromID")&&get(axis,"SDL_GetGamepadAxis")&&get(button,"SDL_GetGamepadButton");
                if(!ready)return;
            }
            if(!(wasInit(0x2000)&0x2000))return;
            int n=0;if(unsigned* found=list(&n)){for(int i=0;i<n&&i<8;i++)ids[count++]=found[i];release(found);}
        }
        for(int k=0;k<count;k++)if(void* g=fromId(ids[k])){
            XINPUT_GAMEPAD p{};
            p.sThumbLX=axis(g,0);p.sThumbLY=axis(g,1);p.bLeftTrigger=(BYTE)(std::max<int>(0,axis(g,4))>>7);
            static const WORD map[15]={XINPUT_GAMEPAD_A,XINPUT_GAMEPAD_B,XINPUT_GAMEPAD_X,XINPUT_GAMEPAD_Y,XINPUT_GAMEPAD_BACK,0,
                XINPUT_GAMEPAD_START,XINPUT_GAMEPAD_LEFT_THUMB,XINPUT_GAMEPAD_RIGHT_THUMB,XINPUT_GAMEPAD_LEFT_SHOULDER,XINPUT_GAMEPAD_RIGHT_SHOULDER,
                XINPUT_GAMEPAD_DPAD_UP,XINPUT_GAMEPAD_DPAD_DOWN,XINPUT_GAMEPAD_DPAD_LEFT,XINPUT_GAMEPAD_DPAD_RIGHT};
            for(int i=0;i<15;i++)if(button(g,i))p.wButtons|=map[i];
            add(Sdl,p);
        }
    }
    void read(ULONGLONG now){
        const auto p=contexts::PilotFire::pad();
        there[Runner]=true;down[Runner]=p.buttons;l2|=p.lt>60;stick=sqrtf(p.lx*p.lx+p.ly*p.ly);
#ifndef SJM_TEST_PAD
        static const Read old=from(LoadLibraryW(L"xinput9_1_0.dll"));
        static const Read own=[]{wchar_t f[MAX_PATH];const UINT n=GetSystemDirectoryW(f,MAX_PATH-20);if(!n)return Read(nullptr);
            wcscpy(f+n,L"\\xinput1_4.dll");return from(LoadLibraryW(f));}();
        xinput(Old,old,now);xinput(System,own,now);sdl(now);
#endif
    }
    bool has(WORD b)const{for(auto d:down)if(d&b)return true;return false;}
    int which(WORD b)const{int m=0;for(int i=0;i<Ways;i++)if(down[i]&b)m|=1<<i;return m;}
};
