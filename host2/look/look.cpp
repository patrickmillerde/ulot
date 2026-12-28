// Stile für das fertige Video: rechnet linear in Licht, nicht in Pixelwerten. ./look <stil> <ein.mp4> <aus.mp4>   oder   FRAMES=30,100 ./look <stil> <ein> <aus.png>
#include <dispatch/dispatch.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
constexpr int W=1920,H=1080,Q=4,w4=W/Q,h4=H/Q;
struct C{float r,g,b;};
static C operator*(C a,float s){return{a.r*s,a.g*s,a.b*s};}static C operator*(C a,C b){return{a.r*b.r,a.g*b.g,a.b*b.b};}static C operator+(C a,C b){return{a.r+b.r,a.g+b.g,a.b+b.b};}
static float lu(C c){return .2126f*c.r+.7152f*c.g+.0722f*c.b;}
static C mix(C a,C b,float t){return a*(1-t)+b*t;}static float mixf(float a,float b,float t){return a+(b-a)*t;}
static float ss(float a,float b,float x){x=std::clamp((x-a)/(b-a),0.f,1.f);return x*x*(3-2*x);}
template<class F>static void rows(int n,F f){dispatch_apply(n,DISPATCH_APPLY_AUTO,^(size_t y){f((int)y);});}
// Blitzfotos im Test (Bild von/bis)
static bool blitz(int n){static const int b[][2]={{155,161},{177,182},{190,196},{212,217},{225,230},{247,252},{281,287}};for(auto&k:b)if(n>=k[0]&&n<=k[1])return true;return false;}
using Img=std::vector<C>;
static void blur(Img&a,int w,int h,float sig){Img t(a.size());int R=std::max(1,(int)(sig*2.5f));std::vector<float> k(R+1);float s=0;for(int i=0;i<=R;i++){k[i]=expf(-.5f*i*i/(sig*sig));s+=i?2*k[i]:k[i];}for(auto&x:k)x/=s;
  rows(h,[&](int y){for(int x=0;x<w;x++){C c=a[y*w+x]*k[0];for(int i=1;i<=R;i++)c=c+(a[y*w+std::max(0,x-i)]+a[y*w+std::min(w-1,x+i)])*k[i];t[y*w+x]=c;}});
  rows(h,[&](int y){for(int x=0;x<w;x++){C c=t[y*w+x]*k[0];for(int i=1;i<=R;i++)c=c+(t[std::max(0,y-i)*w+x]+t[std::min(h-1,y+i)*w+x])*k[i];a[y*w+x]=c;}});}
static C bil(const Img&a,int w,int h,float x,float y){x=std::clamp(x,0.f,w-1.001f);y=std::clamp(y,0.f,h-1.001f);int i=x,j=y;x-=i;y-=j;const C*p=&a[j*w+i];return mix(mix(p[0],p[1],x),mix(p[w],p[w+1],x),y);}
static uint32_t hs(uint32_t x){x^=x>>16;x*=0x7feb352d;x^=x>>15;x*=0x846ca68b;return x^x>>16;}
static float u01(uint32_t x){return hs(x)*(1/4294967296.f);}
// Korn: weiches Rauschen, pro Bild neu verschoben
constexpr int NG=2048;static std::vector<float> grain(float sig,uint32_t seed){std::vector<float> g(NG*NG),t(NG*NG);rows(NG,[&](int y){for(int x=0;x<NG;x++){uint32_t k=y*NG+x+seed*77777777u;g[y*NG+x]=sqrtf(-2*logf(u01(k*2+1)+1e-7f))*cosf(6.2831853f*u01(k*2+99991));}});int R=ceilf(sig*2.5f);std::vector<float> k(2*R+1);float s=0;for(int i=-R;i<=R;i++){k[i+R]=expf(-.5f*i*i/(sig*sig));s+=k[i+R]*k[i+R];}for(auto&v:k)v/=sqrtf(s);
  rows(NG,[&](int y){for(int x=0;x<NG;x++){float c=0;for(int i=-R;i<=R;i++)c+=g[y*NG+((x+i)&(NG-1))]*k[i+R];t[y*NG+x]=c;}});rows(NG,[&](int y){for(int x=0;x<NG;x++){float c=0;for(int i=-R;i<=R;i++)c+=t[((y+i)&(NG-1))*NG+x]*k[i+R];g[y*NG+x]=c;}});return g;}
// Filmkurve in Belichtungsstufen: Schwarz läuft zu, Licht rollt weich ab
static float film(float x,float toe,float white){x=std::max(0.f,x);float y=x*x/(x+toe);return y*(1+y/(white*white))/(1+y);}
int main(int c,char**v){std::string st=v[1],in=v[2],out=v[3];std::vector<int> fr;if(const char*e=getenv("FRAMES")){std::string s=e;for(size_t p=0;p<s.size();){size_t q=s.find(',',p);if(q==s.npos)q=s.size();fr.push_back(atoi(s.substr(p,q-p).c_str()));p=q+1;}}
  std::string sel;for(int f:fr)sel+=(sel.empty()?"":"+")+("eq(n\\,"+std::to_string(f)+")");std::string cmd="ffmpeg -v error -i '"+in+"' "+(fr.empty()?"":"-vf \"select='"+sel+"'\" -fps_mode vfr ")+"-f rawvideo -pix_fmt rgb48le -";FILE*fi=popen(cmd.c_str(),"r");
  std::string enc="ffmpeg -v error -y -f rawvideo -pix_fmt rgb48le -s 1920x1080 -r 25 -i - ";if(fr.empty())enc+="-i '"+in+"' -map 0:v -map 1:a -c:a copy -c:v libx264 -preset medium -crf 17 -vf scale=out_color_matrix=bt709:out_range=tv,format=yuv420p -colorspace bt709 -color_primaries bt709 -color_trc bt709 -movflags +faststart '"+out+"'";else enc+="-vf scale=640:-1,tile=3x"+std::to_string(((int)fr.size()+2)/3)+" -frames:v 1 '"+out+"'";FILE*fo=popen(enc.c_str(),"w");
  std::vector<float> dec(65536);for(int i=0;i<65536;i++)dec[i]=powf(i/65535.f,2.2f);auto g1=grain(st=="silber"?.95f:st=="camcorder"?1.1f:.75f,1),g2=grain(st=="silber"?2.1f:1.5f,2);std::vector<uint16_t> px((size_t)W*H*3);Img a(W*H),o(W*H),s(w4*h4),b;
  for(int n=0;fread(px.data(),2,px.size(),fi)==px.size();n++){int f=fr.empty()?n:fr[n];bool B=blitz(f);uint32_t R=hs(f*31+7);
    float jx=(u01(R+1)-.5f),jy=(u01(R+2)-.5f);
    rows(H,[&](int y){for(int x=0;x<W;x++){auto*p=&px[((size_t)y*W+x)*3];a[y*W+x]={dec[p[0]],dec[p[1]],dec[p[2]]};}});
    double ms=0;for(auto&k:a)ms+=lu(k);float zu=std::min(1.f,powf(.075f/std::max(.01f,(float)(ms/a.size())),.55f));
    auto small=[&](const Img&q,Img&z){rows(h4,[&](int y){for(int x=0;x<w4;x++){C k{0,0,0};for(int j=0;j<Q;j++)for(int i=0;i<Q;i++)k=k+q[(y*Q+j)*W+x*Q+i];z[y*w4+x]=k*(1.f/(Q*Q));}});};
    small(a,s);b=s;blur(b,w4,h4,9);Img big=s;blur(big,w4,h4,34);
    // Lichtkegel: Abfall zu den Rändern, beim Blitz steiler (Blitz sitzt an der Kamera)
    rows(H,[&](int y){for(int x=0;x<W;x++){float X=(x-W*.5f)/(H*.5f),Y=(y-H*.5f)/(H*.5f);C k=a[y*W+x];C bl=bil(b,w4,h4,(x+.5f)/Q-.5f,(y+.5f)/Q-.5f),bg=bil(big,w4,h4,(x+.5f)/Q-.5f,(y+.5f)/Q-.5f);
        float r2=X*X*.55f+Y*Y;float pool=B?1/((1+1.15f*r2)*(1+1.15f*r2)):1/((1+.42f*r2)*(1+.42f*r2));pool*=zu;
        float mx=std::max({k.r,k.g,k.b}),mn=std::min({k.r,k.g,k.b}),sat=mx>1e-4f?(mx-mn)/mx:0;float phone=ss(.30f,.55f,(k.b-k.r)/(k.b+1e-4f))*ss(.05f,.16f,k.b),red=ss(.62f,.86f,sat)*ss(.03f,.12f,k.r)*(k.r>k.b*1.9f&&k.g<k.r*.42f);
        float L=lu(k);C q{0,0,0};float N1=g1[((y+(R>>11))&(NG-1))*NG+((x+(R&2047))&(NG-1))],N2=g2[((y+(R>>7))&(NG-1))*NG+((x+(R>>19))&(NG-1))];
        if(st=="nacht"){ // Mondlicht: fast schwarz, kalt, nur das Handy leuchtet von selbst
          float e=(B?.60f:.68f)*pool;C m=mix({L,L,L},k,.38f)*C{.60f,.83f,1.22f};m=mix(m,k*C{.9f,1.05f,1.25f}*1.5f,phone);m=mix(m,k*C{.85f,.55f,.6f},red*.7f);q=m*e+bl*C{.10f,.16f,.30f}*(.05f*e);float l=lu(q),t=film(l*1.35f,.060f,1.6f);q=q*(t/(l+1e-5f));q=q+C{.0002f,.0004f,.0009f};float g=.12f*sqrtf(t+.0012f);q=q+C{1,1,1.15f}*(N1*g*.22f);}
        else if(st=="laterne"){ // Natriumlampe vor dem Fenster: einfarbiges Licht, alle anderen Farben sterben. Nur der Blitz ist kalt.
          if(B){float e=.60f*pool;C m=mix({L,L,L},k,.55f)*C{.80f,1.0f,1.10f}*e;float l=lu(m),t=film(l*1.6f,.075f,1.5f);q=m*(t/(l+1e-5f))+C{.0009f,.0005f,.0003f};q=q+C{1,1,1}*(N1*.026f*sqrtf(t+.001f));}
          else{float e=.74f*pool;float l=(k.r*.50f+k.g*.45f+k.b*.05f)*e;l+=lu(bl)*.045f*e;float t=film(l*1.5f,.075f,1.5f);q=C{t*1.75f,t*.50f,t*.030f};q=q+C{.9f,.75f,.30f}*(ss(.26f,.85f,t)*.22f);q=mix(q,C{.07f,.10f,.26f}*(L*2.6f*e),phone);q=q+C{.0012f,.0004f,.0002f};q=q+C{1.4f,.50f,.06f}*(N1*.028f*sqrtf(t+.001f));}}
        else if(st=="silber"){ // 16-mm-Schwarzweiß, gepusht: hart, grob, tief
          float e=(B?1.05f:.80f)*pool;float l=(k.r*.62f+k.g*.34f+k.b*.04f)*e+lu(bg)*.02f*e;l*=exp2f(.36f*N1*.62f+.36f*N2*.5f);float t=film(l*2.1f,.13f,1.15f);t=mixf(t,ss(0,1,t),.45f);q=C{t*1.01f,t,t*.97f}+C{.0004f,.0004f,.0005f};}
        else if(st=="kalt"){ // Silberbleiche: entsättigt, metallisch, grünschwarze Schatten
          float e=(B?.62f:.72f)*pool;C m=mix({L,L,L},k,.42f)*e;m=mix(m,k*e*1.1f,red*.8f);float l=lu(m),t=film(l*1.9f,.105f,1.4f);m=m*(t/(l+1e-5f));float sh=1-ss(0,.16f,t);q=mix(m*C{.93f,1.02f,1.03f},m*C{.66f,1.06f,.92f},sh)+C{.0002f,.0006f,.0005f};q=q+C{1,1,1}*(N1*.030f*sqrtf(t+.001f));}
        else if(st=="rotlicht"){ // Dunkelkammer: nur rotes Licht, Schwarz bleibt schwarz
          float e=(B?.60f:.78f)*pool;float l=(k.r*.42f+k.g*.46f+k.b*.12f)*e;C hb=bl;l+=lu(hb)*.05f*e;float t=film(l*1.7f,.085f,1.4f);q=C{t*1.75f,t*.085f+ss(.35f,1.f,t)*.20f,t*.060f+ss(.35f,1.f,t)*.13f};q=q+C{.05f,.003f,.002f}*lu(bg)*e+C{.0010f,.0001f,.0002f};q=q+C{1.4f,.10f,.08f}*(N1*.030f*sqrtf(t+.001f));}
        else if(st=="dunkel"){ // Originalfarben, zwei Blenden zu: Nacht bleibt Nacht, das Licht ist nur noch ein Rest
          float e=(B?.56f:.62f)*pool;C m=mix({L,L,L},k,.92f)*e;m=mix(m,k*e*1.5f,phone);float l=lu(m),t=film(l*1.45f,.070f,1.5f);q=m*(t/(l+1e-5f));float sh=1-ss(0,.05f,t);q=mix(q,q*C{.80f,.98f,1.22f},sh);q=q+bl*C{.30f,.14f,.05f}*(.05f*e*e)+C{.0003f,.0004f,.0006f};q=q+C{1,1,1}*(N1*.026f*sqrtf(t+.0008f));}
        o[y*W+x]=q;}});
    const bool ir=st=="nachtsicht";if(st=="camcorder"||ir){ // Hi8 um vier Uhr morgens: wenig Auflösung, Farbe läuft aus, Verstärker rauscht
      int vw=560,vh=432;Img lo(vw*vh),ch;rows(vh,[&](int y){for(int x=0;x<vw;x++){C k{0,0,0};int cnt=0;int x0=x*W/vw,x1=(x+1)*W/vw,y0=y*H/vh,y1=(y+1)*H/vh;for(int j=y0;j<y1;j++)for(int i=x0;i<x1;i++){k=k+a[j*W+i];cnt++;}lo[y*vw+x]=k*(1.f/cnt);}});
      ch=lo;{Img t=ch;rows(vh,[&](int y){for(int x=0;x<vw;x++){C k{0,0,0};float s=0;for(int i=-9;i<=7;i++){float w=expf(-.5f*(i+1)*(i+1)/14.f);k=k+t[y*vw+std::clamp(x+i,0,vw-1)]*w;s+=w;}ch[y*vw+x]=k*(1/s);}});}
      Img vo(vw*vh);float band=u01(R+5);rows(vh,[&](int y){float line=(u01(R+y*13)-.5f);for(int x=0;x<vw;x++){float X=(x-vw*.5f)/(vh*.5f)*1.33f*1.03f,Y=(y-vh*.5f)/(vh*.5f);float r2=X*X*.45f+Y*Y;float pool=B?1/((1+1.0f*r2)*(1+1.0f*r2)):1/((1+.45f*r2)*(1+.45f*r2));pool*=zu;float e=(B?.62f:.70f)*pool;C k=lo[y*vw+x],cc=ch[y*vw+x];float L=lu(k),Lc=lu(cc);float sharp=L+.55f*(L-lu(lo[y*vw+std::max(0,x-2)])*.5f-lu(lo[y*vw+std::min(vw-1,x+2)])*.5f);
          C col=cc*(1/(Lc+.004f));col=mix({1,1,1},col,.72f)*C{.86f,1.03f,1.08f};float l=std::max(0.f,sharp)*e;float t=film(l*2.0f,.085f,1.05f);uint32_t h=hs(R+y*vw+x);float nz=(u01(h)-.5f)+(u01(h+3)-.5f)*.6f;float nc=u01((R^0x55u)+(y/2)*977+(x/5))-.5f,nd=u01((R^0xaau)+(y/2)*991+(x/5))-.5f;if(ir){float cone=1/((1+1.9f*r2)*(1+1.9f*r2)*(1+.6f*r2));float li=(k.r*.78f+k.g*.22f)+.30f*(L-lu(ch[y*vw+x]));li=std::max(0.f,li)*zu*(B?1.25f:1.30f)*(.10f+cone);t=film(li*1.9f,.055f,.80f);}float gm=powf(t,1/2.2f)+nz*(ir?.085f:.050f)+line*(ir?.012f:.006f)+(ir?.045f:.022f);if(ir){float z=powf(std::max(0.f,gm),2.2f);vo[y*vw+x]=C{z*.16f+z*z*.55f,z*.92f,z*.30f+z*z*.35f}*.70f;continue;}C z=col*powf(std::max(0.f,gm),2.2f);z.r*=1+nc*.30f;z.b*=1+nd*.38f;vo[y*vw+x]=z;}});(void)band;
      rows(H,[&](int y){float fy=(y+.5f)*vh/H-.5f;float sc=.93f+.07f*cosf(6.2831853f*(fy+.5f));for(int x=0;x<W;x++)o[y*W+x]=bil(vo,vw,vh,(x+.5f)*vw/W-.5f,fy)*sc;});}
    (void)jx;(void)jy;
    rows(H,[&](int y){for(int x=0;x<W;x++){auto*p=&px[((size_t)y*W+x)*3];C k=o[y*W+x];uint32_t h=hs(R*3+y*W+x);float d=(u01(h)-.5f)/255;auto E=[&](float z){return (uint16_t)(std::clamp(powf(std::max(z,0.f),1/2.2f)+d,0.f,1.f)*65535+.5f);};p[0]=E(k.r);p[1]=E(k.g);p[2]=E(k.b);}});
    fwrite(px.data(),2,px.size(),fo);}
  pclose(fi);return pclose(fo);}
