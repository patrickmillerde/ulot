// Die Menge: verschiedene Menschen in Kleidung, von hinten. Körper aus data/rave/leute.bin, Bewegung aus data/rave/tanz.bin (tools/menge.py, tools/tanz.py).
// Kleidung sind eigene Hüllen: aus der Haut geschnitten, geweitet und über die ganze Tanzfolge als Stoff gerechnet. Ergebnis liegt in data/rave2/menge.bin.
#pragma once
#include "common.h"
enum Rolle:uint8_t{R_HAUT=0,R_OBEN,R_HOSE,R_KOPF,R_BEIWERK,R_BUND,ROLLEN};
struct Mensch{int nv=0,K=0;float t0=0,dt=1,skala=1;std::vector<uint32_t> i;std::vector<uint8_t> rolle;std::vector<int16_t> x; // x: K Bilder mal nv Ecken mal 3
  int S=0,nd=0;std::vector<int16_t> hx;std::vector<float> hb;   // bewegte Strähnen: K*nd*S*3, Breite je Strähne
  int ns=0;std::vector<f3> st;std::vector<float> sb;            // feste Strähnen im Kopfraum: ns*S, Breite
  std::vector<f4> kq;std::vector<f3> kh;f3 k0;                  // Kopf je Bild: Drehung, Ort; Ort in Ruhe
  std::vector<int> hi;std::vector<f3> hf;                       // Hände: Ecken mit Fingern (linke zuerst, hl Stück), je Haltung Ort gegen das Handgelenk
  int hl=0;std::vector<f4> gq;std::vector<f3> gh;f3 schulter;   // Handgelenke je Bild (links, rechts); Schulterhöhe in Ruhe
  void ort(float t,int&a,float*w)const;f3 gelenk(float t,int s)const;};
struct Platz{f3 p;float dreh,s;bool spiegel;int wer;float versatz;uint32_t mat[ROLLEN];float haar;int grob;int hand[2]={4,4};}; // hand: 0 Gun Fingers 1 Faust 2 offen 3 Zeigefinger 4 hängend.
// haar: 0..1 blond (dunkler Ansatz), 2..3 dunkel, ab 3 matt wie Rolle KOPF
bool ladeMenge(std::vector<Mensch>&,Mensch&hose);                        // hose: die Hose der Hauptfigur
void stelle(Mesh&,const std::vector<Mensch>&,const std::vector<Platz>&,float t); // t in s seit Beginn der Einstellung
