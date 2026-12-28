// HOST – gemeinsame Bausteine: Vektoren, Rauschen, Netze, Parallelisierung
#pragma once
#include <simd/simd.h>
#include <dispatch/dispatch.h>
#include <vector>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
#include <algorithm>
#include <functional>
using f2=simd_float2; using f3=simd_float3; using f4=simd_float4; using m4=simd_float4x4;
static inline f3 V(float x,float y,float z){return simd_make_float3(x,y,z);}
static inline float mixf(float a,float b,float t){return a+(b-a)*t;}
static inline float sat(float x){return x<0?0:x>1?1:x;}
static inline float sstep(float a,float b,float x){float t=sat((x-a)/(b-a));return t*t*(3-2*t);}
template<class F> void pfor(size_t n,F f){dispatch_apply(n,DISPATCH_APPLY_AUTO,^(size_t i){f(i);});}

struct Rng{uint32_t s; Rng(uint32_t seed=1):s(seed*747796405u+2891336453u){next();next();}
  uint32_t next(){s^=s<<13;s^=s>>17;s^=s<<5;return s;}
  float u(){return (next()>>8)*(1.f/16777216.f);} float r(float a,float b){return a+(b-a)*u();}
  float n(){return std::sqrt(-2*std::log(u()+1e-7f))*std::cos(6.2831853f*u());}
  f3 dir(){float z=r(-1,1),a=r(0,6.2831853f),q=std::sqrt(1-z*z);return V(q*cosf(a),q*sinf(a),z);} };
static inline float h31(int x,int y,int z){uint32_t h=x*374761393u+y*668265263u+z*2147483647u*3u+z*1274126177u;h=(h^(h>>13))*1274126177u;h^=h>>16;return (h&0xffffff)*(1.f/16777216.f);}
static inline float vnoise(f3 p){f3 i=simd::floor(p),f=p-i;f=f*f*(3-2*f);int x=i.x,y=i.y,z=i.z;
  auto L=[](float a,float b,float t){return a+(b-a)*t;};
  return L(L(L(h31(x,y,z),h31(x+1,y,z),f.x),L(h31(x,y+1,z),h31(x+1,y+1,z),f.x),f.y),
           L(L(h31(x,y,z+1),h31(x+1,y,z+1),f.x),L(h31(x,y+1,z+1),h31(x+1,y+1,z+1),f.x),f.y),f.z);}
static inline float fbm(f3 p,int o=4){float a=.5,s=0;for(int i=0;i<o;i++){s+=a*vnoise(p);p=p*2.03f+V(17.1,3.7,9.2);a*=.5;}return s;}

enum Mat:uint32_t{M_SKIN=0,M_SHEET,M_BLANKET,M_PILLOW,M_FLOOR,M_WALL,M_HAIR,M_MANDY,M_CHARLY,M_WOOD,M_PM,M_PC,M_MASS,M_AUGE};
struct Vtx{float p[3],n[3],uv[2];uint32_t mat;float aux;};
static inline Vtx mkv(f3 p,f3 n,f2 uv,uint32_t m,float a=0){return Vtx{{p.x,p.y,p.z},{n.x,n.y,n.z},{uv.x,uv.y},m,a};}
static inline f3 vp(const Vtx&v){return V(v.p[0],v.p[1],v.p[2]);} static inline f3 vn(const Vtx&v){return V(v.n[0],v.n[1],v.n[2]);}
struct Mesh{std::vector<Vtx> v;std::vector<uint32_t> i;
  void tri(uint32_t a,uint32_t b,uint32_t c){i.push_back(a);i.push_back(b);i.push_back(c);}
  void quad(f3 a,f3 b,f3 c,f3 d,uint32_t m,float aux=0){f3 n=simd_normalize(simd_cross(b-a,d-a));uint32_t k=v.size();
    v.push_back(mkv(a,n,f2{0,0},m,aux));v.push_back(mkv(b,n,f2{1,0},m,aux));v.push_back(mkv(c,n,f2{1,1},m,aux));v.push_back(mkv(d,n,f2{0,1},m,aux));tri(k,k+1,k+2);tri(k,k+2,k+3);} };

// Dreidimensionales Feld -> Netz (Surface Nets). Feld < 0 ist innen.
struct Grid{f3 lo;float h;int nx,ny,nz;std::vector<float> d;
  void init(f3 a,f3 b,float hh,float val){lo=a;h=hh;nx=(b.x-a.x)/h+2;ny=(b.y-a.y)/h+2;nz=(b.z-a.z)/h+2;d.assign((size_t)nx*ny*nz,val);}
  size_t id(int x,int y,int z)const{return ((size_t)z*ny+y)*nx+x;} };
void surfaceNets(const Grid&g,std::vector<f3>&P,std::vector<f3>&N,std::vector<uint32_t>&I);

// Audio
struct Audio{int sr=48000;std::vector<float> x;float dt=.005f;std::vector<float> sub,hi;std::vector<float> on; // on: Drum-Anschläge (s)
  bool load(const char*path);float subAt(float t)const;float hiAt(float t)const;};
constexpr double BPM=172.59,BEAT=60.0/BPM,BEAT0=.17132,DROP=BEAT0+160*BEAT;
struct Auge{f3 c,f,u;float r;};std::vector<Auge> ladeAugen(const char*path,std::vector<uint32_t>*ix=nullptr,std::vector<f3>*dp=nullptr,std::vector<f3>*dn=nullptr);


// Körper, Bett
struct Audio;
struct Body{std::vector<f3> p,n,rest;std::vector<float> form;std::vector<f2> uv;std::vector<uint32_t> i;std::vector<f3> joint;std::vector<float> h1;float hub=0;Grid sdf;bool load(const char*,const Body*vor=nullptr);
  float d(f3 q)const;f3 g(f3 q)const;};
enum{J_HEAD,J_NECK,J_SP1,J_SP2,J_UAL,J_LAL,J_WRL,J_UAR,J_LAR,J_WRR,J_FL,J_FR,J_ULL,J_ULR};
struct Cloth{std::vector<f3> x;std::vector<uint32_t> i;int nx=0,ny=0;};
struct Bed{Body body;Cloth sheet,blanket,pillow;std::vector<float> H;bool build(const char*body,const char*cache,const Body*vor=nullptr);float mat(float x,float y)const;};
constexpr float BEDX=.92f,BEDY0=-.12f,BEDY1=2.06f;
// Mandy und Charly: erst Pulver (Körner), nach dem Treffen flüssige Masse (Fluid + Fäden)
float massR(float t);float kickAt(double t);
struct Motion{const Body*B;int K=0;double zeit=0;std::vector<float> kt;std::vector<int16_t> ks;std::vector<uint8_t> zieht;float skala=1;std::vector<f3> Nk;/* Haltungsfolge, siehe lage.h */bool ladeFolge(const char*);void folge();std::vector<std::vector<f3>> L,Q;std::vector<f3> D,F,T,lidP,lidN;std::vector<uint32_t> lid;std::vector<float> fall;std::vector<uint8_t> keep;f3 lo;int n[3];float h_=.015f;size_t id(int x,int y,int z)const{return ((size_t)z*n[1]+y)*n[0]+x;}
  bool load(const char*,const Body&);void pose(double t,const Audio&);void beulen(double t);simd_float3x3 kopfR[2];f3 kopfA[2],kopfB[2],kopfC[2];float augeS=1;void schaedel();f3 at(f3 p)const;f3 nrm(f3 p,f3 n)const;
  f3 def(f3 p)const{return p+at(p);} f3 cloth(f3 p)const{f3 d=at(p);d.z=std::min(d.z,.0015f);return p+d;} // Laken bleibt liegen, wenn der Rücken hochkommt
  f3 def(f3 p,int v)const{return v<0?def(p):p+D[v]+at(p)-at(B->p[v]);}};
static inline f3 mixf3(f3 a,f3 b,float t){return a+(b-a)*t;}
float grenze(float x,float y,f3 p,double b); // >0: hier liegt Weiß
int loesung(); // wie Mandy und Charly erscheinen: 0 Hände (verworfen), 1 unter der Haut, 2 Wurzeln, 3 zwei Hälften
struct Daemon{struct Impl;Impl*o=nullptr;void build(const Body&);void stelle(float t)const;void mitte(const Motion&)const;float hand(f3 ruhe,int&c)const;size_t grains(const Audio&,float t,const Motion&mo,f3 lo,f3 hi,float dens,float size,Vtx*v,uint32_t*ix,uint32_t base,size_t maxG)const;};
struct Top{int nx=0,ny=0;float dx=.0015f;f2 lo;std::vector<float> B;std::vector<uint8_t> haut;bool skin(float x,float y)const{int a=(x-lo.x)/dx+.5f,b=(y-lo.y)/dx+.5f;return a>=0&&b>=0&&a<nx&&b<ny&&haut[(size_t)b*nx+a];}float at(float x,float y)const;void build(const Bed&);};
struct Goo{struct Impl;Impl*o=nullptr;Top top;std::vector<float> dc,own;f3 C;void build(const Bed&);void feed(const std::vector<f3>&);
  size_t grains(const Audio&,float t,const Motion&mo,f3 lo,f3 hi,float dens,float size,Vtx*v,uint32_t*ix,uint32_t base,size_t maxG)const;
  size_t masse(const Audio&,float t,const Motion&mo,f3 lo,f3 hi,float dens,float size,Vtx*v,uint32_t*ix,uint32_t base,size_t maxG)const; // die vereinte Masse: nur Körner
  void staub(float t,std::vector<f4>&tex)const;
  void strands(const Audio&,float t,const Motion&mo,Mesh&m)const;};

struct Fluid{std::vector<uint8_t> sk;int nx,ny;float dx;f2 lo;int f0=0,f1=0;double T0,FPS;const uint8_t*map=nullptr;bool open(const char*cache,const Goo&,const Bed&,const Audio&,Motion&,double T0,double FPS,int f1);bool frame(double t,const Goo&,std::vector<f4>&tex,std::vector<float>&h)const;};
struct MatDef{f4 a,b,c;};extern std::vector<MatDef> MATS;struct Img{int w,h;std::vector<uint8_t> px;};Img makePrints();Img makeInk(const Body&,const Audio&,int N);struct Phone{f3 c,u,v;};void buildThings(Mesh&,const Bed&,Phone&,std::vector<f3>&feedC);
void formen(Body&);struct Haut{int n;std::vector<simd_half4> a,b;};Haut makeHaut(const Body&,int N);float spannung(double t); // Anatomie
float scalpMask(f3 rest,float zt);void buildHair(const Body&,Mesh&,std::vector<int>&root,const std::function<float(float,float)>&boden);
void normals(const std::vector<f3>&x,const std::vector<uint32_t>&i,std::vector<f3>&n);
const std::string&lage();std::string daten(const char*f); // LAGE=name: andere Haltung, Daten aus data/name/
struct Cam{f3 p,t;float fov,roll,focus,ap;};
