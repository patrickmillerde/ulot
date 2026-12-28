#include "common.h"
#include <cstring>
bool Audio::load(const char*path){FILE*f=fopen(path,"rb");if(!f)return false;char id[4];uint32_t sz;fseek(f,12,SEEK_SET);std::vector<int16_t> pcm;
  while(fread(id,1,4,f)==4&&fread(&sz,4,1,f)==1){if(!memcmp(id,"data",4)){pcm.resize(sz/2);size_t r=fread(pcm.data(),2,sz/2,f);pcm.resize(r);break;}fseek(f,sz+(sz&1),SEEK_CUR);}
  fclose(f);x.resize(pcm.size()/2);for(size_t i=0;i<x.size();i++)x[i]=(pcm[2*i]+pcm[2*i+1])/65536.f;
  int H=int(sr*dt);size_t n=x.size()/H;sub.resize(n);hi.resize(n);
  float l1=0,l2=0,h1=0,k=1-expf(-6.283f*100/sr),kh=1-expf(-6.283f*2500/sr),es=0;std::vector<float> e(n);
  for(size_t i=0;i<n;i++){float a=0,b=0;for(int j=0;j<H;j++){float s=x[i*H+j];l1+=k*(s-l1);l2+=k*(l1-l2);h1+=kh*(s-h1);a+=l2*l2;b+=(s-h1)*(s-h1);}
    float r=sqrtf(a/H);es=r>es?mixf(es,r,.5f):mixf(es,r,.06f);sub[i]=es;e[i]=sqrtf(b/H);}
  float ms=0,mh=0;for(size_t i=0;i<n;i++){ms=std::max(ms,sub[i]);mh=std::max(mh,e[i]);}
  float eh=0;for(size_t i=0;i<n;i++){sub[i]=sat(sub[i]/ms);float q=e[i]/mh;eh=q>eh?q:eh*.93f;hi[i]=eh;}
  float last=-1;for(size_t i=4;i+1<n;i++){float d=logf(1+40*e[i]/mh)-logf(1+40*e[i-3]/mh);float t=i*dt;if(d>.75f&&t-last>.075f){on.push_back(t);last=t;}}
  return true;}
float Audio::subAt(float t)const{int i=t/dt;return i<0||i>=(int)sub.size()?0:sub[i];}
float Audio::hiAt(float t)const{int i=t/dt;return i<0||i>=(int)hi.size()?0:hi[i];}
