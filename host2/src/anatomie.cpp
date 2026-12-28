// Anatomie: Knochen, Sehnen, Muskelkanten, Adern und Narben als Höhen auf der Ruhelage des Körpers.
// h0 steht fest, h1 (Rippen, Rippenbogen, eingefallener Bauch) wächst mit dem Atem und beim Durchdrücken. al dunkelt oder hellt die Haut.
#include "common.h"
#include <functional>
#include <initializer_list>
namespace{
struct Seg{f3 a,b;float ta,tb,w,h0,h1,al;int id;};          // Grat entlang einer Linie
struct Bul{f3 c;f3 ux,uz,uy;float h0,h1,al;};               // Beule oder Mulde, ux/uz/uy schon durch den Radius geteilt
struct Form{std::vector<Seg> S;std::vector<Bul> U;static constexpr float C=.02f;f3 lo=V(-.64f,-.44f,.90f);int nx=64,ny=30,nz=50;std::vector<std::vector<int>> G;int ids=0;
  std::vector<float> VT,TR;std::vector<f3> AR;                 // Nachschlagetafeln: Vorderfläche, Rumpfradius, Arme
  f3 front(float x,float z)const{float a=(x+.25f)/.002f,b=(z-.9f)/.002f;int i=std::clamp((int)a,0,248),j=std::clamp((int)b,0,448);float s=0,w=0;for(int r=0;r<12&&w==0;r++)for(int q=-r;q<=r;q++)for(int p=-r;p<=r;p++){int I=i+p,J=j+q;if(I<0||J<0||I>=250||J>=450)continue;float v=VT[J*250+I];if(v<5){s+=v;w++;}}return V(x,w?s/w:-.1f,z);}
  static constexpr float AY=-.035f;
  f3 rumpf(float grad,float z,float seite)const{int i=std::clamp((int)(grad+.5f),0,179),j=std::clamp((int)((z-.9f)/.004f),0,224);float s=0,w=0;for(int r=0;r<16&&w==0;r++)for(int q=-r;q<=r;q++)for(int p=-r;p<=r;p++){int I=i+p,J=j+q;if(I<0||J<0||I>=180||J>=225)continue;float v=TR[(J*180+I)*2+(seite<0)];if(v>0){s+=v;w++;}}float R=w?s/w:.13f,a=grad*M_PI/180;return V(seite*R*sinf(a),AY-R*cosf(a),z);}
  f3 arm(int k,float u,float a)const{float th=a/(k%2?36.f:43.f);int i=std::clamp((int)((u+20)/3.5f),0,99),j=((int)floorf((th+M_PI)/6.28318f*72)%72+72)%72;f3 s=V(0,0,0);float w=0;for(int r=1;r<12&&w==0;r++)for(int q=-r;q<=r;q++)for(int p=-r;p<=r;p++){int I=i+p,J=(j+q+72)%72;if(I<0||I>=100)continue;f3 v=AR[(k*100+I)*72+J];if(v.x<8){float g=expf(-(p*p+q*q)*.7f);s+=v*g;w+=g;}}return w?s/w:V(9,9,9);}
  void grat(std::vector<f3> p,float w,float h0,float h1=0,float al=0,float e0=.25f,float e1=.25f){ // e0,e1: Anteil der Länge, auf dem der Grat ausläuft
    std::vector<f3> q;for(auto&v:p)if(v.x<8)q.push_back(v);if(q.size()<2)return;p=q;q.clear();auto P=[&](int i){return p[std::clamp(i,0,(int)p.size()-1)];};for(int i=0;i+1<(int)p.size();i++){int n=std::max(1,(int)ceilf(simd_length(p[i+1]-p[i])/.004f));for(int k=0;k<n;k++){float t=k/(float)n,t2=t*t,t3=t2*t;q.push_back((P(i)*2+(P(i+1)-P(i-1))*t+(P(i-1)*2-P(i)*5+P(i+1)*4-P(i+2))*t2+(P(i)*3-P(i-1)-P(i+1)*3+P(i+2))*t3)*.5f);}}q.push_back(p.back());
    float L=0;std::vector<float> l{0};for(size_t i=1;i<q.size();i++)l.push_back(L+=simd_length(q[i]-q[i-1]));auto T=[&](float s){s/=L;return (e0>0?sstep(0,e0,s):1.f)*(e1>0?sstep(1,1-e1,s):1.f);};int id=ids++;for(size_t i=0;i+1<q.size();i++)S.push_back({q[i],q[i+1],T(l[i]),T(l[i+1]),w,h0,h1,al,id});}
  void beule(f3 c,float rx,float rz,float h0,float h1=0,float al=0,float rot=0,float ry=0){if(c.x>8)return;if(ry<=0)ry=std::max(rx,rz)*1.6f;U.push_back({c,V(cosf(rot),0,sinf(rot))/rx,V(-sinf(rot),0,cosf(rot))/rz,V(0,1,0)/ry,h0,h1,al});}
  void raster(){G.assign((size_t)nx*ny*nz,{});auto add=[&](f3 a,f3 b,int id){f3 l=(simd_min(a,b)-lo)/C,h=(simd_max(a,b)-lo)/C;for(int z=std::max(0,(int)l.z);z<=std::min(nz-1,(int)h.z);z++)for(int y=std::max(0,(int)l.y);y<=std::min(ny-1,(int)h.y);y++)for(int x=std::max(0,(int)l.x);x<=std::min(nx-1,(int)h.x);x++)G[((size_t)z*ny+y)*nx+x].push_back(id);};
    for(size_t i=0;i<S.size();i++){f3 r=V(1,1,1)*S[i].w*2.7f;add(simd_min(S[i].a,S[i].b)-r,simd_max(S[i].a,S[i].b)+r,i);}for(size_t i=0;i<U.size();i++){float m=std::max({1/simd_length(U[i].ux),1/simd_length(U[i].uz),1/simd_length(U[i].uy)})*2.4f;add(U[i].c-V(1,1,1)*m,U[i].c+V(1,1,1)*m,-(int)i-1);}}
  void at(f3 q,float&h0,float&h1,float&al)const{h0=h1=al=0;f3 g=(q-lo)/C;int x=g.x,y=g.y,z=g.z;if(g.x<0||g.y<0||g.z<0||x>=nx||y>=ny||z>=nz)return;const auto&L=G[((size_t)z*ny+y)*nx+x];int cur=-1;float best=0,b0=0,b1=0,ba=0;auto flush=[&]{h0+=best*b0;h1+=best*b1;al+=best*ba;best=0;};
    for(int k:L){if(k<0){const Bul&u=U[-k-1];f3 d=q-u.c;float a=simd_dot(d,u.ux),b=simd_dot(d,u.uz),c=simd_dot(d,u.uy),e=expf(-(a*a+b*b+c*c));h0+=e*u.h0;h1+=e*u.h1;al+=e*u.al;continue;}
      const Seg&s=S[k];if(s.id!=cur){if(cur>=0)flush();cur=s.id;b0=s.h0;b1=s.h1;ba=s.al;}f3 d=s.b-s.a;float t=sat(simd_dot(q-s.a,d)/simd_dot(d,d));float r=simd_length(q-s.a-d*t)/s.w;best=std::max(best,expf(-r*r)*mixf(s.ta,s.tb,t));}
    if(cur>=0)flush();}
};
static Form FO;
static void tafeln(const Body&B){Form&F=FO;F.VT.assign(250*450,9);F.TR.assign(180*225*2,0);F.AR.assign(4*100*72,V(9,9,9));const f3 ja[4]={B.joint[J_UAL],B.joint[J_LAL],B.joint[J_UAR],B.joint[J_LAR]},jb[4]={B.joint[J_LAL],B.joint[J_WRL],B.joint[J_LAR],B.joint[J_WRR]};
  for(size_t t=0;t<B.i.size();t+=3){uint32_t i=B.i[t],j=B.i[t+1],k=B.i[t+2];f3 a=B.rest[i],b=B.rest[j],c=B.rest[k];if(a.z<.88f||a.z>1.82f)continue;int n=std::clamp((int)(simd_length(b-a)/.0012f)+1,1,8);
    int arm=-1;{float bd=.07f;for(int s=0;s<4;s++){f3 d=jb[s]-ja[s];float w=simd_dot(B.p[i]-ja[s],d)/simd_dot(d,d);if(w<(s%2?-.05f:.02f)||w>1.05f)continue;float r=simd_length(B.p[i]-ja[s]-d*w);if(r<bd){bd=r;arm=s;}}}
    for(int u=0;u<=n;u++)for(int v=0;u+v<=n;v++){float U=u/(float)n,W=v/(float)n;f3 q=a+(b-a)*U+(c-a)*W;if(fabsf(q.x)<.249f&&q.z>.9f&&q.z<1.799f&&arm<0){float&m=F.VT[(int)((q.z-.9f)/.002f)*250+(int)((q.x+.25f)/.002f)];m=std::min(m,q.y);
          float dy=Form::AY-q.y,R=sqrtf(q.x*q.x+dy*dy);int gr=atan2f(fabsf(q.x),dy)*180/M_PI;if(gr<180&&R>.05f)F.TR[((int)((q.z-.9f)/.004f)*180+gr)*2+(q.x<0)]=R;}
      if(arm>=0){f3 p=B.p[i]+(B.p[j]-B.p[i])*U+(B.p[k]-B.p[i])*W;f3 ax=jb[arm]-ja[arm];float Ln=simd_length(ax);ax/=Ln;float w=simd_dot(p-ja[arm],ax);f3 up=simd_normalize(V(0,0,1)-ax*ax.z),sd=simd_cross(up,ax),r=p-ja[arm]-ax*w;float th=atan2f(simd_dot(r,sd),simd_dot(r,up));int I=(w*1000+20)/3.5f,J=std::min(71,(int)((th+M_PI)/6.28318f*72));if(I>=0&&I<100)F.AR[(arm*100+I)*72+J]=q;}}}}
static void rumpf(){Form&F=FO;auto f=[&](float x,float z){return F.front(x,z);};
  for(int e=-1;e<=1;e+=2){float s=e;Rng r(e+9);auto j=[&](float a){return a*r.r(-1,1);};auto f2_=[&](float x,float z){return f(s*x,z+s*.0015f);};
    // Schlüsselbein mit Gelenkkopf, Gruben darüber und darunter
    F.grat({f2_(.020f,1.4925f),f2_(.045f,1.4930f),f2_(.075f,1.4985f),f2_(.105f,1.5075f),f2_(.135f,1.5165f),f2_(.160f,1.5215f),f2_(.186f,1.5235f)},.0060f,.0092f,.0006f,.05f,.10f,.30f);
    F.grat({f2_(.030f,1.4795f),f2_(.060f,1.4825f),f2_(.090f,1.4905f),f2_(.118f,1.4990f),f2_(.145f,1.5060f)},.0090f,-.0048f);
    F.beule(f2_(.023f,1.4915f),.0095f,.0085f,.0038f);F.beule(f2_(.082f,1.524f),.030f,.0125f,-.0135f,-.001f,0,s*.25f);F.beule(f2_(.050f,1.516f),.013f,.012f,-.0050f);F.beule(f2_(.120f,1.483f),.026f,.013f,-.0062f,0,0,s*.35f);F.beule(f2_(.196f,1.520f),.014f,.012f,.0030f);
    // Kopfwender: zwei Köpfe, Rinne zum Kehlkopf, Halsader
    float dr=e<0?1.25f:.85f;F.grat({f2_(.013f,1.500f),f2_(.020f,1.522f),f2_(.031f,1.550f),f2_(.043f,1.580f),f2_(.054f,1.610f)},.0080f,.0052f*dr,0,0,.08f,.3f);F.grat({f2_(.045f,1.498f),f2_(.041f,1.525f),f2_(.040f,1.555f)},.0055f,.0024f*dr);F.grat({f2_(.030f,1.505f),f2_(.031f,1.525f)},.0050f,-.0032f);F.grat({f2_(.013f,1.530f),f2_(.022f,1.560f),f2_(.030f,1.585f)},.0060f,-.0026f);
    F.grat({f2_(.058f,1.590f),f2_(.055f,1.565f),f2_(.049f,1.535f),f2_(.050f,1.512f)},.0021f,.0013f,0,-.10f);
    // Rippenknorpel neben dem Brustbein
    for(int k=0;k<5;k++){float z=1.455f-.0265f*k+j(.0015f);F.grat({f2_(.017f,z),f2_(.045f,z-.002f),f2_(.080f,z+.006f),f2_(.118f,z+.020f)},.0068f,.0007f,.0017f*(k<4?1:.7f),0,.1f,.6f);}
    // Brustmuskel: untere Kante, Rinne zur Schulter
    F.grat({f2_(.020f,1.326f),f2_(.050f,1.309f),f2_(.092f,1.307f),f2_(.128f,1.322f),f2_(.153f,1.350f),f2_(.166f,1.384f)},.0088f,-.0028f);F.grat({f2_(.024f,1.342f),f2_(.052f,1.326f),f2_(.092f,1.324f),f2_(.124f,1.338f),f2_(.146f,1.364f)},.0110f,.0017f);
    F.grat({f2_(.126f,1.492f),f2_(.147f,1.467f),f2_(.162f,1.440f),f2_(.172f,1.412f)},.0062f,-.0034f);
    // Brustwarze
    {f3 c=f(s*.103f,1.340f);F.beule(c,.0100f,.0095f,.0009f,0,-.16f);F.beule(c,.0033f,.0033f,.0034f,0,-.20f,0,.006f);for(int k=0;k<9;k++){float a=k*.698f+j(.3f);F.beule(f(s*.103f+cosf(a)*.0075f,1.340f+sinf(a)*.0072f),.0010f,.0010f,.0005f);}}
    // Rippen 5 bis 11: von der Flanke nach vorn unten, vorn biegt der Knorpel zum Bogen hoch
    for(int k=0;k<7;k++){float z9=1.345f-.0272f*k,th0=std::min(74.f,34+k*6.5f);std::vector<f3> p,q;for(float th=th0;th<=140;th+=8){float dz=th<90?-.0653f*(90-th)*(float)M_PI/180:.055f*(th-90)*(float)M_PI/180;float zz=z9+dz+.0022f*sinf(th*.05f+k)+j(.0008f);p.push_back(F.rumpf(th,zz,s));q.push_back(F.rumpf(th,zz-.0136f,s));}float A=k<2?.55f:k==6?.6f:1;F.grat(p,.0074f,.0012f*A,.0029f*A,0,.18f,.35f);F.grat(q,.0060f,-.0008f*A,-.0021f*A,0,.2f,.35f);}
    // Rippenbogen und die Kante, an der der Bauch einfällt
    {std::vector<f3> p,q;static const float R[][2]={{5,1.301f},{18,1.279f},{34,1.249f},{50,1.219f},{64,1.197f},{78,1.182f},{92,1.180f}};for(auto&a:R){p.push_back(F.rumpf(a[0],a[1],s));q.push_back(F.rumpf(a[0]*.86f,a[1]-.022f,s));}F.grat(p,.0085f,.0016f,.0030f,0,.12f,.3f);F.grat(q,.0150f,-.0028f,-.0036f,0,.15f,.3f);}
    // Sägemuskel
    for(int k=0;k<4;k++){float z=1.352f-.026f*k;F.grat({F.rumpf(60+k*3,z-.018f,s),F.rumpf(72+k*2,z-.005f,s),F.rumpf(86+k,z+.010f,s)},.0070f,.0019f,.0004f);}
    // Bauch: gerader Muskel, Beckenkamm, Leiste
    F.grat({f2_(.058f,1.235f),f2_(.065f,1.18f),f2_(.065f,1.12f),f2_(.056f,1.05f),f2_(.040f,.99f)},.0085f,-.0021f);for(float z:{1.228f,1.182f})F.grat({f2_(.006f,z),f2_(.030f,z+.003f),f2_(.055f,z+.008f)},.0055f,-.0010f);
    F.beule(f2_(.121f,1.062f),.015f,.014f,.0068f);F.grat({f2_(.121f,1.062f),F.rumpf(58,1.082f,s),F.rumpf(76,1.104f,s),F.rumpf(98,1.120f,s)},.0100f,.0046f,0,0,.05f,.35f);F.grat({f2_(.128f,1.045f),f2_(.104f,1.018f),f2_(.076f,.988f),f2_(.050f,.955f)},.0085f,-.0038f);F.beule(f2_(.088f,1.080f),.022f,.030f,-.0045f);}
  // Mitte: Kehlgrube, Kehlkopf, Brustbein, weiße Linie, Nabel
  F.beule(f(0,1.505f),.0125f,.0120f,-.0092f);F.beule(f(0,1.556f),.0100f,.0105f,.0050f);F.beule(f(0,1.542f),.0140f,.0040f,-.0012f);F.grat({f(0,1.480f),f(.001f,1.43f),f(-.001f,1.38f),f(0,1.325f)},.0100f,-.0032f);F.beule(f(0,1.453f),.022f,.0045f,.0014f);F.beule(f(0,1.299f),.0100f,.0110f,-.0030f,-.0012f);
  F.grat({f(0,1.290f),f(.002f,1.23f),f(0,1.18f),f(0,1.137f)},.0062f,-.0021f);F.grat({f(0,1.112f),f(-.001f,1.07f),f(0,1.02f)},.0055f,-.0010f,0,-.05f);F.beule(f(0,1.205f),.085f,.075f,-.0045f,-.0050f);
  F.beule(f(0,1.1250f),.0058f,.0078f,-.0095f,0,-.45f);F.beule(f(0,1.1345f),.0095f,.0036f,.0024f);F.beule(f(.001f,1.1160f),.0080f,.0030f,.0012f);
  // Hautfalten quer über den Bauch
  F.grat({f(-.085f,1.148f),f(-.04f,1.1435f),f(.02f,1.1445f),f(.070f,1.150f)},.0014f,-.0008f,0,-.10f);F.grat({f(-.050f,1.0985f),f(0,1.0960f),f(.078f,1.1010f)},.0013f,-.0007f,0,-.08f);F.grat({f(-.030f,1.5330f),f(.0f,1.5300f),f(.034f,1.5345f)},.0013f,-.0007f,0,-.07f);F.grat({f(-.036f,1.5480f),f(-.004f,1.5455f),f(.028f,1.5500f)},.0012f,-.0006f,0,-.06f);
  // Leben: Narbe an den Rippen, blauer Fleck an der Hüfte, Kratzer
  F.grat({F.rumpf(48,1.292f,-1),F.rumpf(56,1.284f,-1),F.rumpf(63,1.281f,-1)},.0014f,.0005f,0,.30f,.05f,.1f);for(int k=0;k<4;k++)F.beule(F.rumpf(50+k*3.6f,1.290f-.0025f*k,-1),.0040f,.0006f,.0002f,0,.18f,1.3f);
  F.beule(F.rumpf(55,1.125f,1),.021f,.015f,0,0,-.24f,.4f);F.beule(F.rumpf(60,1.131f,1),.010f,.009f,0,0,-.16f);F.beule(f(.052f,1.552f),.0095f,.0070f,0,0,-.26f,.5f);
  for(int k=0;k<3;k++)F.grat({f(-.060f+.006f*k,1.418f-.004f*k),f(-.047f+.006f*k,1.398f-.003f*k),f(-.038f+.007f*k,1.374f)},.0007f,.0002f,0,-.26f,.1f,.5f);}
static void arme(){Form&F=FO;auto ader=[&](int k,float u0,float a0,float u1,float a1,float wig,int sd,float w,float h){std::vector<f3> p;int n=std::max(3,(int)(fabsf(u1-u0)/9));for(int i=0;i<=n;i++){float t=i/(float)n,e=sinf(t*M_PI);p.push_back(F.arm(k,mixf(u0,u1,t)+e*wig*.5f*(vnoise(V(t*7,sd,3))-.5f),mixf(a0,a1,t)+e*wig*2*(vnoise(V(t*5,sd,1))-.5f)));}F.grat(p,w,h,0,-.09f,.12f,.12f);};
  for(int L=0;L<4;L+=2){float s=L?1:-1;int o=L,un=L+1;auto P=[&](float u,float a){return F.arm(o,u,a);};auto Q=[&](float u,float a){return F.arm(un,u,a);};int d=L*40;
    // Oberarm: Bizeps, Rinnen, Delta-Ansatz, lange Ader
    F.grat({P(75,0),P(120,2),P(165,2),P(215,0)},.0210f,.0040f);F.grat({P(70,34),P(120,44),P(180,46),P(240,38)},.0070f,-.0034f);F.grat({P(70,-34),P(120,-45),P(180,-46),P(240,-38)},.0070f,-.0034f);F.grat({P(22,-44),P(60,-26),P(105,-6)},.0070f,-.0030f);F.grat({P(22,48),P(60,38),P(110,30)},.0070f,-.0028f);
    ader(o,40,14,275,22,16,1+d,.0019f,.0014f);ader(o,120,-34,272,-20,12,2+d,.0017f,.0011f);ader(o,170,18,240,-14,10,3+d,.0013f,.0008f);
    // Ellenbeuge: Falten, Grube, Sehne
    F.beule(Q(6,2),.014f,.014f,-.0032f);for(int k=0;k<3;k++)F.grat({Q(-4+k*6,-24+k*3),Q(1+k*6,-6),Q(0+k*6,10),Q(-5+k*6,24-k*2)},.0013f,-.0010f,0,-.09f);F.grat({P(238,3),P(262,2),Q(4,3)},.0042f,.0026f);
    // Unterarm: Muskelrinnen, Adernetz, Sehnen, Handgelenkfalten
    F.grat({Q(12,10),Q(60,16),Q(120,16),Q(175,14)},.0062f,-.0024f);F.grat({Q(16,34),Q(70,40),Q(130,32)},.0140f,.0026f);F.grat({Q(16,-26),Q(70,-30),Q(130,-22)},.0140f,.0022f);
    ader(un,2,20,232,20,20,11+d,.0019f,.0016f);ader(un,4,-14,225,-16,20,12+d,.0018f,.0014f);ader(un,8,14,120,-8,16,13+d,.0015f,.0012f);ader(un,120,-8,228,4,12,14+d,.0014f,.0011f);ader(un,60,17,118,38,14,15+d,.0015f,.0011f);ader(un,118,38,215,34,14,16+d,.0014f,.0010f);ader(un,85,-15,150,-36,12,17+d,.0013f,.0009f);ader(un,150,3,200,19,10,18+d,.0011f,.0007f);
    F.grat({Q(150,-3),Q(195,-4),Q(240,-4)},.0024f,.0022f,0,0,.4f,.1f);F.grat({Q(155,6),Q(195,5),Q(240,4)},.0026f,.0025f,0,0,.4f,.1f);F.grat({Q(165,1),Q(200,.5f),Q(238,0)},.0030f,-.0014f);for(int k=0;k<3;k++)F.grat({Q(233+k*6,-22),Q(236+k*6,-6),Q(235+k*6,9),Q(231+k*6,22)},.0011f,-.0008f,0,-.10f);(void)s;}
  for(int k=0;k<5;k++)F.grat({F.arm(1,60+k*9,-6-k),F.arm(1,68+k*9,1-k),F.arm(1,75+k*9,9-k)},.0008f,.0002f,0,-.22f,.1f,.4f);F.beule(F.arm(2,205,-12),.014f,.011f,0,0,-.20f,.6f);F.beule(F.arm(0,168,-22),.010f,.012f,0,0,-.18f,.2f);}
static void gesicht(const Body&B){Form&F=FO;auto uv=[&](float x,float y){f2 t=simd_make_float2(x/1932,1-y/1932);float bd=9;f3 o=V(9,9,9);for(size_t k=0;k<B.uv.size();k++){float d=simd_length(B.uv[k]-t);if(d<bd){bd=d;o=B.rest[k];}}return o;};
  for(int e=-1;e<=1;e+=2){auto g=[&](float x,float y){return uv(x,1000+e*y);}; // Gesicht liegt in der Textur quer: x läuft vom Scheitel zum Kinn, y von der Mitte nach außen
    F.grat({g(1640,42),g(1648,62),g(1646,88),g(1634,108)},.0024f,-.0009f,0,-.20f,.2f,.3f);F.grat({g(1652,40),g(1664,62),g(1662,92)},.0048f,.0010f,0,-.16f);F.beule(g(1650,70),.014f,.0085f,0,0,-.22f);
    float sf=e>0?1.f:.6f;F.grat({g(1692,36),g(1710,47),g(1732,56),g(1750,56)},.0085f,-.0010f*sf,0,-.035f,.5f,.8f);F.grat({g(1700,40),g(1718,50),g(1736,55)},.0036f,-.00028f*sf,0,-.02f,.6f,.9f);F.grat({g(1756,42),g(1770,48)},.0042f,-.0007f,0,-.06f,.4f,.7f);F.beule(g(1705,95),.020f,.016f,-.0022f);
    for(int k=0;k<3;k++)F.grat({g(1520-k*22,6),g(1518-k*22,40),g(1524-k*22,85)},.0030f,-.00032f,0,-.025f,.4f,.5f);F.grat({g(1586,8),g(1572,10.f+2*e),g(1556,13)},.0034f,-.00045f*(e>0?1.f:.55f),0,-.03f,.5f,.6f);}
  // Lippen: trocken und rissig, viele feine senkrechte Falten, ein paar tiefe
  {Rng l(41);for(int k=0;k<44;k++){float y=962+k*1.77f+l.r(-.8f,.8f),tief=l.u()<.22f?1.9f:l.r(.5f,1.f);bool o=l.u()<.45f;float a=o?1741+l.r(0,3):1759+l.r(0,3),b=o?1752+l.r(-3,1):1776+l.r(-5,0);F.grat({uv(a,y),uv(b,y+l.r(-1.6f,1.6f))},.00045f,-.00022f*tief,0,-.07f*tief,.3f,.5f);}}
  Rng r(77);for(int k=0;k<26;k++){float x=r.r(1480,1800),y=1000+(r.u()<.5?-1:1)*r.r(20,190);F.beule(uv(x,y),r.r(.0010f,.0020f),r.r(.0010f,.0020f),.0004f,0,-r.r(.10f,.30f));}}
}
void formen(Body&B){size_t N=B.p.size();FO=Form();tafeln(B);rumpf();arme();gesicht(B);Rng r(5);for(int k=0;k<46;k++){float g=r.r(0,95),z=r.r(1.06f,1.50f),s=r.u()<.5f?-1:1;FO.beule(FO.rumpf(g,z,s),r.r(.0009f,.0019f),r.r(.0009f,.0019f),.00045f,0,-r.r(.10f,.34f));}FO.raster();
  B.h1.assign(N,0);B.form.assign(N,0);pfor(64,[&](size_t s){for(size_t i=N*s/64;i<N*(s+1)/64;i++){float a,b,c;FO.at(B.rest[i],a,b,c);f3 q=B.rest[i];a+=.0010f*(fbm(q*34.f,3)-.45f);B.p[i]+=B.n[i]*a;B.form[i]=a;B.h1[i]=b;}});}
// Neigung der Haut je Bildpunkt der UV-Karte, in der liegenden Grundhaltung. a.w: Helligkeit, b.w: Gesicht
Haut makeHaut(const Body&B,int N){Haut o;o.n=N;o.a.assign((size_t)N*N,simd_make_half4(0,0,0,0));o.b=o.a;float zt=0;for(auto&q:B.rest)zt=std::max(zt,q.z);std::vector<uint8_t> da((size_t)N*N,0);size_t tn=B.i.size()/3;
  pfor(200,[&](size_t ch){for(size_t t=tn*ch/200;t<tn*(ch+1)/200;t++){uint32_t i=B.i[t*3],j=B.i[t*3+1],k=B.i[t*3+2];if(B.rest[i].z<.9f)continue;f2 a=B.uv[i]*(float)N,b=B.uv[j]*(float)N,c=B.uv[k]*(float)N;a.y=N-a.y;b.y=N-b.y;c.y=N-c.y;float de=(b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x);if(fabsf(de)<1e-6f)continue;int X0=std::max(0.f,std::min({a.x,b.x,c.x})-2),X1=std::min(N-1.f,std::max({a.x,b.x,c.x})+2),Y0=std::max(0.f,std::min({a.y,b.y,c.y})-2),Y1=std::min(N-1.f,std::max({a.y,b.y,c.y})+2);if(X1-X0>N/8)continue;
      f3 e1=B.p[j]-B.p[i],e2=B.p[k]-B.p[i],r1=B.rest[j]-B.rest[i],r2=B.rest[k]-B.rest[i];f3 nn=simd_cross(e1,e2);if(simd_length(nn)<1e-12f)continue;nn=simd_normalize(nn);f3 tx=simd_normalize(e1),ty=simd_cross(nn,tx);float x1=simd_dot(e1,tx),x2=simd_dot(e2,tx),y2=simd_dot(e2,ty);if(fabsf(x1*y2)<1e-14f)continue;f3 mx=r1/x1,my=(r2-r1*(x2/x1))/y2; // liegende Tangenten in der Ruhelage
      for(int y=Y0;y<=Y1;y++)for(int x=X0;x<=X1;x++){float px=x+.5f-a.x,py=y+.5f-a.y,u=(px*(c.y-a.y)-py*(c.x-a.x))/de,v=(py*(b.x-a.x)-px*(b.y-a.y))/de;const float E=-1.6f/std::max(1.f,sqrtf(fabsf(de)));bool in=u>=0&&v>=0&&u+v<=1;if(u<E||v<E||u+v>1-E)continue;size_t id=(size_t)y*N+x;if(!in&&da[id])continue;f3 q=B.rest[i]*(1-u-v)+B.rest[j]*u+B.rest[k]*v;const float h=.00035f;float s0[4],s1[4],al,d;f3 D[4]={mx*h,-mx*h,my*h,-my*h};for(int m=0;m<4;m++){FO.at(q+D[m],s0[m],s1[m],d);s0[m]+=.0010f*fbm((q+D[m])*34.f,3);}FO.at(q,d,d,al);
        f3 g0=(tx*(s0[0]-s0[1])+ty*(s0[2]-s0[3]))/(2*h),g1=(tx*(s1[0]-s1[1])+ty*(s1[2]-s1[3]))/(2*h);o.a[id]=simd_make_half4(g0.x,g0.y,g0.z,al);o.b[id]=simd_make_half4(g1.x,g1.y,g1.z,sstep(.235f,.215f,zt-q.z));da[id]=in?1:0;}}});return o;}
