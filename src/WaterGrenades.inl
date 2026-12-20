// Build 1.0.2.1 uses the same projectile iterator for EXPLODE_PROJECTILES.
// Supply a narrower predicate so a dry or newer grenade cannot be swept up.
struct Match{
    uintptr_t ped,entity;
    unsigned type;
    bool found=false;
};
uintptr_t ptrAt(uintptr_t base,unsigned offset){
    return *reinterpret_cast<const uintptr_t*>(base+offset);
}
bool accept(Match* m,uintptr_t component){
    if(!component||m->found||!m->ped||!m->entity||!m->type)return false;
    if((ptrAt(component,8)&~uintptr_t(15))!=m->entity)return false;
    auto spec=ptrAt(component,0x18);
    if(!spec||*reinterpret_cast<const unsigned*>(spec+0x20)!=m->type)return false;
    if(!reinterpret_cast<bool(*)(uintptr_t,uintptr_t)>(g_base+0x7b28d0)(component,m->ped))return false;
    m->found=true;return true;
}
bool requestGrenade(Entity player,Entity projectile){
    if(!signature(0x2568280,"\x41\x57\x41\x56\x41\x55\x41\x54\x56\x57\x55\x53\x48\x81\xec\xa8",16)||
       !signature(0x7b28d0,"\x56\x48\x83\xec\x20\x48\x85\xd2\x74\x17\x8b\x49\x2c",13)||
       !signature(0x1a1810,"\x56\x85\xc9\x0f\x84\x59\x01\x00\x00",9)||
       !signature(0x256837b,"\xe8\x90\xa8\x59\x01",5))return false;
    auto resolve=reinterpret_cast<uintptr_t(*)(const Entity*)>(g_base+RVA_ENTITY_TO_PTR);
    Match match{resolve(&player),resolve(&projectile),0};
    if(!match.entity||!match.ped)return false;
    // Resolve weaponspec_thrown_grenade_default through the same descriptor
    // chain as IS_PROJECTILE_TYPE_WITHIN_DISTANCE. No weapon selection inference.
    auto info=reinterpret_cast<uintptr_t(*)(unsigned)>(g_base+0x1a1810)(grenade);
    if(!info||!*reinterpret_cast<const uint16_t*>(info+0x118))return false;
    auto rows=ptrAt(info,0x110);
    auto row=rows?ptrAt(rows,0):0;
    auto desc=row?ptrAt(row,0x30):0;
    if(!desc||!ptrAt(desc,0))return false;
    auto isProjectile=reinterpret_cast<bool(*)(uintptr_t,unsigned)>(ptrAt(ptrAt(desc,0),8));
    if(!isProjectile||!isProjectile(desc,0xe58db361u))return false;
    match.type=*reinterpret_cast<const unsigned*>(desc+0x20);
    if(!match.type)return false;
    struct Predicate{Match* data;decltype(&accept) check;uintptr_t reserved[2];};
    Predicate pred{&match,accept,{}};
    reinterpret_cast<void(*)(Predicate*,bool)>(g_base+0x2568280)(&pred,false);
    return match.found;
}
struct Shots{
    struct Live{Entity id{};unsigned born=0;bool wet=false;};
    Live list[12]{};
    void add(Entity id,unsigned now){
        for(auto& x:list)if(same(x.id,id))return;
        for(auto& x:list)if(!x.id.valid()){x={id,now,false};return;}
    }
    template<class Exists,class Wet,class Fire>
    void advance(unsigned now,Exists exists,Wet submerged,Fire fire){
        for(auto& x:list){
            if(!x.id.valid())continue;
            unsigned age=now-x.born;
            if(age>6000||!exists(x.id)){
                x={};continue;
            }
            bool water=submerged(x.id);
            x.wet=water;
            if(age>=4000){
                if(water)fire(x.id);
                x={};
            }
        }
    }
    void tick(Entity e,bool diving){
        vise_native_ctx_v1 c{};
        if(!invoke(c,launched,2,e.a,e.b))return;
        Entity id{c.returns[0],c.returns[1]};
        bool pending=id.valid();
        for(auto& x:list)pending|=x.id.valid();
        if(!pending||!invoke(c,timer,1))return;
        unsigned now=unsigned(c.returns[0]);
        if(id.valid()){
            add(id,now);
        }
        advance(now,[](Entity p){return query(0xD1F0E9882BD42914ull,p);},
            [](Entity p){return query(inWater,p);},[&](Entity p){
                requestGrenade(e,p);
            });
    }
} pool;
