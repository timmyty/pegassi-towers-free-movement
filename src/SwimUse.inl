// Build 1.0.2.1. The swimming branch in 1466850 calls BC27A0,
// which tail-calls the spec flag reader with flag 24. No definition writes.
namespace swimUse {
void* original=nullptr;
vise_handle_t hook{};
std::atomic<unsigned> selectedKey{0};
constexpr unsigned fixed=6, capacity=70;
std::atomic<uintptr_t> owned[capacity]{};
std::atomic<unsigned> observed[capacity]{},classification[capacity]{};
std::atomic_bool pending{false};
std::atomic<ULONGLONG> deadline{0};
unsigned index(unsigned k){
    switch(k){
        case 0x362c337e:return 0;
        case 0xa120af7b:return 1;
        case 0xeba4bbde:return 2;
        case 0x9c7767fe:return 3;
        case 0xe685e32f:return 4;
        case 0xf6a49c8c:return 5;
        case 0:case 0x5595784f:case 0xa2719263:case 0xed6e6008:case 0xccca787d:return capacity;
    }
    for(unsigned i=fixed;i<capacity;++i){
        auto v=observed[i].load();
        if(!v)break;
        if(v==k)return i;
    }
    return capacity;
}
bool longarm(unsigned k){
    auto i=index(k);
    return i==4||i==5||(i>=fixed&&i<capacity&&classification[i].load()==1);
}
// Keep VISE native calls on the game tick, never inside an eligibility callback.
void classify(){
    if(!pending.exchange(false))return;
    for(unsigned i=fixed;i<capacity;++i){
        unsigned k=observed[i].load();
        if(!k||classification[i].load())continue;
        vise_native_ctx_v1 c{};
        if(!invoke(c,0xdca728e5a6798c28ull,1,k)){pending=true;continue;}
        classification[i]=(c.returns[0]&255)?1:2;
    }
}
constexpr unsigned site(uintptr_t r){
    return r==0xbc25b0?0:r==0xbc5574?1:r==0x38c4e9f?2:r==0x3b0bc66?3:r==0x1466d17?4:5;
}
void note(unsigned k,uintptr_t spec){
    if(!spec||!k||k==0x5595784f||k==0xa2719263||k==0xed6e6008||k==0xccca787d)return;
    auto n=index(k);
    if(n==capacity){
        for(unsigned i=fixed;i<capacity;++i){
            unsigned empty=0;
            if(observed[i].compare_exchange_strong(empty,k)||empty==k){
                n=i;pending=true;break;
            }
        }
    }
    if(n<capacity)owned[n]=spec;
}
bool decide(uintptr_t spec,unsigned bit,uintptr_t ret,bool ok){
    if(bit!=24||!spec)return ok;
    auto k=selectedKey.load();auto n=index(k);
    if(n>=capacity||spec!=owned[n].load()||!g_active.load()||GetTickCount64()>deadline.load())return ok;
    auto i=site(ret);
    if(ok||n==3||i>=4)return ok;
    return true;
}
int seatAnswer(uintptr_t from,uintptr_t spec);   // Seat.inl
bool queryFlag(uintptr_t spec,unsigned bit){
    auto from=reinterpret_cast<uintptr_t>(SJM_RETURN_ADDRESS())-g_base;
    bool ok=reinterpret_cast<bool(*)(uintptr_t,unsigned)>(original)(spec,bit);
    const int seat=seatAnswer(from,spec);
    if(seat>=0)return seat!=0;
    return bit==24?decide(spec,bit,from,ok):ok;
}
void selectKey(unsigned key,ULONGLONG now){
    if(index(key)>=fixed&&!longarm(key))key=0;
    selectedKey=key;deadline=key?now+150:0;
}
void reset(){
    selectKey(0,GetTickCount64());for(auto& p:owned)p=0;
}
void attach(){
    if(hook.id||(!waterMode&&!vehicleMode))return;
    static constexpr uint8_t bytes[]={0x89,0xd0,0xc1,0xe8,0x05,0x8b,0x44,0x81,0x74,0x0f,0xa3,0xd0,0x0f,0x92,0xc0};
    vise_hook_desc_v1 d{sizeof d,0,0x50e1330,(void*)&queryFlag,&original,bytes,sizeof bytes,0};
    auto st=hostApi->register_hook(hostApi->ctx,&d,&hook);
    if(st!=VISE_OK)hook={};

}
}
