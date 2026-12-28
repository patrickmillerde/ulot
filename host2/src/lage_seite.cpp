// Einstellung 41 „seite“, Songende: Er dreht sich zur Kamera, greift das Handy und hält es vors Gesicht. Der Bildschirm geht an, dann aus.
// Haltung und Handyweg: tools/lage_seite.py -> data/seite2/{koerper,bewegung,lider,handy}.bin. Stoff wird hier gerechnet -> bett.bin (Laken, Kissen, Decke), kissen.bin (Kissen je Bild).
#include "common.h"
#include <functional>
#include "lage.h"
namespace{ // stoff.h gehört in den Namensraum: BOT ist je Datei eigen, sonst legt der Linker die Sim von bett.cpp darüber
#include "stoff.h"
// Einstellung 44 „allein“ (LAGE=allein, tools/lage_allein.py) nutzt denselben Stoffbau: Er liegt auf der Fensterseite, die andere Betthälfte ist leer.
// Die neuen Haltungen (linke Hand auf dem Kissen, Griff um die Handykante) liegen in data/seite2 und data/allein2: LAGE=seite und LAGE=allein laufen von selbst dorthin.
const bool NEU=[]{const char*e=getenv("LAGE");if(e&&!strcmp(e,"seite"))setenv("LAGE","seite2",1);else if(e&&!strcmp(e,"allein"))setenv("LAGE","allein2",1);return true;}();
const bool ALLEIN=getenv("LAGE")&&!strcmp(getenv("LAGE"),"allein2");const float ENDE=ALLEIN?6.04f:4.08f,LX=ALLEIN?-.68f:0.f; // LX: so weit liegt er links von Einstellung 41
constexpr float AN=2.30f,AUS=3.65f,GROSS=1.07f; // GROSS: Handy der großen Bauart, 7,8 x 16 cm
// ---- Handy und Kopf je Zeitschritt, verbunden wie die Haut in Motion::folge, damit das Handy an der Hand klebt
struct Neben{int n=0;float dt=0;std::vector<m4> h,k;};
const Neben&neben(){static Neben N;if(!N.n){FILE*f=fopen(daten("handy.bin").c_str(),"rb");uint32_t c=0;if(!f||fread(&c,4,1,f)!=1||fread(&N.dt,4,1,f)!=1){fprintf(stderr,"handy.bin fehlt\n");exit(1);}
    for(uint32_t i=0;i<c;i++)for(auto*z:{&N.h,&N.k}){float q[12];if(fread(q,4,12,f)!=12)exit(1);m4 M;for(int s=0;s<4;s++)M.columns[s]=simd_make_float4(q[s],q[4+s],q[8+s],s==3?1.f:0.f);z->push_back(M);}fclose(f);N.n=c;}return N;}
m4 lagebei(const std::vector<m4>&A,float x){const Neben&N=neben();float z=std::clamp(x/N.dt,0.f,N.n-1.f);int i=std::min((int)z,N.n-2);float u=z-i,u2=u*u,u3=u2*u;const int k[4]={std::max(i-1,0),i,i+1,std::min(i+2,N.n-1)};const float w[4]={.5f*(-u+2*u2-u3),.5f*(2-5*u2+3*u3),.5f*(u+4*u2-3*u3),.5f*(u3-u2)};m4 M;for(int s=0;s<4;s++){f4 q{0,0,0,0};for(int e=0;e<4;e++)q+=A[k[e]].columns[s]*w[e];M.columns[s]=q;}
  f3 a=simd_normalize(M.columns[1].xyz),c=simd_normalize(simd_cross(M.columns[0].xyz,a)),b=simd_cross(a,c);M.columns[0]=simd_make_float4(b,0);M.columns[1]=simd_make_float4(a,0);M.columns[2]=simd_make_float4(c,0);return M;}
f3 mal(const m4&M,f3 p){return simd_mul(M,simd_make_float4(p,1)).xyz;}
// ---- Stoff
// Abstandsfeld nur aus einem Teil des Körpers (wie in Body::load)
void feld(Body&B,const std::function<bool(size_t)>&nimm){Grid&g=B.sdf;g.d.assign(g.d.size(),9.f);const int SL=40;const float R=.022f;std::vector<float> best(g.d.size(),1e9f);
  pfor(SL,[&](size_t s){int y0=g.ny*s/SL,y1=g.ny*(s+1)/SL;for(size_t k=0;k<B.p.size();k++){f3 q=(B.p[k]-g.lo)/g.h;int r=R/g.h;int cy=q.y;if(cy+r<y0||cy-r-1>=y1||!nimm(k))continue;
      for(int z=std::max(0,(int)q.z-r);z<=std::min(g.nz-1,(int)q.z+r+1);z++)for(int y=std::max(y0,cy-r);y<=std::min(y1-1,cy+r+1);y++)for(int x=std::max(0,(int)q.x-r);x<=std::min(g.nx-1,(int)q.x+r+1);x++){f3 e=V(x,y,z)-q;float d2=simd_dot(e,e);size_t id=g.id(x,y,z);if(d2<best[id]){best[id]=d2;float dn=simd_dot(e,B.n[k]);g.d[id]=(dn<0?-1:1)*std::max(fabsf(dn),sqrtf(d2)*.55f)*g.h;}}}});
  pfor(g.ny,[&](size_t y){for(int x=0;x<g.nx;x++){float last=.03f;for(int z=0;z<g.nz;z++){float&d=g.d[g.id(x,(int)y,z)];if(d>8)d=last<0?-.03f:.03f;else last=d;}}});}
constexpr int UN=434; // Höhenfeld 6 mm
void hoehe(std::vector<float>&U,f3 q,int rad){int ux=(q.x+1.3f)/.006f,uy=(q.y+.3f)/.006f;for(int b=-rad;b<=rad+1;b++)for(int a=-rad;a<=rad+1;a++)if(ux+a>=0&&uy+b>=0&&ux+a<UN&&uy+b<UN)U[(uy+b)*UN+ux+a]=std::max(U[(uy+b)*UN+ux+a],q.z);}
std::vector<float> schliessen(std::vector<float> A,int gross,int klein){auto pass=[](std::vector<float> O,int rad,bool mx){for(int ax=0;ax<2;ax++){std::vector<float> I=O;pfor(UN,[&](size_t l){for(int k=0;k<UN;k++){float v=mx?-9.f:9.f;for(int e=-rad;e<=rad;e++){int j=std::clamp(k+e,0,UN-1);float q=ax?I[j*UN+l]:I[l*UN+j];v=mx?std::max(v,q):std::min(v,q);}(ax?O[k*UN+l]:O[l*UN+k])=v;}});}return O;};return pass(pass(A,gross,true),klein,false);}
// Doppelte Stoffbahn (Kissen, Decke)
Cloth doppelt(int nx,int ny,std::vector<int>&top,std::vector<int>&bt,const std::function<f3(int,int,float)>&at,float dick){Cloth c;top.resize(nx*ny);bt.resize(nx*ny);for(int y=0;y<ny;y++)for(int x=0;x<nx;x++){bool e=x==0||y==0||x==nx-1||y==ny-1;top[y*nx+x]=c.x.size();c.x.push_back(at(x,y,e?0:dick));if(e)bt[y*nx+x]=top[y*nx+x];else{bt[y*nx+x]=c.x.size();c.x.push_back(at(x,y,-dick));}}
  for(int y=0;y+1<ny;y++)for(int x=0;x+1<nx;x++){uint32_t a=top[y*nx+x],b=top[y*nx+x+1],d=top[(y+1)*nx+x],e=top[(y+1)*nx+x+1];c.i.insert(c.i.end(),{a,b,e,a,e,d});a=bt[y*nx+x],b=bt[y*nx+x+1],d=bt[(y+1)*nx+x],e=bt[(y+1)*nx+x+1];c.i.insert(c.i.end(),{a,e,b,a,d,e});}return c;}
bool rechterArm(const f3&r){return r.x<-.215f&&r.z>1.02f;} bool linkerArm(const f3&r){return r.x>.215f&&r.z>1.02f;}
std::vector<std::vector<f3>> KIS;std::vector<uint32_t> KISI; // Kissen je Bild (25/s) und Dreiecke
bool ladeKissen(const std::string&p,bool schreib){FILE*f=fopen(p.c_str(),schreib?"wb":"rb");if(!f)return false;uint32_t h[3]={(uint32_t)KIS.size(),schreib?(uint32_t)KIS[0].size():0,(uint32_t)KISI.size()};bool ok=true;if(schreib){fwrite(h,4,3,f);fwrite(KISI.data(),4,KISI.size(),f);for(auto&k:KIS)fwrite(k.data(),16,k.size(),f);}else{ok=fread(h,4,3,f)==3;if(ok){KISI.resize(h[2]);ok=fread(KISI.data(),4,h[2],f)==h[2];KIS.assign(h[0],std::vector<f3>(h[1]));for(auto&k:KIS)ok=ok&&fread(k.data(),16,h[1],f)==h[1];}}fclose(f);return ok;}
bool bett0(Bed&,const char*);
// Der Saum lief genau von seiner Hand zur Bettkante, im Streiflicht las er sich wie ein überlanger Arm: rechts tiefer ziehen
bool bett(Bed&B,const char*cache){if(!bett0(B,cache))return false;if(ALLEIN){for(f3&p:B.blanket.x)p.y-=.20f*sstep(.22f,.52f,p.x)*sstep(.55f,1.05f,p.y);B.blanket.nx=0;}return true;}
bool bett0(Bed&B,const char*cache){
  Body&K=B.body;const size_t N=K.p.size();B.H.assign(HX*HY,0);BOT.assign(HX*HY,1.f);
  for(size_t k=0;k<N;k++){if(rechterArm(K.rest[k]))continue;f3 q=K.p[k];int x=(q.x-HX0)/HS+.5f,y=(q.y-HY0)/HS+.5f;for(int b=-1;b<=1;b++)for(int a=-1;a<=1;a++)if(x+a>=0&&y+b>=0&&x+a<HX&&y+b<HY){float&m=BOT[(y+b)*HX+x+a];m=std::min(m,q.z);}}
  for(int it=0;it<900;it++){std::vector<float> o=B.H;pfor(HY-2,[&](size_t yy){int y=yy+1;for(int x=1;x<HX-1;x++){float m=(o[y*HX+x-1]+o[y*HX+x+1]+o[(y-1)*HX+x]+o[(y+1)*HX+x])*.25f;B.H[y*HX+x]=std::min(m*.985f,BOT[y*HX+x]-.003f);}});}
  const std::string pk=daten("kissen.bin");if(FILE*f=fopen(cache,"rb")){bool ok=get(f,B.sheet)&&get(f,B.pillow)&&get(f,B.blanket);fclose(f);if(ok&&ladeKissen(pk,false))return true;}
  KIS.clear();const Grid ganz=K.sdf;float zt=0;for(auto&q:K.rest)zt=std::max(zt,q.z);
  auto relax=[&](Sim&s,int steps,int its,float dt,std::function<void(float)> fn){for(int k=0;k<steps;k++){if(fn)fn((k+1)/(float)steps);s.step(dt,its);}};
  // --- Laken: von der Drehung unter ihm verzogen, sonst wie in bett.cpp
  const float FX=ALLEIN?1.032f*1.032f:1.060f*1.060f,FY=ALLEIN?1.026f*1.026f:1.045f*1.045f;
  {float sp=.0125f;int nx=2.42f/sp,ny=2.62f/sp;Cloth c=plane(nx,ny,V(-1.21f,-.42f,0),V(sp,0,0),V(0,sp,0));float w=sp;
    for(int lv=0;lv<3;lv++){Sim s{B};s.above=false;s.grav=lv?2.5f:3.5f;s.thick=.0025f;s.muM=.62f;if(lv){c=refine(c);w*=.5f;}s.x=c.x;s.v.assign(c.x.size(),V(0,0,0));s.i=c.i;std::vector<std::vector<std::pair<int,float>>> L(c.x.size());int cx=c.nx;gridLinks(c.nx,c.ny,0,L,[cx](int a,int b){return b*cx+a;},lv==2?.10f:.07f);s.link(L);
      for(size_t a=0;a<s.x.size();a++){int gx=a%c.nx,gy=a/c.nx;for(int e=s.off[a];e<s.off[a+1];e++){int b=s.nb[e];int dx=b%c.nx-gx,dy=b/c.nx-gy;s.rest[e]=w*sqrtf(dx*dx*FX+dy*dy*FY);}}
      if(lv==0){for(auto&q:s.x)q.z=.022f+.017f*wave(q,.17f,13,.5f,1.f)+.006f*wave(q,.07f,18,1.8f,1.f);const float zg=ALLEIN?.30f:1.f;const f3 D=V(-.15f,.05f,0)*zg;s.drag=s.pdrag=D;s.dragRot=s.pdragRot=-.16f*zg;relax(s,60,10,1/90.f,nullptr);s.muM=.45f;
        relax(s,150,12,1/90.f,[&](float t){s.pdrag=s.drag;s.pdragRot=s.dragRot;float u=t<.6f?t/.6f:1;s.drag=D*(1-u);s.dragRot=-.16f*zg*(1-u);});s.muM=.6f;relax(s,50,12,1/90.f,[&](float){s.pdrag=s.drag;s.pdragRot=s.dragRot;s.drag*=0.f;s.dragRot=0;});}
      else{s.muM=.7f;s.damp=.96f;relax(s,lv==1?60:26,lv==1?12:10,1/140.f,nullptr);}c.x=s.x;}
    B.sheet=c;fprintf(stderr,"Laken: %zu Punkte\n",c.x.size());}
  std::vector<float> U(UN*UN,-1.f);for(auto&q:B.sheet.x)hoehe(U,q,0);
  // --- Kissen: liegt auf dem Laken, linker Unterarm und Hand drücken von oben hinein; der Kopf rollt darüber, das ganze Stück wird mitgerechnet
  {const float sp=.0078f;const int nx=.74f/sp,ny=.50f/sp;std::vector<int> top,bt;const f3 o=V(.375f+LX,1.800f,.135f);const float an=-.07f;Cloth c=doppelt(nx,ny,top,bt,[&](int x,int y,float z){float u=(x-(nx-1)*.5f)*sp,v=(y-(ny-1)*.5f)*sp;return o+V(u*cosf(an)-v*sinf(an),u*sinf(an)+v*cosf(an),z);},.010f);
    std::vector<float> UA=U,DE(UN*UN,-9.f);for(size_t k=0;k<N;k++)if(linkerArm(K.rest[k])){f3 q=K.p[k];q.z=-q.z;hoehe(DE,q,0);}DE=schliessen(DE,3,3);float deck=.16f; // DE: Unterseite des Arms (negativ), deck: noch so weit darüber
    feld(K,[&](size_t k){return zt-K.rest[k].z<.27f&&fabsf(K.rest[k].x)<.11f;});
    std::vector<std::vector<std::pair<int,float>>> L(c.x.size());gridLinks(nx,ny,0,L,[&](int a,int b){return top[b*nx+a];},.035f);gridLinks(nx,ny,0,L,[&](int a,int b){return bt[b*nx+a];},.035f);
    Sim s{B};s.x=c.x;s.v.assign(c.x.size(),V(0,0,0));s.i=c.i;s.link(L);for(auto&q:s.rest)q=std::min(q,2.01f*sp);
    std::vector<float> saum(c.x.size(),1.f);if(ALLEIN)for(int y=0;y<ny;y++)for(int x=0;x<nx;x++){int k=std::min({x,y,nx-1-x,ny-1-y});if(k<8)saum[top[y*nx+x]]=saum[bt[y*nx+x]]=.006f+.011f*std::max(0,k-3);} // von oben: der Saum liegt flach, sein Schatten las sich als Stab in der Hand
    const size_t n=s.x.size();const float dick=.004f,V0=.0165f;m4 jetzt=lagebei(neben().k,0),vor=jetzt;std::vector<f3> p(n),q(n),nrm;
    auto schritt=[&](float dt,int its,float damp){normals(s.x,s.i,nrm);double vol=0;for(size_t t=0;t<s.i.size();t+=3)vol+=simd_dot(s.x[s.i[t]],simd_cross(s.x[s.i[t+1]],s.x[s.i[t+2]]))/6;float P=70*std::max(0.f,(float)(V0/std::max(vol,1e-5)-1));P=std::min(P,85.f);const m4 inv=simd_inverse(jetzt),weg=simd_mul(jetzt,simd_inverse(vor));
      for(size_t a=0;a<n;a++){s.v[a]*=damp;s.v[a].z-=9.81f*dt;s.v[a]+=nrm[a]*(P*dt);float l=simd_length(s.v[a]);if(l>2.5f)s.v[a]*=2.5f/l;p[a]=s.x[a]+s.v[a]*dt;}
      for(int k=0;k<its;k++){pfor(64,[&](size_t ch){for(size_t a=n*ch/64;a<n*(ch+1)/64;a++){f3 u=V(0,0,0);float w=0;for(int e=s.off[a];e<s.off[a+1];e++){f3 d=p[s.nb[e]]-p[a];float l=simd_length(d)+1e-9f;float C=l-s.rest[e];float st=s.stiff[e];if((st==.121f||st==.081f)&&C>0)continue;u+=d*(C/l*.5f*st);w+=st;}
          f3 r=p[a]+u*(1.9f/std::max(w,1.f));int ux=std::clamp((int)((r.x+1.3f)/.006f),0,UN-1),uy=std::clamp((int)((r.y+.3f)/.006f),0,UN-1);float t0=std::max(UA[uy*UN+ux],fabsf(r.x)<BEDX&&r.y<BEDY1?B.mat(r.x,r.y):-.5f)+dick;const float un=-DE[uy*UN+ux];if(un<5&&r.z>un+deck-dick&&r.z<un+deck+.045f)r.z=un+deck-dick; // unter dem Arm
          if(r.z<t0){r.z=t0;f3 t=r-s.x[a];t.z=0;r-=t*.55f;}
          if(r.z>t0+saum[a])r.z=t0+saum[a];
          f3 l=mal(inv,r);float d=K.d(l);if(d<dick){f3 g=simd_mul(jetzt,simd_make_float4(K.g(l),0)).xyz;r+=g*(dick-d);f3 t=r-mal(weg,s.x[a]);t-=g*simd_dot(t,g);r-=t*.35f;}q[a]=r;}});std::swap(p,q);}
      for(size_t a=0;a<n;a++){s.v[a]=(p[a]-s.x[a])/dt;s.x[a]=p[a];}vor=jetzt;};
    const m4 start=lagebei(neben().k,0);for(int k=0;k<420;k++){float t=k/420.f;jetzt=start;jetzt.columns[3].z+=.17f*(1-sstep(.25f,.85f,t));deck=.16f*(1-sstep(.20f,.80f,t));if(!k)vor=jetzt;schritt(1/150.f,14,.97f);}
    for(int f=0;f<=(int)(ENDE*25);f++){KIS.push_back(s.x);if(f==(ALLEIN?20:75))c.x=s.x;for(int u=0;u<6;u++){jetzt=lagebei(neben().k,(f+(u+1)/6.f)/25);schritt(1/150.f,14,.965f);}}
    c.nx=0;KISI=c.i;B.pillow=c;ladeKissen(pk,true);fprintf(stderr,"Kissen: %zu Punkte, %zu Bilder\n",c.x.size(),KIS.size());}
  // --- Decke: über Becken und Beine, an der Taille zusammengeschoben
  {const float sp=.0086f,Ln=2.02f,W=2.16f;const int nx=W/sp,ny=Ln/sp;std::vector<int> top,bt;std::vector<float> Y(ny);float yy=0;for(int y=0;y<ny;y++){Y[y]=yy;yy+=sp*mixf(.86f,.40f,sstep(.56f,.97f,y/(float)ny));}
    Cloth c=doppelt(nx,ny,top,bt,[&](int x,int y,float z){float t=y/(float)ny,k=sstep(.40f,.95f,t);float u=(x-(nx-1)*.5f)*sp*.80f+.05f+LX*.30f,v=Y[y]-yy+1.215f;v+=.11f*(fbm(V(u*2.3f,t*1.5f,14),3)-.45f)*k-.13f*sstep(.52f,.80f,u)*k;u+=.05f*(fbm(V(v*2.1f,u*1.2f,31),3)-.45f);f3 q=V(u,v,0);q.z=.47f+z+mixf(.045f,.075f,k)*wave(V(u*mixf(1,.45f,k),v,0),mixf(.20f,.14f,k),15,mixf(.5f,1.45f,k),.55f);return q;},.006f);
    feld(K,[&](size_t k){return !rechterArm(K.rest[k]);});
    std::vector<std::vector<std::pair<int,float>>> L(c.x.size());gridLinks(nx,ny,0,L,[&](int a,int b){return top[b*nx+a];},.045f);gridLinks(nx,ny,0,L,[&](int a,int b){return bt[b*nx+a];},.045f);
    Sim s{B};s.x=c.x;s.v.assign(c.x.size(),V(0,0,0));s.i=c.i;s.link(L);std::vector<f3> flat(c.x.size());for(int y=0;y<ny;y++)for(int x=0;x<nx;x++)flat[top[y*nx+x]]=flat[bt[y*nx+x]]=V(x*sp,y*sp,0);for(size_t a=0;a<s.x.size();a++)for(int e=s.off[a];e<s.off[a+1];e++)s.rest[e]=std::max(simd_length(flat[a]-flat[s.nb[e]]),1e-4f);
    // weiche Hülle über dem Körper, damit sie nicht jede Kontur nachzeichnet
    std::vector<float> T(UN*UN,-1.f);for(size_t k=0;k<N;k++)if(K.p[k].y<1.24f&&!rechterArm(K.rest[k]))hoehe(T,K.p[k],1);std::vector<float> M=T;for(auto&v:M)v=std::max(v,0.f);M=schliessen(M,7,6);
    for(int it=0;it<16;it++){auto O=M;pfor(UN-2,[&](size_t l){int y=l+1;for(int x=1;x<UN-1;x++)M[y*UN+x]=std::max(T[y*UN+x],(O[y*UN+x-1]+O[y*UN+x+1]+O[(y-1)*UN+x]+O[(y+1)*UN+x])*.25f);});}
    s.UH=U;for(size_t k=0;k<U.size();k++){float y=-.3f+.006f*(k/UN);if(y<1.24f&&M[k]>.012f)s.UH[k]=std::max(U[k],M[k]+.004f);}
    s.press=5;s.vol0=.050f;s.thick=.0060f;s.muM=.7f;s.muB=.6f;s.damp=.975f;s.grav=6;relax(s,340,16,1/120.f,nullptr);s.damp=.93f;relax(s,60,16,1/160.f,nullptr);c.x=s.x;c.nx=0;B.blanket=c;fprintf(stderr,"Decke: %zu Punkte\n",c.x.size());}
  K.sdf=ganz;if(FILE*f=fopen(cache,"wb")){put(f,B.sheet);put(f,B.pillow);put(f,B.blanket);fclose(f);}return true;}
// ---- Bild
float rausch(float t,float s){return (vnoise(V(t,s,1.7f))-.5f)*2;}
float schirm(float x){float a=sstep(AN,AN+.07f,x)*(1-sstep(AUS,AUS+.05f,x));return a*(1-.22f*sstep(2.80f,2.88f,x)+.30f*sstep(2.96f,3.02f,x)+.03f*rausch(x*9,4));} // an, beim Wischen wechselt der Inhalt
Cam kam(int,float x,double,bool hoch){Cam c;f3 j=V(0,rausch(x*.9f,1),rausch(x*.9f,2))*.0050f+V(0,rausch(x*3.1f,3),rausch(x*3.1f,4))*.0012f;c.p=V(2.35f-.022f*x,1.50f,.36f)+j;c.t=V(.35f,1.52f,.14f)+j*.4f;c.fov=hoch?42:32;c.roll=.004f*rausch(x*.7f,9);c.ap=.0045f;c.focus=1.70f-.022f*x;return c;}
m4 HANDY=matrix_identity_float4x4;
void licht(const Licht&L,int,float x,double,const Audio&){L(V(-6.2f,3.24f,2.66f),V(0,1.35f,.1f),.03f,.03f,V(1,.85f,.65f)*78000.f);L(V(-2.04f,2.23f,1.05f),V(0,2.23f,1.05f),.49f,.43f,V(1,1,1)*11.4f);L(V(-2.04f,2.03f,0),V(0,2.03f,0),.69f,.30f,V(1,1,1)*6.f);
  L(V(.75f,-.55f,2.15f),V(.40f,1.45f,.25f),.06f,.06f,V(1,.97f,.93f)*84.f); // schwaches Licht vom Fußende: Zeichnung an Schulter und Oberarm, das Gesicht deckt die Fahne in kulisse() ab
  if(getenv("NACHSEHEN"))L(V(2.6f,1.2f,1.6f),V(.4f,1.5f,.1f),.3f,.3f,V(1,1,1)*30.f);
  float a=schirm(x);if(a>.002f){f3 c=mal(HANDY,V(0,0,.0098f*GROSS)),n=HANDY.columns[2].xyz;L(c,c+n,.066f,.032f,V(.50f,.62f,1.f)*(17.f*a));}}
void dinge(Mesh&m,int,float x,double,const Motion&,Phone&ph){ph.c=V(0,0,-9);ph.u=ph.v=V(0,0,0);const float a=schirm(x);HANDY=lagebei(neben().h,x);m4 T=HANDY;for(int s=0;s<3;s++)T.columns[s]*=GROSS;handy(m,T,a>.05f);
  // Kissen dieses Bildes
  float z=std::clamp(x*25,0.f,KIS.size()-1.001f);int i=z;z-=i;std::vector<f3> p(KIS[0].size()),n;for(size_t k=0;k<p.size();k++)p[k]=KIS[i][k]+(KIS[i+1][k]-KIS[i][k])*z;normals(p,KISI,n);uint32_t b=m.v.size();for(size_t k=0;k<p.size();k++)m.v.push_back(mkv(p[k],n[k],f2{0,0},M_PILLOW));for(auto e:KISI)m.i.push_back(b+e);}
// ---- Zimmerstoffe für diese beiden Lagen nachgestellt. Gesucht wird nach den Werten aus dinge.mm und verfall.mm; ändern sie sich dort, bleibt hier alles beim Alten.
void stoffe(){auto gleich=[](float a,float b){return fabsf(a-b)<.0006f;};
  for(MatDef&M:MATS){if(int(M.b.w)==26&&gleich(M.a.x,.115f*1.02f)&&M.c.y==1){M.a=simd_make_float4(1,1,1,.5f);M.b=simd_make_float4(0,0,0,1);M.c=simd_make_float4(0,0,0,0);} // Klebeband auf der Scheibe las sich als Schlauch: weg, darunter liegt der 1,6 mm schmale, verzweigte Sprung
    if(ALLEIN)continue;
    if(int(M.b.w)==4&&gleich(M.a.x,.19f)&&gleich(M.a.w,.45f)){M.a=simd_make_float4(.135f,.121f,.107f,.86f);M.b.x=M.b.y=M.b.z=.022f;}                 // Nachttisch: stumpf, sonst spiegelt er die Lampe streifend in die Kamera
    if(gleich(M.a.x,0)&&gleich(M.a.w,.022f)&&M.b.x>.8f)M={simd_make_float4(.045f,.043f,.040f,.62f),simd_make_float4(.03f,.03f,.03f,0),simd_make_float4(0,0,0,0)};}} // Spiegelscherbe: blind und staubig, der Himmel darin war weiß ausgefressen
// Spuren auf dem Nachttisch: getrocknete Glasringe, ein Aschenbecherrand, Krümel
void kulisse(Mesh&m){const float Z=.0153f;uint32_t sd=77;auto zf=[&]{sd=sd*1664525u+1013904223u;return (sd>>8)/16777216.f;};
  const int RING=neuMat(V(.30f,.275f,.235f),.50f,.035f,0),ASCHE=neuMat(V(.56f,.55f,.53f),.95f,.02f,0),ASCHD=neuMat(V(.07f,.067f,.063f),.95f,.02f,0);
  auto ring=[&](float x,float y,float r,float b,float s,float luecke){const int n=140;for(int k=0;k<n;k++){float w[2];bool weg=false;for(int e=0;e<2;e++){float a=(k+e)*2*M_PI/n;float q=vnoise(V(cosf(a)*2.1f+s,sinf(a)*2.1f,s));w[e]=b*(.35f+1.3f*q);weg=weg||q<luecke;}if(weg)continue;f3 p[4];for(int e=0;e<4;e++){int h=(e==1||e==2);float a=(k+h)*2*M_PI/n,ra=r+(e<2?-.5f:.5f)*w[h]+.0007f*(vnoise(V(a*3,s,2))-.5f);p[e]=V(x+cosf(a)*ra,y+sinf(a)*ra,Z);}
      uint32_t v=m.v.size();for(auto&q:p)m.v.push_back(mkv(q,V(0,0,1),f2{0,0},RING));m.i.insert(m.i.end(),{v,v+1,v+2,v,v+2,v+3});}};
  ring(1.352f,1.672f,.0335f,.0021f,3.f,.30f);ring(1.300f,1.856f,.0345f,.0024f,9.f,.22f);ring(1.327f,1.878f,.0345f,.0016f,15.f,.40f);
  auto flocke=[&](float x,float y,float g){const float a=zf()*6.283f,k1=(zf()-.5f)*.9f,k2=(zf()-.5f)*.9f;const f3 u=V(cosf(a),sinf(a),k1)*g,w=V(-sinf(a),cosf(a),k2)*(g*(.45f+.5f*zf()));const f3 c=V(x,y,Z+.0002f+g*(fabsf(k1)+fabsf(k2)));f3 n=simd_normalize(simd_cross(u,w));uint32_t v=m.v.size();const int M=zf()<.72f?ASCHE:ASCHD;for(f3 q:{c-u-w,c+u-w*.6f,c+u*.7f+w,c-u*.8f+w*.8f})m.v.push_back(mkv(q,n,f2{0,0},M));m.i.insert(m.i.end(),{v,v+1,v+2,v,v+2,v+3});};
  const f2 A=ALLEIN?f2{1.40f,1.60f}:f2{1.372f,1.580f};int da=0;for(int k=0;k<9000&&da<2600;k++){float a=zf()*6.283f,d=vnoise(V(cosf(a)*1.6f+4,sinf(a)*1.6f,5));if(zf()>sstep(.28f,.62f,d))continue;float g=(zf()+zf()+zf()-1.5f)*.0042f;float r=.0410f+fabsf(g)*(zf()<.75f?1:-.6f);flocke(A.x+cosf(a)*r,A.y+sinf(a)*r,.0004f+.0011f*zf()*zf());da++;} // innen scharf, wo der Becher stand, nach außen verstreut
  for(int k=0;k<150;k++){float a=.4f+zf()*1.5f,r=.045f+.075f*zf()*zf();flocke(A.x+cosf(a)*r,A.y+sinf(a)*r,.0003f+.0010f*zf()*zf());}
  {const int FIL=neuMat(V(.40f,.27f,.15f),.8f,.03f,0),PAP=neuMat(V(.70f,.69f,.66f),.85f,.03f,0),GLUT=neuMat(V(.03f,.029f,.028f),.95f,.02f,0); // ausgedrückter Stummel im Ring
    const f3 a=V(A.x-.012f,A.y-.020f,Z+.0040f),d=simd_normalize(V(.42f,.90f,0)),q=V(-d.y,d.x,0),h=V(0,0,1);const float st[7][3]={{0,.0036f,0},{.0005f,.0039f,0},{.021f,.0039f,0},{.0212f,.0039f,1},{.030f,.0038f,1},{.0335f,.0033f,2},{.0365f,.0012f,2}};
    for(int k=0;k<6;k++)for(int e=0;e<16;e++){uint32_t v=m.v.size();for(int c=0;c<4;c++){int i=k+(c==1||c==2),j=e+(c>1);float w=j*2*M_PI/16,kn=1+.10f*sinf(w*3+i)*(i>3);f3 n=q*cosf(w)+h*sinf(w);f3 p=a+d*st[i][0]+n*(st[i][1]*kn)+h*(i>3?-.0004f*(i-3):0.f);p.z=std::max(p.z,Z);m.v.push_back(mkv(p,n,f2{0,0},st[k+(k!=2)][2]<.5f?FIL:st[k+1][2]<1.5f?PAP:GLUT));}m.i.insert(m.i.end(),{v,v+1,v+2,v,v+2,v+3});}
    uint32_t v=m.v.size();m.v.push_back(mkv(a,-d,f2{0,0},FIL));for(int e=0;e<16;e++){float w=e*2*M_PI/16;m.v.push_back(mkv(a+(q*cosf(w)+h*sinf(w))*.0036f,-d,f2{0,0},FIL));}for(int e=0;e<16;e++)m.i.insert(m.i.end(),{v,v+1+e,v+1+(e+1)%16});}
  const int FAHNE=neuMat(V(.02f,.02f,.02f),.95f,.02f,0);auto platte=[&](f3 a,f3 b,f3 c,f3 d){uint32_t v=m.v.size();for(f3 q:{a,b,c,d})m.v.push_back(mkv(q,simd_normalize(simd_cross(b-a,d-a)),f2{0,0},FAHNE));m.i.insert(m.i.end(),{v,v+1,v+2,v,v+2,v+3});};
  if(ALLEIN){ // Zwei Lichtflecken auf der Decke lasen sich als Unterarm mit Bündchen und als langer dünner Arm: Fahnen am Fenster, außerhalb des Bildes
    platte(V(-1.98f,1.80f,1.15f),V(-1.98f,1.95f,1.15f),V(-1.98f,1.95f,1.28f),V(-1.98f,1.80f,1.28f));platte(V(-1.98f,1.95f,1.20f),V(-1.98f,2.03f,1.20f),V(-1.98f,2.03f,1.28f),V(-1.98f,1.95f,1.28f));return;}
  // Lampenlicht auf dem Nachttisch eine Blende zurücknehmen, ohne die Figur zu treffen: im Strahl zum Tisch hängt vor der Scheibe ein Filter (über dem Bildrand).
  // Fünf dünne Folien, unsichtbar für die Kamera; der Schattenstrahl verliert an jeder 12 %.
  const int FOLIE=neuMat(V(1,1,1),.5f,0,1);auto tafel=[&](float x,float y0,float y1,float z0,float z1,int M){uint32_t v=m.v.size();for(f3 q:{V(x,y0,z0),V(x,y1,z0),V(x,y1,z1),V(x,y0,z1)})m.v.push_back(mkv(q,V(1,0,0),f2{0,0},M));m.i.insert(m.i.end(),{v,v+1,v+2,v,v+2,v+3});};
  for(int k=0;k<5;k++)tafel(-1.980f+k*.003f,2.12f,2.56f,1.097f+k*.0012f,1.214f,FOLIE);
  platte(V(.05f,.80f,.95f),V(1.15f,.80f,.95f),V(1.15f,1.75f,.95f),V(.05f,1.75f,.95f));} // über dem Bild: hält das Fußlicht vom Kopf fern
const Lage S{"seite",421.5,bett,kam,licht,stoffe,kulisse,dinge,nullptr,nullptr,true,true,false,true},SN{"seite2",421.5,bett,kam,licht,stoffe,kulisse,dinge,nullptr,nullptr,true,true,false,true};
MELDE(S) static Melder melder3_(&SN);
// ---- Schlussbild von oben: niemand liegt neben ihm, nur sein Schatten
Cam kamA(int,float x,double,bool hoch){Cam c;const float u=sstep(0,6.2f,x);f3 j=V(rausch(x*.8f,1),rausch(x*.8f,2),0)*.0045f;c.p=V(.05f,1.22f,2.66f+.34f*(.6f*x/6.f+.4f*u))+j;c.t=V(.05f,1.224f,0)+j*.7f;c.fov=hoch?44:31;c.roll=.035f-.012f*x/6.f+.003f*rausch(x*.6f,9);c.ap=.0032f;c.focus=c.p.z-.16f;return c;}
void lichtA(const Licht&L,int,float x,double,const Audio&){const float w=1-sstep(2.9f,5.05f,x),k=(.06f+.94f*w*w)*(1+.10f*rausch(x*.9f,21)),h=.30f+.70f*w; /* eine Wolke: am Ende geht das Licht von selbst */L(V(-6.2f,3.55f+.03f*x,3.10f),V(0,1.35f,.1f),.03f,.03f,V(1,.85f,.65f)*(78000.f*k));L(V(-2.04f,2.23f,1.05f),V(0,2.23f,1.05f),.49f,.43f,V(1,1,1)*(9.f*h));L(V(-2.04f,2.03f,0),V(0,2.03f,0),.69f,.30f,V(1,1,1)*(3.5f*h));}
void dingeA(Mesh&m,int,float x,double,const Motion&,Phone&ph){ph.c=V(0,0,-9);ph.u=ph.v=V(0,0,0);m4 T=lagebei(neben().h,x);for(int s=0;s<3;s++)T.columns[s]*=GROSS;handy(m,T,false);
  float z=std::clamp(x*25,0.f,KIS.size()-1.001f);int i=z;z-=i;std::vector<f3> p(KIS[0].size()),n;for(size_t k=0;k<p.size();k++)p[k]=KIS[i][k]+(KIS[i+1][k]-KIS[i][k])*z;normals(p,KISI,n);uint32_t b=m.v.size();for(size_t k=0;k<p.size();k++)m.v.push_back(mkv(p[k],n[k],f2{0,0},M_PILLOW));for(auto e:KISI)m.i.push_back(b+e);}
const Lage S2{"allein",418.5,bett,kamA,lichtA,stoffe,kulisse,dingeA,nullptr,nullptr,true,true,false,true},S2N{"allein2",418.5,bett,kamA,lichtA,stoffe,kulisse,dingeA,nullptr,nullptr,true,true,false,true};
static Melder melder2_(&S2),melder4_(&S2N);
}
