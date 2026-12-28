// Ein gemaltes Bild für Wände, Boden, Aussicht und Drucksachen (1,3 mm je Punkt). Entsteht beim Start in wandbild.mm.
// Kanäle: r Wurzel der Helligkeit, g Rauheit, b/a Neigung des Reliefs (Putz, Tapete, Dielen)
#pragma once
#include "common.h"
constexpr int WB=8192,WH=6440;
struct Feld{float x,y,w,h,d;}; // Ort im Bild, Punkte je Meter
constexpr float RX0=-2,RX1=2.7f,RY0=-2.4f,RY1=2.78f,RZ0=-.5f,RZ1=3.15f;
enum Flaeche{W_FENSTER,W_KOPF,W_BODEN,W_RECHTS,W_FUSS,W_DECKE};
// Laufmaße s,t: Fensterwand/rechte Wand s=y-RY0 t=z-RZ0, Kopf-/Fußwand s=x-RX0 t=z-RZ0, Boden s=y-RY0 t=x-RX0, Decke s=x-RX0 t=y-RY0
constexpr Feld FELD[6]={{2,2,3989,2811,770},{3995,2,3619,2811,770},{2,2817,3989,3619,770},{3997,2817,1450,1022,280},{5451,2817,1316,1022,280},{6771,2817,1316,1450,280}};
constexpr Feld F_VOR={3997,4275,1800,1100,25},F_NACH={5801,4275,1800,1100,25},F_DRUCK={3997,5380,4190,1056,1};
constexpr float BLICK_X=-45,BLICK_Y0=-8,BLICK_Z0=-22; // Aussicht: Fläche weit draußen, linke untere Ecke
static inline f2 wuv(const Feld&f,float s,float t){return simd_make_float2((f.x+s*f.d)/WB,(f.y+t*f.d)/WH);}
static inline f4 druck(float x,float y,float w,float h){return simd_make_float4((F_DRUCK.x+x)/WB,(F_DRUCK.y+y)/WH,w/WB,h/WH);} // Ausschnitt der Drucksachen, wie uvr
// Abgelöste Tapetenbahnen: Wand, von/bis, Knick (darunter klebt sie noch), Oberkante, Länge der hängenden Bahn
struct Bahn{int wand;float s0,s1,knick,oben,lang;};
constexpr Bahn BAHN[2]={{W_KOPF,.012f,.53f,1.50f,3.05f,1.02f},{W_FENSTER,2.70f,3.23f,1.36f,2.75f,.62f}};
float wandBeule(int id,float s,float t);  // grobe Unebenheit in m, bewegt auch die Geometrie
const std::vector<uint8_t>&wandbild();    // RGBA, WB x WH, Zeile 0 = unten
