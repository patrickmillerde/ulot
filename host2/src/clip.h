// Archivausschnitt: 960x540, ein Kanal, 25 B/s. Tonwerte werden je Ausschnitt auf dieselbe Belichtung gebracht wie das Zimmer.
#pragma once
#include "common.h"
#include "schnitt.h"
#include "streifen.h"
struct Clip{static constexpr int w=960,h=540;std::vector<uint8_t> d;int n=0;float lut[256];double t0=0;
  bool load(int i){char p[64];snprintf(p,sizeof p,"data/clips/%c%02d.raw",TK,i);FILE*f=fopen(p,"rb");if(!f){fprintf(stderr,"%s fehlt (./schneiden --holen)\n",p);return false;}fseek(f,0,SEEK_END);size_t s=ftell(f);rewind(f);d.resize(s);if(fread(d.data(),1,s,f)!=s){fclose(f);return false;}fclose(f);n=s/((size_t)w*h);t0=DROP+cutIn(i)*BEAT;augen(i);
    std::vector<double> H(256,0);for(size_t k=0;k<d.size();k+=7)H[d[k]]++;double N=0;for(double x:H)N+=x;int lo=0,hi=255;double c=0;for(int k=0;k<256;k++){c+=H[k];if(c<N*.012)lo=k;if(c<N*.994)hi=k;}hi=std::max(hi,lo+40);auto mk=[&](float g){double m=0;for(int k=0;k<256;k++){lut[k]=powf(sat((k-lo)/(float)(hi-lo)),g);m+=H[k]*lut[k];}return m/N;};float a=1.5f,b=3.4f;for(int it=0;it<20;it++){float g=(a+b)/2;if(mk(g)>.115f)a=g;else b=g;}mk((a+b)/2);return n>0;}
  // Glitch-Streifen über den Augen aller Leute im Filmmaterial (Orte aus ./augen). Die Belichtung (lut) wird danach gemessen, der Streifen ist zu klein, um sie zu ändern
  void augen(int i){char p[64];snprintf(p,sizeof p,"data/clips/%c%02d.aug",TK,i);FILE*f=fopen(p,"r");if(!f||getenv("OHNE_STREIFEN")){if(f)fclose(f);return;}int j,k;float x,y,b,a;while(fscanf(f,"%d %d %f %f %f %f",&j,&k,&x,&y,&b,&a)==6)if(k>=0&&k<n){double q=(t0+k/25.-DROP)/BEAT,m=q-4*floor(q/4);float kick=0;for(double z:{0.,2.5})if(m>=z)kick=std::max(kick,(float)exp(-(m-z)*2.2));streifen(&d[(size_t)k*w*h],w,h,Streif{x,y,b,std::clamp(.30f*b,20.f,std::max(30.f,.115f*b)),a},k,kick,(uint32_t)(i*17+j*5+3));}fclose(f);}
  const uint8_t*frame(double t)const{int k=std::clamp((int)lround((t-t0)*25),0,n-1);return &d[(size_t)k*w*h];}
};
