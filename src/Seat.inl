// Weapon and item choice in a seat, build 1.0.2.1.
// 1466850 refuses a weapon when its flags or the seat have no firing animation (1466e70);
// 2532850 repeats that when the choice is committed. A pilot seat has none, so nothing can be picked.
// 3071b70 refuses item actions such as smoking in planes and helicopters (vehicle type +FA 1, 5, 6),
// although cars allow them. Only those refusals are lifted, only for the player, and the game's own
// aiming code still sees the true answer, so it never starts an animation that does not exist.
namespace seatUse {
constexpr unsigned hands=0x5595784f,none=0xa2719263,saw=0xed6e6008;
std::atomic<uintptr_t> rider{0};
std::atomic<ULONGLONG> until{0};
std::atomic_bool window{false};
std::atomic<unsigned> chosen{0};
std::atomic<unsigned> lifted{0};       // last weapon only this mod allowed: the game has no aiming for it in this seat
std::atomic_bool gliding{false};       // under an open parachute
std::atomic_bool moving{false};        // on a motorcycle that is not standing still
struct Size{std::atomic<unsigned> key{0};std::atomic<int> longarm{-1};} sizes[96];
// Asked inside game checks, so only looked up here. sort() fills it on the game tick.
bool needsStop(unsigned key){
    if(!moving.load()||!key||key==chosen.load())return false;
    for(auto& s:sizes){
        unsigned empty=0;
        if(s.key.load()==key||s.key.compare_exchange_strong(empty,key)||empty==key)return s.longarm.load()!=0;
    }
    return true;
}
template<class Ask> void sort(Ask ask){
    for(auto& s:sizes){
        const unsigned key=s.key.load();
        if(!key)break;
        if(s.longarm.load()<0)s.longarm=ask(key)?1:0;
    }
}
thread_local unsigned approved=0;  // weapon the seat check accepted during the current commit
thread_local unsigned passing=0;   // weapon whose seat flags were just lifted on this thread
vise_handle_t animId{},seatId{},itemId{},smokeId{};
void *animOrig=nullptr,*seatOrig=nullptr,*itemOrig=nullptr,*smokeOrig=nullptr;

// Short test log: each different answer once per ride.
struct Note{char what;unsigned key;bool game,ours;};
Note notes[48];unsigned noteCount=0,noteWritten=0;SRWLOCK noteLock=SRWLOCK_INIT;
void note(char what,unsigned key,bool game,bool ours){
    if(!TryAcquireSRWLockExclusive(&noteLock))return;
    bool known=noteCount==48;
    for(unsigned i=0;i<noteCount&&!known;++i)
        known=notes[i].what==what&&notes[i].key==key&&notes[i].game==game&&notes[i].ours==ours;
    if(!known)notes[noteCount++]={what,key,game,ours};
    ReleaseSRWLockExclusive(&noteLock);
}
void write(const char* line){
    if(!seatLog)return;
    wchar_t path[MAX_PATH];
    if(swprintf(path,MAX_PATH,L"%lsSprintJumpMantle-seat.log",g_dir)<0)return;
    if(FILE* f=_wfopen(path,L"a")){
        SYSTEMTIME t;GetLocalTime(&t);
        fprintf(f,"[%02d:%02d:%02d] %s\n",t.wHour,t.wMinute,t.wSecond,line);fclose(f);
    }
}
void flushNotes(){
    Note copy[48];unsigned n=0;
    AcquireSRWLockExclusive(&noteLock);
    while(noteWritten<noteCount)copy[n++]=notes[noteWritten++];
    ReleaseSRWLockExclusive(&noteLock);
    for(unsigned i=0;i<n;++i){
        char s[96];
        snprintf(s,sizeof s,"%s %08X: game=%d result=%d",copy[i].what=='w'?"weapon":copy[i].what=='c'?"commit":copy[i].what=='k'?"commit end":copy[i].what=='i'?"item":
                copy[i].what=='a'?"action":copy[i].what=='s'?"smoke swap to":"smoke",
            copy[i].key,copy[i].game,copy[i].ours);
        write(s);
    }
}
bool riding(uintptr_t ped){
    return ped&&ped==rider.load()&&ped==g_playerPed.load()&&g_active.load()&&GetTickCount64()<=until.load();
}
bool mayHold(uintptr_t ped,unsigned key){
    if(!g_weaponsOn||!weaponSelection||!key||key==hands||key==none||key==saw||!riding(ped)||needsStop(key))return false;
    return window.load()||key==chosen.load();
}
// 1466850 itself is not hooked: BBC's Classic Mode already owns its entry. The seat questions it asks
// are answered instead, by return address. They come in this order, the animation last.
int flagAnswer(uintptr_t from,unsigned key){
    const bool yes=from==0x1466b79||from==0x1466a7f,no=from==0x1466b8e||from==0x1466a6e;
    if(!yes&&!no)return -1;
    passing=0;
    if(!mayHold(rider.load(),key))return -1;
    if(from==0x1466a7f)passing=key;
    return yes;
}
bool anim(uintptr_t ped,uintptr_t info){
    const auto from=reinterpret_cast<uintptr_t>(SJM_RETURN_ADDRESS())-g_base;
    const bool ok=reinterpret_cast<bool(*)(uintptr_t,uintptr_t)>(animOrig)(ped,info);
    if(from!=0x1466a98)return ok;
    const unsigned key=passing;passing=0;
    if(ok||!key||!mayHold(ped,key))return ok;
    note('w',key,ok,true);
    return true;
}
bool seat(uintptr_t ped,uintptr_t spec,int slot){
    const bool ok=reinterpret_cast<bool(*)(uintptr_t,uintptr_t,int)>(seatOrig)(ped,spec,slot);
    if(!spec)return ok;
    const unsigned key=*reinterpret_cast<const unsigned*>(spec+0x20);
    if(ok){if(lifted.load()==key&&riding(ped))lifted=0;return ok;}
    if(!mayHold(ped,key))return ok;
    note('c',key,ok,true);
    approved=key;lifted=key;
    return true;
}
// a48530 decides which weapons can be chosen. Its option +0E makes the game skip its own seat questions
// while ownership, slot, ammunition and category are still checked, so ask again with it set.
using Choose=bool(*)(uintptr_t,uintptr_t,const unsigned char*);
bool choose(Choose original,uintptr_t ped,uintptr_t entry,const unsigned char* options,unsigned key){
    if(!mayHold(ped,key))return false;
    alignas(8) unsigned char copy[0x20]{};
    memcpy(copy,options,0x14);
    copy[0xe]=1;if(gliding.load())copy[0xf]=1;
    const bool ok=original(ped,entry,copy);
    note('w',key,false,ok);
    return ok;
}
// True means the game refuses the item. The checks before the vehicle one are repeated as they are.
struct Checks{
    bool (*state)(uintptr_t,uintptr_t,const void*);
    bool (*usable)(uintptr_t,uintptr_t);
    int (*blocked)(uintptr_t,uintptr_t,const void*);
    bool (*busy)(unsigned,unsigned);
    uintptr_t (*body)(unsigned);
    bool (*moving)(unsigned,unsigned,unsigned char);
    bool (*trait)(unsigned,unsigned);
} checks{};
bool onlyVehicle(uintptr_t ped,uintptr_t act,const unsigned char* options){
    alignas(16) unsigned char copy[0xe0];
    memcpy(copy,options,sizeof copy);copy[0xda]=1;
    const unsigned key=*reinterpret_cast<const unsigned*>(act+0x48),who=*reinterpret_cast<const unsigned*>(ped+0x9c);
    if(checks.trait(key,0x34))copy[0xd7]=1;
    if(!checks.state(ped,act,copy)||!checks.usable(ped,act)||checks.blocked(ped,act,options)||checks.busy(who,0))return false;
    const auto body=checks.body(who);
    if(!body||!(*reinterpret_cast<const unsigned char*>(body+0x10)&0x20))return false;
    const auto car=*reinterpret_cast<const uintptr_t*>(body+0x898);
    if(!car)return false;
    if(checks.moving(*reinterpret_cast<const unsigned*>(body+0x38),*reinterpret_cast<const unsigned*>(body+0x544),1)&&
       options[0xdd]!=1)return false;
    const auto type=*reinterpret_cast<const unsigned char*>(car+0xfa);
    return type==1||type==5||type==6;
}
bool item(uintptr_t ped,uintptr_t act,const unsigned char* options){
    const bool refused=reinterpret_cast<bool(*)(uintptr_t,uintptr_t,const unsigned char*)>(itemOrig)(ped,act,options);
    if(!refused||!g_gearOn||!act||!options||!riding(ped))return refused;
    const bool lift=onlyVehicle(ped,act,options);
    note('i',*reinterpret_cast<const unsigned*>(act+0x48),false,lift);
    return !lift;
}
// A smoke names a group of actions, each with conditions such as standing or driving. 24af720 returns
// the first that fits, for the wheel and for the start alike. A cigar has none that works in a cockpit,
// so it borrows from the group of another smoke. The item in hand stays the cigar.
constexpr unsigned smokes[]={0x3c9c3511,0x2c9435b6,unsigned(-605247296)};
std::atomic<unsigned> groups[3]{};
struct Verdict{std::atomic<unsigned> action{0};std::atomic<int> state{0};};  // 1 refused, 2 accepted
Verdict verdicts[24];
void learn(unsigned action,bool ok){
    if(!action)return;
    for(auto& v:verdicts){
        unsigned empty=0;
        if(v.action.load()==action||v.action.compare_exchange_strong(empty,action)||empty==action){
            if(ok)v.state=2;else if(!v.state.load())v.state=1;
            return;
        }
    }
}
int verdict(unsigned action){
    for(auto& v:verdicts)if(v.action.load()==action)return v.state.load();
    return 0;
}
struct Query{uintptr_t ped;unsigned char a[0x1c];unsigned group,item;unsigned char b[0x14];};
static_assert(offsetof(Query,group)==0x24&&offsetof(Query,item)==0x28&&sizeof(Query)==0x40);
uintptr_t smoke(unsigned* out,const Query* q){
    const auto pick=reinterpret_cast<uintptr_t(*)(unsigned*,const Query*)>(smokeOrig);
    const auto r=pick(out,q);
    if(!q||!out||!q->group)return r;
    int mine=-1;
    for(int i=0;i<3;++i){
        if(q->item==smokes[i]){groups[i]=q->group;mine=i;}
        else if(!q->item&&groups[i].load()==q->group)mine=i;
    }
    if(mine<0||!g_gearOn||!riding(q->ped))return r;
    const unsigned own=*out;
    if(own&&verdict(own)!=1){note('g',smokes[mine],true,true);return r;}
    unsigned spare=0;
    for(int pass=0;pass<2;++pass)for(int i=0;i<3;++i){
        const unsigned group=groups[i].load();
        if(i==mine||!group||group==q->group)continue;
        Query other=*q;other.group=group;
        if(pass)other.item=smokes[i];
        unsigned found=0;pick(&found,&other);
        if(!found||verdict(found)==1)continue;
        if(verdict(found)==2){*out=found;note('s',found,own!=0,true);return r;}
        if(!spare)spare=found;
    }
    if(spare){*out=spare;note('s',spare,own!=0,true);}
    else note('g',smokes[mine],own!=0,false);
    return r;
}
void reset(){lifted=0;moving=false;rider=0;until=0;window=false;chosen=0;}
void tick(bool seated,bool wheelOpen,unsigned selectedNow){
    static bool was=false;
    if(seated!=was){
        was=seated;chosen=0;
        AcquireSRWLockExclusive(&noteLock);noteCount=noteWritten=0;ReleaseSRWLockExclusive(&noteLock);
        for(auto& v:verdicts){v.state=0;v.action=0;}
        if(seated)write(gliding.load()?"under a parachute":"in a vehicle");
    }
    if(!seated){reset();return;}
    window=wheelOpen;
    if(wheelOpen)chosen=selectedNow;
    else if(selectedNow&&selectedNow!=chosen.load())chosen=0;   // the game or a script changed it
    rider=g_playerPed.load();until=GetTickCount64()+150;
    flushNotes();
}
bool same(uintptr_t rva,std::initializer_list<uint8_t> bytes){
    return !memcmp(reinterpret_cast<const void*>(g_base+rva),bytes.begin(),bytes.size());
}
bool hook(uint64_t rva,void* fn,void** orig,const uint8_t* bytes,uint32_t n,vise_handle_t& id){
    if(id.id)return true;
    vise_hook_desc_v1 d{sizeof d,0,rva,fn,orig,bytes,n,0};
    if(hostApi->register_hook(hostApi->ctx,&d,&id)==VISE_OK)return true;
    id={};
    char s[64];snprintf(s,sizeof s,"hook %X refused, another mod may own it",unsigned(rva));write(s);
    return false;
}
void attach(){
    if(!vehicleMode||!wheelChecks)return;
    bool guns=false,items=false,cigars=false;
    if(g_weaponsOn&&weaponSelection){
        static constexpr uint8_t a[]={0x41,0x57,0x41,0x56,0x41,0x54,0x56,0x57,0x55,0x53,0x48,0x81,0xec,0x80,1,0,0};
        static constexpr uint8_t s[]={0x41,0x57,0x41,0x56,0x56,0x57,0x53,0x48,0x83,0xec,0x30,0x40,0xb6,1};
        const bool one=hook(0x1466e70,(void*)&anim,&animOrig,a,sizeof a,animId);
        const bool two=hook(0x2532850,(void*)&seat,&seatOrig,s,sizeof s,seatId);
        if(!swimUse::hook.id)write("weapon flag hook is missing");
        guns=one&&two&&swimUse::hook.id;
    }
    if(g_gearOn){
        static constexpr uint8_t p[]={0x41,0x57,0x41,0x56,0x41,0x54,0x56,0x57,0x53,0x48,0x81,0xec,0x88,1,0,0};
        cigars=hook(0x24af720,(void*)&smoke,&smokeOrig,p,sizeof p,smokeId);
    }
    if(g_gearOn&&same(0x3071cd0,{0x41,0x57,0x41,0x56,0x41,0x54,0x56,0x57,0x55,0x53,0x48,0x83,0xec,0x70})&&
       same(0xd6c740,{0x56,0x57,0x53,0x48,0x83,0xec,0x20,0x8b,0x99,0x9c})&&
       same(0x3071ee0,{0x41,0x57,0x41,0x56,0x56,0x57,0x53,0x48,0x83,0xec,0x20})&&
       same(0x676c50,{0x53,0x48,0x83,0xec,0x20,0x89,0xd3,0xe8})&&
       same(0x4dd7540,{0x89,0xc8,0x25,0,0,0x3e,0,0x3d,0,0,6,0})&&
       same(0x96afb0,{0x45,0x84,0xc0,0x74,0x0d,0x89,0xc8,0x84,0xc0})&&
       same(0x52fecb0,{0x56,0x57,0x0f,0xb7,0x05})){
        checks={reinterpret_cast<decltype(checks.state)>(g_base+0x3071cd0),reinterpret_cast<decltype(checks.usable)>(g_base+0xd6c740),
            reinterpret_cast<decltype(checks.blocked)>(g_base+0x3071ee0),reinterpret_cast<decltype(checks.busy)>(g_base+0x676c50),
            reinterpret_cast<decltype(checks.body)>(g_base+0x4dd7540),reinterpret_cast<decltype(checks.moving)>(g_base+0x96afb0),
            reinterpret_cast<decltype(checks.trait)>(g_base+0x52fecb0)};
        static constexpr uint8_t i[]={0x41,0x56,0x56,0x57,0x55,0x53,0x48,0x81,0xec,0,1,0,0,0x4c,0x89,0xc7};
        items=hook(0x3071b70,(void*)&item,&itemOrig,i,sizeof i,itemId);
    }
    char s[96];snprintf(s,sizeof s,"2.1.27 seat support: weapons %s, items %s, cigars %s",guns?"ready":"off",items?"ready":"off",cigars?"ready":"off");
    write(s);
}
void detach(){
    reset();
    for(auto* id:{&seatId,&animId,&itemId,&smokeId})if(id->id){hostApi->unregister_hook(hostApi->ctx,*id);*id={};}
}
}
