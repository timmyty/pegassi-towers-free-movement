// What the game's own aiming looks like, seen while aiming on foot: the zoom of each gun with the parts fitted to
// it. Kept in SprintJumpMantle-scopes.txt and used for the sight in a seat.
#ifdef SJM_TEST_PAD
unsigned testParts=0;
#endif
constexpr char partsCode[]="\x89\xc8\x25\x00\x00\x3e\x00\x3d\x00\x00\x08\x00\x75\x23\x81\xe1";
struct ScopeBook {
    // eye, ahead, up: the camera in the gun's own axes while looking through the scope. drawn: the gun is really there.
    struct Page{unsigned gun=0,parts=0;float low=0,high=0;int first=0;PilotFire::V eye{},ahead{},up{};float near_=0;int drawn=-1;
        bool placed()const{return drawn==1&&near_>0;}};
    Page pages[64]{};unsigned count=0,lines=0;bool loaded=false,dirty=false;
    unsigned gun=0,parts=0;float fov=0;ULONGLONG since=0,look=0,save=0;
    static bool copy(uintptr_t from,void* to,size_t n){
        SIZE_T got=0;return from>0x10000&&ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<const void*>(from),to,n,&got)&&got==n;
    }
    // The gun's fitted parts by name, order does not matter. 4EAA5C0 finds the gun's part list.
    static unsigned fitted(Entity obj,unsigned* list,unsigned& n){
        n=0;
#ifdef SJM_TEST_PAD
        return testParts;
#endif
        static const bool known=signature(0x4eaa5c0,partsCode,sizeof partsCode-1);
        if(!known||!obj.valid())return 0;
        const auto ptr=reinterpret_cast<uintptr_t(*)(const Entity*)>(g_base+RVA_ENTITY_TO_PTR)(&obj);
        unsigned handle=0,total=0;uintptr_t holder=0;
        if(!copy(ptr+0x9c,&handle,4))return 0;
        const auto owner=reinterpret_cast<uintptr_t(*)(unsigned)>(g_base+0x4eaa5c0)(handle);
        if(!copy(owner+0x1f08,&holder,8)||!copy(holder+0x44,&total,4)||total>40)return 0;
        unsigned sum=0;
        for(unsigned i=0;i<total;++i){
            uintptr_t part=0;unsigned key=0;
            if(!copy(holder+0x48+i*8,&part,8)||!copy(part+0x20,&key,4))continue;
            list[n++]=key;sum+=key*2654435761u^key>>7;
        }
        return sum;
    }
    static Entity inHand(Entity e,unsigned w){
        alignas(16) uint64_t held[2]{};vise_native_ctx_v1 c{};
        if(!invoke(c,0x465fe2abc5781bb4ull,1,e.a,e.b,uintptr_t(held),0u,0u)||unsigned(held[0])!=w||
           !invoke(c,0x650f4a03c4c6f56cull,2,e.a,e.b,0u))return {};
        const Entity obj{c.returns[0],c.returns[1]};
        return same(obj,e)?Entity{}:obj;
    }
    Page* find(unsigned g,unsigned p){
        Page* any=nullptr;
        for(unsigned i=0;i<count;++i)if(pages[i].gun==g){if(pages[i].parts==p)return &pages[i];any=&pages[i];}
        return p?nullptr:any;
    }
    static void path(wchar_t* p){swprintf(p,MAX_PATH,L"%lsSprintJumpMantle-scopes.txt",g_dir);}
    void load(){
        loaded=true;wchar_t p[MAX_PATH];path(p);
        if(FILE* f=_wfopen(p,L"r")){
            char s[400];
            while(count<64&&fgets(s,sizeof s,f)){
                Page x;
                const int got=sscanf(s,"%x %x %f %f %d %d %f %f %f %f %f %f %f %f %f %f",&x.gun,&x.parts,&x.low,&x.high,&x.first,&x.drawn,&x.near_,
                    &x.eye.x,&x.eye.y,&x.eye.z,&x.ahead.x,&x.ahead.y,&x.ahead.z,&x.up.x,&x.up.y,&x.up.z);
                if(got!=16){x.drawn=-1;x.near_=0;}
                // Up to 2.1.18 the view on the way to the eye could be taken for the widest zoom of a scope.
                if(x.first&&x.gun!=0xa120af7b&&x.low>1&&x.high>x.low*2.4f)x.high=x.low*2.118f;
                if(got>=5&&x.gun&&x.low>1&&x.high<120&&x.low<=x.high)pages[count++]=x;
            }
            fclose(f);
        }
    }
    void store(){
        dirty=false;wchar_t p[MAX_PATH];path(p);
        if(FILE* f=_wfopen(p,L"w")){
            for(unsigned i=0;i<count;++i){
                const Page& x=pages[i];
                fprintf(f,"%08X %08X %.2f %.2f %d",x.gun,x.parts,x.low,x.high,x.first);
                if(x.drawn>=0&&x.near_>0)fprintf(f," %d %.4f %.5f %.5f %.5f %.6f %.6f %.6f %.6f %.6f %.6f",x.drawn,x.near_,
                    x.eye.x,x.eye.y,x.eye.z,x.ahead.x,x.ahead.y,x.ahead.z,x.up.x,x.up.y,x.up.z);
                fputc('\n',f);
            }
            fclose(f);
        }
    }
    void learn(unsigned g,unsigned p,float v,int first){
        Page* x=nullptr;
        for(unsigned i=0;i<count;++i)if(pages[i].gun==g&&pages[i].parts==p)x=&pages[i];
        if(!x){if(count==64)return;x=&pages[count++];*x={g,p,v,v,first};dirty=true;return;}
        if(first>x->first){x->low=x->high=v;dirty=true;}   // so far only seen over the shoulder
        if(v<x->low-.05f){x->low=v;dirty=true;}
        if(v>x->high+.05f){x->high=v;dirty=true;}
        if(first>x->first){x->first=first;dirty=true;}
    }
    // The published picture's own camera, read together with the gun as it was drawn in that picture.
    static bool camera(PilotFire::V& at,PilotFire::V& ahead,PilotFire::V& up){
#ifdef SJM_TEST_PAD
        return false;
#endif
        static const bool known=signature(0x520bd90,"\xc5\xf9\x6f\x15\xd8\x11\xe2\x04\xc5\xfc\x10\x05\xb0\x11\xe2\x04",16);
        float m[12];vise_native_ctx_v1 c{};
        // The position kept beside the directions is not the world's, so that one is asked for.
        if(!known||!copy(g_base+0xa02cf40,m,sizeof m)||!invoke(c,0x13d4be90acad1fdaull,2))return false;
        ahead={m[4],m[5],m[6]};up={m[8],m[9],m[10]};at=ScopeView::vec(c);
        return fabsf(ScopeView::dot(ahead,ahead)-1)<.01f&&fabsf(ScopeView::dot(up,up)-1)<.01f;
    }
    PilotFire::V sum[3]{},first_{};int samples=0;float spread=0;
    // Averaged over a second of steady looking, so breathing does not matter.
    void sample(Entity obj,unsigned g,unsigned p){
        using V=PilotFire::V;V at,f,u;ScopeView::Axes a;
        if(!obj.valid()||!camera(at,f,u)||!ScopeView::axes(obj,a))return;
        const V got[3]={ScopeView::inside(a,ScopeView::less(at,a.at)),ScopeView::inside(a,f),ScopeView::inside(a,u)};
        if(!samples){first_=got[0];spread=0;for(V& v:sum)v={};}
        const V d=ScopeView::less(got[0],first_);spread=std::max(spread,sqrtf(ScopeView::dot(d,d)));
        for(int i=0;i<3;++i){sum[i].x+=got[i].x;sum[i].y+=got[i].y;sum[i].z+=got[i].z;}
        if(++samples!=8)return;
        Page* x=nullptr;
        for(unsigned i=0;i<count;++i)if(pages[i].gun==g&&pages[i].parts==p)x=&pages[i];
        if(!x)return;
        auto mean=[&](V v){return V{v.x/8,v.y/8,v.z/8};};
        auto unit=[](V v){const float n=std::max(1e-3f,sqrtf(ScopeView::dot(v,v)));return V{v.x/n,v.y/n,v.z/n};};
        const V e=mean(sum[0]),h=unit(sum[1]),r=unit(ScopeView::cross(h,unit(sum[2]))),w=ScopeView::cross(r,h);
        vise_native_ctx_v1 c{};
        const float clip=invoke(c,0x5c1aa3df0cd60c71ull,1)?Hover::real(c.returns[0]):0;
        const int seen=(read(0x805bfb3500369134ull,obj.a,obj.b)&255)!=0;
        const bool fresh=x->drawn<0;
        if(spread<.02f&&sqrtf(ScopeView::dot(e,e))<.8f){
            const float most=std::max({fabsf(h.x),fabsf(h.y),fabsf(h.z)});
            if(most>.9995f){
            learn(g,p,fov,1);
            x->eye=e;x->ahead=h;x->up=w;x->near_=clip>.001f&&clip<1?clip:.05f;x->drawn=seen;dirty=true;
            }
        }
        if(lines<40||fresh){
            ++lines;char s[420];int n=snprintf(s,sizeof s,"scope %08X %08X: eye %.4f %.4f %.4f, ahead %.4f %.4f %.4f, up %.4f %.4f %.4f in the gun's axes, moved %.4f m, near clip %.4f, gun drawn=%d; ",
                g,p,e.x,e.y,e.z,h.x,h.y,h.z,w.x,w.y,w.z,spread,clip,seen);
            gameAim::state(s+n,sizeof s-n);equip::seatUse::write(s);
        }
    }
    void tick(Entity e,bool onFoot,ULONGLONG now){
        if(!loaded)load();
        if(dirty&&now>=save){save=now+3000;store();}
        if(!onFoot||PilotFire::pad().lt<=90){since=0;return;}
        if(now<look)return;
        look=now+100;
        const unsigned w=read(selected,e.a,e.b);
        const bool glasses=w&&Hover::tool(w)==1;      // their view need not be the aiming one
        if(!glasses&&!(read(0x46f61f889670ba90ull)&255)){since=0;return;}
        if(!w||w==SpawnGuard::hands||(!Hover::twoHanded(w)&&Hover::tool(w)!=1)){since=0;return;}
        vise_native_ctx_v1 c{};
        if(!invoke(c,0xe1af7095fb508868ull,1))return;
        const float v=Hover::real(c.returns[0]);
        if(!(v>1&&v<120)){since=0;return;}
        // Only a view that has settled counts, not the way there.
        if(w!=gun||fabsf(v-fov)>.15f||!since){gun=w;fov=v;since=now;samples=0;return;}
        if(now-since>460&&samples<8&&(glasses||(read(0xb4913ded09cecb3aull)&255))){
            const Entity held=inHand(e,w);unsigned l[40],k=0;sample(held,w,fitted(held,l,k));return;
        }
        if(now-since<350||now-since>460)return;
        const Entity obj=inHand(e,w);unsigned list[40],n=0;
        const unsigned p=fitted(obj,list,n);
        const int first=(read(0xb4913ded09cecb3aull)&255)!=0;
        // The gun may still be on its way to the eye. A zoom seen then is not the scope's, so sample() takes it.
        const Page* had=find(w,p);
        if(!first){if(!had||!had->first)learn(w,p,v,0);}else if(!had)learn(w,p,v,1);
        if(lines<40){
            ++lines;char s[560];int at=snprintf(s,sizeof s,"seen: %08X zoom view %.1f, first person=%d",w,v,first);
            vise_native_ctx_v1 a{},b{};
            if(obj.valid()&&invoke(a,0x13d4be90acad1fdaull,2)&&invoke(b,0x6c660bb25792a0f9ull,2,obj.a,obj.b,0u)){
                const float x=Hover::real(a.returns[0])-Hover::real(b.returns[0]),y=Hover::real(a.returns[0],true)-Hover::real(b.returns[0],true),z=Hover::real(a.returns[1])-Hover::real(b.returns[1]);
                at+=snprintf(s+at,sizeof s-at,", eye %.2f m from the gun",sqrtf(x*x+y*y+z*z));
            }
            at+=snprintf(s+at,sizeof s-at,"; ");gameAim::state(s+at,sizeof s-at);at=int(strlen(s));
            at+=snprintf(s+at,sizeof s-at,", parts");
            for(unsigned i=0;i<n&&at<int(sizeof s)-10;++i)at+=snprintf(s+at,sizeof s-at," %08X",list[i]);
            equip::seatUse::write(s);
        }
    }
} scopeBook;
