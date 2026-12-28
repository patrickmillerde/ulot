// Regie: Kamera, Licht, Projektion – alles, was im Zimmer zu sehen ist, steht hier. Der Schnitt steht in schnitt.h
#include "schnitt.h"
#include "lage.h"
#include "maske.h"
#include "decke.h"
static double beat(double t){return (t-DROP)/BEAT;}
extern bool RISS; // siehe goo.cpp
extern f3 BRUST; // wo die Hände sich treffen, in der Haltung dieses Bildes (daemon.cpp)
static double POSEV=0; // dasselbe nur für die Körperhaltung (Cut::pb)
static double PLANV=0; // Songzeit minus Regiezeit in s (Cut::hb): der Schnittplan läuft in Songzeit, Körper, Körner und Licht in Regiezeit
static int shotAt(double t){int i=hostCut(beat(t));return i<0?0:PLAN[i].cam;}
static bool flash(int s){return s>=11&&s<=17;}
static m4 mat(const Cam&c){f3 z=simd_normalize(c.p-c.t),x=simd_normalize(simd_cross(fabsf(z.z)>.99f?V(0,1,0):V(0,.02f,1),z));if(fabsf(z.z)>.62f)x=simd_normalize(simd_cross(V(0,1,0),z));f3 y=simd_cross(z,x);f3 X=x*cosf(c.roll)+y*sinf(c.roll),Y=y*cosf(c.roll)-x*sinf(c.roll);m4 m;m.columns[0]=simd_make_float4(X,0);m.columns[1]=simd_make_float4(Y,0);m.columns[2]=simd_make_float4(z,0);m.columns[3]=simd_make_float4(c.p,1);return m;}
static double LAGE_ZEIT=-1; // Einzelprobe einer eigenen Haltung
static double phase(int s,double t){if(const char*e=getenv("XP"))return atof(e);if(LAGE_ZEIT>=0)return LAGE_ZEIT;t+=PLANV;int i=hostCut(beat(t));if(i<0||PLAN[i].cam!=s)return 1;return t-(DROP+cutIn(i)*BEAT);}
static Cam camera(int s,double t,bool vert,bool shake=false,double x_=-1){Cam c;float x=x_>=0?x_:phase(s,t);if(s>=41)return lageJetzt()->kamera(s,x,t,vert);float kk=kickAt(t);
  auto top=[&](float px,float py,float z,float fov,float roll){c.p=V(px,py,z);c.t=V(px,py+.004f,0);c.fov=fov;c.roll=roll;c.ap=.0036f;c.focus=z-.17f;};
  auto look=[&](f3 p,f3 t,float fov,float roll){c.p=p;c.t=t;c.fov=fov;c.roll=roll;c.ap=.0016f;c.focus=simd_length(p-t);};
  switch(s){
  case 1:{const f3 j=V(vnoise(V(x*.9f,s*3.f,1))-.5f,vnoise(V(x*.8f,s*3.f,2))-.5f,vnoise(V(x*1.0f,s*3.f,3))-.5f);look(V(.60f-.02f*x,1.34f,.44f)+j*.025f,V(-.03f,1.385f,.17f)+j*.012f,18,.12f+.02f*j.x);c.ap=.0070f;c.focus=simd_length(c.p-V(.02f,1.34f,.18f));break;} // flach über die Brust, Staub im Gegenlicht
  // Seit Fassung 19 filmt hier jemand mit der Hand: tief, verdeckt, gegen das Fenster. Alte Kameras: alt/src_v18/regie.h
  case 3:{const f3 j=V(vnoise(V(x*.9f,s*3.f,1))-.5f,vnoise(V(x*.8f,s*3.f,2))-.5f,vnoise(V(x*1.0f,s*3.f,3))-.5f);look(V(1.15f-.012f*x,1.95f,.30f)+j*.025f,V(-.02f,1.08f,.21f)+j*.012f,22,.05f+.02f*j.x);c.ap=.0070f;c.focus=1.28f;break;} // vom Nachttisch flach über den Körper, Kopf außerhalb
  case 4:{const f3 j=V(vnoise(V(x*.9f,s*3.f,1))-.5f,vnoise(V(x*.8f,s*3.f,2))-.5f,vnoise(V(x*1.0f,s*3.f,3))-.5f);look(V(.78f-.02f*x,1.18f,.62f)+j*.025f,V(-.01f,1.32f,.15f)+j*.012f,25,-.12f+.02f*j.x);c.ap=.0045f;c.focus=simd_length(c.p-V(.02f,1.36f,.17f));break;} // Leinwand für die Projektion: Brust ohne Kopf
  case 5:{const f3 j=V(vnoise(V(x*.9f,s*3.f,1))-.5f,vnoise(V(x*.8f,s*3.f,2))-.5f,vnoise(V(x*1.0f,s*3.f,3))-.5f);look(V(1.02f,-.62f,.50f)+j*.03f,V(-.12f,1.30f,.20f)+j*.02f,30,-.03f+.02f*j.x);c.ap=.0060f;c.focus=2.1f;break;} // vom Fußende über die Decke hinweg gegen das Fenster
  case 7:look(V(-.02f+.010f*x,1.16f,.68f-.03f*x),V(.03f,1.305f,.16f),32,.22f-.04f*x);c.ap=.0040f;break;
  case 9:look(V(1.16f,1.02f+.03f*x,.33f),V(.0f,1.31f,.235f),30,-.05f);c.ap=.0052f;c.focus=1.10f;break;              // von der Seite, gegen das Fenster
  case 10:look(BRUST+V(.020f+.010f*x,-.085f,.300f-.012f*x),BRUST+V(.000f,.004f,.014f),31,.50f+.05f*x);c.ap=.0030f;c.focus-=.012f;break;       // ganz nah: die verschränkten Finger
  case 18:look(V(.56f,.86f+.02f*x,.60f),V(.0f,1.40f,.17f),19,-.05f);c.ap=.0050f;c.focus=simd_length(c.p-V(.02f,1.26f,.22f));break; // vom Fußende
  case 19:{const f3 j=V(vnoise(V(x*.9f,s*3.f,1))-.5f,vnoise(V(x*.8f,s*3.f,2))-.5f,vnoise(V(x*1.0f,s*3.f,3))-.5f);look(V(1.55f,-.95f+.02f*x,1.05f)+j*.03f,V(-.35f,1.35f,.25f)+j*.02f,38,.02f+.02f*j.x);c.ap=.0040f;c.focus=2.6f;break;} // von der Tür: das Zimmer, er klein darin
  case 20:look(V(.50f-.012f*x,1.44f,.56f),V(.42f-.02f*x,1.475f,.03f),30,.42f+.03f*x);c.ap=.0040f;break;               // Arm: Charly kriecht herauf
  case 21:if(beat(t)>380){float u=sstep(0.f,6.6f,x);u=.35f*(x/6.6f)+.65f*u;look(V(mixf(1.95f,2.62f,u),mixf(1.06f,1.53f,u),mixf(.50f,.31f,u)),V(mixf(.0f,.10f,u),mixf(1.18f,1.49f,u),.095f),mixf(33.f,31.f,u),0);c.ap=.0045f;c.focus=mixf(1.92f,2.46f,u);break;} // Schluss: eine Rückfahrt über den Nachttisch, er bleibt schwarz vor dem Fenster
    look(V(2.05f-.03f*x,1.05f,.52f),V(.0f,1.17f,.08f),34,.0f);c.ap=.0050f;c.focus=2.0f;break;                    // Bett quer, Höhe der Matratze: gleiches Bild wie das Paar
  case 22:{const f3 j=V(vnoise(V(x*.9f,s*3.f,1))-.5f,vnoise(V(x*.8f,s*3.f,2))-.5f,vnoise(V(x*1.0f,s*3.f,3))-.5f);look(V(.34f-.01f*x,1.13f+.01f*x,.50f)+j*.025f,V(.03f,1.42f,.14f)+j*.012f,24,-.22f+.02f*j.x);c.ap=.0060f;c.focus=simd_length(c.p-V(.03f,1.44f,.13f));break;} // LEFTOVER
  // Nur im letzten Drop: neue Blicke
  case 2:{const float y=.70f+.42f*x;look(V(.17f-.03f*x,y,.36f-.015f*x),V(-.10f,y+.62f,.17f),46,.10f-.05f*x);c.ap=.0040f;c.focus=.42f;break;}        // Flug über den Körper wie über Land
  case 6:{const f3 j=V(vnoise(V(x*.9f,s*3.f,1))-.5f,vnoise(V(x*.8f,s*3.f,2))-.5f,vnoise(V(x*1.0f,s*3.f,3))-.5f);const float w=-.35f+.30f*x;look(V(.03f+.56f*cosf(w),1.36f+.56f*sinf(w),.60f)+j*.04f,V(-.01f,1.37f,.17f),23,.25f-.5f*x);c.ap=.0060f;c.focus=.70f;break;} // die Kamera taumelt dicht um seine Brust
  case 8:look(V(.07f,2.02f-.02f*x,.66f+.03f*x),V(.02f,1.18f,.12f),40,.03f);c.ap=.0046f;c.focus=.80f;break;             // über den Scheitel den Körper hinunter
  case 39:look(BRUST+V(.33f-.02f*x,-.23f+.03f*x,.185f),BRUST+V(-.012f,.012f,.004f),29,-.03f);c.ap=.0034f;break;       // flach über der Haut: die beiden Hände gegen das Fenster
  // Das Zimmer ohne ihn oder um ihn herum
  case 28:look(V(1.25f,.95f-.02f*x,.62f),V(-1.1f,1.62f,.42f),32,0);c.ap=.0022f;c.focus=3.2f;break;                       // übers Bett zum Fenster
  case 29:look(V(-.05f,1.02f+.02f*x,.62f),V(-1.5f,1.75f,.55f),38,0);c.ap=.0022f;c.focus=2.05f;break;                     // Fenster und Vorhang
  case 30:look(V(-.35f,-2.05f+.03f*x,.42f),V(-1.62f,-.95f,-.30f),36,.05f);c.ap=.0030f;c.focus=1.75f;break;               // Müllsäcke am Boden
  case 36:look(V(1.78f,1.02f+.015f*x,.40f),V(1.18f,1.69f,.03f),27,.04f);c.ap=.0034f;c.focus=.95f;break;                  // Nachttisch: Glas, Handy, Rest der Nacht
  case 37:look(V(.75f,-.70f,.62f-.02f*x),V(2.05f,-1.70f,-.38f),34,-.05f);c.ap=.0030f;c.focus=1.85f;break;                // Kleiderhaufen
  case 38:look(V(2.35f,-2.05f+.03f*x,1.35f),V(-.55f,1.10f,.10f),46,0);c.ap=.0012f;c.focus=4.0f;break;                    // das ganze Zimmer von der Tür aus
  case 40:look(V(-.75f,1.70f,1.02f+.01f*x),V(-2.0f,2.16f,.96f),31,-.03f);c.ap=.0030f;c.focus=1.30f;break;                // der geklebte Sprung in der Scheibe
  // Mit Sturmhaube: er singt. 31 Porträt mit Brust, 33 ganz nah auf Mund und Auge, 34 über die Stirn, 35 und 32 Beine vom Fußende
  case 31:{const f3 j=V(vnoise(V(x*.9f,s*3.f,1))-.5f,vnoise(V(x*.8f,s*3.f,2))-.5f,vnoise(V(x*1.0f,s*3.f,3))-.5f);look(V(.36f-.01f*x,1.98f,.40f)+j*.02f,V(-.02f,1.22f,.15f)+j*.01f,34,-.16f);c.ap=.0075f;c.focus=simd_length(c.p-V(.02f,1.36f,.16f));break;} // seine eigene Sicht, der Kopf nur als Schatten am Rand
  case 33:look(V(.46f,1.24f+.006f*x,.46f),V(.035f,1.428f,.130f),26,-.40f);c.ap=.0040f;c.focus=simd_length(c.p-V(.05f,1.46f,.17f));break; // Schlüsselbein, Bund der Maske: der Mund bleibt draußen
  case 34:{const f3 j=V(vnoise(V(x*.9f,s*3.f,1))-.5f,vnoise(V(x*.8f,s*3.f,2))-.5f,vnoise(V(x*1.0f,s*3.f,3))-.5f);look(V(.40f,1.16f,.34f)+j*.025f,V(-.05f,1.39f,.13f)+j*.012f,24,-.30f+.02f*j.x);c.ap=.0080f;c.focus=simd_length(c.p-V(.02f,1.40f,.16f));break;} // Schlüsselbein, Staub
  case 35:look(V(.34f-.03f*x,-.86f+.03f*x,1.30f),V(.02f,.80f,.06f),41,-.05f);c.ap=.0026f;c.focus=1.62f;break;
  case 32:{const f3 h=deckeHand(1,t);const f3 z=V(h.x-.06f,h.y-.02f,.14f);look(z+V(-.46f+.02f*x,-.62f+.02f*x,.46f),z,34,-.05f);c.ap=.0026f;c.focus=simd_length(c.p-h);break;}
  case 27:look(V(.92f,1.28f+.010f*x,.34f),V(.0f,1.365f,.17f),14.5f,-.04f);c.ap=.0050f;c.focus=.90f;break; // Flanke von der Seite: die Hand lässt los
  case 26:{const f3 j=V(vnoise(V(x*.9f,s*3.f,1))-.5f,vnoise(V(x*.8f,s*3.f,2))-.5f,vnoise(V(x*1.0f,s*3.f,3))-.5f);look(V(.52f-.01f*x,1.26f+.01f*x,.36f)+j*.025f,V(-.03f,1.37f,.16f)+j*.012f,19,-.20f+.02f*j.x);c.ap=.0075f;c.focus=simd_length(c.p-V(.02f,1.36f,.17f));break;} // flach über die Rippen, Kopf außerhalb
  case 23:look(V(.46f,1.46f-.006f*x,.40f),V(.088f,1.600f,.130f),19,-.34f);c.ap=.0046f;c.focus=.475f;break;           // Kragen, Kiefer, Mund: die Augen bleiben draußen
  case 24:look(V(-.44f,1.13f+.012f*x,.40f),V(-.055f,1.275f,.125f),30,.20f);c.ap=.0040f;c.focus=.46f;break;               // Rippen, Atem
  case 25:look(V(-.62f,.62f+.01f*x,.62f),V(-.56f,1.10f,.03f),32,.12f);c.ap=.0036f;c.focus=.74f;break;                          // Hand im Laken
  case 11:look(V(-.13f,1.03f,.90f),V(.01f,1.275f,.16f),40,.38f);break;
  case 13:look(V(-.06f,1.10f,2.70f),V(.05f,1.37f,0),42,.07f);break;
  case 17:{const f3 j=V(vnoise(V(x*.9f,s*3.f,1))-.5f,vnoise(V(x*.8f,s*3.f,2))-.5f,vnoise(V(x*1.0f,s*3.f,3))-.5f);look(V(.10f,.80f+.02f*x,.36f)+j*.025f,V(-.06f,1.34f,.19f)+j*.012f,24,.10f+.02f*j.x);c.ap=.0070f;c.focus=simd_length(c.p-V(.0f,1.33f,.18f));break;} // von der Fensterseite dicht über die Brust
  default:top(.09f,1.37f,2.98f-.06f*x,31,.012f+.004f*x);}
  bool wide=s==0||s==3||s==5||s==13||s==19;if(vert){c.fov=2*atanf(tanf(c.fov*M_PI/360)*(wide?1.32f:1.35f))*180/M_PI;if(wide){c.p.x-=.09f;c.t.x-=.09f;}}
  if(flash(s)){if(shake){float d=c.focus;c.p+=V(.010f,-.006f,.004f)*d*(1+.6f*nz(s,3));c.t+=V(.034f+.02f*nz(s,1),-.016f,0)*d;c.roll+=.035f+.02f*nz(s,2);}return c;}
  f3 j=V(nz(t*1.3f,1),nz(t*1.3f,2),0)*.0035f+V(nz(t*24,6),nz(t*24,7),0)*.0070f*kk;c.p+=j;c.t+=j*.7f;c.roll+=.0012f*nz(t*1.1f,9)+.006f*kk*nz(t*22,10);return c;}
// Ausschnitt, in dem Körner gebraucht werden, dazu Dichte und Größe
static void view(int s,const Cam&c,bool vert,f3&lo,f3&hi,float&dens,float&size){if(s>=41){lo=V(-4,-4,-1);hi=V(4,4,3);dens=1.2f;size=1;return;}float d=simd_length(c.p-c.t),h=d*tanf(c.fov*M_PI/360),w=h*(vert?.5625f:1.7778f);float r=sqrtf(w*w+h*h)*1.12f+.08f;if(s==9||s==18||s==21||s==27){lo=V(-1.3f,.4f,-1);hi=V(1.7f,2.1f,2);dens=1.15f;size=1.35f;return;}if(d>1.6f){lo=V(-2,-2,-1);hi=V(2,3,2);dens=1;size=1.75f;return;}lo=V(c.t.x-r,c.t.y-r,-1);hi=V(c.t.x+r,c.t.y+r,2);dens=2.1f;size=.92f;}
#include "zimmer.h"
constexpr float PHONE=1.1f;
// Stärke der Projektion: blendet mit dem Schnitt ein und aus
static float projektion(double t,int&cut){double b=beat(t+PLANV);int i=hostCut(b);cut=i;if(i<0||!PLAN[i].film)return 0;return sstep(cutIn(i)-.1f,cutIn(i)+.5f,b)*(1-.35f*sstep(cutOut(i)-1.2f,cutOut(i),b));}
// Theaterlicht: eine einzige harte Lampe von draußen. Sie atmet mit der Musik, geht vor dem Drop fast aus und reißt beim Drop auf.
static float lampe(double t,const Audio&A){float b=beat(t);float k;if(b<0)k=mixf(.70f,.55f,sstep(-32,-16,b))*(1-.40f*sstep(-7,-.6f,b));else k=1.30f+.75f*expf(-b*.9f);if(b>0)k*=.90f+.16f*A.subAt(t);k*=1-.25f*sstep(24,32,b);k+=1.5f*expf(-powf((b+42.2f)/1.7f,2));if(b>380)k=(RISS&&b>=399.85f?1.22f+.95f*expf(-(b-399.85f)*.9f):mixf(mixf(1.05f,.42f,sstep(391.5f,394,b)),1.30f,RISS?0.f:sstep(398,404,b)))*(b<394?.90f+.16f*A.subAt(t):1.f);if(RISS)k*=1-sstep(431.2f,433.9f,b);int c;return k*(1-.80f*projektion(t,c));} // am Ende geht das Licht aus
static f3 lampenort(double t){float b=beat(t);if(b>(RISS?399.85f:397.f)){float u=sstep(399,424.5f,b);return V(-6.2f,mixf(RISS?4.05f:5.1f,3.24f,u),mixf(RISS?2.92f:3.15f,2.66f,u));} // Morgensonne: steigt vom Bauch hinauf bis über die Augen
  f3 p=V(-6.4f,3.9f,3.25f);float u=sstep(-45.f,-39.f,b),u2=sstep(-24.f,-12.f,b);return V(mixf(-6.0f,p.x,u2),mixf(mixf(6.3f,2.40f,u),p.y,u2),mixf(mixf(b<-48.f?2.3f:2.92f,3.05f,u),p.z,u2));} // Auto fährt vorbei: das Fensterkreuz wandert übers Bett
// Reihenfolge: 0 Lampe (durch die nasse Scheibe), 1/2 Nachthimmel in den Fensterflächen, 3 Projektor
template<class R> static void lights(R&rect,int s,double t,const Audio&A){(void)s;if(getenv("HELL")){rect(V(-2.6f,2.2f,2.6f),V(0,1,0),.35f,.35f,V(1,1,1)*60);rect(V(1.5f,-.5f,3.2f),V(0,1,0),.9f,.9f,V(1,1,1)*.8f);return;}if(s>=41){lageJetzt()->licht([&](f3 a,f3 b,float w,float h,f3 e){rect(a,b,w,h,e);},s,(float)phase(s,t),t,A);return;}float k=lampe(t,A);float seite=s==9||s==27?.85f:s==18||s==21?1.35f:1.f;
  f3 lo=lampenort(t);if(s==22){lo=V(-5.6f,2.72f,3.35f);k*=.66f;} // für die Nahaufnahme versetzt, damit das Fenster bis auf den Bauch reicht
  if(maskeAn()&&(s==26||s==31||s==33||s==34)&&!RISS)lo.z-=1.0f; // sonst fängt nur die Nasenspitze Licht und sieht aus wie ein Pflaster
  if(getenv("LO")){float x,y,z;sscanf(getenv("LO"),"%f,%f,%f",&x,&y,&z);lo+=V(x,y,z);}
  rect(lo,V(0,1.35f,.1f),.030f,.030f,V(1.0f,.85f,.65f)*(6400*13.5f*k*seite));
  if(s==9||s==27){rect(V(.60f,-.02f,.22f),V(.12f,1.30f,.28f),.030f,.030f,V(1,.95f,.88f)*(900*k));} // streift über die Rippen
  if(maskeAn()&&(s==23||s==26||s==31||s==33||s==34))rect(V(.95f,1.42f,.46f),V(.10f,1.62f,.16f),.075f,.040f,V(.85f,.95f,1.f)*((beat(t)<0?25.f:30.f)*(RISS?1-sstep(431.6f,434.f,beat(t)):1.f))); // das Handy auf dem Nachttisch leuchtet ihm auf Mund und Maske
  else if(s==23)rect(V(.62f,2.15f,.40f),V(.10f,1.63f,.12f),.040f,.040f,V(.85f,.95f,1.f)*(beat(t)<0?85.f:60.f)); // Handylicht, nur ein Rest
  // Einstellung 26 bekommt kein Aufhelllicht: das Gesicht bleibt schwarz, nur die Kante steht im Fensterlicht
  if(s==35||s==32)rect(V(-1.60f,.95f,1.25f),V(-.02f,.34f,.10f),.05f,.05f,V(1,.94f,.85f)*((s==35?900:760)*k)); // streift flach über die Decke: jede Falte wirft Schatten
  if(s==18)rect(V(1.30f,.30f,1.05f),V(.02f,1.25f,.24f),.06f,.06f,V(.9f,.95f,1.f)*(80*k)); // vom Fußende: ein Hauch auf Rippen und schwarzer Hand, sonst schwarz auf schwarz
  if(s==25)rect(V(-1.45f,1.75f,.30f),V(-.60f,1.15f,.05f),.030f,.030f,V(1,.95f,.88f)*(170*k));
  if(s==21&&beat(t)<0)rect(V(.75f,2.55f,.55f),V(.05f,1.35f,.15f),.030f,.030f,V(.9f,.95f,1.f)*(230*k));
  float sk=(beat(t)<0?.55f:beat(t)>397?mixf(.8f,1.9f,sstep(398,424,beat(t))):.80f)*(s==9?1.5f:s==24?4.2f:s==21||s==22?2.0f:1.f)*(RISS?1-.94f*sstep(431.f,434.f,beat(t)):1.f);rect(V(-2.04f,2.23f,1.05f),V(0,2.23f,1.05f),.49f,.43f,V(1,1,1)*3.0f*sk);rect(V(-2.04f,2.03f,0),V(0,2.03f,0),.69f,.30f,V(1,1,1)*1.6f*sk);}
