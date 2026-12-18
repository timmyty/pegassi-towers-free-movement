#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <cstdio>
#include <cstdint>
#include <cwchar>
#include "nativecaller.h"

namespace gear {
constexpr unsigned lobby=432385, penthouse=395777;
constexpr unsigned source=0x4017164c, gearKey=0xde5b19a5, wearableKey=0xff04a867;
constexpr uint64_t removeEntry=0x98681d8aad9781c2ull, addEntry=0xb08642659114809dull;
constexpr unsigned lbMask=0x0100;
enum Action { None, Clear, Restore, Retry };

bool home(unsigned id,Vector3 p){
    if(!(p.x>=-55 && p.x<=60 && p.y>=-1015 && p.y<=-880))return false;
    return (id==lobby && p.z>=-5 && p.z<=40) ||
           (id==penthouse && p.z>=150 && p.z<=230);
}

// Outdoor penthouse rooms can report zero for both player and camera.
unsigned zone(unsigned raw,Vector3 p){
    if(home(raw,p))return raw;
    if(raw==0 && p.x>=-40 && p.x<=40 && p.y>=-990 && p.y<=-905 &&
       p.z>=181 && p.z<=195)return penthouse;
    return 0;
}

struct Window {
    Entity owner{};
    unsigned interior=0,entered=0;
    uint64_t heldSince=0,lastHeld=0;
    bool active=false;
    unsigned retry=0;
    Action step(Entity e,unsigned id,bool held,uint64_t now,unsigned game){
        // The property script disposes of its own entries on exit. Never add
        // a restriction on the street or transfer one to a different player.
        if(!e.valid() || (id!=lobby&&id!=penthouse)){*this={};return None;}
        if(e!=owner||interior!=id){
            *this={};owner=e;interior=id;entered=game;
        }
        if(!held){
            heldSince=0;
            if(active&&now-lastHeld>=600){active=false;return Restore;}
            return None;
        }
        lastHeld=now;
        if(!heldSince)heldSince=now;
        const unsigned age=game-entered;
        // Short presses also select weapons. Wait for a held LB.
        if(!active){
            if(now-heldSince<140)return None;
            active=true;retry=0;
            while(retry<3&&age>=delays[retry])++retry;
            return Clear;
        }
        // The tower may apply its entries after the interior changes in
        // slow motion. Retry only during the first 1.2 game seconds.
        if(retry<3&&age>=delays[retry]){
            do{++retry;}while(retry<3&&age>=delays[retry]);
            return Retry;
        }
        return None;
    }
    static constexpr unsigned delays[]={250,600,1200};
};

template<class Send>
void apply(Action a,Send send){
    // The home script registers both entries on this source. Keep the
    // tested Light 24 paired-call order and use the original wheel actions.
    if(a==Clear||a==Retry){
        send(removeEntry,source,gearKey);
        send(removeEntry,source,wearableKey);
    }else if(a==Restore){
        send(addEntry,source,gearKey,1u);
        send(addEntry,source,wearableKey,1u);
    }
}

#ifndef REPLAY
HMODULE self;
FILE* logFile=nullptr;
void note(const char* what,unsigned id,unsigned raw=0,Vector3 pos={}){
    if(!logFile)return;
    SYSTEMTIME t;GetLocalTime(&t);
    fprintf(logFile,"[%04u-%02u-%02u %02u:%02u:%02u.%03u] Light27 %s zone=%u raw=%u xyz=%.2f,%.2f,%.2f source=%08x gear=%08x wearable=%08x\n",
        t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond,t.wMilliseconds,what,id,raw,pos.x,pos.y,pos.z,source,gearKey,wearableKey);
    fflush(logFile);
}
void run(){
    wchar_t path[MAX_PATH]{};
    DWORD n=GetModuleFileNameW(self,path,MAX_PATH);
    if(n&&n<MAX_PATH){
        auto slash=wcsrchr(path,L'\\');
        if(slash&&wcscpy_s(slash+1,MAX_PATH-(slash+1-path),L"GearLight.log")==0)
            logFile=_wfopen(path,L"a");
    }
    note("automatic ready",0);
    Window state{};bool lastLB=false;unsigned lastRaw=0;
    uint64_t next=0;
    for(;;){
        WAIT(0);
        VhPad pad{};
        bool held=getPadState(&pad)&&(pad.buttons&lbMask);
        uint64_t now=GetTickCount64();
        if(!held&&!state.active&&!state.heldSince&&now<next)continue;
        next=now+220;
        // ViceHook can deliver gamepad input while the game is visible behind another window.
        Entity e=vh::invoke<Entity>(0x6471F11FF69D8A77ull);
        unsigned raw=e.valid()?vh::invoke<unsigned>(0xA89B909E4BE89767ull,e):0;
        Vector3 pos=e.valid()?vh::invoke<Vector3>(0x6C660BB25792A0F9ull,e,FALSE):Vector3{};
        unsigned id=zone(raw,pos);
        if(id!=state.interior||(id&&raw!=lastRaw))
            note("location changed",id,raw,pos);
        if(held&&!lastLB)note(id?"LB":"LB outside scope",id,raw,pos);
        lastRaw=raw;lastLB=held;
        unsigned game=(id==lobby||id==penthouse)?vh::invoke<unsigned>(0x582C0998B0981713ull):0;
        Action a=state.step(e,id,held,now,game);
        if(a==None)continue;
        apply(a,[](uint64_t h,auto... args){vh::invoke<void>(h,args...);});
        note(a==Restore?"restore":a==Clear?"clear":"entry retry",id,raw,pos);
    }
}
#endif
}
#ifndef REPLAY
BOOL WINAPI DllMain(HMODULE h,DWORD why,LPVOID terminating){
    if(why==DLL_PROCESS_ATTACH){gear::self=h;scriptRegister(h,gear::run);}
    if(why==DLL_PROCESS_DETACH&&!terminating){
        scriptUnregister(h);
        if(gear::logFile)fclose(gear::logFile);
    }
    return TRUE;
}
#endif
