// Included inside the plugin namespace. VISE retains ownership of the two hooks.
// Both the hook callbacks and script thread can see a rule change.
using AddRule=uint64_t (*)(uint32_t,uint32_t,uint32_t);
using RemoveRule=uint64_t (*)(uint32_t,uint32_t);
void *originalAdd=nullptr,*originalRemove=nullptr;
vise_handle_t addId{},removeId{};
CRITICAL_SECTION rulesLock;
struct RuleGuard {
    RuleGuard(){EnterCriticalSection(&rulesLock);}
    ~RuleGuard(){LeaveCriticalSection(&rulesLock);}
};
uint64_t ruleAdd(uint32_t src,uint32_t key,uint32_t val){
    RuleGuard guard;

    if(filter.add(src,key,val))return 0;
    return reinterpret_cast<AddRule>(originalAdd)(src,key,val);
}
uint64_t ruleRemove(uint32_t src,uint32_t key){
    RuleGuard guard;

    filter.remove(src,key);
    return reinterpret_cast<RemoveRule>(originalRemove)(src,key);
}
void filterMode(bool enabled){
    if(!addId.id||!removeId.id)return;
    RuleGuard guard;
    enabled=enabled&&g_gearOn;
    if(filter.active==enabled)return;
    filter.set(enabled,reinterpret_cast<AddRule>(originalAdd),reinterpret_cast<RemoveRule>(originalRemove));

}
void registerRules(){
    if(!g_gearOn||!hostApi->register_hook||!hostApi->unregister_hook||
       !hostApi->target_image||addId.id||removeId.id)return;
    vise_target_image_info_v1 image{};
    image.size=sizeof image;
    if(hostApi->target_image(hostApi->ctx,&image)!=VISE_OK || !image.base_address ||
       image.image_size<0xABBEEF0ull)return;
    // Only attach to the two known entry points on build 1.0.2.1.
    static constexpr uint8_t addBytes[]={0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x56,0x57,0x55,0x53,0x48,0x81,0xec,0xd8,0,0,0};
    static constexpr uint8_t delBytes[]={0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x56,0x57,0x55,0x53,0x48,0x83,0xec,0x68};
    auto attach=[](uint64_t rva,void* fn,void** orig,const uint8_t* bytes,uint32_t len,vise_handle_t& id){
        vise_hook_desc_v1 desc{sizeof(desc),0,rva,fn,orig,bytes,len,0};
        auto status=hostApi->register_hook(hostApi->ctx,&desc,&id);
        if(status!=VISE_OK){id={};return false;}

        return true;
    };
    if(!attach(0x2a1dfc0,(void*)&ruleAdd,&originalAdd,addBytes,sizeof addBytes,addId))return;
    if(!attach(0x2a1f2f0,(void*)&ruleRemove,&originalRemove,delBytes,sizeof delBytes,removeId)){
        if(hostApi->unregister_hook(hostApi->ctx,addId)==VISE_OK)addId={};
    }
}
void stopRules(){
    filterMode(false);
    if(addId.id)hostApi->unregister_hook(hostApi->ctx,addId);
    if(removeId.id)hostApi->unregister_hook(hostApi->ctx,removeId);
    addId={};removeId={};
    RuleGuard guard;
    filter={};
}
