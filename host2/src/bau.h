// Baukasten für Gegenstände: Drehkörper, Platten, Krümel. Benutzt von dinge.mm und verfall.mm
#pragma once
#include "common.h"
struct X{f3 o;float a=0;f3 ax=V(0,0,1);float b=0;f3 bx=V(1,0,0);f3 operator()(f3 p)const{p=R(p,bx,b);p=R(p,ax,a);return p+o;}f3 n(f3 p)const{return R(R(p,bx,b),ax,a);}static f3 R(f3 p,f3 k,float t){k=simd_normalize(k);return p*cosf(t)+simd_cross(k,p)*sinf(t)+k*simd_dot(k,p)*(1-cosf(t));}};
static void smooth(Mesh&m,size_t v0,size_t i0){std::vector<f3> n(m.v.size()-v0,V(0,0,0));for(size_t t=i0;t<m.i.size();t+=3){f3 a=vp(m.v[m.i[t]]),b=vp(m.v[m.i[t+1]]),c=vp(m.v[m.i[t+2]]);f3 q=simd_cross(b-a,c-a);for(int e=0;e<3;e++)n[m.i[t+e]-v0]+=q;}for(size_t k=0;k<n.size();k++){f3 q=simd_normalize(n[k]+V(0,0,1e-14f));for(int e=0;e<3;e++)m.v[v0+k].n[e]=q[e];}}
// Drehkörper: Profil (Radius, Höhe), Verformung optional
struct P2{float x,y;};static float len(P2 a,P2 b){return hypotf(a.x-b.x,a.y-b.y);}
static void lathe(Mesh&m,const std::vector<P2>&pr,int S,int mt,X x,f4 uv={0,0,1,1},std::function<f3(f3)> w=nullptr){size_t v0=m.v.size(),i0=m.i.size();int P=pr.size();float L=0;std::vector<float> l{0};for(int k=1;k<P;k++)l.push_back(L+=len(pr[k],pr[k-1]));
  for(int k=0;k<P;k++)for(int s=0;s<=S;s++){float a=6.2831853f*s/S;f3 p=V(pr[k].x*cosf(a),pr[k].x*sinf(a),pr[k].y);if(w)p=w(p);m.v.push_back(mkv(x(p),V(0,0,1),simd_make_float2(uv.x+uv.z*s/S,uv.y+uv.w*l[k]/L),mt));}
  for(int k=0;k+1<P;k++)for(int s=0;s<S;s++){uint32_t a=v0+k*(S+1)+s,b=a+1,c=a+S+1;m.i.insert(m.i.end(),{a,b,c+1,a,c+1,c});}smooth(m,v0,i0);
  for(int k=0;k<P;k++)for(int e=0;e<3;e++){float q=m.v[v0+k*(S+1)].n[e]+m.v[v0+k*(S+1)+S].n[e];m.v[v0+k*(S+1)].n[e]=m.v[v0+k*(S+1)+S].n[e]=q*.5f;}}
// Quader mit runden Ecken (Grundriss) und kleiner Fase; Oberseite trägt das Bild
static void plate(Mesh&m,float w,float h,float t,float r,int top,int side,X x,f4 uv={0,0,1,1},std::function<f3(f3)> wf=nullptr){std::vector<f2> o;const int C=6;for(int c=0;c<4;c++)for(int k=0;k<=C;k++){float a=1.5707963f*(c+k/(float)C);float cx=(c==0||c==3?1:-1)*(w/2-r),cy=(c<2?1:-1)*(h/2-r);o.push_back(simd_make_float2(cx+r*cosf(a),cy+r*sinf(a)));}
  int n=o.size();float bv=std::min(t*.25f,.0012f);auto W=[&](f3 p){return x(wf?wf(p):p);};auto UV=[&](f2 p){return simd_make_float2(uv.x+uv.z*(p.x/w+.5f),uv.y+uv.w*(p.y/h+.5f));};
  // Oberseite als feines Gitter aus Ringen, damit Verformungen greifen
  size_t v0=m.v.size(),i0=m.i.size();const int RG=8;for(int g=0;g<=RG;g++)for(int k=0;k<n;k++){f2 p=o[k]*(g/(float)RG)*(1-bv/w*2);m.v.push_back(mkv(W(V(p.x,p.y,t)),V(0,0,1),UV(p),top));}for(int g=0;g<RG;g++)for(int k=0;k<n;k++){uint32_t a=v0+g*n+k,b=v0+g*n+(k+1)%n;m.i.insert(m.i.end(),{a,a+(uint32_t)n,b+(uint32_t)n,a,b+(uint32_t)n,b});}smooth(m,v0,i0);
  v0=m.v.size();i0=m.i.size();float zs[3]={t,t-bv,0},sc[3]={1-bv/w*2,1,1};for(int g=0;g<3;g++)for(int k=0;k<n;k++){f2 p=o[k]*sc[g];m.v.push_back(mkv(W(V(p.x,p.y,zs[g])),V(0,0,1),UV(p),side));}for(int g=0;g<2;g++)for(int k=0;k<n;k++){uint32_t a=v0+g*n+k,b=v0+g*n+(k+1)%n;m.i.insert(m.i.end(),{a,a+(uint32_t)n,b+(uint32_t)n,a,b+(uint32_t)n,b});}smooth(m,v0,i0);}
static void grain(Mesh&m,f3 p,float s,int mt,Rng&r){f3 a=r.dir()*s,b=simd_normalize(simd_cross(a,r.dir()))*s*r.r(.5f,1),c=simd_normalize(simd_cross(a,b))*s*r.r(.5f,1);f3 q[8];for(int i=0;i<8;i++)q[i]=p+(i&1?a:-a)*.5f+(i&2?b:-b)*.5f+(i&4?c:-c)*.5f;int f[6][4]={{0,2,3,1},{4,5,7,6},{0,1,5,4},{2,6,7,3},{0,4,6,2},{1,3,7,5}};for(auto&k:f)m.quad(q[k[0]],q[k[1]],q[k[2]],q[k[3]],mt);}
static void powder(Mesh&m,f3 a,f3 b,float w,float h,int mt,Rng&r,float seed){size_t v0=m.v.size(),i0=m.i.size();f3 d=b-a;float L=simd_length(d);d/=L;f3 s=V(-d.y,d.x,0);int N=L/.0005f,M=12;for(int i=0;i<=N;i++)for(int j=0;j<=M;j++){float u=i/(float)N,v=j/(float)M*2-1;float e=sstep(0,.05f,u)*sstep(1,.93f,u);float ww=w*(.75f+.6f*vnoise(V(u*L*260,seed,0)))*(.4f+.6f*e);f3 p=a+d*(u*L)+s*(v*ww*.5f);float z=h*(1-v*v)*e*(.45f+.95f*vnoise(p*900.f+seed)+.4f*vnoise(p*2600.f));m.v.push_back(mkv(p+V(0,0,z-.00012f),V(0,0,1),f2{0,0},mt));}
  for(int i=0;i<N;i++)for(int j=0;j<M;j++){uint32_t q=v0+i*(M+1)+j;m.i.insert(m.i.end(),{q,q+(uint32_t)M+1,q+(uint32_t)M+2,q,q+(uint32_t)M+2,q+1});}smooth(m,v0,i0);for(int k=0;k<L*9000;k++)grain(m,a+d*r.r(-.004f,L+.004f)+s*(r.n()*w*.55f)+V(0,0,.0002f),r.r(.00025f,.0008f),mt,r);}
// Ein Teil des Zimmers im Netz: Bereich der Ecknummern und Hüllkasten
struct Teil{uint32_t a,e;f3 lo,hi;bool immer;};
