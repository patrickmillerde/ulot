// Lage „kauer“ (Einstellungen 49 und 50): zusammengekauert auf der Fensterseite, die Decke bis über die Schulter, eine Faust zieht den Saum ans Kinn.
// Haltung: tools/lage_kauer.py -> data/kauer/{koerper,bewegung,lider,kopf,hand}.bin. Stoff wird hier gerechnet -> bett.bin (Laken, Kissen), kissen.bin, stoff.bin (Decke je Bild).
#include "common.h"
#include <functional>
#include "lage.h"
namespace{
#include "bettdecke.h"
constexpr float ENDE=6.04f,GRUND=1.f,BREIT=2.05f,LANG=1.98f;
constexpr float SAUM_U=1.16f,GRIFF=.076f,TIEF=.050f; // wo er den Saum greift (m ab der linken Ecke), halbe Breite und Tiefe des gerafften Stücks
Bahn KOPF,HAND;Folge KISSEN,DECKE;DeckenBild BILD;
f3 inFaust(float u,float t){const float w=sstep(TIEF+.03f,.0f,t);return V(.108f-t*.95f,u*mixf(.62f,.47f,w)-.006f,mixf(.034f,.0225f,sstep(.055f,.01f,t))+.0062f*sinf(u/GRIFF*3.14159f*2.5f+.6f)*w);} // u längs des Saums ab der Griffmitte, t vom Saum in die Decke: Ort im Handrahmen (Finger, Daumenseite, Handfläche). Der Saum steckt zwischen Handfläche und Fingerkuppen
m4 hand(float t){m4 H=HAND.bei(t);H.columns[2]*=-1;return H;} // der Rahmen der rechten Hand ist ein Linkssystem, Bahn::bei macht ein Rechtssystem daraus
const f3 VORN=V(-.155f,1.552f,.080f); // hier klemmt der Saum an der Kissenkante, damit er die untere Schulter zudeckt
void klemm(Decke&D){for(int e=-2;e<=2;e++)D.heft.push_back({D.id((int)lroundf((SAUM_U+.185f)/D.sp)+e,D.ny-1),VORN+V(.9f,-.05f,0)*(e*D.sp),.08f});}
void fasse(Decke&D,const m4&H,float k,const std::vector<f3>*von=nullptr,float w=1,float k2=0){D.heft.clear();D.frei.assign(D.x.size(),0);int n=0;for(int b=0;b<D.ny;b++)for(int a=0;a<D.nx;a++){float t=(D.ny-1-b)*D.sp,u=a*D.sp-SAUM_U;if(k2>0&&t>TIEF&&t<TIEF+.10f&&fabsf(u)<GRIFF*1.25f)D.heft.push_back({D.id(a,b),mal(H,V(.108f-t*.95f,u*mixf(.62f,.85f,sstep(TIEF,TIEF+.10f,t))-.006f,mixf(.034f,.054f,sstep(TIEF,TIEF+.04f,t)))),k2*mixf(1.f,.25f,sstep(TIEF+.04f,TIEF+.10f,t))}); /* hinter der Faust liegt der Stoff am Handballen, nicht über den Fingern */if(t<TIEF+.014f&&fabsf(u)<GRIFF)D.frei[D.id(a,b)]=1;if(t>TIEF||fabsf(u)>GRIFF)continue;f3 z=mal(H,inFaust(u,t));int i=D.id(a,b);if(von)z=mixf3((*von)[n],z,w)+V(.10f,.04f,.05f)*(4*w*(1-w));D.heft.push_back({i,z,k});D.frei[i]=1;n++;}}
// Die leere vordere Ecke, wie Kamera 49 sie sieht: flach, aber unruhig. Runde statt spitze Ecke, welliger Saum, niedrige spitze Falten. Nur an der Stoffstelle festgemacht, darum steht sie still
void unruhe(std::vector<f3>&x,int nx,int ny,float sp){pfor(ny,[&](size_t b){for(int a=0;a<nx;a++){const float u=a*sp,t=(ny-1-(int)b)*sp,du=BREIT-u;if(du>.85f||t>.95f)continue;f3&q=x[b*nx+a];const float w=sstep(.62f,.38f,du)*sstep(.95f,.60f,t),c=expf(-(du*du+t*t)/(2*.15f*.15f));
    q.x-=.085f*c;q.y-=.075f*c;q.y-=w*expf(-t/.24f)*(.085f*(vnoise(V(u*4.3f,1.7f,3))-.22f)+.022f*(vnoise(V(u*12.f,4.1f,3))-.5f));q.x-=w*expf(-du/.20f)*(.080f*(vnoise(V(t*4.1f,7.7f,5))-.25f)+.020f*(vnoise(V(t*13.f,2.3f,5))-.5f));
    const f3 o=V(u-(SAUM_U+.12f),t+.10f,0);const float r=simd_length(o),an=atan2f(o.y,o.x)+.10f*(vnoise(V(u*5,t*5,11))-.5f);float g=1-fabsf(2*vnoise(V(an*6.5f,r*1.3f,2.f))-1),h=1-fabsf(2*vnoise(V(u*5.2f+t*3.1f,t*5.8f-u*2.f,6.f))-1);q.z+=w*sstep(.10f,.28f,r)*(.019f*powf(g,5.f)+.010f*powf(h,7.f));}});}
bool bett(Bed&B,const char*cache){const Body&K=B.body;const std::string ps=daten("stoff.bin"),pk=daten("kissen.bin");KOPF.lade(daten("kopf.bin"));HAND.lade(daten("hand.bin"));BILD.dick=.0185f;BILD.eng=[](float u,float v){float du=std::max(0.f,fabsf(u-SAUM_U)-GRIFF),dv=std::max(0.f,LANG-TIEF-v>0?LANG-TIEF-v:0.f);return mixf(.26f,1.f,sstep(.0f,.11f,sqrtf(du*du+dv*dv)));};
  matratze(B,[&](size_t k){return !(K.rest[k].x<-.215f&&K.rest[k].z>1.02f);});
  if(FILE*f=fopen(cache,"rb")){bool ok=get(f,B.sheet)&&get(f,B.pillow);fclose(f);if(ok&&KISSEN.datei(pk,false)&&DECKE.datei(ps,false))return true;}
  float zt=0;for(auto&q:K.rest)zt=std::max(zt,q.z);if(B.sheet.x.empty())laken(B,1.032f,1.026f,V(-.045f,.015f,0),-.048f,13);
  std::vector<float> U(UN*UN,-1.f);for(auto&q:B.sheet.x)hoehe(U,q,0);
  if(KISSEN.F.empty()||getenv("NEUKISSEN")){KissenPlan P;P.o=V(-.315f,1.760f,.125f);P.dreh=-.10f;P.luft=.0175f;P.kopf=[&,zt](size_t k){return zt-K.rest[k].z<.27f&&fabsf(K.rest[k].x)<.11f;};kissen(B,P,U,KOPF,ENDE,GRUND,KISSEN);KISSEN.datei(pk,true);}
  if(FILE*f=fopen(cache,"wb")){put(f,B.sheet);put(f,B.pillow);fclose(f);}
  std::vector<float> UK=U;{std::vector<f3> p;KISSEN.bei(0,p);for(auto&q:p)hoehe(UK,q,0);}
  // Körper als Hindernis: die Finger der Faust nur dünn (der Stoff steckt in ihnen), Hals und Kinn mit Luft für die Maske
  const f3 hg=V(-.513f,-.216f,1.133f),hf=simd_normalize(V(-.050f,-.090f,-.055f));auto finger=[&](size_t k){return K.rest[k].x<-.40f&&K.rest[k].z<1.16f&&simd_dot(K.rest[k]-hg,hf)>.088f;};
  Koerper F(K,daten("bewegung.bin"),[](size_t){return true;},[&](size_t k){const f3&r=K.rest[k];if(finger(k))return -.012f;const float hd=simd_length(r-hg);return .007f*sstep(1.47f,1.51f,r.z)*(fabsf(r.x)<.12f)+.007f*sstep(1.50f,1.44f,r.z)*sstep(.10f,.22f,hd)+.012f*sstep(.13f,.09f,r.z)*sstep(-.02f,-.08f,r.y);});F.stelle(0);
  Decke D{B,F};D.UH=UK;D.sp=.025f;D.dick=.020f;D.nx=BREIT/D.sp+1.5f;D.ny=LANG/D.sp+1.5f;const float cx=-.27f,sx=.80f,sy=.80f;
  for(int b=0;b<D.ny;b++)for(int a=0;a<D.nx;a++){float u=(a*D.sp-BREIT*.5f),t=(D.ny-1-b)*D.sp;f3 q=V(cx+u*sx,1.515f-t*sy,.62f);q.y+=.10f*(fbm(V(u*2.2f,t*1.3f,9),3)-.45f)*sstep(.10f,.5f,t);q.z+=.075f*wave(V(u*.9f,t*.7f,0),.30f,7,.9f,.8f)+.035f*wave(V(u,t,0),.17f,17,2.1f,.7f);D.x.push_back(q);}
  D.v.assign(D.x.size(),V(0,0,0));const m4 H0=hand(0);auto pk_=[&](float u,float t){return D.id(std::clamp((int)lroundf(u/D.sp),0,D.nx-1),std::clamp(D.ny-1-(int)lroundf(t/D.sp),0,D.ny-1));};
  // zwei gedachte Hände: eine legt den Saum über die Schulter an den Hals, die Faust holt ihn ans Kinn
  std::vector<f3> von;for(int b=0;b<D.ny;b++)for(int a=0;a<D.nx;a++){float t=(D.ny-1-b)*D.sp,u=a*D.sp-SAUM_U;if(t<=TIEF&&fabsf(u)<=GRIFF)von.push_back(D.x[D.id(a,b)]);}
  const float us=.84f,uv=SAUM_U+.185f;const f3 hals=V(-.365f,1.505f,.340f),nacken=V(-.545f,1.500f,.215f),vorn=VORN+V(0,0,.03f);const f3 h0=D.x[pk_(us,0)],n0=D.x[pk_(us-.27f,0)],v0=D.x[pk_(uv,0)];
  auto halte=[&](float w,float k){D.heft.push_back({pk_(us,0),mixf3(h0,hals,w),k});D.heft.push_back({pk_(us-.27f,0),mixf3(n0,nacken,w),k});D.heft.push_back({pk_(uv,0),mixf3(v0,vorn,w),k});};
  D.lauf(300,16,1/100.f,.985f,9.81f,.55f,false,[&](float t){float w=sstep(.05f,.75f,t);fasse(D,H0,1,&von,w,.30f*sstep(.55f,.8f,t));halte(w,.35f);});
  // die leere Seite ist nur hingeworfen: die Ecke ist flach zum Fußende gerutscht, der Rand an ein paar Stellen hereingeschoben, dazwischen staut sich der Stoff zu Falten. Das Laken hält sie fest
  struct Schub{float u,t;f3 d;float hoch;int r;};const Schub SCH[]={{BREIT-.05f,.05f,V(0,0,0),0,2},{BREIT-.42f,.05f,V(0,0,0),0,2},{BREIT-.05f,.42f,V(0,0,0),0,2},{BREIT-.38f,.38f,V(0,0,0),0,3},{BREIT-.05f,.86f,V(-.20f,-.05f,0),.07f,2},{BREIT-.32f,1.08f,V(.03f,.13f,0),.06f,2},{BREIT-.05f,1.34f,V(-.03f,.05f,0),.04f,1},{BREIT-.05f,1.72f,V(-.15f,.09f,0),.06f,2}};
  std::vector<std::pair<int,int>> sp;std::vector<f3> s0;for(int c=0;c<(int)(sizeof(SCH)/sizeof(*SCH));c++)for(int b=-SCH[c].r;b<=SCH[c].r;b++)for(int a=-SCH[c].r;a<=SCH[c].r;a++){int A=lroundf(SCH[c].u/D.sp)+a,Y=D.ny-1-(int)lroundf(SCH[c].t/D.sp)+b;if(A<0||Y<0||A>=D.nx||Y>=D.ny)continue;sp.push_back({D.id(A,Y),c});s0.push_back(D.x[D.id(A,Y)]);}
  D.muM=.86f;D.lauf(230,16,1/100.f,.965f,9.81f,.42f,false,[&](float t){fasse(D,H0,1,nullptr,1,.30f);halte(1,.35f*sat(1-t*1.6f));if(t>.5f)klemm(D);if(t<.62f)for(size_t e=0;e<sp.size();e++){const Schub&c=SCH[sp[e].second];const float w=sstep(.02f,.56f,t);D.heft.push_back({sp[e].first,s0[e]+c.d*w+V(0,0,c.hoch*4*w*(1-w)),.45f});}});
  D.feiner();D.halt=.030f;D.lauf(150,16,1/120.f,.965f,9.81f,.50f,false,[&](float t){fasse(D,H0,1,nullptr,1,.30f*(1-t)+.16f);klemm(D);});D.glatt(D.x,3);
  if(getenv("NUR0")){DECKE=Folge();DECKE.nx=D.nx;DECKE.ny=D.ny;{auto x=D.x;unruhe(x,D.nx,D.ny,D.sp);DECKE.dazu(x);DECKE.dazu(x);}DECKE.fein=feinfalten(D,1.020f,40,.22f,9);{std::vector<float> nahe(D.x.size());for(size_t i=0;i<nahe.size();i++)nahe[i]=F.d(D.x[i]);entschaerfe(DECKE.fein,nahe,D.nx,D.ny);}DECKE.datei(ps,true);return true;}
  DECKE=Folge();DECKE.nx=D.nx;DECKE.ny=D.ny;std::vector<float> nahe(D.x.size(),1.f);std::vector<f3> liegt;for(int f=0;f<=(int)(ENDE*25);f++){auto x=D.x;D.glatt(x,3);F.stelle(f/25.f);pfor(64,[&](size_t s){for(size_t i=x.size()*s/64;i<x.size()*(s+1)/64;i++){float d=F.d(x[i]);if(d<.014f&&!D.frei[i]){x[i]+=F.g(x[i])*std::min(.014f-d,.012f);d=.014f;}nahe[i]=std::min(nahe[i],d);}});
    if(!f)liegt=x;for(int b=0;b<D.ny;b++)for(int a=0;a<D.nx;a++){const float du=BREIT-a*D.sp,t=(D.ny-1-b)*D.sp,w=std::max(sstep(.66f,.34f,du),sstep(1.28f,1.52f,t));f3&q=x[D.id(a,b)];q=mixf3(q,liegt[D.id(a,b)],w);} // weit weg vom Körper liegt die Decke still, sonst kippt dort irgendwann eine Falte um
    unruhe(x,D.nx,D.ny,D.sp);DECKE.dazu(x);if(f==(int)(GRUND*25))DECKE.fein=feinfalten(D,1.020f,40,.22f,9);for(int u=0;u<5;u++){const float t=(f+(u+1)/5.f)/25;F.stelle(t);fasse(D,hand(t),1,nullptr,1,.16f);klemm(D);if(u%3==0)D.suche();D.schritt(1/125.f,12,.965f,9.81f,.50f,false);}}
  entschaerfe(DECKE.fein,nahe,D.nx,D.ny);DECKE.datei(ps,true);fprintf(stderr,"Decke: %zu Punkte %dx%d, %zu Bilder\n",D.x.size(),D.nx,D.ny,DECKE.F.size());return true;}
// ---- Kamera 49: auf Matratzenhöhe vor ihm, Kamera 50: schräg von oben, das ganze Bett. Ab 57 Prüfansichten
Cam kam(int s,float x,double,bool hoch){Cam c;f3 j=V(rausch(x*.8f,1),rausch(x*.8f,2),rausch(x*.9f,3))*.0040f;
  if(s==50){c.p=V(1.70f,-.55f-.01f*x,.85f)+j;c.t=V(-.20f,1.10f,.15f)+j*.6f;c.fov=34;c.roll=.02f;c.ap=.0030f;c.focus=simd_length(c.p-V(-.25f,1.3f,.2f));}
  else if(s>=57){static const f3 P[5][2]={{V(.16f,1.50f,.24f),V(-.22f,1.44f,.15f)},{V(.02f,1.44f,.52f),V(-.22f,1.44f,.15f)},{V(.45f,1.50f,.42f),V(-.22f,1.46f,.16f)},{V(-.05f,1.05f,2.7f),V(-.05f,1.051f,0)},{V(.9f,.2f,.9f),V(-.25f,1.2f,.12f)}};c.p=P[(s-57+2)%5][0];c.t=P[(s-57+2)%5][1];c.fov=s==58?46:38;c.ap=.0005f;c.focus=simd_length(c.p-c.t);c.roll=0;return c;}
  else{const f3 z=V(-.24f,1.13f,.235f);/* Rücken und Knie, der Kopf bleibt angeschnitten */c.p=V(1.16f,1.43f,.205f);c.p+=simd_normalize(z-c.p)*(.04f*sstep(-1.f,7.f,x))+j;c.t=z+j*.6f;c.fov=22.5f;c.roll=.003f*rausch(x*.7f,9);c.ap=.0060f;c.focus=1.36f;}
  if(hoch)c.fov=2*atanf(tanf(c.fov*M_PI/360)*1.35f)*180/M_PI;return c;}
void licht(const Licht&L,int s,float,double,const Audio&){if(getenv("VORN"))L(V(1.2f,1.9f,1.1f),V(-.25f,1.4f,.15f),.35f,.35f,V(1,1,1)*30.f); // nur zum Prüfen: Licht von vorn auf Faust und Saum
  L(V(-6.6f,4.00f,3.80f),V(0,1.35f,.1f),.03f,.03f,V(1,.85f,.65f)*110000.f);L(V(-2.04f,2.23f,1.05f),V(0,2.23f,1.05f),.49f,.43f,V(1,1,1)*17.f);L(V(-2.04f,2.03f,0),V(0,2.03f,0),.69f,.30f,V(1,1,1)*10.f);
  if(s!=50)L(V(.52f,1.24f,.075f),V(-.20f,1.42f,.17f),.10f,.16f,V(1,1,1)*1.3f);} // Widerschein vom Lichtstreif auf der Decke vor ihm: hebt nur Faust und Saum aus dem Dunkel
void dinge(Mesh&m,int,float x,double,const Motion&,Phone&ph){ph.c=V(0,0,-9);ph.u=ph.v=V(0,0,0);zeichneFolge(m,KISSEN,x,M_PILLOW);if(getenv("OHNEDECKE"))return;std::vector<f3> p;DECKE.bei(x,p);BILD.zeichne(m,p,DECKE.nx,DECKE.ny,M_BLANKET,&DECKE.fein);}
const Lage S{"kauer",412,bett,kam,licht,nullptr,nullptr,dinge,nullptr,nullptr,true,true,true,true};
MELDE(S)
}
