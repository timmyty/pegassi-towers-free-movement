// 1.0.2.1. Slot 7 layout and single-piece request reference:
// fxceless/bbc-mods, undress-wardrobe. Never retain game pointers across ticks.
struct WearProbe {
    struct Piece {
        unsigned id=0,variant=0,slot=0;
        bool equals(Piece b)const{return id==b.id&&variant==b.variant&&slot==b.slot;}
    };
    struct Outfit {
        Piece list[128]{};
        unsigned count=0;
        bool contains(Piece p)const{
            for(unsigned i=0;i<count;i++)if(list[i].equals(p))return true;
            return false;
        }
        bool occupied(unsigned slot)const{
            for(unsigned i=0;i<count;i++)if(list[i].slot==slot)return true;
            return false;
        }
        Piece addedTo(const Outfit& old)const{
            if(count!=old.count+1||!old.count)return {};
            for(unsigned i=0;i<old.count;i++)if(!contains(old.list[i]))return {};
            for(unsigned i=0;i<count;i++)if(!old.contains(list[i]))return list[i];
            return {};
        }
    };
    struct Binding {
        Piece p{};
        unsigned label=0,number=0;
        bool matches(unsigned name,unsigned n,const Outfit& current)const{
            return p.id&&p.slot&&name&&name==label&&number==n&&current.count&&!current.occupied(p.slot);
        }
    } dry[2]{
        // Known first-slot accessories. Land changes update these for the session.
        {{0xab90f689,0x44e21c90,0x9925c067},0x118706be,1},
        {{0x14d06dca,0x44e21c90,0xd49a5421},0xc960ac50,1}
    };
    unsigned owner=0,item=0,group=0,number=0;
    bool was=false,water=false,sent=false;
    ULONGLONG next=0,until=0;
    Outfit before{};
    // The launcher patches the lock entry. Verify the clothing native's lock
    // address, enter call and leave jump, and use those same host-managed calls.
    static bool readLayout(){
        return g_base&&signature(0x50a16e0,"\x89\xc8\x25\0\0\x3e\0\x3d\0\0\x06\0",12);
    }
    static bool lockLayout(){
        return g_base&&signature(0x3e8c16f,"\x48\x8d\x3d\x6a\x83\xc4\x06\x48\x89\xf9\xe8\xc2\x89\x17\xfc",15)
            &&signature(0x3e8c1a0,"\x48\x89\xf9\x48\x83\xc4\x38\x5f\x5e\xe9\x02\x19\xf1\0",14);
    }
    static bool putLayout(){
        return g_base&&signature(0x3850c10,"\x41\x57\x41\x56\x56\x57\x55\x53\x48\x81\xec\x98\0\0\0",15);
    }
    static bool capture(Outfit& out){
        using prompts::snapshot;
        out.count=0;
        auto h=g_playerHandle.load();
        if((h&0x3e0000)!=0x60000||!readLayout())return false;
        auto comp=player_comp(7);unsigned count=0;
        if(!comp||!snapshot(comp+0x160,count)||!count||count>128){
            return false;
        }
        for(unsigned i=0;i<count;++i){
            uintptr_t page=0,entry=0;unsigned data[4]{};
            if(!snapshot(comp+0x168+8*(i/3),page)||!page||!snapshot(page+0x28*(i%3)+8,entry))return false;
            if(!entry)continue;
            if(!snapshot(entry,data))return false;
            if(data[0])out.list[out.count++]={data[0],data[1],data[3]};
        }
        return out.count&&g_playerHandle.load()==h;
    }
    bool apply(const Binding& b){
        if(!putLayout()||!lockLayout()||!g_active.load()||!controls||!waterMode||!g_gearOn)return false;
        using LockFn=void(*)(uintptr_t);
        using PutFn=void(*)(uintptr_t,const unsigned*,const unsigned*,unsigned char);
        auto ped=g_playerPed.load();unsigned h=0;
        if(!ped||!prompts::snapshot(ped+0x9c,h)||h!=owner)return false;
        auto guard=g_base+0xaad44e0;
        reinterpret_cast<LockFn>(g_base+0x4b40)(guard);
        Outfit current{};
        bool valid=owner==g_playerHandle.load()&&ped==g_playerPed.load()&&capture(current)&&b.matches(item,number,current);
        if(valid)reinterpret_cast<PutFn>(g_base+0x3850c10)(ped,&b.p.id,&b.p.variant,1);
        reinterpret_cast<LockFn>(g_base+0x4d9dab0)(guard);
        return valid;
    }
    void tick(Entity,bool down,bool wet,unsigned focus,unsigned category,bool physical,ULONGLONG now){
        if(owner!=g_playerHandle.load()){*this={};owner=g_playerHandle.load();}
        bool valid=down&&focus&&(category==0x452a5548||category==0x1df8a33f);
        vise_native_ctx_v1 c{};
        if(valid&&wet&&controls)invoke(c,enable,0,0u,0xca856cecu,1u);
        bool button=physical||(valid&&(read(pressed,0u,0xca856cecu)&255));
        if(valid&&button&&!was){
            group=category;item=focus;number=prompts::itemNumber.load();
            water=wet;sent=false;next=now+120;until=now+2400;
            bool ok=capture(before);
            if(!ok)item=0;
        }
        was=button;
        if(!item||now<next)return;
        if(wet!=water||now>until||(down&&focus&&(focus!=item||category!=group||prompts::itemNumber.load()!=number))){item=0;return;}
        next=now+140;
        Outfit current{};
        if(!capture(current))return;
        auto& b=dry[group==0x452a5548?0:1];
        if(!wet){
            auto added=current.addedTo(before);
            auto removed=before.addedTo(current);
            Piece p=added.id?added:removed;
            if(p.id&&p.slot){
                b={p,item,number};
                item=0;
            }
            return;
        }
        if(b.p.id&&current.contains(b.p)){
            item=0;return;
        }
        if(!sent&&now+1800>=until){
            sent=true;
            bool match=b.matches(item,number,before)&&b.matches(item,number,current);
            if(match)apply(b);
        }
    }
} wear;
