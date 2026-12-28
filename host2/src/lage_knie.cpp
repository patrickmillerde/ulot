// Lage „knie“ (Einstellungen 51 und 52): Rückenlage, das linke Knie steht unter der Decke hoch, beide Hände liegen auf dem Gesicht.
// Haltung: tools/lage_knie.py -> data/knie/{koerper,bewegung,lider,kopf}.bin. Stoff wird hier gerechnet -> bett.bin (Laken, Kissen), stoff.bin (Decke und Kissen je Bild).
#include "common.h"
#include <functional>
#include "lage.h"
namespace{
#include "bettdecke.h"
constexpr float ENDE=6.04f,GRUND=2.6f;
Bahn KOPF;Folge KISSEN,DECKE;DeckenBild BILD;
bool bett(Bed&B,const char*cache){const Body&K=B.body;const std::string ps=daten("stoff.bin"),pk=daten("kissen.bin");KOPF.lade(daten("kopf.bin"));matratze(B,[](size_t){return true;});
  if(FILE*f=fopen(cache,"rb")){bool ok=get(f,B.sheet)&&get(f,B.pillow);fclose(f);if(ok&&KISSEN.datei(pk,false)&&DECKE.datei(ps,false))return true;}
  float zt=0;for(auto&q:K.rest)zt=std::max(zt,q.z);if(B.sheet.x.empty())laken(B,1.032f,1.026f,V(-.045f,.015f,0),-.048f,13);
  std::vector<float> U(UN*UN,-1.f);for(auto&q:B.sheet.x)hoehe(U,q,0);
  if(KISSEN.F.empty()||getenv("NEUKISSEN")){KissenPlan P;P.o=V(.02f,1.800f,.12f);P.dreh=.06f;P.luft=.0185f;P.kopf=[&,zt](size_t k){return zt-K.rest[k].z<.30f&&fabsf(K.rest[k].x)<.11f;};kissen(B,P,U,KOPF,ENDE,GRUND,KISSEN);KISSEN.datei(pk,true);}
  if(FILE*f=fopen(cache,"wb")){put(f,B.sheet);put(f,B.pillow);fclose(f);}
  // Decke: fällt flach aufs hohe Knie, die Seiten sacken nach. Oben hat er sie bis zum untersten Rippenbogen heruntergeschoben, dort liegt sie in Stauchfalten
  Koerper F(K,daten("bewegung.bin"),[&](size_t k){return K.p[k].y<1.36f&&fabsf(K.rest[k].x)<.27f;},[&](size_t k){return .014f*sstep(.13f,.09f,K.rest[k].z)*sstep(-.02f,-.08f,K.rest[k].y);});F.stelle(0);Decke D{B,F};D.UH=U;D.sp=.025f;const float W=2.08f,L=2.02f;D.nx=W/D.sp+1;D.ny=L/D.sp+1;std::vector<float> Y(D.ny);float yy=0;for(int b=0;b<D.ny;b++){Y[b]=yy;yy+=D.sp*mixf(.94f,.46f,sstep(.60f,.97f,b/(float)D.ny));}
  for(int b=0;b<D.ny;b++)for(int a=0;a<D.nx;a++){float t=b/(float)D.ny,k=sstep(.45f,.95f,t),u=(a-(D.nx-1)*.5f)*D.sp*.90f+.03f,v=Y[b]-yy+1.215f;v+=.17f*(fbm(V(u*2.4f,t*1.4f,9),3)-.45f)*k-.17f*sstep(.22f,.75f,u)*k+.10f*sstep(-.25f,-.8f,u)*k;const float an=.10f;f3 q=V(u*cosf(an)-(v-.7f)*sinf(an),.7f+u*sinf(an)+(v-.7f)*cosf(an),.56f);q.z+=mixf(.02f,.06f,k)*wave(V(u*mixf(1,.42f,k),v,0),mixf(.30f,.17f,k),7,mixf(.5f,1.45f,k),.55f);D.x.push_back(q);}
  D.v.assign(D.x.size(),V(0,0,0));D.lauf(330,16,1/100.f,.985f,9.81f,.55f,false);D.lauf(90,16,1/100.f,.96f,9.81f,.55f,false);
  D.feiner();D.halt=.031f;D.lauf(150,16,1/120.f,.965f,9.81f,.50f,false);D.glatt(D.x,4);if(getenv("NUR0")){DECKE=Folge();DECKE.nx=D.nx;DECKE.ny=D.ny;DECKE.dazu(D.x);DECKE.dazu(D.x);DECKE.fein=feinfalten(D,1.020f,40,.22f,9);{std::vector<float> nahe(D.x.size());for(size_t i=0;i<nahe.size();i++)nahe[i]=F.d(D.x[i]);entschaerfe(DECKE.fein,nahe,D.nx,D.ny);}DECKE.datei(ps,true);return true;}
  DECKE=Folge();DECKE.nx=D.nx;DECKE.ny=D.ny;std::vector<float> nahe(D.x.size(),1.f);for(int f=0;f<=(int)(ENDE*25);f++){auto x=D.x;D.glatt(x,3);F.stelle(f/25.f);pfor(64,[&](size_t s){for(size_t i=x.size()*s/64;i<x.size()*(s+1)/64;i++){float d=F.d(x[i]);if(d<.014f&&!D.frei[i]){x[i]+=F.g(x[i])*std::min(.014f-d,.012f);d=.014f;}nahe[i]=std::min(nahe[i],d);}});DECKE.dazu(x);if(f==(int)(GRUND*25))DECKE.fein=feinfalten(D,1.020f,40,.22f,9);for(int u=0;u<5;u++){F.stelle((f+(u+1)/5.f)/25);if(u%3==0)D.suche();D.schritt(1/125.f,12,.965f,9.81f,.50f,false);}}
  entschaerfe(DECKE.fein,nahe,D.nx,D.ny);DECKE.datei(ps,true);fprintf(stderr,"Decke: %zu Punkte %dx%d, %zu Bilder\n",D.x.size(),D.nx,D.ny,DECKE.F.size());return true;}
// ---- Kamera 51: im Profil gegen das Fenster, Kamera 52: vom Kopfende auf Brust und Hände. Ab 57 Prüfansichten
Cam kam(int s,float x,double,bool hoch){Cam c;f3 j=V(rausch(x*.8f,1),rausch(x*.8f,2),rausch(x*.9f,3))*.0045f;
  if(s==52){c.p=V(.60f-.006f*x,2.26f-.008f*x,.50f)+j;c.t=V(.085f,1.42f,.25f)+j*.6f;c.fov=36;c.roll=-.03f;c.ap=.0045f;c.focus=.80f;}
  else if(s>=57){static const f3 P[3][2]={{V(1.35f,.10f,.95f),V(.05f,.95f,.15f)},{V(0,.95f,2.75f),V(0,.955f,0)},{V(-1.7f,1.6f,.75f),V(.05f,1.10f,.15f)}};c.p=P[s-57][0];c.t=P[s-57][1];c.fov=s==58?46:42;c.ap=.0005f;c.focus=simd_length(c.p-c.t);c.roll=0;return c;}
  else{c.p=V(2.25f-.010f*x,1.16f+.012f*x,.35f)+j;c.t=V(.0f,1.10f+.006f*x,.322f)+j*.5f;c.fov=29.5f;c.roll=.003f*rausch(x*.7f,9);c.ap=.0050f;c.focus=2.1f;}
  if(hoch)c.fov=2*atanf(tanf(c.fov*M_PI/360)*1.35f)*180/M_PI;return c;}
void licht(const Licht&L,int s,float,double,const Audio&){const float h=s==52?1.35f:1.7f;L(V(-6.2f,3.90f,2.70f),V(0,1.35f,.1f),.03f,.03f,V(1,.85f,.65f)*78000.f);L(V(-2.04f,2.23f,1.05f),V(0,2.23f,1.05f),.49f,.43f,V(1,1,1)*(11.4f*h));L(V(-2.04f,2.03f,0),V(0,2.03f,0),.69f,.30f,V(1,1,1)*(6.f*h));
  if(s!=52)L(V(-1.15f,.45f,1.75f),V(-2.f,.75f,.55f),.25f,.25f,V(1,1,1)*3.4f);} // Straßenlicht auf der Fensterwand: davor steht das Knie als dunkles Dreieck
void dinge(Mesh&m,int,float x,double,const Motion&,Phone&ph){ph.c=V(0,0,-9);ph.u=ph.v=V(0,0,0);zeichneFolge(m,KISSEN,x,M_PILLOW);if(getenv("OHNEDECKE"))return;std::vector<f3> p;DECKE.bei(x,p);BILD.zeichne(m,p,DECKE.nx,DECKE.ny,M_BLANKET,&DECKE.fein);}
const Lage S{"knie",150,bett,kam,licht,nullptr,nullptr,dinge,nullptr,nullptr,true,true,true,true};
MELDE(S)
}
