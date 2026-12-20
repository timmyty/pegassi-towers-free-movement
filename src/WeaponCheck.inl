// The final weapon descriptor test downstream of _CAN_PED_EQUIP_WEAPON_GUID.
// Leave inventory lookup and earlier per-instance checks in place.
namespace equip {
#include "SwimUse.inl"
struct Entry { uintptr_t spec; uint64_t kind; ULONGLONG seen; };
struct Cache {
    Entry entries[128]{};
    unsigned cursor=0;
    uintptr_t player=0;
    unsigned handle=0;
    bool decide(uintptr_t ped,unsigned h,uintptr_t spec,uint64_t kind,bool allowed,
                bool dry,bool underwater,ULONGLONG now){
        if(player!=ped||handle!=h){*this={};player=ped;handle=h;}
        if(!spec||!ped)return allowed;
        if(!dry&&(!underwater||allowed))return allowed;
        for(auto& x:entries)if(x.spec==spec&&x.kind==kind){
            if(dry){x.seen=allowed?now:0;return allowed;}
            return x.seen&&now-x.seen<300000;
        }
        if(dry&&allowed)entries[cursor++%128]={spec,kind,now};
        return allowed;
    }
} actions,cache,tools,guidCache,commitCache;
SRWLOCK lock=SRWLOCK_INIT;
void* toolOriginal=nullptr;
vise_handle_t toolId{};

std::atomic<unsigned> phase{0};
std::atomic<ULONGLONG> until{0};
void* original=nullptr;
vise_handle_t id{};
// The owned-entry wrapper validates the entry before consulting the shared descriptor check.
// Use both identities. Never substitute another copy of a weapon with the same name.
std::atomic_bool promptsWater{false};
bool swimTool(unsigned id,unsigned mode){
    if(mode!=2||!promptsWater.load()||!waterMode)return false;
    if(id==0x362c337e||swimUse::longarm(id))return g_weaponsOn&&weaponSelection;
    return g_gearOn&&(id==0xa120af7b||id==0xeba4bbde||id==0xccca787d);
}
bool test(uintptr_t ped,uintptr_t entry,const unsigned char* options){
    bool ok=reinterpret_cast<bool(*)(uintptr_t,uintptr_t,const unsigned char*)>(original)(ped,entry,options);
    if(!entry||!phase.load()||ped!=g_playerPed.load()||!options)return ok;
    uintptr_t spec=0;
    memcpy(&spec,reinterpret_cast<const void*>(entry+0x78),sizeof spec);
    unsigned mode=phase.load();
    if(!mode||!spec||!ped||!options||ped!=g_playerPed.load()||!g_active.load()||GetTickCount64()>until.load())return ok;
    // Only compare like-for-like requests. These option bytes are consulted by the game.
    const uint64_t kind=options[0xb]|unsigned(options[0xc])<<8|unsigned(options[0xe])<<16|unsigned(options[0x10])<<24;
    if(!TryAcquireSRWLockExclusive(&lock))return ok;
    bool result=cache.decide(ped,g_playerHandle.load(),entry,(uint64_t(*reinterpret_cast<const unsigned*>(spec+0x20))<<32)|kind,ok,mode==1,mode==2,GetTickCount64());
    const unsigned key=*reinterpret_cast<const unsigned*>(spec+0x20);
    swimUse::note(key,spec);
    if(swimTool(key,mode))result=true;
    // Do not turn a denied machete preview into an automatic candidate.
    if(mode==2&&key==0xed6e6008)result=ok;
    ReleaseSRWLockExclusive(&lock);
    return result;
}
// CAN_START_ITEM_INTERACTION receives the player pair and an interaction record.
// Keep the first four 32-bit identifiers together, isolated from weapon records.
std::atomic<uint64_t> ownerA{0},ownerB{0};
Entity lastOwner(){return {ownerA.load(),ownerB.load()};}
Entity interactionKey(Entity raw){
    // The dispatch uses the variant at +12, otherwise the explicit action
    // at +4 or the item at +0. +8 is not part of that lookup.
    if(raw.b>>32)return {raw.b>>32,0x100000000ull|unsigned(raw.a)};
    if(raw.a>>32)return {raw.a>>32,0x200000000ull|unsigned(raw.a)};
    return {unsigned(raw.a),0x300000000ull};
}
constexpr bool tobacco(unsigned item){return item==0x2c9435b6||item==0x3c9c3511;}
bool toolTest(const Entity* entity,const void* request){
    const auto mode=phase.load();
    const bool watch=mode&&entity&&request&&g_active.load()&&GetTickCount64()<=until.load();
    Entity who{},key{};
    if(watch){memcpy(&who,entity,16);memcpy(&key,request,16);}
    bool ok=reinterpret_cast<bool(*)(const Entity*,const void*)>(toolOriginal)(entity,request);
    if(tobacco(unsigned(key.a)))return ok;
    key=interactionKey(key);
    if(!watch||!who.valid()||!key.a||!same(who,lastOwner())||!g_gearOn)return ok;
    if(!TryAcquireSRWLockExclusive(&lock))return ok;
    bool result=tools.decide(g_playerPed.load(),g_playerHandle.load(),key.a,key.b,ok,mode==1,mode==2,GetTickCount64());
    ReleaseSRWLockExclusive(&lock);
    return result;
}
// Observe the actual resolved interaction descriptor. This check also runs
// outside CAN_START_ITEM_INTERACTION when the action is committed.
vise_handle_t actionId{},guidId{};
void *actionOriginal=nullptr,*guidOriginal=nullptr;
bool evaluate(Cache& store,uintptr_t ped,uintptr_t key,uint64_t variant,bool ok){
    auto mode=phase.load();
    const auto now=GetTickCount64();
    if(!ped||!key||!mode||ped!=g_playerPed.load()||!g_active.load()||now>until.load())return ok;
    if(!TryAcquireSRWLockExclusive(&lock))return ok;
    bool result=store.decide(ped,g_playerHandle.load(),key,variant,ok,mode==1,mode==2,now);
    ReleaseSRWLockExclusive(&lock);
    return result;
}
// The engine resolves the owned inventory entry before this last descriptor
// check. Preserve successful results and never manufacture an inventory item.
using Commit=bool(*)(uintptr_t,const Entity*,uintptr_t,unsigned,bool,const void*);
void* commitOrig=nullptr;
vise_handle_t commitId{};
bool commit(uintptr_t ped,const Entity* guid,uintptr_t spec,unsigned slot,bool notify,const void* opts){
    const bool ok=reinterpret_cast<Commit>(commitOrig)(ped,guid,spec,slot,notify,opts);
    const unsigned mode=phase.load();
    if(!mode||!ped||ped!=g_playerPed.load()||!g_active.load()||!spec||!guid||!guid->a||!guid->b||
       slot>17||!(0x3c003u&(1u<<slot))||GetTickCount64()>until.load())return ok;
    const auto key=*reinterpret_cast<const unsigned*>(spec+0x20);
    if(!key||!TryAcquireSRWLockExclusive(&lock))return ok;
    const auto variant=(uint64_t(key)<<32)|slot;
    bool result=commitCache.decide(ped,g_playerHandle.load(),spec,variant,ok,mode==1,mode==2,GetTickCount64());
    if(slot==0)swimUse::note(key,spec);
    if(slot==0&&swimTool(key,mode))result=true;
    ReleaseSRWLockExclusive(&lock);
    return result;
}
bool actionCheck(const uintptr_t* request){
    bool ok=reinterpret_cast<bool(*)(const uintptr_t*)>(actionOriginal)(request);
    if(!request||!phase.load()||!request[1]||request[0]!=g_playerPed.load())return ok;
    unsigned type=0;
    memcpy(&type,reinterpret_cast<const void*>(request[1]+0x48),4);
    if(!type||type==0x71c28c4b||type==0x63fd9b03)return ok;
    bool result=ok;
    auto m=phase.load();
    if(g_gearOn&&waterMode&&m==1)result=evaluate(actions,request[0],request[1],type,ok);
    else if(g_gearOn&&waterMode&&m==2&&promptsWater.load())
        result=evaluate(actions,request[0],request[1],type,ok);
    return result;
}
bool enabledCheck(uintptr_t ped,const Entity* guid,unsigned char* enabled){
    bool found=reinterpret_cast<bool(*)(uintptr_t,const Entity*,unsigned char*)>(guidOriginal)(ped,guid,enabled);
    // A failed inventory lookup is never converted into a success.
    if(found&&enabled&&guid&&guid->a&&guid->b&&phase.load()&&
       evaluate(guidCache,ped,guid->a,guid->b,*enabled!=0))*enabled=1;
    return found;
}
void scope(unsigned mode){
    if(!mode)phase=0;
    else{until=GetTickCount64()+150;phase=mode;}
}
void install(){
    if((!waterMode&&!vehicleMode)||!wheelChecks||!hostApi->register_hook||!hostApi->unregister_hook)return;
    swimUse::attach();
    if(g_gearOn&&!actionId.id){
        static constexpr uint8_t bytes[]={0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x56,0x57,0x55,0x53,0x48,0x83,0xec,0x58};
        vise_hook_desc_v1 desc{sizeof desc,0,0x18d5c10,(void*)&actionCheck,&actionOriginal,bytes,sizeof bytes,0};
        auto st=hostApi->register_hook(hostApi->ctx,&desc,&actionId);

    }
    if(g_weaponsOn&&weaponSelection&&!guidId.id){
        static constexpr uint8_t bytes[]={0x41,0x56,0x56,0x57,0x53,0x48,0x83,0xec,0x48,0x41,0xc6,0,0,0x4c,0x89,0xc6};
        vise_hook_desc_v1 desc{sizeof desc,0,0x255abd0,(void*)&enabledCheck,&guidOriginal,bytes,sizeof bytes,0};
        auto st=hostApi->register_hook(hostApi->ctx,&desc,&guidId);

    }
    if(g_gearOn&&!toolId.id){
        static constexpr uint8_t bytes[]={0x56,0x57,0x53,0x48,0x81,0xec,0x10,0x01,0,0,0x48,0x8b,0x01,0x48,0x8b,0x49,0x08};
        vise_hook_desc_v1 desc{sizeof desc,0,0x44f7e60,(void*)&toolTest,&toolOriginal,bytes,sizeof bytes,0};
        auto st=hostApi->register_hook(hostApi->ctx,&desc,&toolId);

    }
    if(id.id||!g_weaponsOn||!weaponSelection)return;
    if(!commitId.id){
        static constexpr uint8_t bytes[]={0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x56,0x57,0x55,0x53,0x48,0x81,0xec,0x58,1,0,0};
        vise_hook_desc_v1 desc{sizeof desc,0,0x2532380,(void*)&commit,&commitOrig,bytes,sizeof bytes,0};
        auto st=hostApi->register_hook(hostApi->ctx,&desc,&commitId);

    }
    static constexpr uint8_t start[]={0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x56,0x57,0x55,0x53,0x48,0x81,0xec,0xb8,0,0,0};
    vise_hook_desc_v1 d{sizeof d,0,0xa48530,(void*)&test,&original,start,sizeof start,0};
    auto status=hostApi->register_hook(hostApi->ctx,&d,&id);

}
void clear(){
    phase=0;swimUse::reset();
    AcquireSRWLockExclusive(&lock);actions={};cache={};tools={};guidCache={};commitCache={};ReleaseSRWLockExclusive(&lock);
}
void detach(){
    phase=0;
    if(swimUse::hook.id)hostApi->unregister_hook(hostApi->ctx,swimUse::hook);
    swimUse::hook={};
    if(id.id)hostApi->unregister_hook(hostApi->ctx,id);
    if(toolId.id)hostApi->unregister_hook(hostApi->ctx,toolId);
    if(actionId.id)hostApi->unregister_hook(hostApi->ctx,actionId);
    if(guidId.id)hostApi->unregister_hook(hostApi->ctx,guidId);
    if(commitId.id)hostApi->unregister_hook(hostApi->ctx,commitId);
    commitId={};id={};toolId={};actionId={};guidId={};clear();
}
}
