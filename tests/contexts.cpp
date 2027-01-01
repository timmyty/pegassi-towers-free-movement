#define SJM_TEST_PAD
#include "../src/SprintJumpMantle.cpp"
#include <cassert>
#include <set>
using namespace contexts;
namespace {
bool wet=false,riding=false;
std::set<unsigned> ids,disabled;
unsigned currentWeapon=0,retries=0;
bool absent=false;
bool handOn=false,attack=false;
bool aimingRequest=false,aimValue=false;
bool chute=false;
vise_status_t VISE_CALL fake(void*,uint64_t h,vise_native_ctx_v1* c){
    c->return_count=1;
    if(h==0x20d007b80ab8d37full)c->returns[0]=0;
    else if(h==0xab6883f352096d4dull){
        if(c->args[2]==DrawCheck::pistol){++retries;return VISE_OK;}
        assert(c->arg_count==8&&c->args[2]==SpawnGuard::hands&&c->args[3]==1);
        currentWeapon=SpawnGuard::hands;
    }
    else if(h==0x26a8372bb81c7a4full)c->returns[0]=0;
    else if(h==0x465fe2abc5781bb4ull){assert(c->arg_count==5);c->returns[0]=!absent;*reinterpret_cast<unsigned*>(c->args[2])=absent?0:currentWeapon;}
    else if(h==0x0d0d98b647f35d6bull)c->returns[0]=0;
    else if(h==0x650f4a03c4c6f56cull){c->return_count=2;if(absent)return VISE_OK;c->returns[0]=55;c->returns[1]=66;}
    else if(h==0x0edaf24c4f42011dull)c->returns[0]=handOn;
    else if(h==0xf293ff178df6cd4bull){assert(c->args[0]==55&&c->args[1]==66);handOn=c->args[2]!=0;}
    else if(h==0xaad84e6d43647eebull){c->return_count=2;c->returns[0]=11;c->returns[1]=c->args[1];}
    else if(h==0xdca728e5a6798c28ull){assert(c->arg_count==1);c->returns[0]=c->args[0]==0x12120001;}
    else if(h==0x1bbef7cf5a536b85ull)c->returns[0]=currentWeapon==12;
    else if(h==0x114246a28fa41d68ull||h==0xc6f47cef4b193234ull)c->returns[0]=0;
    else if(h==0x895ead2037acdcf1ull)c->returns[0]=currentWeapon==13;
    else if(h==0xf863094301664992ull)disabled.insert(unsigned(c->args[1]));
    else if(h==enable){
        assert(c->arg_count==3&&c->args[0]==0&&c->args[2]==1);
        ids.insert(unsigned(c->args[1]));
    }else if(h==pressed){
        assert(c->arg_count==2);c->returns[0]=(aimingRequest&&c->args[1]==0xf84fa74fu)||(attack&&c->args[1]==0x07ce1e61u);
    }else{
        assert(c->args[0]==11&&c->args[1]==22);
        if(h==0x0742f4121381b7f0ull||h==0x32f80e5ecb9e97d7ull||h==0xe4070d404d3f7933ull)c->returns[0]=0;
        else if(h==0x6c660bb25792a0f9ull)return vise_status_t(-1);
        else if(h==0x833686498630267dull)c->returns[0]=chute?2:uint64_t(int64_t(-1));
        else if(h==seat)c->returns[0]=riding;
        else if(h==anyVehicle){assert(c->arg_count==5&&c->args[4]==1);c->returns[0]=riding;}
        else if(h==0xed6a4b3d621cd89cull)c->returns[0]=wet;
        else if(h==dive)c->returns[0]=wet;
        else if(h==launched||h==0xe5d157829f6b52feull)c->return_count=2;
        else if(h==0x390A1492955C235Dull||h==0x442FF77C7FBBDA3Bull||h==0x0742F4121381B7F0ull||h==0xB5664A396CABC709ull)c->returns[0]=0;
        else if(h==highlight)assert(c->arg_count==3&&c->args[2]==0x865daadfu);
        else {assert(h==selected);c->returns[0]=currentWeapon;}
    }
    return VISE_OK;
}
}
namespace {
        struct Club{
            static inline bool inside=true,layout=true,car=false,control=true,takesButton=true,air=false,pressed=false;static inline int sends=0,tasks=0,clears=0,pushes=0,works=1,blocks=0,frees=0;static inline bool tag=true,dancer=true;static inline uint64_t target=0,building=5;
            static vise_status_t VISE_CALL call(void*,uint64_t h,vise_native_ctx_v1* c){
                c->return_count=1;c->returns[0]=0;
                if(h==0x376d4aec811acee7ull){assert(c->arg_count==3&&c->args[2]==507);c->returns[0]=inside;}
                else if(h==0xe2da35f466854298ull)c->returns[0]=car;
                else assert(h!=0xbf3072e0cffae89eull&&h!=0x2d3ac8f409fe9a1eull);   // misnamed, and one that writes through a pointer
                if(0){}
                else if(h==0x6a8da5b50c5de432ull){assert(c->args[1]==0xd9d0e1c0u);c->returns[0]=pressed&&!layout;}
                else if(h==0xff5f4068312543a6ull)c->returns[0]=air;
                else if(h==0x045c4fa1175da798ull){assert(c->arg_count==3&&c->args[0]==0&&c->args[1]==0xd9d0e1c0u&&c->args[2]==0x3f800000u);++sends;air|=takesButton;}
                else if(h==0xfb1f984ef51bf79eull){assert(c->arg_count==3);if(++tasks==works)air=true;}
                else if(h==0x2e3c18bc20c353dbull){assert(c->arg_count==3&&c->args[2]==0x92b621aeu);c->returns[0]=tag;}
                else if(h==0xecd17734bc92760cull){assert(c->arg_count==3&&c->args[2]==0x92b621aeu);tag=false;}
                else if(h==0x27306b56b7fa2d4eull){c->return_count=2;c->returns[0]=0x3f8000003f800000ull;c->returns[1]=0x40400000u;}
                else if(h==0x91692e90e3664484ull){assert(c->arg_count==4&&!c->args[2]&&c->args[3]==0x40400000u);++pushes;}
                else if(h==0xb0a8f2350d769a2full){assert(c->arg_count==6&&c->args[2]==0xd827c3dbu&&!c->args[3]&&!c->args[4]&&!c->args[5]);++clears;c->returns[0]=1;}
                else if(h==0xa89b909e4be89767ull)c->returns[0]=building;
                else if(h==0xcb597bc119fc3bceull){assert(c->arg_count==3&&c->args[2]==0x92b621aeu);tag=true;}
                return VISE_OK;
            }
        };
}
namespace {
struct Slow{
    static inline bool capped=true,layout=true,sent=false;static inline float value=.4f;static inline int clears=0,sets=0,sends=0;static inline unsigned put=0;
    static vise_status_t VISE_CALL call(void*,uint64_t h,vise_native_ctx_v1* c){
        c->return_count=1;c->returns[0]=0;
        if(h==Pace::clearCap){++clears;Pace::testOn=false;}
        else if(h==0xbd882d146bfe0d2dull)++sets;
        else if(h==0x6a8da5b50c5de432ull){assert(c->args[1]==0x8ffc75d6u);c->returns[0]=!layout||sent;}
        else if(h==0x045c4fa1175da798ull){assert(c->args[1]==0x8ffc75d6u&&c->args[2]==0x3f800000u);++sends;sent=true;}
        return VISE_OK;
    }
};
}
int main(){
    contexts::Scope::quick=contexts::Scope::slow=0;
    setvbuf(stdout,nullptr,_IONBF,0);
    SpawnGuard guard{};
    guard.arm({1,2},100);
    assert(!guard.shouldHolster(guard.hands,false,110));
    assert(guard.shouldHolster(guard.saw,false,320));
    assert(!guard.shouldHolster(guard.saw,false,335));
    assert(!guard.shouldHolster(guard.saw,true,1000));
    assert(!guard.shouldHolster(guard.saw,false,1200));
    guard.arm({2,3},2000);
    assert(!guard.shouldHolster(guard.saw,false,6001));
    guard.arm({1,2},8000);
    assert(!guard.shouldHolster(0x362c337e,false,8020));
    assert(!guard.shouldHolster(guard.saw,false,8100));
    puts("PASS: spawn holster, delayed selection, change of weapon, manual wheel and expiry");
    {
        using namespace wheel::prompts;
        Sample p{12,34,1,0x151,2,1,0,0};
        assert(!decide(p,11,22,100));
        p.mode=1;p.before=1;assert(!decide(p,11,22,110));
        p.before=0;assert(!decide(p,11,22,111));p.before=1;
        p.mode=2;assert(!decide(p,11,22,111));
        p.before=0;assert(decide(p,11,22,112));
        p.field=0x13f;assert(!decide(p,11,22,113));
        p.field=0x151;p.visible=0;assert(!decide(p,11,22,114));
        p.visible=1;assert(!decide(p,11,22,300111));
        p.category=0x73dd5ef9;assert(!decide(p,11,22,115));
        flush(true);
    }
    Entity e{11,22},other{12,23};
    Grant test;
    int bit=1,sets=0;
    auto get=[&](Entity){return bit;};
    auto set=[&](Entity,bool b){++sets;bit=b;return true;};
    test.sync(e,get,set,1);test.sync({},get,set,2);assert(!sets);
    bit=0;test.sync(e,get,set,3);test.sync(e,get,set,4);assert(sets==1&&bit);
    test.sync(other,get,set,5);assert(sets==3&&bit);
    test.sync({},get,set,6);assert(!bit&&sets==4);
    Shots shots;
    auto yes=[](Entity){return true;};
    auto no=[](Entity){return false;};
    int events=0;
    auto fire=[&](Entity p){assert(same(e,p));events++;};
    shots.add(e,0);shots.add(e,500);shots.add(other,1500);
    shots.advance(3999,yes,yes,fire);assert(!events);
    shots.advance(4000,yes,yes,fire);assert(events==1);
    shots.advance(5500,yes,no,fire);assert(events==1);
    shots.add(e,6000);shots.advance(10000,no,yes,fire);assert(events==1);
    shots.add(e,11000);shots.advance(20000,yes,yes,fire);assert(events==1);
    uintptr_t section[8]{},desc[8]{};
    Match m{1,0x1000,33};
    section[1]=0x2000;assert(!accept(&m,uintptr_t(section)));
    section[1]=0x1000;section[3]=uintptr_t(desc);desc[4]=34;
    assert(!accept(&m,uintptr_t(section)));
    vise_host_api_v1 api{};api.invoke_native=fake;hostApi=&api;
    g_active=true;update(e);assert(ids.empty());
    g_playerPed=77;chute=true;update(e);assert(ids.count(0xac4bd4f1u)&&ids.count(0x07ce1e61u)&&equip::seatUse::gliding&&equip::seatUse::riding(g_playerPed));
    chute=false;update(e);assert(!equip::seatUse::gliding&&!equip::seatUse::riding(g_playerPed));ids.clear();g_playerPed=0;
    SpawnGuard startup;
    currentWeapon=SpawnGuard::hands;startup.update(e);
    assert(startup.until>=GetTickCount64()+90000);
    currentWeapon=SpawnGuard::saw;startup.update(e);
    assert(currentWeapon==SpawnGuard::hands&&startup.attempts==1);
    currentWeapon=0;
    wet=true;update(e);assert(ids.size()==6&&ids.count(detonate)&&ids.count(0x07ce1e61u));
    currentWeapon=0x362c337e;aimingRequest=true;update(e);assert(!aimValue&&equip::swimUse::selectedKey==currentWeapon);
    aimingRequest=false;update(e);assert(!aimValue);
    currentWeapon=0x9c7767fe;aimingRequest=true;update(e);assert(!aimValue);
    aimingRequest=false;
    using namespace equip::swimUse;
    note(currentWeapon,1234);assert(!decide(1234,24,0xbc25b0,false));
    selectKey(0x362c337e,GetTickCount64());note(0x362c337e,4567);
    assert(decide(4567,24,0xbc25b0,false)&&decide(4567,24,0x3b0bc66,false));
    assert(!decide(4567,24,0x1466d17,false)&&!decide(4567,25,0xbc25b0,false));
    assert(!decide(1234,24,0xbc25b0,false)&&!decide(4567,24,1,false));
    deadline=0;assert(!decide(4567,24,0xbc25b0,false));
    using Ward=wheel::WearProbe;
    Ward::Outfit bare{};bare.count=1;bare.list[0]={21,1,3};
    auto hat=bare;hat.list[hat.count++]={30,2,4};
    auto both=hat;both.list[both.count++]={40,3,5};
    assert(hat.addedTo(bare).equals({30,2,4}));
    assert(!both.addedTo(bare).id&&!bare.addedTo(hat).id);
    Ward defaults{};
    assert(defaults.dry[0].matches(0x118706be,1,bare)&&defaults.dry[0].p.id==0xab90f689);
    assert(defaults.dry[1].matches(0xc960ac50,1,bare)&&defaults.dry[1].p.id==0x14d06dca);
    assert(!defaults.dry[1].matches(0x118706be,1,bare)&&!defaults.dry[0].matches(0x118706be,2,bare));
    auto occupied=bare;occupied.list[0]=defaults.dry[0].p;
    assert(!defaults.dry[0].matches(0x118706be,1,occupied));
    defaults.dry[0]={};defaults={};assert(defaults.dry[0].matches(0x118706be,1,bare));
    Ward::Binding binding{hat.addedTo(bare),100,1};
    assert(binding.matches(100,1,bare)&&!binding.matches(100,1,hat));
    assert(!binding.matches(100,2,bare)&&!binding.matches(200,1,bare));
    auto otherHat=hat;otherHat.list[1].id=99;
    assert(!binding.matches(100,1,otherHat));
    puts("PASS: single clothing delta, empty slot, conflicting piece, label/index");
    SwimFallback f;
    assert(!f.check(SpawnGuard::saw,true,false,1));
    assert(!f.check(0x362c337e,true,false,100));
    assert(f.check(SpawnGuard::saw,false,false,2700));
    assert(!f.check(SpawnGuard::saw,false,false,2750));
    f.check(0x362c337e,true,false,3000);
    assert(!f.check(SpawnGuard::saw,true,true,3010));
    assert(!f.check(SpawnGuard::saw,true,false,3100));
    f.check(0x362c337e,true,false,3200);
    assert(!f.check(SpawnGuard::saw,false,false,8500));
    currentWeapon=0xa120af7b;aimingRequest=true;update(e);assert(!aimValue&&equip::swimUse::selectedKey==currentWeapon);
    aimingRequest=false;update(e);assert(!aimValue);
    currentWeapon=0xeba4bbde;aimingRequest=true;update(e);assert(!aimValue&&equip::swimUse::selectedKey==currentWeapon);
    aimingRequest=false;update(e);assert(!aimValue);
    attack=true;update(e);update(e);assert(handOn);
    attack=false;update(e);attack=true;update(e);assert(!handOn);
    attack=false;
    puts("PASS: swim fallback window and manual selection, binocular aim, handheld torch edges");
    DrawCheck probe{};
    for(bool missing:{false,true}){
        absent=missing;currentWeapon=SpawnGuard::hands;probe.tick(e,false,true,false,100);
        currentWeapon=DrawCheck::pistol;probe.tick(e,true,false,false,200);
        probe.tick(e,false,false,false,500);assert(!retries);
        probe.tick(e,false,false,false,910);probe.tick(e,false,false,false,1200);
        assert(retries==unsigned(missing));
    }
    absent=false;
    puts("PASS: pistol selection with and without a held weapon, single retry");
    currentWeapon=12;ids.clear();update(e);
    assert(ids.count(0xac4bd4f1)&&!ids.count(0x07ce1e61)&&disabled.count(0x07ce1e61)&&disabled.count(0x39a4436e));
    currentWeapon=13;ids.clear();disabled.clear();update(e);
    assert(ids.count(0x2e864a4d)&&ids.count(0x07ce1e61)&&ids.count(0xb73bca77)&&disabled.empty());
    assert(equip::phase==2);
    currentWeapon=0;
    ids.clear();wet=false;riding=true;update(e);
    assert(ids.size()==9&&ids.count(0xd7cafcefu)&&!ids.count(0x1d71d7aa)&&!ids.count(0x27ad4433)&&!ids.count(0xf4330038u)&&!ids.count(0x07ce1e61u));   // RT only drives
    testPad.lt=255;ids.clear();update(e);assert(ids.size()==12&&ids.count(0x1d71d7aa)&&ids.count(0x27ad4433)&&ids.count(0xf4330038u));testPad={};
    ids.clear();g_weaponsOn=false;update(e);assert(ids.size()==2&&ids.count(0x1f6d95e5));
    ids.clear();g_active=false;update(e);assert(ids.empty());
    g_active=true;controls=false;update(e);assert(ids.empty());
    g_base=0x10000000;
    uint64_t args[]={11,22},result=1;
    wheel::Call call{args,&result,2};
    wheel::publish(e,1);
    assert(wheel::eligible(0,&call,g_base+0x2000));
    assert(!wheel::eligible(0,&call,g_base+0x6000000)); // outside game, including VISE
    assert(!wheel::eligible(2,&call,g_base+0x2000));
    args[1]=25;assert(!wheel::eligible(0,&call,g_base+0x2000));
    args[1]=22;wheel::publish(e,2);
    assert(wheel::eligible(2,&call,g_base+0x2000));
    wheel::publish({},0);assert(!wheel::eligible(2,&call,g_base+0x2000));
    equip::Cache memo;
    assert(memo.decide(1,1,2,3,true,true,false,1));
    assert(memo.decide(1,1,2,3,false,false,true,2));
    assert(!memo.decide(1,1,2,4,false,false,true,2));
    assert(!memo.decide(1,1,3,3,false,false,true,2));
    assert(!memo.decide(1,1,2,3,false,false,false,2));
    assert(!memo.decide(1,1,2,3,false,false,true,300001));
    assert(!memo.decide(1,2,2,3,false,false,true,2));
    assert(!memo.decide(1,1,2,3,false,false,true,2));
    // A pistol and a longarm must each pass on land before use in water.
    constexpr uintptr_t pistol=10,rifle=11;
    assert(memo.decide(1,1,pistol,0,true,true,false,100));
    assert(!memo.decide(1,1,rifle,0,false,false,true,101));
    assert(memo.decide(1,1,rifle,0,true,true,false,102));
    for(auto spec:{pistol,rifle})assert(memo.decide(1,1,spec,0,false,false,true,103));
    assert(!memo.decide(1,1,rifle,0,false,true,false,104));
    assert(!memo.decide(1,1,rifle,0,false,false,true,105));
    assert(memo.decide(1,1,pistol,0,false,false,true,106));
    equip::Cache tools;
    constexpr uint64_t fishing=0x100000001ull, binoculars=0x200000001ull;
    assert(tools.decide(1,1,5,fishing,true,true,false,1));
    assert(!tools.decide(1,1,5,binoculars,false,false,true,2));
    assert(tools.decide(1,1,5,binoculars,true,true,false,3));
    for(auto kind:{fishing,binoculars})assert(tools.decide(1,1,5,kind,false,false,true,4));
    wheel::releaseMode=1;wheel::release=2000;
    assert(wheel::follow(1,1999)&&!wheel::follow(1,2000)&&!wheel::follow(2,1000));
    wheel::reset();assert(!wheel::follow(1,100));
    g_playerPed=77;g_playerHandle=9;g_active=true;
    {
        using namespace wheel::prompts;
        alignas(8) unsigned char ui[0x1b0]{};
        uint64_t type=0x1d10000000;
        auto write=[&](int at,auto v){memcpy(ui+at,&v,sizeof v);};
        for(int offset:{24,32,0x190,0x1a0})write(offset,&type);
        write(0x104,1u);write(0x6c,12u);write(0x70,34u);
        ui[0x109]=ui[0x10a]=ui[0x150]=ui[0x151]=1;
        listener.orig=(void*)+[](void*,unsigned,uintptr_t,unsigned){};
        auto refresh=[&](unsigned m){
            wheel::prompts::scope=m;expires=GetTickCount64()+150;
            updateField(nullptr,0xaae9639c,uintptr_t(ui+0x151),2);
        };
        {
            alignas(8) uint64_t tile[]={0x2b28a66940,0,1,0x010000000103};
            auto b=reinterpret_cast<unsigned char*>(tile);
            auto prev=wheel::gearWheel.exchange(true);
            for(unsigned slot:{2u,5u,6u}){
                tile[1]=slot*0x100000001ull;
                tile[3]=0x010000000101;
                refresh(1);inspectTile(uintptr_t(tile));assert(!b[26]);
                refresh(2);inspectTile(uintptr_t(tile));assert(b[26]==(slot!=5)&&b[29]==1);
            }
            tile[3]=1;refresh(1);
            updateField(nullptr,0xaae9639c,uintptr_t(b+25),2);assert(!b[25]);
            refresh(2);updateField(nullptr,0xaae9639c,uintptr_t(b+25),2);assert(b[25]&&b[26]);
            b[26]=0;updateField(nullptr,0xaae9639c,uintptr_t(b+26),2);assert(b[26]);
            assert(!landIcon(2,0x9C1C1C65FBCF1A49ull)&&!landIcon(5,0x915B3E50479299CCull));
            for(unsigned slot:{2u,6u}){
                tile[1]=slot*0x100000001ull;
                auto gray=slot==2?0x915B3E50479299CCull:0x9C1C1C65FBCF1A49ull;
                auto bright=slot==2?0xB7762C8F7E4D72EAull:0x8EF7631192C84999ull;
                tile[2]=gray;refresh(1);inspectTile(uintptr_t(tile));assert(tile[2]==gray);
                refresh(2);inspectTile(uintptr_t(tile));assert(tile[2]==bright);
                tile[2]=gray;updateField(nullptr,0xaae9639c,uintptr_t(b+16),2);assert(tile[2]==bright);
                itemsUntil=0;tile[2]=gray;tile[3]=1;
                inspectTile(uintptr_t(tile));assert(tile[2]==bright&&tile[3]==1);
                tile[2]=gray;updateField(nullptr,0xaae9639c,uintptr_t(b+29),2);assert(tile[2]==bright&&tile[3]==1);
                tile[2]=77;inspectTile(uintptr_t(tile));assert(tile[2]==77);
            }
            wheel::gearWheel=prev;
        }
        refresh(1);ui[0x151]=0;refresh(2);assert(ui[0x151]);
        ui[0x151]=0;ui[0x108]=1;refresh(2);assert(!ui[0x151]);
        ui[0x108]=0;write(0x6c,0x73dd5ef9u);refresh(2);assert(!ui[0x151]);
        wheel::reset();
        uintptr_t owned[16]{},otherEntry[16]{};
        unsigned spec[10]{};spec[8]=123;
        owned[15]=otherEntry[15]=uintptr_t(spec);
        unsigned char opts[24]{};
        equip::original=(void*)+[](uintptr_t,uintptr_t,const unsigned char*){return equip::phase==1;};
        equip::scope(1);assert(equip::test(77,uintptr_t(owned),opts));
        equip::scope(2);assert(equip::test(77,uintptr_t(owned),opts));
        assert(!equip::test(77,uintptr_t(otherEntry),opts));
        opts[0xe]=1;assert(!equip::test(77,uintptr_t(owned),opts));
        equip::clear();
        puts("PASS: middle Items tab, Clothes exclusion, matching owned weapon and option isolation");
    }
    equip::guidOriginal=(void*)+[](uintptr_t,const Entity*,unsigned char* flag){*flag=0;return false;};
    unsigned char enabled=0;
    equip::scope(1);assert(equip::evaluate(equip::guidCache,77,11,22,true));
    equip::scope(2);assert(!equip::enabledCheck(77,&e,&enabled)&&!enabled);
    equip::guidOriginal=(void*)+[](uintptr_t,const Entity*,unsigned char* flag){*flag=0;return true;};
    assert(equip::enabledCheck(77,&e,&enabled)&&enabled);
    assert(equip::enabledCheck(78,&e,&enabled)&&!enabled);
    assert(equip::enabledCheck(77,&other,&enabled)&&!enabled);
    equip::clear();
    assert(same(equip::interactionKey({1,10}),equip::interactionKey({1,15})));
    assert(!same(equip::interactionKey({1,10}),equip::interactionKey({1,1ull<<32})));
    assert(equip::interactionKey({0,123ull<<32}).a==123);
    unsigned data[12]{};data[8]=0x362c337e;
    uintptr_t spec=uintptr_t(data);
    equip::commitOrig=(void*)+[](uintptr_t,const Entity*,uintptr_t,unsigned,bool,const void*){return true;};
    equip::scope(1);
    assert(equip::commit(77,&e,spec,0,false,nullptr));
    equip::commitOrig=(void*)+[](uintptr_t,const Entity*,uintptr_t,unsigned,bool,const void*){return false;};
    equip::scope(2);
    assert(equip::commit(77,&e,spec,0,false,nullptr));
    assert(!equip::commit(77,&e,spec,1,false,nullptr));
    assert(!equip::commit(78,&e,spec,0,false,nullptr));
    assert(!equip::commit(77,nullptr,spec,0,false,nullptr));
    equip::clear();equip::scope(2);
    equip::promptsWater=true;g_gearOn=true;waterMode=true;
    g_weaponsOn=true;
    assert(wheel::prompts::tileEligible(6,6,1,0,0x2b28a66940,1));
    assert(!wheel::prompts::tileEligible(6,6,1,1,0x2b28a66940,1));
    assert(!wheel::prompts::tileEligible(7,7,1,0,0x2b28a66940,1));
    data[8]=0x12120001;assert(!equip::commit(77,&e,spec,0,false,nullptr));
    data[8]=0x12120002;assert(!equip::commit(77,&e,spec,0,false,nullptr));
    equip::swimUse::classify();
    assert(equip::swimUse::longarm(0x12120001)&&!equip::swimUse::longarm(0x12120002));
    assert(!equip::commit(77,&e,spec,0,false,nullptr));
    for(auto k:{0xe685e32fu,0xf6a49c8cu,0x12120001u}){
        data[8]=k;
        assert(equip::commit(77,&e,spec,0,false,nullptr));
        assert(!equip::commit(77,&e,spec,1,false,nullptr));
        assert(!equip::commit(78,&e,spec,0,false,nullptr));
        assert(!equip::commit(77,nullptr,spec,0,false,nullptr));
        equip::swimUse::selectKey(k,GetTickCount64());
        assert(equip::swimUse::decide(spec,24,0xbc25b0,false));
        assert(equip::swimUse::decide(spec,24,0x38c4e9f,false));
        assert(!equip::swimUse::decide(spec+1,24,0xbc25b0,false));
        g_weaponsOn=false;assert(!equip::commit(77,&e,spec,0,false,nullptr));g_weaponsOn=true;
    }
    puts("PASS: both recorded longarms, dynamic longarm, non-longarm, player, slot, spec and disabled checks");
    for(auto tool:{0xa120af7bu,0xeba4bbdeu,0xccca787du,0x362c337eu}){
        data[8]=tool;assert(equip::commit(77,&e,spec,0,false,nullptr));
        assert(!equip::commit(77,&e,spec,1,false,nullptr));
        assert(!equip::commit(77,nullptr,spec,0,false,nullptr));
    }
    equip::promptsWater=false;
    assert(!equip::commit(77,&e,spec,0,false,nullptr));
    puts("PASS: firearm aim release, both tools, missing inventory, seat and slot isolation");
    data[8]=0x9c7767fe;assert(!equip::commit(77,&e,spec,0,false,nullptr));
    equip::scope(0);assert(!equip::commit(77,&e,spec,0,false,nullptr));
    equip::clear();
    {
        namespace su=equip::seatUse;
        static int calls=0;calls=0;
        static unsigned char gun[64],info[8];*reinterpret_cast<unsigned*>(gun+0x20)=0x362c337e;
        const auto g=uintptr_t(gun);
        const bool oldGuns=g_weaponsOn,oldSel=weaponSelection,oldGear=g_gearOn;g_weaponsOn=weaponSelection=g_gearOn=true;g_active=true;
        const auto oldPed=g_playerPed.load();
        // Plays the seat branch of 1466850: four flag questions, then the animation. blocked is another rule.
        static bool blocked=false;blocked=false;static uintptr_t gg;gg=g;
        su::animOrig=(void*)+[](uintptr_t,uintptr_t){return false;};
        static auto ask=[](uintptr_t from,bool real){int v=equip::swimUse::seatAnswer(from,gg);return v<0?real:v!=0;};
        struct W{static bool weapon(uintptr_t who,uintptr_t spec,const void*){
            if(!spec)return false;
            ++calls;if(blocked||!ask(0x1466b79,false)||ask(0x1466b8e,true)||ask(0x1466a6e,true)||!ask(0x1466a7f,false))return false;
            const unsigned key=su::passing;su::passing=0;
            return key&&su::mayHold(who,key);}};
        su::seatOrig=(void*)+[](uintptr_t,uintptr_t,int){return false;};
        static unsigned char ped[0x100];*reinterpret_cast<unsigned*>(ped+0x9c)=7;const auto p=uintptr_t(ped);
        g_playerPed=p;
        assert(!W::weapon(p,g,info)&&calls==1);                      // on foot: untouched
        su::tick(true,false,0);assert(!W::weapon(p,g,info)&&!su::seat(p,g,0)); // seated, wheel closed
        su::tick(true,true,su::hands);
        assert(W::weapon(p,g,info)&&su::seat(p,g,0));
        assert(!W::weapon(p+8,g,info)&&!su::seat(p+8,g,0)&&!W::weapon(p,0,info)); // others, no weapon
        blocked=true;assert(!W::weapon(p,g,info));blocked=false;
        for(auto k:{su::hands,su::none,su::saw}){*reinterpret_cast<unsigned*>(gun+0x20)=k;assert(!W::weapon(p,g,info)&&!su::seat(p,g,0));}
        *reinterpret_cast<unsigned*>(gun+0x20)=0x362c337e;
        su::tick(true,true,0x362c337e);su::tick(true,false,0x362c337e);assert(W::weapon(p,g,info)); // keeps the choice
        *reinterpret_cast<unsigned*>(gun+0x20)=0xe685e32f;assert(!W::weapon(p,g,info));               // not other weapons
        *reinterpret_cast<unsigned*>(gun+0x20)=0x362c337e;
        su::tick(true,false,su::hands);assert(!W::weapon(p,g,info));  // changed elsewhere
        su::tick(true,true,0x362c337e);g_weaponsOn=false;assert(!W::weapon(p,g,info));g_weaponsOn=true;
        su::tick(false,false,0);assert(!W::weapon(p,g,info)&&!su::seat(p,g,0));
        assert(su::flagAnswer(0x1466b79,0x362c337e)==-1&&equip::swimUse::seatAnswer(0x1466b79,0)==-1&&equip::swimUse::seatAnswer(0x1234,g)==-1);
        assert(!su::anim(p,g));
        // The chooser is asked again with option +0E. Every other option and answer stays the game's own.
        {
            static unsigned char ent[0x90],opt[0x20];*reinterpret_cast<uintptr_t*>(ent+0x78)=g;
            static bool owned=true;static int asked;asked=0;
            const auto keep=equip::original;
            equip::original=(void*)+[](uintptr_t,uintptr_t,const unsigned char* o){++asked;return owned&&o&&o[0xe]==1&&o[0xb]==3&&!o[0x14];};
            opt[0xb]=3;opt[0x14]=9;*reinterpret_cast<unsigned*>(gun+0x20)=0xa120af7b;
            const auto en=uintptr_t(ent);
            su::tick(false,false,0);assert(!equip::test(p,en,opt)&&asked==1);
            su::tick(true,true,su::hands);assert(equip::test(p,en,opt)&&asked==3&&!opt[0xe]);   // binoculars, never seen on foot
            owned=false;assert(!equip::test(p,en,opt));owned=true;
            assert(!equip::test(p+8,en,opt)&&!equip::test(p,0,opt)&&!equip::test(p,en,nullptr));
            su::tick(true,false,su::hands);assert(!equip::test(p,en,opt));                      // wheel closed
            // The commit goes through when only the seat was in the way.
            su::tick(true,true,su::hands);
            static bool reach=true;const auto keepC=equip::commitOrig;Entity id{5,6};
            equip::commitOrig=(void*)+[](uintptr_t w,const Entity*,uintptr_t s,unsigned slot,bool,const void*){if(reach)su::seat(w,s,slot);return false;};
            assert(equip::commit(p,&id,g,0,false,nullptr));
            reach=false;equip::clear();assert(!equip::commit(p,&id,g,0,false,nullptr));reach=true;
            assert(!equip::commit(p,nullptr,g,0,false,nullptr)&&!equip::commit(p+8,&id,g,0,false,nullptr));
            equip::commitOrig=keepC;equip::original=keep;
            // What was accepted on foot lasts for the ride, also after a refusal while getting in.
            equip::Cache memo{};
            su::tick(false,false,0);assert(memo.decide(p,1,g,0,true,true,false,100)&&!memo.decide(p,1,g,0,false,true,false,200));
            assert(!memo.decide(p,1,g,0,false,false,true,300));
            su::tick(true,false,0);assert(memo.decide(p,1,g,0,false,false,true,9000000));
            assert(!memo.decide(p,1,g+8,0,false,false,true,300));su::tick(false,false,0);
            *reinterpret_cast<unsigned*>(gun+0x20)=0x362c337e;
        }
        {   // Swimming, nothing seen on foot: the game is asked again with its own "ignore water" option
            static unsigned char ent[0x90],opt[0x20];*reinterpret_cast<uintptr_t*>(ent+0x78)=g;uint64_t id2[2]{31,32};memcpy(ent+0x20,id2,16);
            static bool owned=true;const auto keep=equip::original,keepC=equip::commitOrig,keepG=equip::guidOriginal;
            equip::original=(void*)+[](uintptr_t,uintptr_t,const unsigned char* o){return owned&&o[0xf]==1&&o[0xb]==3;};
            equip::commitOrig=(void*)+[](uintptr_t,const Entity*,uintptr_t,unsigned,bool,const void*){return false;};
            equip::guidOriginal=(void*)+[](uintptr_t,const Entity*,unsigned char* on){*on=0;return true;};
            opt[0xb]=3;const auto en=uintptr_t(ent);const Entity id{31,32},other{33,34};unsigned char on=0;
            *reinterpret_cast<unsigned*>(gun+0x20)=0x6b992eee;
            su::tick(false,false,0);equip::clear();const bool oldWater=waterMode;waterMode=true;equip::scope(2);equip::promptsWater=true;
            assert(!equip::commit(p,&id,g,0,false,nullptr)&&equip::enabledCheck(p,&id,&on)&&!on);      // not asked yet
            assert(equip::test(p,en,opt)&&!opt[0xf]);
            assert(equip::commit(p,&id,g,0,false,nullptr)&&!equip::commit(p,&other,g,0,false,nullptr)&&!equip::commit(p+8,&id,g,0,false,nullptr));
            assert(equip::enabledCheck(p,&id,&on)&&on);on=1;assert(equip::enabledCheck(p,&other,&on)&&!on);
            owned=false;assert(!equip::test(p,en,opt));owned=true;
            for(auto k:{su::hands,su::none,su::saw}){*reinterpret_cast<unsigned*>(gun+0x20)=k;assert(!equip::test(p,en,opt));}
            *reinterpret_cast<unsigned*>(gun+0x20)=0x6b992eee;
            equip::promptsWater=false;assert(!equip::test(p,en,opt));equip::scope(0);equip::clear();     // on land: untouched
            waterMode=oldWater;equip::original=keep;equip::commitOrig=keepC;equip::guidOriginal=keepG;*reinterpret_cast<unsigned*>(gun+0x20)=0x362c337e;
        }
        // Items: only the aircraft refusal is lifted.
        static unsigned char act[0x80],body[0x900],car[0x100],opts[0xe0];static bool st,us,bu,mo,tr;static int bl;
        *reinterpret_cast<unsigned*>(act+0x48)=0x0bb50628;body[0x10]=0x20;*reinterpret_cast<uintptr_t*>(body+0x898)=uintptr_t(car);
        st=us=true;bu=mo=tr=false;bl=0;car[0xfa]=5;
        su::checks={+[](uintptr_t,uintptr_t,const void* c){auto b=(const unsigned char*)c;return st&&b[0xda]==1&&b[0xd7]==(tr?1:0);},
            +[](uintptr_t,uintptr_t){return us;},+[](uintptr_t,uintptr_t,const void*){return bl;},+[](unsigned h,unsigned){return h!=7||bu;},
            +[](unsigned)->uintptr_t{return uintptr_t(body);},+[](unsigned,unsigned,unsigned char){return mo;},+[](unsigned,unsigned){return tr;}};
        static bool refuse=true;
        su::itemOrig=(void*)+[](uintptr_t,uintptr_t,const unsigned char*){return refuse;};
        const auto ac=uintptr_t(act);
        assert(su::item(p,ac,opts));                                   // on foot: untouched
        su::tick(true,false,0);assert(!su::item(p,ac,opts));
        for(int type:{1,5,6}){car[0xfa]=type;assert(!su::item(p,ac,opts));}
        car[0xfa]=0;assert(su::item(p,ac,opts));car[0xfa]=5;           // a car refusal has another reason
        st=false;assert(su::item(p,ac,opts));st=true;us=false;assert(su::item(p,ac,opts));us=true;
        bl=1;assert(su::item(p,ac,opts));bl=0;bu=true;assert(su::item(p,ac,opts));bu=false;
        mo=true;assert(su::item(p,ac,opts));opts[0xdd]=1;assert(!su::item(p,ac,opts));opts[0xdd]=0;mo=false;
        tr=true;assert(!su::item(p,ac,opts));tr=false;
        g_gearOn=false;assert(su::item(p,ac,opts));g_gearOn=true;
        assert(su::item(p+8,ac,opts));refuse=false;assert(!su::item(p,ac,opts));
        // Smokes: groups 1 cigarettes, 2 cigars, 3 the third smoke, 4 food. fits = has an action for this seat.
        static bool fits[5],itemBound;itemBound=false;
        fits[1]=fits[4]=true;fits[2]=fits[3]=false;
        su::smokeOrig=(void*)+[](unsigned* out,const su::Query* q)->uintptr_t{
            assert(q->a[3]==9&&q->b[5]==7);bool bound=itemBound&&q->group==1&&q->item!=su::smokes[0];
            *out=q->group<5&&fits[q->group]&&!bound?q->group*101:0;return 5;};
        auto action=[&](uintptr_t who,int n,bool named=true){su::Query q{};q.ped=who;q.a[3]=9;q.b[5]=7;q.group=n;
            q.item=!named?0:n<4?su::smokes[n-1]:0x777;unsigned v=55;assert(su::smoke(&v,&q)==5);return v;};
        g_active=true;su::tick(false,false,0);
        for(auto& x:su::groups)x=0;
        assert(!action(p,2)&&action(p,1)==101);                        // on foot: untouched, groups learned
        su::tick(true,false,0);
        assert(action(p,2)==101&&action(p,2,false)==101&&action(p,1)==101&&!action(p+8,2)&&action(p,4)==404);
        itemBound=true;assert(action(p,2)==101);itemBound=false;        // action tied to the cigarette item
        fits[2]=true;assert(action(p,2)==202);                       // its own action comes first
        su::learn(202,false);assert(action(p,2)==101);                // unless the game refused it
        su::learn(101,true);su::learn(101,false);assert(action(p,1)==101&&action(p,2)==101);
        su::learn(202,true);assert(action(p,2)==202);
        fits[4]=false;assert(!action(p,4));
        g_gearOn=false;fits[2]=false;assert(!action(p,2));g_gearOn=true;
        su::tick(false,false,0);su::tick(true,false,0);assert(!su::verdict(101));
        su::tick(false,false,0);g_playerPed=oldPed;g_weaponsOn=oldGuns;weaponSelection=oldSel;g_gearOn=oldGear;
        puts("PASS: seat weapon choice, kept choice, other checks, other people, aircraft items only");
    }
    {
        static float pos[3],vel[3];static bool heli,air,pilot,engine;static int set,off;
        struct Sim{static vise_status_t VISE_CALL call(void*,uint64_t h,vise_native_ctx_v1* c){
            c->return_count=2;auto& v=c->returns[0];
            switch(h){
                case 0xe5d157829f6b52feull:c->returns[0]=70;c->returns[1]=71;break;
                case 0x8f49ac9944bf22ddull:assert(c->args[0]==70&&unsigned(c->args[2])==unsigned(-1));c->returns[0]=pilot?11:5;c->returns[1]=22;break;
                case 0x6cab093019d8ab2full:c->returns[0]=uint64_t(int64_t(-1));break;
                case 0x6def2c9a2589560cull:v=900;break;
                case 0x6241eb3f464a92e9ull:assert(c->args[0]==900);v=heli;break;
                case 0xd33613cfe552cf8aull:v=engine;break;
                case 0x18afb44582a4e077ull:v=0;break;
                case 0xb68dff497791c813ull:v=air;break;
                case 0xdca728e5a6798c28ull:v=c->args[0]==0xe685e32f;break;
                case 0xc0bfa362bbc41735ull:case 0xc6f47cef4b193234ull:case 0x895ead2037acdcf1ull:v=0;break;
                case 0xf863094301664992ull:++off;break;
                case 0x27306b56b7fa2d4eull:memcpy(c->returns,vel,12);break;
                case 0x6c660bb25792a0f9ull:assert(c->args[0]==70);memcpy(c->returns,pos,12);break;
                case 0x91692e90e3664484ull:assert(c->arg_count==4&&c->args[0]==70&&c->args[1]==71);memcpy(vel,&c->args[2],8);memcpy(vel+2,&c->args[3],4);++set;break;
                default:assert(false);
            }
            return VISE_OK;}};
        auto saved=hostApi;static vise_host_api_v1 sim;sim=*hostApi;sim.invoke_native=Sim::call;hostApi=&sim;
        const bool g1=g_weaponsOn,g2=weaponSelection;g_weaponsOn=weaponSelection=true;
        const Entity me{11,22};constexpr unsigned rifle=0xe685e32f,small=0x362c337e;
        auto fresh=[&]{pos[0]=100;pos[1]=-50;pos[2]=80;vel[0]=30;vel[1]=10;vel[2]=-4;heli=air=pilot=engine=true;set=off=0;};
        fresh();Hover hv{};ULONGLONG t=1000;float worst=0;
        auto run=[&](int n,unsigned w,unsigned chosen){for(int i=0;i<n;++i){hv.tick(me,true,w,chosen,t);t+=36;
            float before=sqrtf(vel[0]*vel[0]+vel[1]*vel[1]+vel[2]*vel[2]);(void)before;
            vel[2]-=.25f;vel[0]+=.05f;for(int k=0;k<3;++k)pos[k]+=vel[k]*.036f;}};   // sink and wind between ticks
        run(1,rifle,rifle);assert(hv.active&&vel[0]>25);               // no sudden stop
        run(200,rifle,rifle);assert(hv.placed);
        const float hold[3]={pos[0],pos[1],pos[2]};
        for(int i=0;i<1000;++i){run(1,rifle,rifle);for(int k=0;k<3;++k)worst=std::max(worst,fabsf(pos[k]-hold[k]));}
        assert(worst<.5f&&off>=8*1200);
        int was=set;run(5,small,small);assert(!hv.active&&set==was);     // pistol: pilot flies
        g_gearOn=true;for(unsigned t2:{0xa120af7bu,0xeba4bbdeu}){run(3,t2,t2);assert(hv.active);run(3,small,small);assert(!hv.active);}
        run(3,rifle,small);assert(!hv.active);                         // not picked from the wheel
        for(bool* need:{&heli,&air,&pilot,&engine}){fresh();*need=false;run(3,rifle,rifle);assert(!hv.active&&!set&&!off);}
        fresh();run(3,rifle,rifle);assert(hv.active);g_weaponsOn=false;run(1,rifle,rifle);assert(!hv.active);
        hostApi=saved;g_weaponsOn=g1;weaponSelection=g2;
        printf("PASS: longarm hover, smooth stop, drift %.2f m in 36 s, pistol, passenger, ground, engine off\n",worst);
    }
    {
        namespace su=equip::seatUse;
        static float speed;static bool moto,driver;static unsigned off;
        struct Sim{static vise_status_t VISE_CALL call(void*,uint64_t h,vise_native_ctx_v1* c){
            c->return_count=2;auto* r=c->returns;
            switch(h){
                case 0xe5d157829f6b52feull:r[0]=70;r[1]=71;break;
                case 0x8f49ac9944bf22ddull:r[0]=driver?11:5;r[1]=22;break;
                case 0x6cab093019d8ab2full:c->returns[0]=uint64_t(int64_t(-1));break;
                case 0x6def2c9a2589560cull:r[0]=900;break;
                case 0xdeda33888cce42e0ull:assert(c->args[0]==900);r[0]=moto;break;
                case 0xeafceb0e8164eabfull:r[0]=0;break;
                case 0x27306b56b7fa2d4eull:{float f[3]={speed,0,0};memcpy(r,f,12);break;}
                case 0xdca728e5a6798c28ull:r[0]=c->args[0]==0xe685e32f;break;
                case 0xc0bfa362bbc41735ull:case 0xc6f47cef4b193234ull:r[0]=0;break;
                case 0xf863094301664992ull:off|=unsigned(c->args[1])==0x5b9fd4e2u?1:unsigned(c->args[1])==0x6e1f639bu?2:unsigned(c->args[1])==0x65d24c98u?4:64;break;
                default:assert(false);
            }
            return VISE_OK;}};
        auto saved=hostApi;static vise_host_api_v1 sim;sim=*hostApi;sim.invoke_native=Sim::call;hostApi=&sim;
        const bool g1=g_weaponsOn,g2=weaponSelection,g3=g_active;g_weaponsOn=weaponSelection=true;g_active=true;
        const auto oldPed=g_playerPed.load();static unsigned char ped[0x100];const auto p=uintptr_t(ped);g_playerPed=p;
        const Entity me{11,22};constexpr unsigned rifle=0xe685e32f,small=0x362c337e;
        Bike b{};moto=driver=true;speed=12;off=0;
        auto step=[&](bool open,unsigned w){su::tick(true,open,w);b.tick(me,true,open,w,su::chosen.load());};
        step(true,su::hands);assert(!su::mayHold(p,rifle)&&!su::mayHold(p,small));     // sizes not known yet: wait a tick
        step(true,su::hands);assert(!su::mayHold(p,rifle)&&su::mayHold(p,small)&&!b.parked&&!off);
        speed=.2f;step(true,su::hands);assert(su::mayHold(p,rifle)&&su::mayHold(p,small));
        step(true,rifle);step(false,rifle);assert(b.parked&&off==7);
        speed=3;off=0;step(false,rifle);assert(b.parked&&su::mayHold(p,rifle)&&off==5);    // pushed: keeps it, brake works
        off=0;step(true,small);step(false,small);assert(!b.parked&&!off&&su::mayHold(p,small));
        moto=false;step(true,su::hands);assert(!b.car.valid()&&!su::moving&&su::mayHold(p,rifle));  // car, aircraft: no such rule
        moto=true;driver=false;step(true,su::hands);assert(!b.car.valid());                  // passenger
        su::tick(false,false,0);b.tick(me,false,false,0,0);assert(!b.car.valid()&&!su::moving);
        hostApi=saved;g_weaponsOn=g1;weaponSelection=g2;g_active=g3;g_playerPed=oldPed;
        puts("PASS: motorcycle, pistol while riding, longarm only when stopped, passenger, car");
    }
    {
        // Pilot fire against a mock world: camera 20 m behind and above, looking level along +Y.
        static bool heli,wall,phone,endless,counts;static unsigned held,kind;static float look[3];static int rounds,reserve,shots,reloads,noYaw;static float to[3];
        struct Sim{static vise_status_t VISE_CALL call(void*,uint64_t h,vise_native_ctx_v1* c){
            c->return_count=2;auto* r=c->returns;auto v3=[&](float x,float y,float z){float f[3]={x,y,z};r[1]=0;memcpy(r,f,12);};
            switch(h){
                case 0xe5d157829f6b52feull:r[0]=70;r[1]=71;break;
                case 0x8f49ac9944bf22ddull:r[0]=11;r[1]=22;break;
                case 0x6cab093019d8ab2full:c->returns[0]=uint64_t(int64_t(-1));break;
                case 0x6def2c9a2589560cull:r[0]=900;break;
                case 0x6241eb3f464a92e9ull:r[0]=heli;break;
                case 0x535078529427c5e3ull:r[0]=0;break;
                case 0xd33613cfe552cf8aull:r[0]=1;break;
                case 0x18afb44582a4e077ull:r[0]=0;break;
                case 0x114246a28fa41d68ull:r[0]=c->args[0]!=5;break;
                case 0xc6f47cef4b193234ull:case 0x7bfb8d1a95299ab7ull:case 0xa57dcd443ded0e2full:case 0xa3a19f618e10f58dull:r[0]=0;break;
                case 0xb1316a2a38ac79e8ull:r[0]=0;break;
                case 0xce1125492239b0a1ull:r[0]=kind==1;break;
                case 0x7030af245d52aa90ull:r[0]=phone;break;
                case 0x465fe2abc5781bb4ull:*reinterpret_cast<unsigned*>(c->args[2])=held;r[0]=1;break;
                case 0xa71add9a96d61ddeull:assert(c->arg_count==5);reinterpret_cast<uint64_t*>(c->args[2])[0]=77;r[0]=1;break;
                case 0xde0ae69bb7dc0ec5ull:assert(*reinterpret_cast<uint64_t*>(c->args[2])==77);r[0]=rounds;break;
                case 0x29a34b68232d56cbull:rounds=int(c->args[3]);break;
                case 0xa4b340bdb0255de6ull:r[0]=endless;break;
                case 0xba8d5afa8221d032ull:r[0]=0;break;
                case 0xbac7810a17f0fd26ull:++reloads;break;
                case 0xf863094301664992ull:assert(unsigned(c->args[1])==0xbd143fc6u||unsigned(c->args[1])==0x31589ad1u||unsigned(c->args[1])==0x65d24c98u);noYaw+=unsigned(c->args[1])!=0x65d24c98u;break;
                case 0xcd94608b80152c74ull:r[0]=3;break;
                case 0xaa86b93ec62ddfceull:assert(c->args[2]==3);r[0]=reserve;break;
                case 0x15769d055c723003ull:r[0]=12;break;
                case 0x13d4be90acad1fdaull:v3(100,180,85);break;
                case 0x7a22d9359fd97a42ull:assert(c->args[0]==2);v3(look[0],look[1],look[2]);break;
                case 0x6c660bb25792a0f9ull:v3(100,200,80);break;
                case 0x5ce1aa79c886f927ull:{assert(c->arg_count==8&&c->args[5]==70&&c->args[6]==71);float f[3];memcpy(f,&c->args[0],8);memcpy(f+2,&c->args[1],4);
                    assert(look[2]||(fabsf(f[1]-200)<2.f&&fabsf(f[2]-85)<.01f));r[0]=8;break;}
                case 0xaef704e212175383ull:{assert(c->args[0]==8);*reinterpret_cast<unsigned*>(c->args[1])=wall;float f[3]={100,260,85};memcpy(reinterpret_cast<void*>(c->args[2]),f,12);r[0]=2;break;}
                case 0xeaab194fb3a80d82ull:assert(c->arg_count==8&&c->args[0]==11&&c->args[1]==22&&c->args[4]==1&&unsigned(c->args[5])==0xbf800000u&&!c->args[6]&&unsigned(c->args[7])==0xbf800000u);
                    memcpy(to,&c->args[2],8);memcpy(to+2,&c->args[3],4);++shots;if(counts)--rounds;break;
                default:assert(false);
            }
            return VISE_OK;}};
        // The pad is read through xinput1_4, so the test drives a stand-in with the same rules.
        auto saved=hostApi;static vise_host_api_v1 sim;sim=*hostApi;sim.invoke_native=Sim::call;hostApi=&sim;
        const bool g1=g_weaponsOn,g2=weaponSelection,g3=controls;g_weaponsOn=weaponSelection=controls=true;
        const Entity me{11,22};constexpr unsigned rifle=0xe685e32f,small=0x362c337e;
        {   // reads through the import another mod may have replaced
            auto* slot=padSlot(GetModuleHandleW(nullptr));assert(!slot||*slot);
        }
        PilotFire pf{};ULONGLONG t=GetTickCount64()+50000;
        auto fresh=[&](unsigned w,unsigned k){heli=wall=counts=true;phone=endless=false;held=w;kind=k;rounds=12;reserve=40;shots=reloads=noYaw=0;pf={};testPad={};};
        auto run=[&](int n,unsigned w,bool hov,bool wheelOpen=false){for(int i=0;i<n;++i){pf.tick(me,true,wheelOpen,w,hov,t);t+=33;}};
        fresh(small,1);run(5,small,false);assert(!shots&&GetTickCount64()<PilotFire::mark);
        testPad.buttons=XINPUT_GAMEPAD_RIGHT_SHOULDER;run(20,small,false);assert(shots==1&&rounds==11&&noYaw==50);   // one shot per press, yaw off both ways every tick
        assert(fabsf(to[0]-100)<.01f&&fabsf(to[1]-260)<.01f&&fabsf(to[2]-85)<.01f);
        testPad={};run(5,small,false);wall=false;testPad.buttons=XINPUT_GAMEPAD_RIGHT_SHOULDER;run(3,small,false);assert(shots==2&&to[1]>599);
        for(int a=-170;a<180;a+=20)for(int b=-80;b<=80;b+=20){   // every direction; angles made the way 1B4F1D0 makes them, in radians
            const float y=(a+.5f)*.01745329f,q=b*.01745329f;const float f[3]={-sinf(y)*cosf(q),cosf(y)*cosf(q),sinf(q)};
            look[0]=asinf(f[2]);look[2]=atan2f(-f[0],f[1]);PilotFire::Shot sh;PilotFire::V at;
            assert(PilotFire::target({70,71},at,sh)&&!sh.exact);
            const float dx=at.x-100,dy=at.y-180,dz=at.z-85,n=sqrtf(dx*dx+dy*dy+dz*dz);
            assert(n>399&&(dx*f[0]+dy*f[1]+dz*f[2])/n>.99999f);
            testView=f;assert(PilotFire::target({70,71},at,sh)&&sh.exact);testView=nullptr;
        }
        look[0]=look[2]=0;
        {   // Freecam's published view differs from the angles and wins; one that is not a direction is ignored
            static float view[3]={.2f,.97979590f,0};testView=view;PilotFire::Shot sh;PilotFire::V at;
            assert(PilotFire::target({70,71},at,sh)&&sh.exact&&!sh.hit&&fabsf(at.x-100-(at.y-180)*.2f/.9797959f)<.1f);
            view[0]=9;assert(PilotFire::target({70,71},at,sh)&&!sh.exact);
            view[0]=0;view[1]=-1;assert(PilotFire::target({70,71},at,sh)&&!sh.exact);testView=nullptr;
        }
        testPad={};run(5,small,false);testPad.rt=255;testPad.buttons=XINPUT_GAMEPAD_A;run(9,small,false);assert(shots==2);          // RT flies while a pistol is out
        for(WORD other:{XINPUT_GAMEPAD_DPAD_DOWN,XINPUT_GAMEPAD_LEFT_SHOULDER}){testPad={};run(5,small,false);testPad.buttons=XINPUT_GAMEPAD_RIGHT_SHOULDER|other;run(9,small,false);assert(shots==2);}
        testPad={};run(5,small,false);testPad.buttons=XINPUT_GAMEPAD_RIGHT_SHOULDER;run(9,small,false,true);phone=true;run(9,small,false);phone=false;assert(shots==2);
        testPad={};run(30,small,false);testPad.buttons=XINPUT_GAMEPAD_RIGHT_SHOULDER;run(9,small,false);assert(shots==3);
        fresh(rifle,0);run(3,rifle,true);testPad.rt=255;run(91,rifle,true);                        // 3 s held: empties, then waits
        assert(shots==12&&!rounds&&reloads==1&&PilotFire::loading);
        run(60,rifle,true);assert(shots>12&&reserve==40);
        fresh(rifle,0);counts=false;run(3,rifle,true);testPad.rt=255;run(12,rifle,true);testPad={};run(3,rifle,true);
        assert(shots>2&&rounds==12-shots);                                                      // the mod counts if the game does not
        fresh(rifle,0);counts=false;endless=true;run(3,rifle,true);testPad.rt=255;run(12,rifle,true);assert(shots>2&&rounds==12);
        fresh(rifle,0);reserve=0;rounds=0;run(3,rifle,true);testPad.rt=255;run(200,rifle,true);assert(!shots&&!rounds);
        fresh(rifle,0);testPad.rt=255;run(9,small,true);assert(!shots&&!noYaw);                          // selected but not in hand yet
        // On a bike: a parked longarm, or a pistol the game itself cannot aim there. Otherwise the game's own aiming.
        const Entity moto{70,71};auto ride=[&](int n,unsigned w,bool parked){for(int i=0;i<n;++i){pf.tick(me,true,false,w,parked,t,moto);t+=33;}};
        fresh(rifle,0);heli=false;ride(3,rifle,true);testPad.rt=255;ride(9,rifle,true);assert(shots>1);
        fresh(small,1);heli=false;equip::seatUse::lifted=0;ride(3,small,false);testPad.buttons=XINPUT_GAMEPAD_RIGHT_SHOULDER;ride(9,small,false);assert(!shots);
        testPad={};equip::seatUse::lifted=small;ride(20,small,false);testPad.buttons=XINPUT_GAMEPAD_RIGHT_SHOULDER;ride(9,small,false);assert(shots==1);equip::seatUse::lifted=0;
        fresh(rifle,0);testPad.rt=255;heli=false;run(9,rifle,true);assert(!shots);fresh(5,0);testPad.rt=255;run(9,5,true);assert(!shots); // car, not a gun
        fresh(rifle,0);run(3,rifle,true);testPad.rt=255;pf.tick(me,false,false,rifle,true,t);assert(!shots&&!PilotFire::mark);
        hostApi=saved;g_weaponsOn=g1;weaponSelection=g2;controls=g3;
        puts("PASS: pilot fire, aim point, single and automatic, ammo, reload, empty, blocked inputs, other vehicles");
    }
    {
        // A cockpit 1 m around the eyes with one open side: anything heading west (-X) leaves it.
        static int made,gone,active,rendering,lights,torchOn;static unsigned held;static bool sealed,frozen,intruder,hand;
        static float gamePic[3];static bool viaGame;viaGame=false;static float pace,focused;static bool barrel;pace=focused=0;barrel=false;static float drift,carYaw,gunAt[3],gunTurn[3];static int gunOn,fastenings;static bool stubborn;gunOn=11;fastenings=0;stubborn=false;carYaw=0;
        // The gun is an object of its own: in the hand, or fastened to the vehicle.
        struct Things{
            using SV=ScopeView;using V=SV::V;
            static SV::Axes car(){auto a=SV::turned({0,0,carYaw});a.at={100+drift,200,80};return a;}
            static SV::Axes hand(){auto a=SV::turned({.3f,.2f,1.1f});a.at={100.3f+drift,200.6f,80.5f};return a;}
            static SV::Axes of(uint64_t id){
                if(id!=55)return id==70?car():hand();
                const auto b=gunOn==70&&!stubborn?car():hand(),r=SV::turned({gunTurn[0],gunTurn[1],gunTurn[2]});
                auto w=[&](V v){return SV::sum(b.x,v.x,b.y,v.y,b.z,v.z);};
                SV::Axes o{w({gunAt[0],gunAt[1],gunAt[2]}),w(r.x),w(r.y),w(r.z)};o.at=SV::sum(o.at,1,b.at,1,{},0);return o;
            }
        };
        static int fixedTo;static bool farLight,nearLight;static float cp[3],cr[3],cf,gy,gp,lightAt[3];static float world;
        struct Sim{static vise_status_t VISE_CALL call(void*,uint64_t h,vise_native_ctx_v1* c){
            c->return_count=2;auto* r=c->returns;auto v3=[&](float x,float y,float z){float f[3]={x,y,z};r[1]=0;memcpy(r,f,12);};
            auto f=[&](int i,bool hi=false){return Hover::real(c->args[i],hi);};
            static float d[3],o[3],len;static bool own;
            switch(h){
                case 0xbf1794b1e83f8039ull:assert(c->arg_count==5&&c->args[2]==21030);v3(100+drift,200.5f,81);break;
                case 0x6c660bb25792a0f9ull:v3(100+drift,200,80);break;
                case 0x7a22d9359fd97a42ull:if(rendering)v3(cr[0],cr[1],cr[2]);else v3(gp,0,gy);break;
                case 0xa7d6a859fdad2d4aull:v3(gp,0,gy);break;
                case 0x13d4be90acad1fdaull:if(viaGame)v3(gamePic[0],gamePic[1],gamePic[2]);else if(intruder)v3(60,200,90);else if(rendering)v3(cp[0],cp[1],cp[2]);else v3(100,190,84);break;
                case 0xd81d29f467466460ull:assert(c->arg_count==8&&c->args[0]==26379945&&f(5)==50.f&&c->args[7]==2);++made;r[0]=77;break;
                case 0x89b028fbeac52ba8ull:r[0]=c->args[0]==77;break;
                case 0x8d59ec9b56dbfd7dull:case 0x9be7e061ba0276ecull:break;
                case 0x9ec7ff3778d6a435ull:active=int(c->args[1]);break;
                case 0x2802aebab1981f49ull:assert(c->args[0]==77);++gone;break;
                case 0x1b6bd1b0ccd7ee98ull:assert(c->arg_count==6&&c->args[3]==1);rendering=int(c->args[0]);break;
                case 0xd3651963b68394e5ull:{const auto a=Things::of(c->args[0]);const auto l=ScopeView::inside(a,ScopeView::less({f(2),f(2,true),f(3)},a.at));v3(l.x,l.y,l.z);break;}
                case 0x4f1ed7b7e7660cd7ull:{const auto a=Things::of(c->args[0]);const auto w=ScopeView::sum(a.x,f(2),a.y,f(2,true),a.z,f(3));v3(w.x+a.at.x,w.y+a.at.y,w.z+a.at.z);break;}
                case 0x54f86920946442c7ull:assert(c->arg_count==14&&c->args[0]==55&&c->args[13]==2);gunOn=int(c->args[2]);++fastenings;
                    gunAt[0]=f(5);gunAt[1]=f(5,true);gunAt[2]=f(6);gunTurn[0]=f(7);gunTurn[1]=f(7,true);gunTurn[2]=f(8);break;
                case 0x6b68fac1eab5c3adull:r[0]=c->args[0]==55&&int(c->args[2])==gunOn;break;
                case 0xd1f0e9882bd42914ull:r[0]=1;break;
                case 0x41a551cec0bd72f7ull:r[0]=31;break;
                case 0xcb97e35a7d305af1ull:{const auto a=Things::hand();v3(a.at.x,a.at.y,a.at.z);break;}
                case 0x8d09b8c0c54c5889ull:v3(.3f,.2f,1.1f);break;
                case 0xb4913ded09cecb3aull:r[0]=0;break;
                case 0x0d0d98b647f35d6bull:r[0]=0;break;
                case 0xf863094301664992ull:assert(!c->args[0]&&c->args[2]==1);break;
                case 0x904f5a6d023f2080ull:assert(c->arg_count==6&&c->args[1]==70&&c->args[5]==1);++fixedTo;{const auto a=Things::car();const auto w=ScopeView::sum(a.x,f(3),a.y,f(3,true),a.z,f(4));cp[0]=w.x+a.at.x;cp[1]=w.y+a.at.y;cp[2]=w.z+a.at.z;}break;
                case 0xf52878e69c20597eull:assert(c->arg_count==5&&c->args[3]==2);cr[0]=f(1);cr[1]=f(1,true);cr[2]=f(2);break;
                case 0x77262bd6d89991a6ull:cf=f(1);break;
                case 0x47c2b2f55b844000ull:assert(c->arg_count==12&&c->args[0]==77&&c->args[7]==21&&c->args[9]==2);
                    cp[0]=f(1);cp[1]=f(1,true);cp[2]=f(2);cr[0]=f(3);cr[1]=f(3,true);cr[2]=f(4);cf=f(5);break;
                case 0x5ce1aa79c886f927ull:{o[0]=f(0);o[1]=f(0,true);o[2]=f(1);d[0]=f(2)-o[0];d[1]=f(2,true)-o[1];d[2]=f(3)-o[2];
                    len=sqrtf(d[0]*d[0]+d[1]*d[1]+d[2]*d[2]);for(float& q:d)q/=len;own=c->args[5]==70;assert(c->args[5]!=11&&(c->args[4]==31||c->args[4]==511||c->args[4]==15||c->args[4]==495));r[0]=9;break;}
                case 0xaef704e212175383ull:{r[0]=2;float at=1e9f;if(!own&&(sealed||d[0]>-.5f)){at=100+copysignf(1.f,d[0])-o[0];at=fabsf(d[0])>.01f?at/d[0]:1;if(at>1.4f)at=1.4f;if(at<.01f)at=1e9f;}if(hand&&fabsf(o[0]-99.8f)<.05f&&fabsf(o[1]-200.5f)<.05f)at=.1f;if(at>1e8f&&world<len)at=world;
                    uint64_t* who=reinterpret_cast<uint64_t*>(c->args[4]);who[0]=who[1]=0;const float dx=o[0]-cp[0],dy=o[1]-cp[1],dz=o[2]-cp[2];if(barrel&&gunOn==70&&dx*dx+dy*dy+dz*dz<1.2f){at=.3f;who[0]=55;who[1]=66;}
                    *reinterpret_cast<unsigned*>(c->args[1])=at<1e8f;float p[3]={o[0]+d[0]*at,o[1]+d[1]*at,o[2]+d[2]*at};memcpy(reinterpret_cast<void*>(c->args[2]),p,12);break;}
                case 0x7030af245d52aa90ull:r[0]=0;break;
                case 0x895ead2037acdcf1ull:r[0]=c->args[0]==0xa120af7b;break;
                case 0xdca728e5a6798c28ull:r[0]=c->args[0]==0xe685e32f||c->args[0]==99;break;
                case 0xc0bfa362bbc41735ull:case 0xc6f47cef4b193234ull:r[0]=0;break;
                case 0x7bfb8d1a95299ab7ull:r[0]=c->args[0]==99;break;
                case 0x465fe2abc5781bb4ull:*reinterpret_cast<unsigned*>(c->args[2])=held;r[0]=1;break;
                case 0x27306b56b7fa2d4eull:v3(pace,0,0);break;
                case 0xe48a98cdee0cd449ull:assert(c->arg_count==2&&c->args[0]==77);focused=f(1);break;
                case 0x650f4a03c4c6f56cull:r[0]=55;r[1]=66;break;
                case 0x0edaf24c4f42011dull:r[0]=torchOn;break;
                case 0xf293ff178df6cd4bull:assert(c->args[0]==55);torchOn=int(c->args[2]);break;
                case 0xf206d80b2d261fb3ull:assert(c->arg_count==7);lightAt[0]=f(0);lightAt[1]=f(0,true);lightAt[2]=f(1);if(!lights++||f(5)>3)farLight=f(5)>3;nearLight=f(5)<3;break;
                default:assert(false);
            }
            return VISE_OK;}};
        auto saved=hostApi;static vise_host_api_v1 sim;sim=*hostApi;sim.invoke_native=Sim::call;hostApi=&sim;
        const bool g3=g_gearOn;g_gearOn=true;
        const Entity me{11,22},craft{70,71};constexpr unsigned rifle=0xe685e32f,glasses=0xa120af7b;
        Scope sc{};ULONGLONG t=1000;world=60;testPad={};
        auto run=[&](int n,unsigned w,Entity v){held=w;for(int i=0;i<n;++i){
            if(!frozen){gy-=testPad.rx*.03f;gp=std::clamp(gp+testPad.ry*.03f,-.5f,.5f);}sc.tick(me,true,false,w,v,t);t+=16;}};
        gy=1.5707963f;gp=0;                                                             // facing west, out of the door
        run(5,rifle,craft);assert(!made&&!PilotFire::scoped);
        testPad.lt=255;run(1,rifle,craft);assert(GetEnvironmentVariableW(L"VI_AIM_VIEW",nullptr,0));assert(made==1&&active==1&&rendering==1&&Scope::shown==Scope::Sight&&PilotFire::scoped&&!PilotFire::blocked);
        run(60,rifle,craft);assert(made==1&&fabsf(cf-30)<.1f&&fabsf(cr[2]-gy)<1e-4f&&!cr[1]&&fabsf(cp[0]-99.8f)<.02f&&fabsf(cp[1]-200.5f)<.02f);
        testPad.rx=1;run(20,rifle,craft);testPad.rx=0;run(1,rifle,craft);
        assert(cr[2]<1.5f&&cr[2]>.9f);                                                 // turned right, slower than the wide view
        for(int i=0;i<40;++i){testPad.rx=1;run(5,rifle,craft);if(PilotFire::blocked)break;}
        assert(PilotFire::blocked);testPad.rx=0;                                       // airframe in the way
        const float held1=cr[2];gy+=1;run(30,rifle,craft);assert(cr[2]==held1);         // the game's camera turning by itself is ignored
        frozen=true;testPad.rx=1;run(10,rifle,craft);assert(Scope::wrap(cr[2]-held1)<0);testPad.rx=0;   // game camera asleep: the stick still works
        testPad.ry=1;run(300,rifle,craft);assert(cr[0]>1.4f&&cr[0]<1.46f);testPad.ry=0;frozen=false;
        testPad.ly=1;run(200,rifle,craft);assert(fabsf(cf-18)<.2f);testPad.ly=-1;run(300,rifle,craft);assert(fabsf(cf-42)<.3f);testPad.ly=0;
        hand=true;PilotFire::blocked=false;run(1,rifle,craft);hand=false;                    // a hand in front of the eyes is stepped over
        testPad.lt=0;run(1,rifle,craft);assert(!GetEnvironmentVariableW(L"VI_AIM_VIEW",nullptr,0));assert(gone==1&&!rendering&&!active&&!Scope::shown&&!PilotFire::scoped&&!PilotFire::blocked);
        testPad.lt=255;run(5,99,craft);assert(Scope::shown==Scope::Sniper);run(1,rifle,craft);assert(gone==2);  // other weapon: closes, needs a new pull
        run(5,rifle,craft);assert(made==2);testPad.lt=0;run(1,rifle,craft);
        {   // the game's two zoom steps decide, without them R3 changes the zoom here
            Scope z{};z.byGame=z.road=true;z.low=8.6f;z.high=18.2f;z.fov=z.want=8.6f;z.clicked=true;Pad q{};
            auto go=[&](WORD b,int ms){q.buttons=b;for(int i=0;i<ms;i+=20){z.look(q,.02f);Sleep(20);}};
            gameAim::testZoom=0;z.opened=GetTickCount64();go(0,60);assert(z.want==18.2f);          // left at the close step last time, the game starts wide
            go(XINPUT_GAMEPAD_RIGHT_THUMB,40);assert(z.want==18.2f);gameAim::testZoom=.2f;go(0,20);assert(z.want==8.6f);gameAim::testZoom=1;
            go(0,40);go(XINPUT_GAMEPAD_RIGHT_THUMB,40);gameAim::testZoom=.7f;go(0,40);assert(z.want==18.2f);
            go(0,40);go(XINPUT_GAMEPAD_RIGHT_THUMB,40);go(0,400);assert(z.want==8.6f);                // the game did not react
            gameAim::testZoom=-1;go(XINPUT_GAMEPAD_RIGHT_THUMB,20);assert(z.want==18.2f);
        }
        {   // under a parachute L3 decides, and LT stays a turn
            auto jump=[&](int n,int want){held=rifle;for(int i=0;i<n;++i){sc.tick(me,true,false,rifle,craft,t,true,want);t+=16;}};
            testPad={};testPad.lt=255;jump(5,0);assert(!Scope::shown);testPad.lt=0;jump(20,1);assert(Scope::shown&&!PilotFire::blocked);
            jump(1,0);assert(!Scope::shown&&!rendering&&!sc.wait);jump(5,1);assert(Scope::shown);jump(1,0);made=gone=2;
        }
        testPad.lt=255;run(200,glasses,craft);assert(Scope::shown==Scope::Binoculars&&!PilotFire::blocked&&cf<17);
        run(1,glasses,Entity{});assert(!rendering);testPad.lt=0;run(1,glasses,craft);     // flying off or getting out
        sealed=true;testPad.lt=255;run(3,rifle,craft);assert(!PilotFire::blocked);sealed=false;                // no openings at all: not used
        intruder=true;run(40,rifle,craft);assert(!rendering&&!PilotFire::scoped);intruder=false;const int m=made;run(9,rifle,craft);assert(made==m);
        testPad.lt=0;run(1,rifle,craft);testPad.lt=255;run(1,0x362c337e,craft);assert(made==m);testPad.lt=0;    // pistol has no sight here
        testParts=77;scopeBook.learn(rifle,77,9,1);scopeBook.learn(rifle,77,15,1);          // the real scope, seen on foot
        run(1,rifle,craft);testPad.lt=255;run(90,rifle,craft);assert(Scope::shown==Scope::Sniper&&fabsf(cf-15)<.1f);
        testPad.ly=1;run(200,rifle,craft);assert(fabsf(cf-9)<.1f);testPad.ly=-1;run(200,rifle,craft);assert(fabsf(cf-15)<.1f);testPad.ly=0;
        testPad.lt=0;run(1,rifle,craft);testParts=78;testPad.lt=255;run(90,rifle,craft);assert(Scope::shown==Scope::Sight&&cf>17);   // other parts, not seen yet
        testPad.lt=0;run(1,rifle,craft);testParts=0;
        assert(made==gone);
        {   // In a moving car the view is fixed to the car, the left stick only steers and R3 changes the zoom
            Scope cs{};testPad={};held=rifle;auto drive=[&](int n){for(int i=0;i<n;++i){drift+=.5f;cs.tick(me,true,false,rifle,craft,t,true);t+=16;}};
            drive(2);testPad.lt=255;drive(3);assert(Scope::standing);testPad.lt=0;drive(2);assert(!Scope::standing);pace=9;testPad.lt=255;drive(3);assert(!Scope::standing&&PilotFire::scoped);testPad.lt=0;drive(2);
            const int f0=fixedTo;drive(2);testPad.lt=255;testPad.ly=1;drive(120);assert(fixedTo>f0+100&&fabsf(cp[0]-(100+drift))<.25f&&PilotFire::scoped);
            const float w0=cf;testPad.buttons=XINPUT_GAMEPAD_RIGHT_THUMB;drive(60);assert(cf<w0-5);testPad.buttons=0;drive(5);testPad.buttons=XINPUT_GAMEPAD_RIGHT_THUMB;drive(60);assert(fabsf(cf-w0)<.5f);
            testPad={};drive(2);assert(!PilotFire::scoped&&made==gone);drift=0;
        }
        {   // The gun's own scope: held where it was on foot, in any direction, in a turning car, and put back in the hand
            using SV=ScopeView;
            for(SV::V a:{SV::V{.4f,-.7f,2.1f},SV::V{-1.2f,.9f,-3.f},SV::V{0,0,0}}){const auto x=SV::turned(a);const auto b=SV::angles(x.x,x.y,x.z);assert(fabsf(a.x-b.x)+fabsf(a.y-b.y)+fabsf(a.z-b.z)<1e-4f);}
            gunOn=11;gunAt[0]=.05f;gunAt[1]=.02f;gunAt[2]=-.01f;gunTurn[0]=.1f;gunTurn[1]=-.2f;gunTurn[2]=1.4f;const auto first=Things::of(55);
            testParts=91;scopeBook.learn(rifle,91,9,1);scopeBook.learn(rifle,91,15,1);
            for(unsigned i=0;i<scopeBook.count;++i)if(scopeBook.pages[i].parts==91){auto& g=scopeBook.pages[i];g.drawn=1;g.near_=.02f;g.eye={.01f,-.35f,.09f};g.ahead={0,1,0};g.up={0,0,1};}
            for(bool roads:{false,true}){
                Scope vs{};testPad={};held=rifle;gy=1.5707963f;gp=0;carYaw=0;
                auto go=[&](int n,float turnBy){for(int i=0;i<n;++i){if(testPad.rx)gy-=testPad.rx*.03f;vs.tick(me,true,false,rifle,craft,t,roads);t+=16;
                    if(vs.own.on&&i>3){   // the picture is made after the car has moved on
                        carYaw+=turnBy;const auto g=Things::of(55),k=Things::car();const auto view=SV::turned({cr[0],cr[1],cr[2]});
                        const auto o=SV::sum(k.x,vs.own.putAt.x,k.y,vs.own.putAt.y,k.z,vs.own.putAt.z);(void)o;
                        const auto e=SV::inside(g,SV::less({cp[0],cp[1],cp[2]},g.at));
                        assert(SV::dot(g.y,view.y)>.99999f&&SV::dot(g.x,view.x)>.99999f);
                        if(!turnBy)assert(fabsf(e.x-.01f)<.002f&&fabsf(e.y+.35f)<.002f&&fabsf(e.z-.09f)<.002f);
                    }else carYaw+=turnBy;}};
                go(2,0);testPad.lt=255;go(60,0);assert(vs.own.on&&vs.own.good&&Scope::real_&&Scope::shown==Scope::Sniper&&gunOn==70&&fabsf(cf-15)<.2f);
                testPad.rx=1;testPad.ry=.5f;go(120,0);testPad.rx=testPad.ry=0;go(120,.01f);assert(vs.own.good&&Scope::real_);
                gy=1.5707963f;gp=0;vs.yaw=gy;vs.pitch=0;barrel=true;go(60,0);barrel=false;assert(vs.own.good&&!PilotFire::blocked&&fabsf(focused-61.5f)<1.f);   // the gun is not in its own way, and the focus is on the target
                testPad.lt=0;carYaw=0;go(2,0);assert(gunOn==11&&!Scope::real_&&made==gone);
                const auto last=Things::of(55);const auto d=SV::less(last.at,first.at);assert(SV::dot(d,d)<1e-6f&&SV::dot(last.x,first.x)>.9999f&&SV::dot(last.y,first.y)>.9999f);
                stubborn=true;testPad.lt=255;go(1,0);{for(int i=0;i<70;++i){vs.tick(me,true,false,rifle,craft,t,roads);t+=16;}}
                assert(!vs.own.on&&!Scope::real_&&Scope::shown==Scope::Sniper);stubborn=false;testPad.lt=0;vs.tick(me,true,false,rifle,craft,t,roads);t+=16;assert(gunOn==11&&made==gone);   // it will not stay: drawn sight
            }
            testParts=0;testPad={};
        }
        {   // A gun just taken from the wheel is not touched before the game has finished handing it over
            Scope::quick=500;Scope::slow=1500;Scope vs{};testPad={};held=rifle;static_assert(sizeof vs>0);
            auto go=[&](int n){for(int i=0;i<n;++i){vs.tick(me,true,false,rifle,craft,t);t+=16;}};
            go(1);testPad.lt=255;go(25);assert(!vs.cam&&!PilotFire::scoped);go(75);assert(vs.cam&&PilotFire::scoped);
            {const float z0=vs.want;testPad.buttons=XINPUT_GAMEPAD_DPAD_DOWN;go(60);const float z1=vs.want;testPad.buttons=XINPUT_GAMEPAD_DPAD_UP;go(120);testPad.buttons=0;
                assert(z1>=z0&&vs.want<z1*.8f&&vs.want>=vs.low);}
            testPad.lt=0;go(1);testPad.lt=255;go(1);assert(vs.cam);testPad.lt=0;go(1);assert(!vs.cam);   // at once from then on
            held=glasses;go(1);held=rifle;testPad.lt=255;go(3);assert(!vs.cam);testPad.lt=0;go(1);Scope::quick=Scope::slow=0;
            // both inputs count as pressed during the call only
            static uintptr_t v[64];static uint8_t off=0;static int got;got=0;v[2]=5;v[3]=uintptr_t(&off);v[12]=0;v[13]=0;auto* o0=gameAim::inputOrig;
            gameAim::inputOrig=(void*)+[](uintptr_t q){auto* m=reinterpret_cast<uintptr_t*>(q);got=(m[2]&&m[3]?*reinterpret_cast<uint8_t*>(m[3]):0)+2*(m[12]&&m[13]?*reinterpret_cast<uint8_t*>(m[13]):0);};
            gameAim::aimId.id=gameAim::allowId.id=1;gameAim::ask(true);gameAim::input(uintptr_t(v));assert(got==3&&v[2]==5&&v[3]==uintptr_t(&off)&&!v[12]&&!v[13]);
            gameAim::ask(false);gameAim::input(uintptr_t(v));assert(got==0);gameAim::aimId={};gameAim::allowId={};gameAim::inputOrig=o0;testPad={};
        }
        {   // The game's own first-person camera in the picture: placed by the hook, with the car as it stands then
            using SV=ScopeView;alignas(16) static float carObj[64],camObj[0x1000/4],outF[64];static uint8_t dir[0x1000];static uintptr_t dirP,picP;static bool up;
            dirP=uintptr_t(dir);*reinterpret_cast<uintptr_t*>(dir+0x910)=uintptr_t(camObj);*reinterpret_cast<uintptr_t*>(camObj)=4242;
            gameAim::directorSlot=uintptr_t(&dirP);gameAim::pictureSlot=uintptr_t(&picP);gameAim::firstPerson=4242;gameAim::frameOrig=(void*)+[](uintptr_t,uintptr_t){};
            gameAim::aimId.id=gameAim::allowId.id=gameAim::frameId.id=1;Scope::testCar=uintptr_t(carObj);Scope::gameOff=false;
            auto object=[&]{const auto a=Things::car();const SV::V r[4]={a.x,a.y,a.z,a.at};for(int i=0;i<4;++i){carObj[16+i*4]=r[i].x;carObj[17+i*4]=r[i].y;carObj[18+i*4]=r[i].z;}
                short tile[2]={2,-1};carObj[28]-=64;carObj[29]+=32;memcpy(&carObj[31],tile,4);};
            testParts=91;gunOn=11;gunAt[0]=.05f;gunAt[1]=.02f;gunAt[2]=-.01f;gunTurn[0]=.1f;gunTurn[1]=-.2f;gunTurn[2]=1.4f;
            const int made0=made;
            for(unsigned w:{rifle,glasses})for(bool roads:{false,true}){
                Scope vs{};testPad={};held=w;gy=1.5707963f;gp=0;carYaw=.4f;up=viaGame=true;gameAim::shownAt=0;
                auto go=[&](int n,float turnBy){for(int i=0;i<n;++i){object();vs.tick(me,true,false,w,craft,t,roads);t+=16;carYaw+=turnBy;object();
                    picP=up?uintptr_t(camObj):0;gameAim::frame(uintptr_t(camObj),uintptr_t(outF));gamePic[0]=outF[12]+64;gamePic[1]=outF[13]-32;gamePic[2]=outF[14];
                    assert(gunOn==11&&!vs.own.on);   // the gun stays in his hand
                    }};
                go(2,0);testPad.lt=255;go(70,0);assert(vs.byGame&&vs.confirmed&&!vs.cam&&Scope::real_&&PilotFire::scoped);
                assert(fabsf(outF[20]-vs.fov)<1e-3f&&fabsf(camObj[0xd0/4+20]-vs.fov)<1e-3f&&fabsf(outF[4]-Scope::along(vs.yaw,vs.pitch).x)<1e-3f);
                const float y0=vs.yaw;testPad.rx=1;go(30,.01f);testPad.rx=0;assert(Scope::wrap(vs.yaw-y0)<-.01f);
                testPad.lt=0;go(2,0);assert(!vs.byGame&&!Scope::real_&&!PilotFire::scoped&&gunOn==11);
                assert(made==made0);
            }
            viaGame=false;
            {   // it never comes up: the mod's camera takes over while LT is still held
                Scope vs{};testPad={};held=rifle;carYaw=0;object();gameAim::shownAt=0;auto go=[&](int n){for(int i=0;i<n;++i){vs.tick(me,true,false,rifle,craft,t);t+=16;}};
                go(2);testPad.lt=255;go(20);assert(vs.byGame&&!vs.cam);go(80);assert(!vs.byGame&&vs.cam&&!Scope::gameOff&&vs.skipGame&&made==made0+1&&PilotFire::scoped);testPad.lt=0;go(2);assert(made==gone);
            }
            gameAim::aimId={};gameAim::allowId={};gameAim::frameId={};Scope::gameOff=false;Scope::failures=0;testParts=0;testPad={};carYaw=0;gunOn=11;
        }
        SeatTorch st{};torchOn=0;lights=0;auto lamp=[&](int n,bool hov){held=0xeba4bbde;for(int i=0;i<n;++i){st.tick(me,true,held,craft,hov,t);t+=16;}};
        gy=1.5707963f;gp=0;lamp(60,true);assert(torchOn&&lights>20&&lightAt[0]>35&&lightAt[0]<60);
        testPad.rt=255;lamp(30,true);assert(!torchOn);testPad.rt=0;const int was2=lights;lamp(30,true);assert(lights==was2);
        testPad.rt=255;lamp(30,true);assert(torchOn);testPad.rt=0;
        torchOn=0;SeatTorch car{};for(int i=0;i<60;++i){car.tick(me,true,held,Entity{},false,t);t+=16;}assert(torchOn);  // any other seat: just on
        {   // LT with the flashlight: look around, light inside or outside
            Scope ls{};SeatTorch tl{};held=0xeba4bbde;testPad={};testPad.lt=255;gy=1.5707963f;gp=0;
            auto both=[&](int n){for(int i=0;i<n;++i){if(testPad.rx)gy-=testPad.rx*.03f;farLight=nearLight=false;ls.tick(me,true,false,held,craft,t);tl.tick(me,true,held,craft,true,t);t+=16;}};
            testPad.lt=0;both(1);testPad.lt=255;both(40);assert(Scope::shown==Scope::Lamp&&farLight&&!PilotFire::blocked);
            testPad.rx=1;both(60);testPad.rx=0;both(1);assert(nearLight&&!farLight&&!PilotFire::blocked);
            testPad.lt=0;both(2);assert(!Scope::shown&&made==gone);
        }
        testPad={};hostApi=saved;g_gearOn=g3;
        puts("PASS: sights and binoculars, look, zoom, airframe check, sealed airframe, other camera, cleanup, flashlight");
    }
    {
        // Seats: -1 pilot, 0 friend or empty, 1 and 2 behind. The real binocular view exists where view says.
        static int wheel;static bool dual,held2;static int seats[4];static bool frozen2,air,aimOn,drops;static unsigned hold;static int engines;static bool view[4];static bool stuck;
        struct Sim{static vise_status_t VISE_CALL call(void*,uint64_t h,vise_native_ctx_v1* c){
            c->return_count=2;auto* r=c->returns;const int s=int(c->args[2])+1;
            switch(h){
                case 0xe5d157829f6b52feull:r[0]=70;r[1]=71;break;
                case 0x8f49ac9944bf22ddull:assert(c->args[0]==70);r[0]=s<4?seats[s]:0;r[1]=22;break;
                case 0x355b131b1fad3e4eull:r[0]=!seats[s];break;
                case 0x8e42f445123dfa25ull:r[0]=0;break;
                case 0xea19d1f9563aa0e3ull:r[0]=3;break;
                case 0xb9cc3597cc6ed20cull:assert(c->arg_count==3);held2=c->args[2]!=0;break;
                case 0x294e68ab82610485ull:assert(c->arg_count==3&&held2==(c->args[2]!=0));frozen2=c->args[2]!=0;break;
                case 0x3465d18749b305ebull:assert(c->arg_count==5&&c->args[2]&&c->args[3]&&!c->args[4]);++engines;break;
                case 0xef04cb3267a60b06ull:break;
                case 0x61e3f9c208a4f29dull:{assert(c->arg_count==5&&c->args[0]==11&&c->args[2]==70);const int to=int(c->args[4])+1;
                    assert(!seats[to]&&frozen2);if(stuck)break;for(int& q:seats)if(q==11)q=0;seats[to]=11;if(drops)hold=0;
                    if(to<2&&dual&&!seats[1-to])wheel=to-1;break;}      // two sets of controls: they follow whoever is there
                case 0xab6883f352096d4dull:assert(c->args[2]==0xa120af7b);hold=0xa120af7b;break;
                case 0x46f61f889670ba90ull:{int at=0;for(int i=0;i<4;++i)if(seats[i]==11)at=i;r[0]=view[at]&&testPad.lt>90&&hold==0xa120af7b;break;}
                case 0x895ead2037acdcf1ull:r[0]=c->args[0]==0xa120af7b;break;
                case 0x6cab093019d8ab2full:r[0]=uint64_t(int64_t(wheel));break;
                case 0x6def2c9a2589560cull:r[0]=900;break;
                case 0x6241eb3f464a92e9ull:r[0]=1;break;
                case 0xd33613cfe552cf8aull:r[0]=1;break;
                case 0x18afb44582a4e077ull:r[0]=0;break;
                case 0xb68dff497791c813ull:r[0]=air;break;
                default:assert(false);
            }
            return VISE_OK;}};
        auto saved=hostApi;static vise_host_api_v1 sim;sim=*hostApi;sim.invoke_native=Sim::call;hostApi=&sim;
        const bool g3=g_gearOn;g_gearOn=true;const Entity me{11,22};constexpr unsigned glasses=0xa120af7b;
        Copilot cp{};ULONGLONG t=1000;air=true;
        auto fresh=[&](int front){dual=false;wheel=-1;held2=false;seats[0]=11;seats[1]=front;seats[2]=seats[3]=0;for(auto& v:view)v=true;view[0]=false;frozen2=aimOn=stuck=false;drops=true;hold=glasses;testPad={};cp={};};
        auto run=[&](int n,bool hov=true){for(int i=0;i<n;++i){cp.tick(me,true,false,hold,hov,t);t+=33;}};
        fresh(0);testPad.lt=255;run(9);assert(!cp.active());testPad.lt=0;run(2);             // LT still held from flying: not a request
        testPad.lt=255;run(5,false);assert(!cp.active());run(1);assert(cp.active()&&frozen2&&held2&&seats[1]==11&&!seats[0]);   // waits for the hover, then the seat beside
        run(60);assert(cp.state==Copilot::There&&hold==glasses&&engines>1&&cp.aim==~0ull&&cp.best==0);
        testPad.lt=0;run(60);assert(cp.state==Copilot::There&&frozen2);                    // letting go of LT keeps the seat
        hold=0x5595784f;run(12);assert(!cp.active()&&!frozen2&&!held2&&seats[0]==11&&!seats[1]);    // put away: back at the controls
        fresh(5);run(1);testPad.lt=255;run(20);assert(cp.full&&!cp.active()&&!frozen2&&seats[0]==11&&seats[1]==5);   // a friend there keeps his seat
        fresh(0);view[2]=view[3]=false;run(1);testPad.lt=255;run(160);assert(seats[1]==11&&cp.best==0&&frozen2);
        hold=0;run(12);assert(seats[0]==11);hold=glasses;testPad.lt=0;run(1);testPad.lt=255;run(1);assert(seats[1]==11);   // and next time goes there at once
        fresh(0);dual=true;view[2]=view[3]=false;run(1);testPad.lt=255;run(200);assert(cp.useless&&!cp.active()&&!frozen2&&seats[0]==11);   // that seat gets the controls: given up
        assert(Copilot::withoutCount==1);cp={};hold=glasses;run(1);testPad.lt=0;run(1);testPad.lt=255;run(9);assert(cp.useless&&!cp.active()&&seats[0]==11);Copilot::withoutCount=0;   // and not tried again in that model
        fresh(0);dual=true;seats[0]=0;seats[1]=11;wheel=0;run(1);testPad.lt=255;run(30);assert(cp.full&&!cp.active()&&seats[1]==11);   // flown from that seat
        fresh(0);run(1);testPad.lt=255;run(20);seats[1]=0;run(40);assert(!cp.active()&&!frozen2);          // got out
        fresh(0);run(1);testPad.lt=255;run(20);cp.stop();assert(!frozen2&&seats[0]==11&&!cp.active());        // mod switched off
        fresh(0);run(1);testPad.lt=255;run(20);seats[1]=0;seats[0]=11;run(25);assert(!cp.active()&&!frozen2);  // the game moved him itself
        fresh(0);run(1);testPad.lt=255;run(20);hold=0;seats[0]=9;run(70);assert(!cp.active()&&!frozen2&&seats[1]==11);  // someone took the controls
        testPad={};hostApi=saved;g_gearOn=g3;
        puts("PASS: binoculars from a free seat, friend in front, all seats taken, no view, getting out, always unfrozen");
    }
    {
        {   // the game's own scoped view: only for the player, only while asked for
            static uint8_t flags[5];auto* a0=gameAim::aimOrig;auto* b0=gameAim::allowOrig;auto* m0=gameAim::markOrig;const auto p0=g_playerPed.load();
            gameAim::aimOrig=(void*)+[](uintptr_t,uint8_t* o)->uint64_t{o[0]=0;o[3]=1;return 0;};gameAim::allowOrig=(void*)+[](uintptr_t,uint8_t*,uint8_t*)->uint64_t{return 0;};
            static uint8_t director[0xc40];static uint8_t first;gameAim::markOrig=(void*)+[](uintptr_t d){auto* m=reinterpret_cast<uint8_t*>(d+0xc2b);m[0]=first;m[1]=m[2]=m[3]=0;};
            g_playerPed=500;auto all=[&](uintptr_t ped){gameAim::aim(ped,flags);gameAim::mark(uintptr_t(director));return flags[0]*1000+unsigned(gameAim::allow(0,flags,flags))*100+director[0xc2c]*10+director[0xc2e];};
            first=1;gameAim::ask(true);assert(all(500)==0);                                       // hooks missing: nothing is asked
            const auto i0=gameAim::aimId,i1=gameAim::allowId;gameAim::aimId.id=gameAim::allowId.id=1;
            gameAim::ask(true);assert(all(500)==1111&&all(501)==111);first=0;assert(all(500)==1100);first=1;gameAim::ask(false);assert(all(500)==0);
            gameAim::aimId=i0;gameAim::allowId=i1;gameAim::aimOrig=a0;gameAim::allowOrig=b0;gameAim::markOrig=m0;g_playerPed=p0;
        }
        {   // under a parachute: the game fires what it knows, the mod the rest
            static unsigned hand;static int left,put;static bool shooting,eats;hand=0;left=12;put=0;shooting=false;eats=true;
            struct Sim{static vise_status_t VISE_CALL call(void*,uint64_t h,vise_native_ctx_v1* c){
                c->return_count=2;auto* r=c->returns;r[0]=r[1]=0;
                switch(h){
                    case 0x833686498630267dull:r[0]=uint64_t(int64_t(left>100?-1:2));break;
                    case 0x465fe2abc5781bb4ull:*reinterpret_cast<unsigned*>(c->args[2])=hand;r[0]=1;break;
                    case 0xab6883f352096d4dull:assert(c->arg_count==8&&c->args[3]==1);hand=unsigned(c->args[2]);++put;break;
                    case 0xa71add9a96d61ddeull:r[0]=1;break;
                    case 0xde0ae69bb7dc0ec5ull:r[0]=left;break;
                    case 0x32f80e5ecb9e97d7ull:r[0]=shooting;break;
                    case 0xdca728e5a6798c28ull:r[0]=c->args[0]==0xe685e32f;break;
                    case 0xc0bfa362bbc41735ull:case 0xc6f47cef4b193234ull:case 0x895ead2037acdcf1ull:r[0]=0;break;
                    default:assert(false);
                }
                return VISE_OK;}};
            auto saved=hostApi;static vise_host_api_v1 sim;sim=*hostApi;sim.invoke_native=Sim::call;hostApi=&sim;
            const Entity me{11,22};ULONGLONG t=5000;Glide gl{};testPad={};equip::seatUse::lifted=0;
            constexpr unsigned pistol=0x29e48687,rifle=0xe685e32f;bool ours=false;
            auto run=[&](int n,unsigned w){for(int i=0;i<n;++i){ours=gl.tick(me,true,false,w,t);t+=16;}};
            assert(Glide::open(me));left=101;assert(!Glide::open(me));left=12;
            hand=pistol;run(60,pistol);assert(!ours&&!put);
            testPad.buttons=XINPUT_GAMEPAD_RIGHT_SHOULDER;run(3,pistol);left=11;run(60,pistol);assert(!ours);   // the game fired
            testPad={};run(3,pistol);left=11;testPad.buttons=XINPUT_GAMEPAD_RIGHT_SHOULDER;shooting=true;run(3,pistol);shooting=false;run(60,pistol);assert(!ours);
            testPad={};run(3,pistol);testPad.buttons=XINPUT_GAMEPAD_RIGHT_SHOULDER;run(60,pistol);assert(ours);  // it did not
            testPad={};hand=0;run(1,rifle);assert(ours);run(60,rifle);assert(put==1&&hand==rifle&&ours);
            run(1,SpawnGuard::hands);assert(!ours);
            auto l3=[&](WORD b,unsigned w,bool wheel=false){testPad={};testPad.buttons=b;return gl.look(true,wheel,w);};
            constexpr WORD L=XINPUT_GAMEPAD_LEFT_THUMB,R=XINPUT_GAMEPAD_RIGHT_THUMB;
            assert(!l3(L,rifle)&&!l3(0,rifle)&&l3(L,rifle)&&l3(L,rifle)&&l3(0,rifle)&&!l3(L,rifle)&&!l3(0,rifle));   // held since before does not count
            assert(!l3(L|R,rifle)&&!l3(L,rifle)&&!l3(0,rifle)&&l3(L,rifle)&&!l3(L,rifle,true)&&!l3(0,rifle)&&!l3(L,pistol));
            l3(0,rifle);l3(L,rifle);assert(gl.looking&&!gl.look(false,false,rifle)&&!gl.looking);
            hand=pistol;testPad={};gl.weapon=0;run(3,pistol);assert(!ours&&gl.tick(me,true,false,pistol,t,true));     // while looking the mod fires
            gl.tick(me,false,false,rifle,t);assert(!gl.was);
            hostApi=saved;puts("PASS: parachute, game fires, mod fires, longarm, gun back in the hand");
        }
        {   // the gun goes away about a second before touching down, on a wall and on water too
            static float height,vz,vx,wall,sea,px,own;px=0;own=0;static int away;static bool down;height=80;vz=-6;vx=0;wall=1e6f;sea=-1e6f;away=0;
            struct Sim{static vise_status_t VISE_CALL call(void*,uint64_t h,vise_native_ctx_v1* c){
                c->return_count=2;auto* r=c->returns;r[0]=r[1]=0;auto v3=[&](float x,float y,float z){float f[3]={x,y,z};r[1]=0;memcpy(r,f,12);};
                static float len;
                switch(h){
                    case 0x6c660bb25792a0f9ull:v3(px,0,height);break;
                    case 0x5f709c16f2c4a451ull:v3(own,0,0);break;
                    case 0x5ce1aa79c886f927ull:assert(c->args[4]==3&&c->args[5]==11);down=fabsf(Hover::real(c->args[2])-px)<.001f;
                        len=down?-(Hover::real(c->args[3])-height):sqrtf(powf(Hover::real(c->args[2])-px,2)+powf(Hover::real(c->args[3])-height,2));r[0]=9;break;
                    case 0xaef704e212175383ull:{r[0]=2;const bool hit=down?height<=len:wall<=len;*reinterpret_cast<unsigned*>(c->args[1])=hit;
                        float q[3]={px,0,height};if(down)q[2]=0;else q[0]=px+wall;memcpy(reinterpret_cast<void*>(c->args[2]),q,12);break;}
                    case 0x5d9d3fc0230c96f5ull:assert(c->arg_count==3);*reinterpret_cast<float*>(c->args[2])=sea;r[0]=sea>-1e5f;break;
                    case 0xab6883f352096d4dull:assert(c->args[2]==SpawnGuard::hands&&c->args[3]==1);++away;break;
                    default:assert(false);
                }
                return VISE_OK;}};
            auto saved=hostApi;static vise_host_api_v1 sim;sim=*hostApi;sim.invoke_native=Sim::call;hostApi=&sim;
            const Entity me{11,22};const unsigned kinds0=Scope::kinds;ULONGLONG t=9000;Glide gl{};constexpr unsigned rifle=0xe685e32f;
            auto until=[&](float dt){int n=0;while(!gl.landing(me,rifle,t)&&n<4000){height+=vz*dt;px+=vx*dt;t+=16;++n;}return n;};
            until(.016f);assert(height>6.5f&&height<9.5f&&away==1&&Scope::kinds==kinds0);                      // 6 m/s: just over a second to the feet
            for(int i=0;i<40;++i){gl.landing(me,rifle,t);t+=16;}assert(away>1);
            const int was=away;gl.landing(me,SpawnGuard::hands,t+300);assert(away==was);                       // empty hands are left alone
            height=80;for(int i=0;i<60;++i){assert(gl.landing(me,0,t));t+=16;}for(int i=0;i<60;++i){gl.landing(me,0,t);t+=16;}assert(!gl.down);  // over the edge again
            gl={};vx=10;vz=0;height=80;wall=60;bool seen=false;
            for(int i=0;i<600&&!seen;++i){seen=gl.landing(me,0,t);px+=vx*.016f;wall-=vx*.016f;t+=16;}assert(seen&&wall>11&&wall<14);   // a wall ahead
            gl={};wall=1e6f;vx=0;sea=-1;height=80;for(int i=0;i<30;++i){assert(!gl.landing(me,0,t));t+=16;}sea=78.5f;t+=60;assert(gl.landing(me,0,t));
            gl={};sea=-1e6f;height=500;vz=-6;own=0;for(int i=0;i<30;++i){assert(!gl.landing(me,0,t));height+=vz*.016f;t+=16;}own=8;t+=60;assert(gl.landing(me,0,t));   // only the game's height
            gl={};own=0;height=500;away=0;for(int i=0;i<10;++i){gl.landing(me,rifle,t);t+=16;}gl.was=true;gl.weapon=rifle;gl.tick(me,false,false,0,t);assert(away==1&&!gl.was);   // no warning: at the touch
            hostApi=saved;puts("PASS: weapon away before landing, wall, water, flying on");
        }
        {   // tagging through binoculars: people first, vehicles by their driver, the mod's mark only if the game takes nothing
            static uint64_t hit;static int blips,removed,allowed;static bool alive,shown;hit=0;blips=removed=allowed=0;alive=true;shown=false;
            struct Sim{static vise_status_t VISE_CALL call(void*,uint64_t h,vise_native_ctx_v1* c){
                c->return_count=2;auto* r=c->returns;r[0]=r[1]=0;
                switch(h){
                    case 0x7a22d9359fd97a42ull:case 0x13d4be90acad1fdaull:break;
                    case 0xa29b3eaacaeddfdaull:allowed+=c->args[1]==0x953b1c10u;break;
                    case 0x5ce1aa79c886f927ull:assert(c->args[5]==70);r[0]=9;break;
                    case 0xaef704e212175383ull:{r[0]=2;*reinterpret_cast<unsigned*>(c->args[1])=hit!=0;float q[3]={0,50,0};memcpy(reinterpret_cast<void*>(c->args[2]),q,12);
                        auto* who=reinterpret_cast<uint64_t*>(c->args[4]);who[0]=hit;who[1]=hit+1;break;}
                    case 0xd225b15a307e896eull:r[0]=c->args[0]>=200&&c->args[0]<300;break;
                    case 0xa03313b33c26950bull:r[0]=c->args[0]>=300;break;
                    case 0x8f49ac9944bf22ddull:assert(c->args[0]==300);r[0]=230;r[1]=231;break;
                    case 0xd1f0e9882bd42914ull:r[0]=1;break;
                    case 0x18afb44582a4e077ull:r[0]=!alive;break;
                    case 0x2591839edc08b3d0ull:assert(c->arg_count==8&&c->args[3]==0xea2be367u&&c->args[7]==1);r[0]=5000+ ++blips;break;
                    case 0xb8555ab50d3c3625ull:assert(*reinterpret_cast<unsigned*>(c->args[0])>5000);++removed;break;
                    default:assert(false);
                }
                return VISE_OK;}};
            auto saved=hostApi;static vise_host_api_v1 sim;sim=*hostApi;sim.invoke_native=Sim::call;hostApi=&sim;
            const Entity me{11,22},craft{70,71};ULONGLONG t=100000;spotting::Spotter sp{};testPad={};
            auto run=[&](int n,bool look){for(int i=0;i<n;++i){sp.tick(me,look,craft,t);t+=16;}};
            auto press=[&]{testPad.buttons=XINPUT_GAMEPAD_DPAD_RIGHT;run(3,true);testPad={};run(60,true);};
            run(5,false);assert(!allowed&&!spotting::offers);
            run(5,true);assert(allowed==5&&!spotting::offers);press();assert(!blips);        // nobody there
            hit=210;run(10,true);assert(sp.people&&spotting::offers>0);press();assert(blips==1&&!removed);
            press();assert(blips==1&&removed==1);                                            // once more takes it off
            hit=300;run(60,true);assert(!sp.people);press();assert(blips==2&&spotting::marks.find({230,231}));
            hit=210;spotting::gameTakes=true;run(10,true);press();assert(blips==2);          // the game did it
            spotting::gameTakes=false;hit=0;run(60,true);assert(!sp.target.valid());
            alive=false;run(60,true);assert(removed==2&&!spotting::marks.find({230,231}));   // the dead lose it
            run(2,false);assert(!sp.on);
            static int answer;spotting::modeOrig=(void*)+[](uintptr_t,uintptr_t,uintptr_t)->int{return answer;};
            const auto p0=g_playerPed.load();g_playerPed=500;answer=-1;
            spotting::until=0;assert(spotting::mode(1,500,1)==-1);
            spotting::until=GetTickCount64()+5000;assert(spotting::mode(1,500,1)==2&&spotting::mode(1,501,1)==-1&&spotting::mode(1,500,0)==-1);answer=3;assert(spotting::mode(1,500,1)==3);
            spotting::until=0;g_playerPed=p0;hostApi=saved;
            puts("PASS: binocular tags, driver, second press, game's own, dead, aim answer");
        }
        ScopeBook b{};
        b.learn(1,7,17,1);b.learn(1,7,8,1);b.learn(1,9,32,0);b.learn(2,0,40,0);
        assert(b.count==3&&b.find(1,7)->low==8&&b.find(1,7)->high==17&&b.find(1,9)->high==32&&!b.find(1,3)&&b.find(1,0)&&!b.find(3,0));
        {   // the place of the camera survives the file; lines of older versions still count
            b.pages[0].drawn=1;b.pages[0].near_=.02f;b.pages[0].eye={.01f,-.35f,.09f};b.pages[0].ahead={0,1,0};b.pages[0].up={0,0,1};
            b.loaded=true;b.store();ScopeBook c{};c.load();assert(c.count==3&&c.pages[0].placed()&&fabsf(c.pages[0].eye.y+.35f)<1e-4f&&c.pages[0].up.z==1&&!c.pages[1].placed()&&c.pages[1].low==32);
            wchar_t p[MAX_PATH];ScopeBook::path(p);DeleteFileW(p);
        }
        puts("PASS: scopes kept per gun and fitted parts");
    }
    puts("PASS: late equip check, different weapon IDs, player, slot, null and disabled cases");
    puts("PASS: release window, missing inventory, player isolation and matching owned GUID");
    puts("Separate item interaction records passed");
    puts("Independent pistol and longarm cache tests passed");
    puts("Context controls, permission ownership and submerged timer tests passed");
    {
        auto saved=hostApi;static vise_host_api_v1 sim;sim=*hostApi;sim.invoke_native=Club::call;hostApi=&sim;
        ULONGLONG t=1000;
        Club::inside=true;assert(ClubJump::club({1,2}));                                // marked by its script
        Club::inside=false;assert(ClubJump::club({1,2}));                               // mark lost, same building
        Club::building=6;assert(!ClubJump::club({1,2}));Club::building=0;assert(!ClubJump::club({1,2}));
        assert(!Club::sends&&!Club::tasks&&!Club::clears&&!Club::pushes);               // asking changes nothing
        hostApi=saved;
        {   // reasons to refuse in the clubs: out of the way only there, only for the player, only while a press waits
            static uint8_t in[0x500],ped[0x100],input[0x40];static bool other=false;static int calls=0;static unsigned c=0;
            auto& m=*(uint16_t*)(in+0x410);auto& w=*(uint32_t*)(in+0x41c);auto& press=*(uint32_t*)(in+0x420);auto& skip=in[0x443];
            *(uintptr_t*)(in+0x450)=(uintptr_t)ped;*(uint32_t*)(ped+0x9c)=77;
            jumpMark::questions=[](uintptr_t,uintptr_t,uint32_t){return c;};
            jumpMark::game=[](uintptr_t i,uintptr_t)->uint64_t{++calls;return !other&&(*(uint16_t*)(i+0x410)&0x190)!=0x100&&(*(uint32_t*)(i+0x41c)&0x18000)
                &&(!(c&4)||(*(uint8_t*)(i+0x443)&0x10))&&!(c&~4u);};
            const auto h=g_playerHandle.load();const bool act=g_active.load();g_playerHandle=77;g_active=true;
            auto ask=[&](uint16_t v,uint32_t ww,unsigned cc){m=v;w=ww;c=cc;press=5;skip=1;calls=0;const bool y=jumpMark::decide((uintptr_t)in,(uintptr_t)input)&0xff;assert(skip==1);return y;};
            jumpMark::inClub=false;assert(!ask(0x100,0,0)&&m==0x100&&!w&&calls==1);
            jumpMark::inClub=true;
            assert(ask(0,0x10000,0)&&calls==1);assert(ask(0x100,0x10000,0)&&!m);assert(ask(0,0,0)&&calls==2);
            assert(ask(0x100,0,4));assert(ask(0x100,0,8));assert(ask(0,0,12));
            for(unsigned stop:{16u,32u,64u,128u}){assert(!ask(0x100,0,stop)&&m==0x100&&!w);assert(!ask(0,0,stop|8));}
            other=true;assert(!ask(0x100,0,0)&&m==0x100&&!w);other=false;
            m=0x100;w=0;c=0;press=0;calls=0;assert(!(jumpMark::decide((uintptr_t)in,(uintptr_t)input)&0xff)&&calls==1);     // no press
            g_active=false;assert(!ask(0x100,0,0)&&calls==1);g_active=true;g_playerHandle=78;assert(!ask(0x100,0,0)&&calls==1);
            g_playerHandle=h;g_active=act;jumpMark::inClub=false;jumpMark::questions=jumpMark::ask;
        }
        {   // the climb: areas out of the way in the clubs only, the real bytes patched and put back
            const auto h=g_playerHandle.load();const bool act=g_active.load();const auto base=g_base;g_playerHandle=77;g_active=true;
            static bool in=true;clubClimb::area=[](uint32_t,uintptr_t,uint8_t)->uint64_t{return in;};
            jumpMark::inClub=false;assert(clubClimb::areaHook(77,0,0)&0xff);
            jumpMark::inClub=true;assert(!(clubClimb::areaHook(77,0,0)&0xff)&&(clubClimb::areaHook(78,0,0)&0xff));
            g_active=false;assert(clubClimb::areaHook(77,0,0)&0xff);g_active=true;in=false;assert(!(clubClimb::areaHook(77,0,0)&0xff));
            // a stand-in decision: same first 17 bytes, asks both questions, yes only if both say no
            auto* m=(uint8_t*)VirtualAlloc(nullptr,0x5A00000,MEM_RESERVE,PAGE_EXECUTE_READWRITE);
            for(uintptr_t r:{uintptr_t(0x40DF000),uintptr_t(0x5414000),uintptr_t(0x18FA000),uintptr_t(0x2FDF000),uintptr_t(0x1C1B000),uintptr_t(0x590B000),uintptr_t(0x3A2C000),uintptr_t(0x3A2A000),uintptr_t(0x1BB5000)})assert(VirtualAlloc(m+r,0x1000,MEM_COMMIT,PAGE_EXECUTE_READWRITE));
            g_base=(uintptr_t)m;uint8_t* f=m+clubClimb::decision;memset(f,0x90,0x400);
            memcpy(f,clubClimb::head,17);const uint8_t mid[]={0xF6,0xC1,0x00,0x48,0x89,0xCE,0x31,0xDB};memcpy(f+16,mid,8);                 // test cl,0; mov rsi,rcx; xor ebx,ebx
            for(auto s:clubClimb::sites){uint8_t* p=m+s;if(s==0x18FACA0||s==0x2FDFC98){const uint8_t alone[]={0x48,0x83,0xEC,0x28,0xB9,77,0,0,0};memcpy(p-9,alone,9);const uint8_t out[]={0x48,0x83,0xC4,0x28,0xC3};memcpy(p+5,out,5);*p=0xE8;const int32_t rel=int32_t(clubClimb::areaTest-s-5);memcpy(p+1,&rel,4);continue;}const uint8_t arg[]={0xB9,77,0,0,0};memcpy(p-5,arg,5);*p=0xE8;const int32_t rel=int32_t(clubClimb::areaTest-s-5);memcpy(p+1,&rel,4);p[5]=0x00;p[6]=0xC3;}   // mov ecx,77; call; add bl,al
            const uint8_t end[]={0x84,0xDB,0x0F,0x94,0xC0,0xC5,0xF8,0x28,0x74,0x24,0x70,0x48,0x81,0xC4,0x80,0,0,0,0x5B,0x5F,0x5E,0xC3};memcpy(m+clubClimb::sites[1]+7,end,sizeof end);
            const uint8_t yes[]={0xB0,1,0xC3};memcpy(m+clubClimb::areaTest,yes,3);
            static uint8_t before[0x400];memcpy(before,f,0x400);const uintptr_t pairs[4][2]={{clubClimb::keepSite,clubClimb::keepTest},{clubClimb::surfaceSites[0],clubClimb::surfaceTest},{clubClimb::surfaceSites[1],clubClimb::surfaceTest},{clubClimb::wayKeepSite,clubClimb::keepTest}};for(auto& q:pairs){m[q[0]]=0xE8;const int32_t d=int32_t(q[1]-q[0]-5);memcpy(m+q[0]+1,&d,4);}
            static uint8_t ped[0x100];static uintptr_t intent[0x100],found[0x40];*(uintptr_t*)((char*)intent+0x450)=(uintptr_t)ped;*(uint32_t*)(ped+0x9c)=77;*(uint16_t*)((char*)intent+0x410)=1;
            auto call=(clubClimb::Decide)f;assert(!(call((uintptr_t)intent,(uintptr_t)found)&0xff));
            const int n=g_nPatches;using Plain=uint64_t(*)();auto scan=(Plain)(m+0x18FACA0-9),leap=(Plain)(m+0x2FDFC98-9);assert((scan()&0xff)&&(leap()&0xff));
            assert(clubClimb::install()&&g_nPatches==n+9&&!clubClimb::goes(clubClimb::keepSite,clubClimb::keepTest));assert(!(scan()&0xff)&&!(leap()&0xff));
            clubClimb::asked=0;clubClimb::yes=0;clubClimb::seen=0;
            assert(call((uintptr_t)intent,(uintptr_t)found)&0xff);assert(clubClimb::asked==1&&clubClimb::yes==1&&clubClimb::seen==1);
            jumpMark::inClub=false;assert(!(call((uintptr_t)intent,(uintptr_t)found)&0xff));assert((scan()&0xff)&&(leap()&0xff));
            for(;g_nPatches>n;){auto& q=g_patches[--g_nPatches];memcpy(q.at,q.orig,q.n);}
            assert(!memcmp(before,f,0x400)&&clubClimb::goes(clubClimb::keepSite,clubClimb::keepTest)&&clubClimb::goes(clubClimb::surfaceSites[0],clubClimb::surfaceTest)&&clubClimb::goes(clubClimb::surfaceSites[1],clubClimb::surfaceTest)&&clubClimb::goes(clubClimb::wayKeepSite,clubClimb::keepTest));m[clubClimb::sites[0]]=0;assert(!clubClimb::install());VirtualFree(m,0,MEM_RELEASE);
            g_base=base;g_playerHandle=h;g_active=act;
            puts("PASS: club climb areas, patched and restored");
        }
        {   // surfaces kept for the player in clubs when they are objects
            const auto h=g_playerHandle.load();const bool act=g_active.load();const auto base=g_base,pp=g_playerPed.load();g_playerHandle=77;g_active=true;
            static uint8_t ped[0x100],ent[0x100],hit[0x40];static uintptr_t scan[0x200];*(uint32_t*)(ped+0x9c)=77;*(uintptr_t*)((char*)scan+0x828)=(uintptr_t)ped;
            static bool yes=false;clubClimb::keep=[](uintptr_t,uintptr_t)->uint64_t{return yes;};static bool some=true;clubClimb::entity=[](uint32_t)->uintptr_t{return some?(uintptr_t)ent:0;};
            auto ask=[&](int kind){ent[0x30]=uint8_t(kind);return clubClimb::keepHook((uintptr_t)scan,(uintptr_t)hit)&0xff;};
            jumpMark::inClub=false;assert(!ask(4));jumpMark::inClub=true;assert(ask(4)&&!ask(3)&&!ask(2));some=false;assert(!ask(4));some=true;
            *(uint32_t*)(ped+0x9c)=78;assert(!ask(4));*(uint32_t*)(ped+0x9c)=77;yes=true;assert(ask(3));
            {using namespace clubClimb;static bool ok=false;surfaceOf=[](uintptr_t,uintptr_t,uint8_t f)->uint64_t{assert(f==1);return ok;};some=true;
            auto sf=[&](int kind){ent[0x30]=uint8_t(kind);return surfaceHook((uintptr_t)scan,(uintptr_t)hit,1)&0xff;};
            assert(sf(4)&&!sf(3)&&!sf(2)&&!sf(0));
            some=false;assert(!sf(4));some=true;jumpMark::inClub=false;assert(!sf(4));jumpMark::inClub=true;*(uint32_t*)(ped+0x9c)=78;assert(!sf(4));*(uint32_t*)(ped+0x9c)=77;
            ok=true;assert(sf(3));jumpMark::inClub=false;}
            g_base=base;g_playerPed=pp;g_playerHandle=h;g_active=act;
            puts("PASS: club climb objects kept all the way");
        }
        puts("PASS: clubs recognised, also after their script drops its mark");
    }
    {
        auto saved=hostApi;static vise_host_api_v1 sim;sim=*hostApi;sim.invoke_native=Slow::call;hostApi=&sim;
        const gear::Entity e{1,2};Pace q;ULONGLONG t=1000;
        Pace::testOn=true;Pace::testCap=.4f;
        q.tick(e,true,true,false,0,t);assert(Slow::clears==1&&q.have);
        for(int i=0;i<30;i++)q.tick(e,true,true,true,1,t+=16);
        assert(Slow::sends>20&&Slow::clears==1);                            // held: sent every tick, not only once
        q.tick(e,true,true,true,.1f,t+=16);const int s0=Slow::sends;
        for(int i=0;i<30;i++)q.tick(e,true,true,true,.1f,t+=16);
        assert(Slow::sends==s0);                                            // standing still: A is for prompts
        Slow::layout=false;t+=500;for(int i=0;i<30;i++)q.tick(e,true,true,true,1,t+=16);
        assert(Slow::sends==s0);Slow::layout=true;Slow::sent=false;         // the game sees sprint by itself
        for(int i=0;i<30;i++)q.tick(e,true,false,true,1,t+=16);
        assert(Slow::sends==s0);
        q.tick(e,false,false,false,0,t+=16);assert(Slow::sets==0&&!q.have);  // off: hands off, never slows him down
        Pace::testOn=true;q.tick(e,false,false,true,1,t+=16);assert(Slow::clears==1&&Slow::sends==s0);
        Pace::testOn=false;hostApi=saved;
        puts("PASS: mission clubs pace lifted, sprint passed on only while running");
    }
}
