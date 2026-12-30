// The gun itself, held up to the eye. On foot the scope is a real part of the gun, a few centimetres in front of the
// camera: its rim, lens and mark are drawn from that. In a seat the hands stay down, so while the sight is open the
// gun in hand is fastened to the vehicle in exactly the place it had on foot, seen from the camera, and given back to
// the hand after. ScopeBook has that place for each gun and its parts.
struct ScopeView {
    using V=PilotFire::V;
    struct Axes{V at,x,y,z;};
    static float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
    static V sum(V a,float i,V b,float j,V c,float k){return {a.x*i+b.x*j+c.x*k,a.y*i+b.y*j+c.y*k,a.z*i+b.z*j+c.z*k};}
    static V cross(V a,V b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
    static V less(V a,V b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
    static uint64_t z(float f){unsigned u;memcpy(&u,&f,4);return u;}
    static V vec(const vise_native_ctx_v1& c){return {Hover::real(c.returns[0]),Hover::real(c.returns[0],true),Hover::real(c.returns[1])};}
    static bool out(Entity e,V in,V& to){
        vise_native_ctx_v1 c{};
        if(!invoke(c,0x4f1ed7b7e7660cd7ull,2,e.a,e.b,Hover::pack(in.x,in.y),z(in.z)))return false;
        to=vec(c);return std::isfinite(to.x+to.y+to.z);
    }
    static bool axes(Entity e,Axes& a){
        constexpr float n=20;
        if(!out(e,{},a.at)||!out(e,{n,0,0},a.x)||!out(e,{0,n,0},a.y)||!out(e,{0,0,n},a.z))return false;
        for(V* v:{&a.x,&a.y,&a.z}){*v=less(*v,a.at);v->x/=n;v->y/=n;v->z/=n;if(fabsf(dot(*v,*v)-1)>.02f)return false;}
        return true;
    }
    static V inside(const Axes& a,V w){return {dot(w,a.x),dot(w,a.y),dot(w,a.z)};}
    // Pitch, roll, yaw in radians from an object's three directions: yaw after pitch after roll, as the game's order 2.
    static V angles(V x,V y,V u){return {asinf(std::clamp(y.z,-1.f,1.f)),atan2f(-x.z,u.z),atan2f(-y.x,y.y)};}
    static Axes turned(V r){
        const float sx=sinf(r.x),cx=cosf(r.x),sy=sinf(r.y),cy=cosf(r.y),sz=sinf(r.z),cz=cosf(r.z);
        return {{},{cz*cy-sz*sx*sy,sz*cy+cz*sx*sy,-cx*sy},{-sz*cx,cz*cx,sx},{cz*sy+sz*sx*cy,sz*sy-cz*sx*cy,cx*cy}};
    }
    static bool fasten(Entity a,Entity b,unsigned bone,V at,V turn){
        vise_native_ctx_v1 c{};
        return invoke(c,0x54f86920946442c7ull,0,a.a,a.b,b.a,b.b,uint64_t(bone),Hover::pack(at.x,at.y),z(at.z),Hover::pack(turn.x,turn.y),z(turn.z),0u,0u,0u,0u,2u);
    }
    static bool fastened(Entity a,Entity b){return (read(0x6b68fac1eab5c3adull,a.a,a.b,b.a,b.b)&255)!=0;}

    Entity gun{},to{};
    bool on=false,given=false,good=false;
    unsigned bone=0;V handAt,handTurn;      // how the hand holds it
    V eye,ahead,up;                         // the camera in the gun's axes
    V putAt,putTurn;                        // where it was put last
    Axes before;bool known=false;
    int ticks=0,wrong=0;
    bool begin(Entity ped,Entity obj,Entity car,V e,V f,V u){
        *this={};
        vise_native_ctx_v1 c{};Axes g,h;
        if(!obj.valid()||!car.valid()||!fastened(obj,ped)||!axes(obj,g)||!invoke(c,0x41a551cec0bd72f7ull,1,ped.a,ped.b,22798u))return false;
        bone=unsigned(c.returns[0]);
        if(int(bone)<0||!invoke(c,0xcb97e35a7d305af1ull,2,ped.a,ped.b,uint64_t(bone)))return false;
        h.at=vec(c);
        if(!invoke(c,0x8d09b8c0c54c5889ull,2,ped.a,ped.b,uint64_t(bone),0u,2u))return false;
        const V at=h.at;h=turned(vec(c));
        const V d=less(g.at,at);
        if(!(dot(d,d)<.25f))return false;       // not in that hand
        handAt=inside(h,d);handTurn=angles(inside(h,g.x),inside(h,g.y),inside(h,g.z));
        gun=obj;to=car;eye=e;ahead=f;up=u;on=true;return true;
    }
    // fixed: the camera in the vehicle's axes. The vehicle turns a little between now and the picture, so its next
    // position is taken from the last one.
    // exact: the camera is fixed to the vehicle at the last moment as well, then nothing has to be foreseen.
    bool place(Entity ped,V fixed,V f,bool exact=false){
        if(!on)return false;
        Axes c;
        if(!(read(0xd1f0e9882bd42914ull,gun.a,gun.b)&255)||!axes(to,c)){on=false;return false;}
        if(given){
            // Is it where it was put?
            Axes g;const Axes want=turned(putTurn);
            bool right=fastened(gun,to)&&axes(gun,g);
            if(right){
                const V d=less(inside(c,less(g.at,c.at)),putAt);
                right=dot(d,d)<.0025f&&dot(inside(c,g.y),want.y)>.99f&&dot(inside(c,g.x),want.x)>.99f;
            }
            if(++ticks>3){if(right)good=true;else ++wrong;}
            if(right&&wrong)--wrong;
            if(wrong>40){good=false;return false;}
        }
        Axes next=c;
        if(!exact&&known&&dot(before.x,c.x)>.9f&&dot(before.y,c.y)>.9f){
            auto go=[&](V v){return sum(c.x,dot(before.x,v),c.y,dot(before.y,v),c.z,dot(before.z,v));};
            next.x=go(c.x);next.y=go(c.y);next.z=go(c.z);
        }
        before=c;known=true;
        const float flat=std::max(1e-4f,sqrtf(f.x*f.x+f.y*f.y));
        const V r{f.y/flat,-f.x/flat,0},u=cross(r,f),side=cross(ahead,up);
        const V x=inside(next,sum(r,side.x,f,ahead.x,u,up.x)),y=inside(next,sum(r,side.y,f,ahead.y,u,up.y)),w=inside(next,sum(r,side.z,f,ahead.z,u,up.z));
        const V back=sum(x,eye.x,y,eye.y,w,eye.z);
        putAt=less(fixed,back);putTurn=angles(x,y,w);
        given=fasten(gun,to,0,putAt,putTurn)||given;
        return true;
    }
    void end(Entity ped){
        if(given&&ped.valid()&&(read(0xd1f0e9882bd42914ull,gun.a,gun.b)&255)&&fastened(gun,to))fasten(gun,ped,bone,handAt,handTurn);
        *this={};
    }
};
