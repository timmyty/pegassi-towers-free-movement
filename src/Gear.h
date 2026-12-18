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
    // beta.4: the whole home tower footprint at penthouse height (balconies reach y -904.7,
    // the helipad stairs z 196). Only the penthouse and its roof exist at these heights.
    if(raw==0 && p.x>=-55 && p.x<=60 && p.y>=-1015 && p.y<=-880 &&
       p.z>=175 && p.z<=235)return penthouse;
    return 0;
}

struct Window {
    Entity owner{};
    unsigned interior=0,entered=0;
    uint64_t lastClear=0;
    bool active=false,wasHeld=false;
    // beta.3: keep the home gear entries cleared for as long as the player is in the home
    // lobby or penthouse. Clearing only while LB was held left the wheel greyed whenever the
    // wheel built its gear page before the clear landed, or the tower re-applied its entries
    // (balcony / room changes), so Show and Hide worked only some of the time.
    Action step(Entity e,unsigned id,bool held,uint64_t now,unsigned game){
        // The property script disposes of its own entries on exit. Never add
        // a restriction on the street or transfer one to a different player.
        if(!e.valid() || (id!=lobby&&id!=penthouse)){*this={};return None;}
        if(e!=owner||interior!=id){
            *this={};owner=e;interior=id;entered=game;
        }
        const bool press=held&&!wasHeld;
        wasHeld=held;
        if(!active){active=true;lastClear=now;return Clear;}
        // Clear again the moment the wheel opens, and every refresh interval in case the
        // tower applied its entries again.
        if(press||now-lastClear>=refresh){lastClear=now;return Retry;}
        return None;
    }
    static constexpr unsigned refresh=500;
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
    if (!enabled) {
        // F6 off: put the tower's entries back if we removed them in this room.
        action=(state.active && state.interior==id && !(entity!=state.owner))?Restore:None;
        state={};
    } else {
        action=state.step(entity,id,(buttons&lbMask)!=0,now,game);
    }
    apply(action,send);
    return action;
}
} // namespace gear
