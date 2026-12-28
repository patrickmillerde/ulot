// Die Masse: dünner Flüssigkeitsfilm auf Körper und Laken. Zwei Farben, ein Strömungsfeld.
// Film: läuft Gefälle hinab und wird dabei dünner (Schmiertheorie). Strömung: wirbelnde, inkompressible Bewegung mit Pumpstößen im Takt.
#include "common.h"
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include <cstring>
struct Hd{uint32_t magic,ver;int nx,ny,f0,f1;double T0,FPS;};
constexpr uint32_t VER=16;
static double t0F(int f,double T0,double FPS){return T0+f/FPS;}
bool Fluid::open(const char*cache,const Goo&G,const Bed&bed,const Audio&A,Motion&mo,double T0_,double FPS_,int f1_){const Top&T=G.top;nx=T.nx;ny=T.ny;dx=T.dx;lo=T.lo;T0=T0_;FPS=FPS_;f0=(int)ceil((DROP-T0)*FPS);f1=f1_;size_t M=(size_t)nx*ny;sk.assign(M,0);pfor(ny,[&](size_t y){for(int x=0;x<nx;x++){size_t k=y*nx+x;sk[k]=bed.body.d(V(lo.x+x*dx,lo.y+y*dx,T.B[k]))<.012f;}});for(int it=0;it<2;it++){auto o=sk;pfor(ny,[&](size_t y){if(y<1||(int)y>=ny-1)return;for(int x=1;x<nx-1;x++){size_t k=y*nx+x;sk[k]=o[k]|o[k-1]|o[k+1]|o[k-nx]|o[k+nx];}});}Hd h{0x464c5544,VER,nx,ny,f0,f1,T0,FPS};
  auto tryMap=[&]{int fd=::open(cache,O_RDONLY);if(fd<0)return false;Hd g;struct stat st;bool ok=read(fd,&g,sizeof g)==sizeof g&&!memcmp(&g,&h,sizeof g)&&!fstat(fd,&st)&&(size_t)st.st_size==sizeof h+(size_t)(f1-f0)*M*3;if(ok){void*p=mmap(nullptr,st.st_size,PROT_READ,MAP_SHARED,fd,0);ok=p!=MAP_FAILED;map=ok?(const uint8_t*)p+sizeof h:nullptr;}close(fd);return ok;};
  if(tryMap())return true;
  std::string tmp=std::string(cache)+"."+std::to_string(getpid());FILE*o=fopen(tmp.c_str(),"wb");if(!o)return false;fwrite(&h,sizeof h,1,o);
  std::vector<float> H(M,0),D(M,.5f),fuel(M,1),B=T.B,nH(M),nD(M),Hm(M);std::vector<uint8_t> skin(M,0);for(size_t k=0;k<M;k++){float x=lo.x+(k%nx)*dx,y=lo.y+(k/nx)*dx;skin[k]=bed.body.d(V(x,y,B[k]))<.012f;}
  // halbe Auflösung für die Strömung
  const int hx=nx/2,hy=ny/2;const float hd=dx*2;size_t HM=(size_t)hx*hy;std::vector<float> u(HM,0),v(HM,0),u2(HM),v2(HM),pr(HM,0),p2(HM),dv(HM),wet(HM,0);
  auto P=[&](int n,auto fn){const int C=40;dispatch_apply(C,DISPATCH_APPLY_AUTO,^(size_t c){for(int y=n*(int)c/C;y<n*((int)c+1)/C;y++)fn(y);});};
  auto sm=[](const std::vector<float>&f,int w,int hh,float x,float y){x=std::clamp(x,0.f,w-1.01f);y=std::clamp(y,0.f,hh-1.01f);int a=x,b=y;x-=a;y-=b;const float*q=&f[(size_t)b*w+a];return (q[0]*(1-x)+q[1]*x)*(1-y)+(q[w]*(1-x)+q[w+1]*x)*y;};
  const int SUB=5;Rng rg(4711);struct Vor{f2 c,d;float r;};std::vector<Vor> vo;double tp=DROP;int done=-1;std::vector<uint16_t> oh(M);std::vector<uint8_t> od(M);std::vector<float> noiseH(M);
  P(ny,[&](int y){for(int x=0;x<nx;x++){f3 q=V(lo.x+x*dx,lo.y+y*dx,0);noiseH[(size_t)y*nx+x]=.45f+1.1f*vnoise(q*19.f)*vnoise(q*7.f+3.f)*2;}});
  // Trägheit: bewegt sich der Körper, schwappt die Flüssigkeit
  const int gx_=48,gy_=30;std::vector<std::vector<f3>> G3(f1-f0+3);for(int f=0;f<(int)G3.size();f++){mo.pose(t0F(f0-1+f,T0,FPS),A);G3[f].resize(gx_*gy_);for(int y=0;y<gy_;y++)for(int x=0;x<gx_;x++){float X=lo.x+x*nx*dx/(gx_-1),Y=lo.y+y*ny*dx/(gy_-1);G3[f][y*gx_+x]=mo.at(V(X,Y,T.at(X,Y)));}}
  for(int f=f0;f<f1;f++){std::vector<f2> ac(gx_*gy_);for(size_t k=0;k<ac.size();k++){f3 q=(G3[f-f0+2][k]-G3[f-f0+1][k]*2+G3[f-f0][k])*(float)(FPS*FPS);ac[k]=simd_make_float2(-q.x,-q.y)*1.6f;}double te=t0F(f,T0,FPS);double dts=(te-tp)/SUB;for(int s=0;s<SUB;s++){float dt=dts;double t=tp+dts*(s+1);float Rf=massR(t),sub=A.subAt(t),kk=kickAt(t);const float ruhe=(t-DROP)/BEAT>10.58?.46f:1;/* ab der Nahaufnahme gleitet die Masse schwerer, sonst flimmert das Muster */double beat=(t-DROP)/BEAT;int ev=(int)floor(beat/4)*2+(fmod(beat,4)>=2.5?1:0);float pump=0;
      if(ev>done){done=ev;float ext=.05f+.45f*std::min(.62f,Rf);int nv=26+std::min(50,(int)(Rf*110));for(int k=0;k<nv;k++){float a=rg.u()*6.2832f,q=ext*sqrtf(rg.u());float b=a+rg.r(-1.9f,1.9f),w=rg.r(.18f,.50f)*(ev?1:1.5f)*ruhe;vo.push_back({simd_make_float2(G.C.x+cosf(a)*q*1.35f,G.C.y+sinf(a)*q),simd_make_float2(cosf(b)*w,sinf(b)*w),rg.r(.007f,.026f)});}}
      pump=(ev==0?2.4f:1.0f)*kk*kk*kk*ruhe;float amb=(.24f+.62f*sub)*ruhe;
      // 1 Quelle: Pulver, das von der Reaktion erfasst wird, wird flüssig
      P(ny,[&](int y){for(int x=0;x<nx;x++){size_t k=(size_t)y*nx+x;float add=0,own=G.own[k];if(G.dc[k]<Rf&&fuel[k]>0){float a=std::min(fuel[k],dt/.16f);fuel[k]-=a;add=a*(skin[k]?.00125f:.00075f)*noiseH[k];}
          float rx=(lo.x+x*dx-G.C.x),ry=(lo.y+y*dx-G.C.y);float g=expf(-(rx*rx+ry*ry)/(.034f*.034f));if(pump>.02f&&g>.01f){float q=pump*g*dt*.020f;float w=own;if(ev&1)w=1-own;add+=q;own=mixf(own,w,.35f);}
          if(add>0){float n=H[k]+add;D[k]=(D[k]*H[k]+own*add)/n;H[k]=n;}}});
      // 2 Strömung: Wirbel, Bass, Dämpfung
      P(hy,[&](int y){for(int x=0;x<hx;x++){size_t k=(size_t)y*hx+x;size_t q=(size_t)(y*2)*nx+x*2;wet[k]=sstep(.00010f,.0006f,(H[q]+H[q+1]+H[q+nx]+H[q+nx+1])*.25f);}});
      P(hy,[&](int y){for(int x=0;x<hx;x++){size_t k=(size_t)y*hx+x;if(wet[k]<=0){u[k]=v[k]=0;continue;}float X=lo.x+(x+.5f)*hd,Y=lo.y+(y+.5f)*hd,fx=0,fy=0;for(auto&w:vo){float ax=X-w.c.x,ay=Y-w.c.y;if(fabsf(ax)>w.r*6||fabsf(ay)>w.r*6)continue;float l=simd_length(w.d),al=(ax*w.d.x+ay*w.d.y)/l,ac=(ay*w.d.x-ax*w.d.y)/l+al*.35f*sinf(al/w.r*1.3f+w.c.x*90);float rr=(al*al*.22f+ac*ac*1.6f)/(w.r*w.r);if(rr>9)continue;float g=expf(-rr);fx+=w.d.x*g;fy+=w.d.y*g;}
          float wx=.020f*(vnoise(V(X*11,Y*11,(float)t*.9f+30))-.5f),wy=.020f*(vnoise(V(X*11,Y*11,(float)t*.9f+60))-.5f);f3 q=V((X+wx)*13,(Y+wy)*13,(float)t*2.0f);float e=.12f;float n0=vnoise(q),nxx=vnoise(q+V(e,0,0)),nyy=vnoise(q+V(0,e,0));float cxu=(nyy-n0)/e,cyv=-(nxx-n0)/e;f3 q2=V((X+wx)*41,(Y+wy)*41,(float)t*2.8f+7);float m0=vnoise(q2),m1=vnoise(q2+V(e,0,0)),m2=vnoise(q2+V(0,e,0));fx+=11.5f*dt*amb*(.85f*cxu+1.0f*(m2-m0)/e);fy+=11.5f*dt*amb*(.85f*cyv-1.0f*(m1-m0)/e);
          {float ax=(float)x/hx*(gx_-1),ay=(float)y/hy*(gy_-1);int a=ax,b=ay;ax-=a;ay-=b;f2 q=(ac[b*gx_+a]*(1-ax)+ac[b*gx_+a+1]*ax)*(1-ay)+(ac[std::min(b+1,gy_-1)*gx_+a]*(1-ax)+ac[std::min(b+1,gy_-1)*gx_+a+1]*ax)*ay;fx+=std::clamp(q.x,-14.f,14.f)*dt*ruhe;fy+=std::clamp(q.y,-14.f,14.f)*dt*ruhe;}
          float da=expf(-dt*4.6f);u[k]=(u[k]*da+fx*(1.f))*wet[k];v[k]=(v[k]*da+fy)*wet[k];}});
      vo.clear();
      // Advektion der Geschwindigkeit
      P(hy,[&](int y){for(int x=0;x<hx;x++){size_t k=(size_t)y*hx+x;float bx=x-u[k]*dt/hd,by=y-v[k]*dt/hd;u2[k]=sm(u,hx,hy,bx,by);v2[k]=sm(v,hx,hy,bx,by);}});std::swap(u,u2);std::swap(v,v2);
      // Druck: hält die Flüssigkeit dicht, der Pumpstoß drückt nach außen
      P(hy,[&](int y){if(y<1||y>=hy-1)return;for(int x=1;x<hx-1;x++){size_t k=(size_t)y*hx+x;float rx=lo.x+(x+.5f)*hd-G.C.x,ry=lo.y+(y+.5f)*hd-G.C.y;float S=pump*6.5f*expf(-(rx*rx+ry*ry)/(.036f*.036f));dv[k]=(u[k+1]-u[k-1]+v[k+hx]-v[k-hx])*.5f-S*hd;}});
      for(int it=0;it<46;it++){P(hy,[&](int y){if(y<1||y>=hy-1)return;for(int x=1;x<hx-1;x++){size_t k=(size_t)y*hx+x;p2[k]=wet[k]<=0?0:(pr[k-1]+pr[k+1]+pr[k-hx]+pr[k+hx]-dv[k])*.25f;}});std::swap(pr,p2);}
      P(hy,[&](int y){if(y<1||y>=hy-1)return;for(int x=1;x<hx-1;x++){size_t k=(size_t)y*hx+x;u[k]=std::clamp((u[k]-(pr[k+1]-pr[k-1])*.5f)*wet[k],-1.6f,1.6f);v[k]=std::clamp((v[k]-(pr[k+hx]-pr[k-hx])*.5f)*wet[k],-1.6f,1.6f);}});
      // 3 Film und Farbe mitnehmen (MacCormack, bleibt scharf)
      auto vel=[&](float x,float y){float a=(x-.5f)*.5f,b=(y-.5f)*.5f;return simd_make_float2(sm(u,hx,hy,a,b),sm(v,hx,hy,a,b))*(dt/dx);};
      P(ny,[&](int y){for(int x=0;x<nx;x++){size_t k=(size_t)y*nx+x;f2 w=vel(x,y);nD[k]=sm(D,nx,ny,x-w.x,y-w.y);nH[k]=sm(H,nx,ny,x-w.x,y-w.y);}});
      P(ny,[&](int y){for(int x=0;x<nx;x++){size_t k=(size_t)y*nx+x;f2 w=vel(x,y);float bx=x-w.x,by=y-w.y;float bk=sm(nD,nx,ny,x+w.x,y+w.y);float r=nD[k]+.5f*(D[k]-bk);int a=std::clamp((int)floorf(bx),0,nx-2),b=std::clamp((int)floorf(by),0,ny-2);const float*q=&D[(size_t)b*nx+a];float mn=std::min({q[0],q[1],q[nx],q[nx+1]}),mx=std::max({q[0],q[1],q[nx],q[nx+1]});Hm[k]=std::clamp(r,mn,mx);}});
      std::swap(D,Hm);std::swap(H,nH);
      // 4 Ablaufen: Fluss ~ h² · Gefälle
      const float K=2.6e4f;P(ny,[&](int y){for(int x=0;x<nx;x++){size_t k=(size_t)y*nx+x;nH[k]=H[k];nD[k]=D[k]*H[k];}});
      auto fl=[&](size_t a,size_t b){float s=(B[a]+H[a])-(B[b]+H[b]);float hu=s>0?H[a]:H[b];if(hu<.00006f)return 0.f;float sl=std::clamp(s/dx,-1.6f,1.6f);float q=K*hu*hu*(skin[s>0?a:b]?1.f:.35f)*sl*dt/dx*hu;float lim=.16f*std::max(0.f,hu-.00022f);return std::clamp(q,-lim,lim);};
      P(ny,[&](int y){if(y<1||y>=ny-1)return;for(int x=1;x<nx-1;x++){size_t k=(size_t)y*nx+x;if(H[k]<=0&&H[k-1]<=0&&H[k+1]<=0&&H[k-nx]<=0&&H[k+nx]<=0)continue;float q[4]={fl(k,k-1),fl(k,k+1),fl(k,k-nx),fl(k,k+nx)};size_t nb[4]={k-1,k+1,k-nx,k+nx};for(int j=0;j<4;j++){nH[k]-=q[j];nD[k]-=q[j]*(q[j]>0?D[k]:D[nb[j]]);}}});
      P(ny,[&](int y){for(int x=0;x<nx;x++){size_t k=(size_t)y*nx+x;H[k]=std::max(0.f,nH[k]);float d=H[k]>1e-6f?std::clamp(nD[k]/H[k],0.f,1.f):D[k];d+=(d-.5f)*d*(1-d)*2.2f*dt*11;D[k]=std::clamp(d,0.f,1.f);}});
      // 5 Oberflächenspannung glättet den Film
      P(ny,[&](int y){for(int x=0;x<nx;x++){size_t k=(size_t)y*nx+x;if(y<1||y>=ny-1||x<1||x>=nx-1){Hm[k]=0;continue;}float a=(H[k-1]+H[k+1]+H[k-nx]+H[k+nx])*.25f;Hm[k]=H[k]+(a-H[k])*.10f;}});std::swap(H,Hm);
    }tp=te;P(ny,[&](int y){for(int x=0;x<nx;x++){size_t k=(size_t)y*nx+x;oh[k]=std::min(65535.f,H[k]*5e5f);od[k]=D[k]*255+.5f;}});fwrite(oh.data(),2,M,o);fwrite(od.data(),1,M,o);if((f-f0)%40==0){double ar=0,vo_=0;for(size_t k=0;k<M;k++){ar+=H[k]>.0002f;vo_+=H[k];}fprintf(stderr,"Flüssigkeit %d/%d: %.3f m², %.0f ml\n",f-f0,f1-f0,ar*dx*dx,vo_*dx*dx*1e6);}}
  fclose(o);rename(tmp.c_str(),cache);return tryMap();}
bool Fluid::frame(double t,const Goo&G,std::vector<f4>&tex,std::vector<float>&hh)const{int f=(int)round((t-T0)*FPS);size_t M=(size_t)nx*ny;if(!map||f<f0){return false;}f=std::min(f,f1-1);const uint8_t*b=map+(size_t)(f-f0)*M*3;const uint16_t*h=(const uint16_t*)b;const uint8_t*d=b+M*2;tex.resize(M);hh.resize(M);static std::vector<float> S;S.resize(M);std::vector<float> a(M);const float Rf=massR(t);
  pfor(ny,[&](size_t y){for(int x=0;x<nx;x++){size_t k=y*nx+x;hh[k]=h[k]*2e-6f;if(sk[k]){float w=Rf-G.dc[k];if(w>.004f)hh[k]=std::max(hh[k],.00050f*sstep(.004f,.045f,w));}S[k]=G.top.B[k]+hh[k];}});
  // Kaum benetzte Stellen übernehmen die Farbe der satteren Nachbarn
  static std::vector<float> dd,hw,d2,h2;dd.resize(M);hw.resize(M);pfor(ny,[&](size_t y){for(int x=0;x<nx;x++){size_t k=y*nx+x;dd[k]=d[k]/255.f;hw[k]=h[k]*2e-6f;}});
  for(int it=0;it<14;it++){d2=dd;h2=hw;pfor(ny,[&](size_t y){if(y<1||(int)y>=ny-1)return;for(int x=1;x<nx-1;x++){size_t k=y*nx+x;if(!sk[k]||h2[k]>.00026f)continue;size_t b=k;for(size_t q:{k-1,k+1,k-nx,k+nx})if(h2[q]*.98f>h2[b])b=q;if(b!=k){dd[k]=d2[b];hw[k]=h2[b]*.98f;}}});}
  for(int it=0;it<3;it++){pfor(ny,[&](size_t y){for(int x=0;x<nx;x++){size_t k=y*nx+x;if(y<1||(int)y>=ny-1||x<1||x>=nx-1){a[k]=S[k];continue;}float s=S[k],w=1;for(size_t q:{k-1,k+1,k-nx,k+nx})if(fabsf(S[q]-S[k])<.006f){s+=S[q];w++;}a[k]=s/w;}});std::swap(S,a);}
  pfor(ny,[&](size_t y){for(int x=0;x<nx;x++){size_t k=y*nx+x;float gx=0,gy=0;if(y>0&&(int)y<ny-1&&x>0&&x<nx-1){gx=(S[k+1]-S[k-1])/(2*dx);gy=(S[k+nx]-S[k-nx])/(2*dx);}tex[k]=simd_make_float4(hh[k]*1000,dd[k],std::clamp(gx,-4.f,4.f),std::clamp(gy,-4.f,4.f));}});return true;}
