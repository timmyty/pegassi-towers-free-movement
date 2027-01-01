#include "../src/SprintJumpMantle.cpp"
#include <cassert>
static float X[9],Y[9],W[9],H[9];static int nr;static float tx,ty,ts;
int main(){
 vise_draw_api_v1 d{};d.size=sizeof d;d.viewport_width=2560;d.viewport_height=1440;
 d.draw_rect=[](void*,float x,float y,float w,float h,float,float,float,float,float){X[nr]=x;Y[nr]=y;W[nr]=w;H[nr++]=h;};
 d.measure_text_px=[](void*,vise_str_view_t t,float s,int32_t,float*w,float*h){*w=t.len*s*.5f;*h=s;};
 d.draw_text_px=[](void*,float x,float y,vise_str_view_t,float s,int32_t,float,float,float,float,int32_t a){assert(a==VISE_TEXT_ALIGN_LEFT);tx=x;ty=y;ts=s;};
 notify("SprintJumpMantle: ON");render(nullptr,&d);assert(nr==2);
 auto n=[](float a,float b){return fabsf(a-b)<.05f;};
 assert(n(X[0],.015f*2560)&&n(W[0],.30f*2560)&&n(H[0],.040f*1440)&&n(Y[0]+H[0],.79f*1440)&&Y[0]+H[0]<(.90f-.064f)*1440);
 assert(n(tx,.026f*2560)&&n(ty,Y[0]+.009f*1440)&&n(ts,.019f*1440));
 expiry=0;nr=0;render(nullptr,&d);assert(!nr);puts("PASS box at bottom left, matching size");
 // Its own drawing and timing, also with a ViceHook.dll in the process.
 LoadLibraryA("ViceHook.dll");nr=0;const auto t0=GetTickCount64();notify("hello");
 assert(expiry>=t0+2000&&expiry<=GetTickCount64()+2000);render(nullptr,&d);assert(nr==2);
 puts("PASS drawn by the mod itself for 2 seconds, ViceHook unused");
 {   // the club note: once a visit, with the key that is set, never while the mod is off
  char t[96];auto is=[&](int key,const char* w){ClubNotice::text(key,t,sizeof t);return strstr(t,w)!=nullptr;};
  assert(is(VK_F9,"Ctrl + F9 turns SprintJumpMantle off")&&is(0x30,"Ctrl + 0 turns")&&is('K',"Ctrl + K ")&&is(VK_NUMPAD5,"Ctrl + Num 5 ")&&strlen(t)<80);
  ClubNotice q;ULONGLONG n=100000;int told=0;
  auto stay=[&](bool in,bool on,int ms){for(int i=0;i<ms;i+=16){message[0]=0;q.tick(in,on,n+=16);told+=message[0]!=0;}};
  stay(true,true,1000);assert(!told);stay(true,true,60000);assert(told==1);
  stay(false,true,5000);stay(true,true,60000);assert(told==1);                       // out for a moment
  stay(false,true,25000);stay(true,true,5000);assert(told==2);                       // a new visit
  n+=60000;stay(true,true,5000);assert(told==3);                                     // the game slept in between
  stay(false,true,25000);stay(true,false,5000);stay(true,true,5000);assert(told==3); // off when he came in
  stay(false,true,25000);const int key=g_toggleKey;g_toggleKey=0;stay(true,true,5000);assert(told==3);g_toggleKey=key;
  const auto a=GetTickCount64();notify("x",7000);assert(expiry>=a+7000);notify("x");assert(expiry<a+3000);
  g_notifyOn=false;stay(false,true,25000);stay(true,true,5000);assert(told==3);g_notifyOn=true;
  puts("PASS club note once a visit, right key, silent when off");
 }
}
