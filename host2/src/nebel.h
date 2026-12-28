// Nebel mit echten Schattenstrahlen: eigener kleiner Metal-Durchgang neben dem Hauptbild (src/nebel.metal), ohne Eingriff in den Hauptshader.
// Ablauf je Bild: platz() liefert die Puffer, Aufrufer füllt Orte und Dreiecke, rechne() liefert Dunst, Durchlass und sichtbare Lampen je Bildpunkt.
#pragma once
#include "common.h"
struct NebelLampe{f4 ort;   // xyz, Radius der Scheibe
  f4 nach;                  // Richtung, cos des äußeren Winkels (-1: rundum)
  f4 e;};                   // Lichtstärke, cos des inneren Winkels, Leuchtdichte der sichtbaren Scheibe, frei
struct Ecke3{float x,y,z;};
struct Nebel{void*o=nullptr;Ecke3*v=nullptr;uint32_t*i=nullptr;
  bool platz(size_t nv,size_t ni);
  // out: x Dunst, y Durchlass, z Lampen. dichte 1/m, g Vorwärtsstreuung, grund: Helligkeit des Dunstes ohne Lampe, wind: Drift der Schwaden
  bool rechne(int W,int H,const m4&cam0,const m4&cam1,f4 linse,const std::vector<NebelLampe>&,float dichte,float g,float grund,f3 wind,int proben,uint32_t saat,size_t nv,size_t ni,std::vector<f4>&out);};
bool denoise(int,int,const f4*,const f4*,const f4*,std::vector<f4>&);
