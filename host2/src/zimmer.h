// Das Zimmer: Wände, Boden, Fensteröffnung, Aussicht. Nur Geometrie; die Oberflächen malt wandbild.mm, alles Weitere (Rahmen, Vorhang, Möbel, Müll) steht in verfall.mm.
#pragma once
#include "common.h"
#include "wandbild.h"
// Rohbau: hauchdünn und exakt. Er allein begrenzt das Licht, darum bleiben Fensterkreuz und Lichtfleck an ihrem Platz
static void window(Mesh&m){const float x=-2;auto Q=[&](float a,float b,float c,float d){m.quad(V(x,a,c),V(x,b,c),V(x,b,d),V(x,a,d),M_WALL);};const float y1=2.72f,u0=1.74f,l0=1.34f,Z=3.15f;Q(-4,l0,-.5f,Z);Q(y1,6,-.5f,Z);Q(l0,y1,-.5f,-.30f);Q(l0,y1,.30f,.62f);Q(l0,u0,.62f,Z);Q(u0,y1,1.48f,Z);
  float ym=2.18f;Q(ym-.018f,ym+.018f,-.30f,1.48f);Q(u0,y1,1.155f,1.183f);}
// Ein Stück Wand mit Beulen vor dem Rohbau. fest: Rand, an dem es glatt anliegt
static void wandstueck(Mesh&m,int id,float s0,float s1,float t0,float t1,float schritt,int mat){int nx=std::max(1,(int)((s1-s0)/schritt+.5f)),ny=std::max(1,(int)((t1-t0)/schritt+.5f));uint32_t b=m.v.size();f3 n=id==W_FENSTER?V(1,0,0):id==W_RECHTS?V(-1,0,0):id==W_KOPF?V(0,-1,0):id==W_FUSS?V(0,1,0):V(0,0,-1);
  for(int j=0;j<=ny;j++)for(int i=0;i<=nx;i++){float s=mixf(s0,s1,i/(float)nx),t=mixf(t0,t1,j/(float)ny);f3 p=id==W_FENSTER?V(RX0,RY0+s,RZ0+t):id==W_RECHTS?V(RX1,RY0+s,RZ0+t):id==W_KOPF?V(RX0+s,RY1,RZ0+t):id==W_FUSS?V(RX0+s,RY0,RZ0+t):V(RX0+s,RY0+t,RZ1);m.v.push_back(mkv(p+n*std::max(.0015f,.007f+wandBeule(id,s,t)),n,wuv(FELD[id],s,t),mat));}
  for(int j=0;j<ny;j++)for(int i=0;i<nx;i++){uint32_t a=b+j*(nx+1)+i;m.i.insert(m.i.end(),{a,a+1,a+nx+2,a,a+(uint32_t)nx+2,a+(uint32_t)nx+1});}}
static void buildRoom(Mesh&m){extern int neuMat(f3,float,float,float,f3,float);const int W=neuMat(V(1,1,1),.8f,.030f,20,V(1,1,1),0);const float BL=RY1-RY0,BB=RX1-RX0,H=RZ1-RZ0;
  m.quad(V(-2,-3,-.514f),V(4,-3,-.514f),V(4,5,-.514f),V(-2,5,-.514f),M_FLOOR); // unter den Dielen ist es dunkel
  {uint32_t b=m.v.size();for(int k=0;k<4;k++){float s=(k&1)?BL:0,t=(k&2)?BB:0;m.v.push_back(mkv(V(RX0+t,RY0+s,-.5f),V(0,0,1),wuv(FELD[W_BODEN],s,t),W));}m.i.insert(m.i.end(),{b,b+1,b+3,b,b+3,b+2});}
  if(getenv("HELL"))return;window(m);const float X=RX1,Y0=RY0,Y1=RY1,Z=RZ1;
  m.quad(V(-2,Y0,Z),V(-2,Y1,Z),V(X,Y1,Z),V(X,Y0,Z),M_WALL);m.quad(V(X,Y0,-.5f),V(X,Y1,-.5f),V(X,Y1,Z),V(X,Y0,Z),M_WALL);m.quad(V(-2,Y1,-.5f),V(X,Y1,-.5f),V(X,Y1,Z),V(-2,Y1,Z),M_WALL);m.quad(V(-2,Y0,-.5f),V(X,Y0,-.5f),V(X,Y0,Z),V(-2,Y0,Z),M_WALL);
  // Tapete und Putz davor
  const float d=.035f;wandstueck(m,W_FENSTER,0,3.74f,0,H,d,W);wandstueck(m,W_FENSTER,3.74f,5.12f,0,.20f,d,W);wandstueck(m,W_FENSTER,3.74f,5.12f,.80f,1.12f,d,W);wandstueck(m,W_FENSTER,3.74f,4.14f,1.12f,1.98f,d,W);wandstueck(m,W_FENSTER,3.74f,5.12f,1.98f,H,d,W);wandstueck(m,W_FENSTER,5.12f,BL,0,H,d,W);
  wandstueck(m,W_KOPF,0,BB,0,H,d,W);wandstueck(m,W_RECHTS,0,BL,0,H,.10f,W);wandstueck(m,W_FUSS,0,BB,0,H,.10f,W);wandstueck(m,W_DECKE,0,BB,0,BL,.10f,W);
  // Aussicht: Fläche dicht hinter der Scheibe. Der Shader verlängert den Sehstrahl bis BLICK_X, damit stimmt die Parallaxe. Weit entfernte Geometrie würde den Suchbaum für alle Bilder bremsen
  {const int A=neuMat(V(1,1,1),1,0,23,V(1,1,1),0);const float x=-2.10f;m.quad(V(x,1.10f,-.75f),V(x,3.2f,-.75f),V(x,3.2f,2.1f),V(x,1.10f,2.1f),A);}}
// Stärke der Aussicht je Bild. Ganzzahliger Teil 1: die beiden Türme stehen, 2: danach (bis zum letzten Drop fehlt nur der linke, siehe wandbild.mm). Rest: Helligkeit. 0: kein Zimmer
static float aussicht(double t,bool da){if(!da)return 0;double b=(t-DROP)/BEAT;static const bool SPAETER=PB0>=32;return (b<2.5&&!SPAETER?1:2)+(b<0?.17f:b<380?.19f:mixf(.19f,.36f,sstep(399,426,b)));}
