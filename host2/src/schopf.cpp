// Der Schopf: blondiert, mit dunklem Ansatz, seit Tagen ungewaschen, vom Kissen verdrückt.
// Leitsträhnen werden wirklich hingelegt (Schwerkraft, Steifigkeit, Kopf, Kissen, Eigenvolumen), dann folgen ihnen 120 000 einzelne Haare.
#include "common.h"
#include <unordered_map>
#include <functional>
float scalpMask(f3 q,float zt);
static f3 drehe(f3 a,f3 b,f3 v){ // kleinste Drehung, die a auf b legt, angewandt auf v
  f3 c=simd_cross(a,b);float d=simd_dot(a,b);if(d<-.999f)return v;return v+simd_cross(c,v)+simd_cross(c,simd_cross(c,v))/(1+d);}
size_t SCHOPF_V=0,SCHOPF_I=0,SCHOPF_N=0;int SCHOPF_S=0; // Lage des Schopfs im Netz, für die grobe Fassung in main.mm
void buildSchopf(const Body&B,Mesh&m,std::vector<int>&root,const std::function<float(float,float)>&boden){
  const int S=16;Rng r(4711);float zt=0;for(auto&q:B.rest)zt=std::max(zt,q.z);
  std::vector<float> cum;std::vector<uint32_t> tr;double A=0;
  for(size_t t=0;t<B.i.size();t+=3){f3 c=(B.rest[B.i[t]]+B.rest[B.i[t+1]]+B.rest[B.i[t+2]])/3;if(zt-c.z>.20f)continue;float s=scalpMask(c,zt);if(s<=0)continue;f3 a=B.p[B.i[t]];A+=s*simd_length(simd_cross(B.p[B.i[t+1]]-a,B.p[B.i[t+2]]-a));cum.push_back(A);tr.push_back(t);}
  f3 top=V(0,0,0),front=V(0,0,0),cen=V(0,0,0);float wt=0,wf=0,wc=0;for(size_t k=0;k<B.p.size();k++){f3 q=B.rest[k];if(zt-q.z>.22f)continue;cen+=B.p[k];wc++;if(zt-q.z<.02f){top+=B.p[k];wt++;}if(q.y<-.135f&&fabsf(q.x)<.03f){front+=B.p[k];wf++;}}
  cen/=wc;top=simd_normalize(top/wt-cen);front=simd_normalize(front/std::max(wf,1.f)-cen);front=simd_normalize(front-top*simd_dot(front,top));f3 side=simd_cross(top,front);
  auto pick=[&](Rng&r,f3&p,f3&n,f3&q,int&v){for(int g=0;g<60;g++){size_t t=tr[std::min(tr.size()-1,(size_t)(std::lower_bound(cum.begin(),cum.end(),r.u()*A)-cum.begin()))];float a=r.u(),b=r.u();if(a+b>1){a=1-a;b=1-b;}uint32_t i=B.i[t],j=B.i[t+1],k=B.i[t+2];v=i;p=B.p[i]*(1-a-b)+B.p[j]*a+B.p[k]*b;n=simd_normalize(B.n[i]*(1-a-b)+B.n[j]*a+B.n[k]*b);q=B.rest[i]*(1-a-b)+B.rest[j]*a+B.rest[k]*b;if(r.u()<=scalpMask(q,zt))return true;}return false;};
  auto rausch=[](f3 q,float f,float s){return V(vnoise(q*f+s)-.5f,vnoise(q*f+s+31.f)-.5f,vnoise(q*f+s+67.f)-.5f);};
  // ---- Leitsträhnen
  struct Leit{f3 p[S+1],v[S+1],n,q,d0,kr;float L,kleb;};std::vector<Leit> G;const int NG=1700;const float R=.016f;
  auto K3=[&](f3 q,int a,int b,int c){return (((int64_t)floorf(q.x/R)+a+512)<<20)|(((int64_t)floorf(q.y/R)+b+512)<<10)|((int64_t)floorf(q.z/R)+c+512);};std::unordered_map<int64_t,std::vector<int>> hg;
  for(int g=0;g<60000&&(int)G.size()<NG;g++){f3 p,n,q;int v;if(!pick(r,p,n,q,v))break;bool nah=false;for(int a=-1;a<=1&&!nah;a++)for(int b=-1;b<=1&&!nah;b++)for(int c=-1;c<=1&&!nah;c++){auto it=hg.find(K3(q,a,b,c));if(it!=hg.end())for(int i:it->second)if(simd_length(G[i].q-q)<.0036f){nah=true;break;}}if(nah)continue;
    Leit e;e.n=n;e.q=q;float h=zt-q.z,oben=sstep(.105f,.045f,h),stirn=sstep(-.035f,-.085f,q.y)*sstep(.085f,.05f,h);
    // Schnitt: selbst geschnitten, oben lang, Seiten kürzer, büschelweise ungleich
    float stufe=.62f+.75f*vnoise(q*38.f+3.f);e.L=(mixf(.041f,.102f,oben)+.030f*stirn)*stufe*r.r(.82f,1.12f);
    // Wuchs: vom Wirbel weg, um ihn herum gedreht, vorn nach vorn und zur Seite
    f3 wirbel=simd_normalize(top*.62f-front*.78f+side*.10f);f3 f=simd_normalize(p-cen)-wirbel;f-=n*simd_dot(f,n);f=simd_normalize(f+V(1e-6f,0,0));f=simd_normalize(f+simd_cross(n,f)*.55f+side*(.55f*stirn)+rausch(q,17.f,2.f)*3.5f+rausch(q,48.f,9.f)*1.3f);f-=n*simd_dot(f,n);f=simd_normalize(f);
    {e.kleb=(stirn>.12f&&vnoise(q*60.f+21.f)>.43f)?1.f:0.f;}e.d0=simd_normalize(f+n*(e.kleb>0?.18f:mixf(.34f,.58f,oben)*r.r(.5f,1.5f)));
    e.kr=rausch(q,26.f,55.f)*r.r(18.f,58.f); // Eigenkrümmung (1/m), büschelweise ähnlich
    for(int j=0;j<=S;j++){e.p[j]=p-n*.0008f+e.d0*(e.L*j/S);e.v[j]=V(0,0,0);}
    if(e.kleb>0){ // verschwitzt: klebt in Schlangenlinien auf Stirn und Schläfe
      e.L=std::max(e.L,.060f)*r.r(.85f,1.15f);f3 d=simd_normalize(f*.6f-top*.8f+side*(1.1f*(vnoise(q*31.f+4.f)-.5f))),x=p-n*.0008f;float ph=vnoise(q*50.f)*6.28f;for(int j=1;j<=S;j++){f3 g=B.g(x);d=simd_normalize(d+simd_cross(g,d)*(.34f*sinf(ph+j*.75f))+rausch(x,35.f,8.f)*.35f);d=simd_normalize(d-g*simd_dot(d,g));x+=d*(e.L/S);float sd=B.d(x);x+=B.g(x)*(.0008f-sd);e.p[j]=x;if(j==1)e.d0=simd_normalize(x-p);}}hg[K3(q,0,0,0)].push_back((int)G.size());G.push_back(e);}
  // ---- Hinlegen: ortsbasierte Dynamik. Dichtegitter hält das Volumen, ungewaschenes Haar liegt bei etwa 4 % Füllung
  const float HZ=.005f;f3 lo=cen-V(.22f,.22f,.18f);const int GX=88,GY=88,GZ=72;std::vector<float> rho((size_t)GX*GY*GZ),tmp;auto gi=[&](int x,int y,int z){return ((size_t)z*GY+y)*GX+x;};
  const float dt=1/90.f,masse=1.f;const int SCHRITTE=260;
  for(int it=0;it<SCHRITTE;it++){std::fill(rho.begin(),rho.end(),0.f);
    for(auto&g:G)for(int j=1;j<=S;j++){f3 c=(g.p[j]-lo)/HZ;int x=c.x,y=c.y,z=c.z;if(x<0||y<0||z<0||x>=GX-1||y>=GY-1||z>=GZ-1)continue;float u=c.x-x,v=c.y-y,w=c.z-z,mm=masse*g.L;for(int e=0;e<8;e++)rho[gi(x+(e&1),y+((e>>1)&1),z+(e>>2))]+=mm*(e&1?u:1-u)*(e&2?v:1-v)*(e&4?w:1-w);}
    const float voll=.75f; // Ruhedichte des Gitters
    pfor(48,[&](size_t s){for(size_t i=G.size()*s/48;i<G.size()*(s+1)/48;i++){auto&g=G[i];const float l=g.L/S;f3 alt[S+1];for(int j=0;j<=S;j++)alt[j]=g.p[j];
        for(int j=2;j<=S;j++){f3 c=(g.p[j]-lo)/HZ;int x=c.x+.5f,y=c.y+.5f,z=c.z+.5f;f3 druck=V(0,0,0);if(x>0&&y>0&&z>0&&x<GX-1&&y<GY-1&&z<GZ-1){float ro=rho[gi(x,y,z)];if(ro>voll*.5f){druck=V(rho[gi(x-1,y,z)]-rho[gi(x+1,y,z)],rho[gi(x,y-1,z)]-rho[gi(x,y+1,z)],rho[gi(x,y,z-1)]-rho[gi(x,y,z+1)]);druck*=.5f*std::min(ro/voll-.5f,2.f);}}
          f3 a=V(0,0,-9.81f)+druck*26.f;if(g.kleb>0){f3 gr=B.g(g.p[j]);a=V(0,0,-1.2f)-gr*9.f;}g.v[j]=(g.v[j]+a*dt)*(g.kleb>0?.40f:.93f);g.p[j]+=g.v[j]*dt;}
        for(int q=0;q<14;q++){ // Länge, Steifigkeit (Biegelänge eines Haars: gut 4 cm), Kopf, Kissen
          f3 d=g.d0;for(int j=0;j<S;j++){f3 z=g.p[j]+d*l;float t=j/(float)S;float k=j==0?1.f:(g.kleb>0?.05f:.060f)*powf(1-t,1.6f)+.004f;f3 u=g.p[j+1]+(z-g.p[j+1])*k;u=u-g.p[j];float L=simd_length(u)+1e-9f;f3 nd=u/L;if(j>0){g.p[j+1]=g.p[j]+nd*l;}else g.p[1]=g.p[0]+g.d0*l;f3 e=j>0?nd:g.d0;d=simd_normalize(e+simd_cross(g.kr,e)*l);}
          for(int j=1;j<=S;j++){float t=j/(float)S,mn=g.kleb>0?.0006f:.0010f+.0030f*sstep(0,.4f,t)*h31(i,3,7);float sd=B.d(g.p[j]);if(sd<mn)g.p[j]+=B.g(g.p[j])*(mn-sd);float bo=boden(g.p[j].x,g.p[j].y);if(bo>-.9f&&g.p[j].z<bo+.0012f)g.p[j].z=bo+.0012f;}}
        for(int j=1;j<=S;j++){g.v[j]=(g.p[j]-alt[j])/dt;float sd=B.d(g.p[j]);if(sd<.006f)g.v[j]*=.55f;float V_=simd_length(g.v[j]);if(V_>1.2f)g.v[j]*=1.2f/V_;}}});}
  // ---- Büschel: große Strähnen, kleine Strähnen, einzelne Ausreißer
  struct Haar{f3 p,n,q;int v,a,b;int g[3];float w[3];float cut;};auto naechste=[&](f3 q,int*o,float*w){float bd[3]={9,9,9};int bi[3]={-1,-1,-1};for(int a=-1;a<=1;a++)for(int b=-1;b<=1;b++)for(int c=-1;c<=1;c++){auto it=hg.find(K3(q,a,b,c));if(it==hg.end())continue;for(int i:it->second){float d=simd_length(G[i].q-q);for(int k=0;k<3;k++)if(d<bd[k]){for(int e=2;e>k;e--){bd[e]=bd[e-1];bi[e]=bi[e-1];}bd[k]=d;bi[k]=i;break;}}}if(bi[0]<0)return false;float s=0;f3 r0=simd_normalize(G[bi[0]].p[S]-G[bi[0]].p[0]);for(int k=0;k<3;k++){o[k]=bi[k]<0?bi[0]:bi[k];f3 rr=simd_normalize(G[o[k]].p[S]-G[o[k]].p[0]);w[k]=(bi[k]<0||G[o[k]].kleb!=G[bi[0]].kleb||simd_dot(rr,r0)<.45f)?0.f:1/(bd[k]*bd[k]+4e-6f);s+=w[k];}for(int k=0;k<3;k++)w[k]/=s;return true;};
  const int NH=112000,NA=950,NB=8200;std::vector<Haar> H;H.reserve(NH);for(int k=0;k<NH;k++){Haar h;if(!pick(r,h.p,h.n,h.q,h.v))break;if(!naechste(h.q,h.g,h.w))continue;h.a=h.b=-1;h.cut=1;H.push_back(h);}
  auto gruppe=[&](int n,float zelle,float unruhe,int feld){std::unordered_map<int64_t,std::vector<int>> z;auto key=[&](f3 q,int a,int b,int c){return (((int64_t)floorf(q.x/zelle)+a+2048)<<24)|(((int64_t)floorf(q.y/zelle)+b+2048)<<12)|((int64_t)floorf(q.z/zelle)+c+2048);};for(int i=0;i<n&&i<(int)H.size();i++)z[key(H[i].q,0,0,0)].push_back(i);
    pfor(64,[&](size_t s){for(size_t i=H.size()*s/64;i<H.size()*(s+1)/64;i++){f3 q=H[i].q;float bd=9;int bi=-1;for(int a=-1;a<=1;a++)for(int b=-1;b<=1;b++)for(int c=-1;c<=1;c++){auto it=z.find(key(q,a,b,c));if(it==z.end())continue;for(int k:it->second){float d=simd_length(H[k].q-q)*(1+unruhe*h31((int)i,k,feld));if(H[k].g[0]!=H[i].g[0]&&G[H[k].g[0]].kleb!=G[H[i].g[0]].kleb)d+=.02f;if(d<bd){bd=d;bi=k;}}}(feld?H[i].b:H[i].a)=bi;}});};
  gruppe(NA,.014f,1.1f,0);gruppe(NB,.0055f,.7f,1);
  auto bahn=[&](size_t i,float cut,f3*o){const Haar&h=H[i];for(int j=0;j<=S;j++){float t=j*cut;int a=std::min((int)t,S-1);f3 s=V(0,0,0);for(int k=0;k<3;k++)if(h.w[k]>0){const Leit&g=G[h.g[k]];s+=(g.p[a]+(g.p[a+1]-g.p[a])*(t-a)-g.p[0])*h.w[k];}o[j]=h.p-h.n*.0008f+s;}};
  size_t v0=m.v.size(),i0=m.i.size();SCHOPF_V=v0;SCHOPF_I=i0;SCHOPF_N=H.size();SCHOPF_S=S;m.v.resize(v0+H.size()*(S+1)*3);m.i.resize(i0+H.size()*S*18);root.resize(m.v.size());
  pfor(120,[&](size_t s){for(size_t i=H.size()*s/120;i<H.size()*(s+1)/120;i++){const Haar&h=H[i];Rng q((uint32_t)i*2654435761u+9);bool wild=q.u()<.055f,lose=q.u()<.16f;float ea=h31(h.a,1,5),eb=h31(h.b,2,6);bool nass=G[h.g[0]].kleb>0;
      float cut=wild?q.r(.7f,1.06f):q.r(.62f,1.f)*(.66f+.34f*ea);cut=std::min(cut,1.f);f3 P[S+1],Q[S+1];bahn(i,cut,P);
      float ka=(wild?0.f:lose?.12f:nass?.60f+.35f*ea:.22f+.62f*ea),kb=(wild?.1f:lose?.3f:nass?.92f:.55f+.40f*eb);
      if(h.b>=0){bahn(h.b,cut,Q);for(int j=1;j<=S;j++){float T=j/(float)S;P[j]+=(Q[j]-P[j])*(kb*sstep(0,.45f,T));}}
      if(h.a>=0){bahn(h.a,cut,Q);for(int j=1;j<=S;j++){float T=j/(float)S;P[j]+=(Q[j]-P[j])*(ka*powf(T,.9f));}}
      // Unruhe: Büschel verschieben sich gegeneinander, jedes Haar kräuselt für sich
      f3 sA=V(h31(h.a,7,4)-.5f,h31(h.a,8,4)-.5f,h31(h.a,9,4)-.5f),sa=V(h31(h.b,7,1)-.5f,h31(h.b,8,1)-.5f,h31(h.b,9,1)-.5f),se=q.dir();float ph=q.u()*6.28f,ph2=h31(h.b,3,3)*6.28f,am=wild?q.r(.003f,.010f):nass?.0005f:.0013f;f3 w1=q.dir(),w2=V(h31(h.b,4,3)-.5f,h31(h.b,5,3)-.5f,h31(h.b,6,3)-.5f);float len=0;
      for(int j=1;j<=S;j++){float T=j/(float)S;P[j]+=sA*(T*(nass?.0020f:.0215f))+sa*(T*(nass?.0012f:.0062f))+se*(am*T*T)+w2*(.0030f*T*sinf(ph2+T*5.f))+w1*(.00055f*sqrtf(T)*sinf(ph+T*q.r(9.f,10.f)*1.7f));float sd=B.d(P[j]),mn=.00025f+.0004f*h31((int)i,j&1,2);if(sd<mn)P[j]+=B.g(P[j])*(mn-sd);float bo=boden(P[j].x,P[j].y);if(bo>-.9f&&P[j].z<bo+.0004f)P[j].z=bo+.0004f+.0008f*h31((int)i,4,2);}
      size_t o=v0+i*(S+1)*3,oi=i0+i*S*18;float sh=std::min(.998f,sat(.50f+.20f*q.n()+.30f*(ea-.5f)+.25f*(eb-.5f)))+(nass?1.f:0.f),rad=q.r(.000034f,.000047f);f3 u=V(0,0,0),pd=V(0,0,0);
      for(int j=0;j<=S;j++){f3 d=simd_normalize(P[std::min(j+1,S)]-P[std::max(j-1,0)]+V(1e-7f,0,0));if(!j)u=simd_normalize(simd_cross(d,V(.3f,.8f,.5f)));else u=drehe(pd,d,u);pd=d;f3 w=simd_normalize(simd_cross(d,u));u=simd_cross(w,d);if(j)len+=simd_length(P[j]-P[j-1]);float T=j/(float)S,rr=rad*(1-.55f*T*T);
        for(int e=0;e<3;e++){float a=2.0944f*e;f3 nn=u*cosf(a)+w*sinf(a);m.v[o+j*3+e]=mkv(P[j]+nn*rr,nn,f2{T,sh},M_HAIR,len);root[o+j*3+e]=h.v;}
        if(j<S)for(int e=0;e<3;e++){uint32_t a=o+j*3+e,b=o+j*3+(e+1)%3;uint32_t*x=&m.i[oi+j*18+e*6];x[0]=a;x[1]=b;x[2]=b+3;x[3]=a;x[4]=b+3;x[5]=a+3;}}}});
  fprintf(stderr,"Schopf: %zu Leitsträhnen, %zu Haare\n",G.size(),H.size());}
