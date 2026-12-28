// LAGE=spiegel, Einstellungen 47 und 48: Klo in einem Club in Ostlondon. Alter Spiegel auf dem Spülkasten, darauf eine Line.
// Weißes Pulver = Charly, schwarze Kristalle = Mandy. Der Bass weckt sie, sie verflechten sich, der Schein zieht sie ein. 48: von oben, der Spiegel springt.
// Wahrer Maßstab: alles ist in Millimetern beschrieben und wird erst beim Schreiben in Meter umgerechnet. Spiegeloberseite z=0.
// Örtliche Achsen der Line: s längs (Ende bei -36, dort hört der Schein auf), w quer (+ = von der Kamera weg), z hoch.
#include "common.h"
#include "lage.h"
#include <CoreGraphics/CoreGraphics.h>
#include <ImageIO/ImageIO.h>
#include <functional>
#include <cstring>
#include <cstdlib>
namespace{
constexpr float MM=1e-3f,TAU=6.2831853f,PI=3.14159265f;
constexpr float DREH=.105f;                                             // die Line liegt 6 Grad schräg auf dem Spiegel
const float SD=sinf(DREH),CD=cosf(DREH);
f3 dreh(f3 q){return V(q.x*SD+q.y*CD,q.x*CD-q.y*SD,q.z);}                // Richtung: Line -> Raum
f3 welt(f3 q){return dreh(q)*MM;}
uint32_t mi(uint32_t x){x^=x>>16;x*=0x7feb352dU;x^=x>>15;x*=0x846ca68bU;x^=x>>16;return x;}
float n1(float a,float b=0,float c=0){return vnoise(V(a+300.f,b+300.f,c+300.f));}
float ns(float a,float b=0,float c=0){return 2*n1(a,b,c)-1;}
f3 lerp3(f3 a,f3 b,float t){return a+(b-a)*t;}

// ---------- Takt
double T0=-1e9;Audio TON;                                               // T0: Songzeit am Beginn von Einstellung 47
double schlag(double t){return (t-DROP)/BEAT;}
float pulsZeit(double t){return (float)(fmod(schlag(t)+1000,2.0)*BEAT);} // s seit dem letzten Puls (jeder zweite Schlag)
int pulsNr(double t){return (int)floor((schlag(t)+1000)*.5);}
float puls(double t,float ab){float u=pulsZeit(t);return sstep(0,.03f,u)*expf(-u*ab);}
float bass(double t){return sat(TON.subAt((float)t)*1.6f);}
float laut(float x){return sstep(.22f,1.0f,x)*sat(.30f*bass(T0+x)+.85f*puls(T0+x,4.2f)+.12f);}

// ---------- Umriss des Spiegels, mm in Raumachsen
constexpr int NU=900;struct Umriss{f2 a[NU],o[NU];float tief[NU];}UM;    // a: Glasrand, o: Rand der Oberseite (Abplatzer), tief: Tiefe der Bruchfläche
float radius(float th){float c=cosf(th),s=sinf(th);auto k=[&](float nx,float ny,float d){float q=nx*c+ny*s;return q>1e-3f?d/q:1e9f;};
  float r=std::min({k(1,.012f,44.5f),k(-1,.02f,44.2f),k(.01f,1,59.3f),k(-.015f,-1,59.0f)});
  float e1=k(.74f,.67f,66.5f),b=k(-.72f,-.69f,49.5f);r=std::min(r,e1);    // stumpfe Ecke hinten, abgebrochene Ecke vorn rechts
  if(b<r+2){r=std::min(r,b+1.5f*ns(th*9,3)+.55f*ns(th*31,7));}
  return r+.10f*ns(th*40,1);}
void umriss(){for(int i=0;i<NU;i++){float th=TAU*i/NU;float r=radius(th);UM.a[i]=f2{r*cosf(th),r*sinf(th)};}
  std::vector<float> d(NU,0);Rng r(77);auto muschel=[&](int m,float br,float ti){f2 c=UM.a[m];for(int i=0;i<NU;i++){float q=simd_length(UM.a[i]-c)/br;if(q<1){d[i]=std::max(d[i],ti*sqrtf(1-q*q));}}};
  for(int k=0;k<95;k++){float a=powf(r.u(),2.2f);muschel(r.next()%NU,.7f+4.2f*a*r.r(.6f,1.2f),.22f+1.9f*a);}
  for(int i=0;i<NU;i++){f2 p=UM.a[(i+NU-2)%NU],q=UM.a[(i+2)%NU];f2 n=simd_normalize(f2{-(q.y-p.y),q.x-p.x});float w=.28f+d[i]+.10f*ns(i*.7f,5);UM.o[i]=UM.a[i]+n*w;UM.tief[i]=std::min(2.7f,.22f+1.05f*d[i]+.15f*n1(i*.4f,9));}}
bool innen(f2 p,float rand=0){float r=simd_length(p);return r<radius(atan2f(p.y,p.x))-rand;}

// ---------- Bildtafel 8192 x 4096. Spiegel: 0,0 4096x3072. Porzellan: 4096,0 4096x3072. Darunter: Film/blind/Schmutz, Schein, Klo
constexpr int TW=8192,TH=4096;constexpr float SX=126,SY=96;              // Spiegelblatt: 126 mm (Raum-y) x 96 mm (Raum-x)
constexpr float PX=360,PY=270;                                           // Porzellanblatt
struct Rect{int x,y,w,h;};constexpr Rect R_FILM{0,3072,1365,1024},R_SCHEIN{1400,3072,2048,1024},R_TUER{3500,3072,1366,720},R_WAND{4900,3072,252,330},R_HELL{5300,3072,32,32};
f2 tafel(const Rect&r,float u,float v){return f2{(r.x+.5f+u*(r.w-1))/TW,(r.y+.5f+v*(r.h-1))/TH};}
f2 uvSpiegel(f2 p){return f2{(p.y+SX/2)/SX*.5f,(p.x+SY/2)/SY*.75f};}
struct Blatt{int w,h;std::vector<uint8_t> px;CGContextRef c;Blatt(int W,int H,float g=0):w(W),h(H),px((size_t)W*H,(uint8_t)(g*255)){CGColorSpaceRef s=CGColorSpaceCreateDeviceGray();c=CGBitmapContextCreate(px.data(),W,H,8,W,s,kCGImageAlphaNone);CGColorSpaceRelease(s);CGContextTranslateCTM(c,0,H);CGContextScaleCTM(c,1,-1);CGContextSetLineCap(c,kCGLineCapRound);CGContextSetLineJoin(c,kCGLineJoinRound);}
  ~Blatt(){CGContextRelease(c);}Blatt(const Blatt&)=delete;
  void zug(const std::vector<f2>&p,float b,float g,float a=1){if(p.size()<2)return;CGContextSetGrayStrokeColor(c,g,a);CGContextSetLineWidth(c,b);CGContextBeginPath(c);CGContextMoveToPoint(c,p[0].x,p[0].y);for(size_t k=1;k<p.size();k++)CGContextAddLineToPoint(c,p[k].x,p[k].y);CGContextStrokePath(c);}
  float at(int x,int y)const{return px[(size_t)std::clamp(y,0,h-1)*w+std::clamp(x,0,w-1)]/255.f;}};
std::vector<uint8_t> bildGrau(const char*pfad,int&w,int&h){CFURLRef u=CFURLCreateFromFileSystemRepresentation(nullptr,(const UInt8*)pfad,strlen(pfad),false);CGImageSourceRef q=CGImageSourceCreateWithURL(u,nullptr);CFRelease(u);w=h=0;if(!q)return {};CGImageRef im=CGImageSourceCreateImageAtIndex(q,0,nullptr);CFRelease(q);if(!im)return {};w=CGImageGetWidth(im);h=CGImageGetHeight(im);std::vector<uint8_t> px((size_t)w*h);CGColorSpaceRef s=CGColorSpaceCreateDeviceGray();CGContextRef c=CGBitmapContextCreate(px.data(),w,h,8,w,s,kCGImageAlphaNone);CGContextDrawImage(c,CGRectMake(0,0,w,h),im);CGContextRelease(c);CGColorSpaceRelease(s);CGImageRelease(im);return px;}
// Mitte der weißen Spur, damit Schleier und Körner zusammenpassen
float mitteW(float s){return 4.7f+.75f*ns(s*.10f,1);}
float mitteM(float s){return -4.9f+.8f*ns(s*.12f,21);}
struct Wisch{f2 c;float r,b,a0,a1,k;};                                   // Wischspur: Bogen um c mit Halbmesser r, halbe Breite b
const Wisch WI[]={{f2{-70,20},62,6.5f,-.95f,.75f,.80f},{f2{40,-95},70,5.5f,1.35f,2.75f,.75f},{f2{95,30},78,7.5f,2.5f,3.75f,.85f},{f2{-20,110},66,5.f,-2.5f,-1.2f,.6f},{f2{10,-10},38,4.f,.2f,1.5f,.5f}};
Img bild(){Img im{TW,TH,std::vector<uint8_t>((size_t)TW*TH*4,0)};auto px=[&](int x,int y){return &im.px[((size_t)y*TW+x)*4];};umriss();
  { // Spiegel: Kratzer
    const int W=4096,H=3072;const float S=W/SX;Blatt cx(W,H,.5f),cy(W,H,.5f),de(W,H,0);Rng r(11);auto P=[&](f2 q){return f2{(q.y+SX/2)*S,(q.x+SY/2)*S};};
    auto kratz=[&](f2 q,float an,float L,float bie,float br,float st){std::vector<f2> p;int n=std::max(2,(int)(L/2.5f));float a=an;for(int k=0;k<=n;k++){p.push_back(P(q));if(k){float c2=cosf(2*a)*.5f+.5f,s2=sinf(2*a)*.5f+.5f;std::vector<f2> t{p[k-1],p[k]};cx.zug(t,br+2.6f,c2);cy.zug(t,br+2.6f,s2);}a+=bie*L/n;q+=f2{cosf(a),sinf(a)}*(L/n);}
      // Ansatz und Ende laufen aus
      for(size_t k=1;k<p.size();k++){float u=(k-.5f)/(p.size()-1);std::vector<f2> t{p[k-1],p[k]};de.zug(t,br,1,st*(.35f+.65f*sinf(PI*u))*r.r(.6f,1.1f));}};
    for(int k=0;k<1500;k++)kratz(f2{r.r(-47,47),r.r(-62,62)},r.r(0,PI),r.r(3,26)*r.r(.4f,1),r.n()*.012f,1.0f,r.r(.04f,.20f));          // feines Netz
    // Klinge und Karte: Bündel kurzer Schnitte quer zur Line, dazu längs geschoben
    for(int g=0;g<46;g++){f2 c{r.r(-26,26),r.r(-45,45)};float an=(r.u()<.68f?.0f:1.45f)+r.n()*.20f;int m=5+r.next()%11;for(int k=0;k<m;k++)kratz(c+f2{r.n()*3.f,r.n()*4.5f},an+r.n()*.07f,r.r(6,19),r.n()*.004f,r.r(.9f,1.7f),r.r(.16f,.62f));}
    for(int k=0;k<70;k++)kratz(f2{r.r(-44,44),r.r(-58,58)},r.r(0,PI),r.r(14,70),r.n()*.007f,r.r(1.1f,2.4f),r.r(.25f,.75f));              // tiefe, lange
    for(int k=0;k<260;k++){float a=r.r(0,TAU);kratz(f2{r.r(-40,40),r.r(-55,55)},a,r.r(8,30),(r.u()<.5?-1:1)*r.r(.03f,.09f),1.0f,r.r(.05f,.18f));} // gewischt, Bögen
    pfor(H,[&](size_t y){float X=(y+.5f)/S-SY/2;for(int x=0;x<W;x++){float Y=(x+.5f)/S-SX/2;uint8_t*o=px(x,y);o[0]=cx.px[y*W+x];o[1]=cy.px[y*W+x];o[2]=de.px[y*W+x];
        // Puderschleier
        float h=.0025f+.026f*powf(fbm(V(X*.055f+9,Y*.055f+9,3),4)*1.15f,2.2f);float s=X*SD+Y*CD,w=X*CD-Y*SD;
        float dl=fabsf(w)-5.f;h+=.022f*expf(-std::max(0.f,dl)*.16f)*sstep(48,34,fabsf(s))*(.4f+n1(X*.5f,Y*.5f,2));                          // rund um die Spur dichter
        float zieh=n1(w*3.1f,s*.10f,4)*.6f+n1(w*8.f,s*.2f,8)*.4f;h+=sstep(39,33,fabsf(s+.6f*ns(w*2)))*(.17f*expf(-powf((w-mitteW(s))/2.5f,2))+.06f*expf(-powf((w-mitteM(s))/2.2f,2)))*sstep(.36f,.72f,zieh); // was die Karte liegen lässt
        for(auto&q:WI){f2 d=f2{X,Y}-q.c;float R=simd_length(d),a=atan2f(d.y,d.x);float e=(R-q.r)/q.b;if(fabsf(e)>1.4f)continue;float la=sstep(q.a0,q.a0+.10f,a)*sstep(q.a1,q.a1-.16f,a);if(la<=0)continue;float st=n1(e*7.f,a*2.f,q.r)*.6f+n1(e*21.f,a*3.f,q.r)*.4f;h*=1-la*q.k*sstep(1.05f,.85f,fabsf(e))*sstep(.25f,.55f,st);h+=la*.07f*expf(-powf((fabsf(e)-1.02f)/.07f,2))*n1(a*30,q.r);}
        float k=h31(x,(int)y,5),k2=n1(X*9,Y*9,1),k3=n1(X*21,Y*21,7);h*=.30f+.9f*k2*k2*2.f*(.4f+1.2f*k3);h*=.35f+1.3f*k*k*1.6f;
        o[3]=sat(h)*255;}});}
  { // Film (Fett, Fingerabdrücke), blinde Stellen, Schmutz
    const Rect R=R_FILM;struct Fi{f2 c;float an,a,b,st;int art;};const Fi F[]={{f2{-26,31},.5f,7.5f,10,.75f,0},{f2{-31,12},.8f,7,9.5f,.6f,1},{f2{27,-38},2.2f,8,10.5f,.7f,1},{f2{30,24},-.4f,7.2f,10,.55f,0},{f2{-12,-49},1.3f,8,10,.6f,0},{f2{-33,-12},1.1f,7,9,.45f,0}};
    pfor(R.h,[&](size_t j){float X=(j+.5f)/R.h*SY-SY/2;for(int i=0;i<R.w;i++){float Y=(i+.5f)/R.w*SX-SX/2;f2 p{X,Y};float f=.02f+.20f*sstep(.44f,.74f,fbm(V(X*.045f+40,Y*.045f+4,9),4));
        for(auto&q:F){f2 d=p-q.c;f2 e{d.x*cosf(q.an)+d.y*sinf(q.an),d.y*cosf(q.an)-d.x*sinf(q.an)};float ell=simd_length(f2{e.x/q.a,e.y/q.b});if(ell>1.15f)continue;e+=f2{ns(e.x*.16f,e.y*.16f,q.st*9),ns(e.x*.16f,e.y*.16f,q.st*9+4)}*1.5f;
          float ph=q.art==0?simd_length(f2{e.x,e.y*.72f-1.2f}):(e.y<0?fabsf(e.x)*1.05f:simd_length(f2{e.x,e.y*.8f}))+.18f*e.y;float ri=sstep(-.15f,.45f,sinf(TAU*ph/.50f));float fl=sstep(.30f,.62f,fbm(V(e.x*.35f+7,e.y*.35f+7,q.st*20),3));f=std::max(f,f*.5f+q.st*ri*fl*sstep(1.08f,.80f,ell));}
        float dr=radius(atan2f(Y,X))-simd_length(p);float t=fbm(V(X*.085f+3,Y*.085f+70,1),4),t2=fbm(V(X*.5f+3,Y*.5f+7,6),3);float bl=sstep(.0f,.10f,(t*1.45f-.42f)*.9f-dr/26.f+.10f*(t2-.5f));bl=std::max(bl,sstep(1.3f,.3f,dr+1.1f*(t2-.4f)));
        float pu=sstep(.655f,.70f,fbm(V(X*.62f+.35f*Y+30,Y*.62f-.35f*X+30,12),5))*sstep(.40f,.58f,t);bl=std::max(bl,pu);bl*=.55f+.45f*sstep(.30f,.45f,t2)+.0f;float sc=.22f*sstep(.62f,.80f,n1(X*.9f,Y*.9f,33))*sstep(6,.5f,dr)+.10f*sstep(.70f,.86f,n1(X*2.2f,Y*2.2f,3));
        uint8_t*o=px(R.x+i,R.y+j);o[0]=sat(f)*255;o[1]=sat(bl)*255;o[2]=sat(sc)*255;o[3]=255;}});}
  { // Porzellan des Spülkastens: Haarrisse mit Dreck, Filzstift, Eingeritztes, Brandflecken
    const int W=4096,H=3072;const float S=W/PX;Blatt st(W,H,0),ri(W,H,0);Rng r(5);auto P=[&](f2 q){return f2{(q.y+PX/2)*S,(q.x+PY/2)*S};}; // q: Raum-x, Raum-y in mm
    auto linie=[&](Blatt&b,std::vector<f2> q,float br,float a){for(auto&k:q)k=P(k);b.zug(q,br*S,1,a);};
    // Zeichen: erfundene Kürzel aus Schwüngen, wie im Vorbeigehen hingeschmiert
    auto tag=[&](f2 c,float gr,float an,float br,float a,Blatt&b,int n){f2 u{sinf(an),cosf(an)},v{cosf(an),-sinf(an)};float x=0;std::vector<f2> z;f2 q{0,0};for(int k=0;k<n;k++){float hh=r.r(.5f,1.2f)*gr,ww=r.r(.28f,.6f)*gr;int art=r.next()%4;for(int j=0;j<=10;j++){float t=j/10.f;if(art==0)q=f2{x+ww*t,hh*(t<.5f?2*t:2-2*t)};else if(art==1)q=f2{x+ww*.5f-ww*.5f*cosf(TAU*t),hh*.5f*(1+sinf(TAU*t-1.57f))};else if(art==2)q=f2{x+ww*(t+.35f*sinf(TAU*t)),hh*(.5f+.5f*sinf(TAU*t*1.5f))};else q=f2{x+ww*t*.8f,hh*(1-t)};z.push_back(c+u*q.x+v*q.y);}x+=ww*.85f;}linie(b,z,br,a);
      std::vector<f2> un;for(int j=0;j<=8;j++)un.push_back(c+u*(x*j/8.f*1.15f)+v*(-.25f*gr+.12f*gr*sinf(j*1.1f)));if(r.u()<.6f)linie(b,un,br,a);};
    for(int k=0;k<34;k++){f2 c{r.r(-125,110),r.r(-170,160)};tag(c,r.r(7,24),r.n()*.35f,r.r(.9f,3.2f),r.r(.55f,.95f),st,3+r.next()%5);}
    tag(f2{66,-70},30,.05f,5.6f,.96f,st,5);tag(f2{66,16},28,-.08f,4.8f,.96f,st,4);tag(f2{-100,-40},30,.1f,5.0f,.95f,st,5);tag(f2{58,-28},15,.12f,2.4f,.95f,st,6);tag(f2{62,48},11,-.1f,1.5f,.9f,st,5);tag(f2{-84,-62},14,.2f,2.0f,.9f,st,5);tag(f2{-62,18},9,.05f,1.0f,.8f,st,6);
    {f2 c{-70,-45};std::vector<f2> z;for(int j=0;j<=30;j++){float t=TAU*j/30;z.push_back(c+f2{13*cosf(t)-5*cosf(2*t)-2*cosf(3*t)-cosf(4*t),16*powf(sinf(t),3)}*.55f);}linie(ri,z,.45f,.95f);linie(ri,{c+f2{7,-12},c+f2{-6,11}},.4f,.9f);} // eingeritztes Herz, durchgestrichen
    for(int k=0;k<26;k++){f2 c{r.r(-120,100),r.r(-165,165)};if(k<9)tag(c,r.r(5,14),r.n()*.4f,.35f,.9f,ri,3+r.next()%3);else{float a=r.r(0,TAU),L=r.r(10,60);linie(ri,{c,c+f2{cosf(a),sinf(a)}*L},r.r(.12f,.35f),r.r(.4f,.9f));}}
    struct Br{f2 c;float a,l;};std::vector<Br> br;for(int k=0;k<11;k++)br.push_back({f2{r.r(-95,95),r.r(-150,150)},r.r(0,PI),r.r(3,13)});br.push_back({f2{60,6},.4f,9});br.push_back({f2{-58,-36},1.9f,8});
    pfor(H,[&](size_t y){float X=(y+.5f)/S-PY/2;for(int x=0;x<W;x++){float Y=(x+.5f)/S-PX/2;float t=fbm(V(X*.018f+20,Y*.018f+20,2),5),t2=fbm(V(X*.12f,Y*.12f,9),4);float a=.40f*(.62f+.55f*t);
        a*=1-.55f*sstep(.50f,.74f,fbm(V(X*.035f+5,Y*.035f+50,7),5));                                                                   // Ränder von Schmutzwasser
        float ring=fabsf(fbm(V(X*.02f+90,Y*.02f+9,3),3)-.47f);a*=1-.30f*sstep(.012f,.0f,ring);
        // Haarrisse: Abstand zur Zellgrenze
        {float gx=X/7.5f+.5f*ns(X*.15f,Y*.15f,1),gy=Y/7.5f+.5f*ns(X*.15f,Y*.15f,8);int ix=floorf(gx),iy=floorf(gy);float m1=9,m2=9;for(int b=-1;b<=1;b++)for(int c=-1;c<=1;c++){float ux=ix+b+.15f+.7f*h31(ix+b,iy+c,1)-gx,uy=iy+c+.15f+.7f*h31(ix+b,iy+c,2)-gy;float q=ux*ux+uy*uy;if(q<m1){m2=m1;m1=q;}else m2=std::min(m2,q);}float d=sqrtf(m2)-sqrtf(m1);a*=1-.62f*sstep(.045f,.0f,d)*sstep(.38f,.60f,n1(X*.05f,Y*.05f,4));}
        for(auto&q:br){f2 d=f2{X,Y}-q.c;float u=d.x*cosf(q.a)+d.y*sinf(q.a),v=d.y*cosf(q.a)-d.x*sinf(q.a);u=std::max(0.f,fabsf(u)-q.l*.5f);float e=sqrtf(u*u+v*v)+1.1f*ns(X*.6f,Y*.6f,2);a*=1-.93f*sstep(4.2f,2.0f,e)*(.8f+.2f*t2)-.0f;a*=1-.40f*sstep(9.f,3.f,e);}
        a*=1-.93f*st.px[y*W+x]/255.f*(.62f+.5f*sstep(.30f,.5f,t2));a*=1-.78f*ri.px[y*W+x]/255.f;a*=.86f+.28f*t2;a*=1-.65f*sstep(.70f,.78f,n1(X*.9f,Y*.9f,5))*sstep(.45f,.6f,t2);
        // Dreck im Winkel unter dem Spiegelrand
        float dr=simd_length(f2{X,Y})-radius(atan2f(Y,X));a*=1-.55f*expf(-powf(std::max(0.f,dr)/2.6f,2))*(.5f+t2);uint8_t q=sqrtf(sat(a))*255;uint8_t*o=px(W+x,y);o[0]=o[1]=o[2]=q;o[3]=255;}});}
  { // Schein: Papier mit erfundenen Guillochen. Keine Zahl, kein Kopf, kein Wort
    const Rect R=R_SCHEIN;Blatt g(R.w,R.h,.80f);const float W=R.w,H=R.h;auto welle=[&](float x0,float x1,float y0,float A,float B,float f1,float f2_,float ph,float br,float gr,float a){std::vector<f2> p;for(float x=x0;x<=x1;x+=4)p.push_back(f2{x,y0+A*sinf(x*f1+ph)+B*sinf(x*f2_+ph*2.3f)});g.zug(p,br,gr,a);};
    // Außen sichtbar ist nur das obere Drittel (die letzte Windung). Ein Bildpunkt ist längs 0,033 und quer 0,063 mm, darum sind Kreise hier Ellipsen
    auto feld=[&](float x0,float x1,float t){CGContextSetGrayFillColor(g.c,t,1);CGContextFillRect(g.c,CGRectMake(x0,0,x1-x0,H));};feld(250,700,.60f);feld(930,1010,.42f);feld(1010,1420,.70f);feld(1560,1900,.52f);
    for(int k=0;k<190;k++)for(int c=0;c<2;c++)welle(0,W,k*H/189,c?-11:11,4,c?.026f:.021f,.0071f,k*.16f*(c?1:-1),1.1f,.30f,.62f);                 // zwei feine Wellenscharen, die sich kreuzen
    auto ros=[&](f2 c,float r0,float r1,int za,int m,float gr){for(int k=0;k<m;k++){std::vector<f2> p;float ph=TAU*k/m/za;for(int j=0;j<=900;j++){float t=TAU*j/900;float q=.5f*(r0+r1)+.5f*(r1-r0)*sinf(za*(t+ph)+.6f*sinf(3*t));p.push_back(c+f2{1.9f*cosf(t),sinf(t)}*q);}g.zug(p,1.9f,gr,.9f);}};
    for(float y0:{0.f,342.f,684.f}){ros(f2{480,y0+150},44,122,16,7,.12f);ros(f2{480,y0+150},12,48,9,5,.10f);ros(f2{1215,y0+215},30,96,12,7,.16f);ros(f2{1730,y0+130},40,118,18,8,.10f);ros(f2{820,y0+60},12,40,8,5,.18f);ros(f2{820,y0+240},12,40,8,5,.18f);}
    for(float x0:{95.f,735.f,1455.f})for(int k=0;k<9;k++){std::vector<f2> p;for(float y=0;y<=H;y+=3)p.push_back(f2{x0+48+44*sinf(y*.062f+k*TAU/9)*(.72f+.28f*sinf(y*.0155f)),y});g.zug(p,1.8f,.14f,.9f);}       // geflochtene Bänder rund um die Rolle
    for(float x:{78.f,84.f,206.f,212.f,718.f,846.f,1440.f,1566.f}){std::vector<f2> p{f2{x,0},f2{x,H}};g.zug(p,2.6f,.12f,.9f);}for(int k=0;k<64;k++){std::vector<f2> p{f2{1022+k*6.2f,0},f2{1022+k*6.2f,H}};g.zug(p,k%8<5?2.2f:.9f,.24f,.45f);}
    pfor(R.h,[&](size_t y){for(int x=0;x<R.w;x++){float a=g.px[y*R.w+x]/255.f;float t=fbm(V(x*.006f,y*.006f,4),4),f=n1(x*.35f,y*.35f,2);a*=.72f+.50f*t;a*=.90f+.2f*f;float kn=fabsf(ns(x*.004f+2*n1(x*.002f,y*.004f,8),y*.011f,3));a*=1-.45f*sstep(.05f,.0f,kn);a*=1-.35f*sstep(.55f,.75f,fbm(V(x*.004f+30,y*.012f,6),4));float ra=std::min({(float)x,(float)y,W-x,H-y});a*=.70f+.30f*sstep(0,40,ra+20*ns(x*.03f,y*.03f));uint8_t*o=px(R.x+x,R.y+y);o[0]=o[1]=o[2]=sqrtf(sat(a*.86f))*255;o[3]=255;}});}
  auto klo=[&](const char*n,int x0,int y0,const Rect&R,float k,float mitte,f2 lm,f2 lr,float hell,float dunkel){int w,h;auto g=bildGrau(daten(n).c_str(),w,h);if(g.empty()){fprintf(stderr,"%s fehlt\n",n);return;}for(int y=0;y<R.h;y++)for(int x=0;x<R.w;x++){float c=g[(size_t)std::min(h-1,y0+y)*w+std::min(w-1,x0+x)]/255.f;c=k*powf(c,mitte);{f2 d=f2{(x+.5f)/R.w,(y+.5f)/R.h}-lm;float l=simd_dot(d,lr),q=simd_length(d-lr*std::clamp(l,-.42f,.42f));c=(.42f+1.15f*c)*sqrtf((dunkel+hell*expf(-q*q/.030f)+hell*.35f*expf(-q*q/.14f))/1.7f);}uint8_t*o=px(R.x+x,R.y+y);o[0]=o[1]=o[2]=sat(c)*255;o[3]=255;}};
  for(int y=0;y<R_HELL.h;y++)for(int x=0;x<R_HELL.w;x++){uint8_t*o=px(R_HELL.x+x,R_HELL.y+y);o[0]=o[1]=o[2]=205;o[3]=255;}
  klo("klo_tuer.png",0,0,R_TUER,1.1f,1.1f,f2{.50f,.62f},simd_normalize(f2{.52f,-.80f}),.085f,.010f);klo("klo_kabinen.png",770,20,R_WAND,1.1f,1.0f,f2{.50f,.56f},simd_normalize(f2{1,-.17f}),.135f,.009f);                                         // von den Kabinen nur die beschmierte Wand, ohne Menschen
  if(const char*q=getenv("TAFEL")){FILE*f=fopen(q,"wb");if(f){fwrite(im.px.data(),1,im.px.size(),f);fclose(f);}}
  return im;}

// ---------- Schein: Ort der Öffnung in Line-Achsen (mm) und Richtung ins Rohr
constexpr float R_IN=2.55f,R_AUS=3.55f,ROHR=68,NEIG=.66f,SEIT=.42f;const f3 ACHSE=V(cosf(NEIG)*cosf(SEIT),cosf(NEIG)*sinf(SEIT),sinf(NEIG));
constexpr float SAUG0=3.76f,SAUG1=5.40f;
float scheinS(float x){float u=(x-SAUG0)/(SAUG1-SAUG0);u=std::clamp(u,-.2f,1.2f);return mixf(39.5f,-39.f,u+.022f*sinf(u*9.4f));}
float scheinWann(float s){float a=SAUG0-.3f,b=SAUG1+.3f;for(int k=0;k<18;k++){float m=.5f*(a+b);if(scheinS(m)>s)a=m;else b=m;}return a;}
f3 oeffnung(float x){float u=std::clamp(x,SAUG0,SAUG1);f3 o=V(scheinS(u),.35f*ns(u*2.1f,4)+.2f*sinf(u*11),R_AUS*cosf(NEIG)+.55f+.25f*n1(u*5.f,2));float h=mixf(95,0,sstep(3.28f,SAUG0,x))+(x>SAUG1+.15f?2300*powf(x-SAUG1-.15f,1.65f):0.f);return o+ACHSE*h+V(0,0,x>SAUG1+.15f?90*(x-SAUG1-.15f):0);}

// ---------- Körner
struct Korn{f3 h;float s,rho,phi;float x1,x2;f3 ruh;uint32_t id;int32_t kl;uint8_t c,art;f2 ziel;float ab,dau;bool liegt=false;}; // h: Ort in der Spur, x1: hebt ab, x2: verschluckt (<0: bleibt liegen bei ruh). c 1 schwarz. art 0 Spur, 1 Staub, 2 Häufchen, 3 Springer: verlässt die Spur bei ab, landet nach dau bei ziel in der Klangfigur
struct Klump{Korn k;float r;};
std::vector<Korn> KO;std::vector<Klump> KL;std::vector<f2> WEG;int SCHR=0;size_t NSTAUB=0,STAUB0=0;constexpr float TAKTCHEN=.0869f,GEFF=620; // verlangsamte Schwerkraft wie bei Zeitlupe, mm/s²
float hoehe(int c,float s,float w){float wc=c?mitteM(s):mitteW(s);float b=c?2.15f+.9f*ns(s*.21f,31)+.6f*ns(s*.8f,33):2.75f+.55f*ns(s*.19f,7)+.42f*ns(s*.75f,9);float u=fabsf(w-wc)/std::max(b,.4f);if(u>=1)return 0;
  float pr=powf(1-powf(u,w>wc&&!c?2.6f:1.7f),.78f);float e=sstep(36.4f,32.f,fabsf(s)+1.6f*ns(w*.7f,s*.1f,c));if(e<=0)return 0;float h0=c?.95f+.5f*ns(s*.27f,41):1.62f+.42f*ns(s*.27f,43);
  float kr=.34f*ns(s*1.25f,w*1.25f,c)+.20f*ns(s*3.1f,w*3.1f,c+5);float f=s/3.3f+.5f*ns(s*.2f,60);int z=floorf(f);float sk=(f-z)-.3f-.4f*h31(z,c,3);kr-=.42f*h31(z,c,8)*expf(-powf(sk*3.3f/.26f+.8f*ns(w*.8f,z),2)); // Kerben der Karte
  if(c)kr+=.35f*ns(s*.9f,w*.9f,77)-.12f;return std::max(0.f,(h0*pr+kr*std::min(1.f,pr*1.6f))*e);}
// Klangfigur: Wertefeld auf dem Spiegel (Raum-mm), Körner sammeln sich, wo es null ist
float psi(f2 p){float wx=6.5f*ns(p.x*.035f,p.y*.035f,1),wy=6.5f*ns(p.x*.035f,p.y*.035f,6);float X=(p.y+wy)/60,Y=(p.x+wx)/45;return cosf(12.6f*X+.6f)*cosf(8.3f*Y-.3f)-.85f*cosf(8.1f*X-.5f)*cosf(13.4f*Y+.4f)+.55f*ns(p.x*.085f,p.y*.085f,3)+.30f*ns(p.x*.21f,p.y*.21f,5);}
float regung(f2 p){return .25f+1.05f*sstep(.30f,.66f,n1(p.x*.05f+11,p.y*.05f,8));} // nicht überall schwingt das Glas gleich stark

constexpr float LAM=13.f;
// Ort eines Korns der Spur, bevor der Schein es holt. Alles in Line-Achsen, mm.
f3 ort(const Korn&k,float x){Rng r(k.id*2+1);float r1=r.u(),r2=r.u(),r3=r.u(),r4=r.u();const int c=k.c;const double t=T0+x;const float s0=k.h.x;f3 P=k.h;
  float L=laut(x);
  if(k.art==2){return P;}
  // Aufbruch: jedes Stück der Spur hat seine eigene Verspätung, darin wieder Finger, die vorauseilen
  float ph=k.phi;float del=.50f*n1(s0*.30f,c*7.f)+.34f*n1(s0*1.25f,ph*1.1f,c*5.f)+.16f*r1;float e=sstep(0,1,(x-1.72f-del)/.95f),ez=sstep(0,1,(x-1.66f-del*.85f)/.55f);
  bool rest=r2<.045f;if(rest){e=ez=0;}
  const float pz=pulsZeit(t);const int pn=pulsNr(t);
  if(e<1){ // Hüpfer auf der Spur: die oberste Lage springt
    float ob=rest?1:sstep(.6f,1.f,k.rho)*sat(P.z*2);float dau=.12f+.16f*r3;float u=(pz-.10f*r4)/dau;if(h31(k.id,pn,3)<.34f*L*ob+(rest?.35f*L:0)&&u>0&&u<1){float hh=(.35f+3.0f*powf(h31(k.id,pn,5),3))*(.4f+.6f*bass(t));P.z+=4*hh*u*(1-u)*(1-e);P.x+=(h31(k.id,pn,7)-.5f)*1.1f*u*(1-u)*4;P.y+=(h31(k.id,pn,9)-.5f)*1.1f*u*(1-u)*4;}
    P.z+=.05f*L*h31(k.id,(int)(x*25),1);}
  if(rest){P.z=k.s;if(x>1.7f)P.y=mixf(P.y,P.y*.25f+3*(r3-.5f),sstep(1.7f,3.2f,x));}
  float sig=c?-1.f:1.f;
  // Strang: Mitte läuft vom Haufen zur gemeinsamen Achse und windet sich um sie
  float s1=s0+e*(1.5f*ns(s0*.42f,c*9.f,x*.35f)+.5f*ns(s0*1.7f,c*4.f,x*.6f));
  float th=TAU*s1/LAM+3.0f*(x-2.2f)+c*PI+1.0f*ns(s1*.13f,x*.45f)+.35f*ns(s1*.5f,c*3.f+x*.5f);
  float Rh=(1.92f+.50f*ns(s1*.20f,x*.5f,2))*(1+.25f*puls(t,5));float rs=(c?1.00f:.98f)*(.48f+.95f*n1(s1*.72f,c*8.f,x*.45f)+.28f*n1(s1*2.3f,c*2.f,x));
  float zc=rs+Rh+.25f+.5f*L+.5f*n1(s1*.17f,x*.7f,9);
  if(e>0||ez>0){float wc=c?mitteM(s0):mitteW(s0);f3 q=V(s0,wc,0);
    float aw=mixf(wc,.0f,e)+e*Rh*cosf(th),az=e*(zc+Rh*sinf(th));float bug=ez*(1-e)*(1.9f+1.8f*n1(s0*.55f,c*3.f,4)+1.1f*n1(s0*1.9f,c*6.f,x))*4*(.25f+.75f*e*(1-e)*4)*.32f; // richten sich auf, bevor sie laufen
    f3 off0=V(0,P.y-wc,P.z);float rr=rs*k.rho*(r3<.10f?1+1.1f*r4*r4:1);f3 off1=V(0,rr*cosf(ph),rr*sinf(ph));P=V(s1,aw,az+bug*(.35f+.65f*sat(k.h.z/1.4f)))+lerp3(off0,off1,e);(void)q;
    // Unruhe: feiner Staub löst sich, Fäden fransen aus
    float un=e*(.16f+.75f*r4*r4*r4);P.x+=un*2*ns(P.x*.8f+3,P.y*.8f,x*1.4f);P.y+=un*2*ns(P.x*.8f,P.y*.8f+9,x*1.4f+5);P.z+=un*2*ns(P.x*.8f+7,P.z*.8f,x*1.4f+11);}
  // Spitzen auf den Pulsen, gegen den anderen gerichtet, solange sie noch getrennt sind
  if(!rest&&x>1.55f){float f=s1/1.75f+c*.5f;int z=floorf(f);for(int j=-1;j<=1;j++){int zz=z+j;float sc=(zz+.2f+.6f*h31(zz,c,21))*1.75f-c*.875f;if(h31(zz,pn,40+c)<.30f)continue;float pc=PI*(.12f+.76f*h31(zz,pn/2,50+c));pc=mixf(c?.42f:PI-.42f,pc,.35f+.65f*e);float dp=ph-pc;dp-=TAU*floorf(dp/TAU+.5f);float q=sqrtf(powf((s1-sc)/.62f,2)+powf(dp/.72f,2));if(q<1){float env=sstep(0,.05f,pz)*expf(-pz*3.3f)*sstep(1.55f,1.95f,x);float H=(1.5f+3.6f*h31(zz,pn,60+c))*(.45f+.55f*sat(bass(t)*1.3f))*env;float a=H*powf(1-q,1.35f)*(.35f+.65f*k.rho)*(r1*.5f+.5f);P.y+=a*cosf(pc);P.z+=a*sinf(pc);float zu=sat(1-q*1.2f)*env;P.x=mixf(P.x,sc,.55f*zu);}}}
  // Einzelne fallen heraus und springen beim nächsten Puls zurück
  if(!rest&&r2>.955f&&e>.6f){float u=pz-.05f-.25f*r3;if(u>0){float v=26*(r4-.5f);P.y+=v*u;P.z+=(14*r1)*u-.5f*GEFF*u*u;float zu=sstep(.58f,.69f,pz);P.z=std::max(P.z,k.s);P.z+=(1.2f+3*zu)*zu*sstep(0,.1f,u);}}
  (void)sig;P.z=std::max(P.z,k.s*1.1f);return P;}
// Staub: vorher ausgerechneter Weg von Hüpfer zu Hüpfer
f3 staubOrt(size_t i,const Korn&k,float x){size_t j=i-STAUB0;float f=std::max(0.f,x)/TAKTCHEN;int a=std::min((int)f,SCHR-1);float u=std::min(1.f,f-a);f2 A=WEG[j*(SCHR+1)+a],B=WEG[j*(SCHR+1)+a+1];float d=simd_length(B-A);float st=.25f*h31(k.id,a,2);float v=sat((u-st)/.75f);f2 p=A+(B-A)*v;float L=laut((a+.5f)*TAKTCHEN);
  float z=4*v*(1-v)*(d*.42f+(h31(k.id,a,4)<.4f*L?.9f*L*powf(h31(k.id,a,6),3):0));if(f>=SCHR){z=0;double t=T0+x;float q=(pulsZeit(t)-.06f*h31(k.id,1,2))/.17f;if(q>0&&q<1&&h31(k.id,pulsNr(t),8)<.5f)z=4*q*(1-q)*(.9f*powf(h31(k.id,pulsNr(t),9),2));}
  return V(p.x*SD+p.y*CD,p.x*CD-p.y*SD,k.s*1.05f+z);} // Raum -> Line
f3 springOrt(const Korn&k,float x){double t=T0+x;if(x<k.ab){f3 P=k.h;P.z+=.05f*laut(x)*h31(k.id,(int)(x*25),1);return P;}float u=(x-k.ab)/k.dau;f3 Z=V(k.ziel.x,k.ziel.y,k.s*1.05f);if(u<1){f3 P=lerp3(k.h,Z,u);float d=simd_length(Z-k.h);P.z+=4*u*(1-u)*(.9f+.085f*d+2.6f*powf(h31(k.id,4,4),2.5f));return P;}
  float q=(pulsZeit(t)-.05f*h31(k.id,1,2))/.16f;float pr=.55f*(1-.8f*sstep(3.6f,4.2f,x));if(q>0&&q<1&&h31(k.id,pulsNr(t),8)<pr)Z.z+=4*q*(1-q)*1.3f*powf(h31(k.id,pulsNr(t),9),2);return Z;}
f3 lage0(size_t i,const Korn&k,float x){return k.art==1?staubOrt(i,k,x):k.art==3?springOrt(k,x):ort(k,x);}
// Sog: Luft strömt auf die Öffnung zu, das Korn wird mitgerissen. Schritt für Schritt vom Abheben bis x. Liefert true, wenn es im Rohr verschwunden ist
f3 wurf(const Korn&k){return k.liegt?V(-14+95*powf(h31(k.id,1,61),2.f),46*(h31(k.id,2,61)-.5f),24*h31(k.id,3,61)):V(0,0,0);} // Anstoß für liegen gebliebene Körner
constexpr float SOGZEIT=1.6f; // so lange wird ein Korn höchstens verfolgt
bool sog(const Korn&k,f3&P,f3&v,float von,float bis,float*wann=nullptr){const float dt=.004f;Rng r(k.id*5+3);float tau=mixf(.010f,.030f,sat(k.s/.35f))*r.r(.7f,1.4f),V0=r.r(170,250);
  for(float x=von;x<bis;x+=dt){float h=std::min(dt,bis-x);f3 O=oeffnung(x+h),q=P-O;float zug=k.liegt?0.f:1-sstep(SAUG1+.10f,SAUG1+.19f,x);float ax=simd_dot(q,ACHSE);f3 ra=q-ACHSE*ax;float rr=simd_length(ra)+1e-5f;f3 u;const float LI=R_IN-.12f;
    if((ax>-.7f&&rr<LI)||(ax>.3f&&rr<.5f*(LI+R_AUS)+.2f)){zug=std::max(zug,ax>-.2f?1.f:0.f);u=ACHSE*(V0*1.35f)-ra*14.f;if(ax>13||(ax>.2f&&x>SAUG1+.11f)){if(wann)*wann=x;return true;}}
    else{bool aussen=ax>-.35f&&rr>LI;f3 z=aussen?O-ACHSE*1.1f+ra*((R_AUS+.45f)/rr):O-ACHSE*1.0f+ra*(std::min(rr,R_IN*.55f)/rr);f3 d=z-P;float D=simd_length(d)+1e-4f;float sp=V0/(1+powf(D/3.0f,1.75f));if(aussen)sp=std::max(sp*.6f,70.f);u=d/D*sp;
      f3 w=V(ns(P.x*.5f,P.y*.5f,x*9+k.id%7),ns(P.y*.5f,P.z*.5f,x*9+k.id%5),ns(P.z*.5f,P.x*.5f,x*9));u+=w*sp*.28f;}
    v+=(u*zug-v)*(1-expf(-h/(zug>.5f?tau:.10f)));v.z-=GEFF*h;P+=v*h;
    // Rohrwand: nichts geht durchs Papier
    q=P-O;ax=simd_dot(q,ACHSE);ra=q-ACHSE*ax;rr=simd_length(ra)+1e-5f;f3 e=ra/rr;if(ax>-.75f&&ax<ROHR){if(ax<.4f&&rr>=LI&&rr<R_AUS+.25f){P-=ACHSE*(ax+.75f);v-=ACHSE*std::max(0.f,simd_dot(v,ACHSE));v-=e*30.f*h*60.f;}else if(ax>=.4f){if(rr>LI&&rr<.5f*(LI+R_AUS)+.2f){P+=e*(LI-rr);}else if(rr>=.5f*(LI+R_AUS)+.2f&&rr<R_AUS+.4f)P+=e*(R_AUS+.4f-rr);}}
    float bo=k.s*1.05f;if(P.z<bo){P.z=bo;if(v.z<0)v.z*=-.25f;float g=sqrtf(v.x*v.x+v.y*v.y);if(g<34){float b=expf(-h/.055f);v.x*=b;v.y*=b;}}}
  return false;}
float VERLAUF=0;
void bauen(double t0){if(fabs(t0-T0)<.002)return;T0=t0;KO.clear();KL.clear();const int CH=96;
  const int NW=430000,NS=100000,ND=46000,NSP=90000,NKL=430;std::vector<std::vector<Korn>> T(CH);
  pfor(CH,[&](size_t ch){Rng r(9000+ch*31);auto&O=T[ch];auto fuell=[&](int c,int n){int da=0;while(da<n){float s=r.r(-37,37),w=(c?-4.9f:4.7f)+r.r(-4.4f,4.4f);float H=hoehe(c,s,w);if(H<.03f||r.u()*(c?1.9f:2.5f)>H+.08f)continue;Korn k{};k.c=c;k.art=0;k.kl=-1;float g=r.u();
        if(!c)k.s=g<.62f?r.r(.026f,.046f):g<.95f?r.r(.045f,.070f):r.r(.07f,.125f);else k.s=g<.70f?r.r(.030f,.062f):g<.94f?r.r(.065f,.13f):g<.992f?r.r(.13f,.21f):r.r(.20f,.30f);if(c)k.s=std::min(k.s,mixf(.30f,.085f,sstep(-8,6,s))); // vorn keine großen Kristalle: ihr Glanz würde zur runden Scheibe
        float z=r.u()<.66f?H-fabsf(r.n())*(.10f+k.s):H*r.u();k.h=V(s,w,std::max(z,k.s*.9f));float wc=c?mitteM(s):mitteW(s);float u=(w-wc)/2.7f,v=2*k.h.z/(c?1.5f:2.1f)-1;k.rho=std::min(1.f,sqrtf(u*u+v*v)+.10f*r.n());k.rho=std::max(.03f,mixf(k.rho,sqrtf(r.u()),.35f));k.phi=atan2f(v,u)+.25f*r.n();k.id=r.next();O.push_back(k);da++;}};fuell(0,NW/CH);fuell(1,NS/CH);
      float p1=2*BEAT-pulsZeit(T0+.001);if(p1<.35f)p1+=2*BEAT;for(int da=0,v=0;da<NSP/CH&&v<NSP;v++){int c=r.u()<.15f;float s=r.r(-36,36),w=(c?-4.9f:4.7f)+r.r(-3,3);float H=hoehe(c,s,w);if(H<.25f)continue;float a=r.r(0,TAU),D=2.5f+21*powf(r.u(),1.25f);f2 q{s+cosf(a)*D,w+sinf(a)*D};f2 p{q.x*SD+q.y*CD,q.x*CD-q.y*SD};if(r.u()>regung(p)*.9f)continue; // Ziel: nächste Knotenlinie der Klangfigur
        for(int j=0;j<7;j++){const float h=.3f;float z=psi(p),gx=(psi(p+f2{h,0})-z)/h,gy=(psi(p+f2{0,h})-z)/h,g=gx*gx+gy*gy+4e-4f;f2 sch=f2{gx,gy}*(-.8f*z/g);float L=simd_length(sch);if(L>2.2f)sch*=2.2f/L;p+=sch;}p+=f2{r.n(),r.n()}*(.30f+1.25f*powf(n1(p.x*.16f,p.y*.16f,14),2)+1.9f*powf(r.u(),3));if(n1(p.x*.34f,p.y*.34f,31)<.30f+.18f*r.u())continue;if(!innen(p,.8f))continue;q=f2{p.x*SD+p.y*CD,p.x*CD-p.y*SD};if(fabsf(q.x)<37&&(hoehe(0,q.x,q.y)>0||hoehe(1,q.x,q.y)>0))continue;
        Korn k{};k.c=c;k.art=3;k.kl=-1;k.s=r.u()<.93f?r.r(.016f,.042f):r.r(.042f,.085f);k.h=V(s,w,std::max(k.s,H-.06f*r.u()));k.id=r.next();k.ziel=q;float e=r.u();k.ab=(e<.36f?p1:e<.48f?p1+(float)BEAT:p1+2*(float)BEAT)+.055f*fabsf(r.n());float d=simd_length(q-f2{s,w});k.dau=.13f+.011f*d+.05f*r.u();O.push_back(k);da++;}
      for(int k=0;k<9000/CH;k++){float a=r.r(0,TAU),q=4.3f*sqrtf(r.u())*(1+.25f*ns(a*1.3f,8));float H=std::max(.05f,2.1f*powf(1-q/5.4f,1.2f)*(.75f+.5f*n1(q*cosf(a)*1.6f,q*sinf(a)*1.6f,5)));Korn z{};z.c=0;z.art=2;z.kl=-1;z.s=r.u()<.9f?r.r(.035f,.075f):r.r(.08f,.14f);z.h=V(41.5f+q*cosf(a),3.5f+q*sinf(a),std::max(z.s,H-fabsf(r.n())*.12f));z.id=r.next();O.push_back(z);}});
  for(auto&o:T)KO.insert(KO.end(),o.begin(),o.end());
  // Klümpchen: feste Brocken aus vielen feinen Körnern, bewegen sich als Ganzes
  {Rng r(4242);for(int i=0;i<NKL;i++){Klump K{};float a=powf(r.u(),2.6f);K.r=.13f+.50f*a;Korn&k=K.k;k.c=0;k.s=K.r*.82f;k.kl=-1;k.id=r.next();bool auf=r.u()<.72f;for(int v=0;v<60;v++){float s=r.r(-36,36);float vor=sstep(-6,12,s);if(r.u()<vor*(auf?.45f:.97f))continue;float w=auf?4.7f+r.r(-3,3):std::max(1.2f,6.2f+r.n()*3.2f);float H=hoehe(0,s,w);if(auf&&H<.5f)continue;if(!auf&&(H>.05f||hoehe(1,s,w)>.1f))continue;K.r*=1-.52f*vor;k.s=K.r*.82f;k.h=V(s,w,H+K.r*(auf?mixf(.05f,-.25f,vor):.62f));break;} // vorn liegt alles in der Unschärfe: dort nur kleine, eingebettete Krümel, sonst werden sie zu runden Scheiben
     k.rho=r.r(.5f,1.05f);k.phi=r.r(0,TAU);KL.push_back(K);}
   for(int i=0;i<(int)KL.size();i++){float R=KL[i].r;int n=(int)(720*powf(R/.5f,2));f3 pn[11];float ph[11];for(int j=0;j<11;j++){pn[j]=simd_normalize(r.dir()*V(1,1,1.25f));ph[j]=r.r(.52f,1.0f);}for(int j=0;j<n;j++){f3 d=r.dir();float b=1.35f;for(int q=0;q<11;q++){float c=simd_dot(d,pn[q]);if(c>.05f)b=std::min(b,ph[q]/c);} // gebrochener Brocken: Schnitt aus Ebenen, darauf Krümel
      b=R*(b*(.90f+.22f*vnoise(d*3.1f+V(i*3.f+50,50,50)))+.20f*vnoise(d*7.f+V(i*3.f+50,90,50))-.08f)*(1-.20f*r.u()*r.u());Korn k{};k.c=0;k.art=0;k.kl=i;k.h=d*b;k.s=r.u()<.8f?r.r(.030f,.055f):r.r(.055f,.09f);k.id=r.next();KO.push_back(k);}}}
  // Staub auf der ganzen Fläche: Wege bis zur Klangfigur
  STAUB0=KO.size();SCHR=(int)ceilf(2.05f/TAKTCHEN);{std::vector<Korn> S(ND);WEG.assign((size_t)ND*(SCHR+1),f2{0,0});std::vector<float> Lk(SCHR);for(int j=0;j<SCHR;j++)Lk[j]=laut((j+.5f)*TAKTCHEN);
    pfor(CH,[&](size_t ch){Rng r(77000+ch*13);for(size_t i=ND*ch/CH;i<ND*(ch+1)/CH;i++){f2 p;float w,s;for(;;){p=f2{r.r(-44,44),r.r(-59,59)};if(!innen(p,1.2f))continue;s=p.x*SD+p.y*CD;w=p.x*CD-p.y*SD;float d=std::max(0.f,fabsf(w)-5.f)+std::max(0.f,fabsf(s)-36);if(r.u()<.09f+.91f*expf(-d*.15f))break;}
        Korn&k=S[i];k=Korn{};k.art=1;k.kl=-1;k.c=w<-1.5f&&r.u()<.42f*expf(-fabsf(w+4.9f)*.16f);k.s=k.c?r.r(.020f,.055f):r.u()<.86f?r.r(.014f,.030f):r.r(.030f,.060f);k.id=r.next();f2*Q=&WEG[i*(SCHR+1)];Q[0]=p;float tr=r.u()<.22f?r.r(.05f,.35f):r.r(.45f,1.25f);
        for(int j=0;j<SCHR;j++){float L=Lk[j]*tr*regung(p);const float h=.4f;float v=psi(p),gx=(psi(p+f2{h,0})-v)/h,gy=(psi(p+f2{0,h})-v)/h;float g=sqrtf(gx*gx+gy*gy)+.02f;float d=v/g;float str=std::min(1.f,fabsf(d)/3.2f);float a=r.r(0,TAU),st=L*(.32f+1.15f*str)*r.u();f2 z=-f2{gx,gy}/g*(std::clamp(d,-2.4f,2.4f)*.62f*L*r.u());f2 n=p+z+f2{cosf(a),sinf(a)}*st;if(innen(n,.8f))p=n;Q[j+1]=p;}}});NSTAUB=ND;KO.insert(KO.end(),S.begin(),S.end());}
  // Wann hebt welches Korn ab, wo endet es?
  auto plan=[&](size_t i,Korn&k,bool klump){Rng r(k.id*7+11);f3 P=lage0(i,k,SAUG0);float reich=2.4f+3.4f*r.u()+5.5f*powf(n1(P.x*.8f,k.phi*1.3f,k.c*7.f),2)+(r.u()<.14f?5.f*r.u():0)-3.2f*k.s;float w=fabsf(P.y);k.x1=99;k.x2=99;k.ruh=P;
    if(k.art==1||k.art==3){if(w>9.5f+2.f*r.n()){return;}if(w>7&&r.u()<.35f)return;reich-=.18f*w;}
    else if(k.art==0&&!klump&&r.u()<.110f*powf(n1(P.x*.55f,k.c*9.f+P.y*.3f,17),2.2f)){k.liegt=true;reich=r.r(.2f,2.4f);} // entkommt dem Sog, fällt herunter und rollt aus
    if(k.art==2)reich+=1.5f;
    float s=P.x;for(int j=0;j<3;j++){k.x1=std::max(SAUG0-.10f,scheinWann(s+reich));s=lage0(i,k,k.x1).x;}f3 p=lage0(i,k,k.x1),v=wurf(k);float wann=0;if(sog(k,p,v,k.x1,k.x1+SOGZEIT,&wann))k.x2=wann;else{k.x2=-1;k.ruh=p;}};
  for(auto&q:KL)plan(0,q.k,true);pfor(CH*2,[&](size_t ch){for(size_t i=KO.size()*ch/(CH*2);i<KO.size()*(ch+1)/(CH*2);i++)if(KO[i].kl<0)plan(i,KO[i],false);});
  if(getenv("PRUEF")){int n[4]={0,0,0,0};int m=0;for(auto&k:KO)if(k.kl<0&&k.x2<0&&k.ruh.z>1){n[k.art]++;if(m++%997==0){f3 O=oeffnung(k.x1+SOGZEIT),q=k.ruh-O;float ax=simd_dot(q,ACHSE);fprintf(stderr,"art %d x1 %.2f h %.1f %.1f %.1f ruh %.1f %.1f %.1f ax %.1f rr %.1f s %.3f\n",k.art,k.x1,k.h.x,k.h.y,k.h.z,k.ruh.x,k.ruh.y,k.ruh.z,ax,simd_length(q-ACHSE*ax),k.s);}}fprintf(stderr,"in der Luft: %d %d %d\n",n[0],n[1],n[2]);}
  size_t weg=0,bl=0,frei=0;for(auto&k:KO)if(k.kl<0){if(k.x2<0)bl++;else if(k.x2<90)weg++;else frei++;}fprintf(stderr,"Körner %zu, Klümpchen %zu: eingesogen %zu, bleiben zurück %zu, unberührt %zu\n",KO.size(),KL.size(),weg,bl,frei);}

// ---------- Zittern des Spiegels: kleine Drehung (ax, ay) und Hub, Raum-mm
struct Wackel{float ax=0,ay=0,dz=0;f3 p(f3 q)const{return V(q.x+ay*q.z,q.y-ax*q.z,q.z+dz+ax*q.y-ay*q.x);}f3 n(f3 q)const{return simd_normalize(V(q.x+ay*q.z,q.y-ax*q.z,q.z+ax*q.y-ay*q.x));}};
Wackel wackel(int s,float x,double t){Wackel w;float L=s==47?laut(x):.35f*puls(t,5)+.10f*bass(t);if(s==47)L=std::max(L,.12f*sstep(0,.5f,x));float a=(float)(t*TAU*8.6);w.ax=L*(.0075f*sinf(a)+.0022f*ns((float)t*13,1));w.ay=L*(.0080f*sinf(a*1.31f+1)+.0022f*ns((float)t*13,7));w.dz=L*.05f*sinf(a*1.7f);
  if(s==48&&x>1.2f){float u=x-1.2f;w.ax+=.010f*expf(-u*9)*sinf(u*60);w.ay+=.008f*expf(-u*9)*sinf(u*52+1);}return w;}

// ---------- Werkstoffe und feste Dinge
int W_GLAS,W_SILBER,W_RAND,W_BRUCH,W_PORZ,W_SCHEIN,W_KLO,W_KOPF,W_CHROM,W_TROPF,W_SPRUNG;
void material(){if(!TON.load("../Mandy & Charly Mastered.wav"))fprintf(stderr,"spiegel: WAV fehlt, nur Pulse\n");
  auto film=[&](int m){MATS[m-16].c=simd_make_float4(0,.75f,(R_FILM.w/(float)TW)/.5f,(R_FILM.h/(float)TH)/.75f);};
  W_GLAS=neuMat(V(.93f,.95f,.94f),.05f,.045f,6);film(W_GLAS);W_SILBER=neuMat(V(1,1,1),.05f,1.f,6);film(W_SILBER);
  W_RAND=neuMat(V(.012f,.015f,.014f),.10f,.10f);W_BRUCH=neuMat(V(.11f,.12f,.11f),.42f,.10f);W_PORZ=neuMat(V(1,1,1),.20f,.055f,7);W_SCHEIN=neuMat(V(1,1,1),.80f,.03f,7,V(1,1,1),.16f);
  W_KLO=neuMat(V(0,0,0),.9f,.0f,3);W_KOPF=neuMat(V(.004f,.004f,.004f),.8f,.008f);W_CHROM=neuMat(V(.03f,.03f,.03f),.34f,.40f);W_TROPF=neuMat(V(.98f,.98f,.98f),.03f,.035f,1);W_SPRUNG=neuMat(V(.22f,.22f,.22f),.30f,.45f);}
void dreieck(Mesh&m,f3 a,f3 b,f3 c,int mt,f3 hin){f3 n=simd_normalize(simd_cross(b-a,c-a)+V(0,0,1e-12f));if(simd_dot(n,hin)<0)n=-n;uint32_t k=m.v.size();for(f3 p:{a,b,c})m.v.push_back(mkv(p,n,f2{0,0},mt));m.tri(k,k+1,k+2);}
// Kopf mit wilden Haaren, nur als Umriss: Ursprung Kopfmitte, +z Scheitel, +y nach hinten
Mesh KOPF;
void kopfBauen(){auto ei=[&](f3 c,f3 r,int S,float ra){uint32_t b=KOPF.v.size();for(int j=0;j<=S;j++)for(int i=0;i<=2*S;i++){float th=PI*j/S,ph=PI*i/S;f3 n=V(sinf(th)*cosf(ph),sinf(th)*sinf(ph),cosf(th));f3 p=c+n*r*(1+ra*(vnoise(n*2.5f+V(9,9,9))-.5f));KOPF.v.push_back(mkv(p,n,f2{0,0},W_KOPF));}for(int j=0;j<S;j++)for(int i=0;i<2*S;i++){uint32_t a=b+j*(2*S+1)+i;KOPF.i.insert(KOPF.i.end(),{a,a+1,a+2*S+2,a,a+2*S+2,a+2*S+1});}};
  ei(V(0,0,0),V(.074f,.094f,.112f),28,.10f);ei(V(0,.02f,-.12f),V(.060f,.060f,.09f),14,.05f);ei(V(0,.055f,-.262f),V(.225f,.12f,.105f),22,.12f);
  // grobe Büschel, damit der Umriss auch in der Unschärfe zerzaust bleibt
  {Rng r(12);for(int k=0;k<95;k++){f3 d=r.dir();if(d.z<-.15f||(d.y<-.45f&&d.z<.45f))continue;f3 p=d*V(.066f,.086f,.100f),st=simd_normalize(d+V(r.n(),r.n(),r.n()*.6f+.1f)*.55f);float L=r.r(.030f,.095f),w0=r.r(.007f,.016f);f3 a=simd_normalize(simd_cross(st,V(.3f,.2f,.9f))),b2=simd_cross(a,st);uint32_t b=KOPF.v.size();const int S=6,E=7;for(int j=0;j<=S;j++){float u=j/(float)S,w=w0*powf(1-u,.8f)+.0004f;for(int e=0;e<E;e++){f3 n=a*cosf(e*TAU/E)+b2*sinf(e*TAU/E)*.5f;KOPF.v.push_back(mkv(p+n*w,simd_normalize(n),f2{0,0},W_KOPF));}p+=st*(L/S);st=simd_normalize(st+V(r.n(),r.n(),r.n()-.5f)*.16f);}for(int j=0;j<S;j++)for(int e=0;e<E;e++){uint32_t x=b+j*E+e,y=b+j*E+(e+1)%E;for(uint32_t z:{x,y,y+E,x,y+E,x+E})KOPF.i.push_back(z);}}}
  Rng r(31);for(int k=0;k<2600;k++){f3 d=r.dir();if(d.z<-.25f||(d.y<-.5f&&d.z<.35f))continue;f3 p=d*V(.072f,.092f,.108f);float L=r.r(.030f,.105f)*(.45f+1.0f*vnoise(d*3.f+V(5,5,5)));f3 st=simd_normalize(d+V(vnoise(d*3.5f+V(20,1,1))-.5f,vnoise(d*3.5f+V(1,20,1))-.5f,vnoise(d*3.5f+V(1,1,20))-.25f)*2.6f);float w0=r.r(.0006f,.0022f);uint32_t b=KOPF.v.size();const int S=7;for(int j=0;j<=S;j++){float u=j/(float)S;f3 sd=simd_normalize(simd_cross(st,V(.3f,.2f,.9f)));f3 s2=simd_cross(sd,st);float w=w0*(1-u*.9f);for(int e=0;e<3;e++){f3 n=sd*cosf(e*TAU/3)+s2*sinf(e*TAU/3);KOPF.v.push_back(mkv(p+n*w,n,f2{0,0},W_KOPF));}p+=st*(L/S);st=simd_normalize(st+V(vnoise(p*40.f+V(9,3,3))-.5f,vnoise(p*40.f+V(3,9,3))-.5f,vnoise(p*40.f+V(3,3,9))-.55f)*.55f);}
    for(int j=0;j<S;j++)for(int e=0;e<3;e++){uint32_t x=b+j*3+e,y=b+j*3+(e+1)%3;for(uint32_t z:{x,y,y+3,x,y+3,x+3})KOPF.i.push_back(z);}}}
constexpr float LAZ=-.86f,LEL=.26f;                                   // Richtung zur harten Lampe
constexpr float AZ=.52f;                                                 // Blickrichtung der Kamera in 47 (30 Grad aus der Raum-x-Achse)
void kulisse(Mesh&m){kopfBauen();
  // Spülkasten: Deckel mit runder Hinterkante
  {const float z0=-3.35f*MM,XK=.098f;std::vector<std::pair<f2,f2>> pr;pr.push_back({f2{-.135f,z0},f2{0,1}});for(int k=0;k<=40;k++)pr.push_back({f2{-.135f+(XK+.135f)*(k+1)/41.f,z0},f2{0,1}});for(int k=1;k<=12;k++){float a=k/12.f*PI/2;pr.push_back({f2{XK+.011f*sinf(a),z0-.011f*(1-cosf(a))},f2{sinf(a),cosf(a)}});}pr.push_back({f2{XK+.0112f,z0-.045f},f2{1,0}});
    const int N=90;uint32_t b=m.v.size();for(auto&q:pr)for(int j=0;j<=N;j++){float y=-.175f+.35f*j/N;float dz=.0004f*ns(q.first.x*30,y*30,1);m.v.push_back(mkv(V(q.first.x,y,q.first.y+dz),V(q.second.x,0,q.second.y),[&]{f2 u{(4096+(y*1000+PX/2)/PX*4096)/TW,(std::min(q.first.x,.1345f)*1000+PY/2)/PY*3072/TH};return u;}(),W_PORZ));}
    for(size_t k=0;k+1<pr.size();k++)for(int j=0;j<N;j++){uint32_t a=b+k*(N+1)+j;m.i.insert(m.i.end(),{a,a+1,a+N+2,a,a+N+2,a+N+1});}}
  // Spültaste: verchromte Doppeltaste, stumpf vom vielen Drücken
  {f3 c=V(.074f,.083f,-3.3f*MM);struct Q{float r,z;};const Q p[]={{0,3.4f},{15.2f,3.0f},{16.6f,2.2f},{16.9f,1.0f},{17.6f,.9f},{18.0f,2.6f},{19.6f,3.3f},{21.2f,2.6f},{22.0f,0}};const int S=72,P=sizeof(p)/sizeof(Q);uint32_t b=m.v.size();for(int k=0;k<P;k++)for(int i=0;i<=S;i++){float a=TAU*i/S;f2 d=k==0?f2{0,1}:f2{p[std::min(k+1,P-1)].r-p[k-1].r,p[std::min(k+1,P-1)].z-p[k-1].z};f3 n=simd_normalize(V(-d.y*cosf(a),-d.y*sinf(a),d.x)+V(0,0,1e-6f));if(k==0)n=V(0,0,1);m.v.push_back(mkv(c+V(p[k].r*cosf(a),p[k].r*sinf(a),p[k].z)*MM,n,f2{0,0},W_CHROM));}for(int k=0;k+1<P;k++)for(int i=0;i<S;i++){uint32_t a=b+k*(S+1)+i;m.i.insert(m.i.end(),{a,a+S+1,a+S+2,a,a+S+2,a+1});}}
  // Wassertropfen auf dem Porzellan
  {Rng r(8);const f2 O[]={f2{61,-20},f2{66,-8},f2{57,12},f2{72,24},f2{-58,-30},f2{-55,-44},f2{-63,-20},f2{-50,-58},f2{64,-46},f2{80,-30},f2{-60,20},f2{-52,40}};for(auto&o:O){float R=r.r(1.2f,4.2f),h=R*r.r(.28f,.45f);uint32_t b=m.v.size();const int S=28,J=8;float ph=r.r(0,TAU);for(int j=0;j<=J;j++)for(int i=0;i<=S;i++){float a=TAU*i/S,u=j/(float)J;float q=R*sinf(u*PI/2)*(1+.22f*sinf(2*a+ph)+.10f*sinf(3*a+ph*2));f3 n=simd_normalize(V(cosf(a)*sinf(u*1.2f)*h/R*1.8f,sinf(a)*sinf(u*1.2f)*h/R*1.8f,cosf(u*1.2f)));m.v.push_back(mkv(V(o.x+q*cosf(a),o.y+q*sinf(a),-3.25f+h*cosf(u*PI/2))*MM,n,f2{0,0},W_TROPF));}for(int j=0;j<J;j++)for(int i=0;i<S;i++){uint32_t a=b+j*(S+1)+i;m.i.insert(m.i.end(),{a,a+S+1,a+S+2,a,a+S+2,a+1});}}}
  // Das Klo als leuchtendes Bild, nur im Spiegel zu sehen
  auto tafelBild=[&](f3 c,f3 u,f3 v,const Rect&R){f2 a=tafel(R,0,1),b=tafel(R,1,0);uint32_t k=m.v.size();f3 n=simd_normalize(simd_cross(u,v));m.v.push_back(mkv(c-u-v,n,f2{a.x,1-a.y},W_KLO));m.v.push_back(mkv(c+u-v,n,f2{b.x,1-a.y},W_KLO));m.v.push_back(mkv(c+u+v,n,f2{b.x,1-b.y},W_KLO));m.v.push_back(mkv(c-u+v,n,f2{a.x,1-b.y},W_KLO));m.tri(k,k+1,k+2);m.tri(k,k+2,k+3);};
  f3 d=V(cosf(AZ),sinf(AZ),0),q=V(sinf(AZ),-cosf(AZ),0);tafelBild(d*1.55f+V(0,0,.52f),q*-.62f,V(0,0,.33f),R_TUER);
  tafelBild(V(.10f,.05f,2.06f),V(0,.80f,0),V(.80f,0,0),R_WAND);
  // Türspalt: zwei schwarze Kanten lassen nur einen Streifen Licht auf den Spiegel
  {f3 h=V(cosf(LAZ),sinf(LAZ),0),l=V(-sinf(LAZ),cosf(LAZ),0),o=h*(.30f*cosf(LEL))+V(0,0,.30f*sinf(LEL));auto tuer=[&](float a,float b,float c,float d2){uint32_t k=m.v.size();for(f2 q:{f2{a,c},f2{b,c},f2{b,d2},f2{a,d2}})m.v.push_back(mkv(o+l*q.x+V(0,0,q.y),h,f2{0,0},W_KOPF));m.tri(k,k+1,k+2);m.tri(k,k+2,k+3);};tuer(-.30f,-.027f,-.05f,.12f);tuer(.035f,.12f,-.05f,.12f);}
  // nackte Neonröhre, schief an der Wand
  {f3 e=simd_normalize(q*.80f+V(0,0,.60f));tafelBild(d*1.42f+q*-.03f+V(0,0,.40f),e*.46f,simd_normalize(simd_cross(-d,e))*.0135f,R_HELL);tafelBild(V(-.02f,.05f,1.98f),simd_normalize(V(.20f,1,0))*.66f,simd_normalize(V(1,-.20f,0))*.017f,R_HELL);}}

// ---------- Spiegelscherben
struct Scherbe{std::vector<f2> p;std::vector<uint32_t> i;f2 mitte{0,0};f3 kipp=V(0,0,0);f2 schub{0,0};float ab=0,ruck=0;};
struct Riss{std::vector<f2> p;float t0,t1;};
std::vector<Scherbe> GANZ,BRUCH;std::vector<Riss> RISSE;constexpr float SPRUNG=1.2f;
void ohren(Scherbe&S){auto&p=S.p;int n=p.size();std::vector<int> v(n);float A=0;for(int i=0;i<n;i++){v[i]=i;f2 a=p[i],b=p[(i+1)%n];A+=a.x*b.y-a.y*b.x;}if(A<0){std::reverse(p.begin(),p.end());}auto kr=[](f2 a,f2 b,f2 c){return (b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x);};S.i.clear();int wache=0;
  while(v.size()>3&&wache<(int)v.size()+2){int m=v.size();bool ok=false;for(int k=0;k<m;k++){int i0=v[(k+m-1)%m],i1=v[k],i2=v[(k+1)%m];if(kr(p[i0],p[i1],p[i2])<=1e-7f){continue;}bool leer=true;for(int j=0;j<m&&leer;j++){int q=v[j];if(q==i0||q==i1||q==i2)continue;if(kr(p[i0],p[i1],p[q])>=0&&kr(p[i1],p[i2],p[q])>=0&&kr(p[i2],p[i0],p[q])>=0)leer=false;}if(leer){S.i.insert(S.i.end(),{(uint32_t)i0,(uint32_t)i1,(uint32_t)i2});v.erase(v.begin()+k);ok=true;break;}}if(!ok){v.erase(v.begin()+(wache++)%v.size());}}
  if(v.size()==3)S.i.insert(S.i.end(),{(uint32_t)v[0],(uint32_t)v[1],(uint32_t)v[2]});f2 c{0,0};for(auto q:p)c+=q;S.mitte=c/(float)n;}
bool drin(const std::vector<f2>&p,f2 q){bool in=false;for(size_t i=0,j=p.size()-1;i<p.size();j=i++)if((p[i].y>q.y)!=(p[j].y>q.y)&&q.x<(p[j].x-p[i].x)*(q.y-p[i].y)/(p[j].y-p[i].y)+p[i].x)in=!in;return in;}
// Teilt die Scherbe am Linienzug c. Liefert den Teil des Zugs, der im Glas verläuft
bool schneide(const std::vector<f2>&P,const std::vector<f2>&c,std::vector<f2>&A,std::vector<f2>&B,std::vector<f2>&im){struct Tr{int k;float u;int j;f2 q;};std::vector<Tr> T;for(int k=0;k+1<(int)c.size();k++){std::vector<Tr> hier;for(int j=0;j<(int)P.size();j++){f2 a=c[k],d=c[k+1]-a,b=P[j],e=P[(j+1)%P.size()]-b;float D=d.x*e.y-d.y*e.x;if(fabsf(D)<1e-12f)continue;f2 w=b-a;float u=(w.x*e.y-w.y*e.x)/D,v=(w.x*d.y-w.y*d.x)/D;if(u>=0&&u<1&&v>=0&&v<1)hier.push_back({k,u,j,a+d*u});}std::sort(hier.begin(),hier.end(),[](const Tr&a,const Tr&b){return a.u<b.u;});T.insert(T.end(),hier.begin(),hier.end());}
  for(size_t t=0;t+1<T.size();t++){const Tr&a=T[t],&b=T[t+1];im.clear();im.push_back(a.q);for(int k=a.k+1;k<=b.k;k++)im.push_back(c[k]);im.push_back(b.q);float L=0;for(size_t k=1;k<im.size();k++)L+=simd_length(im[k]-im[k-1]);if(L<3)continue;f2 m=im.size()>2?im[im.size()/2]:(im[0]+im[1])*.5f;if(!drin(P,m))continue;A.clear();B.clear();int n=P.size();for(auto q:im)A.push_back(q);for(int j=(b.j+1)%n;;j=(j+1)%n){A.push_back(P[j]);if(j==a.j)break;}for(size_t k=im.size();k-->0;)B.push_back(im[k]);for(int j=(a.j+1)%n;;j=(j+1)%n){B.push_back(P[j]);if(j==b.j)break;}return A.size()>3&&B.size()>3;}return false;}
void scherben(){Scherbe G;for(int i=0;i<NU;i+=2)G.p.push_back(UM.o[i]);GANZ.push_back(G);ohren(GANZ[0]);std::vector<Scherbe> S{G};Rng r(64);
  // Schlagpunkt am Rand, von dort Strahlen, dazwischen Querrisse, die an älteren Rissen enden
  float at=-2.52f;f2 I{radius(at)*cosf(at),radius(at)*sinf(at)};f2 hin=simd_normalize(-I);float h0=atan2f(hin.y,hin.x);I-=hin*.6f;
  auto zug=[&](f2 q,float a,float L,float un,float ks){std::vector<f2> p{q};float b=a;for(float l=0;l<L;){float d=r.r(1.2f,3.4f);b+=r.n()*un+(a-b)*.10f;if(r.u()<.06f)b+=r.n()*.30f*ks;q+=f2{cosf(b),sinf(b)}*d;p.push_back(q);l+=d;}return p;};
  auto teile=[&](const std::vector<f2>&c,float t0,float v,f2 probe){for(size_t k=0;k<S.size();k++){if(!drin(S[k].p,probe))continue;std::vector<f2> A,B,im;if(!schneide(S[k].p,c,A,B,im))return false;S[k].p=A;Scherbe N;N.p=B;S.push_back(N);float L=0;for(size_t j=1;j<im.size();j++)L+=simd_length(im[j]-im[j-1]);RISSE.push_back({im,t0,t0+L/v});return true;}return false;};
  const float fa[]={-1.12f,-.78f,-.47f,-.22f,.03f,.30f,.62f,1.02f};for(float a:fa){auto c=zug(I,h0+a+.05f*r.n(),190,.045f,1);teile(c,SPRUNG+.012f*r.u(),r.r(900,1350),c[3]);}
  for(int v=0,ok=0;v<90&&ok<9;v++){const Riss&R=RISSE[r.next()%std::min<size_t>(RISSE.size(),8)];if(R.p.size()<10)continue;size_t k=3+r.next()%(R.p.size()-5);f2 q=R.p[k],d=simd_normalize(R.p[k+1]-R.p[k-1]);float sg=r.u()<.5f?1:-1;float a=atan2f(d.y,d.x)+sg*r.r(.55f,1.35f);f2 e{cosf(a),sinf(a)};float t0=mixf(R.t0,R.t1,k/(float)R.p.size());auto c=zug(q-e*.4f,a,120,.07f,1);if(teile(c,t0,r.r(700,1100),q+e*1.2f))ok++;}
  for(auto&s:S){ohren(s);f2 d=s.mitte-I;float D=simd_length(d);s.kipp=V(r.n(),r.n(),0)*(.0042f+.0060f*expf(-D/45));s.schub=d/D*r.r(.04f,.16f);s.ab=-r.r(.0f,.16f);s.ruck=r.r(.6f,1.5f);BRUCH.push_back(s);}
  fprintf(stderr,"Spiegel: %zu Scherben, %zu Risse\n",BRUCH.size(),RISSE.size());}
void spiegel(Mesh&m,int s,float x,const Wackel&w){static bool da=false;static Mesh rand_;if(!da){da=true;scherben();
    Rng r(3);for(int i=0;i<NU;i++){int j=(i+1)%NU;auto P=[&](int k,float u,float z){f2 q=UM.o[k]+(UM.a[k]-UM.o[k])*u;return V(q.x,q.y,z);};auto zr=[&](int k,int e){float T=UM.tief[k];float u=e/3.f;return -T*(1-powf(1-u,.55f+.5f*h31(k/7,1,4)))+(e>0&&e<3?.05f*T*ns(k*.9f,e*3.f):0);};
      float an=TAU*i/NU;f3 hin=V(cosf(an),sinf(an),.6f);for(int e=0;e<3;e++){float a=e/3.f,b=(e+1)/3.f;int mt=n1(i*.11f,e*2.3f,9)+.10f*h31(i,e,2)>.70f?W_BRUCH:W_RAND;f3 p0=P(i,a,zr(i,e)),p1=P(j,a,zr(j,e)),p2=P(j,b,zr(j,e+1)),p3=P(i,b,zr(i,e+1));dreieck(rand_,p0,p1,p2,mt,hin);dreieck(rand_,p0,p2,p3,mt,hin);}
      f3 a=P(i,1,zr(i,3)),b=P(j,1,zr(j,3)),c=b,d=a;c.z=d.z=-3.05f;f3 k=V(.12f*ns(i*.5f,2),.12f*ns(i*.5f,5),0);(void)k;dreieck(rand_,a,b,c,W_RAND,hin);dreieck(rand_,a,c,d,W_RAND,hin);}}
  for(auto v:rand_.v){f3 p=w.p(vp(v))*MM,n=w.n(vn(v));m.v.push_back(mkv(p,n,f2{0,0},v.mat));}{uint32_t b=m.v.size()-rand_.v.size();for(auto i:rand_.i)m.i.push_back(b+i);}
  const bool br=s==48&&x>SPRUNG+.145f;float u=x-SPRUNG-.145f;float an=br?1-expf(-u*26)*cosf(u*70):0;
  for(auto&S:br?BRUCH:GANZ)for(int e=0;e<2;e++){float z=e?-2.0f:0;uint32_t b=m.v.size();f3 k=S.kipp*(an*S.ruck);f3 n=w.n(simd_normalize(V(k.y,-k.x,1)));for(auto q:S.p){f2 d=q-S.mitte;f3 p=V(q.x+S.schub.x*an,q.y+S.schub.y*an,z+S.ab*an+k.x*d.y-k.y*d.x);m.v.push_back(mkv(w.p(p)*MM,n,uvSpiegel(q),e?W_SILBER:W_GLAS));}for(auto i:S.i)m.i.push_back(b+i);}
  // Bruchlinien: schräge, körnige Bruchflächen durch die Glasdicke
  if(s==48&&x>SPRUNG)for(size_t k=0;k<RISSE.size();k++){const Riss&R=RISSE[k];float f=sat((x-R.t0)/(R.t1-R.t0));if(f<=0)continue;float L=0;for(size_t j=1;j<R.p.size();j++)L+=simd_length(R.p[j]-R.p[j-1]);float bis=L*f,l=0;Rng r(k*17+5);for(size_t j=1;j<R.p.size()&&l<bis;j++){f2 a=R.p[j-1],b=R.p[j];float q=simd_length(b-a);if(q<1e-4f)continue;f2 d=(b-a)/q,nn{-d.y,d.x};int T=std::max(1,(int)(q/.7f));for(int i=0;i<T&&l<bis;i++){f2 p0=a+d*(q*i/T),p1=a+d*(q*(i+1)/T);auto sch=[&](f2 p){return .34f*ns(p.x*.35f+k*5.f,p.y*.35f)+.10f*ns(p.x*1.9f,p.y*1.9f,k);};float br0=.028f+.035f*r.u();f3 A=V(p0.x,p0.y,.004f),B=V(p1.x,p1.y,.004f);f2 g0=p0+nn*(sch(p0)+br0),g1=p1+nn*(sch(p1)+br0);f3 C=V(g1.x,g1.y,-1.9f+.02f*r.u()),D=V(g0.x,g0.y,-1.9f);f3 j1=V(nn.x*br0,nn.y*br0,0);
          dreieck(m,w.p(A-j1)*MM,w.p(B-j1)*MM,w.p(B+j1)*MM,W_SPRUNG,V(0,0,1));dreieck(m,w.p(A-j1)*MM,w.p(B+j1)*MM,w.p(A+j1)*MM,W_SPRUNG,V(0,0,1));dreieck(m,w.p(A-V(0,0,.02f))*MM,w.p(B-V(0,0,.02f))*MM,w.p(C)*MM,W_SPRUNG,V(0,0,1));dreieck(m,w.p(A-V(0,0,.02f))*MM,w.p(C)*MM,w.p(D)*MM,W_SPRUNG,V(0,0,1));l+=q/T;}}}}

// ---------- Schein: eng gerolltes, benutztes Papier
Mesh ROLLE;std::vector<f4> LIPPE;                                        // LIPPE: Pulverreste an der Öffnung (Ort in Rohrachsen mm, Größe)
void rollen(){const int NP=230,NT=150;const float UM_=3.35f*TAU;auto r0=[&](float ph){return R_IN+.05f+(R_AUS-R_IN-.18f)*ph/UM_;};auto anf=[&](float ph,int i){float a=ph/UM_;float z=.45f-.95f*(1-a)+.42f*ns(ph*.8f,3)+.20f*ns(ph*5.f,5)+.16f*ns(i*.9f,11)*n1(ph*2,1);
    const float ri[][3]={{4.1f,.10f,2.6f},{9.3f,.07f,1.7f},{14.6f,.13f,3.4f},{18.2f,.08f,1.9f}};for(auto&q:ri){float d=fabsf(ph-q[0])/q[1];if(d<1)z+=q[2]*(1-d);}return z;};
  auto ortR=[&](float ph,float t){float c=cosf(ph),s=sinf(ph);float r=r0(ph)+.16f*ns(c*1.3f+4,s*1.3f+4,t*.10f)+.07f*ns(c*3.f+4,s*3.f+4,t*.35f);float le=ph>UM_-.75f?(ph-UM_+.75f)/.75f:0;r+=.38f*le*le;r+=.25f*sstep(5,0,t)*sstep(.45f,.8f,n1(ph*.9f,7));                    // Außenkante steht ab, Öffnung leicht aufgebogen
    float kn=sstep(1.1f,0,fabsf(t-23-3*c))*.22f+sstep(.8f,0,fabsf(t-41+4*s))*.18f;r-=kn*(.5f+.5f*c);f3 p=V(r*c*1.04f,r*s*.95f,t);p.x+=.00022f*t*t;return p;};
  for(int i=0;i<=NP*3;i++){float ph=UM_*i/(NP*3);float a=anf(ph,i),e=ROHR+.8f*ns(ph,9)-1.2f*ph/UM_;for(int j=0;j<=NT;j++){float u=j/(float)NT;u=u*u*.45f+u*.55f;float t=a+(e-a)*u;f3 p=ortR(ph,t);f2 uv=tafel(R_SCHEIN,sat(.02f+.96f*t/ROHR),1-ph/UM_*.98f-.01f);ROLLE.v.push_back(mkv(p,V(0,0,1),uv,W_SCHEIN));}
    if(i%3==0){Rng r(i+900);for(int k=0;k<7;k++){float g=r.r(.022f,.06f);float t=a+powf(r.u(),2)*2.4f;f3 p=ortR(ph,t);f3 n=V(cosf(ph),sinf(ph),0);LIPPE.push_back(simd_make_float4(p+n*(r.u()<.5f?g:-g),g));}}}
  for(int i=0;i<NP*3;i++)for(int j=0;j<NT;j++){uint32_t a=i*(NT+1)+j,b=a+NT+1;ROLLE.i.insert(ROLLE.i.end(),{a,b,b+1,a,b+1,a+1});}
  std::vector<f3> P,N;for(auto&v:ROLLE.v)P.push_back(vp(v));normals(P,ROLLE.i,N);for(size_t k=0;k<P.size();k++){ROLLE.v[k].n[0]=N[k].x;ROLLE.v[k].n[1]=N[k].y;ROLLE.v[k].n[2]=N[k].z;}}
struct Achsen{f3 o,x,y,z;f3 p(f3 q)const{return o+x*q.x+y*q.y+z*q.z;}f3 n(f3 q)const{return x*q.x+y*q.y+z*q.z;}};
Achsen rohr(float x){Achsen a;a.z=ACHSE;f3 h=V(.0f,0,1);a.x=simd_normalize(h-a.z*simd_dot(h,a.z));a.y=simd_cross(a.z,a.x);float d=.9f+.10f*sinf(x*3.1f);f3 X=a.x*cosf(d)+a.y*sinf(d),Y=a.y*cosf(d)-a.x*sinf(d);a.x=X;a.y=Y;a.o=oeffnung(x);return a;}

// ---------- Je Bild
f3 kopfOrt(int s,float x,f3&oben,f3&hinten){if(s==47){float u=sstep(2.35f,3.7f,x);f3 d=V(cosf(AZ),sinf(AZ),0),q=V(sinf(AZ),-cosf(AZ),0);oben=simd_normalize(V(0,0,1)+d*.25f+q*(.25f-.10f*u));hinten=simd_normalize(d-oben*simd_dot(d,oben));return d*.80f+q*mixf(.62f,.045f+.018f*ns(x*.8f,3)+.012f*sinf(x*1.9f),u)+V(0,0,.235f+.01f*ns(x*.7f,8));}
  oben=simd_normalize(V(-.95f,.12f,.12f));hinten=simd_normalize(V(-.10f,0,1)-oben*simd_dot(V(-.10f,0,1),oben));return V(-.030f+.006f*ns(x*.9f,1),.012f+.012f*ns(x*.7f,2)+.012f*x,1.50f);}
void dinge(Mesh&m,int s,float x,double t,const Motion&,Phone&){if(s==47)bauen(t-x);if(ROLLE.v.empty())rollen();Wackel w=wackel(s,x,t);spiegel(m,s,x,w);
  auto dazu=[&](const Mesh&k,const std::function<f3(f3)>&P,const std::function<f3(f3)>&N){uint32_t b=m.v.size();for(auto&v:k.v){Vtx q=v;f3 p=P(vp(v)),n=N(vn(v));for(int e=0;e<3;e++){q.p[e]=p[e];q.n[e]=n[e];}m.v.push_back(q);}for(auto i:k.i)m.i.push_back(b+i);};
  if(s==48||x>2.3f){f3 o,h;f3 c=kopfOrt(s,x,o,h);f3 q=simd_cross(h,o);dazu(KOPF,[&](f3 p){return c+q*p.x+h*p.y+o*p.z;},[&](f3 n){return q*n.x+h*n.y+o*n.z;});}
  if(s==47&&x>3.25f&&x<6.2f){Achsen a=rohr(x);dazu(ROLLE,[&](f3 p){return welt(a.p(p));},[&](f3 n){return dreh(a.n(n));});}}
Cam kamera(int s,float x,double t,bool hoch){Cam c;float z=(s==47?laut(x):.2f*puls(t,5));
  if(s==48){c.p=V(.002f,.004f+.002f*x,.42f-.006f*x);c.t=V(.002f,.0045f+.002f*x,0);c.fov=hoch?20:12.4f;c.roll=PI/2+.14f+.012f*x;c.focus=c.p.z;c.ap=.0024f;float u=x-SPRUNG;if(u>0){float k=expf(-u*11);c.p.x+=.0012f*k*sinf(u*75);c.t.x+=.0009f*k*sinf(u*75);c.p.y+=.0008f*k*sinf(u*61);}return c;}
  // 47: flach, langsam an der Line entlang, die Schärfe geht mit dem Geschehen
  float sN=scheinS(std::clamp(x,SAUG0,SAUG1));float zu=sstep(3.35f,4.3f,x);float ts=mixf(mixf(9,-3,x/3.6f),sN*.52f-3,zu*.85f);float tw=mixf(-.6f,1.0f,sstep(1.5f,3.4f,x)),tz=mixf(1.2f,3.2f,sstep(1.6f,3.2f,x));f3 ziel=welt(V(ts,tw,tz));
  float az=AZ+.04f-.022f*x,el=mixf(.285f,.255f,sstep(0,4,x)),d=mixf(.172f,.138f,sstep(0,3.4f,x))+.022f*sstep(3.3f,4.2f,x);f3 v=V(cosf(az)*cosf(el),sinf(az)*cosf(el),-sinf(el));c.t=ziel;c.p=ziel-v*d;c.fov=hoch?24:14.5f;c.roll=-.045f+.006f*x;c.ap=.0042f;
  f3 sf=welt(V(mixf(ts-2,sN-4.5f,zu),mixf(2.4f,-.5f,sstep(1.6f,3.2f,x)),mixf(1.3f,3.0f,sstep(1.6f,3.2f,x))));if(x>SAUG1)sf=lerp3(sf,welt(V(-14,0,0)),sstep(SAUG1,SAUG1+.35f,x));c.focus=simd_dot(sf-c.p,simd_normalize(c.t-c.p))+.0004f*ns((float)t*1.2f,3);
  f3 j=V(ns((float)t*1.1f,1),ns((float)t*1.1f,2),ns((float)t*1.1f,5))*.00035f+V(ns((float)t*23,6),ns((float)t*23,7),ns((float)t*23,8))*(.00040f*z);c.p+=j;c.t+=j*.8f;c.roll+=.0025f*z*ns((float)t*21,4);return c;}
void licht(const Licht&L,int s,float x,double t,const Audio&){static const int AUS=getenv("AUS")?atoi(getenv("AUS")):0;const f3 TT=V(.27f,.178f,.108f);auto ton=[&](float e){return V(e/TT.x,e/TT.y,e/TT.z);}; // Lichter 1 und 2 tragen von hinten den festen Farbton des Himmels, hier herausgerechnet
  const auto leer=[&]{L(V(-9,0,.5f),V(-10,0,.5f),.001f,.001f,V(0,0,0));};leer();float fl=1+.05f*ns((float)t*9,1)+.05f*puls(t,6);
  if(s==47){float a=LAZ,e=LEL,d=.86f;L(V(cosf(a)*cosf(e),sinf(a)*cosf(e),sinf(e))*d,V(0,0,0),.017f,.017f,ton(AUS&1?0:2700*fl));}
  else{float a=LAZ,e=LEL,d=.86f;L(V(cosf(a)*cosf(e),sinf(a)*cosf(e),sinf(e))*d,V(0,0,0),.017f,.017f,ton(AUS&1?0:1500*fl));}(void)x;
  leer();float g=AZ+2.1f;L(V(cosf(g)*.45f,sinf(g)*.45f,.62f),V(0,0,0),.16f,.16f,V(1,1,1)*(AUS&2?0:s==47?.85f:.35f));} // ein Hauch Raumlicht, damit die Schattenseite körnig bleibt

struct Aus{f3 p,v;float s;uint32_t id;uint8_t c;};
size_t koerner(const Audio&,int s,float x,double t,const Motion&,Vtx*v,uint32_t*ix,uint32_t base,size_t maxG){if(getenv("LEER"))return 0;if(s==47)bauen(t-x);else if(T0<0)bauen(DROP-134*BEAT);
  const Wackel w=wackel(s,x,t);const int CH=160;std::vector<std::vector<Aus>> out(CH);const float X=s==48?6.4f:x;
  std::vector<f3> kp(KL.size());std::vector<int> kd(KL.size(),1);auto stand=[&](size_t i,const Korn&k,float xx,f3&P,f3&vel){vel=V(0,0,0);if(xx<k.x1){P=lage0(i,k,xx);return true;}if(k.x2>=0&&xx>=k.x2)return false;P=lage0(i,k,k.x1);vel=wurf(k);if(k.x2<0&&xx>k.x1+SOGZEIT){P=k.ruh;return true;}return !sog(k,P,vel,k.x1,xx);};
  for(size_t i=0;i<KL.size();i++){f3 ve;kd[i]=stand(0,KL[i].k,X,kp[i],ve);if(KL[i].k.h.x==0&&KL[i].k.h.y==0)kd[i]=0;}
  pfor(CH,[&](size_t ch){auto&O=out[ch];const size_t N=KO.size();for(size_t i=N*ch/CH;i<N*(ch+1)/CH;i++){const Korn&k=KO[i];Aus a;a.id=k.id;a.s=k.s;a.c=k.c;a.v=V(0,0,0);f3 P;
        if(k.kl>=0){if(!kd[k.kl])continue;const Korn&q=KL[k.kl].k;float dr=2.2f*sstep(1.8f,3.4f,X)*ns(q.id%97,X*.8f)+(X>q.x1?6*(X-q.x1):0);f3 h=k.h;float cc=cosf(dr),ss=sinf(dr);h=V(h.x*cc+h.z*ss,h.y,h.z*cc-h.x*ss);P=kp[k.kl]+h;if(P.z<k.s)P.z=k.s;}
        else{float jit=(h31(k.id,1,1)-.5f)*.012f;if(!stand(i,k,X+(X>k.x1?jit:0),P,a.v))continue;}
        if(s==48){ // Rest auf dem Spiegel, mit dem Finger verwischt: beim Sprung hüpft er hoch und schwebt als Staub im Licht
          Rng r(k.id*3+7);if(k.art==3||k.art==1){if(r.u()>.42f)continue;float wi=14*powf(r.u(),1.6f)*sstep(.35f,.60f,n1(P.x*.05f,P.y*.05f,77));float a=.5f+.02f*P.x+.9f*ns(P.x*.03f,P.y*.03f,5);P.x+=wi*cosf(a);P.y+=wi*sinf(a);if(!innen(f2{P.x*SD+P.y*CD,P.x*CD-P.y*SD},1.f))continue;}float u=x-SPRUNG-.02f*r.u();float d=0;if(u>0){float tp=r.r(.10f,.30f),vt=mixf(5,55,powf(r.u(),2))*(k.s/.04f),v0=r.r(18,150)*(r.u()<.30f?.15f:1);float z=(v0+vt)*tp*(1-expf(-u/tp))-vt*u;if(z>0){P.z+=z;d=std::min(1.f,z/6);f3 q=P*.055f;P.x+=d*(9*ns(q.x,q.y,q.z+u*.8f)+u*7);P.y+=d*(9*ns(q.x+40,q.y,q.z+u*.8f)-u*4);P.x+=d*r.n()*u*4;P.y+=d*r.n()*u*4;}}}
        f3 q=dreh(P);q=w.p(q);a.p=q*MM;a.v=dreh(a.v);O.push_back(a);}});
  if(s==47&&x>SAUG0&&x<6.2f){Achsen a=rohr(x);for(size_t i=0;i<LIPPE.size();i++){if(h31(i,1,1)>sat((x-SAUG0)*2.2f))continue;f4 l=LIPPE[i];Aus o;o.p=welt(a.p(l.xyz));o.v=V(0,0,0);o.s=l.w;o.id=mi(i+5);o.c=h31(i,2,2)<.22f;out[i%CH].push_back(o);}}
  // Schweben im Gegenlicht
  {Rng r(515);for(int i=0;i<900;i++){Aus a;f3 p=V(r.r(-70,70),r.r(-70,70),r.r(1,46));float q=(float)t*.35f;p+=V(6*ns(p.x*.05f,q,i*.1f),6*ns(p.y*.05f,q,9+i*.1f),5*ns(p.z*.05f,q,19)+0);a.p=p*MM;a.v=V(0,0,0);a.s=r.r(.012f,.030f);a.id=r.next();a.c=0;out[i%CH].push_back(a);}}
  // Schreiben: feine Körner als unregelmäßige Vierflächner, gröbere als Achtflächner, Kristalle als Splitter
  auto teile=[](const Aus&a){return a.c?(a.s>.085f?3:a.s>.05f?2:1):(a.s>.052f?2:1);};std::vector<size_t> of(CH+1,0);for(int k=0;k<CH;k++){size_t n=0;for(auto&a:out[k])n+=teile(a);of[k+1]=of[k]+n;}size_t tot=std::min(of[CH],maxG);
  pfor(CH,[&](size_t ch){size_t g=of[ch];for(auto&q:out[ch]){int T=teile(q);if(g+T>tot)break;Rng r(mi(q.id*3u+19));f3 a=r.dir(),b=simd_normalize(simd_cross(a,r.dir())),d=simd_cross(a,b);float vs=simd_length(q.v);if(vs>45){f3 z=q.v/vs;float st=std::min(.75f,vs*.006f/(2*q.s));a=simd_normalize(mixf3(a,z,.75f));b=simd_normalize(simd_cross(a,b));d=simd_cross(a,b);a*=1+st*.6f;b*=.86f;d*=.86f;}
      float sz=q.s*MM;float sh=r.u(),s2=r.u();uint32_t mt=q.c?M_PM:M_PC;Vtx*V0=v+g*4;uint32_t*I=ix+g*12,B=base+(uint32_t)(g*4);auto ecke=[&](int j,f3 o){V0[j]=mkv(q.p+o*sz,simd_normalize(o),f2{sh,s2},mt,q.s);};
      if(T==1){static const f3 e[4]={V(1,1,1),V(-1,-1,1),V(-1,1,-1),V(1,-1,-1)};for(int j=0;j<4;j++)ecke(j,(a*e[j].x+b*e[j].y+d*e[j].z)*r.r(.72f,1.28f));static const uint8_t F[12]={0,1,2,0,2,3,0,3,1,1,3,2};for(int j=0;j<12;j++)I[j]=B+F[j];}
      else if(T==2){float l=q.c?r.r(1.4f,2.5f):r.r(1.1f,1.7f);f3 e[6]={a*l,-a*l,b*1.35f,-b*1.35f,d*1.35f,-d*1.35f};for(int j=0;j<6;j++)ecke(j,e[j]*r.r(.70f,1.2f)+(a*r.r(-.22f,.22f)+b*r.r(-.22f,.22f)+d*r.r(-.22f,.22f)));ecke(6,e[0]);ecke(7,e[0]);static const uint8_t F[24]={0,2,4,2,1,4,1,3,4,3,0,4,2,0,5,1,2,5,3,1,5,0,3,5};for(int j=0;j<24;j++)I[j]=B+F[j];}
      else{float l=r.r(1.2f,2.4f),h=r.r(.6f,1.1f),k=r.r(-.5f,.5f);for(int j=0;j<8;j++){float sx=j&1?1:-1,sy=j&2?1:-1,sz2=j&4?1:-1;ecke(j,a*(sx*l*r.r(.62f,1.05f)+k*sy)+b*(sy*r.r(.6f,1.05f))+d*(sz2*h*r.r(.55f,1.05f)));}for(int j=8;j<12;j++)ecke(j,a);static const uint8_t F[36]={0,2,1,1,2,3,4,5,6,5,7,6,0,1,4,1,5,4,2,6,3,3,6,7,0,4,2,2,4,6,1,3,5,3,7,5};for(int j=0;j<36;j++)I[j]=B+F[j];}
      g+=T;}});
  if(getenv("ZEIT"))fprintf(stderr,"[Körner %.2f Mio. Teile] ",tot/1e6);return tot;}
bool bett(Bed&B,const char*){B.H.assign(240*260,0);return true;}
const Lage L=[]{Lage l{"spiegel",-134,bett,kamera,licht,material,kulisse,dinge,koerner,nullptr,false,false,false};l.koerper=false;l.fein=.02f;l.bild=bild;return l;}(); // neue Felder mit Namen, damit weitere Felder in lage.h nichts verschieben
MELDE(L)
}
