#include <metal_stdlib>
using namespace metal;
// Innenwelt wie unterm Rasterelektronenmikroskop: Kanten hell, Flächen grau, alles scharf, Tiefe versinkt im Schwarz
struct U{float t,amp,eng,matt,fov,R,hell,z0;int mode,n,w,h,spp,seed,va,sub;float3 cp,cx,cy,cz,cv;};
struct D{packed_float3 p;float r;packed_float3 a;float k;packed_float3 b;float s;packed_float3 v;float x;}; // k: 0 Blutkörperchen, 1 weißer Splitter, 2 schwarzer Brocken, 3 Bläschen, 4 leeres Bläschen, 5 Stechapfelzelle
static uint hs(uint x){x^=x>>16;x*=0x7feb352dU;x^=x>>15;x*=0x846ca68bU;x^=x>>16;return x;}
static float h3(int3 q){return float(hs(uint(q.x*73856093)^uint(q.y*19349663)^uint(q.z*83492791)))/4294967296.0;}
static float vn(float3 p){int3 i=int3(floor(p));float3 f=fract(p);f=f*f*(3-2*f);float r=0;for(int k=0;k<8;k++){int3 o=int3(k&1,(k>>1)&1,k>>2);float3 w=mix(1-f,f,float3(o));r+=w.x*w.y*w.z*h3(i+o);}return r;}
static float fbm(float3 p){return vn(p)*.55+vn(p*2.1+7)*.28+vn(p*4.3+3)*.17;}
static float smin(float a,float b,float k){float h=max(k-abs(a-b),0.f)/k;return min(a,b)-h*h*k*.25;}
static float2 bieg(float z){return float2(1.5*sin(z*.085),1.1*sin(z*.061+1.3));}
static float puls(float t){const float B=60./172.59;float b=fmod(t/B+400,4.f);float d=(b<2.5?b:b-2.5)*B;return exp(-d*5)*(1-exp(-d*22))*1.9;}
// feines Detail verschwindet, bevor es kleiner als ein Bildpunkt wird: kein Rauschen
static float fd(float freq,float foot){return clamp(1.5-freq*foot*1.8,0.f,1.f);}
static int mo(int a,int b){return ((a%b)+b)%b;}
// ---------------------------------------------------------------- Gefäßwand: längliche Zellen mit Kernbuckel, Säumen, Längsfalten und Zotten
constant int NU=12;
static float zellwand(float2 q,thread float&kern,thread float&id){float2 g=floor(q);float a=9,b=9;for(int y=-1;y<=1;y++)for(int x=-1;x<=1;x++){float2 c=g+float2(x,y);int cx=mo(int(c.x),NU);float2 o=c+.5+.70*(float2(h3(int3(cx,int(c.y),1)),h3(int3(cx,int(c.y),2)))-.5);float d=length(q-o);if(d<a){b=a;a=d;id=h3(int3(cx,int(c.y),3));}else b=min(b,d);}kern=a;return b-a;}
static float blutwand(float3 p,constant U&u,bool fein,float foot){float2 c=p.xy-bieg(p.z);float r=length(c),th=atan2(c.y,c.x);float R=u.R*(1+.05*sin(p.z*.31+.6))-u.amp*puls(u.t-(p.z-u.z0)*.012);
  float k,id;float2 q=float2(th*float(NU)/6.28318,p.z*.115);q.x+=.35*sin(p.z*.35+q.y*2)*.5;float n=zellwand(q,k,id);float d=R-r-.38*exp(-k*k*11)-.10*exp(-n*n*150)-.55*(vn(float3(cos(th)*2.2,sin(th)*2.2,p.z*.22))-.5);
  // Falten längs, wenn sich das Gefäß zusammenzieht deutlicher
  float s=th*6.;float fa=vn(float3(cos(th)*9,sin(th)*9,p.z*.30+id*9));d-=(.16+.22*u.eng)*(fa-.5);
  if(fein){float3 w=float3(cos(th)*6,sin(th)*6,p.z);float f1=vn(float3(w.xy*2.6+id*7,p.z*.8)),f2=vn(float3(w.xy*6.2,p.z*2.1+id*5));d-=.11*fd(2.6,foot)*(f1-.5)+.055*fd(6.,foot)*(f2-.5)+.022*fd(17.,foot)*(vn(float3(w.xy*17.,p.z*9.))-.5);
}
  float zf=fd(2.6,foot);if(zf>0&&d<.45){float2 g=float2(s,p.z)*1.9;float2 gi=floor(g);float mm=0;for(int y=-1;y<=1;y++)for(int x=-1;x<=1;x++){int2 ci=int2(gi)+int2(x,y);float hh=h3(int3(ci,17));if(hh>.24)continue;float2 o=float2(ci)+.5+.7*(float2(h3(int3(ci,18)),h3(int3(ci,19)))-.5);float dd=length((g-o)*float2(1,.7));mm=max(mm,(.6+2*hh)*exp(-dd*dd*16));}d-=.20*zf*mm;}
  return d*.62;}
// ---------------------------------------------------------------- Synapse: oben der sendende Knopf mit Stiel nach oben, unten die empfangende Haut
static float oben0(float3 p){return length(p*float3(.5,1,.5)-float3(0,7.4,0))-5.9-.60*(fbm(p*.8+3)-.5);}
static float unten0(float3 p){return p.y+1.35+.022*dot(p.xz,p.xz)-.75*(fbm(p*.7+11)-.5);}
constant float GR=1.15;
static float synwand(float3 p,constant U&u,bool fein,float foot){float o=oben0(p),un=unten0(p);
  if(o<1.2){ // Rückwege (Trichter) und offene Krater verschmolzener Bläschen
    float2 g=floor(p.xz/GR);for(int y=-1;y<=1;y++)for(int x=-1;x<=1;x++){int2 ci=int2(g)+int2(x,y);float ty=h3(int3(ci,5));if(ty>.80)continue;float2 c=(float2(ci)+.5+.55*(float2(h3(int3(ci,6)),h3(int3(ci,7)))-.5))*GR;float hh=h3(int3(ci,8));float ra=ty<.48?.17+.07*hh:.13+.14*hh;float2 v=p.xz-c;ra*=1+.16*sin(atan2(v.y,v.x)*3+hh*9);float ro=length(v);if(ty<.48)o+=.62*(1-smoothstep(.0,ra*1.15,ro))-.17*exp(-pow((ro-ra*1.35)/.085,2.f));else o+=.42*pow(max(0.f,1-ro*ro/(ra*ra*1.3)),1.6f)-.06*exp(-pow((ro-ra*1.1)/.05,2.f));}}
  float ax=max(length(p.xz-float2(1.2*sin(p.y*.3),0))-2.3,7.5-p.y);o=smin(o,ax,2.2);
  // Fasern weit hinten, damit der Raum nicht leer ist
  float f1=length(p.yz-float2(.6+1.3*sin(p.x*.23+1),10.5+1.5*sin(p.x*.17)))-(.75+.25*sin(p.x*.6)),f2=length(p.yz-float2(-1.6+.22*p.x+.6*sin(p.x*.31),14.))-1.0,f3=length(p.yz-float2(2.2-.16*p.x+.5*sin(p.x*.4),17.))-.8;float fa=min(f1,min(f2,f3))-.25*(vn(p*1.3)-.5);
  if(fein){float a=fd(5,foot),b=fd(14,foot);o-=.085*a*vn(p*float3(5,5,5))+.030*b*vn(p*14.);float kn=vn(p*3.4+5);un-=.07*kn*kn+.045*a*vn(p*6.+5)+.05*fd(9,foot)*pow(vn(p*8.+2),2.f)+.030*b*vn(p*15.);fa-=.06*vn(p*float3(1.2,5,5));}
  return min(o*(o<1.3?.40:.62),min(un,fa)*.62);}
static float wand(float3 p,constant U&u,bool fein,float foot){return u.mode==0?blutwand(p,u,fein,foot):synwand(p,u,fein,foot);}
// ---------------------------------------------------------------- Kristallbruch: ebene Flächen, scharfe Kanten, Bruchstufen aus zwei versetzten Körpern
static float poly(float3 q,float3 s,uint sd,float weit,thread float&ka){float e1=-9,e2=-9;for(int i=0;i<10;i++){float v;if(i<3){float g=abs(q[i])-s[i];v=g;}else{uint h=hs(sd+uint(i)*977u);float z=float(h&1023u)/511.5-1,f=float((h>>10)&1023u)/1023.*6.28318,o=float((h>>20)&1023u)/1023.;float3 n=float3(sqrt(max(0.f,1-z*z))*float2(cos(f),sin(f)),z);float3 m=normalize(n/s);v=dot(q,m)-(.50+.36*o+weit)/length(n/s);}if(v>e1){e2=e1;e1=v;}else e2=max(e2,v);}ka=e1-e2;return e1;}
constant int NF=30;
static float ding(float3 p,thread const D&d,constant U&u,bool fein,float foot,thread float&ka){float3 q=p-float3(d.p),a=d.a,b=d.b,c=cross(a,b);q=float3(dot(q,b),dot(q,c),dot(q,a))/d.r;float e;ka=9;foot/=d.r;
  if(d.k<.5){float dr=u.eng*(.10+.12*fract(d.s*37.));q.x*=1-dr;q.y*=1+dr*.8;float l=length(q.xy);float bend=(.16*(d.s-.5)+.55*u.eng*(fract(d.s*91.)-.5))*(q.x*q.x-q.y*q.y);q.z-=bend;float2 w=float2(l-.66,q.z);float tor=length(w)-.30;float sch=max(abs(q.z)-.125,l-.66);e=smin(tor,sch,.22);if(fein)e-=.022*(fbm(q*5+d.s*9)-.5)+.007*fd(26,foot)*vn(q*26+d.s*3);e*=.80;}
  else if(d.k>4.5){ // Stechapfelzelle: gleichmäßig verteilte, stumpfe Höcker
    float3 v=q*float3(1,1,1.28);float l=length(v);float3 n=v/max(l,1e-4f);float m=0;if(l>.4)for(int i=0;i<NF;i++){float z=1-(2*i+1)/float(NF),f=i*2.39996+d.s*40;float3 k=float3(sqrt(1-z*z)*float2(cos(f),sin(f)),z);float x=1-dot(n,k);m+=exp(-x*x*650-x*16);}e=l-.70-.27*min(m,1.1f);if(fein)e-=.016*(fbm(q*6+d.s*9)-.5);e*=.52;}
  else if(d.k<2.5){bool w=d.k<1.5;uint sd=hs(uint(d.s*1e6));float h1=float(sd&255u)/255.,h2=float((sd>>8)&255u)/255.,hh=float((sd>>16)&255u)/255.;float3 s=w?float3(.90,.34+.22*h1,.10+.16*h2):float3(.78,.42+.22*h1,.34+.22*h2);
    float k1,k2;e=poly(q,s,sd,0,k1);float3 o=float3((h2-.5)*.5,(hh-.5)*.3,.0)*s;float e2=poly(q-o,s*float3(.62+.2*hh,.66,1.32),sd+31u,.10,k2);ka=k1;if(e2<e){e=e2;ka=k2;}
    if(fein){if(w)e+=.005*fd(16,foot)*vn(q*float3(2.5,16,16));else e+=.0035*fd(6,foot)*sin(length(q-float3(.9*(h1-.5),.8,.5*(hh-.5)))*19.+3*vn(q*3));}}
  else if(d.k<3.5){float3 v=q*float3(1,1+.55*(d.s-.15),1);e=length(v)-.92+.30*(vn(q*1.5+d.s*20)-.5);if(fein)e-=.10*fd(4,foot)*vn(q*4+d.s*9);e*=.8;}
  else{ // leeres Bläschen: zusammengefallener Sack mit Delle und Knitterfalten
    float3 v=q;v.z+=.25*(vn(q*1.3+d.s*31)-.5);float ao=length(v*float3(1,1.1,2.1))-.92;float de=length(v-float3(.1,.05,.62))-.66;float kn=.16*(vn(q*float3(3.2,3.2,1.5)+d.s*17)-.5);float h=max(.18-abs(ao+de),0.f)/.18;e=max(ao*.5,-de)+h*h*.045;e+=kn;if(fein)e+=.05*(vn(q*7+d.s*5)-.5);e*=.62;}
  return e*d.r;}
constant int LM=56;
struct L{int n;float ta,gr;int i[56];};
static float szene(float3 p,constant U&u,device const D*ds,thread const L&l,thread int&w,bool fein,float foot,thread float&ka){float d=wand(p,u,fein,foot);w=-1;ka=9;for(int k=0;k<l.n;k++){D o=ds[l.i[k]];o.p=packed_float3(float3(o.p)+float3(o.v)*l.ta);float g=length(p-float3(o.p))-o.r*1.22;if(g>max(l.gr,d))continue;if(g>l.gr){d=g;w=l.i[k];continue;}float kk;float e=ding(p,o,u,fein,foot,kk);bool weich=o.k>2.5&&o.k<4.5;if(e<d){w=l.i[k];ka=kk;}d=weich?smin(d,e,.12):min(d,e);}return d;}
kernel void innen(constant U&u[[buffer(0)]],device const D*ds[[buffer(1)]],device float*out[[buffer(2)]],uint2 id[[thread_position_in_grid]]){float sum=0;for(int s=0;s<u.spp;s++){uint se=hs(id.x+id.y*7919u+uint(s+u.seed)*104729u);float2 j=float2(float(se&65535u),float(se>>16))/65535.;float2 q=(float2(id)+j-.5*float2(u.w,u.h))/float(u.h)*2;q.y=-q.y;const float ta=float(hs(se+77u)>>8)/16777216.;float3 ro=u.cp+u.cv*ta,rd=normalize(u.cz+u.fov*(u.cx*q.x+u.cy*q.y));const float px=u.fov*2/float(u.h);
    L l;l.n=0;l.ta=ta;l.gr=.25;float tm=u.mode?45:56;for(int i=0;i<u.n&&l.n<LM;i++){float3 oc=float3(ds[i].p)+float3(ds[i].v)*ta-ro;float b=dot(oc,rd),R=ds[i].r*1.25;if(b<-R)continue;if(length_squared(oc)-b*b<R*R)l.i[l.n++]=i;}
    float t=.05,kk;int w=-1;bool hit=false;float tv=t;for(int k=0;k<320&&t<tm;k++){float d=szene(ro+rd*t,u,ds,l,w,false,px*t,kk);if(d<.00022*t+.0004){hit=true;if(d<-.0004){float lo=tv,hi=t;for(int b=0;b<7;b++){float mi=.5*(lo+hi);if(szene(ro+rd*mi,u,ds,l,w,false,px*mi,kk)<0)hi=mi;else lo=mi;}t=hi;}break;}tv=t;t+=d;}if(!hit&&t>=tm)continue;
    float3 p=ro+rd*t;const float foot=px*t,e=max(.004f,foot*.8);float2 k=float2(1,-1);int z;float ka,kx;float3 n=normalize(k.xyy*szene(p+k.xyy*e,u,ds,l,z,true,foot,ka)+k.yyx*szene(p+k.yyx*e,u,ds,l,z,true,foot,kx)+k.yxy*szene(p+k.yxy*e,u,ds,l,z,true,foot,kx)+k.xxx*szene(p+k.xxx*e,u,ds,l,z,true,foot,kx));
    szene(p,u,ds,l,z,false,foot,ka);w=z;
    L m;m.n=0;m.ta=ta;m.gr=.95;for(int i=0;i<u.n&&m.n<LM;i++)if(length_squared(float3(ds[i].p)+float3(ds[i].v)*ta-p)<(ds[i].r*1.2+1.5)*(ds[i].r*1.2+1.5))m.i[m.n++]=i;float ao=0,g=1;for(int a=1;a<=5;a++){float h=.055*a*a+.05;int zz;float d=szene(p+n*h,u,ds,m,zz,false,foot,kx);ao+=g*max(0.f,h-d)/h;g*=.80;}ao=clamp(1-ao*.36,0.f,1.f);
    float nv=clamp(-dot(n,rd),0.f,1.f);float ty=w<0?-1:ds[w].k;float kante=pow(1-nv,2.2);float seite=.5+.5*dot(n,normalize(u.cx*-.75+u.cy*.55-u.cz*.15));float alb=.40,ks=.62;
    if(ty<0){alb=u.mode==0?.27+.10*u.matt:.29;ks=u.mode==0?.42:.44;if(u.mode==1&&t>16.5){alb=.06;ks=.95;}}else if(ty>4.5){alb=.44;ks=.60;}else if(ty>.5&&ty<1.5){alb=.72-.26*u.matt;ks=.42;}else if(ty>1.5&&ty<2.5){alb=.014;ks=.07;}else if(ty>2.5&&ty<3.5){alb=.46;ks=.60;}else if(ty>3.5){alb=.16;ks=.46;}
    if(ty<.5||ty>4.5){ks*=1-.45*u.matt;alb*=1-.25*u.matt;}
    float gl=0;if(ty>.5&&ty<2.5){float r=ds[w].r;float3 hh=normalize(normalize(u.cx*-.6+u.cy*.7-u.cz*.4)-rd);float ndh=max(0.f,dot(n,hh));float ew=max((ty<1.5?.030:.016)*r,foot*1.1);float li=(1-smoothstep(0.f,ew,ka*r))*clamp(r/(foot*9),0.f,1.f);gl=ty<1.5?.28*pow(ndh,18.f)+.26*li:.20*pow(ndh,9.f)+.055*li*clamp(r/(foot*24),0.f,1.f);}
    float li0=.22+.95*seite*seite;if(u.mode==1)li0+=.55*max(0.f,-dot(n,u.cy));if(ty>.5&&ty<1.5)li0=.42+.75*seite*seite;float c=(alb*li0+ks*kante)*ao*ao+gl*ao;float fern=u.mode==0?exp(-max(0.f,t-4.)*.088)*(1-smoothstep(38.f,50.f,t)):exp(-max(0.f,t-11)*.16);sum+=min(c,1.6f)*fern*u.hell;}
  out[id.y*u.w+id.x]+=sum/float(u.spp*u.sub);}
// ---------------------------------------------------------------- Röntgen: Schädel als Dichte, entlang des Strahls aufsummiert
struct R{float ca,sa,cb,sb,Z,oy,eye;int w,h;};
static float seg(float3 p,float3 a,float3 b,float3 s){float3 d=b-a;float h=clamp(dot(p-a,d)/dot(d,d),0.f,1.f);return length((p-a-d*h)/s);}
static float inn(float e,float w){return 1-smoothstep(1-w,1+w,e);}
static float dichte(float3 p){float3 r0=p;p+=.030*(float3(vn(p*3.1),vn(p*3.1+9),vn(p*3.1+17))-.5);float x=abs(p.x);float3 q=float3(x,p.y,p.z);float d=0;
  float rx=.795-.06*smoothstep(.15,-.45,p.y);
  // Weichteile
  d+=.34*max(inn(length((p-float3(0,-.02,.02))/float3(rx+.07,1.02,1.04)),.05),max(inn(length(float2(p.x,p.z+.12)/float2(.50,.55)),.06)*step(p.y,-.5),inn(length((p-float3(0,-.72,.36))/float3(.70,.66,.62)),.06)));
  // Schädeldach mit wechselnder Dicke und Nähten
  float3 k=(p-float3(0,.18,-.05))/float3(rx,.775,.95);float l=length(k);float di=.075+.025*vn(p*4);float un=p.z>.05?smoothstep(-.12,.02,p.y):smoothstep(-.62,-.48,p.y);float sh=inn(l,.012)*(1-inn(l/(1-di),.018))*un;float na=1;
  if(p.z<-.1){float zz=.045*(vn(float3(p.y*22,x*22,3))-.5)+.02*(vn(float3(p.y*60,x*60,5))-.5);na-=.55*exp(-pow((p.y-.42+.95*x+zz)/.013,2.f));}na-=.45*exp(-pow((p.x+.03*(vn(float3(p.y*26,p.z*26,1))-.5))/.010,2.f))*step(.45,p.y);
  d+=5.2*sh*na*(.75+.5*vn(p*7));
  // Schädelbasis und Felsenbein
  d+=2.0*inn(length((p-float3(0,-.115+.10*x*x*4+.06*cos(p.z*3),.36))/float3(.60,.05,.44)),.5)+2.4*inn(length((q-float3(.36,-.33,.02))/float3(.30,.035,.30)),.3)+3.2*inn(length((p-float3(0,-.30,-.02))/float3(.20,.10,.20)),.2);
  float fb=seg(q,float3(.17,-.33,.02),float3(.60,-.23,-.24),float3(.085,.075,.09));d+=6.5*inn(fb,.18)*(1-.8*inn(length((q-float3(.42,-.265,-.12))/float3(.035,.03,.05)),.3));
  d+=3.6*inn(length((q-float3(.66,-.45,-.24))/float3(.10,.17,.15)),.15)*smoothstep(.25,.6,vn(p*22));
  // Augenhöhlen: dichter Rand, dünne Wände nach hinten
  float2 o=(q.xy-float2(.325-.05*(.75-p.z),-.215))/float2(.215,.185);o.y+=.16*o.x;o.x+=.10*o.y;float lo=pow(pow(abs(o.x),2.5)+pow(abs(o.y),2.5),.4);float ko=mix(.35,1.,clamp((p.z-.1)/.6,0.f,1.f));float inz=smoothstep(.08,.14,p.z)*(1-smoothstep(.78,.84,p.z));d+=inz*(1.6+5.5*smoothstep(.52,.72,p.z)*(.55+.9*vn(p*5+4))*mix(.75,1.25,smoothstep(-.35,.35,o.y)))*exp(-pow((lo/ko-1.05)/mix(.09,.13,smoothstep(-.35,.35,o.y)),2.f));
  // Stirnhöhlen, Jochbein, Oberkiefer, Nase
  float nas=inn(length((p-float3(0,-.49,.60))/float3(.115-.05*smoothstep(-.5,-.2,p.y),.235,.42)),.08);float kh=inn(length((q-float3(.27,-.545,.55))/float3(.125,.15,.20)),.10);float ok=inn(length((p-float3(0,-.60,.52))/float3(.43,.27,.30)),.08)*step(p.y,-.34);d+=2.6*ok*(1-nas)*(1-kh)+1.6*exp(-pow((length((q-float3(.27,-.545,.55))/float3(.125,.15,.20))-1)/.08,2.f))*step(.3,p.z);
  d+=3.8*nas*exp(-pow((p.x-.012*sin(p.y*14))/.009,2.f))+1.5*nas*inn(length((q.xy-float2(.062,-.56))/float2(.030,.055)),.4)+1.5*nas*inn(length((q.xy-float2(.055,-.43))/float2(.025,.05)),.4);
  d-=.8*d*inn(length((q-float3(.10+.02*sin(p.x*9),.045,.83))/float3(.10,.075,.08)),.25);
  d+=4.5*inn(seg(q,float3(.50,-.36,.62),float3(.645,-.37,.05),float3(.035,.035,.05)),.35)+2.5*inn(length((q-float3(.50,-.37,.60))/float3(.10,.10,.09)),.25);
  // Zähne im Bogen, Unterkiefer, Halswirbel
  for(int i=0;i<7;i++){float f=.11+i*.205;float3 c=float3(.315*sin(f),0,.36+.36*cos(f));float br=i<3?.034:.046;float3 v=q-c;float2 h=float2(v.x*cos(f)-v.z*sin(f),v.x*sin(f)+v.z*cos(f));float jx=.014*sin(i*7.+(p.x>0?2:0));if(p.x>0&&i==5)continue;float zo=length(float3(h.x/br,(p.y+.845+jx)/(.115-.02*smoothstep(-.8,-.7,p.y)),h.y/.05)),zu=length(float3(h.x/(br*.9),(p.y+1.055-jx)/.105,h.y/.045));d+=8.5*inn(zo,.12)*(1-.45*inn(zo*2.6,.3))+7.5*inn(zu,.12)*(1-.45*inn(zu*2.6,.3));}
  d+=(1.5+.9*vn(p*6))*inn(seg(q,float3(.585,-.42,.02),float3(.52,-.98,.14),float3(.060,.07,.17)),.35)+3.2*inn(seg(q,float3(.53,-1.02,.16),float3(.16,-1.20,.72),float3(.07,.13,.07)),.2);
  if(p.y<-.50){float y=(p.y+.60)/.185;float f=fract(y)-.5;d+=2.3*inn(length(float2(p.x/.17,(p.z+.16)/.15)),.12)*(1-smoothstep(.36,.46,abs(f)))+2.6*inn(length(float3((x-.21)/.055,f*2.4,(p.z+.22)/.09)),.25)+2.0*inn(length(float3(p.x/.035,f*2.6,(p.z+.40)/.10)),.3);}
  d*=1-.55*inz*(1-smoothstep(.75,1.,lo/ko));return max(d,0.f);}
kernel void schaedel(constant R&r[[buffer(0)]],device float*out[[buffer(2)]],uint2 id[[thread_position_in_grid]]){float sx=(float(id.x)+.5-r.w*.5)/r.Z,sy=-(float(id.y)+.5-r.h*.5)/r.Z-r.oy;float s=0;const int N=170;float j=float(hs(id.x+id.y*7919u)>>8)/16777216.;for(int i=0;i<N;i++){float z=1.12-2.24*(i+j)/N;float f=(r.eye-z)/r.eye;float3 p=float3(sx*f,sy*f,z);p=float3(p.x,p.y*r.cb+p.z*r.sb,-p.y*r.sb+p.z*r.cb);p=float3(p.x*r.ca-p.z*r.sa,p.y,p.x*r.sa+p.z*r.ca);s+=dichte(p);}out[id.y*r.w+id.x]=s*2.24/N;}
