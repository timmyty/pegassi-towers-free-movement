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
    else if(h==0x895ead2037acdcf1ull)c->returns[0]=currentWeapon==13;
    else if(h==0xf863094301664992ull)disabled.insert(unsigned(c->args[1]));
    else if(h==enable){
        assert(c->arg_count==3&&c->args[0]==0&&c->args[2]==1);
        ids.insert(unsigned(c->args[1]));
    }else if(h==pressed){
        assert(c->arg_count==2);c->returns[0]=(aimingRequest&&c->args[1]==0xf84fa74fu)||(attack&&c->args[1]==0x07ce1e61u);
    }else{
        assert(c->args[0]==11&&c->args[1]==22);
        if(h==0x0742f4121381b7f0ull)c->returns[0]=0;
        else if(h==seat)c->returns[0]=riding;
        else if(h==anyVehicle){assert(c->arg_count==5&&c->args[4]==1);c->returns[0]=riding;}
        else if(h==0xed6a4b3d621cd89cull)c->returns[0]=wet;
        else if(h==dive)c->returns[0]=wet;
        else if(h==launched)c->return_count=2;
        else if(h==0x390A1492955C235Dull||h==0x442FF77C7FBBDA3Bull||h==0x0742F4121381B7F0ull||h==0xB5664A396CABC709ull)c->returns[0]=0;
        else if(h==highlight)assert(c->arg_count==3&&c->args[2]==0x865daadfu);
        else {assert(h==selected);c->returns[0]=currentWeapon;}
    }
    return VISE_OK;
}
}
int main(){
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
    assert(ids.size()==12&&ids.count(0x1d71d7aa)&&ids.count(0x27ad4433)&&!ids.count(0x07ce1e61u));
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
    puts("PASS: late equip check, different weapon IDs, player, slot, null and disabled cases");
    puts("PASS: release window, missing inventory, player isolation and matching owned GUID");
    puts("Separate item interaction records passed");
    puts("Independent pistol and longarm cache tests passed");
    puts("Context controls, permission ownership and submerged timer tests passed");
}
