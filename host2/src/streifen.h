// Schmaler Glitch-Streifen über den Augen: grobe Pixel, je Zeile versetzt, zuckt und reißt auf der Bassdrum seitlich aus.
// Er wird VOR der Filmentwicklung ins Bild gerechnet, Korn und Lichthof liegen darüber. Bewusst dunkel gehalten, damit er nicht blitzt.
#pragma once
#include "common.h"
#include <vector>
struct Streif{float x,y,breit,hoch,winkel;}; // Mitte, Maße in Bildpunkten, Winkel im Bogenmaß
template<class T> static void streifen(T*I,int W,int H,const Streif&s,int f,float kick,uint32_t saat){
  constexpr int Z=4;const float c=s.hoch/Z;if(c<1||s.breit<4)return;const std::vector<T> A(I,I+(size_t)W*H);const float cw=cosf(s.winkel),sw=sinf(s.winkel);
  const int takt=f/2+(int)(h31(f/7,saat,3)*3);const float z0=h31(takt,saat,1),wild=(z0>.80f?1.f:.25f)+1.6f*kick; // meist ruhig, ab und zu ein Zucken, auf dem Schlag reißt er aus
  auto mittel=[&](float u,float v){double q=0;int n=0;for(int b=0;b<5;b++)for(int a=0;a<5;a++){float U=u+(a/4.f-.5f)*c*1.5f,V_=v+(b/4.f-.5f)*c;int x=s.x+U*cw-V_*sw,y=s.y+U*sw+V_*cw;if(x<0||y<0||x>=W||y>=H)continue;q+=A[(size_t)y*W+x];n++;}return n?(float)(q/n):0.f;};
  const float br=c*1.5f;const int K=(int)ceilf(s.breit/br/2)+7;std::vector<float> F(Z*(2*K+1),-1.f);std::vector<float> off(Z);double m=0;int mn=0;
  for(int r=0;r<Z;r++){off[r]=roundf((h31(r,takt,saat+5)-.5f)*2.2f*wild)*br*.5f;const float vor=.5f*s.breit+br*(h31(r,takt,saat+7)*1.2f+(h31(r,takt,saat+8)>.62f?2.6f*wild:0)),nach=.5f*s.breit+br*(h31(r,takt,saat+9)*1.2f+(h31(r,takt,saat+10)>.62f?2.6f*wild:0));
    const float fremd=h31(r,takt,saat+11)<.16f+.25f*kick?(h31(r,takt,saat+12)-.5f)*7*s.hoch:0; // diese Zeile zeigt ein Stück Bild von woanders
    for(int k=-K;k<=K;k++){float u=k*br;if(u<-vor||u>nach)continue;float q=mittel(u*(1-.12f*(r&1)),(r-(Z-1)*.5f)*c+fremd);F[r*(2*K+1)+k+K]=q;m+=q;mn++;}}
  if(!mn)return;m/=mn;
  // Im Blitz und im Nebel ist kein Gesicht mehr da, dann verschwindet auch der Streifen: sonst schwebt er auf leerer Fläche
  double qa=0;for(float q:F)if(q>=0)qa+=(q-m)*(q-m);const float da=sstep(.035f,.095f,(float)(sqrt(qa/mn)/std::max(m,sizeof(T)==1?4.:1e-5)));if(da<=0)return;const float R=.5f*s.breit+K*br+4;const int x0=std::max(0.f,s.x-R),x1=std::min(W-1.f,s.x+R),y0=std::max(0.f,s.y-R),y1=std::min(H-1.f,s.y+R);
  for(int y=y0;y<=y1;y++)for(int x=x0;x<=x1;x++){float dx=x-s.x,dy=y-s.y,v=-dx*sw+dy*cw,u=dx*cw+dy*sw;int r=(int)floorf(v/c+Z*.5f);if(r<0||r>=Z)continue;int k=(int)floorf((u-off[r])/br+.5f);if(k<-K||k>K)continue;float q=F[r*(2*K+1)+k+K];if(q<0)continue;
    q=m+(q-m)*1.55f;q*=.80f*(.72f+.56f*h31(k,r,takt*3+(int)saat));if(h31(k,r,takt+77)<.07f)q*=.15f;const float fu=(v/c+Z*.5f)-r;if(fu<.10f)q*=.80f; // einzelne tote Blöcke, dunkle Fugen zwischen den Zeilen
    I[(size_t)y*W+x]=(T)std::clamp(mixf((float)A[(size_t)y*W+x],q,da),0.f,sizeof(T)==1?235.f:1e9f);}}
