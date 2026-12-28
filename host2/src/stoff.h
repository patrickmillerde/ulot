// Stoffsimulation (XPBD, Jacobi, parallel): von bett.cpp und den eigenen Haltungen (lage_*.cpp) benutzt.
#pragma once
#include "common.h"
#include <functional>
static std::vector<float> BOT; // Unterseite des Körpers
constexpr int HX=240,HY=260;constexpr float HS=.01f,HX0=-1.2f,HY0=-.3f;

static float wave(f3 q,float lam,float seed,float ang,float turn){float a=ang+turn*(fbm(q*1.3f+seed,2)-.45f)*6;float u=(q.x*cosf(a)+q.y*sinf(a))/lam+2.2f*fbm(q*2.6f+seed*3,3);float w=sinf(6.2831853f*u);return w*(.35f+1.3f*vnoise(q*3.7f+seed*7));}
struct Sim{const Bed&B;std::vector<f3> x,v;std::vector<uint32_t> i;std::vector<int> off,nb;std::vector<float> rest,stiff;std::vector<float> invm;
  float thick=.004f,muM=.5f,muB=.5f,damp=.985f,grav=9.81f,press=0,vol0=0;bool above=true;f3 drag=V(0,0,0);float dragRot=0;f3 pdrag=V(0,0,0);float pdragRot=0;const Cloth*under=nullptr;std::vector<float> UH;
  void link(const std::vector<std::vector<std::pair<int,float>>>&L){off.assign(1,0);nb.clear();rest.clear();stiff.clear();for(auto&l:L){for(auto&[j,k]:l){nb.push_back(j);stiff.push_back(k);}off.push_back(nb.size());}rest.resize(nb.size());for(size_t a=0;a<x.size();a++)for(int e=off[a];e<off[a+1];e++)rest[e]=simd_length(x[a]-x[nb[e]]);}
  f3 bodyFrame(f3 q,f3 d,float r)const{f3 c=B.body.joint[J_SP2];float s=sinf(-r),k=cosf(-r);q-=d;f3 e=q-c;return c+V(e.x*k-e.y*s,e.x*s+e.y*k,e.z);}
  void step(float dt,int its){size_t n=x.size();std::vector<f3> p(n),q(n);std::vector<f3> nrm;float P=0;if(press>0){normals(x,i,nrm);double vol=0;for(size_t t=0;t<i.size();t+=3)vol+=simd_dot(x[i[t]],simd_cross(x[i[t+1]],x[i[t+2]]))/6;P=press*std::max(0.f,(float)(vol0/std::max(vol,1e-5)-1)+.0f);P=std::min(P,press*3);}
    const int C=128;pfor(C,[&](size_t c){for(size_t a=n*c/C;a<n*(c+1)/C;a++){v[a]*=damp;v[a].z-=grav*dt;if(P>0)v[a]+=nrm[a]*(P*dt);float s=simd_length(v[a]);if(s>2.5f)v[a]*=2.5f/s;p[a]=x[a]+v[a]*dt;}});
    for(int k=0;k<its;k++){pfor(C,[&](size_t c){for(size_t a=n*c/C;a<n*(c+1)/C;a++){f3 s=V(0,0,0);float w=0;for(int e=off[a];e<off[a+1];e++){f3 d=p[nb[e]]-p[a];float l=simd_length(d)+1e-9f;float C_=(l-rest[e]);float st=stiff[e];if((st==.121f||st==.081f)&&C_>0)continue;s+=d*(C_/l*.5f*st);w+=st;}q[a]=p[a]+s*(1.9f/std::max(w,1.f)*1.0f);}});
      std::swap(p,q);
      pfor(C,[&](size_t c){for(size_t a=n*c/C;a<n*(c+1)/C;a++){f3 r=p[a];
          // Matratze (gerundeter Kasten mit eingedrückter Oberfläche)
          float ed=std::min(std::min(BEDX-fabsf(r.x),r.y-BEDY0),BEDY1-r.y);float top=(UH.size()?0:0)+B.mat(r.x,r.y);if(UH.size()){int ux=std::clamp((int)((r.x+1.3f)/.006f),0,433),uy=std::clamp((int)((r.y+.3f)/.006f),0,433);top=std::max(top,UH[uy*434+ux]);}
          float rd=.045f;if(ed>-.0f&&r.z<top+thick&&r.z>-.26f){float tz=top+thick;if(ed<rd){float e=1-ed/rd;tz-=rd*(1-sqrtf(std::max(0.f,1-e*e)));}
            if(r.z<tz){float push=tz-r.z;if(ed<.02f&&push>ed+.004f){if(BEDX-fabsf(r.x)==ed)r.x+=(r.x>0?1:-1)*(ed+.001f);else r.y+=(BEDY1-r.y==ed?1:-1)*(ed+.001f);}else{r.z=tz;f3 t=r-x[a];t.z=0;r-=t*muM;}}}
          // Körper
          f3 l=bodyFrame(r,drag,dragRot);float d=B.body.d(l);if(d<thick&&above){f3 g=B.body.g(l);r+=g*(thick-d);f3 was=bodyFrame(x[a],pdrag,pdragRot);f3 t=(r-x[a]);t-=g*simd_dot(t,g);r-=t*muB;(void)was;}
          if(!above){f3 l0=l;int bx=(l0.x-HX0)/HS+.5f,by=(l0.y-HY0)/HS+.5f;if(bx>=0&&by>=0&&bx<HX&&by<HY){float bo=BOT[by*HX+bx];if(bo<.5f){float lz=B.mat(l0.x,l0.y);r.z=std::min(r.z,std::max(bo-.002f,lz+thick*.5f));
              if(bo-lz<.012f){float s=dragRot-pdragRot;f3 e=x[a]-B.body.joint[J_SP2];f3 tg=x[a]+(drag-pdrag)+V(-s*e.y,s*e.x,0);r.x=mixf(r.x,tg.x,.92f);r.y=mixf(r.y,tg.y,.92f);}}}}
          if(r.z<-.50f)r.z=-.50f;p[a]=r;}});}
    pfor(C,[&](size_t c){for(size_t a=n*c/C;a<n*(c+1)/C;a++){v[a]=(p[a]-x[a])/dt;x[a]=p[a];}});}};
static void gridLinks(int nx,int ny,int base,std::vector<std::vector<std::pair<int,float>>>&L,std::function<int(int,int)> id,float bend){
  for(int y=0;y<ny;y++)for(int x=0;x<nx;x++)for(int dy=-2;dy<=2;dy++)for(int dx=-2;dx<=2;dx++){int k=abs(dx)+abs(dy);bool st=k==1,sh=abs(dx)==1&&abs(dy)==1,be=(k==2&&!sh);if(!(st||sh||be))continue;int u=x+dx,v=y+dy;if(u<0||v<0||u>=nx||v>=ny)continue;int a=id(x,y),b=id(u,v);if(a==b)continue;L[a].push_back({b,st?1.f:sh?.45f:bend});}
  if(bend>0)for(int y=0;y<ny;y++)for(int x=0;x<nx;x++)for(int k:{4,8})for(int e=0;e<4;e++){int u=x+(e==0?k:e==1?-k:0),v=y+(e==2?k:e==3?-k:0);if(u<0||v<0||u>=nx||v>=ny)continue;int a=id(x,y),b=id(u,v);if(a!=b)L[a].push_back({b,k==4?.121f:.081f});}}
static Cloth plane(int nx,int ny,f3 o,f3 du,f3 dv){Cloth c;c.nx=nx;c.ny=ny;for(int y=0;y<ny;y++)for(int x=0;x<nx;x++)c.x.push_back(o+du*(float)x+dv*(float)y);for(int y=0;y+1<ny;y++)for(int x=0;x+1<nx;x++){uint32_t a=y*nx+x;if((x+y)&1)c.i.insert(c.i.end(),{a,a+1,a+nx+1,a,a+nx+1,a+nx});else c.i.insert(c.i.end(),{a,a+1,a+nx,a+1,a+nx+1,a+nx});}return c;}
static Cloth refine(const Cloth&c){int nx=c.nx*2-1,ny=c.ny*2-1;Cloth r=plane(nx,ny,V(0,0,0),V(1,0,0),V(0,1,0));auto P=[&](int x,int y){x=std::clamp(x,0,c.nx-1);y=std::clamp(y,0,c.ny-1);return c.x[y*c.nx+x];};
  auto cub=[](f3 a,f3 b,f3 d,f3 e){return (b+d)*.5625f-(a+e)*.0625f;};
  pfor(ny,[&](size_t yy){int y=yy;for(int x=0;x<nx;x++){int a=x/2,b=y/2;f3 o;if(!(x&1)&&!(y&1))o=P(a,b);else if((x&1)&&!(y&1))o=cub(P(a-1,b),P(a,b),P(a+1,b),P(a+2,b));else if(!(x&1))o=cub(P(a,b-1),P(a,b),P(a,b+1),P(a,b+2));else{f3 q[4];for(int k=0;k<4;k++)q[k]=cub(P(a-1,b-1+k),P(a,b-1+k),P(a+1,b-1+k),P(a+2,b-1+k));o=cub(q[0],q[1],q[2],q[3]);}r.x[y*nx+x]=o;}});return r;}
static void put(FILE*f,const Cloth&c){int h[4]={(int)c.x.size(),(int)c.i.size(),c.nx,c.ny};fwrite(h,4,4,f);fwrite(c.x.data(),16,c.x.size(),f);fwrite(c.i.data(),4,c.i.size(),f);}
static bool get(FILE*f,Cloth&c){int h[4];if(fread(h,4,4,f)!=4)return false;c.x.resize(h[0]);c.i.resize(h[1]);c.nx=h[2];c.ny=h[3];return fread(c.x.data(),16,h[0],f)==(size_t)h[0]&&fread(c.i.data(),4,h[1],f)==(size_t)h[1];}
