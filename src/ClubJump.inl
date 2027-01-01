// Where the clubs are. Their script marks the player with flag 507 while he is inside.
struct ClubJump {
    static constexpr unsigned jump=0xd9d0e1c0u;
    static bool yes(vise_native_ctx_v1& c){return (c.returns[0]&0xff)!=0;}
    static bool ask(uint64_t hash,gear::Entity e){vise_native_ctx_v1 c{};return invoke(c,hash,1,e.a,e.b)&&yes(c);}
    // The script drops its mark when he climbs onto something high in there, and does not set it again. The interior it
    // was last seen in counts as the club from then on.
    static inline unsigned place=0;
    static unsigned interior(gear::Entity e){vise_native_ctx_v1 c{};return invoke(c,0xa89b909e4be89767ull,1,e.a,e.b)?unsigned(c.returns[0]):0u;}
    static bool club(gear::Entity e){
        vise_native_ctx_v1 c{};const unsigned in=interior(e);
        if(invoke(c,0x376d4aec811acee7ull,1,e.a,e.b,507u)&&yes(c)){if(in)place=in;return true;}
        return in&&in==place;
    }
};
