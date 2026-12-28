// Lage „gebrochen“ (Einstellungen 55 und 56): der Morgen nach Mandy. Er sitzt auf den nackten Dielen an der Bettkante, Stirn auf den Knien, und weint.
// Haltung: tools/lage_gebrochen.py -> data/gebrochen/{koerper,bewegung,lider,er}.bin. Jeans: src/lage_gebrochen_hose.cpp. Das leere Bett wird hier einmal gerechnet (bett.bin, decke.bin).
#include "common.h"
#include <functional>
#include <queue>
#include <unordered_map>
#include "lage.h"
void hoseGebrochen(Mesh&,float x,uint32_t stoff,uint32_t bund);
extern float SAUM_AN; // maske.cpp
namespace{
#include "bettdecke.h"
// die Stöße wie in tools/lage_gebrochen.py: der Staub löst sich mit ihnen
const float SCHL[9][2]={{.28f,.75f},{.56f,1.f},{.92f,.55f},{2.62f,1.f},{2.86f,.6f},{3.05f,.85f},{3.60f,.45f},{4.86f,.55f},{5.12f,.8f}};
Folge KISSEN,DECKE;DeckenBild BILD;
constexpr float BREIT=1.95f,LANG=2.0f;
bool bett(Bed&B,const char*cache){const Body&K=B.body;const std::string pk=daten("kissen.bin"),pd=daten("decke.bin");BILD.dick=.0175f;{Mesh leer;hoseGebrochen(leer,0,0,0);}/* vor der Grafiksperre rechnen */matratze(B,[](size_t){return false;});
  if(FILE*f=fopen(cache,"rb")){bool ok=get(f,B.sheet)&&get(f,B.pillow);fclose(f);if(ok&&KISSEN.datei(pk,false)&&DECKE.datei(pd,false))return true;}
  // die Kuhle, in der er lag, steht noch in der Matratze
  for(int y=0;y<HY;y++)for(int x=0;x<HX;x++){f3 q=V(HX0+x*HS,HY0+y*HS,0);float a=(q.x+.10f)/.30f,b=(q.y-1.05f)/.60f;B.H[y*HX+x]-=.028f*expf(-a*a-b*b);}
  laken(B,1.038f,1.030f,V(-.05f,.02f,0),-.055f,23);std::vector<float> U(UN*UN,-1.f);for(auto&q:B.sheet.x)hoehe(U,q,0);
  Bahn KB;KB.dt=1;KB.M={matrix_identity_float4x4,matrix_identity_float4x4};KissenPlan P;P.o=V(.22f,1.73f,.13f);P.dreh=.32f;P.luft=.0150f;P.kopf=[](size_t){return false;};kissen(B,P,U,KB,.04f,0.f,KISSEN);KISSEN.datei(pk,true);
  if(FILE*f=fopen(cache,"wb")){put(f,B.sheet);put(f,B.pillow);fclose(f);}
  std::vector<float> UK=U;{std::vector<f3> p;KISSEN.bei(0,p);for(auto&q:p)hoehe(UK,q,0);}
  Koerper F(K,daten("bewegung.bin"),[](size_t){return true;},[&](size_t k){return K.rest[k].z<1.06f?.022f:.006f;},4);F.stelle(0);
  // Decke: im Aufstehen weggeschoben, liegt als Wulst quer, eine Ecke ist über die Fensterseite auf den Boden gerutscht
  Decke D{B,F};D.UH=UK;D.sp=.025f;D.dick=.019f;D.nx=BREIT/D.sp+1.5f;D.ny=LANG/D.sp+1.5f;
  for(int b=0;b<D.ny;b++)for(int a=0;a<D.nx;a++){float u=a*D.sp-BREIT*.5f,t=b*D.sp-LANG*.5f;const float an=.42f;f3 q=V(-.26f+(u*cosf(an)-t*sinf(an)*.55f)*.62f,1.42f+(u*sinf(an)+t*cosf(an)*.55f)*.54f,.46f);q.z+=.19f*wave(V(u*.9f,t*.9f,0),.34f,5,1.2f,.9f)+.07f*wave(V(u,t,0),.17f,15,2.0f,.7f);q.x+=.05f*wave(V(u,t,0),.4f,31,.3f,.6f);D.x.push_back(q);}
  D.v.assign(D.x.size(),V(0,0,0));auto pk_=[&](float u,float t){return D.id(std::clamp((int)lroundf(u/D.sp),0,D.nx-1),std::clamp((int)lroundf(t/D.sp),0,D.ny-1));};
  // gedachte Hand: zieht die linke Kante über die Bettkante hinunter; der Körper bleibt frei
  const int e0=pk_(.05f,1.62f),e1=pk_(.05f,1.95f),e2=pk_(.40f,1.95f);const f3 z0=V(-1.20f,1.50f,-.44f),z1=V(-1.30f,1.86f,-.46f),z2=V(-1.04f,2.02f,-.30f);const f3 s0=D.x[e0],s1=D.x[e1],s2=D.x[e2];
  auto zug=[&](float w,float k){D.heft.clear();if(k<=0)return;auto H=[&](int e,f3 a,f3 b){f3 m=mixf3(a,b,w)+V(-.10f,0,.25f)*(4*w*(1-w));D.heft.push_back({e,m,k});};H(e0,s0,z0);H(e1,s1,z1);H(e2,s2,z2);};
  D.lauf(260,16,1/100.f,.985f,9.81f,.50f,false,[&](float t){zug(sstep(.15f,.85f,t),.30f);});D.lauf(260,16,1/100.f,.970f,9.81f,.42f,false);D.feiner();D.halt=.030f;D.lauf(170,16,1/120.f,.955f,9.81f,.45f,false);D.glatt(D.x,3);
  DECKE=Folge();DECKE.nx=D.nx;DECKE.ny=D.ny;DECKE.dazu(D.x);DECKE.dazu(D.x);DECKE.fein=feinfalten(D,1.022f,40,.22f,9);DECKE.datei(pd,true);fprintf(stderr,"Decke gebrochen: %dx%d\n",D.nx,D.ny);return true;}
// ---- Kamera
const f3 NACKEN=V(-1.16f,.76f,.05f);
float aufrecht(const Cam&c){f3 z=simd_normalize(c.p-c.t);if(fabsf(z.z)<=.62f)return 0;f3 a=simd_normalize(simd_cross(V(0,.02f,1),z)),b=simd_normalize(simd_cross(V(0,1,0),z));return atan2f(simd_dot(a,simd_cross(z,b)),simd_dot(a,b));} // mat() in regie.h legt steile Blicke nach +y aus
Cam kam(int s,float x,double,bool hoch){Cam c;f3 j=V(rausch(x*.55f,1),rausch(x*.5f,2),rausch(x*.6f,3));
  if(s==56){static const int pr=getenv("KP")?atoi(getenv("KP")):0;static const f3 Q[4][2]={{V(-1.34f,-.72f,-.06f),V(-1.24f,.80f,-.10f)},{V(-.62f,-.55f,.26f),V(-1.24f,.80f,-.10f)},{V(-.30f,.10f,.34f),V(-1.22f,.82f,-.06f)},{V(-1.62f,-.55f,.20f),V(-1.18f,.82f,-.12f)}};c.p=Q[pr][0]+V(0,.010f*x,0)+j*.0032f;c.t=Q[pr][1]+V(.14f,0,.30f)+j*.0020f;c.fov=23;/* Schultern und Maske, Schoß und Hand bleiben unter dem Bildrand */c.roll=aufrecht(c)+.02f;c.ap=.0035f;c.focus=simd_length(c.p-V(-1.22f,.80f,.0f));}
  else if(s>=57){static const f3 P[3][2]={{V(-1.62f,-.42f,.02f),V(-1.22f,.78f,-.18f)},{V(-1.93f,1.95f,.70f),V(-1.2f,.78f,-.10f)},{V(-1.92f,.55f,.35f),V(-1.2f,.78f,-.12f)}};c.p=P[(s-57)%3][0];c.t=P[(s-57)%3][1];c.fov=s==57?36:44;c.ap=.0005f;c.focus=simd_length(c.p-c.t);c.roll=0;return c;}
  else{const f3 z=V(-.93f,.80f,-.10f);c.p=V(-1.18f,-2.31f,.13f);c.p+=simd_normalize(z-c.p)*(.022f*x)+j*.0030f;c.t=z+j*.0022f;c.fov=40;c.roll=-.006f+.003f*rausch(x*.4f,9);c.ap=.0040f;c.focus=simd_length(c.p-V(-1.25f,.70f,-.1f));}
  if(hoch)c.fov=2*atanf(tanf(c.fov*M_PI/360)*1.35f)*180/M_PI;return c;}
// ---- Licht: blasse, tiefe Morgensonne schräg durchs Fenster, dazu kalter Himmel in den Scheiben
f3 SONNE=V(0,0,0);float SK=1;
void licht(const Licht&L,int s,float,double,const Audio&){if(const char*e=getenv("SONNE")){float a,b,c;if(sscanf(e,"%f,%f,%f,%f",&a,&b,&c,&SK)>=3)SONNE=V(a,b,c);}if(getenv("PRUEF")){L(V(-1.7f,-1.5f,2.4f),V(-1.2f,.8f,0),.3f,.3f,V(1,1,1)*30.f);L(V(-.2f,1.2f,2.6f),V(-1.2f,.8f,0),.3f,.3f,V(1,1,1)*25.f);return;}
  const f3 so=SONNE.z>0?SONNE:false?V(0,0,0):V(-4.10f,7.30f,3.84f); /* für die Nahe eine halbe Stunde später: dann streift das Fenster auch den Rücken */
  L(so,V(-1.5f,1.2f,-.1f),.055f,.055f,V(1,.95f,.88f)*(27000.f*SK));L(V(-2.04f,2.23f,1.05f),V(0,2.23f,1.05f),.49f,.43f,V(1,1,1)*8.5f);L(V(-2.04f,2.03f,0),V(0,2.03f,0),.69f,.30f,V(1,1,1)*5.5f);if(s==56)L(V(-.35f,-1.7f,1.5f),V(-1.15f,.8f,-.1f),.55f,.35f,V(1,1,1)*.62f);}
uint32_t JEANS,BUND;void material(){SAUM_AN=getenv("SAUM0")?0:1;JEANS=neuMat(V(.105f,.112f,.125f),.92f,.022f,5);BUND=neuMat(V(.30f,.29f,.28f),.9f,.02f,5);}
void dinge(Mesh&m,int,float x,double,const Motion&,Phone&ph){ph.c=V(0,0,-9);ph.u=ph.v=V(0,0,0);zeichneFolge(m,KISSEN,0,M_PILLOW);{std::vector<f3> p;DECKE.bei(0,p);BILD.zeichne(m,p,DECKE.nx,DECKE.ny,M_BLANKET,&DECKE.fein);}hoseGebrochen(m,x,JEANS,BUND);}
// ---- Reste der Wurzeln auf Rücken und Schultern: kürzeste Wege über die Haut wie in daemon.cpp, aber ausgewaschen, dazu Staub, der bei einem Schluchzer rieselt
// Einrichtung (verfall.mm): was im Weg stünde, wird für diese Lage weggeräumt. Ein Stück, dessen Kasten nie im Bild ist, lässt main.mm von selbst weg
}
struct Teil{uint32_t a,e;f3 lo,hi;bool immer;};extern std::vector<Teil> TEILE;void verfall(Mesh&,const Bed&);
namespace{
void kulisse(Mesh&){for(auto&T:TEILE){if(getenv("KASTEN"))fprintf(stderr,"Teil %.2f %.2f %.2f  %.2f %.2f %.2f %d\n",T.lo.x,T.lo.y,T.lo.z,T.hi.x,T.hi.y,T.hi.z,T.immer);const f3 m=(T.lo+T.hi)*.5f;/* Müllsäcke, Pizzakarton, Imbissschale */if(!T.immer&&T.lo.z>-.55f&&T.hi.z<.06f&&T.hi.x<-1.1f&&m.y<.70f){T.lo=T.lo+V(0,0,-900);T.hi=T.hi+V(0,0,-900);}}
  if(const char*e=getenv("ABZUG")){std::vector<Teil> alt=TEILE;Mesh m;Bed B;verfall(m,B);TEILE=alt;FILE*f=fopen(e,"wb");uint32_t h[2]={(uint32_t)m.v.size(),(uint32_t)m.i.size()};fwrite(h,4,2,f);for(auto&v:m.v){float q[5]={v.p[0],v.p[1],v.p[2],0.3f,0};if(v.mat>=16&&v.mat-16<MATS.size()){const MatDef&d=MATS[v.mat-16];q[3]=d.a.x;q[4]=d.b.w>0?d.b.w:d.b.x;}fwrite(q,4,5,f);}fwrite(m.i.data(),4,m.i.size(),f);fclose(f);for(auto&d:MATS)fprintf(stderr,"M %.2f %.2f | %.2f %.2f %.2f %.2f | %.2f %.2f %.2f %.2f\n",d.a.x,d.a.w,d.b.x,d.b.y,d.b.z,d.b.w,d.c.x,d.c.y,d.c.z,d.c.w);exit(0);}}
struct Rest{uint32_t v,w;float u,q,h,s;f3 e;};std::vector<Rest> RE;std::vector<uint32_t> LOSE;uint32_t hs(uint32_t x){x^=x>>16;x*=0x7feb352dU;x^=x>>15;x*=0x846ca68bU;x^=x>>16;return x;}
void wurzeln(const Body&B){std::vector<f3> rn;normals(B.rest,B.i,rn);struct Nd{f3 p,n;uint32_t v;};std::vector<Nd> N;std::unordered_map<uint64_t,char> da;auto key=[](f3 p,float c){return ((uint64_t)(int)(floorf(p.x/c)+4096)<<40)|((uint64_t)(int)(floorf(p.y/c)+4096)<<20)|(uint64_t)(int)(floorf(p.z/c)+4096);};
  for(size_t i=0;i<B.rest.size();i++){f3 p=B.rest[i];if(p.z<1.06f||p.z>1.565f||fabsf(p.x)>.30f||rn[i].y<-.45f)continue;if(da.emplace(key(p,.0040f),1).second)N.push_back({p,rn[i],(uint32_t)i});}
  const float ce=.012f;std::unordered_map<uint64_t,std::vector<int>> hg;for(size_t i=0;i<N.size();i++)hg[key(N[i].p,ce)].push_back(i);struct Ed{int j;float c;};std::vector<std::vector<Ed>> E(N.size());
  pfor(64,[&](size_t s){for(size_t i=N.size()*s/64;i<N.size()*(s+1)/64;i++)for(int a=-1;a<=1;a++)for(int b=-1;b<=1;b++)for(int c=-1;c<=1;c++){auto it=hg.find(key(N[i].p+V(a,b,c)*ce,ce));if(it==hg.end())continue;for(int j:it->second){if(j==(int)i)continue;float L=simd_length(N[j].p-N[i].p);if(L>.0095f||simd_dot(N[i].n,N[j].n)<.1f)continue;f3 m=(N[i].p+N[j].p)*.5f;float r1=fabsf(2*vnoise(m*27.f+4.f)-1),r2=fabsf(2*vnoise(m*62.f+40.f)-1);E[i].push_back({j,L*(.16f+2.3f*r1*r1+1.0f*r2*r2+.25f*h31(std::min((int)i,j),std::max((int)i,j),3))});}}});
  int s0=0;float bd=9;for(size_t i=0;i<N.size();i++){float d=simd_length(N[i].p-V(.025f,.10f,1.36f));if(d<bd){bd=d;s0=i;}}std::vector<float> D(N.size(),1e9f),cnt(N.size(),1);std::vector<int> par(N.size(),-1),ord;std::vector<char> dn(N.size(),0);using Q=std::pair<float,int>;std::priority_queue<Q,std::vector<Q>,std::greater<Q>> pq;D[s0]=0;pq.push({0,s0});while(pq.size()){auto [d,i]=pq.top();pq.pop();if(dn[i])continue;dn[i]=1;ord.push_back(i);for(auto&e:E[i])if(d+e.c<D[e.j]){D[e.j]=d+e.c;par[e.j]=i;pq.push({D[e.j],e.j});}}
  for(size_t k=ord.size();k-->0;)if(par[ord[k]]>=0)cnt[par[ord[k]]]+=cnt[ord[k]];auto wd=[&](int i){return std::min(.00034f*powf(std::max(cnt[i]-20.f,1.f)/5.f,.33f),.0024f);};
  struct A{int a,b;float w0,w1;};std::vector<A> Z;std::vector<double> cum;double S=0;for(size_t i=0;i<N.size();i++){if(par[i]<0||cnt[i]<34)continue;float w0=wd(par[i]),w1=wd(i);f3 m=N[i].p;/* an den Schultern und zwischen den Blättern ist mehr übrig, zum Bund hin fast nichts */float r=sstep(1.10f,1.30f,m.z)*sstep(.30f,.24f,fabsf(m.x))*sstep(.30f,.58f,vnoise(m*8.f+2.f)*.65f+vnoise(m*21.f+5.f)*.35f);if(r<.03f)continue;S+=simd_length(N[i].p-N[par[i]].p)*(w0+w1+.0006f)*r;Z.push_back({par[i],(int)i,w0,w1});cum.push_back(S);}
  if(Z.empty())return;const size_t NK=getenv("RESTE")?atoi(getenv("RESTE")):330000;RE.resize(NK);for(size_t k=0;k<NK;k++){Rng r(hs(k*2u+911)+5);size_t s=std::min(Z.size()-1,(size_t)(std::lower_bound(cum.begin(),cum.end(),(k+r.u())/(double)NK*S)-cum.begin()));const A&a=Z[s];Rest&o=RE[k];float u=r.u(),W=mixf(a.w0,a.w1,u)*1.75f;f3 t=simd_normalize(N[a.b].p-N[a.a].p),q=simd_cross(N[a.b].n,t);const bool wisch=r.u()<.42f;/* verwischt: nach unten und zur Seite ausgelaufen */float g=r.n()*(wisch?3.4f:.80f)*W;f3 p=mixf3(N[a.a].p,N[a.b].p,u)+q*g+(wisch?V(r.n()*.0020f,0,-.0085f*r.u()*r.u()):V(0,0,0));
    // Ort relativ zu einem Hautpunkt der Ruhelage merken
    o.v=N[u<.5f?a.a:a.b].v;o.w=0;f3 d=p-B.rest[o.v];d-=rn[o.v]*simd_dot(d,rn[o.v]);o.e=d;o.h=r.u();o.u=r.u();o.q=r.u();o.s=r.r(.00016f,.00034f)*(r.u()<.03f?1.7f:1.f);if(N[a.b].p.z>1.36f&&LOSE.size()<4000&&r.u()<.05f)LOSE.push_back(k);}
  fprintf(stderr,"Wurzelreste: %zu Punkte, %zu Stücke\n",N.size(),Z.size());}
// Lage eines Rests auf der bewegten Haut: der Rahmen des Hautpunkts dreht mit (aus einer Nachbarecke)
std::vector<uint32_t> NB;std::vector<f3> RN;
void rahmen(const Body&B){NB.assign(B.p.size(),0);for(size_t k=0;k+2<B.i.size();k+=3)for(int e=0;e<3;e++)NB[B.i[k+e]]=B.i[k+(e+1)%3];normals(B.rest,B.i,RN);}
f3 aufHaut(const Motion&mo,const Rest&o,f3&n){const Body&B=*mo.B;const uint32_t i=o.v,j=NB[i];n=mo.Nk[i];f3 p=B.p[i]+mo.D[i],q=B.p[j]+mo.D[j]-p,a=B.rest[j]-B.rest[i];const f3 m=RN[i];a=simd_normalize(a-m*simd_dot(a,m));q=simd_normalize(q-n*simd_dot(q,n));return p+q*simd_dot(o.e,a)+simd_cross(n,q)*simd_dot(o.e,simd_cross(m,a));}
size_t koerner(const Audio&,int s,float x,double,const Motion&mo,Vtx*v,uint32_t*ix,uint32_t base,size_t maxG){(void)s;if(getenv("OHNERESTE"))return 0;if(NB.empty()){rahmen(*mo.B);wurzeln(*mo.B);}struct G{f3 p;float s;uint32_t id;};const int CH=64;std::vector<std::vector<G>> out(CH+1);const size_t N=RE.size();
  if(getenv("ADERN"))/* seit Fassung 19 keine Adern mehr, nur der Staub */pfor(CH,[&](size_t c){for(size_t k=N*c/CH;k<N*(c+1)/CH;k++){const Rest&o=RE[k];f3 n,p=aufHaut(mo,o,n);out[c].push_back({p+n*(.00006f+.00020f*o.h),o.s,(uint32_t)k});}});
  // Staub: löst sich mit dem Stoß von der Schulter, fällt langsam, die feinsten schweben
  if(LOSE.size())for(int e=0;e<9;e++){const int M=(int)(900*SCHL[e][1]);for(int i=0;i<M;i++){Rng r(hs(i*31u+e*7919u)+9);const float te=SCHL[e][0]+.04f+.22f*r.u()*r.u(),d=x-te,vf=r.r(.06f,.34f),leb=r.r(.9f,2.6f);if(d<=0||d>leb)continue;const Rest&o=RE[LOSE[r.next()%LOSE.size()]];f3 n,p=aufHaut(mo,o,n);const float z=1-expf(-d*7);p+=n*(.004f+.020f*r.u()*z)+r.dir()*(.016f*z)+V(0,0,-vf*(d-.14f*z));f3 f=p*5.f+V(0,0,x*.2f);p+=V(vnoise(f)-.5f,vnoise(f+17.f)-.5f,vnoise(f+41.f)-.5f)*(.07f*std::min(d,1.5f));if(p.z<-.495f)continue;out[CH].push_back({p,r.r(.00022f,.00046f)*sat((leb-d)*3)*sat(d*20),(uint32_t)(4000000+e*2000+i)});}}
  std::vector<size_t> of(CH+2,0);for(int k=0;k<=CH;k++)of[k+1]=of[k]+out[k].size();const size_t tot=std::min(of[CH+1],maxG);
  pfor(CH+1,[&](size_t c){size_t g=of[c];for(auto&q:out[c]){if(g>=tot)break;Rng r(hs(q.id*3u+19)+5);f3 a=r.dir(),b=simd_normalize(simd_cross(a,r.dir())),d=simd_cross(a,b);float el=r.r(1.f,2.f),sh=r.u(),s2=r.u();static const f3 e[4]={V(1,1,1),V(-1,-1,1),V(-1,1,-1),V(1,-1,-1)};for(int j=0;j<4;j++){f3 w=a*(e[j].x*el)+b*e[j].y+d*e[j].z;v[g*4+j]=mkv(q.p+w*q.s,simd_normalize(w),simd_make_float2(sh,s2),M_PM,q.s);}static const uint8_t T[12]={0,1,2,0,2,3,0,3,1,1,3,2};for(int j=0;j<12;j++)ix[g*12+j]=base+(uint32_t)(g*4)+T[j];g++;}});return tot;}
const Lage S=[]{Lage l{"gebrochen",418,bett,kam,licht,material,kulisse,dinge,koerner,nullptr,true,false,false,true};l.fenster=.42f;return l;}();
MELDE(S)
}
