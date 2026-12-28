// Filmentwicklung für alles, was im Clip zu sehen ist: Schwarzweißfilm, gepusht. Eingang: lineares Licht, ein Kanal.
#pragma once
#include "common.h"
struct Film{int W,H;std::vector<float> a,b,c,soft,g1,g2,g3;
  void blur(std::vector<float>&s,float sg){if(sg<.25f)return;int R=std::max(1,(int)(sg*2.6f));std::vector<float> k(R+1);float z=0;for(int i=0;i<=R;i++){k[i]=expf(-i*i/(2*sg*sg));z+=i?2*k[i]:k[i];}for(auto&x:k)x/=z;std::vector<float> t(s.size());
    pfor(H,[&](size_t y){const float*q=&s[y*W];for(int x=0;x<W;x++){float v=q[x]*k[0];for(int i=1;i<=R;i++)v+=(q[std::max(x-i,0)]+q[std::min(x+i,W-1)])*k[i];t[y*W+x]=v;}});
    pfor(H,[&](size_t y){for(int x=0;x<W;x++)s[y*W+x]=t[y*W+x]*k[0];for(int i=1;i<=R;i++){const float*u=&t[(size_t)std::max((int)y-i,0)*W],*d=&t[(size_t)std::min((int)y+i,H-1)*W];float kk=k[i];float*o=&s[y*W];for(int x=0;x<W;x++)o[x]+=(u[x]+d[x])*kk;}});}
  void noise(float sg,uint32_t sd,std::vector<float>&g){g.resize((size_t)W*H);pfor(H,[&](size_t y){Rng r(sd+(uint32_t)y*104729u);for(int x=0;x<W;x++)g[y*W+x]=r.n();});if(sg>.3f){blur(g,sg);float k=std::max(1.f,sg*3.545f);for(auto&v:g)v*=k;}}
  // L: lineares Licht (1 = helles Weiß). alt: 1 = Archivkopie, 0 = Neuaufnahme
  void run(const float*L,uint8_t*out,int fr,float korn,float alt){size_t n=(size_t)W*H;float S=std::min(W,H)/1080.f;a.assign(L,L+n);
    soft=a;blur(soft,(.80f+.5f*alt)*S);b.resize(n);for(size_t i=0;i<n;i++)b[i]=std::min(6.f,a[i]*sat((a[i]-.42f)/.9f));c=b;blur(b,5.f*S);blur(c,30.f*S);
    float gx=(vnoise(V(fr*.7f,1,1))-.5f)*1.6f*S,gy=(vnoise(V(fr*.9f,5,1))-.5f)*2.4f*S,fl=1+.05f*(vnoise(V(fr*.55f,9,3))-.5f)+.05f*(h31(fr,3,8)-.5f);uint32_t sd=fr*7919u;noise(.75f*S,sd+3,g1);noise(1.7f*S,sd+7777777,g2);noise(4.2f*S,sd+31337777,g3);
    // Kratzer: senkrecht, wandern langsam
    float sx[3],sw[3];for(int k=0;k<3;k++){float on=vnoise(V(fr*.05f+k*31,k*7.f,2));sw[k]=on>.66f?(on-.66f)*2.2f:0;sx[k]=W*(.12f+.76f*h31((fr/70)*3+k,k,5))+W*.004f*(vnoise(V(fr*.2f,k,4))-.5f);}
    pfor(H,[&](size_t y){for(int x=0;x<W;x++){float fx=std::clamp(x+gx,0.f,W-1.01f),fy=std::clamp(y+gy,0.f,H-1.01f);int ix=fx,iy=fy;float u=fx-ix,v=fy-iy;auto sm=[&](std::vector<float>&q){const float*p=&q[(size_t)iy*W+ix];return (p[0]*(1-u)+p[1]*u)*(1-v)+(p[W]*(1-u)+p[W+1]*u)*v;};
        float p=sm(a)*.42f+sm(soft)*.58f;p+=sm(b)*.16f+sm(c)*.13f;float dx=(x-W*.5f)/(W*.5f),dy=(y-H*.5f)/(H*.5f),rr=(dx*dx+dy*dy)*.5f;p*=(1-.66f*powf(rr,1.25f))*fl;
        // Korn sitzt in der Belichtung: in den Schatten grob, im Licht fein
        size_t k=y*W+x;float g=g1[k]*.60f+g2[k]*.62f+g3[k]*.22f;float e=std::max(p,0.f)+.0016f;float am=.31f*korn*(1.12f-.62f*sat(e*1.6f));e=e*expf(g*am-.5f*am*am)+.0013f*g*korn;for(int s=0;s<3;s++)if(sw[s]>0){float d=fabsf(x-sx[s]);if(d<1.6f*S+.6f)e*=1+(s&1?-.5f:.9f)*sw[s]*(.5f+.5f*h31(fr,y/6,s));}e=std::max(e,0.f);
        // Kopierkurve: tiefes Schwarz mit Zeichnung, lange Mitten, weiche Lichter
        float q=powf(e/.205f,1.30f);float d=q/(q+1.30f)*1.06f;d=powf(sat(d),1/2.05f);d=sat((d-.045f)/.955f);
        // Tonung: Schatten kühl wie Blei, Lichter warm wie altes Papier
        float lo=(1-d)*(1-d),hi=d*d;f3 o=V(d,d,d)+V(-.006f,.002f,.013f)*lo+V(.012f,.002f,-.022f)*hi+V(.010f,.011f,.013f)*lo;for(int e2=0;e2<3;e2++)out[k*3+e2]=sat(o[e2])*255+.5f;}});
    Rng r(fr*31+7);int nd=(r.u()<.10f+.5f*alt)+(r.u()<.35f*alt);for(int k=0;k<nd;k++){float x=r.u()*W,y=r.u()*H,an=r.r(0,6.28f),Lg=(r.u()<.25f?r.r(20,80):r.r(1,6))*S,cv=std::clamp(r.n()*.012f,-.016f,.016f);bool wh=r.u()<.75f;for(float s=0;s<Lg;s+=.5f){x+=cosf(an)*.5f;y+=sinf(an)*.5f;an+=cv;int X=x,Y=y;if(X<1||Y<1||X>=W-1||Y>=H-1)break;for(int e=0;e<3;e++){auto&o=out[((size_t)Y*W+X)*3+e];o=wh?o+(215-o)*.6f:o*.4f;}}}}
};
