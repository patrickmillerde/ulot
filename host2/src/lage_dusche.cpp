// Lage „dusche“ (Einstellungen 57 bis 59), Schlussbild: der Morgen danach. Er steht mit klatschnasser Sturmhaube unter dem Wasser, Kopf hängt, eine Hand an den Fliesen.
// Haltung: tools/lage_dusche.py -> data/dusche/{koerper,bewegung,lider}.bin. Nasse Haut: nasseHaut in shader.metal (Lage::nass), nasse Wolle: NASS_AN in maske.cpp.
// Raum: Boden z=0, Fliesenwand vor ihm y=WY, rechts von ihm x=WX, kleines Fenster hoch oben in der Wand vor ihm = einziges Licht. Wasser, Sprühnebel, Dampf und Vorhang entstehen in nach().
// 58: durch den nassen Vorhang. 57: von schräg hinten auf Nacken und Schultern. 59: Abfluss, Schwarz und Weiß kreisen umeinander.
#include "common.h"
#include "lage.h"
#include <cstring>
extern float SAUM_AN,NASS_AN;extern std::vector<f3> NASS_TROPF,NASS_FLAECHE;int NASS_PERLE=0;
namespace{
constexpr float WY=-.60f,WX=-.66f,TAU=6.2831853f;
const f3 FM=V(-.13f,WY+.015f,2.13f);constexpr float FB=.17f,FH=.125f;     // Fenster: Mitte, halbe Breite, halbe Höhe
const f3 KOPF=V(.27f,WY+.17f,2.06f),NACKEN=V(-.005f,-.150f,1.535f);       // Duschkopf, Auftreffpunkt
const f3 ABFL=V(.53f,-.26f,.045f);constexpr float RA=.036f;               // Abfluss
float hs(uint32_t a,uint32_t b=0){return h31((int)(a&0xffffff),(int)b,77);}
float nz(float t,float s){return (vnoise(V(t,s,1.7f))-.5f)*2;}
bool bett(Bed&B,const char*){B.H.assign(240*260,0);return true;}
struct{uint32_t fliese,fuge,chrom,rahmen,wasser,wand;}MA;
void material(){SAUM_AN=1;NASS_AN=1;MA.fliese=neuMat(V(1,1,1),.16f,.045f,8);MA.fuge=neuMat(V(1,1,1),.80f,.03f,8);MA.chrom=neuMat(V(.05f,.05f,.05f),.24f,.50f);MA.rahmen=neuMat(V(.30f,.29f,.27f),.55f,.04f);MA.wasser=neuMat(V(1,1,1),.075f,.030f,8);MA.wand=neuMat(V(.05f,.05f,.048f),.9f,.02f);NASS_PERLE=neuMat(V(.96f,.96f,.96f),.03f,.03f,1);}
// ---------------------------------------------------------------- Kabine
Vtx ecke(f3 p,f3 n,f3 c,uint32_t m){return mkv(p,n,simd_make_float2(c.x,c.y),m,c.z);}
float fleck(f3 q){return fbm(q*2.3f+5.f,4);}
void fliesen(Mesh&m,f3 o,f3 U,f3 W,float breit,float hoch,bool loch,int sd){const f3 N=simd_normalize(simd_cross(U,W));const float P=.0515f,G=.0030f,F=.0022f;
  {const int nx=breit/.02f,ny=hoch/.02f;uint32_t b=m.v.size();for(int j=0;j<=ny;j++)for(int i=0;i<=nx;i++){f3 q=o+U*(breit*i/nx)+W*(hoch*j/ny)-N*.0022f;float s=fleck(q),c=.05f*(.35f+1.1f*sat((s-.25f)*2));m.v.push_back(ecke(q,N,V(c,c,c),MA.fuge));}for(int j=0;j<ny;j++)for(int i=0;i<nx;i++){f3 q=o+U*(breit*(i+.5f)/nx)+W*(hoch*(j+.5f)/ny);if(loch&&fabsf(q.x-FM.x)<FB-.01f&&fabsf(q.z-FM.z)<FH-.01f)continue;uint32_t k=b+j*(nx+1)+i;for(uint32_t z:{0u,1u,(uint32_t)nx+2,0u,(uint32_t)nx+2,(uint32_t)nx+1})m.i.push_back(k+z);}}
  const int NX=breit/P,NY=hoch/P;for(int y=0;y<NY;y++)for(int x=0;x<NX;x++){Rng r(sd+y*977+x*13);float h=r.u();if(h<.006f)continue; /* fehlt */ f3 c=o+U*((x+.5f)*P)+W*((y+.5f)*P);if(loch&&fabsf(c.x-FM.x)<FB+.02f&&fabsf(c.z-FM.z)<FH+.02f)continue;f3 T=simd_normalize(N+U*(r.n()*.012f)+W*(r.n()*.012f));float a=P*.5f-G*.5f,grund=.40f*(.86f+.16f*r.u())*(r.u()<.05f?.72f:1.f),raus=r.n()*.0003f;bool ecke_=r.u()<.04f;
    const float K[5]={-1,-.90f,0,.90f,1};uint32_t b=m.v.size();for(int j=0;j<5;j++)for(int i=0;i<5;i++){float u=K[i]*a,v=K[j]*a;bool ra=i==0||i==4||j==0||j==4;f3 q=c+U*u+W*v+N*(ra?-F*.8f:raus)-N*((T.x*0));f3 n=simd_normalize(T+(U*(float)(i==0?-1:i==4?1:0)+W*(float)(j==0?-1:j==4?1:0))*.9f);
        float s=fleck(q),kalk=sstep(.46f,.66f,fbm(V(q.x*9+q.y*9,q.z*2.6f,sd),4)),sch=sstep(.50f,.70f,s)*(.35f+.65f*sstep(1.9f,.3f,q.z)),lauf=sstep(.55f,.75f,vnoise(V((q.x+q.y)*23,q.z*1.6f,4)));float al=(sd>400?.20f:.36f)*grund*(1-.72f*sch)*(1-.28f*lauf)*(ra?.55f:1.f);al=mixf(al,.50f,.32f*kalk);if(ecke_&&i>2&&j>2)al*=.25f;m.v.push_back(ecke(q,n,V(al,al*.985f,al*.94f),MA.fliese));}
    for(int j=0;j<4;j++)for(int i=0;i<4;i++){uint32_t k=b+j*5+i;for(uint32_t z:{0u,1u,6u,0u,6u,5u})m.i.push_back(k+z);}}}
void rohr(Mesh&m,const std::vector<f3>&p,const std::vector<float>&r,uint32_t mt,int A=20){uint32_t b=m.v.size();f3 X=V(0,0,0);for(size_t i=0;i<p.size();i++){f3 T=simd_normalize(p[std::min(i+1,p.size()-1)]-p[i?i-1:0]);if(i==0)X=simd_normalize(simd_cross(T,V(.31f,.62f,.17f)));X=simd_normalize(X-T*simd_dot(X,T));f3 Y=simd_cross(T,X);float dr=(r[std::min(i+1,p.size()-1)]-r[i?i-1:0])/(simd_length(p[std::min(i+1,p.size()-1)]-p[i?i-1:0])+1e-6f);for(int a=0;a<A;a++){float w=TAU*a/A;f3 d=X*cosf(w)+Y*sinf(w);m.v.push_back(mkv(p[i]+d*r[i],simd_normalize(d-T*dr),f2{0,0},mt));}}
  for(size_t i=0;i+1<p.size();i++)for(int a=0;a<A;a++){uint32_t u=b+i*A+a,w=b+i*A+(a+1)%A;for(uint32_t z:{u,w,w+(uint32_t)A,u,w+(uint32_t)A,u+(uint32_t)A})m.i.push_back(z);}}
void kasten(Mesh&m,f3 a,f3 b,uint32_t mat){f3 p[8];for(int i=0;i<8;i++)p[i]=V(i&1?b.x:a.x,i&2?b.y:a.y,i&4?b.z:a.z);int q[6][4]={{0,2,3,1},{4,5,7,6},{0,1,5,4},{2,6,7,3},{0,4,6,2},{1,3,7,5}};for(auto&f:q)m.quad(p[f[0]],p[f[1]],p[f[2]],p[f[3]],mat);}
const f3 STR=simd_normalize(NACKEN+V(0,0,.16f)-KOPF);
void kulisse(Mesh&m){fliesen(m,V(.75f,WY,0),V(-1,0,0),V(0,0,1),1.42f,2.45f,true,11);fliesen(m,V(WX,WY,0),V(0,1,0),V(0,0,1),1.55f,2.45f,false,501);
  m.quad(V(-1.2f,-.8f,2.46f),V(-1.2f,2.6f,2.46f),V(1.6f,2.6f,2.46f),V(1.6f,-.8f,2.46f),MA.wand);m.quad(V(-1.2f,1.9f,0),V(1.6f,1.9f,0),V(1.6f,1.9f,2.5f),V(-1.2f,1.9f,2.5f),MA.wand);m.quad(V(1.5f,-.8f,0),V(1.5f,-.8f,2.5f),V(1.5f,2.6f,2.5f),V(1.5f,2.6f,0),MA.wand);
  // Laibung und Kreuz des Fensters
  const float t=.012f;for(int e=0;e<2;e++){float x=FM.x+(e?1:-1)*(FB+t);kasten(m,V(x-t,WY-.02f,FM.z-FH-2*t),V(x+t,WY+.022f,FM.z+FH+2*t),MA.rahmen);float z=FM.z+(e?1:-1)*(FH+t);kasten(m,V(FM.x-FB,WY-.02f,z-t),V(FM.x+FB,WY+.022f,z+t),MA.rahmen);}kasten(m,V(FM.x-.007f,WY+.016f,FM.z-FH),V(FM.x+.007f,WY+.030f,FM.z+FH),MA.rahmen);
  // Rohr auf Putz, Bogen, alter Brausekopf
  {std::vector<f3> p;std::vector<float> r;const f3 w=V(KOPF.x+.01f,WY+.03f,0);for(int i=0;i<=10;i++){p.push_back(V(w.x,w.y,.95f+i*.115f));r.push_back(.0105f);}for(int i=1;i<=8;i++){float a=1.5708f*i/8;p.push_back(V(w.x,w.y+.05f*(1-cosf(a)),2.10f+.05f*sinf(a)));r.push_back(.0105f);}p.push_back(KOPF-STR*.055f);r.push_back(.0105f);rohr(m,p,r,MA.chrom);
   rohr(m,{KOPF-STR*.060f,KOPF-STR*.050f,KOPF-STR*.030f,KOPF-STR*.010f,KOPF,KOPF+STR*.002f,KOPF+STR*.002f},{.013f,.016f,.028f,.045f,.047f,.044f,.0005f},MA.chrom,36);
   for(float z:{1.10f,1.85f})rohr(m,{V(w.x,WY,z),V(w.x,w.y,z)},{.016f,.013f},MA.chrom,12);rohr(m,{V(w.x-.05f,w.y+.01f,1.02f),V(w.x-.03f,w.y+.01f,1.02f),V(w.x+.03f,w.y+.01f,1.02f),V(w.x+.05f,w.y+.01f,1.02f)},{.018f,.023f,.023f,.018f},MA.chrom,16);}
  // Wanne: Rand und Boden (das Bild 59 zeichnet seinen Teil selbst)
  kasten(m,V(.97f,WY,0),V(1.05f,.62f,.13f),MA.rahmen);kasten(m,V(WX,.56f,0),V(.80f,.64f,.13f),MA.rahmen);}
// ---------------------------------------------------------------- Wasser um den Abfluss. Alles in Metern um den Abfluss
struct Ring{float x,y,t,k;};
f3 wasserFarbe(float X,float Y,float t,float&hoehe){float r=hypotf(X,Y)+1e-5f,ph=atan2f(Y,X);float lr=logf(r/RA);
  // Emaille, matt gekratzt, Kalkrand, Rost am Ablauf
  float s=fbm(V(X*14,Y*14,3),4);float al=.21f*(.40f+1.2f*s);al*=1-.45f*sstep(.50f,.72f,fbm(V(X*6+3,Y*6,8),4));al*=1-.55f*expf(-powf((r-RA*1.28f)/(RA*.22f),2))*(.5f+vnoise(V(ph*3,1,2)));al*=1-.35f*sstep(.70f,.80f,vnoise(V((X+.3f*Y)*90,(Y-.3f*X)*7,5)));f3 c=V(al,al*.99f,al*.95f);
  const float w0=.95f+.05f*sinf(t*.7f);hoehe=0;
  for(int f=0;f<2;f++){ // 0 weiß, 1 schwarz: zwei Arme einer Spirale, um einen halben Umlauf versetzt; außen laufen sie als Rinnsale herein
    float strom=(f?.40f:-.62f);float spi=strom+(f?0.f:0.f)+2.05f*expf(-lr*.62f)*w0*2.1f;float d=ph-spi-.34f*nz(lr*2.1f+t*.33f,f*7+2)-.10f*nz(lr*7+t*1.1f,f*7+3);d-=TAU*roundf(d/TAU);float quer=d*r; // Abstand quer zum Arm in m
    float breit=.0058f+.015f*sstep(.03f,.24f,r)*(.55f+.5f*vnoise(V(lr*2+t*.4f,f*5+1,3)))+.0035f*nz(lr*5+t*.9f,f*3+9);float u=quer/breit;if(fabsf(u)>1.6f)continue;
    // Fäden: längs gezogen, wandern nach innen; Strudel in Kleinem durch Verdrehen der Koordinaten
    float zug=lr*3.2f+t*1.15f;float vw=.55f*nz(zug*1.1f+u*.8f,f*9+4)+.22f*nz(zug*3.1f+u*2,f*9+6);float fd=fbm(V((u+vw)*4.2f,zug*.55f,f*17+2),4),fein=fbm(V((u+vw)*15.f,zug*1.2f,f*17+6),3);float dicht=(f?.12f:.29f)+(1-powf(fabsf(u)/1.35f,2.2f))*1.15f+1.5f*(fd-.52f)+2.3f*(fein-.46f);float a=sstep(.22f,.66f,dicht)*sstep(.40f,.26f,r+.02f*nz(ph*3,f));a*=1-.55f*sstep(.55f,.75f,vnoise(V(u*2+vw*3,zug*1.7f,f+31)));
    a*=.30f+.70f*sstep(.30f,.56f,.6f*vnoise(V((u+vw)*7.f+3,zug*.7f,f*5+1))+.4f*vnoise(V((u+vw)*19.f,zug*1.1f,f*5+2)));
    f3 k=f?V(.006f,.006f,.007f):V(.80f,.80f,.78f);c=mixf3(c,k,sat(a)*(f?.97f:.90f));hoehe+=.00035f*a*fd;}
  return c;}
void abfluss(Mesh&m,float t){const float B=.40f,T=.32f;const int NX=1150,NY=920;const uint32_t b=m.v.size();m.v.resize(b+(size_t)NX*NY);std::vector<float> H((size_t)NX*NY);std::vector<f3> C((size_t)NX*NY);
  std::vector<Ring> R;for(int k=-30;k<220;k++){float tb=k*.037f+.03f*hs(k,1);if(tb<t&&tb>t-.55f)R.push_back({(hs(k,2)-.5f)*.54f,(hs(k,3)-.5f)*.50f,tb,.4f+hs(k,4)});}
  pfor(NY,[&](size_t j){for(int i=0;i<NX;i++){float X=mixf(-B,B,i/(NX-1.f)),Y=mixf(-T,T,j/(NY-1.f)),r=hypotf(X,Y)+1e-5f,ph=atan2f(Y,X),lr=logf(r/RA);float h=0;f3 c=wasserFarbe(X,Y,t,h);
      // Fläche: Zug zum Ablauf, Rippeln quer zur Strömung, Trichter
      float ps=ph-2.05f*expf(-lr*.62f)*2.f;h+=.00085f*(fbm(V(cosf(ps)*2.6f+lr*1.2f+t*.6f,sinf(ps)*2.6f,lr*3.4f+t*2.1f),4)-.5f)*sstep(.9f,1.7f,r/RA)*2;h+=.00006f*sinf(lr*26+ph*2+t*17+3*vnoise(V(ps*3,lr*3,2)))*sstep(.30f,.05f,r)*sstep(1.f,1.4f,r/RA);h+=.0011f*(vnoise(V(X*34+t*.8f,Y*34-t*1.1f,t*2.2f))-.5f);
      for(auto&q:R){float d=hypotf(X-q.x,Y-q.y),a=t-q.t,rr=.012f+.26f*a;if(d<rr+.03f&&d>rr-.04f)h+=.0010f*q.k*expf(-a*7)*sinf((d-rr)*620)*expf(-powf((d-rr)/.011f,2));if(a<.05f)h+=.0035f*q.k*(1-a/.05f)*expf(-d*d/(2.2e-5f));}
      float tr=sstep(1.65f,.92f,r/RA);float z=ABFL.z+.0030f+h*(1-.7f*tr)-.0065f*tr;
      if(r<RA){ // Sieb: gelochtes Chrom, in den Löchern Schwarz
        float loch=9;int n=0;static const float RI[3]={0,.0125f,.0245f};static const int NN[3]={1,7,14};for(int q=0;q<3;q++)for(int e=0;e<NN[q];e++){float a=TAU*e/NN[q]+q*.3f;loch=std::min(loch,hypotf(X-RI[q]*cosf(a),Y-RI[q]*sinf(a)));n++;}float in=sstep(.0043f,.0034f,loch);float g=.13f*(.6f+.8f*vnoise(V(X*300,Y*300,1)));f3 me=V(g,g,g*.97f);c=mixf3(mixf3(me,c,.40f),V(.002f,.002f,.002f),in);z=ABFL.z-.0035f-.012f*in+.4f*h+.0010f*sstep(.9f,1.f,r/RA);}
      H[j*NX+i]=z;C[j*NX+i]=c;}});
  const float dx=2*B/(NX-1),dy=2*T/(NY-1);pfor(NY,[&](size_t j){for(int i=0;i<NX;i++){auto at=[&](int a,int q){return H[(size_t)std::clamp(q,0,NY-1)*NX+std::clamp(a,0,NX-1)];};f3 n=simd_normalize(V(-(at(i+1,j)-at(i-1,j))/(2*dx),-(at(i,j+1)-at(i,(int)j-1))/(2*dy),1));m.v[b+j*NX+i]=ecke(V(ABFL.x-B+i*dx,ABFL.y-T+j*dy,H[j*NX+i]),n,C[j*NX+i],MA.wasser);}});
  size_t o=m.i.size();m.i.resize(o+(size_t)(NX-1)*(NY-1)*6);pfor(NY-1,[&](size_t j){for(int i=0;i<NX-1;i++){uint32_t k=b+j*NX+i;uint32_t q[6]={k,k+1,k+NX+1,k,k+NX+1,k+NX};memcpy(&m.i[o+(j*(NX-1)+i)*6],q,24);}});}
// ---------------------------------------------------------------- je Bild: Punkte des Körpers für die Tiefe und die Stellen, auf die das Wasser fällt
std::vector<f3> PK;struct Oben{f3 p,n;};std::vector<Oben> OB;
void dinge(Mesh&m,int s,float x,double,const Motion&mo,Phone&){const Body&B=*mo.B;const size_t N=B.p.size()/2;PK.resize(N);pfor(32,[&](size_t c){for(size_t i=N*c/32;i<N*(c+1)/32;i++)PK[i]=B.p[i*2]+mo.D[i*2];});OB.clear();for(size_t i=0;i<B.p.size();i+=233){f3 p=B.p[i]+mo.D[i],n=mo.Nk[i];if(p.z>1.25f&&n.z>.25f&&p.y>-.36f)OB.push_back({p,n});}
  if(s==59)abfluss(m,x);else m.quad(V(WX,WY,.02f),V(.8f,WY,.02f),V(.8f,.62f,.02f),V(WX,.62f,.02f),MA.rahmen);}
// ---------------------------------------------------------------- Kamera
Cam kamera(int s,float x,double,bool hoch){Cam c;c.roll=0;auto hand=[&](float k){c.p+=V(nz(x*.55f,1),nz(x*.55f,2),nz(x*.6f,3))*.0055f*k;c.t+=V(nz(x*.7f,4),nz(x*.7f,5),nz(x*.65f,6))*.0050f*k;c.roll+=.006f*k*nz(x*.5f,7);};
  if(s==58){c.p=V(1.40f,-.27f-.012f*x,1.50f);c.t=V(-.03f,-.265f,1.505f);c.fov=33.5f;c.ap=.0050f;c.focus=1.42f;hand(.6f);}
  else if(s==59){c.p=ABFL+V(.060f,.150f-.004f*x,.66f-.012f*x);c.t=ABFL+V(-.012f,.022f,0);c.fov=29;c.roll=.16f+.01f*x;c.ap=.0075f;c.focus=simd_length(c.p-ABFL)-.005f;hand(.35f);}
  else{float u=x/5;c.p=mixf3(V(.50f,1.00f,1.665f),V(.455f,.86f,1.655f),u);c.t=mixf3(V(-.004f,-.105f,1.478f),V(.000f,-.120f,1.470f),u);c.fov=17.5f;c.ap=.0115f;c.focus=simd_length(c.p-V(.01f,-.135f,1.50f));hand(1);}
  if(hoch)c.fov=2*atanf(tanf(c.fov*M_PI/360)*1.3f)*180/M_PI;return c;}
float LICHT=getenv("FL")?atof(getenv("FL")):1;
void licht(const Licht&L,int s,float x,double,const Audio&){float k=LICHT*(1+.05f*nz(x*.8f,31))*(s==59?2.0f:s==57?1.0f:.22f);L(FM+V(s==59?.50f:s==57?-.12f:0,.02f,s==57?-.17f:0),V(s==59?.5f:.02f,.10f,1.30f),FB,FH,V(1,1,1)*(30.f*k));}
// ---------------------------------------------------------------- Luft und Wasser
m4 matrix(const Cam&c){f3 z=simd_normalize(c.p-c.t),x=simd_normalize(simd_cross(fabsf(z.z)>.99f?V(0,1,0):V(0,.02f,1),z));if(fabsf(z.z)>.62f)x=simd_normalize(simd_cross(V(0,1,0),z));f3 y=simd_cross(z,x);f3 X=x*cosf(c.roll)+y*sinf(c.roll),Y=y*cosf(c.roll)-x*sinf(c.roll);m4 m;m.columns[0]=simd_make_float4(X,0);m.columns[1]=simd_make_float4(Y,0);m.columns[2]=simd_make_float4(z,0);m.columns[3]=simd_make_float4(c.p,1);return m;}
struct Sicht{f3 o,X,Y,F;float tn;int W,H;float ap,fok;Sicht(const Cam&c,int w,int h):W(w),H(h){m4 M=matrix(c);o=c.p;X=M.columns[0].xyz;Y=M.columns[1].xyz;F=-M.columns[2].xyz;tn=tanf(c.fov*M_PI/360);ap=c.ap;fok=c.focus;}
  bool auf(f3 p,float&x,float&y,float&d)const{f3 q=p-o;d=simd_dot(q,F);if(d<.03f)return false;float k=H*.5f/(tn*d);x=W*.5f+simd_dot(q,X)*k;y=H*.5f-simd_dot(q,Y)*k;return true;}
  f3 strahl(float x,float y)const{return simd_normalize(F+X*((x-W*.5f)/(H*.5f)*tn)-Y*((y-H*.5f)/(H*.5f)*tn));}
  float px(float d)const{return H*.5f/(tn*d);} float coc(float d)const{return ap*fabsf(d-fok)/fok*px(d);}};
void weich(std::vector<float>&s,int W,int H,float sg){for(int it=0;it<3;it++){int R=std::max(1,(int)lroundf(sg));std::vector<float> t(s.size());const float n=1.f/(2*R+1);
    pfor(H,[&](size_t y){const float*q=&s[y*W];float*o=&t[y*W];float a=0;for(int i=-R;i<=R;i++)a+=q[std::clamp(i,0,W-1)];for(int x=0;x<W;x++){o[x]=a*n;a+=q[std::min(x+R+1,W-1)]-q[std::max(x-R,0)];}});
    pfor(W,[&](size_t x){float a=0;auto T=[&](int y){return t[(size_t)std::clamp(y,0,H-1)*W+x];};for(int i=-R;i<=R;i++)a+=T(i);for(int y=0;y<H;y++){s[(size_t)y*W+x]=a*n;a+=T(y+R+1)-T(y-R);}});}}
float bil(const std::vector<float>&s,int W,int H,float x,float y){x=std::clamp(x,0.f,W-1.001f);y=std::clamp(y,0.f,H-1.001f);int a=x,b=y;float u=x-a,v=y-b;const float*p=&s[(size_t)b*W+a];return (p[0]*(1-u)+p[1]*u)*(1-v)+(p[W]*(1-u)+p[W+1]*u)*v;}
// Helligkeit eines Wassertröpfchens im Fensterlicht: Vorwärtsstreuung gegen die Kamera
float schein(f3 p,f3 aug){f3 l=p-FM;float d2=simd_length_squared(l);l/=sqrtf(d2);f3 v=simd_normalize(aug-p);float c=simd_dot(l,v),g=.72f;float hg=(1-g*g)/powf(1+g*g-2*g*c,1.5f);return sat(.15f+l.y*1.2f-l.z*.35f)*hg/(d2+.12f);}
std::vector<float> HK;constexpr int HN=160;float oben(f3 p){int a=(p.x+.8f)*100,b=(p.y+.8f)*100;return a>=0&&b>=0&&a<HN&&b<HN&&HK.size()?HK[b*HN+a]:0.f;}
void karte(){HK.assign(HN*HN,0.f);auto e=[&](f3 p){int a=(p.x+.8f)*100,b=(p.y+.8f)*100;if(a>=0&&b>=0&&a<HN&&b<HN)HK[b*HN+a]=std::max(HK[b*HN+a],(float)p.z);};for(auto&p:PK)e(p);for(auto&p:NASS_FLAECHE)e(p);}
struct Strich{f3 a,b;float r,k;};
void wasser(std::vector<Strich>&S,float x,int s){const float V2=.010f;const f3 g=V(0,0,-9.81f);
  if(s==59){for(int k=-20;k<220;k++){float tb=k*.037f+.03f*hs(k,1),a=tb-x;if(a<0||a>.18f)continue;f3 z=ABFL+V((hs(k,2)-.5f)*.54f,(hs(k,3)-.5f)*.50f,.004f);float v=3.2f+hs(k,6);auto at=[&](float q){return z+V(0,0,v*std::max(0.f,q));};S.push_back({at(a-V2),at(a+V2),.0011f+.0008f*hs(k,5),1.2f});}return;}
  // Strahlen des Brausekopfs: 34 Löcher, einige verkalkt
  f3 e1=simd_normalize(simd_cross(STR,V(0,0,1))),e2=simd_cross(STR,e1);for(int d=0;d<34;d++){if(hs(d,3)<.16f)continue;float r=.040f*sqrtf((d+.5f)/34),w=d*2.39996f;f3 p0=KOPF+e1*(r*cosf(w))+e2*(r*sinf(w));f3 v0=STR*(3.1f+.5f*hs(d,5))+(e1*cosf(w)+e2*sinf(w))*(.05f+.10f*r/.04f)+V(hs(d,7)-.5f,hs(d,8)-.5f,0)*(hs(d,4)<.2f?.7f:.10f);const float rate=70;float tEnd=.30f;for(float q=.05f;q<.30f;q+=.0025f){f3 z=p0+v0*q+g*(.5f*q*q);if(z.z<oben(z)+.006f){tEnd=q;break;}}int k0=(int)floorf(x*rate);for(int k=k0-22;k<=k0+1;k++){float a=x-(k+hs(d*977+k,1))/rate;if(a<0||a>.30f)continue;const f3 vj=V(hs(d*977+k,21)-.5f,hs(d*977+k,22)-.5f,0)*(.05f+.35f*powf(hs(d*977+k,23),4.f));auto at=[&](float q){return p0+(v0+vj)*q+g*(.5f*q*q);};if(a>tEnd)continue;S.push_back({at(std::max(0.f,a-V2)),at(std::min(a+V2,tEnd)),.0006f+.0008f*hs(d*31+k,2),.75f});}}
  // Aufprall im Nacken und auf den Schultern: Kranz aus Spritzern
  auto spritz=[&](int sa,float rate,float leb,const std::function<bool(uint32_t,f3&,f3&)>&ort,float r0,float r1,float hell){int k0=(int)floorf(x*rate),n=leb*rate+2;for(int k=k0-n;k<=k0;k++){uint32_t id=(uint32_t)(k+100000)*7u+sa*100003u;float a=x-(k+hs(id,1))/rate,l=leb*(.35f+.65f*hs(id,2));if(a<0||a>l)continue;f3 p,v;if(!ort(id,p,v))continue;const float rr=mixf(r0,r1,powf(hs(id,3),3.f)),tau=.022f+rr*130;auto at=[&](float q){q=std::max(q,0.f);float e=1-expf(-q/tau);return p+v*(tau*e)+g*(tau*(q-tau*e));};S.push_back({at(a-V2),at(a+V2),rr,hell*sat((l-a)/(.3f*l))});}};
  spritz(1,5200,.45f,[&](uint32_t i,f3&p,f3&v){Rng r(i);f3 d=r.dir();p=NACKEN+V(d.x*.055f,d.y*.045f,.008f*d.z);f3 n=simd_normalize(V(d.x*1.2f,.25f+d.y*1.1f,.85f));v=simd_normalize(n+r.dir()*.45f)*(.45f+3.0f*powf(r.u(),2.0f));return true;},.00010f,.0009f,.85f);
  if(OB.size())spritz(2,1500,.30f,[&](uint32_t i,f3&p,f3&v){Rng r(i);r.u();const Oben&o=OB[r.next()%OB.size()];if(r.u()>expf(-simd_length_squared(o.p-NACKEN)/.05f)+.12f)return false;p=o.p+o.n*.002f;v=simd_normalize(o.n+V(0,0,.4f)+r.dir()*.6f)*(.2f+1.1f*powf(r.u(),2.f));return true;},.00010f,.0007f,.9f);
  // feiner Niesel, der in der Luft steht und im Licht aufblitzt
  for(int k=0;k<1500;k++){float P=2.2f+hs(k,1)*2,a=x/P+hs(k,2);uint32_t c=(uint32_t)floorf(a);a-=floorf(a);uint32_t id=k*131+c*7;f3 p=V((hs(id,3)-.5f)*1.0f,-.50f+hs(id,4)*1.25f,1.18f+.85f*hs(id,5));float q=a*P;p+=V(.05f*nz(q*.6f+k,1),.05f*nz(q*.6f+k,2),-.10f*q+.04f*nz(q*.5f+k,3));f3 w=V(.03f,.02f,-.12f)*V2;S.push_back({p-w,p+w,.00010f+.00016f*hs(id,6),1.1f*sinf(3.14159f*a)});}
  // Saum und Kinn der Haube: Fäden, die abreißen
  for(size_t e=0;e<NASS_TROPF.size();e++){f3 z=NASS_TROPF[e];float P=.16f+.35f*hs(e,41);for(int j=0;j<4;j++){float a=x+P*hs(e,42)-floorf((x+P*hs(e,42))/P)*P+j*P;if(a>.5f)continue;auto at=[&](float q){q=std::max(q,0.f);return z+V(0,0,-.002f-4.9f*q*q-.05f*q);};S.push_back({at(a-V2),at(a+V2),.0016f+.0008f*hs(e,43),1.5f});if(e<5&&a<.12f)S.push_back({z,at(a),.0006f,1.2f*(1-a/.12f)});}}}
void nach(std::vector<float>&lum,int W,int H,const Cam&c,int s,float x,double){if(getenv("OHNE"))return;const Sicht K(c,W,H);
  // ---- Tiefe: aus den Körperpunkten, grob
  const int Q=std::max(1,H/180),w=(W+Q-1)/Q,h=(H+Q-1)/Q;std::vector<float> Z((size_t)w*h,1e9f);if(s==57){auto setz=[&](f3 p,int R){float X,Y,d;if(!K.auf(p,X,Y,d))return;int a=X/Q,b=Y/Q;for(int j=-R;j<=R;j++)for(int i=-R;i<=R;i++){int u=a+i,v=b+j;if(u>=0&&v>=0&&u<w&&v<h){float&z=Z[(size_t)v*w+u];if(d<z)z=d;}}};for(auto&p:PK)setz(p,0);for(auto&p:NASS_FLAECHE)setz(p,0);
    std::vector<float> T=Z;for(int y=1;y<h-1;y++)for(int X=1;X<w-1;X++)if(Z[y*w+X]>1e8f){float m=1e9f;int n=0;for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++){float q=T[(y+j)*w+X+i];if(q<1e8f){n++;m=std::min(m,q);}}if(n>=3)Z[y*w+X]=m;}}
  const float lk=LICHT;if(s!=59)karte();
  // ---- Dampf in Schichten, zieht langsam aufwärts; hinter ihm hell, vor ihm dünn
  if(s!=59){std::vector<float> D((size_t)w*h,0.f),A((size_t)w*h,1.f);const int NS=11;const float d0=.25f,d1=2.0f;pfor(h,[&](size_t y){for(int X=0;X<w;X++){f3 r=K.strahl((X+.5f)*Q,(y+.5f)*Q);float cz=simd_dot(r,K.F);float zk=Z[y*w+X],ew=(WY-K.o.y)/r.y;if(r.y>=0)ew=9;if(r.x<0)ew=std::min(ew,(WX-K.o.x)/r.x);float I=0,T=1;for(int k=0;k<NS;k++){float d=d0+(d1-d0)*(k+.35f+.3f*hs(k,9))/NS;if(d>ew||d*cz>zk)break;f3 q=K.o+r*d;f3 f=q*2.6f+V(-.05f*x,-.12f*x,-.30f*x);f+=V(vnoise(q*3.1f+V(0,0,-.2f*x))-.5f,vnoise(q*3.1f+V(7,0,-.2f*x))-.5f,0)*1.1f;float n=fbm(f,4);float di=(.10f+1.5f*sstep(.36f,.74f,n))*(s==58?sstep(.06f,-.22f,q.x)*2.2f*sstep(.75f,-.45f,q.y):sstep(.95f,-.25f,q.y))*(.4f+.6f*sstep(1.0f,1.9f,q.z));di*=1+2.4f*expf(-simd_length_squared(q-NACKEN-V(0,0,.05f))/.016f);float b=di*(d1-d0)/NS*.34f;I+=T*b*schein(q,K.o);T*=expf(-b*.55f);}
        if(s==58&&zk>1e8f){f3 q=K.o+r*ew;float a=simd_length(V(q.x*.25f,q.y-FM.y,q.z-FM.z+.15f));float n=fbm(V(q.y*2.2f,q.z*2.2f-.22f*x,.1f*x),4);I+=T*(.035f+.62f*expf(-a*a/.34f))*(.55f+.95f*n);}
        // Fenster selbst, so unscharf wie die Schärfentiefe es will
        if(r.y<0&&zk>1e8f){float d=(WY+.02f-K.o.y)/r.y;f3 q=K.o+r*d;float u=std::max(.004f,K.ap*fabsf(d*cz-K.fok)/K.fok);float fx=sstep(-u,u,FB-fabsf(q.x-FM.x)),fz=sstep(-u,u,FH-fabsf(q.z-FM.z));I+=T*fx*fz*(s==58?.9f:2.6f)*(1-.6f*sstep(u,0,fabsf(q.x-FM.x)-.007f)*(u<.02f));}
        D[y*w+X]=I;A[y*w+X]=T;}});
    const float sg=s==58?2.f:1.f;weich(D,w,h,sg);weich(A,w,h,1);const float st=(s==58?.50f:.062f)*lk;pfor(H,[&](size_t y){for(int X=0;X<W;X++){float u=(X+.5f)/Q-.5f,v=(y+.5f)/Q-.5f;lum[y*W+X]=lum[y*W+X]*(s==58?.40f:1.f)*bil(A,w,h,u,v)+st*bil(D,w,h,u,v);}});}
  // ---- Wasser in der Luft: jeder Tropfen ein kurzer Strich, unscharf nach seiner Entfernung
  {std::vector<Strich> S;wasser(S,x,s);std::vector<float> O((size_t)W*H,0.f);for(auto&q:S){float ax,ay,ad,bx,by,bd;if(!K.auf(q.a,ax,ay,ad)||!K.auf(q.b,bx,by,bd))continue;float d=.5f*(ad+bd);int zx=(ax+bx)*.5f/Q,zy=(ay+by)*.5f/Q;if(zx>=0&&zy>=0&&zx<w&&zy<h&&Z[(size_t)zy*w+zx]<d-.004f)continue;float r=q.r*K.px(d),R=std::max(.55f,r*.55f)+K.coc(d);if(R>H*.10f)continue;float l=hypotf(bx-ax,by-ay);float E=(s==59?.5f:schein((q.a+q.b)*.5f,K.o))*q.k*(s==57?1.7f:1.1f)*lk*(r*r*3.2f+.02f*r)/(R*(R*3.14f+2*l));E=std::min(E,s==59?.25f:1.6f);if(R>5)E*=5/R;if(E<4e-5f)continue;
      int x0=std::max(0.f,std::min(ax,bx)-R-1),x1=std::min(W-1.f,std::max(ax,bx)+R+1),y0=std::max(0.f,std::min(ay,by)-R-1),y1=std::min(H-1.f,std::max(ay,by)+R+1);float ex=bx-ax,ey=by-ay,l2=ex*ex+ey*ey+1e-6f;for(int Y=y0;Y<=y1;Y++)for(int X=x0;X<=x1;X++){float t=sat(((X-ax)*ex+(Y-ay)*ey)/l2),e=hypotf(X-ax-ex*t,Y-ay-ey*t);float a=sat(R+.5f-e)*(1.35f-1.1f*fabsf(2*t-1)*fabsf(2*t-1));if(a>0)O[(size_t)Y*W+X]+=E*(R>2.5f?1.35f-1.1f*fabsf(2*t-1)*fabsf(2*t-1):1.f)*(R>2.5f?1.5f*powf(sat(1-e*e/(R*R*1.15f)),1.3f):a);}}
    for(size_t i=0;i<lum.size();i++)lum[i]+=O[i];}
  const float S1=H;
  if(s==58){ // Der Mann hinter dem Vorhang ist echt gefilmt (Mixkit 50755, mit macOS Vision freigestellt): einfarbig dunkel, Rand weich
    static std::vector<uint8_t> MN;if(MN.empty()){if(FILE*f=fopen("data/dusche/mann.raw","rb")){MN.resize(640*360*90);MN.resize(fread(MN.data(),1,MN.size(),f));fclose(f);}if(MN.size()<640*360*2)fprintf(stderr,"mann.raw fehlt\n");}
    if(MN.size()>=640*360*2){const int NF=(int)(MN.size()/(640*360));const float fr=std::clamp(x*21.f,0.f,NF-1.001f);const int f0=(int)fr;const float fu=fr-f0;const float sk=640.f/(1.7778f*S1)/.90f;std::vector<float> M((size_t)W*H,0.f);
      pfor(H,[&](size_t Y){for(int X=0;X<W;X++){const float a=(X-W*.5f)*sk+320-.045f*640,b=(Y-(float)H)*sk+358;if(a<0||a>=639||b<0)continue;const int i=(int)a,j=std::min(358,(int)b);const float u=a-i,v=std::min(1.f,b-j);auto g=[&](int f){const uint8_t*m=&MN[(size_t)f*640*360+j*640+i];return ((m[0]*(1-u)+m[1]*u)*(1-v)+(m[640]*(1-u)+m[641]*u)*v)/255.f;};M[Y*W+X]=g(f0)*(1-fu)+g(std::min(f0+1,NF-1))*fu;}});
      std::vector<float> M2=M;weich(M,W,H,S1*.0012f);weich(M2,W,H,S1*.014f);pfor(H,[&](size_t Y){for(int X=0;X<W;X++){const float m=.86f*M[Y*W+X]+.14f*M2[Y*W+X];lum[Y*W+X]*=1-.955f*m;}});}
  }
  if(s==58){ // ---- nasser Vorhang: milchig, Falten, Tropfen und Bahnen scharf davor
    std::vector<float> B1=lum,B2;weich(B1,W,H,S1*.0034f);B2=B1;weich(B2,W,H,S1*.032f);pfor(H,[&](size_t Y){for(int X=0;X<W;X++){float u=X/S1,v=Y/S1;auto falte=[&](float a){return .55f*nz(a*3.1f+.10f*v,3)+.35f*nz(a*8.3f+.25f*v+.02f*x,5);};float f=falte(u),df=(falte(u+.004f)-f)/.004f;
        float klar=0,rand_=0,ox=0,oy=0,gl=0; // Tropfen
        // wandernde Tropfen mit Bahn
        for(int k=0;k<2;k++){float b=k?.041f:.090f;float cc=floorf(u/b);for(int e=-1;e<=1;e++){float co=cc+e;float a=hs((uint32_t)(co+500),k*9+1),q=hs((uint32_t)(co+500),k*9+2);if(a<(k?.25f:.30f))continue;float vv=.03f+.30f*q*q*q;float lauf=vv*(x+.35f*sinf(x*1.7f+a*9)*(q>.5f));float ky=fmodf(a*7+lauf,1.45f)-.15f;auto bahn=[&](float y){return (co+.5f+.45f*(hs((uint32_t)(co+500),k*9+3)-.5f))*b+.010f*nz(y*7,co+k*50)+.0035f*nz(y*26,co+k*50+9);};float r=(k?.0055f:.0095f)*(.7f+.6f*hs((uint32_t)(co+500),k*9+4));float dx=u-bahn(v),dy=v-ky;float dd=hypotf(dx,dy*(dy<0?.62f:1.f))/r;if(dd<1){klar=1;ox=-dx/r;oy=-dy/r;rand_=dd;}else if(dy<0){float br=r*(.50f+.25f*vnoise(V(v*60,co,k)))*sstep(-.75f,-.1f,dy);float t=fabsf(dx)/br;if(t<1&&klar<1){klar=std::max(klar,.55f*(1-t*t));ox=-dx/br*.5f;gl=std::max(gl,.5f*sstep(.6f,.95f,t));}}}}
        // haftende Tropfen in drei Größen
        if(klar<.5f)for(int k=0;k<3;k++){float b=k==0?.030f:k==1?.0150f:.0078f;int cx=floorf(u/b),cy=floorf(v/b);bool hit=false;for(int j=-1;j<=1&&!hit;j++)for(int i=-1;i<=1&&!hit;i++){uint32_t id=(uint32_t)((cx+i+900)*7919+(cy+j+900)*104729+k*31);float a=hs(id,1);if(a<(k==0?.60f:k==1?.52f:.46f)+.60f*(vnoise(V(u*3.3f,v*2.1f,k+4))-.28f))continue;float px=(cx+i+.5f+.7f*(hs(id,2)-.5f))*b,py=(cy+j+.5f+.7f*(hs(id,3)-.5f))*b,r=b*(.16f+.26f*hs(id,4));float dx=u-px,dy=(v-py)*.86f;dx*=1+.25f*nz(dy/r+hs(id,5)*9,3);float dd=hypotf(dx,dy)/r;if(dd<1){klar=1;ox=-dx/r;oy=-dy/r;rand_=dd;hit=true;}}if(hit)break;}
        float g;const float milch=.24f*bil(B2,W,H,X,Y)+.76f*bil(B1,W,H,X+df*S1*.004f,Y);const float hof=milch*(.74f+.62f*f+.05f*sat(df*.12f))*(.94f+.10f*vnoise(V(u*160,v*160,2)));
        if(klar>=1){float z=.16f+.20f*rand_*rand_;g=.82f*bil(B1,W,H,X+ox*z*S1,Y+oy*z*S1);g*=1-.58f*sstep(.66f,1.f,rand_);float gx=-ox-.30f,gy=-oy+.42f;g+=.55f*lk*expf(-(gx*gx+gy*gy)/.018f)*(.3f+milch);}
        else if(klar>0)g=mixf(hof,.80f*bil(B1,W,H,X+ox*S1*.03f,Y),klar)+gl*milch*.35f;else g=hof;
        lum[Y*W+X]=g*.92f;}});return;}
  // ---- zwei, drei Tropfen auf der Linse
  if(s==57){std::vector<float> B;for(int k=0;k<4;k++){static const float P[4][3]={{.30f,.24f,.050f},{1.52f,.66f,.034f},{1.30f,.13f,.022f},{.13f,.80f,.028f}};if(B.empty()){B=lum;weich(B,W,H,S1*.012f);}float px=P[k][0]*S1*W/(1.7778f*H),py=(P[k][1]+.004f*x*(k==1))*S1,r=P[k][2]*S1;for(int Y=std::max(0.f,py-r*1.3f);Y<std::min((float)H,py+r*1.3f);Y++)for(int X=std::max(0.f,px-r*1.3f);X<std::min((float)W,px+r*1.3f);X++){float dx=(X-px)/r,dy=(Y-py)/r*.93f;dx*=1+.12f*nz(dy*2+k,3);float d=hypotf(dx,dy);float a=sstep(1.12f,.72f,d)*.75f;if(a<=0)continue;float g=bil(B,W,H,X-dx*r*3.5f,Y-dy*r*3.5f)*1.15f+.35f*bil(B,W,H,px,py-r*2)*expf(-powf((d-.82f)/.12f,2));lum[(size_t)Y*W+X]=mixf(lum[(size_t)Y*W+X],g,a);}}}
}
const Lage L{.name="dusche",.ankerSchlag=440,.bett=bett,.kamera=kamera,.licht=licht,.material=material,.kulisse=kulisse,.dinge=dinge,.nach=nach,.zimmer=false,.sachen=false,.handyLiegt=false,.nass=1};
}
MELDE(L)
