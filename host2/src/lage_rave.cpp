// LAGE=rave: Drop im Lagerhaus. Alle von hinten gegen Nebel und Licht der Bühne, mittendrin er, auf dessen Haut Mandy und Charly toben.
// Einstellung 45: Schulterhöhe hinter ihm in der Menge. Einstellung 46: von schräg oben über die Köpfe.
// Raum: Bühne bei +y, Boden z=-0.5, er steht im Ursprung und schaut nach +y. Menge: menge.cpp, Dunst: nebel.mm.
#include "lage.h"
#include "menge.h"
#include "nebel.h"
#include <mutex>
#include <cstring>
namespace{
constexpr float BO=-.5f;float nz(float t,float s){return (vnoise(V(t,s,1.7f))-.5f)*2;}
std::vector<Mensch> M_;std::vector<Mensch> H_;std::vector<Platz> P_;Mesh menge,halle;Nebel NEB;size_t nebV=0,nebI=0;
struct{uint32_t haut[3],stoff[7],nylon,haar,schuh,beton,stahl,kiste,schwarz,hose,bund,putz;}MA;
uint32_t mt(f3 a,float r,float f0=.04f,float art=0,float durch=0){return (uint32_t)neuMat(a,r,f0,art,V(1,1,1),durch);}
void material(){MA.haut[0]=mt(V(.36f,.27f,.21f),.46f);MA.haut[1]=mt(V(.20f,.14f,.10f),.42f);MA.haut[2]=mt(V(.09f,.062f,.045f),.38f);const float s[7]={.012f,.020f,.032f,.055f,.09f,.15f,.34f};for(int i=0;i<7;i++)MA.stoff[i]=mt(V(1,.98f,.96f)*s[i],.86f,.03f,0,i>3?.10f:.03f);
  MA.nylon=mt(V(.018f,.019f,.021f),.60f,.040f);MA.haar=mt(V(.010f,.009f,.008f),.95f,.02f);MA.schuh=mt(V(.02f,.02f,.02f),.6f);MA.beton=mt(V(.16f,.155f,.15f),.9f,.03f,4);MA.stahl=mt(V(.05f,.05f,.052f),.5f,.10f);MA.kiste=mt(V(.012f,.012f,.013f),.65f);MA.schwarz=mt(V(.004f,.004f,.004f),.9f,.01f);MA.hose=mt(V(.020f,.021f,.024f),.84f,.03f);MA.bund=mt(V(.075f,.073f,.07f),.8f,.03f);MA.putz=mt(V(.07f,.068f,.065f),.92f,.02f);}
bool bett(Bed&B,const char*){B.H.assign(240*260,0);return true;}
// ---------------------------------------------------------------- Aufstellung
void aufstellung(){Rng r(2024);auto stell=[&](float x,float y,int w,float dreh,float s,bool sp,float v,int grob){Platz p;p.p=V(x,y,BO);p.dreh=3.14159f+dreh;p.s=s;p.spiegel=sp;p.wer=w;p.versatz=v*(float)BEAT+.05f*(r.u()-.5f);p.grob=grob;
    static const int hautton[16]={0,0,0,2,1,0,1,2,0,0,2,0,0,0,2,1};static const int hell[16]={1,3,2,0,4,3,1,2,5,0,3,1,0,2,4,1};int st=std::clamp(hell[w]+(int)(r.u()*3)-1,0,6);if(st==6)st=4;bool bom=w==3||w==9||w==12;uint32_t h=MA.haut[hautton[w]];p.mat[R_HAUT]=h;if(w==1)st=1;if(w==7||y<-1.2f)st=1;if(y<-1.2f)p.mat[R_HAUT]=y<-1.9f?MA.stoff[1]:MA.haut[2]; /* vorn nur Silhouetten, matt: sonst glänzen in 46 die Knöchel */p.mat[R_OBEN]=bom?MA.nylon:MA.stoff[st];p.mat[R_HOSE]=MA.stoff[r.u()<.5f||w==7?0:1];p.mat[R_KOPF]=MA.haar;p.mat[R_BEIWERK]=r.u()<.7f?MA.schwarz:MA.kiste;p.mat[R_BUND]=MA.stoff[4];static const float farbe[16]={2.4f,.35f,2.2f,2.1f,2.3f,2.6f,2.2f,2.15f,2.3f,2.4f,2.1f,2.5f,2.4f,2.5f,2.1f,2.3f};p.haar=farbe[w];if(w==1&&y>-1.9f)p.haar=3.f; /* matt und dunkel: im Seitenlicht las sich das schwingende Haar kurz wie ein Gesicht */if(p.haar<1)p.mat[R_KOPF]=MA.stoff[4];P_.push_back(p);};
  // vorn: angeschnitten und unscharf
  stell(-.70f,-1.72f,2,.12f,1.f,false,0,1);stell(.80f,-1.62f,1,-.10f,1.f,false,2,1);stell(-1.22f,-.92f,8,.05f,1.f,false,4,1);stell(1.34f,-1.42f,5,-.1f,1.f,true,0,1);
  // neben und vor ihm, eine Lücke bleibt frei
  stell(-1.02f,-.10f,7,.10f,1.f,false,0,1);stell(1.02f,.42f,3,-.12f,1.f,false,2,1);stell(-1.62f,.55f,0,.1f,1.f,false,6,1);stell(1.72f,.62f,11,-.06f,1.f,false,4,1);stell(-.52f,1.18f,10,.05f,1.f,false,2,1);stell(.62f,1.32f,6,0,1.f,false,0,1);
  stell(.10f,1.95f,13,.02f,1.f,false,0,1);stell(-.42f,1.98f,4,-.08f,1.f,false,4,1);stell(-1.25f,1.35f,12,.1f,1.f,false,2,1);stell(1.38f,1.50f,14,-.1f,1.f,false,6,1); // Paar: sein Arm um ihre Schulter
  size_t fest=P_.size();auto frei=[&](float x,float y,float d){for(auto&p:P_)if((p.p.x-x)*(p.p.x-x)+(p.p.y-y)*(p.p.y-y)<d*d)return false;return true;};int wl=0;(void)fest;
  auto fuell=[&](float x0,float x1,float y0,float y1,int n,float d){for(int g=0,k=0;g<6000&&k<n;g++){float x=r.r(x0,x1),y=r.r(y0,y1);if(fabsf(x)<.60f&&y>-1.9f&&y<.9f)continue;if(y<-1.2f&&y>-3.4f&&fabsf(x)<.42f)continue;if(x>.3f&&x<1.7f&&fabsf(y+.02f+.416f*x)<.48f)continue; // Weg des Seitenlichts
      if(!frei(x,y,d))continue;int w;int tr=0;do{w=(int)(r.u()*16)%16;bool nah=false;for(auto&p:P_)if(p.wer==w&&(p.p.x-x)*(p.p.x-x)+(p.p.y-y)*(p.p.y-y)<2.6f)nah=true;if(!nah)break;}while(++tr<30);if(w==13)w=0;wl=w;stell(x,y,w,r.r(-.2f,.2f),r.r(.95f,1.05f),r.u()<.5f,2.f*(int)(r.u()*5),y<-.9f?3:y<2.6f?3:y<5?6:14);k++;}};
  fuell(-2.9f,2.9f,-.9f,2.8f,16,.60f);fuell(-4.6f,4.6f,2.6f,7.6f,58,.60f);fuell(-3.6f,3.6f,-4.0f,-1.2f,18,.66f);
  // wer in den vorderen Reihen in den Nachbarn hineintanzt, rückt eine Handbreit weg
  auto rueck=[&](int w,float x,float y,float dx,float dy){for(auto&p:P_)if(p.wer==w&&fabsf(p.p.x-x)<.02f&&fabsf(p.p.y-y)<.02f){p.p.x+=dx;p.p.y+=dy;}};rueck(9,-1.87f,1.18f,-.19f,-.05f);rueck(11,1.72f,.62f,.14f,0);rueck(5,1.34f,-1.42f,.09f,0);rueck(6,-1.76f,-.44f,-.09f,.03f);
  fprintf(stderr,"Menge: %zu Leute\n",P_.size());}
// Hände verteilen: oben Gun Fingers 40 %, Faust 25 %, offen 25 %, nur Zeigefinger 10 %, und wer nebeneinander steht, hält sie verschieden
void haende(){struct Hd{int p,s;f3 o;int f;bool fest;};std::vector<Hd> h;for(size_t k=0;k<P_.size();k++){Platz&p=P_[k];const Mensch&m=M_[p.wer];float c=cosf(p.dreh),s=sinf(p.dreh);for(int g=0;g<2;g++){int oben=0;f3 o=V(0,0,0);for(int e=0;e<8;e++){f3 q=m.gelenk(e*.5f+p.versatz,g);oben+=q.z>m.schulter.z+.06f;o+=q/8.f;}
      p.hand[g]=p.wer==13&&g==0?2:o.z>m.schulter.z-.36f?1:4;if(oben<1)continue;o*=p.s;if(p.spiegel)o.x=-o.x;h.push_back({(int)k,g,p.p+V(o.x*c-o.y*s,o.x*s+o.y*c,o.z),0,(p.wer==11&&g==0)});}}
  std::sort(h.begin(),h.end(),[](const Hd&a,const Hd&b){return a.o.y<b.o.y;});const float soll[4]={.40f,.25f,.25f,.10f};float n[4]={0,0,0,0};
  auto nah=[&](const Hd&a,const Hd&b){if(a.p==b.p)return 3.f;float dx=a.o.x-b.o.x,dy=(a.o.y-b.o.y)*.6f,d=sqrtf(dx*dx+dy*dy);return d<.95f?(std::min(a.o.y,b.o.y)<2.6f?9:3)*(1.05f-d):0.f;};
  for(size_t i=0;i<h.size();i++){int b=h[i].fest?2:-1;float bk=1e9;if(b<0)for(int f=0;f<4;f++){float k=(n[f]+1-soll[f]*(i+1))*1.f;for(size_t j=0;j<i;j++)if(h[j].f==f)k+=nah(h[i],h[j]);if(k<bk){bk=k;b=f;}}h[i].f=b;n[b]++;}
  // tauschen, bis Nachbarn sich unterscheiden (abkühlend, damit es nicht hängen bleibt)
  Rng r(5);auto last=[&](size_t i,int f){float k=0;for(size_t j=0;j<h.size();j++)if(j!=i&&h[j].f==f)k+=nah(h[i],h[j]);return k;};if(h.size()>1)for(int z=0;z<300000;z++){float T=.8f*powf(1-z/300000.f,2)+1e-4f;size_t a=r.next()%h.size(),b=r.next()%h.size();int fa=h[a].f,fb=h[b].f;if(fa==fb||h[a].fest||h[b].fest)continue;float v=last(a,fa)+last(b,fb);h[a].f=fb;h[b].f=fa;float d=last(a,fb)+last(b,fa)-v;if(d>0&&r.u()>expf(-d/T)){h[a].f=fa;h[b].f=fb;}}
  int gl=0;for(size_t i=0;i<h.size();i++){P_[h[i].p].hand[h[i].s]=h[i].f;for(size_t j=0;j<i;j++)gl+=h[i].f==h[j].f&&nah(h[i],h[j])>0;}fprintf(stderr,"Hände oben: %zu, davon %.0f %.0f %.0f %.0f, gleiche Nachbarn: %d\n",h.size(),n[0],n[1],n[2],n[3],gl);}
// ---------------------------------------------------------------- Halle
void kasten(Mesh&m,f3 a,f3 b,uint32_t mat){f3 p[8];for(int i=0;i<8;i++)p[i]=V(i&1?b.x:a.x,i&2?b.y:a.y,i&4?b.z:a.z);int q[6][4]={{0,2,3,1},{4,5,7,6},{0,1,5,4},{2,6,7,3},{0,4,6,2},{1,3,7,5}};for(auto&f:q)m.quad(p[f[0]],p[f[1]],p[f[2]],p[f[3]],mat);}
void stab(Mesh&m,f3 a,f3 b,float r,uint32_t mat,int n=8){f3 d=simd_normalize(b-a),u=simd_normalize(simd_cross(d,fabsf(d.z)>.9f?V(1,0,0):V(0,0,1))),v=simd_cross(d,u);uint32_t o=m.v.size();for(int e=0;e<2;e++)for(int k=0;k<n;k++){float w=6.28318f*k/n;f3 q=u*cosf(w)+v*sinf(w);m.v.push_back(mkv((e?b:a)+q*r,q,f2{0,0},mat));}for(int k=0;k<n;k++){uint32_t x=o+k,y=o+(k+1)%n;m.tri(x,y,y+n);m.tri(x,y+n,x+n);}}
const f3 SEITE=V(3.05f,-1.30f,2.75f),ZIEL=V(-.03f,-.02f,.80f); // schmales Seitenlicht über die Köpfe hinweg auf seinen Rücken
struct Blinder{f3 p,n;};std::vector<Blinder> BL;struct Strahler{f3 p;float ph,sp;};std::vector<Strahler> ST;
void kulisse(Mesh&m){aufstellung();const float YE=11.5f,XE=7.2f,ZD=5.2f;m.quad(V(-9,-8,BO),V(9,-8,BO),V(9,YE,BO),V(-9,YE,BO),MA.putz);m.quad(V(-9,YE,BO),V(9,YE,BO),V(9,YE,ZD+1),V(-9,YE,ZD+1),MA.beton);for(int s=-1;s<=1;s+=2)m.quad(V(s*XE,-8,BO),V(s*XE,YE,BO),V(s*XE,YE,ZD+1),V(s*XE,-8,ZD+1),MA.beton);m.quad(V(-9,-8,ZD+.9f),V(9,-8,ZD+.9f),V(9,YE,ZD+.9f),V(-9,YE,ZD+.9f),MA.schwarz);
  // Stützen und Fachwerkbinder
  for(float y:{-1.5f,2.6f,6.7f,10.8f}){for(int s=-1;s<=1;s+=2){float x=s*5.1f;kasten(m,V(x-.10f,y-.012f,BO),V(x+.10f,y+.012f,ZD),MA.stahl);for(int e=-1;e<=1;e+=2)kasten(m,V(x-.10f,y+e*.10f-.008f,BO),V(x+.10f,y+e*.10f+.008f,ZD),MA.stahl);}
    stab(m,V(-XE,y,ZD-.55f),V(XE,y,ZD-.55f),.045f,MA.stahl);for(int s=-1;s<=1;s+=2)stab(m,V(s*XE,y,ZD-.25f),V(0,y,ZD+.75f),.05f,MA.stahl);for(int k=0;k<10;k++){float x0=-XE+k*1.44f,x1=x0+.72f,x2=x0+1.44f;auto h=[&](float x){return ZD+.75f-fabsf(x)/XE;};stab(m,V(x0,y,ZD-.55f),V(x1,y,h(x1)),.025f,MA.stahl,6);stab(m,V(x1,y,h(x1)),V(x2,y,ZD-.55f),.025f,MA.stahl,6);}}
  for(float x:{-4.2f,-2.1f,0.f,2.1f,4.2f})kasten(m,V(x-.04f,-8,ZD+.62f-fabsf(x)/XE),V(x+.04f,YE,ZD+.74f-fabsf(x)/XE),MA.stahl);
  // Kabelkanal und Rohre an der Decke
  stab(m,V(-3.1f,-8,ZD-.7f),V(-3.1f,YE,ZD-.7f),.16f,MA.stahl,14);stab(m,V(3.7f,-8,ZD-.85f),V(3.7f,YE,ZD-.85f),.05f,MA.stahl);
  // Lichttraverse mit Verstrebung, tief gehängt
  auto trav=[&](float y,float z,float x0,float x1){const float g=.145f;for(int a=-1;a<=1;a+=2)for(int b=-1;b<=1;b+=2)stab(m,V(x0,y+a*g,z+b*g),V(x1,y+a*g,z+b*g),.025f,MA.stahl);int n=(x1-x0)/.29f;for(int k=0;k<n;k++){float a=x0+k*.29f,b=a+.29f;float s=k&1?1:-1;stab(m,V(a,y-g,z-s*g),V(b,y-g,z+s*g),.010f,MA.stahl,5);stab(m,V(a,y+g,z+s*g),V(b,y+g,z-s*g),.010f,MA.stahl,5);stab(m,V(a,y-s*g,z-g),V(b,y+s*g,z-g),.010f,MA.stahl,5);}for(float x=x0+.8f;x<x1;x+=2.9f)stab(m,V(x,y,z),V(x,y,ZD+.5f),.008f,MA.schwarz,5);};
  trav(8.3f,3.05f,-4.7f,4.7f);trav(5.2f,3.9f,-4.7f,4.7f);
  // Blinder: Kästen mit je acht Lampen, tief unter der Traverse
  for(float x:{-3.5f,-1.25f,1.15f,3.4f}){f3 p=V(x,8.05f,2.42f+.06f*sinf(x*3)),n=simd_normalize(V(-x*.06f,-1,-.16f));kasten(m,p+V(-.17f,.05f,-.31f),p+V(.17f,.16f,.31f),MA.kiste);stab(m,p+V(-.2f,.1f,0),p+V(-.2f,.1f,.55f),.01f,MA.stahl);stab(m,p+V(.2f,.1f,0),p+V(.2f,.1f,.55f),.01f,MA.stahl);BL.push_back({p,n});}
  int k=0;for(float x:{-4.1f,-2.6f,-.9f,.7f,2.4f,4.0f}){f3 p=V(x,k&1?5.2f:8.3f,k&1?3.62f:2.78f);kasten(m,p+V(-.12f,-.10f,.02f),p+V(.12f,.12f,.26f),MA.kiste);ST.push_back({p,k*1.9f,(k&1)?1.f:-1.f});k++;}
  // Bühne, Pult mit Geräten, Boxentürme
  kasten(m,V(-5,8.9f,BO),V(5,11.4f,.35f),MA.kiste);kasten(m,V(-1.1f,9.1f,.35f),V(1.1f,9.75f,1.32f),MA.kiste);kasten(m,V(-.95f,9.2f,1.32f),V(-.55f,9.6f,1.44f),MA.kiste);kasten(m,V(-.45f,9.2f,1.32f),V(-.05f,9.6f,1.52f),MA.kiste);kasten(m,V(.1f,9.2f,1.32f),V(.5f,9.6f,1.44f),MA.kiste);
  for(int s=-1;s<=1;s+=2){float x=s*3.95f;for(int r=0;r<2;r++)for(int c=0;c<2;c++)kasten(m,V(x-.62f+c*.63f,8.25f+.02f*c,BO+r*.62f),V(x-.01f+c*.63f,9.0f,BO+.60f+r*.62f),MA.kiste);for(int r=0;r<3;r++){float z=BO+1.26f+r*.52f;kasten(m,V(x-.46f,8.35f+.03f*r,z),V(x+.46f,9.0f,z+.50f),MA.kiste);}kasten(m,V(x-.25f,8.42f,BO+2.84f),V(x+.25f,8.9f,BO+3.12f),MA.kiste);}
  // Fahnen vor dem Seitenlicht: ein schmaler Schlitz, damit es nur ihn trifft
  {f3 d=simd_normalize(ZIEL-SEITE),u=simd_normalize(simd_cross(d,V(0,0,1))),w=simd_cross(u,d),c=SEITE+d*.70f;const float a=.046f,b=.082f,R=.9f;auto F=[&](float x0,float x1,float y0,float y1){m.quad(c+u*x0+w*y0,c+u*x1+w*y0,c+u*x1+w*y1,c+u*x0+w*y1,MA.schwarz);};F(-R,-a,-R,R);F(a,R,-R,R);F(-a,a,-R,-.033f);F(-a,a,b,R);
    for(int e=-1;e<=1;e+=2){f3 h=c-d*.80f;m.quad(c+u*(e*R)-w*R,c+u*(e*R)+w*R,h+u*(e*R)+w*R,h+u*(e*R)-w*R,MA.schwarz);m.quad(c+w*(e*R)-u*R,c+w*(e*R)+u*R,h+w*(e*R)+u*R,h+w*(e*R)-u*R,MA.schwarz);}} // seitlich zu, sonst trifft Streulicht Arme weit rechts
  halle=m;}
// ---------------------------------------------------------------- Licht. Atmet mit der Bassdrum: höchstens zwei Hübe je Takt
float puls(double t,const Audio*A){return .54f+.66f*kickAt(t)+(A?.18f*A->subAt(t):.09f);}
const bool SCHAU=getenv("SCHAU")!=nullptr; // Musterung: alle sechzehn nebeneinander (Einstellung 47 bis 50) in hellem Licht, ohne Nebel
Cam kamera(int s,float x,double t,bool hoch){Cam c;float kk=kickAt(t);if(s>=47){float m=(s-47)*2.8f+20;c.p=V(m,-3.6f,.75f);c.t=V(m,0,.45f);c.fov=34;c.roll=0;c.ap=.002f;c.focus=3.5f;return c;}if(s==46){float u=x/3.5f;c.p=V(.55f-.35f*u,-4.7f+.35f*u,2.52f+.10f*u);c.t=V(.10f,1.3f,.93f);c.fov=33;c.roll=.012f*sinf(x*.8f);c.focus=simd_length(c.p-V(0,0,.7f));c.ap=.010f;f3 j=V(nz(t*.9f,1),0,nz(t*.8f,2))*.010f+V(nz(t*19,6),0,nz(t*19,7))*.012f*kk;c.p+=j;c.t+=j*.4f;}
  else{float u=x/3.5f;c.p=V(.26f-.16f*u,-2.86f+.34f*u,.98f-.03f*u);c.t=V(-.02f+.02f*u,0,.78f);c.fov=31;c.roll=-.02f+.022f*nz(t*.6f,3);c.ap=.020f;c.focus=simd_length(c.p-V(0,-.05f,.8f));f3 j=V(nz(t*1.1f,1),0,nz(t*1.0f,2))*.016f+V(nz(t*8.3f,6),nz(t*7.7f,8)*.5f,nz(t*9.1f,7))*(.006f+.030f*kk);c.p+=j;c.t+=j*.55f+V(nz(t*.8f,11),0,nz(t*.9f,12))*.025f;c.roll+=.020f*kk*nz(t*7,10);}
  if(hoch)c.fov=2*atanf(tanf(c.fov*M_PI/360)*1.35f)*180/M_PI;return c;}
void licht(const Licht&L,int s,float,double t,const Audio&A){if(SCHAU){float m=s>=47?(s-47)*2.8f+20:0;L(V(m-3,-5,3.5f),V(m,0,.6f),.5f,.5f,V(1,1,1)*110.f);L(V(m+4,3,2.5f),V(m,0,.6f),.4f,.4f,V(1,1,1)*70.f);return;}float k=puls(t,&A);const f3 weg=V(0,0,-50),wz=V(0,0,-60),nix=V(0,0,0);for(int i=0;i<3;i++)L(weg,wz,.01f,.01f,nix); // die ersten drei Plätze sind im Shader für das Fenster gefärbt
  L(V(0,7.9f,2.45f),V(0,0,.7f),4.2f,.22f,V(1,1,1)*(5.5f*k));L(V(.3f,5.0f,3.9f),V(0,0,.6f),.9f,.15f,V(1,1,1)*(14.f*k));
  L(SEITE,ZIEL,.030f,.030f,V(1,1,1)*(16500.f*(.8f+.2f*k)));(void)s;}
void dinge(Mesh&m,int s,float x,double,const Motion&,Phone&){if(M_.empty()){std::vector<Mensch> h(1);if(!ladeMenge(M_,h[0]))exit(1);H_=h;haende();}std::vector<Platz> P;if(s>=47){P=P_;std::vector<Platz> q;for(int w=0;w<16;w++)for(auto&p:P)if(p.wer==w){Platz z=p;z.p=V(20-1.05f+(w%4)*.70f+(w/4)*2.8f,0,BO);z.dreh=3.14159f;z.grob=1;z.versatz=0;z.spiegel=false;q.push_back(z);break;}P=q;}else for(auto&p:P_){ // nur wer im Bild steht oder knapp daneben (wirft noch Schatten in den Dunst)
    float X=fabsf(p.p.x-.15f),Y=p.p.y;if(s==45?(Y>-1.9f&&Y<6.2f&&X<.50f*(Y+2.9f)+.75f):X<.54f*(Y+4.7f)+.85f)P.push_back(p);}stelle(m,M_,P,x);
  Platz h;h.p=V(0,0,BO);h.dreh=3.14159265f;h.s=1;h.spiegel=false;h.wer=0;h.versatz=0;h.grob=1;h.haar=0;for(auto&q:h.mat)q=MA.hose;h.mat[R_BUND]=MA.bund;stelle(m,H_,{h},x);menge=m;}

}
extern size_t SCHOPF_V,SCHOPF_I,SCHOPF_N;extern int SCHOPF_S;
namespace{
m4 matrix(const Cam&c){f3 z=simd_normalize(c.p-c.t),x=simd_normalize(simd_cross(V(0,.02f,1),z));if(fabsf(z.z)>.62f)x=simd_normalize(simd_cross(V(0,1,0),z));f3 y=simd_cross(z,x);f3 X=x*cosf(c.roll)+y*sinf(c.roll),Y=y*cosf(c.roll)-x*sinf(c.roll);m4 m;m.columns[0]=simd_make_float4(X,0);m.columns[1]=simd_make_float4(Y,0);m.columns[2]=simd_make_float4(z,0);m.columns[3]=simd_make_float4(c.p,1);return m;} // wie mat() in regie.h
// Alles, was Schatten in den Dunst wirft, liegt schon im Eckenpuffer des Hauptbilds: Haut ab 0, dann Haare, Menge, Sturmhaube (nur mit MASKE), Halle, Körner.
// main.mm hängt die Sturmhaube hinter die Menge: deren Anfang darum am Inhalt suchen, nicht abzählen. Falsch abgezählt zeigten die Dreiecke der Menge im Dunst
// auf fremde Ecken, das gab gerade Stangen zwischen Hand und Schulter und einen schwarzen Kasten. Unter der Haube zählt sie statt der Haare.
void nebelnetz(const Motion&mo,const Vtx*v,const uint32_t*ix,uint32_t base,size_t g0,size_t g){const Vtx*a=v-base;const Body&B=*mo.B;const size_t nk=B.p.size(),vh=base-halle.v.size(),nm=menge.v.size();const int S=SCHOPF_S;nebV=base+g*4;
  auto passt=[&](size_t o){for(size_t k:{(size_t)0,nm/3,nm/2,nm-1})if(memcmp(a[o+k].p,menge.v[k].p,12))return false;return true;};size_t vm=vh-nm;if(nm){while(vm>nk&&!passt(vm))vm--;if(!passt(vm)){fprintf(stderr,"Nebel: Menge nicht gefunden\n");exit(1);}}
  const size_t haube=vm+nm;const uint32_t*he=ix-halle.i.size(),*h0=he;while(haube<vh&&h0[-1]>=haube&&h0[-1]<vh)h0--;const size_t nHaube=he-h0,nh=nHaube?0:SCHOPF_N/2*(S/8)*2;nebI=B.i.size()+nh*3+nHaube+menge.i.size()+halle.i.size()+(g-g0)*3;NEB.platz(nebV,nebI);pfor(64,[&](size_t s){for(size_t i=nebV*s/64;i<nebV*(s+1)/64;i++)NEB.v[i]={a[i].p[0],a[i].p[1],a[i].p[2]};});
  uint32_t*o=NEB.i;memcpy(o,B.i.data(),B.i.size()*4);o+=B.i.size();memcpy(o,h0,nHaube*4);o+=nHaube;for(size_t k=0;nh&&k+1<SCHOPF_N;k+=2)for(int j=0;j<S;j+=8){uint32_t x=nk+SCHOPF_V+(k*(S+1)+j)*3,y=x+24;for(uint32_t z:{x,x+1,y+1,x,y+1,y})*o++=z;}for(auto k:menge.i)*o++=k+(uint32_t)vm;for(auto k:halle.i)*o++=k+(uint32_t)vh;pfor(64,[&](size_t s){for(size_t n=g-g0,k=n*s/64;k<n*(s+1)/64;k++){uint32_t b=base+(g0+k)*4;uint32_t*q=o+k*3;q[0]=b;q[1]=b+1;q[2]=b+2;}});}
// ---------------------------------------------------------------- Mandy (schwarz) und Charly (weiß) auf seiner Haut
// Jedes Korn sitzt an einem festen Platz auf der Haut (Dreieck und Lage darin) und fährt mit ihr mit. Wem der Platz gehört, sagen die Zungen: beide Stoffe
// brechen aus Wirbelsäule und Nacken und greifen in je sechs ungleich langen, ausgefransten Zungen nach außen, schwarz und weiß verzahnt, dazwischen bleibt Haut.
struct Nah{uint8_t j[4];float s[4],d[4];};                              // die vier nächsten Zungen: Weg an ihr entlang, Abstand quer dazu (mit Seite)
struct Ort{uint32_t t;float a,b,deck;int st;float sd;Nah z;};           // Dreieck, Lage, Deckung 0..1, nächster Stachel, Abstand dazu
struct Stachel{uint32_t t;float a,b;f3 q;Nah z;};
std::vector<Ort> OR;std::vector<Stachel> SA;
uint32_t hs(uint32_t x){x^=x>>16;x*=0x7feb352dU;x^=x>>15;x*=0x846ca68bU;x^=x>>16;return x;}
const f3 MITTE=V(-.012f,.07f,1.325f);
// Lage am Arm in Ruhe: Weg ab Schulter in m und Winkel um den Arm. false: Rumpf
bool amArm(f3 q,float&l,float&w){f3 p=V(fabsf(q.x),q.y,q.z);const f3 A=V(.165f,.015f,1.435f),B=V(.385f,-.065f,1.262f),C=V(.555f,-.275f,1.045f);f3 u=B-A,v=C-B;float lu=simd_length(u),lv=simd_length(v);u/=lu;v/=lv;float s=simd_dot(p-A,u),t=simd_dot(p-B,v);if(s<-.02f||p.x<.135f)return false;f3 d,e;if(t>0&&s>lu*.8f){l=lu+t;d=p-B-v*t;e=v;}else{l=s;d=p-A-u*s;e=u;}if(simd_length(d)>.085f)return false;f3 n1=simd_normalize(simd_cross(e,V(0,0,1))),n2=simd_cross(e,n1);w=atan2f(simd_dot(d,n2),simd_dot(d,n1))*(q.x<0?-1:1);return true;}
// Bereich, in den die Zungen reichen: Rücken, Schultern, Nacken, Oberarme und Seiten
float deckung(f3 q,f3 n){float l,w,D;if(!amArm(q,l,w)){float un=1.120f+.115f*vnoise(q*13.f)+.040f*vnoise(q*41.f);if(q.z<un)return 0;} /* unten ausgefranst über dem Bund, sonst liest es sich als Hemd */if(q.z>1.60f&&q.y<-.02f)return 0; // unter dem Hosenbund und im Gesicht nichts
  if(q.z>1.66f)return 0;if(amArm(q,l,w))D=.62f+l*1.05f;else{f3 d=q-MITTE;D=sqrtf(d.x*d.x*.9f+d.z*d.z*(d.z>0?.50f:1.0f))/.46f;if(n.y<-.25f)D+=(-.25f-n.y)*.8f;}return sstep(1.12f,.88f,D+.30f*(vnoise(q*9.f+3.1f)-.5f));}
// ---- Zungen. c: 1 Charly, 0 Mandy; Punkte in Ruhehaltung (links ist +x), sie werden auf die Haut gesetzt; b: größte Breite in m
struct Zunge{int c;float b;std::vector<f3> p;std::vector<float> l;};std::vector<Zunge> ZU;
void zungen(const Body&B){auto arm=[](int s,float u,f3 ab){const f3 A=V(.165f,.015f,1.435f),E=V(.385f,-.065f,1.262f);f3 q=mixf3(A,E,u)+ab;return V(q.x*s,q.y,q.z);};auto z=[&](int c,float b,std::vector<f3> k){Zunge Z{c,std::min(b*1.16f,.068f),{},{}};const int n=k.size();for(int i=0;i+1<n;i++)for(int e=0;e<6+(i+2==n);e++){float u=e/6.f,u2=u*u,u3=u2*u;f3 q=(k[std::max(i-1,0)]*(-u+2*u2-u3)+k[i]*(2-5*u2+3*u3)+k[i+1]*(u+4*u2-3*u3)+k[std::min(i+2,n-1)]*(u3-u2))*.5f;float bd=9;f3 h=q;for(auto&v:B.rest){float d=simd_length_squared(v-q);if(d<bd){bd=d;h=v;}}Z.p.push_back(h);}
    Z.l.push_back(0);for(size_t i=1;i<Z.p.size();i++)Z.l.push_back(Z.l.back()+simd_length(Z.p[i]-Z.p[i-1]));ZU.push_back(Z);};const float R=.13f;
  // links im Bild
  z(0,.052f,{V(.004f,.06f,1.575f),V(.045f,.06f,1.520f),V(.105f,.05f,1.488f),V(.165f,.03f,1.475f),arm(1,.32f,V(0,.035f,.045f)),arm(1,.78f,V(0,.03f,.05f))});
  z(1,.058f,{V(-.006f,.09f,1.475f),V(.050f,R,1.462f),V(.105f,R,1.418f),V(.150f,.10f,1.408f),arm(1,.30f,V(0,.07f,-.005f)),arm(1,1.02f,V(.0f,.06f,.0f))});
  z(0,.064f,{V(.006f,R,1.405f),V(.055f,R,1.392f),V(.105f,R,1.352f),V(.140f,R,1.302f),V(.175f,.05f,1.262f)});
  z(1,.046f,{V(-.004f,R,1.342f),V(.040f,R,1.322f),V(.082f,R,1.282f),V(.100f,R,1.232f)});
  z(0,.055f,{V(.002f,R,1.262f),V(.038f,R,1.222f),V(.092f,R,1.192f),V(.140f,.09f,1.182f),V(.170f,.01f,1.205f)});
  z(1,.050f,{V(.006f,R,1.198f),V(.042f,R,1.150f),V(.100f,R,1.128f),V(.150f,.06f,1.118f)});
  // rechts im Bild, dort trifft das Seitenlicht: mehr Schwarz, sonst wird die helle Seite zum Strich
  z(1,.046f,{V(-.008f,.06f,1.590f),V(-.042f,.06f,1.535f),V(-.080f,.06f,1.500f),V(-.115f,.05f,1.490f)});
  z(0,.060f,{V(.0f,.09f,1.505f),V(-.055f,.11f,1.468f),V(-.110f,R,1.440f),V(-.160f,.09f,1.402f),arm(-1,.42f,V(0,.065f,-.01f)),arm(-1,.95f,V(0,.065f,0))});
  z(1,.054f,{V(-.004f,R,1.432f),V(-.045f,R,1.402f),V(-.092f,R,1.385f),V(-.135f,R,1.350f)});
  z(0,.060f,{V(.0f,R,1.372f),V(-.040f,R,1.336f),V(-.092f,R,1.318f),V(-.142f,R,1.282f),V(-.176f,.03f,1.240f)});
  z(1,.052f,{V(.004f,R,1.292f),V(-.030f,R,1.252f),V(-.078f,R,1.242f),V(-.118f,R,1.205f),V(-.158f,.07f,1.195f)});
  z(0,.060f,{V(-.002f,R,1.232f),V(-.040f,R,1.188f),V(-.080f,R,1.150f),V(-.120f,.09f,1.118f),V(-.152f,.05f,1.128f)});}
Nah nahe(f3 q){Nah o;float bd[4]={9,9,9,9};for(int e=0;e<4;e++){o.j[e]=0;o.s[e]=9;o.d[e]=9;}for(size_t j=0;j<ZU.size();j++){const Zunge&Z=ZU[j];float b=9,s=0,sg=1;for(size_t i=0;i+1<Z.p.size();i++){f3 a=Z.p[i],u=Z.p[i+1]-a,w=q-a;float L=simd_length_squared(u)+1e-9f,h=std::clamp(simd_dot(w,u)/L,0.f,1.f);f3 r=w-u*h;float d=simd_length_squared(r);if(d<b){b=d;s=Z.l[i]+h*sqrtf(L);sg=simd_dot(simd_cross(u,r),V(0,1,0))<0?-1:1;}}
    b=sqrtf(b);for(int e=0;e<4;e++)if(b<bd[e]){for(int g=3;g>e;g--){bd[g]=bd[g-1];o.j[g]=o.j[g-1];o.s[g]=o.s[g-1];o.d[g]=o.d[g-1];}bd[e]=b;o.j[e]=j;o.s[e]=s;o.d[e]=b*sg;break;}}return o;}
struct Haut{const Motion&mo;const Body&B;Haut(const Motion&m):mo(m),B(*m.B){}
  void jetzt(uint32_t t,float a,float b,f3&p,f3&n)const{uint32_t i=B.i[t*3],j=B.i[t*3+1],k=B.i[t*3+2];float c=1-a-b;p=(B.p[i]+mo.D[i])*c+(B.p[j]+mo.D[j])*a+(B.p[k]+mo.D[k])*b;n=simd_normalize(mo.Nk[i]*c+mo.Nk[j]*a+mo.Nk[k]*b);}
  void damals(float x,uint32_t t,float a,float b,f3&p,f3&n)const{int k=0;const int K=mo.K;while(k<K-2&&mo.kt[k+1]<=x)k++;float u=std::clamp((x-mo.kt[k])/(mo.kt[k+1]-mo.kt[k]),0.f,1.f),u2=u*u,u3=u2*u;float w[4]={.5f*(-u+2*u2-u3),.5f*(2-5*u2+3*u3),.5f*(u+4*u2-3*u3),.5f*(u3-u2)};int f[4]={std::max(k-1,0),k,k+1,std::min(k+2,K-1)};const size_t N=B.p.size();f3 q[3];for(int e=0;e<3;e++){uint32_t v=B.i[t*3+e];f3 d=V(0,0,0);for(int g=0;g<4;g++){const int16_t*z=&mo.ks[((size_t)f[g]*N+v)*3];d+=V(z[0],z[1],z[2])*w[g];}q[e]=B.p[v]+d*mo.skala;}p=q[0]*(1-a-b)+q[1]*a+q[2]*b;n=simd_normalize(simd_cross(q[1]-q[0],q[2]-q[0]));}
  f3 ruhe(uint32_t t,float a,float b)const{return B.rest[B.i[t*3]]*(1-a-b)+B.rest[B.i[t*3+1]]*a+B.rest[B.i[t*3+2]]*b;}};
void orte(const Body&B){zungen(B);const size_t T=B.i.size()/3;std::vector<float> g(T),fl(T);pfor(64,[&](size_t s){for(size_t t=T*s/64;t<T*(s+1)/64;t++){f3 a=B.rest[B.i[t*3]],b=B.rest[B.i[t*3+1]],c=B.rest[B.i[t*3+2]],n=simd_cross(b-a,c-a);float F=simd_length(n)*.5f;f3 m=(a+b+c)/3.f;float d=deckung(m,n/(2*F+1e-12f));g[t]=F*d;fl[t]=d;}});
  double S=0;std::vector<double> cu(T);double FL=0;for(size_t t=0;t<T;t++){S+=g[t];cu[t]=S;if(fl[t]>.5f)FL+=g[t];}Rng r(91);const size_t N=getenv("KORN")?atoi(getenv("KORN")):2600000;OR.resize(N);
  auto wahl=[&](double u){return (uint32_t)std::min(T-1,(size_t)(std::lower_bound(cu.begin(),cu.end(),u*S)-cu.begin()));};
  // Stachelorte: zufällig, aber mit Mindestabstand
  for(int k=0;k<40000&&SA.size()<1500;k++){Stachel s;s.t=wahl(r.u());if(fl[s.t]<.6f)continue;s.a=r.u();s.b=r.u();if(s.a+s.b>1){s.a=1-s.a;s.b=1-s.b;}s.q=B.rest[B.i[s.t*3]];float ab=.021f+.013f*r.u();bool nah=false;for(auto&o:SA)if(simd_length_squared(o.q-s.q)<ab*ab){nah=true;break;}if(!nah){s.z=nahe(s.q);SA.push_back(s);}}
  pfor(64,[&](size_t s){Rng q(1000+s);for(size_t k=N*s/64;k<N*(s+1)/64;k++){Ort&o=OR[k];o.t=wahl((k+q.u())/(double)N);o.a=q.u();o.b=q.u();if(o.a+o.b>1){o.a=1-o.a;o.b=1-o.b;}o.deck=fl[o.t];f3 p=B.rest[B.i[o.t*3]];float bd=9;o.st=0;for(size_t e=0;e<SA.size();e++){float d=simd_length_squared(SA[e].q-p);if(d<bd){bd=d;o.st=e;}}o.sd=sqrtf(bd);o.z=nahe(B.rest[B.i[o.t*3]]*(1-o.a-o.b)+B.rest[B.i[o.t*3+1]]*o.a+B.rest[B.i[o.t*3+2]]*o.b);}});
  fprintf(stderr,"Körner: %zu Plätze auf %.3f m2, %zu Stacheln\n",N,S,SA.size());}
// Schläge der Einstellung: Bassdrum auf 0 und 2,5, Snare auf 1, 3 usw. (in Schlägen ab Beginn; der Takt davor zählt für fliegende Körner mit)
struct Hieb{float x,k;int n;};std::vector<Hieb> HI;
void hiebe(){if(HI.size())return;for(int bar=-2;bar<4;bar++){int z=bar*4;for(auto q:{std::pair<float,float>{0,1.f},{1,.62f},{2.5f,1.f},{3,.62f}})HI.push_back({(z+q.first)*(float)BEAT,q.second,(int)HI.size()});}}
// Stand der Zungen: jede Bassdrum schleudert sie in eine neue Länge und Breite, dabei gewinnt abwechselnd der eine und verliert der andere
struct Zst{float l[16],b[16];};
Zst zust(float x){Zst o;for(int j=0;j<16;j++){o.l[j]=.75f;o.b[j]=.9f;}float stoss=0;int nk=0;for(auto&h:HI)if(h.x<=x&&h.k>.9f){nk++;float d=x-h.x,e=1-expf(-d*13);stoss=expf(-d*4.5f)*e;for(size_t j=0;j<ZU.size();j++){float g=(nk&1)==ZU[j].c?1.f:-1.f;o.l[j]=mixf(o.l[j],.60f+.42f*h31(j,h.n,7)+.10f*g,e);o.b[j]=mixf(o.b[j],.94f+.18f*h31(j,h.n,8)+.09f*g,e);}}
  for(int j=0;j<16;j++){o.l[j]*=1+.16f*stoss;o.b[j]*=1+.12f*stoss;}return o;}
// Feld am Platz: >0 Charly, <0 Mandy, Betrag = Abstand von der Front; rand: m innerhalb (+) oder außerhalb (-) der nächsten Zunge
float feld(f3 q,const Nah&z,const Zst&S,float t,float&rand){float w1=vnoise(V(q.x*13,q.z*13,q.y*13+t*.8f))-.5f,w2=vnoise(V(q.x*34+7,q.z*34,q.y*34+t*1.5f))-.5f,w3=vnoise(V(q.x*13+31,q.z*13,q.y*13+t*.8f))-.5f,f1=vnoise(V(q.x*75,q.z*75,q.y*75+t*2.f))-.5f,f2=vnoise(V(q.x*190,q.z*190,q.y*190+t*2.f))-.5f;float e[2]={-1,-1};
  for(int k=0;k<4;k++){const int j=z.j[k];const Zunge&Z=ZU[j];float L=Z.l.back()*S.l[j],u=(z.s[k]+.050f*w3+.030f*f1)/L,d=z.d[k]+.034f*w1+.016f*w2+.007f*sinf(z.s[k]*38-t*5.f+j*2.1f);float h=.5f*Z.b*S.b[j]*std::min(1.f,.70f+1.4f*std::max(u,0.f))*(u<1?sqrtf(1-powf(std::max(u,0.f),2.2f)):0)*(1+.6f*w2);float g=h-fabsf(d);if(u>1)g=-(u-1)*L-fabsf(d);e[Z.c]=std::max(e[Z.c],g);}
  rand=std::max(e[0],e[1])+.020f*f1+.012f*f2;float f=(std::clamp(e[1],-.04f,.04f)-std::clamp(e[0],-.04f,.04f))/.016f+.8f*f1+.7f*f2;
  // Nester des anderen Stoffs, sie wandern und flackern
  float n=vnoise(V(q.x*46+3,q.z*46,q.y*46+t*3.1f))*.62f+vnoise(V(q.x*105,q.z*105+9,q.y*105+t*4.3f))*.38f;float um=sstep(.605f,.650f,n);return f*(1-2*um);}
size_t koerner(const Audio&A,int s,float x,double,const Motion&mo,Vtx*v,uint32_t*ix,uint32_t base,size_t maxG){if(SCHAU){nebelnetz(mo,v,ix,base,0,0);return 0;}hiebe();if(OR.empty())orte(*mo.B);const Haut H(mo);const float sub=A.subAt(DROP+8*BEAT+x),hat=A.hiAt(DROP+8*BEAT+x);
  float seit=9;Hieb hj{-9,0,0},hv{-9,0,0};for(auto&h:HI)if(h.x<=x){hv=hj;hj=h;seit=x-h.x;}const Zst Z=zust(x);
  struct G{f3 p;float s;uint32_t id;float dr;};const int CH=160;std::vector<std::vector<G>> out(CH*2);const size_t N=OR.size();
  // Stacheln dieses und des letzten Hiebs
  struct SZ{f3 p,n,q;float h;int c;};std::vector<SZ> sz(SA.size());pfor(16,[&](size_t c){for(size_t k=SA.size()*c/16;k<SA.size()*(c+1)/16;k++){const Stachel&a=SA[k];SZ&z=sz[k];H.jetzt(a.t,a.a,a.b,z.p,z.n);z.q=a.q;float rd,f=feld(a.q,a.z,Z,x,rd);z.c=f>.34f;float hh=0;for(const Hieb*h:{&hj,&hv}){float d=x-h->x-.025f*h31(k,h->n,4);if(d<0||h31(k,h->n,1)>.72f*(h->k>.9f?1.f:.7f))continue;float e=(1-expf(-d/.028f))*(.20f+1.0f*expf(-d*3.1f))*(h==&hv?expf(-seit*9):1.f);float r=h31(k,h->n,2);hh=std::max(hh,(.024f+.095f*r*r)*h->k*e);}
      z.h=rd>-.004f?hh*(1+.25f*sub):0;z.n=simd_normalize(z.n+V(h31(k,3,3)-.5f,h31(k,4,3)-.5f,h31(k,5,3)-.35f)*.55f+V(vnoise(V(x*3,k*1.7f,2))-.5f,0,vnoise(V(x*3,k*1.7f,6))-.5f)*.35f);}});
  pfor(CH,[&](size_t ch){auto&O=out[ch],&O2=out[CH+ch];O.reserve(N/CH);for(size_t k=N*ch/CH;k<N*(ch+1)/CH;k++){const Ort&o=OR[k];Rng r(hs((uint32_t)k*2u+77)+3);float u1=r.u(),u2=r.u(),u3=r.u(),u4=r.u();f3 q=H.ruhe(o.t,o.a,o.b);float rd,f=feld(q,o.z,Z,x,rd);const SZ&z=sz[o.st];const bool einzeln=u2*u4<.005f,spitz=z.h>.004f&&o.sd<.014f&&u2<.80f;if(!spitz&&!einzeln&&u2>1.15f*sstep(-.007f,.009f,rd))continue; // Rand reißt in einzelne Körner auf
      // jeder Platz gehört dem, der gerade darüber steht; an der Front mischen sich einzelne
      int c=f-.34f+.22f*(u4-.5f)>0; /* Schwarz gewinnt, Weiß bleibt als Adern: halb und halb sah er aus wie im Paillettenhemd */float F=fabsf(f);if(u1<.02f)c^=1;if(spitz)c=z.c;f3 p,n;H.jetzt(o.t,o.a,o.b,p,n);float gr;
      if(spitz){ // Stachel: Körner stehen auf wie Eisenspäne, unten breit, oben spitz
        float hu=1-sqrtf(1-u3),an=6.2832f*u4*7,R=.0125f*powf(1-hu,1.6f)*sqrtf(.15f+.85f*u1);f3 e1=simd_normalize(simd_cross(z.n,V(.3f,.5f,.8f))),e2=simd_cross(z.n,e1);p=z.p+z.n*(z.h*hu+.0015f)+(e1*cosf(an)+e2*sinf(an))*R;gr=r.r(.00055f,.00100f)*(1-.25f*hu);O2.push_back({p,gr,(uint32_t)k*2u+(uint32_t)c,0});continue;}
      else{ // Kruste: im Band flach, an der Front hoch
        if(u2>o.deck*1.3f)continue;float loch=vnoise(V(q.x*70,q.z*70,q.y*70+c*9))*.6f+vnoise(V(q.x*170,q.z*170,q.y*170+c*5))*.4f;if(loch>.560f-.05f*sub&&u1>.10f)continue;float wall=expf(-F*F*1.6f)*sstep(-.002f,.008f,rd);float hoch=(.0014f+.0170f*wall*(.45f+.9f*vnoise(V(q.x*50,q.z*50,q.y*50+x*2)))+.0022f*vnoise(q*90.f))*sstep(.05f,.7f,o.deck);float h=hoch*powf(u3,.75f)+.0003f;
        // Kick wirft die Körner hoch, sie fallen auf die Haut zurück, zittern im Bass und auf den Hats
        float v0=(.10f+.42f*u1*u1+(u2>.93f?.5f*u4:0))*hj.k,d=seit-.03f*u4;if(d>0){float T=2*v0/9.81f;if(d<T)h+=v0*d-4.9f*d*d;else{d-=T;float w=v0*.38f;T=2*w/9.81f;if(d<T)h+=w*d-4.9f*d*d;}}float ph=u1*7.3f+x*(6.f+5*u2);ph-=floorf(ph);h+=4*ph*(1-ph)*(.0004f+.0040f*u3*u3*u3)*sub;if(u4<.10f)h+=.010f*hat*u1*4*ph*(1-ph);
        p+=n*h;gr=c?r.r(.00055f,.00105f):r.r(.00060f,.00125f);float gg=r.u();if(gg<.04f)gr*=r.r(1.5f,2.6f);}
      O.push_back({p,gr,(uint32_t)k*2u+(uint32_t)c,0});}});
  // ---- was sich löst: bei jedem Hieb eine Wolke, dazu ein dünnes Rieseln. Luft bremst feine Körner schnell, sie hängen und glitzern im Gegenlicht
  {const size_t NF=49000;const int CF=96;std::vector<std::vector<G>> o2(CF);std::vector<Hieb> E;std::vector<Zst> ZE;for(auto&h:HI)if(h.x<=x&&h.x>x-1.9f)E.push_back(h);for(int k=-8;k<16;k++){float te=k*.25f;if(te<=x&&te>x-1.7f)E.push_back({te,-.22f,500+k});}for(auto&h:E)ZE.push_back(zust(h.x+.02f));
   pfor(CF*E.size(),[&](size_t job){int e=job/CF,cc=job%CF;const Hieb&h=E[e];size_t M=(size_t)(NF*fabsf(h.k));auto&O=o2[cc];std::vector<G> L;for(size_t i=M*cc/CF;i<M*(cc+1)/CF;i++){Rng r(hs((uint32_t)i*31u+(uint32_t)(h.n+40)*7919u)+9);const Ort&o=OR[r.next()%N];float te=h.x+(h.k>0?.035f*r.u():.25f*r.u()),d=x-te,leb=r.r(.30f,1.0f)+(r.u()<.12f?.8f:0.f);if(d<=0||d>leb||o.deck<.35f)continue;f3 p,n;H.damals(te,o.t,o.a,o.b,p,n);f3 q=H.ruhe(o.t,o.a,o.b);float rd,ff=feld(q,o.z,ZE[e],te,rd);if(rd<0)continue;float duese=vnoise(q*34.f+h.n*3.7f)*.65f+vnoise(q*80.f+h.n*1.3f)*.35f;if(h.k>0&&duese<.54f+.10f*std::min(fabsf(ff),1.f))continue;int c=ff>0;if(r.u()<.12f)c=1;float u=r.u(),tau=r.r(.10f,.42f);
        float v0=h.k>0?(.25f+(1.2f+9.f*sat(duese-.54f))*powf(u,1.6f)+(r.u()<.03f?1.8f:0))*h.k:.12f+.25f*u;f3 w=n*v0+r.dir()*(v0*.22f)+V(vnoise(q*22.f+h.n*5.f)-.5f,vnoise(q*22.f+9.f+h.n*5.f)-.5f,vnoise(q*22.f+21.f+h.n*5.f)-.2f)*(v0*.9f);float g=1-expf(-d/tau);p+=n*.004f+w*(tau*g)+V(0,0,-9.81f*tau)*((d-tau*g)*.55f);f3 f=p*3.2f+V(0,0,-x*.35f);p+=V(vnoise(f)-.5f,vnoise(f+17.f)-.5f,vnoise(f+41.f)-.4f)*(.30f*std::min(d,1.2f))+V(vnoise(p*13.f+x)-.5f,vnoise(p*13.f+5.f+x)-.5f,vnoise(p*13.f+8.f)-.5f)*(.05f*std::min(d,1.f));if(p.z<BO+.01f)continue;
        float gr=1.6f*r.r(.00040f,.00085f)*(r.u()<.06f?r.r(1.5f,2.6f):1.f)*sat((leb-d)*3.f);if(gr<1e-4f)continue;L.push_back({p,gr,(uint32_t)(i*64+e)*2u+(uint32_t)c,r.r(-9,9)*d});}static std::mutex mx[96];std::lock_guard<std::mutex> l(mx[cc]);O.insert(O.end(),L.begin(),L.end());});for(int c=0;c<CF;c++)out[CH+c].insert(out[CH+c].end(),o2[c].begin(),o2[c].end());}
  std::vector<size_t> of(CH*2+1,0);for(int k=0;k<CH*2;k++)of[k+1]=of[k]+out[k].size();const size_t tot=std::min(of[CH*2],maxG),kruste=std::min(of[CH],tot);
  pfor(CH*2,[&](size_t ch){size_t g=of[ch];for(auto&q:out[ch]){if(g>=tot)break;int c=q.id&1;Rng r(hs(q.id*3u+19)+5);f3 a=r.dir(),b=simd_normalize(simd_cross(a,r.dir())),d=simd_cross(a,b);if(q.dr!=0){f3 a2=a*cosf(q.dr)+b*sinf(q.dr);b=b*cosf(q.dr)-a*sinf(q.dr);a=a2;}float el=c?r.r(.8f,1.25f):r.r(1.f,2.2f);static const f3 e[4]={V(1,1,1),V(-1,-1,1),V(-1,1,-1),V(1,-1,-1)};float sh=r.u(),s2=r.u();for(int j=0;j<4;j++){f3 w=a*(e[j].x*el)+b*e[j].y+d*e[j].z;v[g*4+j]=mkv(q.p+w*q.s,simd_normalize(w),simd_make_float2(sh,s2),c&&s2<.26f?M_PC:M_PM,q.s);}static const uint8_t T[12]={0,1,2,0,2,3,0,3,1,1,3,2};for(int j=0;j<12;j++)ix[g*12+j]=base+(uint32_t)(g*4)+T[j];g++;}});(void)s;
  if(getenv("ZEIT")){double a[3]={0,0,0};for(size_t k=0;k<OR.size();k+=37){const Ort&o=OR[k];f3 q=H.ruhe(o.t,o.a,o.b);float l,w;if(q.z<1.08f||q.y<.02f||(amArm(q,l,w)&&l>.24f)||o.deck<.05f)continue;float rd,f=feld(q,o.z,Z,x,rd);a[rd<=0?2:f>0]+=1/o.deck;}double g=a[0]+a[1]+a[2];fprintf(stderr,"[Körner %.2fM, schwarz %.0f weiß %.0f Haut %.0f %%] ",tot/1e6,100*a[0]/g,100*a[1]/g,100*a[2]/g);}nebelnetz(mo,v,ix,base,kruste,tot);return tot;}
void nach(std::vector<float>&lum,int W,int H,const Cam&c,int s,float x,double t){if(getenv("HELL")||getenv("OHNENEBEL")||SCHAU)return;const float k=puls(t,nullptr);std::vector<NebelLampe> L;
  for(size_t b=0;b<BL.size();b++){const Blinder&q=BL[b];float kk=k*(.85f+.3f*vnoise(V(t*2,b*9.f,1)));L.push_back({simd_make_float4(q.p+q.n*.02f,.26f),simd_make_float4(q.n,.05f),simd_make_float4(11.f*kk,.75f,0,0)});}
  L.push_back({simd_make_float4(V(-.05f,8.6f,1.95f),.12f),simd_make_float4(simd_normalize(V(0,-1,-.14f)),.60f),simd_make_float4((s==46?36.f:40.f)*k,.95f,0,0)});
  for(auto&q:ST){f3 d=simd_normalize(V(.55f*sinf(t*.55f+q.ph)*q.sp,-1.f,-.42f+.20f*sinf(t*.42f+q.ph*2)));L.push_back({simd_make_float4(q.p+V(0,-.11f,0),.05f),simd_make_float4(d,cosf(.055f)),simd_make_float4(330.f*(.75f+.25f*k),cosf(.030f),60,0)});}
  L.push_back({simd_make_float4(SEITE,.03f),simd_make_float4(simd_normalize(ZIEL-SEITE),cosf(.135f)),simd_make_float4(9.f,cosf(.105f),0,0)});
  size_t gross=L.size();for(size_t b=0;b<BL.size();b++){const Blinder&q=BL[b];for(int e=0;e<8;e++)L.push_back({simd_make_float4(q.p+q.n*.04f+V((e&1?1:-1)*.082f,0,-.235f+.157f*(e>>1)),.060f),simd_make_float4(q.n,.0f),simd_make_float4(0,.8f,34.f*k,0)});}(void)gross;
  Cam c1=kamera(s,x+.4f/25,t+.4/25,H>W);std::vector<f4> N;if(!NEB.rechne(W,H,matrix(c),matrix(c1),simd_make_float4(tanf(c.fov*M_PI/360),W/(float)H,c.focus,c.ap),L,s==46?.115f:.125f,.62f,.004f+.006f*k,V(.12f,-.10f,.05f)*(float)fmod(t,1000.),s==46?14:16,(uint32_t)lround(t*1000),nebV,nebI,N))return;
  pfor(lum.size()/W,[&](size_t y){for(int X=0;X<W;X++){size_t i=y*W+X;lum[i]=lum[i]*N[i].y+N[i].x+N[i].z;}});}
const Lage L{"rave",8,bett,kamera,licht,material,kulisse,dinge,koerner,nach,false,false,false};
}
MELDE(L)
