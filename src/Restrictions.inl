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
struct Seen { bool removed; gear::Rule rule; };
Seen seen[4096]{};
size_t seenCount=0;
FILE *rulesLog=nullptr,*mapLog=nullptr;
void noteRule(bool removed,uint32_t src,uint32_t key,uint32_t val,uintptr_t caller){
    if(!rulesLog)return;
    // Deduplicate for the session. Never allocate an unbounded log index.
    size_t slot=(src*31u+key*17u+val*7u+uint32_t(removed))%4096;
    for(unsigned n=0;n<4096;n++,slot=(slot+1)%4096){
        auto &e=seen[slot];
        if(!e.rule.source && !e.rule.key && !e.rule.value && !e.removed){
            if(!src&&!key&&!val&&!removed)return;
            e={removed,{src,key,val}};
            ++seenCount;
            SYSTEMTIME stamp{}; GetLocalTime(&stamp);
            fprintf(rulesLog,"[%02d:%02d:%02d] %-6s source %08X key %08X value %u%s (from title+%llx)\n",
                stamp.wHour,stamp.wMinute,stamp.wSecond,removed?"remove":"add",src,key,val,
                filter.matches(key)?"  [blocked key]":"",(unsigned long long)(caller>=ruleBase?caller-ruleBase:0));
            return;
        }
        if(e.removed==removed && e.rule.source==src && e.rule.key==key && e.rule.value==val)return;
        if(seenCount==4096)return;
    }
}
uint64_t ruleAdd(uint32_t src,uint32_t key,uint32_t val){
    RuleGuard guard;
    noteRule(false,src,key,val,(uintptr_t)SJM_RETURN_ADDRESS());
    if(filter.add(src,key,val))return 0;
    return reinterpret_cast<AddRule>(originalAdd)(src,key,val);
}
uint64_t ruleRemove(uint32_t src,uint32_t key){
    RuleGuard guard;
    noteRule(true,src,key,0,(uintptr_t)SJM_RETURN_ADDRESS());
    filter.remove(src,key);
    return reinterpret_cast<RemoveRule>(originalRemove)(src,key);
}
void filterMode(bool enabled){
    if(!addId.id||!removeId.id)return;
    RuleGuard guard;
    enabled=enabled&&g_gearOn;
    if(filter.active==enabled)return;
    filter.set(enabled,reinterpret_cast<AddRule>(originalAdd),reinterpret_cast<RemoveRule>(originalRemove));
    logf("restriction filter %s (%zu entries %s)",enabled?"ON":"OFF",filter.count,enabled?"removed":"re-applied");
}
void registerRules(){
    if((!g_gearOn&&!logRules)||!hostApi->register_hook||!hostApi->unregister_hook||
       !hostApi->target_image||addId.id||removeId.id)return;
    vise_target_image_info_v1 image{};
    image.size=sizeof image;
    if(hostApi->target_image(hostApi->ctx,&image)!=VISE_OK || !image.base_address ||
       image.image_size<0xABBEEF0ull)return;
    ruleBase=image.base_address;
    // Only attach to the two known entry points on build 1.0.2.1.
    static constexpr uint8_t addBytes[]={0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x56,0x57,0x55,0x53,0x48,0x81,0xec,0xd8,0,0,0};
    static constexpr uint8_t delBytes[]={0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x56,0x57,0x55,0x53,0x48,0x83,0xec,0x68};
    auto attach=[](uint64_t rva,void* fn,void** orig,const uint8_t* bytes,uint32_t len,vise_handle_t& id){
        vise_hook_desc_v1 desc{sizeof(desc),0,rva,fn,orig,bytes,len,0};
        auto status=hostApi->register_hook(hostApi->ctx,&desc,&id);
        if(status!=VISE_OK){id={};logf("rule hook %llx unavailable: %s",rva,vise_status_name(status));return false;}
        logf("restriction hook at title+%llx",rva);
        return true;
    };
    if(!attach(0x2a1dfc0,(void*)&ruleAdd,&originalAdd,addBytes,sizeof addBytes,addId))return;
    if(!attach(0x2a1f2f0,(void*)&ruleRemove,&originalRemove,delBytes,sizeof delBytes,removeId)){
        if(hostApi->unregister_hook(hostApi->ctx,addId)==VISE_OK)addId={};
    }
}
void mapSample(const float* pos){
    static uint64_t next=0;
    const auto now=GetTickCount64();
    if(now<next)return;
    next=now+2000;
    size_t held=0;
    {
        RuleGuard guard;
        if(rulesLog)fflush(rulesLog);
        if(filter.active)held=filter.count;
    }
    auto by=g_byHits.exchange(0),hidden=g_hideHits.exchange(0),zones=g_z66Hits.exchange(0);
    if(!mapLog||!pos||!(by||hidden||zones||held))return;
    SYSTEMTIME stamp{};GetLocalTime(&stamp);
    fprintf(mapLog,"[%02d:%02d:%02d] %.1f %.1f %.1f: interior movement checks %u, restriction zones hidden %u, zone checks %u, gear restrictions held %zu\n",
        stamp.wHour,stamp.wMinute,stamp.wSecond,pos[0],pos[1],pos[2],by,hidden,zones,held);
    fflush(mapLog);
}
void stopRules(){
    filterMode(false);
    if(addId.id)hostApi->unregister_hook(hostApi->ctx,addId);
    if(removeId.id)hostApi->unregister_hook(hostApi->ctx,removeId);
    addId={};removeId={};
    RuleGuard guard;
    if(rulesLog){fclose(rulesLog);rulesLog=nullptr;}
    if(mapLog){fclose(mapLog);mapLog=nullptr;}
    filter={};seenCount=0;memset(seen,0,sizeof seen);
}
