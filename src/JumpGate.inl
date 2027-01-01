// Whether the player is free to jump at all, read from the same places the game reads it (5293F0).
// Bit per answer "no". 1, 2: busy with something else. 4: a mission's no-jump flag. 8: no footing.
namespace jumpGate {
unsigned gates(){
#ifdef SJM_TEST_PAD
    return 0;
#else
    if(!g_ready.load())return 0xff;
    static constexpr uint8_t code[]={0x41,0x56,0x56,0x57,0x53,0x48,0x83,0xec,0x38,0x8b,0xb9,0x9c,0,0,0};
    static const bool known=!memcmp((void*)(g_base+0x5293f0),code,sizeof code);
    const unsigned h=g_playerHandle.load();
    if(!known||!h)return 0xff;
    unsigned g=0;
    if(const uintptr_t a=player_comp(0x25))if(*(volatile uint8_t*)(a+0xe40)&4)g|=1;
    if(const uintptr_t b=player_comp(0x46))if(*(volatile uintptr_t*)(b+0x650)&&((uintptr_t(*)(uintptr_t))(g_base+0x52f0240))(*(volatile uintptr_t*)(b+0x650)))g|=2;
    if(const uintptr_t f=((uintptr_t(*)(unsigned))(g_base+0x4ef6280))(h))if((*(volatile uint8_t*)(f+0x7c)|*(volatile uint8_t*)(f+0x108))&1)g|=4;
    const uintptr_t table=*(volatile uintptr_t*)(g_base+0x7c331c8);
    if(!table||!(*(volatile uint8_t*)(table+(h&0x1ffff))&2))g|=8;
    return g;
#endif
}
}
