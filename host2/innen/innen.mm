// innen <szene> <bilder> <von s> <schritt s> <ordner> [BxH] [spp]
// Szenen: einstieg rasen leer (Blutbahn) | spalt_weiss spalt_leer (Synapse) | hirn sturm hirn_leer (Röntgen). blut = rasen, synapse = spalt_weiss
#import <Metal/Metal.h>
#import <Foundation/Foundation.h>
#include <simd/simd.h>
#include <vector>
#include <string>
#include <random>
#include <cmath>
#include <algorithm>
typedef simd_float3 f3;static f3 V(float x,float y,float z){return simd_make_float3(x,y,z);}
struct U{float t,amp,eng,matt,fov,R,hell,z0;int mode,n,w,h,spp,seed,va,sub;f3 cp,cx,cy,cz,cv;};
struct RS{float ca,sa,cb,sb,Z,oy,eye;int w,h;};
struct D{float p[3],r,a[3],k,b[3],s,v[3],x;};
typedef std::uniform_real_distribution<float> UD;
static float sst(float a,float b,float x){x=std::clamp((x-a)/(b-a),0.f,1.f);return x*x*(3-2*x);}
static const float BEAT=60.f/172.59f;
static float puls(float t){float b=fmodf(t/BEAT+400,4);float d=(b<2.5f?b:b-2.5f)*BEAT;return expf(-d*5)*(1-expf(-d*22))*1.9f;} // wie im Shader: Schläge 1 und 2,5
static float fluss(float t,float a){static std::vector<float> I;if(I.empty()){I.push_back(0);for(int i=0;i<20000;i++)I.push_back(I.back()+.001f*(puls(i*.001f)-.36f));}int i=std::clamp((int)(t*1000),0,19999);return t+a*(I[i]+(I[i+1]-I[i])*(t*1000-i));}
static f3 bieg(float z){return V(1.5f*sinf(z*.085f),1.1f*sinf(z*.061f+1.3f),z);}
static uint32_t hs(uint32_t x){x^=x>>16;x*=0x7feb352dU;x^=x>>15;x*=0x846ca68bU;x^=x>>16;return x;}
static float h3(int x,int y,int z){return hs((uint32_t)x*73856093u^(uint32_t)y*19349663u^(uint32_t)z*83492791u)/4294967296.f;}
static float vn(f3 p){int i=floorf(p.x),j=floorf(p.y),k=floorf(p.z);f3 f=p-V(i,j,k);f=f*f*(3-2*f);float r=0;for(int c=0;c<8;c++){int a=c&1,b=(c>>1)&1,d=c>>2;r+=(a?f.x:1-f.x)*(b?f.y:1-f.y)*(d?f.z:1-f.z)*h3(i+a,j+b,k+d);}return r;}
static float fbm(f3 p){return vn(p)*.55f+vn(p*2.1f+7)*.28f+vn(p*4.3f+3)*.17f;}
static D mach(f3 p,float r,float k,float s,f3 a){D d{};d.p[0]=p.x;d.p[1]=p.y;d.p[2]=p.z;d.r=r;d.k=k;d.s=s;a=simd_normalize(a);f3 b=simd_normalize(simd_cross(a,V(.31,.83,.47)));d.a[0]=a.x;d.a[1]=a.y;d.a[2]=a.z;d.b[0]=b.x;d.b[1]=b.y;d.b[2]=b.z;return d;}
static f3 P(const D&d){return V(d.p[0],d.p[1],d.p[2]);}static void setz(D&d,f3 p){d.p[0]=p.x;d.p[1]=p.y;d.p[2]=p.z;}
// ---------------------------------------------------------------- Blutbahn
struct Blut{int va;float R,amp,eng,vz,vk,v0;f3 kam;}; // vz Zellen, vk Kristalle, v0 Kamera
static Blut lage(int va,float t){Blut b;b.va=va;if(va==0){b={va,6.6f,.10f,.0f,5.6f,0,4.0f};}else if(va==1){float e=sst(0,7.5f,t);b={va,6.5f-1.25f*e,.62f+.25f*e,.35f+.45f*e,13.5f,12.5f,6.5f};}else b={va,8.2f,.0f,.0f,2.1f,0,1.5f};float z=b.v0*t+3;f3 m=bieg(z);b.kam=m+(va==2?V(-1.6f+.1f*t,.9f,0):V(-2.25f+.20f*sinf(t*.7f),1.55f+.12f*sinf(t*.9f+1),0)*(b.R/6.6f));return b;}
static float rad(const Blut&b,float t,float z){return b.R*(1+.05f*sinf(z*.31f+.6f))-b.amp*puls(t-(z-b.kam.z)*.012f);}
static f3 band(const Blut&b,float t,float z,int c){float x=z-b.kam.z,ph=x*.36f-t*(b.va==1?1.15f:.8f)+c*3.14159f+.6f,R=1.45f*(b.R/6.6f)+.15f*sinf(x*.17f+t*.5f);return bieg(z)+V(R*cosf(ph),R*sinf(ph),0);}
static f3 weg(f3 p,f3 k,float Rp){float dz=(p.z-k.z-.8f)/3.2f;f3 v=p-k;v.z=0;float l=std::max(simd_length(v),1e-3f);float n=sqrtf(l*l+Rp*Rp*expf(-dz*dz));return p+v*(n/l-1);} // macht vor der Linse Platz, ohne zu springen
static f3 frei(f3 p,const Blut&b){float dz=p.z-b.kam.z,w=sst(-2,3,dz)*sst(22,9,dz);if(w<=0)return p;f3 m=bieg(p.z);float h=std::clamp(dz/9,0.f,1.f);f3 a=b.kam+(m-b.kam)*(h*h*(3-2*h));f3 v=p-a;v.z=0;float l=std::max(simd_length(v),1e-3f);return p+v*(sqrtf(l*l+2.1f*2.1f*w)/l-1);} // Blick in die Röhre bleibt frei
static float dick(const D&d,f3 u){float c=u.x*d.a[0]+u.y*d.a[1]+u.z*d.a[2];return d.r*(sqrtf(std::max(0.f,1-c*c))*.93f+fabsf(c)*.36f);}
static std::vector<D> blut(int va,float t){Blut b=lage(va,t);std::vector<D> o;std::mt19937 g(7);UD u(0,1);const float Lz=62,z0=b.kam.z-7;float T=fluss(t,va==1?.55f:va==0?.25f:.1f);int N=va==0?300:va==1?400:46;
  auto wrap=[&](float z){return z0+fmodf(z-z0+4000*Lz,Lz);};
  for(int i=0;i<N;i++){float rn=sqrtf(u(g)),a=u(g)*6.283f,z=u(g)*Lz,s=u(g),w1=u(g)*2-1,w2=u(g)*6.283f,sp=u(g);z=wrap(z+b.vz*(1.05f-.62f*rn*rn+.16f*sp)*T);a+=(va==2?.03f:.10f)*w1*t;f3 p=bieg(z)+V(cosf(a),sinf(a),0)*rn*(rad(b,t,z)-1.05f);
    if(va<2)for(int c=0;c<2;c++){float x=z-b.kam.z,ak=va==1?1:sst(0,.5f,t-1.0f-.75f*c-x/19);f3 v=p-band(b,t,z,c);v.z=0;float l=std::max(simd_length(v),1e-3f);p+=v*(sqrtf(l*l+1.75f*1.75f*ak)/l-1);}
    p=weg(p,b.kam,2.7f);p=frei(p,b);float f=w2+t*w1*(va==1?1.5f:va==0?.8f:.35f);bool st=h3(i,3,9)<.09f;o.push_back(mach(p,.74f+.14f*s,st?5:0,s,V(cosf(f),sinf(f)*.8f,w1*1.2f)));}
  // Zellen schieben sich auseinander statt ineinander zu stecken
  std::vector<f3> v(N);for(int it=0;it<9;it++){std::fill(v.begin(),v.end(),V(0,0,0));for(int i=0;i<N;i++)for(int j=i+1;j<N;j++){f3 d=P(o[j])-P(o[i]);if(fabsf(d.z)>2.2f)continue;float l=simd_length(d);if(l>2.2f||l<1e-4f)continue;f3 e=d/l;float s=dick(o[i],e)+dick(o[j],e)-l;if(s>0){v[i]-=e*s*.30f;v[j]+=e*s*.30f;}}for(int i=0;i<N;i++){f3 p=P(o[i])+v[i],m=bieg(p.z),q=p-m;q.z=0;float l=simd_length(q),R=rad(b,t,p.z)-.78f;if(l>R)p=m+q*(R/l);setz(o[i],p);}}
  for(int i=0;i<N;i++)setz(o[i],weg(P(o[i]),b.kam,1.2f));
  // Charly (weiß) und Mandy (schwarz): zwei ruhige Bänder, die sich im Strom umwinden
  if(va<2)for(int c=0;c<2;c++)for(int i=0,M=va==1?1050:640;i<M;i++){float zz=u(g)*Lz,s=u(g),rr=u(g),a=u(g)*6.283f,q=sqrtf(-2*logf(u(g)*.985f+.015f)),w1=u(g)*2-1,w2=u(g)*6.283f,sp=u(g);float z;
      if(va==1)z=wrap(zz+(b.vk+.5f*(sp-.5f))*T);else{float ta=t-1.0f-.75f*c-2.6f*powf(i/640.f,1.25f);bool aus=ta<0;if(aus)ta=0;z=b.kam.z-6+(11.5f+2*sp)*ta+7*(1-expf(-2.2f*ta));if(aus||z>b.kam.z+54){o.push_back(mach(V(0,0,b.kam.z-40),.001f,1,0,V(1,0,0)));continue;}}
      f3 p=band(b,t,z,c)+V(cosf(a),sinf(a),0)*(.30f*q);p=weg(p,b.kam,1.55f);float r=.075f+.15f*rr+.34f*powf(rr,12);
      for(int j=0;j<N;j++){f3 d=p-P(o[j]);float l=simd_length_squared(d);if(l>1.6f)continue;l=sqrtf(l)+1e-4f;f3 e=d/l;float x=dick(o[j],e)+r*.7f-l;if(x>0)p+=e*x;}
      {float gr=.17f*simd_length(p-b.kam)/(c?1.15f:1.f);if(r>gr){if(getenv("NAH")&&p.z>b.kam.z+.3f)fprintf(stderr,"nah %.2f\n",t);r=gr;}} // Brocken dicht vor der Linse füllen nie das Bild
      float f=w2+t*w1*2.2f;o.push_back(mach(p,c?r*1.15f:r,c?2:1,s,V(cosf(f),sinf(f),w1)));}
  if(va==2){f3 m=b.kam+V(1.55f,-.55f,5.0f+.70f*t);f3 ax=V(.90f,-.40f,0);float s=.62f+.42f*t+.05f*t*t;o.push_back(mach(m-ax*s+V(0,.10f*sinf(t*.6f),.45f*t),.62f,1,.3137f,V(cosf(.4f+t*.28f),.5f,sinf(.4f+t*.28f))));o.push_back(mach(b.kam+V(2.75f+.42f*t,-.55f-.22f*t,4.5f+.75f*t),.72f,2,.7211f,V(sinf(1.f-t*.22f),cosf(1.f-t*.22f),.45f)));}
  return o;}
// ---------------------------------------------------------------- Synapse
static float yOben(float x,float z){float y=7.4f-sqrtf(std::max(1.f,5.9f*5.9f-.25f*(x*x+z*z)));for(int i=0;i<3;i++)y=7.4f-sqrtf(std::max(1.f,5.9f*5.9f-.25f*(x*x+z*z)))-.60f*(fbm(V(x,y,z)*.8f+3)-.5f);return y;}
static float yUnten(float x,float z){float y=-1.35f-.022f*(x*x+z*z);for(int i=0;i<3;i++)y=-1.35f-.022f*(x*x+z*z)+.75f*(fbm(V(x,y,z)*.7f+11)-.5f);return y;}
static std::vector<D> synapse(int va,float t){std::vector<D> o;std::mt19937 g(11);UD u(0,1);std::normal_distribution<float> n;const float GR=1.15f;std::vector<f3> tr,kr;for(int a=-7;a<7;a++)for(int b=-5;b<5;b++){float ty=h3(a,b,5);if(ty>.80f)continue;float x=(a+.5f+.55f*(h3(a,b,6)-.5f))*GR,z=(b+.5f+.55f*(h3(a,b,7)-.5f))*GR;(ty<.48f?tr:kr).push_back(V(x,yOben(x,z),z));}
  float p=puls(t);
  if(va==0){ // Kokain sitzt in den Rückwegen, der Botenstoff staut sich
    for(size_t i=0;i<tr.size();i++){float s=u(g),w=u(g)*6.283f,q=u(g),h=u(g),an=u(g);float ta=q<.55f?9:t-3.0f*(q-.55f)/.45f;f3 z=tr[i]+V(0,-.09f,0);f3 v=V(1.6f*cosf(w),-1.9f+.3f*h,1.0f*sinf(w));float e=ta<0?expf(0.f):expf(-ta*2.6f);f3 c=z+v*e*(ta<0?1-.35f*ta:1);o.push_back(mach(c,.36f+.14f*h,1,s,V(cosf(w+3*e),.35f*(an-.5f),sinf(w+3*e))));if(h>.45f){float w3=w+2.1f;o.push_back(mach(c+V(.13f*cosf(w3),-.03f,.13f*sinf(w3)),.17f+.08f*an,1,an,V(cosf(w3),.4f,sinf(w3)+e)));}}
    std::vector<f3> cl;for(int i=0;i<46;i++){float x=(u(g)*2-1)*6.6f,z=(u(g)*2-1)*3.8f-.3f,h=u(g);float a=yUnten(x,z)+.35f,b=yOben(x,z)-.30f;cl.push_back(V(x,a+(b-a)*powf(h,.7f),z));}
    for(int i=0;i<1500;i++){int c=u(g)*46;float dx=n(g),dy=n(g),dz=n(g),s=u(g),w=u(g)*6.283f,q=u(g),fr=u(g);const f3&k=kr[(int)(u(g)*kr.size())%kr.size()];float tb=q<.30f?-9:(q-.30f)/.70f*4.9f-.2f;float ta=std::max(0.f,t-tb);bool frei=fr<.16f;f3 zi=cl[c]+V(dx,dy*.8f,dz)*(frei?1.2f:.27f);zi.x+=.10f*sinf(t*.8f+c)+.03f*sinf(t*2.1f+w);zi.y+=.08f*sinf(t*1.1f+c*2)+.03f*sinf(t*1.7f+w);zi+=(zi-cl[c])*(.22f*p);zi.y=std::clamp(zi.y,yUnten(zi.x,zi.z)+.08f,yOben(zi.x,zi.z)-.02f);f3 st=k;st.y+=.40f;float e=expf(-ta*1.25f);f3 pos=zi+(st-zi)*e;pos.x=zi.x+(st.x-zi.x)*expf(-powf(ta*.9f,2));pos.z=zi.z+(st.z-zi.z)*expf(-powf(ta*.9f,2));o.push_back(mach(pos,.045f+.060f*s*s+.015f*fr,3,s,V(cosf(w),sinf(w),.3f)));}}
  else{ // MDMA hat die Speicher geleert
    for(int i=0;i<64;i++){float x=(u(g)*2-1)*7.f,z=(u(g)*2-1)*4.2f-.6f,s=u(g),h=u(g),w=u(g)*6.283f;bool ob=i%4==0;float r=.20f+.17f*h;float y=ob?yOben(x,z)-.06f:yUnten(x,z)+.10f+(i%5==0?.5f*expf(-t*.35f-h):0);o.push_back(mach(V(x+.02f*sinf(t*.5f+w),y,z),r,4,s,ob?V(.4f*cosf(w),-1,-.5f):V(.55f*cosf(w),1,-.55f+.3f*sinf(w))));}
    for(int i=0;i<17;i++){float x=(u(g)*2-1)*5.5f,z=(u(g)*2-1)*2.6f-.8f,s=u(g),w=u(g)*6.283f,h=u(g);float a=yUnten(x,z)+.08f,y=a+(.5f+2.1f*h)*expf(-t*(.16f+.12f*s))-.05f*t;o.push_back(mach(V(x+.08f*sinf(t*.6f+w),std::max(y,a),z),.07f+.06f*s,3,s,V(cosf(w),sinf(w),.3f)));}
    for(int i=0;i<16;i++){float x=(u(g)*2-1)*6.f,z=(u(g)*2-1)*3.4f-.6f,s=u(g),h=u(g),w=u(g)*6.283f;o.push_back(mach(V(x,yUnten(x,z)+.13f,z),.16f+.26f*h*h,2,s,V(cosf(w),.8f,sinf(w))));}}
  return o;}
// ---------------------------------------------------------------- Hirn
struct Ast{f3 a,b;float r0,r1,d0,d1,m0,m1;int s,l;};static float DMAX=3;
static std::vector<Ast> baum(){std::vector<Ast> A;std::mt19937 g(5);UD u(0,1);DMAX=0;
  struct K{f3 p;int e;float d;int n;bool w;f3 r;};for(int s=0;s<2;s++){float S=s?1:-1;std::vector<K> k;
    auto weg=[&](int e,std::vector<f3> w,bool wa){if(e>=0)w.insert(w.begin(),k[e].p);int n=w.size();for(int i=0;i+1<n;i++){f3 a=w[std::max(0,i-1)],b=w[i],c=w[i+1],d=w[std::min(n-1,i+2)];int m=std::max(2,(int)(simd_length(c-b)/.016f));for(int j=(e<0?0:1);j<=m;j++){float t=j/(float)m;f3 q=.5f*((2*b)+(c-a)*t+(2*a-5*b+4*c-d)*t*t+(3*b-a-3*c+d)*t*t*t);f3 ri=e<0?V(0,1,0):simd_normalize(q-k[e].p+V(0,1e-6f,0));k.push_back({q,e,e<0?0:k[e].d+simd_length(q-k[e].p),0,wa,ri});e=(int)k.size()-1;}}return e;};
    auto j=[&](float a){return (u(g)-.5f)*a;};
    int hals=weg(-1,{V(S*.36f,-1.30f,-.02f),V(S*.33f,-1.08f,.02f),V(S*.37f,-.90f,.0f)},false);
    int e=weg(hals,{V(S*(.31f+j(.03f)),-.74f,-.06f),V(S*(.35f+j(.02f)),-.60f,-.08f),V(S*.32f,-.47f,-.06f),V(S*.30f,-.375f,-.04f),V(S*.225f,-.335f,.0f),V(S*.150f,-.315f,.05f),V(S*.120f,-.255f,.10f),V(S*.165f,-.205f,.19f),V(S*.205f,-.155f,.21f),V(S*.150f,-.120f,.15f),V(S*.145f,-.070f,.11f)},false);
    // äußere Kopfschlagader, geschlängelt bis unter die Kopfhaut
    int ex=weg(hals,{V(S*.45f,-.78f,.05f),V(S*.50f,-.62f,.10f),V(S*.60f,-.50f,.05f),V(S*.66f,-.33f,.04f),V(S*.70f,-.20f,.02f)},false);weg(ex,{V(S*.745f,-.06f,.0f),V(S*.735f,.05f,-.02f),V(S*.775f,.15f,.0f),V(S*.765f,.24f,.03f),V(S*.785f,.31f,.02f),V(S*.755f,.40f,.0f),V(S*.745f,.47f,.03f)},false);weg(ex,{V(S*.70f,-.09f,.12f),V(S*.665f,.0f,.24f),V(S*.69f,.09f,.30f),V(S*.62f,.18f,.42f),V(S*.61f,.27f,.45f)},false);weg(hals,{V(S*.44f,-.70f,.20f),V(S*.38f,-.60f,.40f),V(S*.45f,-.53f,.52f),V(S*.33f,-.47f,.60f),V(S*.36f,-.40f,.62f)},false);
    int mc=weg(e,{V(S*.24f,-.045f,.12f),V(S*.33f,-.075f,.12f),V(S*.42f,-.035f,.10f)},true);weg(mc,{V(S*.50f,-.02f,.08f),V(S*.525f,.05f,.02f),V(S*.47f,.10f,-.04f),V(S*.53f,.17f,-.10f),V(S*.50f,.25f,-.16f),V(S*.58f,.32f,-.22f)},true);weg(mc,{V(S*.49f,-.08f,.14f),V(S*.545f,-.03f,.18f),V(S*.50f,.05f,.22f),V(S*.56f,.12f,.26f),V(S*.52f,.20f,.32f),V(S*.57f,.29f,.36f)},true);weg(mc,{V(S*.46f,-.12f,.05f),V(S*.55f,-.15f,-.05f),V(S*.60f,-.10f,-.18f)},true);
    int ac=weg(e,{V(S*.09f,-.025f,.16f),V(S*.030f,-.035f,.22f)},true);int mitte=ac;weg(ac,{V(S*.045f,.05f,.32f),V(S*.022f,.14f,.42f),V(S*.060f,.24f,.46f),V(S*.028f,.34f,.42f),V(S*.055f,.45f,.30f),V(S*.030f,.53f,.12f),V(S*.055f,.58f,-.08f)},true);weg(ac,{V(S*.06f,.06f,.42f),V(S*.10f,.17f,.60f),V(S*.06f,.30f,.70f)},true);
    weg(e,{V(S*.13f,-.09f,.0f),V(S*.20f,-.06f,-.12f),V(S*.28f,-.10f,-.26f),V(S*.24f,-.02f,-.42f),V(S*.32f,.06f,-.56f)},true);
    // Zielpunkte in Rinde und Mark, die Äste wachsen dorthin
    std::vector<f3> Q;for(int i=0;i<15000;i++){f3 q=simd_normalize(V(u(g)*2-1,u(g)*2-1,u(g)*2-1));float r=u(g)<.62f?.94f+.05f*u(g):cbrtf(u(g))*.95f;q=q*r*V(.735f,.715f,.88f)+V(0,.18f,-.05f);if(q.x*S<.022f||q.y<(fabsf(q.x)>.25f?-.24f:-.05f))continue;Q.push_back(q);}
    std::vector<int> na(Q.size(),-1);std::vector<float> nd(Q.size(),1e9f);size_t neu=0;const float ST=.0165f;
    for(int it=0;it<260&&Q.size();it++){size_t n0=k.size();
      for(size_t q=0;q<Q.size();q++)for(size_t i=neu;i<n0;i++){if(!k[i].w)continue;float d=simd_length_squared(k[i].p-Q[q]);if(d<nd[q]){nd[q]=d;na[q]=i;}}neu=n0;
      size_t w=0;for(size_t q=0;q<Q.size();q++)if(nd[q]>.026f*.026f){Q[w]=Q[q];na[w]=na[q];nd[w]=nd[q];w++;}Q.resize(w);na.resize(w);nd.resize(w);
      std::vector<f3> dir(n0,V(0,0,0));std::vector<int> cn(n0,0);for(size_t q=0;q<w;q++)if(na[q]>=0&&nd[q]<.45f*.45f){int b=na[q];dir[b]+=simd_normalize(Q[q]-k[b].p);cn[b]++;}
      bool ge=false;for(size_t i=0;i<n0;i++)if(cn[i]&&k[i].n<2){f3 d=dir[i]/cn[i];d=simd_normalize(d+k[i].r*(k[i].n?.10f:.75f)+V(j(1),j(1),j(1))*.55f);k.push_back({k[i].p+d*ST,(int)i,k[i].d+ST,0,true,d});k[i].n++;ge=true;}if(!ge)break;}
    int K0=k.size();std::vector<float> fl(K0,0);std::vector<int> gr(K0,-1),ch(K0,0);for(int i=K0;i-->0;){fl[i]+=1;if(k[i].e>=0){fl[k[i].e]+=fl[i];if(gr[k[i].e]<0||fl[i]>fl[gr[k[i].e]])gr[k[i].e]=i;}}
    // glätten, dann mit weichem Rauschen schlängeln lassen: dünne Äste stärker
    for(int it=0;it<14;it++)for(int i=1;i<K0;i++)if(k[i].e>=0&&gr[i]>=0&&k[i].w)k[i].p=k[i].p*.5f+.25f*(k[k[i].e].p+k[gr[i]].p);
    for(auto&x:k){if(!x.w)continue;float a=sst(1.15f,1.6f,x.d);f3 q=x.p;auto nn=[&](f3 p){return V(vn(p),vn(p+V(31,5,9)),vn(p+V(7,41,3)))-.5f;};f3 d=nn(q*7+V(S*20,0,0))*.060f+nn(q*19+V(S*9,3,0))*.030f;x.p+=d*a;x.p.x=S*std::max(.012f,S*x.p.x);}
    // Weg bis zur Mitte: dort geht das Fremde hinüber
    std::vector<float> dm(K0,1e9f);for(int i=mitte;i>=0;i=k[i].e)dm[i]=k[mitte].d-k[i].d;for(int i=1;i<K0;i++)if(k[i].e>=0&&dm[i]>1e8f)dm[i]=dm[k[i].e]+k[i].d-k[k[i].e].d;for(auto&x:dm)if(x>1e8f)x=5;
    int nc=0;for(int i=0;i<K0;i++){if(k[i].e<0||gr[k[i].e]!=i)ch[i]=++nc;else ch[i]=ch[k[i].e];DMAX=std::max(DMAX,k[i].d);}
    std::vector<int> la(nc+1,-1);auto rr=[&](int i){float f=fl[i];float r=.00155f*powf(f,.30f);if(!k[i].w)r=k[i].d<.40f?.0275f:fl[i]>400?.0215f:.0035f+.0080f*std::min(1.f,fl[i]/110);return std::min(r,.034f);};
    std::vector<float> R(K0);for(int i=0;i<K0;i++)R[i]=rr(i);for(int it=0;it<10;it++)for(int i=1;i<K0;i++)if(k[i].e>=0&&gr[i]>=0)R[i]=.5f*R[i]+.25f*(R[k[i].e]+R[gr[i]]);
    for(int i=0;i<K0;i++)if(k[i].e>=0){int c=ch[i];if(la[c]<0)la[c]=std::clamp((int)((k[i].p.z+.9f)/.6f),0,2)*2+(c&1);A.push_back({k[k[i].e].p,k[i].p,std::min(R[k[i].e],R[i]*1.5f),R[i],k[k[i].e].d,k[i].d,dm[k[i].e],dm[i],s,la[c]});}}
  fprintf(stderr,"Baum: %zu Stücke, längster Weg %.2f\n",A.size(),DMAX);return A;}
static void weich(std::vector<float>&m,int W,int H,float s){int r=ceilf(s*2.6f);if(r<1)return;std::vector<float> k(2*r+1),o(W*H);float q=0;for(int i=-r;i<=r;i++)q+=k[i+r]=expf(-i*i/(2*s*s));for(auto&x:k)x/=q;for(int y=0;y<H;y++)for(int x=0;x<W;x++){float a=0;for(int i=-r;i<=r;i++)a+=k[i+r]*m[y*W+std::clamp(x+i,0,W-1)];o[y*W+x]=a;}for(int y=0;y<H;y++){float*z=&m[y*W];std::fill(z,z+W,0);for(int i=-r;i<=r;i++){const float*p=&o[std::clamp(y+i,0,H-1)*W];float w=k[i+r];for(int x=0;x<W;x++)z[x]+=w*p[x];}}}
static void hirn(const std::vector<Ast>&A,int va,float t,const RS&r,const float*kn,std::vector<float>&o,int nr){int W=r.w,H=r.h;static std::vector<float> m[2][6];for(auto&a:m)for(auto&b:a)b.assign(W*H,0);
  auto pr=[&](f3 p){float x=p.x*r.ca+p.z*r.sa,z=-p.x*r.sa+p.z*r.ca,y=p.y*r.cb-z*r.sb;z=p.y*r.sb+z*r.cb;float f=r.eye/(r.eye-z);return simd_make_float4(W*.5f+x*r.Z*f,H*.5f-(y+r.oy)*r.Z*f,f,z);};
  // Front des Kontrastmittels: bei 1,0 s Hals voll, bei 2,2 s der ganze Baum
  float voll=va==0?(t<1?.05f+1.30f*sst(-.45f,1.15f,t):0):99;if(va==0){float a=.05f+1.30f*sst(-.45f,1.15f,1.f);voll=t<1?.05f+1.30f*sst(-.45f,1.15f,t):a+(DMAX+.5f-a)*powf(std::clamp((t-1)/1.2f,0.f,1.f),1.15f);}
  float aus=va==2?-.55f+(DMAX+.42f)*powf(std::clamp(t/3.4f,0.f,1.f),.85f):-9,F=va==1?-.25f+.52f*std::max(0.f,t-.35f):-9;const float K=2.5f;
  auto kon=[&](float d){float c=1;if(va==0)c=sst(voll,voll-.45f,d);if(va==2)c=.07f+.93f*sst(aus-.25f,aus+.75f,d)*(1-.45f*sst(1.6f,3.4f,t));return c;};
  for(auto&a:A){float c=kon(a.d1);if(c<=.004f)continue;auto p=pr(a.a),q=pr(a.b);auto dr=[&](float d){float w=va==1?.34f:.12f;return 1+w*puls(t-d*.16f)*(va==2?.4f:1.f);};float r0=a.r0*r.Z*p.z*dr(a.d0),r1=a.r1*r.Z*q.z*dr(a.d1);const float mi=.62f*H/720.f;float R=std::max({r0,r1,mi})+1;float tief=.42f+.58f*sst(-.85f,.45f,.5f*(p.w+q.w));
    float f=va==1?sst(F,F-.30f,a.m1+.10f*sinf(a.m1*17+a.l*2)):0; // Anteil des Fremden
    int x0=std::max(0.f,std::min(p.x,q.x)-R),x1=std::min(W-1.f,std::max(p.x,q.x)+R),y0=std::max(0.f,std::min(p.y,q.y)-R),y1=std::min(H-1.f,std::max(p.y,q.y)+R);float*M=m[a.s][a.l].data(),*G=m[1-a.s][a.l].data();float ex=q.x-p.x,ey=q.y-p.y,l=std::max(ex*ex+ey*ey,1e-4f);
    for(int y=y0;y<=y1;y++)for(int x=x0;x<=x1;x++){float h=std::clamp(((x-p.x)*ex+(y-p.y)*ey)/l,0.f,1.f),dx=x-p.x-ex*h,dy=y-p.y-ey*h,rr=r0+(r1-r0)*h,g=dx*dx+dy*dy,rm=std::max(rr,mi);if(g>=rm*rm)continue;float len=sqrtf(rm*rm-g)*std::min(1.f,rr/mi)/r.Z/.030f;float v=c*tief*K*(a.s?.80f:1.f)*powf(len,.72f);int i=y*W+x;if(f<1)M[i]=std::max(M[i],v*(1-f));if(f>0)G[i]=std::max(G[i],v*f);}}
  const float hs=H/720.f;static std::vector<float> s[2],bl[2];for(int c=0;c<2;c++){for(int l=0;l<2;l++)weich(m[c][l],W,H,1.35f*hs);s[c].assign(W*H,0);for(auto&b:m[c])for(int i=0;i<W*H;i++)s[c][i]+=b[i];bl[c]=s[c];weich(bl[c],W,H,15*hs);weich(s[c],W,H,.62f*hs);}
  // Bildpunktrauschen wie beim Bildwandler, leicht weich
  static std::vector<float> no;no.resize(W*H);std::mt19937 g(nr*17+3);std::normal_distribution<float> n;for(auto&x:no)x=n(g);weich(no,W,H,.75f*hs);
  for(int y=0;y<H;y++)for(int x=0;x<W;x++){int i=y*W+x;float X=(x-W*.5f)/(H*.5f),Y=(y-H*.5f)/(H*.5f);float b=.93f*(1-expf(-kn[i]*.36f));b=.010f+.92f*powf(b,1.7f);b*=expf(-s[0][i]-bl[0][i]*.55f);float w=1-expf(-s[1][i]*.95f-bl[1][i]*.30f);b=b*(1-w)+w*.98f;
    // Blende: runder Bildwandler, seitlich eingefahrene Bleilamellen
    float e=sqrtf(X*X+Y*Y),ra=sst(1.235f,1.195f,e)*sst(1.125f,1.10f,fabsf(X+.03f*Y));b*=(.90f+.10f*sst(1.3f,.2f,e));b=.0015f+b*ra;o[i]=std::max(.0008f,b+no[i]*(.002f+.060f*b+.018f*sqrtf(b))*ra);}}
int main(int c,char**v){@autoreleasepool{std::string mo=v[1];if(mo=="blut")mo="rasen";if(mo=="synapse")mo="spalt_weiss";int N=atoi(v[2]);float t0=atof(v[3]),dt=atof(v[4]);std::string ord=v[5];int W=960,H=540,spp=c>7?atoi(v[7]):8;if(c>6)sscanf(v[6],"%dx%d",&W,&H);[[NSFileManager defaultManager]createDirectoryAtPath:@(ord.c_str()) withIntermediateDirectories:YES attributes:nil error:nil];
  int gr=-1,va=0;const char*nm[8]={"einstieg","rasen","leer","spalt_weiss","spalt_leer","hirn","sturm","hirn_leer"};for(int i=0;i<8;i++)if(mo==nm[i]){gr=i<3?0:i<5?1:2;va=i<3?i:i<5?i-3:i-5;}if(gr<0){fprintf(stderr,"unbekannte Szene %s\n",mo.c_str());return 1;}
  auto raus=[&](const float*f,int i,float t){std::vector<uint8_t> o(W*H);std::mt19937 g(i*31+5);std::normal_distribution<float> n;for(int y=0;y<H;y++){float ze=n(g)*(gr<2?.006f:0);for(int x=0;x<W;x++){float a=f[y*W+x];a=a/(1+.28f*a)*1.12f;a=powf(std::max(a,0.f),1/2.0f);if(gr<2){a=std::min(a,1.f);a=.45f*a+.55f*a*a*(3-2*a);}a+=ze+n(g)*(gr==2?.010f:.042f)*(.40f+a);o[y*W+x]=std::clamp(a,0.f,1.f)*255;}}char b[512];snprintf(b,512,"%s/%05d.pgm",ord.c_str(),i);FILE*q=fopen(b,"wb");fprintf(q,"P5 %d %d 255\n",W,H);fwrite(o.data(),1,o.size(),q);fclose(q);};
  id<MTLDevice> d=MTLCreateSystemDefaultDevice();NSError*e=nil;NSString*src=[NSString stringWithContentsOfFile:[[@(v[0]) stringByDeletingLastPathComponent]stringByAppendingPathComponent:@"innen.metal"] encoding:NSUTF8StringEncoding error:&e];id<MTLLibrary> lb=[d newLibraryWithSource:src options:nil error:&e];if(!lb){fprintf(stderr,"%s\n",e.localizedDescription.UTF8String);return 1;}id<MTLComputePipelineState> ps=[d newComputePipelineStateWithFunction:[lb newFunctionWithName:gr==2?@"schaedel":@"innen"] error:&e];id<MTLCommandQueue> Q=[d newCommandQueue];id<MTLBuffer> ob=[d newBufferWithLength:W*H*4 options:MTLResourceStorageModeShared];
  auto lauf=[&](const void*u,size_t n,id<MTLBuffer> db){id<MTLCommandBuffer> cb=[Q commandBuffer];id<MTLComputeCommandEncoder> en=[cb computeCommandEncoder];[en setComputePipelineState:ps];[en setBytes:u length:n atIndex:0];if(db)[en setBuffer:db offset:0 atIndex:1];[en setBuffer:ob offset:0 atIndex:2];[en dispatchThreads:MTLSizeMake(W,H,1) threadsPerThreadgroup:MTLSizeMake(16,16,1)];[en endEncoding];[cb commit];[cb waitUntilCompleted];if(cb.error){fprintf(stderr,"%s\n",cb.error.localizedDescription.UTF8String);exit(1);}};
  if(gr==2){auto A=baum();std::vector<float> o(W*H);for(int i=0;i<N;i++)@autoreleasepool{float t=t0+i*dt;float an=va==0?-.10f+.012f*t:va==1?-.07f+.058f*t:.10f-.015f*t,ni=.03f;RS r{cosf(an),sinf(an),cosf(ni),sinf(ni),H*.5f*.965f,.0f,7.f,W,H};lauf(&r,sizeof r,nil);hirn(A,va,t,r,(float*)ob.contents,o,i);raus(o.data(),i,t);}return 0;}
  const float VS=gr==0?(va==0?.11f:va==1?.18f:.3f):.30f; // Belichtung: Anteil der Bildzeit
  for(int i=0;i<N;i++)@autoreleasepool{memset(ob.contents,0,W*H*4);{float t=t0+i*dt,t2=t+VS*dt;U u{};u.t=t;u.mode=gr;u.va=va;u.w=W;u.h=H;u.spp=spp;u.sub=1;u.seed=(i%64)*64;u.hell=1;f3 vor,p,auf=V(.12f,1,0);std::vector<D> o,o2;
      if(!gr){Blut b=lage(va,t);p=b.kam;u.cv=lage(va,t2).kam-p;f3 zi=bieg(p.z+9.5f)+V(.35f,-.30f,0);vor=simd_normalize(zi-p);u.fov=.56f;u.R=b.R;u.amp=b.amp;u.eng=b.eng;u.z0=p.z;u.matt=va==2;u.hell=va==2?2.1f:1.65f;o=blut(va,t);o2=blut(va,t2);}
      else{float a=(va?-.30f:.35f)+.022f*t;float ab=11.6f-.16f*t;p=V(ab*sinf(a),-.10f+(va?.35f:0),-ab*cosf(a));vor=simd_normalize(V(0,.22f,0)-p);u.fov=.30f;u.hell=va?1.35f:1.55f;o=synapse(va,t);o2=synapse(va,t2);}
      for(size_t k=0;k<o.size();k++)for(int j=0;j<3;j++){float v=o2[k].p[j]-o[k].p[j];o[k].v[j]=fabsf(v)<3?v:0;}
      std::sort(o.begin(),o.end(),[&](const D&x,const D&y){return simd_length_squared(P(x)-p)<simd_length_squared(P(y)-p);});
      u.cp=p;u.cz=vor;u.cx=simd_normalize(simd_cross(auf,vor));u.cy=simd_cross(vor,u.cx);u.n=o.size();lauf(&u,sizeof u,[d newBufferWithBytes:o.data() length:o.size()*sizeof(D) options:MTLResourceStorageModeShared]);}
    raus((float*)ob.contents,i,t0+i*dt);}
  }return 0;}
