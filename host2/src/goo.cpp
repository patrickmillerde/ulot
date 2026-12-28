// Mandy (dunkler Kristallstaub) und Charly (weißer Staub).
// Beide wandern als Millionen einzelner Körner von einer Hand über den Arm zur Brust. Wo sie sich treffen, reagieren sie
// zu einer dünnflüssigen Masse (fluid.cpp), die sich vom Brustbein aus über den Körper legt.
#include "common.h"
#include <queue>
#include <atomic>
#include <unordered_map>
f3 SRC_M=V(-.80f,1.06f,.0f),SRC_C=V(.80f,1.80f,.0f);
struct Node{f3 p,n;bool skin;int v;float D[3];int par[3];float own;};
struct Str{int a,b;float L,h,r,seed;};
struct Way{uint32_t o;int n;float end;};
struct Goo::Impl{std::vector<Node> N;std::vector<Str> S;std::vector<f3> tree;std::vector<Way> W[2];std::vector<f4> P[2],Q[2];std::vector<int> R[2];std::vector<f4> F;const Bed*B;std::vector<int> skinNodes;f3 src[2];std::vector<int> ord;std::vector<f3> inw;std::vector<float> born;};
static uint64_t key(f3 p,float c){int x=floorf(p.x/c)+4096,y=floorf(p.y/c)+4096,z=floorf(p.z/c)+4096;return ((uint64_t)x<<40)|((uint64_t)y<<20)|(uint64_t)z;}
// Songende: letzter Schlag bei 389, ab 400 nur noch gedämpfter Bass, ab 423 Stille
bool RISS=false; // nur im echten Schluss: der Bass bei 399,85 reißt alles auf einen Schlag ab. In den Rückgriffen (um) lösen sie sich weiter langsam
float schlagkraft(double t){double b=(t-DROP)/BEAT;if((b>160&&b<174)||(b>240&&b<248)||(b>264&&b<272))return .12f;/* Drums weg, Atempausen in der Brücke */return b<389.4?1.f:b<(RISS?399.85:399.5)?0.f:RISS&&b<401.2?1.f:b<422.6?.22f:0.f;}
static const double LETZTER=392;static bool schluss(double t){return t>DROP+380*BEAT;}
static float kv(const float(*K)[2],int n,float b){if(b<=K[0][0])return K[0][1];for(int i=1;i<n;i++)if(b<K[i][0]){float u=(b-K[i-1][0])/(K[i][0]-K[i-1][0]);u=u*u*(3-2*u);return mixf(K[i-1][1],K[i][1],u);}return K[n-1][1];}
float kickAt(double t){if(t<DROP)return 0;double p=fmod((t-DROP)/BEAT,4);float k=0;for(double q:{0.0,2.5})if(p>=q)k=std::max(k,(float)exp(-(p-q)*2.0));return k*schlagkraft(t);}
float massR(float t){float s=t-DROP;if(s<0)return -1;double b=s/BEAT;if(b>380){static const float K[][2]={{384,.95f},{391,.86f},{399.80f,.72f},{400.4f,.08f},{401.2f,-.03f}},L[][2]={{384,.95f},{391,.84f},{396,.60f},{403,.32f},{411,-.03f}};return kv(RISS?K:L,5,b);}
  // Übernahme in zwei Stufen: Der erste Drop holt nur Brust, Hals und Schultern (HALB), die ganze Nacht über kriechen sie kaum weiter. Erst der letzte Drop (Schlag 272) nimmt ihn ganz.
  auto lauf=[&](double q,double sq){float w=0;for(int n=0;n<64;n++){double bt=(n/2)*4+(n&1?2.5:0);if(bt>q)break;w+=1-expf(-(q-bt)*1.3f);}return .035f+.110f*(1-expf(-sq/.10f))+.034f*w+.030f*(float)sq;};
  const float HALB=.40f,knick=.26f;auto weich=[&](float r){return r<knick?r:knick+(HALB-knick)*(1-expf(-(r-knick)/(HALB-knick)));};
  if(b<272)return weich(lauf(b,s))+.05f*sat((b-32)/240.);
  const float r0=weich(lauf(272,272*BEAT))+.05f;return r0+.72f*(1-expf(-(float)(b-272)/7.f))*(.80f+.20f*sstep(0,20,(float)(b-272)))+.02f*sat((b-292)/88.);}
static float prog(float t){float d=DROP,b=(t-d)/BEAT;if(b>380){static const float K[][2]={{399.80f,1.25f},{400.5f,.77f},{403.6f,.72f},{406.5f,.48f},{416,.10f},{426,-.02f}},L[][2]={{398,1.25f},{403,1.02f},{410,.70f},{416,.34f},{423,.03f},{426,-.02f}};return kv(RISS?K:L,6,b);}if(t>=d)return .985f+.05f*(t-d);static const float K[][2]={{-160,.0f},{-64,.30f},{-48,.37f},{-40,.43f},{-32,.50f},{-26,.71f},{-16,.81f},{-5,.925f},{0,.985f}};for(int i=1;i<9;i++)if(b<K[i][0]){float u=sat((b-K[i-1][0])/(K[i][0]-K[i-1][0]));return mixf(K[i-1][1],K[i][1],u);}return .985f;}

float Top::at(float x,float y)const{float u=std::clamp((x-lo.x)/dx,0.f,nx-1.01f),v=std::clamp((y-lo.y)/dx,0.f,ny-1.01f);int a=u,b=v;u-=a;v-=b;auto h=[&](int i,int j){return B[(size_t)j*nx+i];};return mixf(mixf(h(a,b),h(a+1,b),u),mixf(h(a,b+1),h(a+1,b+1),u),v);}
void Top::build(const Bed&bed){lo=simd_make_float2(-.95f,.80f);nx=1.90f/dx;ny=1.20f/dx;B.assign((size_t)nx*ny,-.45f);
  auto ras=[&](const std::vector<f3>&p,const std::vector<uint32_t>&ix){pfor(40,[&](size_t s){int Y0=ny*s/40,Y1=ny*(s+1)/40;for(size_t t=0;t<ix.size();t+=3){f3 a=p[ix[t]],b=p[ix[t+1]],c=p[ix[t+2]];float ly=(std::min({a.y,b.y,c.y})-lo.y)/dx,hy=(std::max({a.y,b.y,c.y})-lo.y)/dx;if(hy<Y0||ly>=Y1)continue;float lx=(std::min({a.x,b.x,c.x})-lo.x)/dx,hx=(std::max({a.x,b.x,c.x})-lo.x)/dx;if(hx<0||lx>=nx)continue;float de=(b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x);if(fabsf(de)<1e-12f)continue;
        for(int y=std::max(Y0,(int)ceilf(ly));y<=std::min(Y1-1,(int)hy);y++)for(int x=std::max(0,(int)ceilf(lx));x<=std::min(nx-1,(int)hx);x++){float px=lo.x+x*dx-a.x,py=lo.y+y*dx-a.y;float u=(px*(c.y-a.y)-py*(c.x-a.x))/de,v=(py*(b.x-a.x)-px*(b.y-a.y))/de;if(u<-1e-4f||v<-1e-4f||u+v>1.0001f)continue;float z=a.z+(b.z-a.z)*u+(c.z-a.z)*v;float&o=B[(size_t)y*nx+x];if(z>o)o=z;}}});};
  ras(bed.sheet.x,bed.sheet.i);ras(bed.pillow.x,bed.pillow.i);ras(bed.blanket.x,bed.blanket.i);auto B0=B;ras(bed.body.p,bed.body.i);haut.resize(B.size());for(size_t k=0;k<B.size();k++)haut[k]=B[k]>B0[k]+.0002f;}

void Goo::feed(const std::vector<f3>&p){auto&F=o->F;for(size_t k=0;k+1<p.size();k++)for(int j=0;j<8;j++)F.push_back(simd_make_float4(p[k]+(p[k+1]-p[k])*(j/8.f),0));}
void Goo::build(const Bed&B){o=new Impl;auto&I=*o;I.B=&B;top.build(B);auto&N=I.N;const Body&K=B.body;const float SP=.0060f;Rng r(99);
  auto add=[&](f3 p,f3 n,bool s,int v){Node k{};k.v=v;k.p=p;k.n=n;k.skin=s;for(int c=0;c<3;c++){k.D[c]=1e9;k.par[c]=-1;}N.push_back(k);};
  std::vector<float> BL(240*260,-9.f);for(auto&q:B.blanket.x){int x=(q.x+1.2f)/.01f,y=(q.y+.4f)/.01f;for(int b=0;b<2;b++)for(int a=0;a<2;a++)if(x+a>=0&&y+b>=0&&x+a<240&&y+b<260){float&m=BL[(y+b)*240+x+a];m=std::max(m,q.z);}}
  auto bl=[&](f3 p){int x=(p.x+1.2f)/.01f,y=(p.y+.4f)/.01f;return x<0||y<0||x>=240||y>=260?-9.f:BL[y*240+x];};
  std::unordered_map<uint64_t,char> seen;for(size_t i=0;i<K.p.size();i++){f3 p=K.p[i];if(p.y<.80f||K.n[i].z<-.70f||bl(p)>p.z-.002f)continue;if(seen.emplace(key(p,SP),1).second)add(p,K.n[i],true,(int)i);}
  auto cloth=[&](const Cloth&c,float ymin){std::vector<f3> n;normals(c.x,c.i,n);std::unordered_map<uint64_t,char> sn;for(size_t i=0;i<c.x.size();i++){f3 p=c.x[i];if(p.y<ymin||p.y>2.0f||fabsf(p.x)>BEDX-.01f||n[i].z<.15f||p.z<-.06f||bl(p)>p.z)continue;if(K.d(p+V(0,0,.004f))<.003f)continue;if(sn.emplace(key(p,SP*1.25f),1).second)add(p,n[i],false,-1);}};
  cloth(B.sheet,.78f);cloth(B.pillow,.8f);
  const float cell=.017f;std::unordered_map<uint64_t,std::vector<int>> hg;for(size_t i=0;i<N.size();i++)hg[key(N[i].p,cell)].push_back(i);
  struct Ed{int j;float c[3];};std::vector<std::vector<Ed>> E(N.size());
  pfor(64,[&](size_t w){for(size_t i=N.size()*w/64;i<N.size()*(w+1)/64;i++){f3 p=N[i].p;for(int a=-1;a<=1;a++)for(int b=-1;b<=1;b++)for(int d=-1;d<=1;d++){auto it=hg.find(key(p+V(a,b,d)*cell,cell));if(it==hg.end())continue;for(int j:it->second){if(j==(int)i)continue;float L=simd_length(N[j].p-p);if(L>(N[i].skin!=N[j].skin?.017f:.0125f))continue;if(N[i].skin&&N[j].skin&&simd_dot(N[i].n,N[j].n)<-.2f)continue;
        f3 m=(p+N[j].p)*.5f;Ed e;e.j=j;bool sk=N[i].skin&&N[j].skin,half=N[i].skin||N[j].skin;float face=simd_length((m-K.joint[J_HEAD]-V(0,.05f,0))*V(1,.85f,1))<.135f;float far=sstep(.05f,.16f,K.d(m));
        for(int c=0;c<2;c++){float q=c*31.f+3;float ridge=fabsf(2*vnoise(m*24.f+q)-1),lg=vnoise(m*8.f+q*2);float k=.35f+2.2f*ridge*ridge+1.1f*lg*lg+.3f*h31(std::min((int)i,j),std::max((int)i,j),c);if(!sk)k*=half?2.0f:4.5f*(1+3*far);if(face)k*=12;e.c[c]=L*k;}
        {float ridge=fabsf(2*vnoise(m*15.f+77.f)-1);float k=.45f+1.3f*ridge*ridge+.5f*vnoise(m*40.f);if(!sk)k*=half?1.6f:2.6f;if(face)k*=4.2f;e.c[2]=L*k;}
        E[i].push_back(e);}}}});
  auto near=[&](f3 q,bool skin){int b=0;float bd=1e9;for(size_t i=0;i<N.size();i++){if(skin&&!N[i].skin)continue;float d=simd_length((N[i].p-q)*V(1,1,.4f));if(d<bd){bd=d;b=i;}}return b;};
  C=(K.joint[J_SP1]*.55f+K.joint[J_SP2]*.45f)+V(.0f,0,.10f);int cc=near(C,true);C=N[cc].p;int src[3]={near(SRC_M,false),near(SRC_C,false),cc};I.src[0]=N[src[0]].p;I.src[1]=N[src[1]].p;
  std::vector<f3> T[3];for(int c=0;c<3;c++){using Q=std::pair<float,int>;std::priority_queue<Q,std::vector<Q>,std::greater<Q>> pq;std::vector<char> dn(N.size(),0);std::vector<int> ord;N[src[c]].D[c]=0;pq.push({0,src[c]});while(pq.size()){auto [d,i]=pq.top();pq.pop();if(dn[i])continue;dn[i]=1;ord.push_back(i);for(auto&e:E[i])if(d+e.c[c]<N[e.j].D[c]){N[e.j].D[c]=d+e.c[c];N[e.j].par[c]=i;pq.push({d+e.c[c],e.j});}}
    std::vector<uint32_t> cnt(N.size(),1);for(size_t k=ord.size();k-->0;){int p=N[ord[k]].par[c];if(p>=0)cnt[p]+=cnt[ord[k]];}std::vector<int> hv(N.size(),-1);for(int i:ord){int p=N[i].par[c];if(p>=0&&(hv[p]<0||cnt[hv[p]]<cnt[i]))hv[p]=i;}
    T[c].resize(N.size());for(size_t i=0;i<N.size();i++)T[c][i]=N[i].p;for(int it=0;it<12;it++){auto O=T[c];for(size_t i=0;i<N.size();i++){int p=N[i].par[c],h=hv[i];if(p<0||h<0)continue;T[c][i]=O[i]*.4f+(O[p]+O[h])*.3f;}}
    if(c==2)for(int it=0;it<3;it++){std::vector<float> q(N.size());for(size_t i=0;i<N.size();i++){float s=N[i].D[c]*2,ww=2;for(auto&e:E[i])if(N[e.j].D[c]<1e8){s+=N[e.j].D[c];ww++;}q[i]=s/ww;}for(size_t i=0;i<N.size();i++)if(N[i].D[c]<1e8)N[i].D[c]=q[i];}
    else{float d0=N[cc].D[c];for(auto&n:N)if(n.D[c]<1e8)n.D[c]/=d0;}}
  I.tree=T[2];
  for(auto&n:N){float ar=std::clamp((n.D[1]-n.D[0])*2.2f,-1.f,1.f);float st=(fbm(n.p*V(9,15,9)+5.f,3)-.44f)*3.4f;n.own=ar+st*sstep(1.05f,.15f,fabsf(ar));}
  for(size_t i=0;i<N.size();i++)if(N[i].skin)I.skinNodes.push_back(i);
  // Wege: jedes Korn folgt einem davon
  const float ST=1/160.f;for(int c=0;c<2;c++){int made=0;for(int g=0;g<400000&&made<7000;g++){int b=r.next()%N.size();auto&n=N[b];if(n.D[c]>(n.skin?1.30f:.80f)||n.D[c]<.03f)continue;if(!n.skin&&r.u()<.55f)continue;std::vector<int> ch;for(int a=b;a>=0;a=N[a].par[c])ch.push_back(a);std::reverse(ch.begin(),ch.end());Way w;w.o=I.P[c].size();w.end=n.D[c];w.n=(int)(n.D[c]/ST)+1;size_t k=0;std::vector<f3> pp,nn;std::vector<float> dd;std::vector<bool> sk;std::vector<int> vv;
      for(int s=0;s<w.n;s++){float d=s*ST;while(k+2<ch.size()&&N[ch[k+1]].D[c]<d)k++;const Node&A=N[ch[k]],&Bq=N[ch[std::min(k+1,ch.size()-1)]];float f=sat((d-A.D[c])/std::max(Bq.D[c]-A.D[c],1e-5f));pp.push_back(T[c][ch[k]]*(1-f)+T[c][ch[std::min(k+1,ch.size()-1)]]*f);nn.push_back(simd_normalize(A.n*(1-f)+Bq.n*f+V(0,0,1e-5f)));dd.push_back(mixf(A.D[2],Bq.D[2],f));sk.push_back(A.skin);vv.push_back(A.v);}
      for(int it=0;it<8;it++){auto O=pp;for(int s=1;s+1<w.n;s++)pp[s]=O[s]*.5f+(O[s-1]+O[s+1])*.25f;}
      for(int s=0;s<w.n;s++){I.P[c].push_back(simd_make_float4(pp[s],dd[s]));I.Q[c].push_back(simd_make_float4(nn[s],sk[s]?1:0));I.R[c].push_back(vv[s]);}I.W[c].push_back(w);made++;}}
  // Flüssige Fäden, die der Front der Masse vorausspringen
  for(int g=0,made=0;g<300000&&made<240;g++){int b=r.next()%N.size();auto&n=N[b];if(n.D[2]>.62f||n.D[2]<.03f||(!n.skin&&r.u()<.8f)||n.p.y>K.joint[J_NECK].y-.01f)continue;float L=r.r(.025f,.06f);int a=b,k=0;while(a>=0&&N[b].D[2]-N[a].D[2]<L&&k++<300)a=N[a].par[2];if(a<0)continue;float ds=simd_length(N[a].p-n.p);if(ds<.018f||ds>.055f)continue;I.S.push_back({a,b,n.D[2]-N[a].D[2],ds*r.r(.06f,.26f),r.r(.0011f,.0030f)*(r.u()<.12f?1.6f:1),r.r(0,100)});made++;}
  // Karten für die Flüssigkeit: Ankunft der Masse, Anteil Mandy/Charly
  size_t M=(size_t)top.nx*top.ny;std::vector<float> w(M,0),a(M,0),b(M,0);for(auto&n:N){if(n.D[2]>1e8)continue;int R=.011f/top.dx,cx=(n.p.x-top.lo.x)/top.dx,cy=(n.p.y-top.lo.y)/top.dx;for(int y=std::max(0,cy-R);y<=std::min(top.ny-1,cy+R);y++)for(int x=std::max(0,cx-R);x<=std::min(top.nx-1,cx+R);x++){size_t k=(size_t)y*top.nx+x;float dx=(x-cx)*top.dx,dy=(y-cy)*top.dx,dz=n.p.z-top.B[k];float g=expf(-(dx*dx+dy*dy)/(.0042f*.0042f)-dz*dz/(.010f*.010f));if(g<1e-4f)continue;w[k]+=g;a[k]+=g*n.D[2];b[k]+=g*n.own;}}
  dc.assign(M,1e9f);own.assign(M,0);for(size_t k=0;k<M;k++)if(w[k]>1e-3f){dc[k]=a[k]/w[k];f3 q=V((k%top.nx)*top.dx,(k/top.nx)*top.dx,0);float z=(vnoise(q*28.f)-.5f)*.55f+(vnoise(q*75.f+9.f)-.5f)*.30f;own[k]=sstep(-.02f,.02f,b[k]/w[k]+z*.55f);}
  // Falten ohne Knoten (Achsel, Flanke): Wert der Umgebung übernehmen
  for(int it=0;it<40;it++){auto d0=dc,o0=own;pfor(top.ny,[&](size_t y){if(y<1||(int)y>=top.ny-1)return;for(int x=1;x<top.nx-1;x++){size_t k=y*top.nx+x;for(size_t q:{k-1,k+1,k-(size_t)top.nx,k+(size_t)top.nx})if(d0[q]<1e8f&&dc[k]>d0[q]+top.dx*(y*top.dx+top.lo.y>K.joint[J_NECK].y-.02f?9.f:2.4f)){dc[k]=d0[q]+top.dx*(y*top.dx+top.lo.y>K.joint[J_NECK].y-.02f?9.f:2.4f);own[k]=o0[q];}}});}
  // Heimatplätze der Masse, nach Ankunft sortiert; dazu Richtung zum Herzen und Umkehrtabelle Radius -> Zeit
  for(size_t i=0;i<N.size();i++){auto&n=N[i];if(n.D[2]>(n.skin?1.25f:.70f)||n.p.y<.86f)continue;I.ord.push_back(i);}std::sort(I.ord.begin(),I.ord.end(),[&](int a,int b){return N[a].D[2]<N[b].D[2];});
  I.inw.resize(N.size());pfor(64,[&](size_t w){for(size_t i=N.size()*w/64;i<N.size()*(w+1)/64;i++){int a=i;for(int k=0;k<9&&N[a].par[2]>=0;k++)a=N[a].par[2];I.inw[i]=N[a].p-N[i].p;}});
  I.born.resize(1300);{int k=0;for(int i=0;i<1300;i++){while(massR(DROP+k*.004f)<i*.001f&&k<32900)k++;I.born[i]=k*.004f;}}
  {int a=near(K.joint[J_WRL]+V(0,0,.04f),true),b=near(K.joint[J_LAL]+V(0,0,.05f),true),c=near(K.joint[J_WRR]+V(0,0,.04f),true),d=near(K.joint[J_LAR]+V(0,0,.05f),true);fprintf(stderr,"Weg: Charly Handgelenk %.2f Ellbogen %.2f, Mandy %.2f %.2f\n",N[a].D[1],N[b].D[1],N[c].D[0],N[d].D[0]);}
  fprintf(stderr,"Wege: %zu Punkte, %zu/%zu Wege, %zu Fäden\n",N.size(),I.W[0].size(),I.W[1].size(),I.S.size());}

static inline uint32_t hs(uint32_t x){x^=x>>16;x*=0x7feb352dU;x^=x>>15;x*=0x846ca68bU;x^=x>>16;return x;}
struct Gr{f3 p;float s;uint32_t id;};
bool maskeAn();
size_t Goo::grains(const Audio&A,float t,const Motion&mo,f3 lo,f3 hi,float dens,float size,Vtx*v,uint32_t*ix,uint32_t base,size_t maxG)const{const bool MK=maskeAn();auto&I=*o;const Body&K=I.B->body;if(loesung()==1)return 0;float drop=t-DROP,Rf=massR(t),R0=prog(t);float sub=A.subAt(t),kk=kickAt(t),st=.35f+.65f*sub;const float ST=1/160.f;
  size_t NP[2]={(size_t)(430000*dens),(size_t)(560000*dens)};size_t tot=0;
  for(int c=0;c<2;c++){const int CH=200;std::vector<std::vector<Gr>> out(CH);auto&W=I.W[c];auto&P=I.P[c];auto&Q=I.Q[c];
    pfor(CH,[&](size_t ch){auto&O=out[ch];O.reserve(NP[c]/CH);for(size_t i=NP[c]*ch/CH;i<NP[c]*(ch+1)/CH;i++){if(loesung()==4&&(hs(i*7u+c)&7u)>(t<DROP?3u:1u))continue;Rng r(hs(i*2u+c)+17);float ty=r.u(),u1=r.u(),u2=r.u(),u3=r.u(),g1=r.n(),g2=r.n(),wa=r.r(0,100);f3 p,n;float hgt=0,sc=1;bool skin=false;float dcv=1e9;int vi=-1;
        if(ty<(drop<2.2f?.10f:.045f)&&drop>0){ // Staubwolke im Moment des Treffens
          float s=drop-u3*.10f;if(s<0)continue;f3 q0=C+V(g1*.028f+.010f*(c?1:-1),g2*.075f,.004f);float up=(.25f+2.5f*u1*u1)*(.6f+.4f*u2);f3 v0=V((c?1.f:-1.f)*r.r(-.15f,.85f)*(.4f+u1),r.n()*.42f,up);float k=5.5f;float e=(1-expf(-k*s))/k;p=q0+v0*e;p.z-=.16f*std::max(0.f,s-.22f)*(.5f+u2);f3 sw=V(vnoise(p*16.f+V(0,0,t))-.5f,vnoise(p*16.f+V(9,0,t))-.5f,vnoise(p*16.f+V(0,9,t))-.5f);p+=sw*(.16f*sat(s*2.5f));float B=top.at(p.x,p.y);if(p.z<B+.0005f)continue;sc=.55f;n=V(0,0,1);
        }else if(ty<.13f&&c==1&&I.F.size()){ // Spur vom Spiegel über die Tischkante
          float fr=.34f+.66f*sstep(37.5f,42.f,t);float x=fr*1.02f-u1*u1*1.02f+.01f*(vnoise(V(wa,t*.7f,0))-.5f);if(x<0||x>.985f)continue;size_t k=x*(I.F.size()-1);p=I.F[k].xyz;if(x<.24f||(p.x>.885f&&u3>.10f))continue;float in=vnoise(V(x*13.f,2.f,3.f))*.55f+vnoise(V(p.x*60.f+g2*.9f,p.y*60.f+g1*.9f,7.f))*.45f;if(u2>sstep(.46f,.62f,in)*.55f+.05f)continue;float w=.007f+.013f*vnoise(V(x*9,1.f,3));p+=V(g1*w*.9f,g2*w,0);if(p.x>.90f&&p.x<1.0f)continue;p.z+=-.004f+u3*.0010f;sc=.9f;n=V(0,0,1); // lose Krümel mit Lücken: als dichter Strang las es sich von oben wie ein dritter Arm
        }else if(ty<.40f){ // liegen gebliebener Staub
          const Node&k=I.N[hs(i*7u+c*13+5)%I.N.size()];float a=R0-k.D[c]-.02f-.05f*u1;if(a<0&&schluss(t)&&k.skin&&u2<.10f+.25f*sstep(.55f,.75f,vnoise(k.p*70.f)))a=.02f;if(a<0||(!k.skin&&k.D[c]>.85f))continue;float cl=vnoise(k.p*46.f+c*9.f)*.65f+vnoise(k.p*130.f)*.35f;if(cl<.36f+.28f*u2*sat(a*4))continue;f3 e1=simd_normalize(simd_cross(k.n,V(.3f,.8f,.2f))),e2=simd_cross(k.n,e1);p=k.p+(e1*g1+e2*g2)*.0042f;n=k.n;skin=k.skin;vi=k.v;dcv=k.D[2];hgt=.0003f*u3;hgt+=.012f*powf(u3,7)*kk;sc=.8f;
        }else{ // wandernde Ströme
          const Way&w=W[hs(i*5u+c*3+1)%W.size()];float lag=u1<.55f?-logf(u2+1e-5f)*.045f:-logf(u2+1e-5f)*.24f;float s=R0-lag+.030f*(vnoise(V(wa,t*.45f,1))-.5f)+.018f*(drop<0?0:kk)*(u3-.2f);
          if(s<0.004f){float q=.040f*sqrtf(-logf(wa*.01f+1e-4f))*.75f;float an=u1*6.2831853f*7;p=I.src[c]+V(cosf(an)*q*1.2f,sinf(an)*q,0);p.x+=.010f*(vnoise(p*40.f)-.5f);p.z=top.at(p.x,p.y)+(.011f*expf(-q*q/(.028f*.028f))+.0008f)*u3+.0003f;n=V(0,0,1);dcv=1e9;goto ready;}
          float a;{bool end=s>=w.end;if(end)s=w.end;int k=std::min((int)(s/ST),w.n-1);float f=std::min(s/ST-k,1.f);int k1=std::min(k+1,w.n-1);f4 a0=P[w.o+k],a1=P[w.o+k1],b0=Q[w.o+k],b1=Q[w.o+k1];p=a0.xyz+(a1.xyz-a0.xyz)*f;dcv=a0.w;n=b0.xyz;skin=b0.w>.5f;vi=I.R[c][w.o+k];(void)b1;a=R0-s;}
          {f3 e1=simd_normalize(simd_cross(n,V(.3f,.8f,.2f))),e2=simd_cross(n,e1);float wd=.0062f*(1+1.2f*expf(-a/.03f));p+=(e1*g1+e2*g2)*wd;float am=.030f;f3 sw=V(vnoise(p*17.f+V(0,c*9.f,t*.55f))-.5f,vnoise(p*17.f+V(7.7f,c*9.f,t*.55f))-.5f,0)*am+V(vnoise(p*52.f+V(0,c*9.f,t*.9f))-.5f,vnoise(p*52.f+V(3.1f,c*9.f,t*.9f))-.5f,0)*(.35f*am);p+=sw-n*simd_dot(sw,n);}
          {float rp=1-fabsf(2*vnoise(p*V(52,52,52)+V(0,0,t*.5f))-1);float H=.0005f+.0016f*expf(-(a-.030f)*(a-.030f)/.0016f)+.0009f*rp*rp*expf(-a/.35f);hgt=H*powf(u3,.55f);float hop=wa*7.3f+t*(3.f+3*u1);hop-=floorf(hop);hgt+=4*hop*(1-hop)*(.0016f*st+.016f*kk)*powf(u2,5);if(u1>.975f)hgt+=.055f*u2*u2*expf(-a/.12f)*(.5f+.5f*st);}
        }
        if(drop>0&&dcv<Rf-.010f*u2)continue;
        if(ty>=.13f||(ty>=.045f&&c==0)){if(skin){float d=K.d(p);if(fabsf(d)<.028f){f3 g=K.g(p);p+=g*(hgt+.0002f-d);n=g;}else p+=n*hgt;}else{float z=top.at(p.x,p.y);if(fabsf(z-p.z)<.03f)p.z=z;p.z+=hgt+.0002f;}}
        ready:
        if(MK&&p.y>1.505f&&p.y<1.86f&&fabsf(p.x-.09f)<.17f&&p.z>.01f&&p.z<.30f)continue; // Strick und Lippen bleiben frei
        if(p.x<lo.x||p.y<lo.y||p.x>hi.x||p.y>hi.y)continue;float s0=c?r.r(.00022f,.00042f):r.r(.00026f,.00055f);float big=r.u();if(c==0&&big<.030f)s0*=r.r(1.8f,3.6f);if(c==1&&big<.018f)s0*=r.r(1.6f,2.8f);O.push_back({mo.def(p,skin?vi:-1),s0*sc*size,(uint32_t)i});}});
    std::vector<size_t> of(CH+1,0);for(int k=0;k<CH;k++)of[k+1]=of[k]+out[k].size();size_t n=std::min(of[CH],maxG-tot);
    pfor(CH,[&](size_t ch){size_t g=of[ch];for(auto&q:out[ch]){if(g>=n)break;Rng r(hs(q.id*3u+c*7)+5);f3 a=r.dir(),b=simd_normalize(simd_cross(a,r.dir())),d=simd_cross(a,b);float el=c?r.r(.8f,1.25f):r.r(1.f,2.1f);f3 e[4]={V(1,1,1),V(-1,-1,1),V(-1,1,-1),V(1,-1,-1)};float sh=r.u(),s2=r.u();size_t k=tot+g;for(int j=0;j<4;j++){f3 w=a*(e[j].x*el)+b*e[j].y+d*e[j].z;v[k*4+j]=mkv(q.p+w*q.s,simd_normalize(w),simd_make_float2(sh,s2),c?M_PC:M_PM,q.s);}static const uint8_t T[12]={0,1,2,0,2,3,0,3,1,1,3,2};for(int j=0;j<12;j++)ix[k*12+j]=base+(uint32_t)(k*4)+T[j];g++;}});tot+=n;}
  return tot;}

// Die Masse: zwei ruhige Flächen statt Gewimmel. Unter Charlys weißem Arm liegt Schwarz, unter Mandys schwarzem Arm Weiß, dazwischen eine geschwungene Grenze.
// Der Ton zeigt sich nur noch als EINE Welle je Kick, die von den verschränkten Händen aus über den Körper läuft.
static int kickNo(double t,double&t0){double b=std::min((t-DROP)/BEAT,LETZTER-2.6);if(b<0){t0=DROP;return -1;}int bar=(int)(b/4);double r=b-bar*4;int n=bar*2+(r>=2.5);t0=DROP+(bar*4+(r>=2.5?2.5:0))*BEAT;return n;}
extern const Daemon*HAENDE;bool maskeAn();f3 GOOC;
float grenze(float x,float y,f3 p,double b){return .034f*sinf(y*17.f+.35f*sinf(b*.3927f))*sstep(.30f,.05f,fabsf(y))+.016f*(vnoise(V(p.x*31,p.y*31,4))-.5f)+.006f*(vnoise(V(p.x*110,p.y*110,4))-.5f)-x;}
size_t Goo::masse(const Audio&A,float t,const Motion&mo,f3 lo,f3 hi,float dens,float size,Vtx*v,uint32_t*ix,uint32_t base,size_t maxG)const{auto&I=*o;GOOC=C;const int LS=loesung();if(t<DROP||LS==1)return 0;if(!LS)HAENDE->stelle(t);const float Rf=massR(t);double t0d,tpd;const int n=kickNo(t,t0d);kickNo(t0d-.01,tpd);const float ta=t-(float)t0d,tb=t-(float)tpd;const float sub=A.subAt(t);const bool ende=schluss(t);const float bs=(t-DROP)/BEAT,AB=ende?.10f:0.f;const bool mk=maskeAn();
  size_t lim=std::lower_bound(I.ord.begin(),I.ord.end(),Rf+AB,[&](int a,float x){return I.N[a].D[2]<x;})-I.ord.begin();const float acc=(n%4==0?1.2f:.9f)*schlagkraft(t0d);const float per=27.f*dens;size_t NP=std::min((size_t)(I.ord.size()*per),(size_t)(lim*per)+1);const int CH=240;std::vector<std::vector<Gr>> out(CH);
  pfor(CH,[&](size_t ch){auto&O=out[ch];for(size_t i=NP*ch/CH;i<NP*(ch+1)/CH;i++){size_t k=(size_t)(i/per);if(k>=lim)break;int id=I.ord[k];const Node&nd=I.N[id];if(mk&&nd.p.y>1.515f&&fabsf(nd.p.x-.09f)<.17f)continue;Rng r(hs((uint32_t)i*2u+77)+3);float u1=r.u(),u2=r.u(),u3=r.u(),g1=r.n(),g2=r.n();float ar=nd.D[2]+.016f*u3,ab=0;if(ar>Rf){ab=(ar-Rf)/std::max(AB,1e-6f);if(AB<=0||ab>=1||r.u()<powf(ab,.45f))continue;}if(!nd.skin&&u1>.62f*sstep(.70f,.05f,nd.D[2]))continue;float age=t-DROP-I.born[std::min(1299,(int)(ar*1000))];
      f3 e1=simd_normalize(simd_cross(nd.n,V(.3f,.8f,.2f))),e2=simd_cross(nd.n,e1),p=nd.p+(e1*g1+e2*g2)*.0036f;f2 q=p.xy-C.xy;const float rr=simd_length(q);
      // Grenze zwischen beiden: eine S-Kurve durch die Mitte, wie zwei, die sich umeinander legen. Sie wiegt sich langsam
      float gz=.034f*sinf(q.y*17.f+.35f*sinf(bs*.3927f))*sstep(.30f,.05f,fabsf(q.y))+.016f*(vnoise(V(p.x*31,p.y*31,4))-.5f)+.006f*(vnoise(V(p.x*110,p.y*110,4))-.5f);int c=q.x<gz?1:0;float naht=fabsf(q.x-gz);const bool KK=LS==4;/* Kreide und Kohle: in der Mitte breit ineinander verrieben */if(KK){const float m=(gz-q.x)/.055f+1.6f*(vnoise(p*V(16,60,30))-.5f);c=r.u()<sstep(-1.f,1.f,m)?1:0;}else if(u2<.010f+.10f*expf(-naht/.004f))c^=1;
      // fleckig wie aufgetragen: an dünnen Stellen scheint die Haut durch
      float dick=vnoise(p*V(38,38,38))*.6f+vnoise(p*V(105,105,105))*.4f;if(KK){ // gewischt, nicht aufgetragen: lange weiche Züge quer über den Körper, dazwischen blanke Haut. Die Menge wächst mit dem Lied
        const float zug=vnoise(V(p.x*9+p.y*5,p.y*26-p.x*11,p.z*14+c*7.f))*.55f+vnoise(V(p.x*34+p.y*20,p.y*120-p.x*50,p.z*60+c*3.f))*.25f+vnoise(p*V(230,230,230))*.20f;const float voll=bs>384?.50f:mixf(.40f,.62f,sat(bs/330.f));
        const float da=sstep(1.f-voll-.16f,1.f-voll+.20f,zug)*sstep(.62f,.18f,rr)*(nd.skin?1.f:.25f);if(r.u()>da*.80f+.012f)continue;}
      else if(r.u()>sstep(.20f,.46f,dick)*.86f+.14f)continue;
      // Rund um eine Hand liegt immer die Gegenfarbe, unter ihr nichts: so bleibt ihr Umriss lesbar
      float frei=1;if(nd.skin&&!LS){int hc=0;float hd=HAENDE->hand(p,hc);if(hd<.0015f)continue;if(hd<.024f+.010f*(u1-.5f)){c=1-hc;frei=sstep(.004f,.030f,hd);}}
      if(ende&&!RISS){float zer=sstep(391.2f+1.2f*u3,394.2f+1.6f*u3,bs);if(zer>0){float in=vnoise(V(p.x*24,p.y*24,c*31.f))*.65f+vnoise(V(p.x*71,p.y*71,c*31.f+5))*.35f;if(r.u()<zer*sstep(.60f,.42f,in))continue;}}
      float z=(.0005f+.0016f*dick*dick)*powf(u3,.8f)+.0002f;
      auto welle=[&](float s,float k){if(s<0||s>1.3f)return 0.f;float d=(rr-.05f-.62f*s)/.020f;return k*.0125f*expf(-d*d)*expf(-s*1.9f)*sstep(0,.05f,s);};float w0=(welle(ta,acc)+.8f*welle(tb,acc))*frei;z+=w0*(.35f+.65f*u3)*(KK?.10f:1.f);if(KK)z*=.55f;
      if(KK){if(u2>.988f&&nd.skin){ // der Schleier: löst sich im Schlag, steht im Licht, sinkt nicht
          const float al=fmodf(t*.55f+u1*7.f+vnoise(p*6.f)*2.f,2.6f);z+=.30f*(1-expf(-al*.9f))*(.35f+.65f*u3);const f3 w=V(vnoise(V(p.x*5,p.y*5,t*.35f+u1*3))-.5f,vnoise(V(p.y*5,p.x*5,t*.35f+9+u1*3))-.5f,0);p+=w*(.24f*al);if(r.u()<sstep(1.6f,2.6f,al))continue;}}
      else if(u2>.982f){float v0=(.25f+.55f*u1)*acc*expf(-rr*2.2f),s=ta-rr*.9f,T=2*v0/9.81f;if(s>0&&s<T)z+=(v0*s-4.905f*s*s)*frei;}z+=.0011f*sub*u3*u3*frei;
      bool steep=nd.skin&&nd.n.z<.42f;if(!nd.skin){p.z=top.at(p.x,p.y);if(p.z<nd.p.z-.10f||p.z<-.08f)continue;}
      if(age<.22f&&!ende){float s=sat(age/.20f);f3 f=I.inw[id]*(1-s)*(.25f+.45f*u1);p.x+=f.x;p.y+=f.y;if(!steep)p.z=std::max(p.z,top.at(p.x,p.y));z+=.016f*4*s*(1-s)*u2;}
      if(ab>0){f3 f=I.inw[id]*(-2.6f*ab*(.3f+u1));p.x+=f.x;p.y+=f.y;if(!steep)p.z=std::max(p.z,top.at(p.x,p.y));z+=.020f*ab*ab*u2*u2;}
      if(p.x<lo.x||p.y<lo.y||p.x>hi.x||p.y>hi.y)continue;f3 w=nd.skin?mo.def(p):mo.cloth(p);w+=nd.n*(z+(nd.skin?.0003f:0.f));
      float s0=c?r.r(.00024f,.00042f):r.r(.00026f,.00048f);if(KK)s0*=.72f;else if(r.u()<.012f)s0*=r.r(1.5f,2.4f);O.push_back({w,s0*size,(uint32_t)i*2u+(uint32_t)c});}});
  std::vector<size_t> of(CH+1,0);for(int k=0;k<CH;k++)of[k+1]=of[k]+out[k].size();size_t tot=std::min(of[CH],maxG);
  pfor(CH,[&](size_t ch){size_t g=of[ch];for(auto&q:out[ch]){if(g>=tot)break;int c=q.id&1;Rng r(hs(q.id*3u+11)+5);f3 a=r.dir(),b=simd_normalize(simd_cross(a,r.dir())),d=simd_cross(a,b);float el=c?r.r(.8f,1.25f):r.r(1.f,2.f);static const f3 e[4]={V(1,1,1),V(-1,-1,1),V(-1,1,-1),V(1,-1,-1)};float sh=r.u(),s2=r.u();for(int j=0;j<4;j++){f3 w=a*(e[j].x*el)+b*e[j].y+d*e[j].z;v[g*4+j]=mkv(q.p+w*q.s,simd_normalize(w),simd_make_float2(sh,s2),c?M_PC:M_PM,q.s);}static const uint8_t T[12]={0,1,2,0,2,3,0,3,1,1,3,2};for(int j=0;j<12;j++)ix[g*12+j]=base+(uint32_t)(g*4)+T[j];g++;}});return tot;}
// Staubschicht auf der Haut darunter: trocken, dunkel, ohne Glanz
void Goo::staub(float t,std::vector<f4>&tex)const{size_t M=(size_t)top.nx*top.ny;tex.resize(M);float Rf=massR(t);pfor(top.ny,[&](size_t y){for(int x=0;x<top.nx;x++){size_t k=y*top.nx+x;tex[k]=simd_make_float4(t<DROP||(maskeAn()&&top.lo.y+y*top.dx>1.505f&&fabsf(top.lo.x+x*top.dx-.09f)<.17f)?0.f:sstep(-.004f,.05f,Rf-dc[k]),0,0,0);}});}

static void tube(Mesh&m,const std::vector<f4>&p,int S,uint32_t mt){uint32_t o=m.v.size();f3 u=V(0,0,0);for(size_t k=0;k<p.size();k++){f3 d=simd_normalize(p[std::min(k+1,p.size()-1)].xyz-p[k?k-1:0].xyz+V(0,0,1e-7f));if(!k)u=simd_normalize(simd_cross(d,V(.31f,.83f,.47f)));f3 w=simd_normalize(simd_cross(d,u));u=simd_cross(w,d);for(int s=0;s<S;s++){float a=6.2831853f*s/S;f3 n=u*cosf(a)+w*sinf(a);m.v.push_back(mkv(p[k].xyz+n*p[k].w,n,f2{0,0},mt));}
    if(k)for(int s=0;s<S;s++){uint32_t a=o+(k-1)*S+s,b=o+(k-1)*S+(s+1)%S;m.tri(a,b,b+S);m.tri(a,b+S,a+S);}}}
void Goo::strands(const Audio&A,float t,const Motion&mo,Mesh&m)const{auto&I=*o;float drop=t-DROP;if(drop<.07f)return;float Rf=massR(t),sub=A.subAt(t);
  for(auto&s:I.S){const Node&a=I.N[s.a],&b=I.N[s.b];float x=Rf-a.D[2]-.006f;if(x<=0)continue;float e=sat(x/(.45f*s.L));e=e*e*(3-2*e);float gone=sstep(.015f,.075f,Rf-b.D[2]);if(gone>=1)continue;f3 pa=mo.def(a.p,a.v),pb=mo.def(b.p,b.v);f3 up=simd_normalize(a.n+b.n+V(0,0,.5f)),sd=simd_normalize(simd_cross(pb-pa,up)+V(1e-6f,0,0));float len=simd_length(pb-pa),hg=s.h*(1-.9f*gone)*(1+.2f*sub*sinf(t*21+s.seed)),wg=.16f*len*(vnoise(V(s.seed,t*1.6f,0))-.5f);std::vector<f4> P;const int M=18;for(int j=0;j<=M;j++){float u=e*j/(float)M;f3 q=pa+(pb-pa)*u+up*(hg*4*u*(1-u))+sd*(wg*sinf(u*3.1416f));float th=.60f+.8f*powf(1-u,9.f)+(e>=1?.8f*powf(u,9.f):0);float bead=1+.55f*sstep(.62f,.8f,vnoise(V(u*9,s.seed,t*.6f)));if(e<1&&j>M-4)th=std::max(th,.80f*sqrtf(1-powf((j-(M-2.2f))/2.6f,2)*.6f));if(e<1&&j==M)th*=.04f;q-=up*(.0022f*(powf(1-u,12.f)+(e>=1?powf(u,12.f):0)));P.push_back(simd_make_float4(q,s.r*th*bead*(1-.75f*gone)));}tube(m,P,9,M_MASS);}
  // Tropfen: jeder Schlag wirft ein paar hoch
  for(int n=0;n<40;n++){double bt=(n/2)*4+(n&1?2.5:0);float s=drop-bt*BEAT;if(s<0)break;if(s>.62f)continue;Rng r(900+n);float Rk=massR(DROP+bt*BEAT+.02f);int cnt=n?46:120;for(int k=0;k<cnt;k++){int id=I.skinNodes[r.next()%I.skinNodes.size()];int tr=0;while(I.N[id].D[2]>Rk*1.05f+.02f&&tr++<60)id=I.skinNodes[r.next()%I.skinNodes.size()];const Node&q=I.N[id];float vz=r.r(.5f,1.75f),rad=powf(r.u(),3)*.0024f+.0005f;f3 v=q.n*(vz*.45f)+V(r.n()*.20f,r.n()*.20f,vz*.75f);if(tr>=60)continue;float d=r.u()*.05f,ss=s-d;if(ss<0)continue;f3 p=mo.def(q.p,q.v)+v*ss-V(0,0,4.9f*ss*ss);if(p.z<top.at(p.x,p.y)-.002f)continue;f3 vel=v-V(0,0,9.8f*ss);float sp=simd_length(vel);f3 dr=vel/(sp+1e-5f);float st=1+.5f*sat(sp-.4f);std::vector<f4> P;for(int j=0;j<=8;j++){float u=j/8.f*2-1;P.push_back(simd_make_float4(p+dr*(u*rad*st),rad*sqrtf(std::max(0.f,1-u*u))*(1-.25f*u)/sqrtf(st)+1e-6f));}tube(m,P,12,M_MASS);
      if(k%5==0&&simd_length(p-mo.def(q.p,q.v))<.022f){std::vector<f4> T;f3 q0=mo.def(q.p,q.v);for(int j=0;j<=12;j++){float u=j/12.f;T.push_back(simd_make_float4(q0+(p-q0)*u,mixf(.0016f,.0005f,sat(u*1.6f))*(1-ss/.18f)+.00012f));}tube(m,T,8,M_MASS);}}}
}
