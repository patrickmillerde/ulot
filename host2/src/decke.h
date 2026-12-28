// Was unter der Decke passiert, siehe decke.cpp
#pragma once
#include "common.h"
void deckeVor(const Bed&);                       // einmal: Beinachsen aus der Ruhelage
void deckeZeit(double regiezeit);                // je Bild: wo die beiden Hände gerade stecken
void deckeBoden(const std::vector<Vtx>&stoff);     // je Bild nach deckeZeit: Höhe des Stoffs unter den Händen
float decke(f3 p,float&weiss,float&schwarz);     // wie weit der Stoff hier hochgedrückt wird (m), dazu ausgetretenes Pulver 0..1
float beinruck(double regiezeit,int bein);       // Zucken der Knie: zwei Bewegungen in moves(), 0 und 1
f3 deckeHand(int seite,double regiezeit);         // wo die Hand unter der Decke steckt: für die Kamera
