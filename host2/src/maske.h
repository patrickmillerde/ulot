// Sturmhaube und Lippen, siehe maske.cpp
#pragma once
#include "common.h"
bool maskeAn();                                                      // MASKE=1
float lidIst(double t);                                              // Lidöffnung aus der Bewegungsregie (pose.cpp)
void maskeVor();                                                     // einmal, bevor die Materialien auf die Grafik gehen
bool maskeWeg(f3 ruhe);                                              // Haut und Haar an dieser Stelle (Ruhelage) liegen unter Strick
void maskeGesicht(Motion&,double songzeit,float lidIst,float lidSoll); // nach Motion::pose: Lippen, Lider. Braucht mo.Nk am Kopf
void maskeNetz(Mesh&,const Motion&,int stufe);                       // stufe 0 fern (nur Fläche), 1 mittel, 2 nah mit Flusen
float maskeLid(int kamera,double songzeit,float lidIst);            // wie weit die Lider offen sind
struct Cam;int maskeStufe(const Cam&,const Motion&,int hoehe);      // wie fein gestrickt wird, je nachdem wie groß der Kopf im Bild ist
