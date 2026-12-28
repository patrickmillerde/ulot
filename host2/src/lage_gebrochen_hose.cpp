// Jeans für die Lage „gebrochen“: dieselbe Schneiderei wie in menge.cpp (hier mit umbenannten Typen eingebunden, damit dort nichts geändert werden muss),
// aber schmaler geschnitten, mit Unterarm, Hand und Kopf als Hindernissen und mit der Bettkante im Rücken. Skelett aus data/gebrochen/er.bin, Ergebnis in data/gebrochen/hose.bin.
#define Mensch MenschG
#define Platz PlatzG
#define ladeMenge ladeMengeG
#define stelle stelleG
#include "menge.cpp"
namespace{
bool er(Roh&e){std::vector<char> d;if(!lies("data/gebrochen/er.bin",d))return false;const char*q=d.data();uint32_t h[2];float g[2];auto nimm=[&](void*o,size_t n){memcpy(o,q,n);q+=n;};nimm(h,8);nimm(g,8);e=Roh();e.b0=g[0];e.db=g[1];auto punkte=[&](std::vector<f3>&o,int n){std::vector<float> a(n*3);nimm(a.data(),n*12);o.resize(n);for(int i=0;i<n;i++)o[i]=V(a[i*3],a[i*3+1],a[i*3+2]);};
  punkte(e.p,NV);std::vector<float> a(NK*6);nimm(a.data(),NK*24);for(int i=0;i<NK;i++){e.h0.push_back(V(a[i*6],a[i*6+1],a[i*6+2]));e.t0.push_back(V(a[i*6+3],a[i*6+4],a[i*6+5]));}e.B.resize(h[1]);for(auto&s:e.B){s.q.resize(NK);nimm(s.q.data(),NK*16);punkte(s.h,NK);}return true;}
struct Kapsel{f3 a,b;float r;};
std::vector<Kapsel> hindernis(const Roh&R,const Stand&s){std::vector<Kapsel> K;auto ko=[&](const std::string&n){return s.h[kn(n.c_str())];};auto en=[&](const std::string&n){int k=kn(n.c_str());return rotq(s.q[k],R.t0[k]-R.h0[k])+s.h[k];};auto am=[&](const char*n,f3 p){int k=kn(n);return rotq(s.q[k],p-R.h0[k])+s.h[k];};
  for(std::string z:{".R",".L"}){K.push_back({ko("upperarm02"+z),ko("lowerarm01"+z),.040f});K.push_back({ko("lowerarm01"+z),ko("wrist"+z),.033f});for(int f=2;f<=5;f++){std::string n="finger"+std::to_string(f)+"-";K.push_back({ko("wrist"+z),ko(n+"1"+z),.0145f});for(int j=1;j<=3;j++)K.push_back({ko(n+std::to_string(j)+z),en(n+std::to_string(j)+z),.0095f});}}
  K.push_back({am("head",V(0,-.045f,1.735f)),am("head",V(0,-.075f,1.665f)),.088f});return K;}
Netz schnitt(const Roh&R,const Masse&m,float bund){auto b=[=](f3 p){return p.z-(m.zb+bund+.05f*(p.y-.02f));};auto u=[=](f3 p){return .082f-p.z;};Netz n=leib(R,[&](f3 p,int){return p.z<m.zb+bund+.07f&&p.z>.03f&&armweg(m,p)<0&&!(fabsf(p.x)>.26f&&p.z>.65f);});teile(n);teile(n);rinne(n,m,70);schneide(n,b);schneide(n,u);
  huelle(n,[=](f3 p){return .004f+.017f*sstep(m.zb-.04f,m.zb-.26f,p.z)*(1+.45f*sstep(.50f,.12f,p.z))+.003f*sstep(m.zb+.05f,m.zb-.1f,p.z);},14);n.rolle(R_HOSE);return n;}
void naehe(const Roh&R,MenschG&M){Masse m=masse(R);Kleid k;const float bund=.050f,zb=m.zb+bund;k.n=schnitt(R,m,bund);k.steif=.16f;k.dehn=1.015f;k.dick=.0045f;const Netz&n=k.n;const size_t N=n.p.size();
  std::vector<float> fest(N),leine(N);for(size_t i=0;i<N;i++){f3 p=n.p[i];fest[i]=sstep(.040f,.012f,zb+.05f*(p.y-.02f)-p.z);leine[i]=mixf(.030f,.060f,sstep(m.zb-.10f,m.zb-.30f,p.z));}
  Netz b=leib(R,[&](f3 p,int){return p.z>m.zb-.05f&&p.z<m.zb+.20f&&armweg(m,p)<0;});teile(b);teile(b);rinne(b,m,420);schneide(b,[=](f3 p){return p.z-(m.zb+bund+.022f+.05f*(p.y-.02f));});schneide(b,[=](f3 p){return m.zb+.01f-p.z;});huelle(b,[](f3){return .0022f;},3);b.rolle(R_BUND);
  Netz koll=leib(R,[&](f3 p,int){return p.z<m.zb+.24f&&armweg(m,p)<0&&p.z>.05f;});teile(koll);rinne(koll,m,140);Lauf L(R,koll);M.i=n.t;for(auto t:b.t)M.i.push_back(N+t);M.rolle.assign(N,R_HOSE);M.rolle.insert(M.rolle.end(),b.r.begin(),b.r.end());std::vector<std::vector<f3>> F;
  // Bund, Taschen, Kappnaht, Knitter in Leiste und Kniekehle
  std::vector<float> naht(N);for(size_t i=0;i<N;i++){f3 p=n.p[i];float ob=zb+.05f*(p.y-.02f)-p.z,h=.0030f*sstep(.044f,.040f,ob);if(p.y>.0f){float u=fabsf(fabsf(p.x)-.078f),kante=.060f-.35f*std::max(0.f,ob-.185f);h+=.0028f*sstep(kante,kante-.004f,u)*sstep(.078f,.082f,ob)*sstep(.222f,.218f,ob)*sstep(0.f,.03f,p.y);h+=.0016f*sstep(.006f,.003f,fabsf(p.x))*sstep(.05f,.06f,ob);}
    // Seitennaht und doppelter Saum
    const float sa=fabsf(p.y-.012f);if(fabsf(p.x)>.12f||p.z<.6f)h+=.0013f*sstep(.0055f,.0025f,sa)*(fabsf(p.x)>.085f);h+=.0018f*sstep(.104f,.101f,p.z);float g=1-2.4f*fabsf(vnoise(V(p.x*16+p.z*7,p.y*14,p.z*24))-.5f);const float ort=expf(-powf((p.z-.50f)/.085f,2))+expf(-powf((p.z-m.zb+.17f)/.07f,2))+.45f*sstep(.30f,.12f,p.z)+.20f;h+=.0038f*g*g*g*ort*sstep(.05f,.10f,ob);naht[i]=h;}
  // Stoff rechnen (wie rechne() in menge.cpp, dazu Hindernisse und Bettkante)
  std::vector<Zwang> Z;{std::unordered_map<uint64_t,std::array<int,2>> E;for(size_t i=0;i<n.t.size();i+=3)for(int e=0;e<3;e++){int a=n.t[i+e],q=n.t[i+(e+1)%3],c=n.t[i+(e+2)%3];auto it=E.find(kk(a,q));if(it==E.end())E[kk(a,q)]={c,-1};else it->second[1]=c;}for(auto&[q,c]:E){int a=q>>32,e=(uint32_t)q;Z.push_back({a,e,simd_length(n.p[a]-n.p[e])*k.dehn,1});if(c[1]>=0)Z.push_back({c[0],c[1],simd_length(n.p[c[0]]-n.p[c[1]])*k.dehn,k.steif});}Rng r(77);for(size_t i=Z.size();i>1;i--)std::swap(Z[i-1],Z[r.next()%i]);}
  const float t0=R.b0,h=R.db;const int bilder=(int)R.B.size()-1,warte=(int)lroundf((-.16f-t0)/h);const int U=5;const float dt=h/U;L.stelle(t0);std::vector<f3> x(N),v(N,V(0,0,0)),p(N),alt,H(N);std::vector<int> c(N);for(size_t i=0;i<N;i++)x[i]=haut(R,L.s,n.p[i],n.J[i],n.W[i]);pfor(32,[&](size_t s){for(size_t i=N*s/32;i<N*(s+1)/32;i++)c[i]=L.such(x[i]);});
  auto ab=[&](int f){if(f<warte)return;auto y=x;std::vector<f3> fn;auto NB=0;(void)NB;norm(y,n.t,fn);for(size_t i=0;i<N;i++)y[i]+=fn[i]*naht[i];for(size_t i=0;i<b.p.size();i++)y.push_back(haut(R,L.s,b.p[i],b.J[i],b.W[i]));F.push_back(y);};ab(0);
  for(int f=0;f<bilder;f++){const float t_=t0+f*h;const bool ruhe=t_<-.6f;for(int u=0;u<U;u++){alt=L.kp;L.stelle(t0+(f+(u+1.f)/U)*h);auto K=hindernis(R,L.s);const bool sitzt=t0+f*h>-1.25f;
      pfor(32,[&](size_t s){for(size_t i=N*s/32;i<N*(s+1)/32;i++){H[i]=haut(R,L.s,n.p[i],n.J[i],n.W[i]);v[i].z-=9.81f*dt;v[i]*=ruhe?1-.9f*dt:1-22.f*dt;float w=simd_length(v[i]);if(w>4)v[i]*=4/w;p[i]=x[i]+v[i]*dt;}});
      for(int it=0;it<8;it++){for(auto&z:Z){f3 d=p[z.b]-p[z.a];float l=simd_length(d)+1e-9f,e=(l-z.l);if(z.k<1&&e>0)continue;d*=e/l*.5f*z.k;p[z.a]+=d;p[z.b]-=d;}
        const bool stoss=it%3==0||it==7;pfor(32,[&](size_t s){for(size_t i=N*s/32;i<N*(s+1)/32;i++){
          if(fest[i]>0)p[i]=mixf3(p[i],H[i],fest[i]);{f3 d=p[i]-H[i];float l=simd_length(d);if(l>leine[i])p[i]=H[i]+d*(leine[i]/l);}
          if(!stoss)continue;if(sitzt&&fest[i]<.5f)for(auto&q:K){f3 e=q.b-q.a,w=p[i]-q.a;float g=sat(simd_dot(w,e)/simd_length_squared(e));f3 d=w-e*g;float l=simd_length(d);if(l<q.r+.003f&&l>1e-5f){f3 m=L.kn[c[i]];/* der Stoff weicht zum Körper hin aus, nie durch den Arm hindurch */f3 a=d/l;if(simd_dot(a,m)>0)a=simd_normalize(a-m*(1.6f*simd_dot(a,m)));p[i]+=a*std::min(q.r+.003f-l,.006f);}}
          int q=c[i]=L.nah(p[i],c[i]);f3 m=L.kn[q];float d=simd_dot(p[i]-L.kp[q],m);if(d<k.dick&&d>-.09f){p[i]+=m*(k.dick-d);f3 w=(p[i]-x[i])-(L.kp[q]-alt[q]);w-=m*simd_dot(w,m);p[i]-=w*.55f;}
          if(p[i].z<.004f){p[i].z=.004f;f3 w=p[i]-x[i];w.z=0;p[i]-=w*.5f;}if(sitzt&&p[i].x>-.932f)p[i].x=-.932f;}});}
      for(size_t i=0;i<N;i++){v[i]=(p[i]-x[i])/dt;x[i]=p[i];}}ab(f+1);}
  // über die Zeit glätten: sitzender Denim ruckt nicht
  for(int d=0;d<14;d++){auto G=F;for(size_t f=1;f+1<F.size();f++)pfor(16,[&](size_t s){for(size_t i=N*s/16;i<N*(s+1)/16;i++)F[f][i]=G[f][i]*.5f+(G[f-1][i]+G[f+1][i])*.25f;});}
  M.t0=t0+warte*h;M.dt=h;M.k0=V(0,0,0);lege(M,F);fprintf(stderr,"Jeans: %zu Ecken, %d Bilder ab %.2f s\n",N,M.K,M.t0);}
}
void hoseGebrochen(Mesh&m,float x,uint32_t stoff,uint32_t bund){static MenschG M;if(!M.K){const char*c="data/gebrochen/hose.bin";struct stat a,b;bool ok=false;if(!getenv("HOSENEU")&&stat(c,&a)==0&&stat("data/gebrochen/er.bin",&b)==0&&a.st_mtime>=b.st_mtime){FILE*f=fopen(c,"rb");ok=f&&auf(f,M);if(f)fclose(f);}
    if(!ok){M=MenschG();std::vector<Roh> L;Roh e;if(!roh(L,e)||!er(e)){fprintf(stderr,"Skelett fehlt: tools/lage_gebrochen.py\n");exit(1);}naehe(e,M);FILE*f=fopen(c,"wb");ab(f,M);fclose(f);}}
  PlatzG p;p.p=V(0,0,-.5f);p.dreh=0;p.s=1;p.spiegel=false;p.wer=0;p.versatz=0;p.grob=1;p.haar=0;for(auto&q:p.mat)q=stoff;p.mat[R_BUND]=bund;static std::vector<MenschG> E;if(E.empty())E.push_back(M);stelleG(m,E,{p},x);}
