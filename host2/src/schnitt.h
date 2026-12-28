// Schnittplan: ein Plan für Renderer (host2) und Schnitt (schnitt). Zeiten in Schlägen ab dem Drop.
#pragma once
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <cstdio>
enum Blende{HART=0,LICHT,PULVER,SCHATTEN,LANDUNG,RUTSCH,SCHWARZ,ANLAUF,FRISST,ZUENDEN}; // wie die Einstellung hereinkommt. ANLAUF: Kamera läuft erst an, die ersten Bilder sind überbelichtet. FRISST: Körner fressen das Bild von (gx,gy) aus auf. ZUENDEN: Neonröhre springt an
enum Machart{HAND=1,RUCK=2,WACHE=4,KOPIE=8,NACHZUG=16,SPIEGEL=32,NEON=64,GLATT=128,TRAUM=256}; // TRAUM: Erinnerung durch eine kaputte Kamera (nur Zimmerbilder, siehe traum() in schnitt.cpp). Handkamera, Ransprünge auf Bassdrum und Snare, Überwachungsbild, Fotokopie, Nachzieher, gespiegelt, Neonlicht hell umgesetzt, Stroboskop geglättet
struct Cut{double a,b;int cam;const char*film;double src;double tempo;int bl;double len;float ev;int st=0;float z=1,cx=.5f,cy=.5f;float gx=0,gy=0,gr=0,gd=0,gz=0;double hb=-999,pb=-999;float sx=0,sy=0,sb=0,sw=0;}; // hb: Regie-Schlag, ab dem Körper, Körner und Licht spielen (siehe um()).
// // cam 0: Archivbild voll. cam>0 mit film: Film liegt als Projektion auf Körper und Bett. z,cx,cy: Ausschnitt. Gesicht nie sauber zeigen: um (gx,gy) im Umkreis gr (Bildhöhen) gd Blenden dunkler und mit Stärke gz verzogen
#define ZIMMER(c) c,nullptr,0,1
// Regie-Zeitpunkt: um({...},hb) spielt im Zimmer das, was ab Schlag hb passiert, statt der Songstelle. hb und a müssen denselben Rest durch 4 haben, dann bleiben die Körner im Beat.
// -160..-50 fast frei von Körnern, -48..0 sie breiten sich aus, 0..32 Rücken und Einschlag, 32..160 ganz bedeckt, 391..426 sie lassen los (morgens)
constexpr Cut um(Cut c,double hb){c.hb=hb;return c;}
constexpr Cut streif(Cut c,float x,float y,float breit,float winkel){c.sx=x;c.sy=y;c.sb=breit;c.sw=winkel;return c;} // Glitch-Streifen auf einem Zimmerbild: Mitte in Bildanteilen, Breite in Bildhöhen, Winkel im Bogenmaß
constexpr Cut bogen(Cut c,double pb){c.pb=pb;return c;} // nur die Körperhaltung ab Schlag pb (0: Rücken geht hoch, 12: zweites Aufbäumen), Körner und Licht bleiben an der Songstelle
#define ZIMMERAB(c,s) c,nullptr,s,1 // eigene Haltung (LAGE), deren Ablauf erst bei s Sekunden einsteigt
static const Cut PLAN_A[]={
  // Der Weg in die Nacht
  {-48,-45,   0,"neu/nachtbus_253",445.6,1,   HART,0,.3f},                            // Nachtbus, Camden
  {-45,-43.5, 0,"neu/nachtbus_253",82.55,1,   HART,0,.2f,HAND},                       // Backstein wischt vorbei
  {-43.5,-40.5,ZIMMER(19),                    LICHT,1.6,0},                           // dasselbe Licht streift durchs Zimmer
  {-40.5,-38.5,0,"neu/mk101036",2.0,1,        HART,0,1.7f,HAND|NEON,1.15f,.55f,.45f}, // Telefonzelle, der Anruf
  {-38.5,-37, 0,"neu/ecstasy_usaf_2000",193.0,1,HART,0,0,HAND,1.25f},                 // das Tütchen
  {-37,-36,   0,"neu/nachtbus_253",124.8,1.5, RUTSCH,0,.2f,HAND},                     // Lichter vor dem Busfenster
  {-36,-32,   ZIMMER(22),                     PULVER,1.6,0},                          // er. LEFTOVER. „Under my skin“
  {-32,-29.5, ZIMMER(24),                     HART,0,0},                              // Rippen, Atem
  {-29.5,-26, ZIMMER(20),                     HART,0,0},                              // unter der Haut
  {-26,-23.5, 0,"neu/innen_hirn",1.0,1.5, HART,0,-.35f,HAND,1.2f,.5f,.42f},
  {-23.5,-21.5,0,"neu/mk303",10.6,.55,        HART,0,0,0,1.25f,.5f,.42f},             // zwei im Club, fast
  {-21.5,-16, 4,"neu/mk343",1.6,1,            LANDUNG,2.2,0,0,1.35f,.40f,.60f},                         // liegen auf ihm: er ist die Leinwand
  {-16,-14,   0,"neu/hackney_abriss",27.5,1,  HART,0,-.9f,0,1.25f,.40f,.40f},        // zwei Hochhäuser, noch stehen sie
  {-14,-10.5, 0,"neu/mk42255",2.0,1,          SCHATTEN,1.6,0,0,1.2f,.5f,.45f},        // zwei in einem Bett
  {-10.5,-8.5,ZIMMER(21),                     SCHATTEN,2.0,0},                        // einer in einem Bett
  // Es zieht an
  {-8.5,-6,   ZIMMER(33),                     HART,0,0},                              // „Mine.“: nur Mund und Auge
  {-6,-5,     0,"neu/mk3918",3.4,1,           HART,0,1.0f,HAND,1.35f,.42f,.42f},      // Rauch gegen das Rücklicht
  {-5,-4,     0,"neu/mk303",12.9,1,           HART,0,-.4f,HAND,1.25f,.45f,.42f},      // die zwei, kurz davor
  {-4,-3.25,  0,"neu/mk1388",3.35,1,           HART,0,.2f,HAND},                       // Kopf schleudert
  {-3.25,-2.5,0,"neu/mk101046",1.9,1,         HART,0,1.2f,HAND|NEON,1.25f,.5f,.33f},  // sie zieht an der Kippe
  {-2.5,-1.5, ZIMMER(26),                     HART,0,0,0,1,.5f,.5f,.45f,.45f,.75f,.15f,1.5f}, // sie haben ihn: ein Kopf, der schlägt, kein Gesicht mehr
  {-1.5,-.5,  0,"neu/hackney_abriss",33.2,1,  HART,0,-1.1f,0,2.1f,.27f,.42f},         // der Block steht. Stille.
  {-.5,-.05, -1,nullptr,0,1,                  HART,0,0},                              // Schwarz. Atem.
  // Drop: sein Rücken geht hoch, draußen fällt EINER der beiden Blöcke. Der andere steht noch, bis zum letzten Drop
  {-.05,2.5,  ZIMMER(9),                      HART,0,0},
  {2.5,4,     0,"neu/hackney_abriss",35.0,2.6,HART,0,-.9f,HAND,1.7f,.29f,.46f},
  {4,5,       ZIMMER(9),                      HART,0,0,0,1.35f,.46f,.42f},
  {5,6.5,     0,"neu/hackney_abriss",58.0,1,  HART,0,-.9f,HAND,1.55f,.36f,.50f},     // was von ihm bleibt. daneben steht der zweite
  um({6.5,8,  ZIMMER(1),                      HART,0,0},10.5),                        // die Umarmung: Weiß legt sich über Schwarz, mitten auf seiner Brust
  {8,10.5,    ZIMMERAB(45,.35),               HART,0,0},                              // mitten im Rave, alle von hinten: nur auf seiner Haut toben die beiden
  {10.5,11,   0,"neu/mk1388",6.2,1,           HART,0,.2f,HAND},
  {11,12, 0,"neu/innen_rasen",1.0,1, HART,0,-.4f,HAND},
  {12,14.5,   ZIMMER(18),                     HART,0,0},                              // zweites Aufbäumen
  {14.5,15.25,ZIMMER(17),                     HART,0,0},
  {15.25,16,  0,"neu/mk341",.9,1,             HART,0,0,HAND|NACHZUG,1.2f},             // Hände im Licht
  {16,18.5,   ZIMMER(26),                     HART,0,0},                              // „Nobody loves me“: er singt es uns ins Gesicht
  {18.5,19,   0,"neu/mk101035",4.6,1,         HART,0,1.4f,HAND|NEON|SPIEGEL,1.5f,.5f,.42f},
  {19,20,     0,"neu/mk33901",3.2,1,          RUTSCH,0,0,HAND|RUCK},                  // zwei Schatten im Rauch
  {20,22, 0,"neu/innen_spalt_weiss",1.2,1, HART,0,-.3f,HAND},
  {22,24,     ZIMMER(31),                     HART,0,0},                              // „When da morning comes“
  {24,26.5,   4,"neu/mk42511",1.4,1,          HART,0,0},                              // der Kuss läuft über ihn hinweg
  {26.5,28,   ZIMMER(24),                     HART,0,0},                              // Körner auf den Rippen
  {28,30,     0,"neu/hackney_abriss",59.0,.8,SCHATTEN,1.2,-1.0f,0,1.35f,.42f,.55f},   // Staub über Hackney, einer steht noch
  {30,32.01,  ZIMMER(5),                      PULVER,1.6,0}};
// Der Anfang: wie die beiden in ihn hineinkommen. Übergabe im Club-Klo, zwei Kabinen (zwei küssen sich, einer sitzt daneben), Line auf dem Spiegel, Bett. Bei -96,3 setzen die Drums ein.
static const Cut PLAN_B[]={
  {-160.49,-153,0,"neu/px4122565",.55,.55,      SCHWARZ,5.0,-.9f,0,1.10f,.5f,.55f},     // „Mandy loves Charlie“: Pulver wie eine Schneelandschaft
  {-153,-149.3,0,"neu/vfx_kapuze",.16,1,        ZUENDEN,0,-.8f,HAND},                  // der Mann mit der Kapuze, die Röhre springt an
  {-149.3,-142.4,0,"neu/vfx_nah",.10,1,         HART,0,-.75f,HAND,1.12f,.52f,.42f},      // „Charlie loves Mandy“: zwei Tütchen gegen Geld, sie steigen über
  {-142.4,-136,ZIMMER(38),                       FRISST,2.2,.55f,0,1,.5f,.5f,.56f,.72f},    // „What about me?“: das Zimmer, er ganz klein
  {-136,-134, 0,"neu/px7231380",9.0,1,          HART,0,-.6f,HAND,1.35f,.45f,.45f},      // der gerollte Schein
  {-134,-117, ZIMMER(47),                       HART,0,0},                              // die Line: sie finden sich, er zieht sie ein
  {-117,-112.5,0,"neu/mk20917",.30,.42,         HART,0,-1.9f,0,1.1f,.5f,.5f},             // weiß. es schlägt ein
  {-112.5,-104,ZIMMER(5),                       PULVER,2.4,1.25f},                          // das Bett, er allein
  {-104,-97.3,ZIMMER(48),                       SCHATTEN,1.6,0},                        // der leere Spiegel springt
  {-97.3,-96.3,-1,nullptr,0,1,                  HART,0,0},                              // Luft anhalten
  // Die Drums
  {-96.3,-94.8,0,"neu/mk20917",.04,1,           HART,0,-1.1f,HAND,1.0f},                  // Einschlag
  {-94.8,-93.3,0,"neu/nachtbus_253",82.55,1,    HART,0,.2f,HAND},
  um({-93.3,-91.8,ZIMMER(31),                   HART,0,.2f},-37.3),                       // „in my chest“: das erste Mal nah, er singt
  {-91.8,-90,0,"neu/px10188500",.2,1,           RUTSCH,0,-.1f,HAND|RUCK,1.3f,.62f,.45f}}; // die Klotür
// Der Schluss: „They get to leave / I get to stay“. Letzter Drop läuft aus, die beiden ziehen ab, er wacht auf.
static const Cut PLAN_E[]={
  {384,389,   ZIMMER(8),                      HART,0,0},                              // sie haben ihn noch
  {389,392.2, ZIMMER(27),                     HART,0,0},                              // die Hand rutscht von den Rippen
  {392.2,395.8,ZIMMER(31),                    HART,0,0},                              // „Charlie loves Mandy“: die Körner fallen
  {395.8,399.85,ZIMMER(5),                     HART,0,-.5f},                           // der Bass ist weg. er liegt still, sie sitzen noch auf ihm
  {399.85,403.6,ZIMMER(5),                     ANLAUF,0,0},                            // der Bass schlägt zurück: es reißt sie auf einen Schlag von ihm, die Morgensonne trifft ihn
  {403.6,406.5, 0,"neu/innen_hirn_leer",1.0,1.9, HART,0,-.2f,HAND,1.1f,.5f,.45f},
  {406.5,411.6,ZIMMERAB(42,.85),              HART,0,0,TRAUM},                        // „I'm wide awake“: am Bettrand unter der Decke, raucht, schaut hinaus
  {411.6,414.6,0,"neu/hackney_abriss",76.0,1, HART,0,-1.1f,HAND,1.7f,.74f,.50f},      // was er sieht: zwei sind weg, einer steht noch
  {414.6,419,  ZIMMERAB(58,.4),                HART,0,0},                              // der Morgen danach: ein Umriss hinter dem nassen Vorhang
  {419,428,    ZIMMERAB(57,1.2),               HART,0,0},                              // unter der Dusche, mit Maske: der Kopf sinkt, das Wasser läuft in den Nacken
  {428,434.4,  ZIMMERAB(59,1.0),               HART,0,-.1f}};                          // „What about me?“: Schwarz und Weiß laufen in den Abfluss
// Einstellungen ab 41 haben eine eigene Haltung oder einen eigenen Ort (LAGE)
static const char*lageZu(int cam){return cam==53||cam==54?"euphorie":cam==55||cam==56?"gebrochen":cam>=57&&cam<=59?"dusche":cam==41?"seite":cam==44?"allein":cam==42||cam==43?"sitz":cam==45||cam==46?"rave":cam==47||cam==48?"spiegel":cam==49||cam==50?"kauer":cam==51||cam==52?"knie":"-";}
#include "plan_mitte.h"
static const char*const TEIL=getenv("TEIL")?getenv("TEIL"):"";static const bool ENDE=!strcmp(TEIL,"ende");
// Die sieben Teile des Songs. tk: Kennbuchstabe der Filmausschnitte in data/clips. ganz: Beginn und Länge liegen auf dem Bildraster des ganzen Songs, damit die Teile lückenlos aneinanderpassen
struct Teil_{const char*name;const Cut*p;int n;double b0,b1;char tk;bool ganz;};
#define TT(name,P,a,b,k,g) {name,P,(int)(sizeof(P)/sizeof(Cut)),a,b,k,g}
static const Teil_ TEILE_[]={TT("",PLAN_A,-48,32,'c',false),TT("anfang",PLAN_B,-160.49,-90,'b',false),TT("ende",PLAN_E,384,434.4,'e',false),TT("strophe1",PLAN_S,-90,-48,'s',true),TT("roller",PLAN_R,32,96,'r',true),TT("strophe2",PLAN_Z,96,176,'z',true),TT("bruecke",PLAN_K,176,272,'k',true),TT("final",PLAN_F,272,384,'f',true)};
static const Teil_&teilJetzt(){for(auto&t:TEILE_)if(!strcmp(t.name,TEIL))return t;fprintf(stderr,"TEIL=%s gibt es nicht\n",TEIL);exit(1);}
static const Teil_&TL=teilJetzt();static const Cut*const PLAN=TL.p;static const int NCUT=TL.n;static const char TK=TL.tk;
constexpr double RB=60.0/172.59,RD=.17132+160*RB;static double raster(double b){return round((RD+b*RB)*25)/25;}
static const double PB0=TL.ganz?(raster(TL.b0)-RD)/RB:TL.b0,PB1=TL.ganz?(raster(TL.b1)-RD)/RB:TL.b1;
static const bool GANZ=getenv("GANZ")!=nullptr; // ohne Ausblenden am Ende eines Teils, zum Aneinanderhängen
// Einstellung i ist sichtbar von a-len/2 bis b+len(i+1)/2
static double cutIn(int i){return PLAN[i].a-PLAN[i].len*(i?.5:0);} static double cutOut(int i){return PLAN[i].b+(i+1<NCUT?PLAN[i+1].len*.5:0);}
static int cutAt(double b){for(int i=0;i<NCUT;i++)if(b<PLAN[i].b-1e-6)return i;return NCUT-1;}
static int hostCut(double b){for(int i=0;i<NCUT;i++)if(PLAN[i].cam>0&&b>=cutIn(i)-.08&&b<cutOut(i)+.08){if(b<PLAN[i].b-1e-6||i+1>=NCUT||PLAN[i+1].cam<=0)return i;}return -1;} // welcher Host-Teil hier gebraucht wird
