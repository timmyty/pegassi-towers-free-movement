// Wheel layout reference: fxceless/bbc-mods, undress-wardrobe, build 1.0.2.1.
// No retained game pointers. Inspect only a live Use or Wear enabled notification.
namespace prompts {
Hook listener{};
constexpr uint64_t landIcon(unsigned slot,uint64_t current){
    if(slot==2&&current==0x915B3E50479299CCull)return 0xB7762C8F7E4D72EAull;
    if(slot==6&&current==0x9C1C1C65FBCF1A49ull)return 0x8EF7631192C84999ull;
    return 0;
}
std::atomic<ULONGLONG> itemsUntil{0};

std::atomic<unsigned> scope{0};
std::atomic<ULONGLONG> expires{0};
equip::Cache known;
std::atomic<unsigned> accessoryCategory{0},itemNumber{0};
std::atomic<unsigned> focusItem{0},accessoryItem{0};
std::atomic<ULONGLONG> focusAt{0};
SRWLOCK guard=SRWLOCK_INIT;
struct Sample {unsigned item,category,focus,field,mode,visible,before,after;};
void flush(bool clear=false){
    AcquireSRWLockExclusive(&guard);
    if(clear){known={};itemsUntil=0;accessoryItem=0;focusItem=0;focusAt=0;}
    ReleaseSRWLockExclusive(&guard);
}
bool decide(Sample s,uintptr_t ped,unsigned handle,ULONGLONG now){
    if(!s.item||!s.category||s.category==0x73dd5ef9||s.focus>=10||s.visible!=1||s.before>1)return false;
    uint64_t variant=(uint64_t(s.category)<<32)|s.field;
    // Closing the wheel sends disabled notifications too. Retain successful dry observations.
    s.after=known.decide(ped,handle,s.item,variant,s.before!=0,s.mode==1&&s.before,s.mode==2,now);
    if(s.category==0x21ddf7de&&s.focus==7&&equip::tobacco(s.item))return false;
    const bool accessory=(s.category==0x452a5548&&s.focus==2)||(s.category==0x1df8a33f&&s.focus==6);
    if(s.mode==2&&ped&&handle&&(accessory||(s.focus==5&&s.category==0x84f9eabb)))s.after=1;
    return s.mode==2&&!s.before&&s.after;
}
template<class T> bool snapshot(uintptr_t ptr,T& v){
    return ptr>65536 && ReadProcessMemory(GetCurrentProcess(),(void*)ptr,&v,sizeof v,nullptr);
}
void inspect(uintptr_t addr,unsigned mode,bool wear=false){
    unsigned field=wear?0x150:(addr&7)==7?0x13f:(addr&7)==1?0x151:(addr&7)==0?0x70:(addr&7)==6?0x13e:0;
    if(!field||addr<0x11000)return;
    
    uintptr_t root=addr-field;
    unsigned char data[0x1b0];
    if(!snapshot(root,data))return;
    auto word=[&](int at){unsigned value;memcpy(&value,data+at,4);return value;};
    auto ptr=[&](int at){uintptr_t value;memcpy(&value,data+at,8);return value;};
    if(ptr(24)<65536||ptr(32)<65536)return;
    uint64_t l=0,r=0;
    if(!snapshot(ptr(0x190),l)||!snapshot(ptr(0x1a0),r)||l!=r||(l&7)||!(l>>32)||(l>>32)>=0x80)return;
    // BBC moves Items to the middle tab. Clothes reuses the Items view with a different category.
    bool middle=data[0x109]==1&&data[0x10a]==1&&!data[0x10b];
    bool standard=!data[0x10a]&&data[0x10b]==1;
    if(!word(0x104)||data[0x108]||!(middle||standard)||word(0x6c)==0x73dd5ef9){
        itemsUntil=0;focusItem=0;accessoryItem=0;return;
    }
    itemsUntil=GetTickCount64()+120;
    if(word(0xfc)<10){
        const auto id=word(0x70);
        focusItem=id;focusAt=GetTickCount64();
        itemNumber=word(0x110);
        accessoryCategory=word(0x6c);
        accessoryItem=((word(0xfc)==2&&word(0x6c)==0x452a5548)||
            (word(0xfc)==6&&word(0x6c)==0x1df8a33f))?id:0;
    }
    else accessoryItem=0;
    if(field==0x70)return;
    if(field==0x13e||field==0x150){++field;++addr;}
    Sample s{word(0x70),word(0x6c),word(0xfc),field,mode,data[field-1],data[field],0};
    if(!TryAcquireSRWLockExclusive(&guard))return;
    bool lift=decide(s,g_playerPed.load(),g_playerHandle.load(),GetTickCount64());
    ReleaseSRWLockExclusive(&guard);
    if(lift&&scope==2&&g_active.load()&&GetTickCount64()<=expires.load()){
        MEMORY_BASIC_INFORMATION mbi{};
        if(VirtualQuery((void*)addr,&mbi,sizeof mbi)&&mbi.State==MEM_COMMIT&&mbi.Protect==PAGE_READWRITE)
            _InterlockedCompareExchange8(reinterpret_cast<volatile char*>(addr),1,0);
    }
}
// A visible Put On prompt and its underlying tile have separate enable bits.
bool tileEligible(unsigned slot,unsigned copy,unsigned visible,unsigned empty,uint64_t type,uint64_t icon){
    return slot==copy&&(slot==2||slot==5||slot==6)&&visible==1&&!empty&&icon&&
        (type>>32)>0&&(type>>32)<0x80&&(type&0xffff)==0x6940;
}
void inspectTile(uintptr_t t,unsigned offset=0){
    auto phase=scope.load();
    if(phase==2&&t>=0x11000&&!(t&7)&&g_active.load()&&gearWheel.load()&&
       GetTickCount64()<expires.load()){
        const bool graphicsOnly=GetTickCount64()>=itemsUntil.load()||offset==24||offset==28||offset==29||offset==136;
    
        struct Tile{uint64_t type;unsigned slot,copy;uint64_t icon;unsigned char flags[8];} tile{};
        if(snapshot(t,tile)&&tileEligible(tile.slot,tile.copy,tile.flags[0],tile.flags[7],tile.type,tile.icon)){
            bool accessory=tile.slot==2||tile.slot==6;
            if(offset&&!accessory)return;
            if(graphicsOnly&&!landIcon(tile.slot,tile.icon))return;
            if(phase!=2||scope.load()!=2)return;
            MEMORY_BASIC_INFORMATION m{};
            if(!VirtualQuery((void*)(t+25),&m,sizeof m)||m.State!=MEM_COMMIT||m.Protect!=PAGE_READWRITE)return;
            const auto replacement=landIcon(tile.slot,tile.icon);
            if(replacement)_InterlockedCompareExchange64(reinterpret_cast<volatile long long*>(t+16), (long long)replacement,(long long)tile.icon);
            if(graphicsOnly)return;
            if(accessory&&!tile.flags[2]&&tile.flags[1]<=1)
                _InterlockedCompareExchange8(reinterpret_cast<volatile char*>(t+26),1,0);
            if(!tile.flags[1])_InterlockedCompareExchange8(reinterpret_cast<volatile char*>(t+25),1,0);
        }
    }
}
void updateField(void* manager,unsigned hash,uintptr_t addr,unsigned kind){
    auto mode=scope.load();
    if(mode&&kind==2&&hash==0xaae9639c&&g_active.load()&&GetTickCount64()<=expires.load())
        {inspect(addr,mode);if(!(addr&7)){if(mode==2)inspect(addr,mode,true);inspectTile(addr);if(addr>16)inspectTile(addr-16,16);
            if(mode==2&&addr>136){inspectTile(addr-24,24);inspectTile(addr-136,136);}}
         else if(mode==2&&addr>29&&((addr&7)==4||(addr&7)==5)){
            unsigned off=24+unsigned(addr&7);inspectTile(addr-off,off);
         }
         else if((addr&7)==1||(addr&7)==2){
            unsigned off=24+unsigned(addr&7);
            if(addr>off)inspectTile(addr-off,off);
         }}
    reinterpret_cast<decltype(&updateField)>(listener.orig)(manager,hash,addr,kind);
}
void attach(){
    if(!g_gearOn||!waterMode||listener.id.id)return;
    static constexpr uint8_t bytes[]={0x56,0x57,0x48,0x83,0xec,0x48,0x4c,0x89,0xc0,0x4c,0x8d,0x44,0x24,0x2c,0x48,0x8d,0x7c,0x24,0x30};
    vise_hook_desc_v1 d{sizeof d,0,0x56b6c20,(void*)&updateField,&listener.orig,bytes,sizeof bytes,0};
    auto status=hostApi->register_hook(hostApi->ctx,&d,&listener.id);
    if(status!=VISE_OK)listener.id={};

}
}
