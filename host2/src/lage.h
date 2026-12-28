// Eigene Haltungen: jede Szene, in der er anders liegt, sitzt oder steht, ist eine Datei src/lage_<name>.cpp mit einem Lage-Eintrag.
// Start mit LAGE=<name>. Daten in data/<name>/ (koerper.bin, bewegung.bin, lider.bin), geschrieben von tools/lage_<name>.py über tools/lage.py.
// Alle Orte in Raumkoordinaten: x quer zum Bett (Fensterwand bei x=-2), y zum Kopfende, z hoch (Boden -0,5, Matratze ~0). x_ ist die Zeit in s seit Beginn der Einstellung.
#pragma once
#include "common.h"
using Licht=std::function<void(f3 mitte,f3 ziel,float halbeBreite,float halbeHoehe,f3 staerke)>;
struct Lage{const char*name;
  double ankerSchlag;                                                   // Schlag, an dem die Einstellung steht, wenn man sie mit Zeiten < 20 s einzeln rechnet
  bool(*bett)(Bed&,const char*cache);                                   // Stoff bauen oder aus cache laden. Muss B.H setzen (240x260). Leer lassen ist erlaubt, dann true liefern
  Cam(*kamera)(int s,float x_,double t,bool hoch);                      // Einstellungen 41 bis 59
  void(*licht)(const Licht&,int s,float x_,double t,const Audio&);      // höchstens 7 Flächenlichter. Reihenfolge: 0 = Lampe durch die nasse Scheibe, 1 und 2 = Himmel in den Fensterflächen (siehe regie.h)
  void(*material)();                                                    // einmal vor dem Rechnen: eigene Materialien mit neuMat anlegen
  void(*kulisse)(Mesh&);                                                // einmal: feste Gegenstände oder ein anderer Raum
  void(*dinge)(Mesh&,int s,float x_,double t,const Motion&,Phone&);     // je Bild: bewegte Gegenstände. Leuchtet das Handy, Phone setzen
  size_t(*koerner)(const Audio&,int s,float x_,double t,const Motion&,Vtx*v,uint32_t*ix,uint32_t base,size_t maxG); // je Bild: Körner (je 4 Ecken, 12 Indizes wie in goo.cpp), liefert Anzahl
  void(*nach)(std::vector<float>&lum,int W,int H,const Cam&,int s,float x_,double t); // je Bild: Nachbearbeitung im linearen Bild (Rauch, Dunst)
  bool zimmer=true,sachen=true,handyLiegt=true;                         // Zimmer bauen, Gegenstände der Nacht hinlegen, Handy auf dem Nachttisch
  bool ruhig=false; // true: Laken steht fest, das Kissen zeichnet die Lage selbst je Bild (dinge), Kopfhaar dreht sich starr mit dem Kopf
  bool koerper=true;                                                    // false: Körper, Haar und Decke bleiben weg (Makro ohne Menschen)
  float fein=1;                                                         // Makro: verkleinert den Strahlabstand der Flächen (0,2 mm bei 1), sonst verlieren winzige Körner ihre Schatten
  float fenster=0;                                                      // Helligkeit der Aussicht vor dem Fenster (0..1), 0 = wie im Zimmer üblich (nachts .19, morgens bis .36)
  Img(*bild)()=nullptr;
  float nass=0;}; /* 1: nasse Haut und nasse Wolle (Dusche), 0 = trocken wie immer */                                               // eigene Bildtafel statt makePrints (Arten 2, 3 und 6 lesen daraus)
const Lage*lageJetzt();                                                 // die mit LAGE gewählte, sonst nullptr
int neuMat(f3 farbe,float rauheit,float f0=.04f,float art=0,f3 ton=simd_make_float3(1,1,1),float durch=0); // art: 1 Glas/Folie 2 Aufdruck 3 Bildschirm 4 Holz/Staub 5 Stoff, 6 altes Spiegelglas, 7 matter Aufdruck aus der eigenen Bildtafel (siehe shader.metal), 0 glatt
void handy(Mesh&,const m4&T,bool an);                                   // Handy: x quer (.073), y lang (.150), z dick (.0078), Bildschirm bei +z, Ursprung in der Mitte der Rückseite
extern "C++" bool HANDY_LIEGT;
// Anmelden: static const Lage L{...}; MELDE(L)
#include <map>
std::map<std::string,const Lage*>&lagen();
struct Melder{Melder(const Lage*l){lagen()[l->name]=l;}};
#define MELDE(l) static Melder melder_(&l);
