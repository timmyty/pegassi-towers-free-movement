#pragma once
#include <cstdint>

namespace gear {
struct Entity {
    uint64_t a=0, b=0;
    bool valid() const { return a || b; }
    bool operator!=(Entity other) const { return a!=other.a || b!=other.b; }
};
struct Vector3 { float x,y,z; };
constexpr unsigned lobby=432385, penthouse=395777;
constexpr unsigned source=0x4017164c, gearKey=0xde5b19a5, wearableKey=0xff04a867;
constexpr uint64_t removeEntry=0x98681d8aad9781c2ull, addEntry=0xb08642659114809dull;
constexpr unsigned lbMask=0x0100;
enum Action { None, Clear, Restore, Retry };

inline bool home(unsigned id,Vector3 p){
    if(!(p.x>=-55 && p.x<=60 && p.y>=-1015 && p.y<=-880))return false;
    return (id==lobby && p.z>=-5 && p.z<=40) ||
           (id==penthouse && p.z>=150 && p.z<=230);
}

// Outdoor penthouse rooms can report zero for both player and camera.
inline unsigned zone(unsigned raw,Vector3 p){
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


// The controller sample, timing and native arguments are shared with offline tests.
template<class Send>
Action update(Window& state, Entity entity, unsigned id, bool enabled,
              unsigned buttons, uint64_t now, unsigned game, Send send) {
    Action action;
    if (!enabled && state.active && state.interior==id && !(entity!=state.owner)) {
        state.active=false;
        state.heldSince=0;
        action=Restore;
    } else {
        action=state.step(entity,id,enabled && (buttons&lbMask),now,game);
    }
    apply(action,send);
    return action;
}
} // namespace gear
