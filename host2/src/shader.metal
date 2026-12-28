#include <metal_stdlib>
#include <metal_raytracing>
using namespace metal; using namespace raytracing;
struct Vtx{packed_float3 p,n;packed_float2 uv;uint mat;float aux;};
struct Light{float4 c,u,v,e;};
struct Frame{float4x4 cam0,cam1;float4 lens,misc,amb,fx,dom;Light L[8];float4 pj[3];}; // fx: Blitz, Zeit, Lichter, Masse an
struct Rng{uint s;float u(){s^=s<<13;s^=s>>17;s^=s<<5;return float(s>>8)*(1.0/16777216.0);}};
static uint hashu(uint x){x^=x>>16;x*=0x7feb352dU;x^=x>>15;x*=0x846ca68bU;x^=x>>16;return x;}
static float h3(int3 p){uint h=uint(p.x)*374761393u+uint(p.y)*668265263u+uint(p.z)*2246822519u;h=(h^(h>>13))*1274126177u;h^=h>>16;return float(h&0xffffff)/16777216.0;}
static float vn(float3 p){float3 i=floor(p),f=p-i;f=f*f*(3-2*f);int3 q=int3(i);
  return mix(mix(mix(h3(q),h3(q+int3(1,0,0)),f.x),mix(h3(q+int3(0,1,0)),h3(q+int3(1,1,0)),f.x),f.y),mix(mix(h3(q+int3(0,0,1)),h3(q+int3(1,0,1)),f.x),mix(h3(q+int3(0,1,1)),h3(q+int3(1,1,1)),f.x),f.y),f.z);}
static float fb(float3 p,int o){float a=.5,s=0;for(int i=0;i<o;i++){s+=a*vn(p);p=p*2.07+float3(13.1,7.7,3.2);a*=.5;}return s;}
static float3 bump(float3 n,float3 p,float f,float a,int o){float e=.35/f;float c=fb(p*f,o);float3 g=float3(fb((p+float3(e,0,0))*f,o),fb((p+float3(0,e,0))*f,o),fb((p+float3(0,0,e))*f,o))-c;return normalize(n-(g-n*dot(g,n))*a/(e*f));}
// Zellpunkte: Abstand und Richtung zum nächsten Punkt
static float4 cell(float3 p,float jit,thread float&id){int3 b=int3(floor(p-.5));float3 f=p-float3(b);float m=9;float3 d=0;for(int i=0;i<8;i++){int3 o=int3(i&1,(i>>1)&1,i>>2);int3 c=b+o;float3 q=float3(o)+.5+jit*(float3(h3(c),h3(c+int3(57,0,3)),h3(c+int3(0,91,7)))-.5)-f;float l=dot(q,q);if(l<m){m=l;d=-q;id=h3(c+int3(5,17,131));}}return float4(d,sqrt(m));}
static float4 bic(texture2d<float> t,float2 uv,sampler sm){float2 sz=float2(t.get_width(),t.get_height());float2 x=uv*sz-.5,i=floor(x),f=x-i;float2 w0=(1-f)*(1-f)*(1-f)/6,w1=(4-6*f*f+3*f*f*f)/6,w3=f*f*f/6,w2=1-w0-w1-w3;float2 g0=w0+w1,g1=w2+w3;float2 a=(i-.5+w1/g0+.0)/sz,b=(i+1.5+w3/g1)/sz;a+=0/sz;
  return (t.sample(sm,float2(a.x,a.y),level(0))*g0.x+t.sample(sm,float2(b.x,a.y),level(0))*g1.x)*g0.y+(t.sample(sm,float2(a.x,b.y),level(0))*g0.x+t.sample(sm,float2(b.x,b.y),level(0))*g1.x)*g1.y;}
// Regen auf der Scheibe: Tropfen bündeln das Licht, Schlieren dämpfen es
static float rain(float2 q,float t){float o=.80+.45*(fb(float3(q*float2(9,4),2),3)-.45)*1.6;
  for(int k=0;k<2;k++){float w=k?.047:.024;float c=floor(q.x/w);float a=h3(int3(int(c),k,3)),b=h3(int3(int(c),k,9));if(b<(k?.45:.6))continue;float x=(q.x/w-c-.5)-(a-.5)*.4-.16*sin(q.y*(18+20*a)+a*40);float hd=1.6-fract(a*7+t*(.05+.16*b*b))*2.3;float tr=q.y>hd?exp(-(q.y-hd)*2.2):0;float ww=k?.20:.17;float e=abs(x)/ww;o*=1-tr*.55*smoothstep(1.0,.55,e)+tr*.55*smoothstep(.35,.0,abs(e-1.05));float2 hq=float2(x*w,q.y-hd);float r=length(hq*float2(1,.7))/(w*.27);o=mix(o,r<.55?1.9:.25,smoothstep(1.1,.9,r));}
  for(int k=0;k<2;k++){float f=k?34:80;float id=0;float4 c=cell(float3(q*f,k*7.5+.5),.8,id);float rr=.16+.24*fract(id*13);if(id>.45){float2 dq=c.xy;float d=length(dq)/rr;o=mix(o,d<.6?1.75-.4*d:.30,smoothstep(1.08,.92,d)*smoothstep(.55,.35,abs(c.z)));}}
  return o;}
constexpr sampler smc(filter::linear,address::clamp_to_edge);
static float3 tint(int l,float3 p,float3 d,constant Frame&F,texture2d<float> film){if(l==int(F.pj[0].w)){float3 q=p-F.L[l].c.xyz;float z=dot(q,F.pj[2].xyz);if(z<.05)return 0;float2 u=float2(dot(q,F.pj[0].xyz),dot(q,F.pj[1].xyz))/z;if(any(abs(u)>1))return 0;float2 e=smoothstep(1.,.97,abs(u));return film.sample(smc,float2(u.x*.5+.5,.5-u.y*.5)).r*e.x*e.y*(1-.35*dot(u,u)*.5);}if(l==0){float k=(-1.99-p.x)/d.x;float3 q=p+d*k;return float3(clamp(rain(q.yz,F.fx.y),0.12,2.0));}if(l==1||l==2){float3 q=p+d*((-2.04-p.x)/d.x);float g=smoothstep(-.3,1.5,q.z);return mix(float3(1.0,.66,.40)*.45,float3(.42,.70,1.0),g)*(.6+.8*g);}return 1;}
struct MatDef{float4 a,b,c;};
struct Surf{float3 n,alb,f0,sss,em;float rough,trans;int kind;float3 tg;float h,bm,bn;};
static float luma(float3 c){return dot(c,float3(.3,.6,.1));}
constexpr sampler smp(filter::linear,address::clamp_to_edge);
static void weave(thread float3&n,float3 p,float f,float a){float2 q=p.xy*f;float c=cos(q.x)*cos(q.y);float2 g=float2(cos(q.x)*sin(q.y*.5+3.14159*floor(q.x/6.28318)),cos(q.y)*sin(q.x*.5+3.14159*floor(q.y/6.28318)));(void)c;float3 t=float3(g*a,0);n=normalize(n+t-n*dot(t,n));}
// Dreht einen in der Ruhelage berechneten Vektor in die bewegte Haltung
// Feine Haut: Furchenfelder, Poren, Gänsehaut. Höhe in m, nur was der Bildpunkt noch auflöst
static float2 cell2(float3 p,float jit){int3 b=int3(floor(p-.5));float3 f=p-float3(b);float m=9,m2=9;for(int i=0;i<8;i++){int3 o=int3(i&1,(i>>1)&1,i>>2);int3 c=b+o;float3 q=float3(o)+.5+jit*(float3(h3(c),h3(c+int3(57,0,3)),h3(c+int3(0,91,7)))-.5)-f;float l=dot(q,q);if(l<m){m2=m;m=l;}else m2=min(m2,l);}return sqrt(float2(m,m2));}
static float micro(float3 p,float3 k,float ft){float h=0;float3 w=p+float3(vn(p*300),vn(p*300+7),vn(p*300+13))*.0006;
  if(ft<.0011){float2 c=cell2(w*float3(780,620,700),.95);h-=k.x*6.0e-5*smoothstep(.0011,.0005,ft)*smoothstep(.24,.0,c.y-c.x);}
  if(ft<.0005){float2 c=cell2(w*2100,.95);h-=k.x*2.2e-5*smoothstep(.0005,.0002,ft)*smoothstep(.26,.0,c.y-c.x);}
  if(ft<.0012){float2 c=cell2(p*mix(430.,760.,k.z),.8);h-=1.2e-4*mix(.6,1.,k.z)*smoothstep(.0012,.0006,ft)*smoothstep(.30,.10,c.x);}
  if(k.y>0&&ft<.0022){float2 c=cell2(p*345,.62);float q=smoothstep(.40,.0,c.x);h+=k.y*2.9e-4*smoothstep(.0022,.0012,ft)*q*q;}
  return h;}
static float3 turn(float3 v,float3 a,float3 b){float c=dot(a,b);if(c>.99999||c<-.99)return v;float3 x=cross(a,b);return v*c+cross(x,v)+x*(dot(x,v)/(1+c));}
// Normale aus Anatomie und feiner Haut. st: Stärke der feinen Schicht
static float3 hautN(float3 p,float3 rn,float3 n,float2 uv,float ft,float st,constant Frame&F,texture2d<float> g0,texture2d<float> g1){float2 u=float2(uv.x,1-uv.y);float4 A=g0.sample(smp,u),B=g1.sample(smp,u);float3 g=A.xyz+B.xyz*F.pj[1].w;
  float goose=smoothstep(.36,.54,fb(p*9+3,3))*(1-B.w);float3 k=float3(.75+.6*vn(p*60),goose,B.w);if(st>0&&ft<.0022){float e=.00014;float c=micro(p,k,ft);g+=st*(float3(micro(p+float3(e,0,0),k,ft),micro(p+float3(0,e,0),k,ft),micro(p+float3(0,0,e),k,ft))-c)/e;}
  float3 a=dot(rn,n)<0?-rn:rn;float s=dot(rn,n)<0?-1.:1.;g=turn(g-a*dot(g,a),a,n)*s;return normalize(n-g);}
// ---- Zimmer: Lack mit Abplatzern, Scheibe, Stoffe, Papier ----
// Höhe der Lackschicht: 1 heil, 0 abgeplatzt. kante: wie sehr die Stelle angestoßen wird
static float lackH(float3 p,float ver,float kante){float a=fb(p*float3(34,34,17),3)+.22*fb(p*150,2),g=fb(p*2.6+4,2);return smoothstep(.0,.030,a-(.235+.30*ver*(.35+g)+kante*(.02+.15*smoothstep(.36,.56,fb(p*13+8,3)))));}
// ---- Kopf- und Fußwand: Raufaser, Wasserfleck, Klebereste, Fettschatten auf Kopfhöhe ----
static void wandspur(thread Surf&s,float3 p,float ft){const bool kopf=p.y>0;float2 q=p.xz;float n=fb(float3(q*3.3,1),4)-.5,f=fb(float3(q*21,4),3)-.5;float k=1;
  {float w=smoothstep(.0075,.0018,ft);if(w>0){float e=.0011;auto h=[&](float2 a){float2 b=a+.004*(vn(float3(a*130,2))-.5);return smoothstep(.54,.74,vn(float3(b*float2(150,210),6)))+.6*smoothstep(.60,.76,vn(float3(b.yx*float2(95,250),9)));};float h0=h(q);s.n=normalize(s.n-w*.34*float3(h(q+float2(e,0))-h0,0,h(q+float2(0,e))-h0));}} // Raufaser
  {float2 c=kopf?float2(-.92,.44):float2(.55,.55);float2 e=(q-c)/float2(1.35,1);float l=length(e)-.42-.42*n-.05*f;float r=l<0?exp(l/.050):exp(-l/.006);k*=1-.20*smoothstep(.02,-.25,l)-.46*r;l+=.11+.05*f;r=l<0?exp(l/.03):exp(-l/.005);k*=1-.26*r;float lf=smoothstep(.62,.80,vn(float3(q.x*19,q.y*.8,3)))*smoothstep(c.y+.1,c.y-.2,q.y)*smoothstep(c.y-1.15,c.y-.3,q.y)*smoothstep(.62,.30,abs(e.x));k*=1-.34*lf;} // Wasserfleck mit Rändern und Läufern
  if(kopf){float2 e=(q-float2(.10,.10))/float2(.66,.25);float l=length(e)+.8*n+.25*f;k*=1-.52*smoothstep(1.15,.20,l);} // Fettschatten über dem Kissen
  {float2 c=kopf?float2(1.04,.33):float2(-.62,.40),h=float2(.235,.33),e=q-c;e=float2(e.x+.03*e.y,e.y-.03*e.x);float2 d=abs(e)-h;float in=smoothstep(.004,-.004,max(d.x,d.y));k*=1+.30*in;k*=1-.12*exp(-abs(max(d.x,d.y))/.006); // hier hing ein Plakat
    float2 a=abs(e)-(h-float2(.012,.010));float t=max(abs(a.x)/.030,abs(a.y)/.016)+.5*f+.25*sign(e.x*e.y)*f;float kl=smoothstep(1.,.8,t);s.rough=mix(s.rough,.42,kl*.8);k*=1-.42*kl*(.6+.8*vn(float3(q*150,5)));}
  k*=1-.30*smoothstep(-.10,-.44,p.z)*(.6+1.2*(f+.4)); // unten Schmutz und Schrammen
  s.alb*=max(k,.25);}
static void zimmerstoff(thread Surf&s,constant MatDef&M,float3 p,float3 rn,float3 n,float2 uv,float ax,float3 wo,texture2d<float> wnd,constant Frame&F,float ft,float xi,bool fern){int k=s.kind;s.kind=0;if(fern&&k>20&&k!=22&&k!=26){s.alb*=k==21?.72:.80;if(k==21&&n.z>.8)s.alb=mix(s.alb,float3(.155,.145,.13),.6);return;} // im Widerschein reicht der Mittelwert
  if(k==20){float4 w=wnd.sample(smp,uv);s.alb=w.r*w.r*float3(1.03,1.0,.92);s.rough=w.g;float3 T=abs(rn.x)>.8?float3(0,1,0):abs(rn.y)>.8?float3(1,0,0):rn.z>0?float3(0,1,0):float3(1,0,0),B=abs(rn.z)>.8?(rn.z>0?float3(1,0,0):float3(0,1,0)):float3(0,0,1);float2 g=(w.ba-.50196)*2;s.n=normalize(n-T*g.x-B*g.y);if(abs(rn.y)>.8&&(p.y>2.6||p.y<-2.2))wandspur(s,p,ft);
    if(!fern&&ft<.0028){float nf=smoothstep(.0028,.0012,ft);s.n=bump(s.n,p,520,.10*nf,2);s.alb*=1+.22*nf*(vn(p*900)-.5);}return;}
  if(k==21){float ver=M.c.y,me=M.c.z;float h=lackH(p,ver,ax);float gr=fb(p*7+9,3),lauf=fb(p*float3(46,46,2.2)+5,3);float3 c=s.alb*(.78+.38*gr)*(1-.30*smoothstep(.45,.70,lauf)*(1-abs(n.z)));
    float2 cr=cell2(p*float3(120,120,46)+fb(p*40,2)*2.2,.9);float ris=smoothstep(.07,.015,cr.y-cr.x)*smoothstep(.38,.56,fb(p*5+2,3))*(1-me);c*=1-.55*ris*step(ft,.006);
    float3 u=me>.5?mix(float3(.115,.062,.034),float3(.035,.022,.016),fb(p*60,3)):mix(float3(.19,.165,.13),float3(.075,.062,.05),smoothstep(.3,.7,fb(p*float3(300,300,300)*float3(1,.06,.06),2)*.6+.4*fb(p*24,3)));
    if(me>.5){float rl=smoothstep(.50,.66,fb(p*float3(70,70,3.0)+3,3))*smoothstep(.34,.60,fb(p*4+1,2));c=mix(c,float3(.12,.066,.036)*(.7+.6*gr),rl*.75);}
    s.alb=mix(u,c,h);s.rough=mix(.92,saturate(s.rough+.45*(gr-.40)+.25*ris),h);s.f0=mix(float3(.025),s.f0,h);
    if(ft<.005){float e=.0008;float3 g=float3(lackH(p+float3(e,0,0),ver,ax),lackH(p+float3(0,e,0),ver,ax),lackH(p+float3(0,0,e),ver,ax))-h;s.n=normalize(n-(g-n*dot(g,n))*.75);s.n=bump(s.n,p,46,.05+.06*(1-h),3);}
    float st=smoothstep(.55,.95,n.z);if(st>0){float d=smoothstep(.22,.60,fb(p*16+7,3));s.alb=mix(s.alb,float3(.155,.145,.13),st*(.35+.55*d));s.rough=mix(s.rough,.95,st*(.5+.5*d));}
    float fe=smoothstep(.50,.72,fb(p*11+13,3));s.alb*=1-.34*fe;return;}
  if(k==22){ // Scheibe: Fresnel, Schlieren vom Wischen, Tropfen, unten Kondenswasser, Fingerspuren, Sprung
    float2 q=p.yz;float zu=q.y>.45?.62:-.30,zo=q.y>.45?1.48:.30;float tr=rain(q,F.fx.y);float hu=(q.y-zu);float unten=smoothstep(.20+.10*fb(float3(q.x*5,1,2),3),.0,hu);
    float wi=smoothstep(.52,.70,fb(float3(q.x*4+q.y*3+1.5*vn(float3(q*2.1,9)),(q.y-q.x*.35+.12*sin(q.x*5))*30,3),3)),gr=fb(float3(q*2.6,5),4);float d=.012+.060*smoothstep(.40,.74,gr)+.035*wi;
    float bx=q.x*41+1.3*vn(float3(q.x*9,q.y*14,2)),lang=.05+.20*pow(h3(int3(int(floor(bx)),3,int(zu*9))),2.);float bahn=step(.72,h3(int3(int(floor(bx)),7,int(zu*9))))*smoothstep(.5,.28,abs(fract(bx)-.5))*smoothstep(0.,.03,lang-hu);float beschl=unten*(.17+.16*fb(float3(q*70,4),2)+.10*smoothstep(.45,.6,fb(float3(q*9,7),3)));d=max(d,beschl*(1-.8*bahn));float ry=min(min(abs(q.x-(q.y>.45?1.74:1.34)),abs(q.x-2.72)),min(abs(q.x-2.18),min(abs(q.y-zu),abs(q.y-zo))));d+=.24*exp(-ry/.011)*(.4+fb(float3(q*30,6),3));
    for(int i=0;i<6;i++){float2 c=float2(1.86+.052*i+(i>3?.25:0.)+.02*h3(int3(i,1,1)),.93+.05*h3(int3(i,2,1))-(i>3?.10:0.));float2 e=q-c;e=float2(e.x+.35*e.y,e.y);float l=length(e*float2(1,.72));if(l<.011)d+=.16*smoothstep(.011,.008,l)*(.45+.55*sin((l+.0012*fb(float3(q*200,1),2))*3600));}
    {float l=9;const float2 S[7]={float2(1.742,.70),float2(1.80,.735),float2(1.862,.80),float2(1.93,.832),float2(1.99,.91),float2(2.045,.985),float2(2.10,1.153)};for(int i=0;i<6;i++){float2 a=S[i],b=S[i+1]-a,e=q-a;float t=saturate(dot(e,b)/dot(b,b));l=min(l,length(e-b*t));}{float2 a=S[2],b=float2(2.02,.70)-a,e=q-a;l=min(l,length(e-b*saturate(dot(e,b)/dot(b,b))));}if(l<.0016)d+=.8*smoothstep(.0016,.0005,l);}
    if(xi<saturate(d)){s.alb=float3(.30,.29,.27);s.rough=.9;s.trans=.72;s.f0=0;s.em=.10*fract(F.pj[2].w)*float3(1);s.n=n;}else{s.kind=1;s.f0=float3(.04);s.alb=float3(clamp(.42+.52*tr,.30,1.22));s.n=normalize(n+.004*(float3(0,fb(float3(q*7,1),2),fb(float3(q*7,9),2))-.4));}return;}
  if(k==23){float2 f=(F.pj[2].w<2?float2(3997,4275):float2(5801,4275));float3 d=-wo;float3 q=p+d*((-45-p.x)/min(d.x,-.02));float2 u=(f+clamp((q.yz-float2(-8,-22))*25,float2(4),float2(1796,1096)))/float2(8192,6440);float v=wnd.sample(smp,u).r;s.em=v*v*4*fract(F.pj[2].w)*float3(.92,1,1.10);s.alb=0;s.f0=0;s.rough=1;return;}
  if(k==24){float3 c=s.alb*(.80+.36*fb(p*4.1+2,4));float fl=fb(p*3.0+21,4);float e=(fl-.50)/.012;c*=1-.34*(e>0?exp(-e*.9):exp(e*.30))-.16*step(0.,e);c*=1-.30*smoothstep(.45,-.35,p.z)*(.4+fb(p*13,3));float2 q=float2(p.y,p.z);(void)q;s.alb=c;s.n=bump(n,p,70,.10,2);if(ft<.0016)weave(s.n,p.yzx,5200,.30*smoothstep(.0016,.0005,ft));s.rough=.95;s.f0=float3(.02);return;}
  if(k==25){float a=fb(p*21,4),b=fb(p*140+3,2);float3 c=s.alb*(.74+.36*a+.22*b);c=mix(c,float3(.23,.215,.19),smoothstep(.52,.60,fb(p*float3(13,13,24)+8,4))*M.c.y);s.alb=c;s.n=bump(n,p,60,.12,3);return;}
  if(k==26){float v=wnd.sample(smp,uv).r;float kn=fb(p*32,3);s.alb=v*v*(p.z<-.2?.24:.55)*float3(1.02,1,.94)*(.76+.34*kn)*(1-.35*smoothstep(.55,.72,fb(p*17+3,4))*M.c.y);if(p.z<-.2){s.rough=.9;s.f0=float3(.014);}s.n=bump(n,p,80,.08+.10*M.c.y,3);return;}
  if(k==27){float u=abs(rn.x)>abs(rn.y)?p.y:p.x;float st=step(.55,fract(u*31))*.5+step(.80,fract(u*31+.35))*.5;float3 c=s.alb*(1-.34*st)*(.80+.34*fb(p*5,4));float f=fb(p*float3(6.5,6.5,9)+31,4);float e=(f-.49)/.014;c*=1-.42*(e>0?exp(-e*1.0):exp(e*.25))-.22*step(0.,e);c*=1-.30*smoothstep(-.12,-.24,p.z);s.alb=c;s.n=bump(n,p,110,.12,2);return;}
  if(k==28){float a=fb(p*float3(24,24,24),3),b=vn(p*620);s.alb*=(.45+.9*a)*(.55+.9*b);s.alb=mix(s.alb,float3(.15,.14,.125),.45*smoothstep(.50,.72,fb(p*9+2,4)));s.n=bump(n,p,380,.40,2);return;}
}
// ---- Spuren auf Laken (1) und Kissen (3): Faktor auf die Stofffarbe ----
static float rand1(float d,float b){return d<0?exp(d/(b*3.2)):exp(-d/(b*.45));} // getrockneter Rand: innen weich, außen scharf
static float bettspur(float3 p,uint m){float2 q=p.xy;float k=1,n=fb(float3(q*9,3),4)-.5,f=fb(float3(q*34,7),3)-.5;
  if(m==1){ // graue Liegespur um Rumpf und Arme, kein sauberer Umriss
    float a=length((q-float2(.02,1.22))/float2(.34,.52)),b=length((q-float2(-.40,1.30))/float2(.36,.15)),c=length((q-float2(.42,1.50))/float2(.30,.17));float d=min(a,min(b,c))+.55*n+.14*f;k*=1-.40*smoothstep(1.12,.55,d);
    float ab=fb(float3(q.x*3.1+q.y*1.2,q.y*17-q.x*6,11),4);k*=1-.24*smoothstep(.50,.72,ab); // Abrieb in Zugrichtung
    {float2 e=q-float2(-.585,1.455);float l=length(e*float2(1,1.15))+.0016*(vn(p*520)-.5);k*=1-.55*smoothstep(.0125,.0045,l);k*=1-.93*smoothstep(.0048,.0036,l);} // Brandloch
    {float2 r=float2(.86,.51),e=q-float2(-.66,1.53);float u=dot(e,r),v=dot(e,float2(-r.y,r.x))+.012*sin(u*21);float h=smoothstep(0.,.02,u)*smoothstep(.17,.05,u)*smoothstep(.026,.006,abs(v)+.020*(f+.1));k*=1-.85*h*(.45+.9*vn(float3(u*40,v*420,2)));} // mit dem Finger verwischte Asche
    {float2 e=q-float2(-.415,1.845);float l=length(e)+.006*n,w=atan2(e.y,e.x);k*=1-.62*rand1(l-.036,.0018)*smoothstep(-.9,.4,sin(w+1.1)+.8*f);} // Rand vom Glas, nur zum Teil getrocknet
    {float2 e=(q-float2(.62,1.27))/float2(1,.8);float l=length(e)-.085-.075*n-.018*f;k*=1-.10*step(l,0.)-.34*rand1(l,.0032);} // verschüttetes Wasser
  }else{ // Speichel und Schweiß neben dem Mund, zwei Ränder übereinander
    {float2 e=(q-float2(.215,1.725))/float2(1.1,.85);float l=length(e)-.055-.055*n-.012*f;k*=1-.13*step(l,0.)-.38*rand1(l,.0024);}
    {float2 e=(q-float2(.045,1.80))/float2(1.25,.8);float l=length(e)-.120-.11*n-.02*f;k*=1-.12*step(l,0.)-.30*rand1(l,.0032);}
  }return k;}
// ---- Dusche (nur wenn F.fx.w<0, Lage::nass): Rinnsale, haftende Tropfen, Wasserfilm; dazu zwei Schlieren Schwarz und Weiß den Rücken hinunter. Alles in der Ruhelage des Körpers.
static void nasseHaut(thread Surf&s,float3 p,float3 rn,float3 n,float ft,float t){float3 a=dot(rn,n)<0?-rn:rn;const bool arm=abs(p.x)>.215&&p.z>.70;float3 d=arm?normalize(float3(sign(p.x)*.74,0,-.67)):float3(0,0,-1);float3 cd=abs(a.y)>.55||(!arm&&abs(a.z)>.7)?(arm?normalize(float3(.67,0,sign(p.x)*.74)):float3(1,0,0)):float3(0,1,0);
  float L=dot(p,d),c=dot(p,cd);float3 g=0;float cov=0,rg=.27+.34*fb(p*31,3);
  for(int k=0;k<3;k++){float w=k==0?.034:k==1?.021:.0125,sd=k*31+(arm?7:0);float wa=(vn(float3(L*13,k*5.1,c*9))-.5)*1.5+(vn(float3(L*47,k*9.3,c*21))-.5)*.42;float u=c/w+wa,col=floor(u);float h1=h3(int3(int(col),int(sd),1)),h2=h3(int3(int(col),int(sd),2)),h4=h3(int3(int(col),int(sd),4));if(h1<.40)continue;
    float P=.22+.40*h2,v=.030+.16*h4*h4,ph=(L+h1*7-v*t)/P,f=ph-floor(ph);float hh=h3(int3(int(col),int(floor(ph)),int(sd)+9));float len=.30+.62*hh;if(f<1-len)continue;float kopf=(1-f)*P; // Abstand zum Kopf des Rinnsals
    float r=min(.0019,w*(.040+.050*h2))*(.35+1.35*vn(float3(L*75-t*v*30,col,3)))*(1+.45*exp(-kopf/.004))*smoothstep(0.,.0025,kopf)*smoothstep(1-len,1-len+.25,f);float e=(u-col-.5)*w;if(abs(e)<r){float q=e/r;g+=cd*(-1.25*q)+d*(1.9*(vn(float3(L*240-t*v*420,e*300,col))-.5)-.9*exp(-kopf/.0022));cov=1;}}
  if(cov<.5&&ft<.004)for(int k=0;k<4;k++){float f=k==0?105.:k==1?190.:k==2?330.:560.;if(ft*f>.55)continue;float id=0;float4 q=cell(p*f*float3(1,1,.86)+k*3.7,.92,id);float di=smoothstep(.30,.62,fb(p*7+k*4,3));float rr=(.16+.24*fract(id*17))*step(.62-.42*di,id);if(rr>0&&q.w<rr){float e=q.w/rr;float3 t3=q.xyz-a*dot(q.xyz,a);g+=-t3/rr*(1.15+.5*e);cov=1;break;}}
  g-=a*dot(g,a);g=turn(g,a,n);
  // Schwarz und Weiß: getrennte dünne Fäden, von der Haube gespeist
  float3 far=s.alb;float dk=0;if(a.y>.05&&abs(p.x)<.13&&p.z>1.0){for(int k=0;k<2;k++){float vor=1.50-(k?.030:.0)-.40*smoothstep(-.6,5.2,t)-(p.z>1.6?1.:0.);float m=(k?.031:-.024)+(k?.022:-.030)*(1.52-p.z)*2.2+.030*(vn(float3(p.z*15,k*7+2,1))-.5)+.009*(vn(float3(p.z*55,k*7+2,4))-.5);
      for(int j=0;j<3;j++){float mm=m+(j==0?0.:j==1?.0075:-.0062)*smoothstep(1.50,1.40,p.z)+(j?.006*(vn(float3(p.z*38,j*3+k,9))-.5):0.);float w=(j==0?.0031:.0013)*(.45+1.1*vn(float3(p.z*44+t*2.2,j+k*3,5)));float e=abs(p.x-mm+.0012*(vn(p*420)-.5));float al=smoothstep(w,w*.45,e)*smoothstep(vor-.004,vor+.012,p.z)*(j==0?1.:.75*smoothstep(.35,.6,vn(float3(p.z*23,j,k*5+1))));al*=.72+.28*smoothstep(.3,.5,vn(float3(p.x*900,p.z*160+t*9,k)));if(al>dk){dk=al;far=k?float3(.004):float3(.72,.72,.70);}}}}
  s.alb*=mix(.62,.50,cov);s.f0=float3(.030);if(cov>.5){s.rough=.055;s.n=normalize(n*.75+s.n*.25+g*.80);}else{s.rough=mix(rg,.62,.25);s.n=normalize(s.n+.10*g);}
  {float fl=fb(p*47+3,3),f2=0;float4 q=cell(p*105+5,.95,f2);float som=smoothstep(.40,.60,fb(p*6+11,3));s.alb*=.72+.60*fl;if(f2>.50)s.alb*=1-.45*som*smoothstep(.30,.12,q.w+.10*(vn(p*700)-.5));q=cell(p*31+2,.95,f2);if(f2>.80)s.alb*=1-.75*smoothstep(.075,.045,q.w);if(cov<.5&&ft<.0016){float w=smoothstep(.0016,.0005,ft);s.n=bump(s.n,p,300,.20*w,2);float2 z=cell2(p*float3(330,300,360),.85);s.alb*=1-.20*w*smoothstep(.26,.08,z.x);}}
  if(dk>0){s.alb=mix(s.alb,far,dk);s.sss*=1-dk;}}
static Surf shade(uint m,float3 p,float3 rn,float3 n,float2 uv,float aux,float3 wo,texture2d<float> skin,texture2d<float> prt,texture2d<float> ink,constant MatDef*MT,texture2d<float> flu,constant Frame&F,float ft,float xi,texture2d<float> g0,texture2d<float> g1,texture2d<float> wnd,bool fern){Surf s;s.em=0;s.kind=0;s.trans=0;s.f0=float3(.04);s.n=n;s.rough=.6;s.alb=float3(.5);s.sss=0;
  if(m>=16){constant MatDef&M=MT[m-16];s.alb=M.a.xyz;s.rough=M.a.w;s.f0=M.b.xyz;s.trans=M.c.x;s.sss=0;s.kind=int(M.b.w);if(s.kind>=20){zimmerstoff(s,M,p,rn,n,uv,aux,wo,wnd,F,ft,xi,fern);if(dot(s.n,wo)<.02)s.n=normalize(s.n+wo*(.04-dot(s.n,wo)));return s;}
    if(s.kind==8){s.alb=float3(uv,aux);s.kind=0;if(F.fx.w<0&&M.a.w>.9){float g=fract(uv.x*31000+uv.y*17000+aux*47000);s.rough=g>.90?.17:.50+.3*g;s.f0=float3(g>.90?.050:.026);}} // Garn der Sturmhaube: die Farbe steckt in der Ecke; nass glänzen nur einzelne Maschen
    if(s.kind==2||s.kind==3){float3 c=prt.sample(smp,float2(uv.x,1-uv.y)).rgb;c=c*c;if(s.kind==3){float sm=smoothstep(.52,.70,fb(p*float3(60,38,60),3));s.em=c*float3(.95,1.0,1.05)*1.7*(1-.25*sm);s.alb=.004+.02*sm;s.rough=mix(.06,.34,sm);}else{s.alb=c*(p.z>-.12&&p.z<.06&&abs(p.x)<.95?.19:p.z<-.35?.30:.62)*(.80+.35*vn(p*300));s.rough=saturate(s.rough+.25*(fb(p*90,3)-.4));if(p.z<.06&&abs(p.x)<.95){s.rough=.88;s.f0=float3(.014);}}} // Packung auf dem Bett: abgegriffen, spiegelt die Lampe nicht
    if(s.kind==4){float g=fb(p*float3(30,6,30),4);s.alb*=.55+.8*g;s.rough=saturate(s.rough+.5*(fb(p*14,3)-.45));float du=smoothstep(.45,.75,fb(p*7+3,4));s.alb=mix(s.alb,float3(.20,.19,.175),du*.16);s.n=bump(n,p,240,.05,2);
      float rg=abs(length(p.xy-float2(1.285,1.60))-.036);float rs=smoothstep(.0022,.0006,rg)*step(.0,p.z)*smoothstep(.3,.6,vn(p*70));s.alb*=1-.5*rs;s.rough=mix(s.rough,.25,rs*.7);}
    if(s.kind==5){float g=fb(p*16,3);s.alb*=.7+.7*g;weave(s.n,p,5200,.35*smoothstep(.0014,.0004,ft));s.n=bump(s.n,p,160,.16,2);float sh=pow(1-saturate(dot(n,wo)),4.0);s.alb+=float3(.02)*sh;}
    if(s.kind==1){s.n=bump(n,p,60,.05,2);}
    if(s.kind==7){float3 c=prt.sample(smp,uv).rgb;s.alb=c*c;s.rough=saturate(s.rough+.30*(fb(p*160,3)-.4));s.kind=0;s.n=bump(n,p,1400,.05,2);} // bedrucktes Papier, Porzellan: uv zeigt direkt in die Bildtafel
    if(s.kind==6){ // Altes Spiegelglas. uv zeigt in die Bildtafel der Lage: rg Kratzrichtung (doppelter Winkel), b Kratzer, a Puder; an der Stelle uv*c.zw+c.xy: r Fettfilm, g blinde Stellen, b Schmutz
      float4 A=prt.sample(smp,uv),B=prt.sample(smp,uv*M.c.zw+M.c.xy);s.trans=0;s.kind=0;float x=xi;
      if(s.f0.x>.5){if(x<B.g){float g=fb(p*900,3);s.alb=float3(.012+.10*g*g);s.f0=float3(.03);s.rough=.75;}else{s.kind=1;s.n=normalize(n+float3(fb(p*70,2)-.375,fb(p*70+9,2)-.375,0)*.0035);}}
      else if(x<A.a){s.alb=float3(.80);s.f0=float3(.03);s.rough=1;s.n=bump(n,p,9000,.5,1);}
      else{x=(x-A.a)/max(1-A.a,1e-3);if(x<A.b){x/=A.b;float an=.5*atan2(A.g*2-1,A.r*2-1);s.n=normalize(n+float3(-sin(an),cos(an),0)*(x*2-1)*1.1);s.alb=float3(.05);s.f0=float3(.42);s.rough=.42;}
        else{x=(x-A.b)/max(1-A.b,1e-3);if(x<B.r){s.alb=float3(.06);s.f0=float3(.16);s.rough=.44;}else if(x<B.r+B.b){s.alb=float3(.03);s.rough=.7;}else s.kind=1;}}}
    if(s.kind==2||s.kind==3)s.kind=0; /* sonst rechnet der Kern Aufdrucke als Haar */ if(s.kind==0&&s.f0.x>.5){float sm=smoothstep(.45,.75,fb(p*50,4));s.rough=mix(s.rough,.26,sm*.6);s.alb+=.03*sm;}
    if(dot(s.n,wo)<.02)s.n=normalize(s.n+wo*(.04-dot(s.n,wo)));return s;}
  switch(m){
  case 0:{float3 c=skin.sample(smp,float2(uv.x,1-uv.y)).rgb;c=pow(c,float3(2.2));float4 HA=g0.sample(smp,float2(uv.x,1-uv.y));{float o=dot(c,float3(.12,.33,.55));o=.235*pow(o/.36,1.55);c=float3(1.10,1.0,.92)*o;} // blauempfindlicher Film: Flecken, Adern und Rötungen werden dunkel
    c*=max(.25,1+1.25*HA.w);
    float blot=fb(p*22,3),bl2=fb(p*70+4,3);c*=mix(.80,1.10,smoothstep(.28,.62,blot));c*=.80+.42*bl2;c*=.86+.30*fb(p*260+9,2);
    float id=0;float4 mo=cell(p*26,.95,id);if(id>.86){float rr=(.0007+.0011*fract(id*37))*26;c=mix(c*float3(.42,.30,.24),c,smoothstep(rr*.7,rr*1.15,mo.w));}
    float near=smoothstep(.0016,.0005,ft);
    if(near>0){float pi=0;float4 po=cell(p*820,.9,pi);float pr=smoothstep(.34,.12,po.w)*near;c*=1-.16*pr;}
    c=mix(c,c*float3(.52,.55,.62),min(aux,1.));if(aux>1)c*=mix(1.,.26,aux-1.);{ // über 1: geschwärzte Haut in den Löchern der Sturmhaube
    float k=ink.sample(smp,float2(uv.x,1-uv.y)).r;c=mix(c,c*float3(.10,.115,.13)+float3(.006,.008,.011),k*.90);}s.alb=c;s.f0=float3(.028);
    {float fi=0;float4 fr=cell(p*150+3,.95,fi);float pat=smoothstep(.40,.62,fb(p*7+21,3));if(fi>.70)c*=1-.30*pat*smoothstep(.16,.06,fr.w);s.alb=c;}
    float o=fb(p*11+7,3);float oil=smoothstep(.40,.66,o)*(.6+.4*g1.sample(smp,float2(uv.x,1-uv.y)).w);float fine=smoothstep(.0011,.0004,ft);s.rough=xi<.34?mix(mix(.46,.36,oil),mix(.33,.24,oil),fine):mix(.66,.52,oil);s.n=bump(n,p,240,.07,2);s.sss=float3(.0021,.00085,.00045);
    if(ft<.0009){for(int k=0;k<1;k++){float f=520.;float di=0;float4 d=cell(p*f,.7,di);float wet=smoothstep(.44,.62,fb(p*8+k*5,3));float rr=(.10+.16*fract(di*19))*step(.74,di)*step(.55,wet);if(rr>0&&d.w<rr){float e=d.w/rr;float3 q=d.xyz-n*dot(d.xyz,n);s.n=normalize(n*sqrt(max(.05,1-e*e*.9))+q/rr*.85);s.rough=.05;s.f0=float3(.022);s.alb*=1.08-.25*smoothstep(.75,1.,e);}}}break;}
  case 1:case 2:case 3:{ // gewaschene Baumwolle
    float3 c=m==1?float3(.40,.385,.365):m==2?float3(.070,.074,.082):float3(.43,.42,.40);float t=fb(p*3.1+2,4),f=fb(p*float3(210,210,60),2);c*=.84+.28*t;c*=.92+.16*f;
    if(m!=2){float st=smoothstep(.50,.70,fb(p*5.5+11,4));c*=mix(float3(1),float3(.86,.77,.60),st*.55);float2 q=p.xy-float2(-.50,1.80);float rr=length(q*float2(1,1.12))+.010*(vn(p*30)-.5);float ed=smoothstep(.0045,.0,abs(rr-.082))*.45+smoothstep(.084,.070,rr)*.16;c*=1-ed*float3(.35,.50,.62);float as=smoothstep(.66,.80,fb(p*19+30,3));c*=1-.35*as;c*=.81;c*=bettspur(p,m);}
    float nr=smoothstep(.0013,.0004,ft);float si=0;float4 sl=cell(p*float3(420,95,300),.9,si);c*=1+.20*nr*(step(.82,si)*smoothstep(.35,.1,sl.w));
    if(m==2&&aux>.5&&(uv.x>.01||uv.y>.01)){ // was sie sind, drückt sich durchs Gewebe: weißes und schwarzes Pulver
      float g=.55*vn(p*760)+.45*vn(p*310),k=.5*fb(p*24,3)+.5*vn(p*95);float w=smoothstep(.0,.16,uv.x*(.45+.75*k)-g*.62),b=smoothstep(.0,.16,uv.y*(.45+.75*k)-g*.62);c=mix(c,float3(.70,.69,.66),w*.92);c=mix(c,float3(.006),b);if(b>.4&&vn(p*1500+3)>.86)c=float3(.55);}
    s.alb=c;s.rough=.9;s.f0=float3(.020);s.n=bump(n,p,26,.16,3);s.n=bump(s.n,p,95,.10,2);weave(s.n,p,m==2?4200:6800,.42*nr);if(m!=2)s.trans=.10;float sh=pow(1-saturate(dot(n,wo)),3.0);s.alb+=float3(.06)*sh*(m==2?.5:1.);
    if(m==2){float li=0;float4 lt=cell(p*float3(60,60,60),.95,li);if(li>.90)s.alb=mix(float3(.26,.25,.24),s.alb,smoothstep(.02,.045,lt.w));}break;}
  case 4:{float b=floor(p.x/.128);float hb=h3(int3(int(b),3,1));float y=p.y+hb*1.9;float k=floor(y/1.45);float hk=h3(int3(int(b),int(k),7));float3 q=float3(p.x*30+b*7,p.y*1.4+hk*31,hk*9);q.x+=2.2*fb(float3(p.x*6+b,p.y*1.1+hk*5,2),3);float g=fb(q,4);float ring=.5+.5*sin(q.x*3.1+5*g);float3 c=mix(float3(.040,.023,.013),float3(.105,.066,.038),g*.7+.3*ring)*(.62+.75*hk);
    float ki=0;float4 kn=cell(float3(p.x*3.5,p.y*1.3,hk*20),.9,ki);if(ki>.72)c*=.35+.65*smoothstep(.03,.12,kn.w);
    float gx=abs(fract(p.x/.128)-.5),gy=abs(fract(y/1.45)-.5);float gap=smoothstep(.483,.497,gx)+smoothstep(.4985,.4995,gy);float wear=smoothstep(.42,.70,fb(p*float3(2.2,1.6,1),4));c=mix(c,c*1.7+.012,wear*.45);float du=smoothstep(.40,.75,fb(p*9+5,4));c=mix(c,float3(.13,.12,.11),du*.20);
    float sc=0;for(int z=0;z<2;z++){float an=z?.35:-.9;float2 d=float2(cos(an),sin(an));float2 e=float2(dot(p.xy,d),dot(p.xy,float2(-d.y,d.x)));float n1=vn(float3(e.x*3,e.y*380,z*9));sc=max(sc,smoothstep(.90,.97,n1)*smoothstep(.5,.7,vn(float3(e*5,z+4))));}c+=sc*.035;
    s.alb=c*(1-.92*saturate(gap));s.rough=saturate(.34+.30*wear+.25*du+.15*g);s.n=bump(n,p*float3(1,.08,1),110,.07,2);s.n=normalize(s.n+float3(sign(fract(p.x/.128)-.5)*.35*smoothstep(.465,.495,gx),0,0));break;}
  case 5:{float t=fb(p*2.3,4);s.alb=float3(.34,.33,.31)*(.7+.6*t);s.rough=.95;s.f0=float3(.02);s.n=bump(n,p,60,.10,3);break;}
  case 6:{ // Straßenköterblond: aschiges Dunkelblond, einzelne helle Strähnen, dunkler Ansatz; Brauen dunkel; Körperhaar dazwischen
    // uv.y: 0..1 Kopfhaar trocken, 1..2 verschwitzt, 2..3 Brauen/Wimpern, ab 4 Körperhaar; aux: Weg ab der Wurzel in Metern
    float sh=fract(uv.y);if(uv.y>=4){s.alb=float3(.115,.080,.050)*(.7+.6*sh);s.f0=float3(.05);s.rough=.28+.12*sh;break;}
    s.kind=2;s.h=2*fract(xi*7.13+sh*3.1)-1;
    if(uv.y>=2){s.alb=float3(.050,.036,.026);s.bm=.24;s.bn=.30;}
    else{float g=smoothstep(.010,.052,aux+.022*(sh-.5));bool nass=uv.y>=1;float3 asch=mix(float3(.135,.100,.066),float3(.300,.232,.150),smoothstep(.15,.68,sh));float str=smoothstep(.69,.79,sh);asch=mix(asch,float3(.62,.51,.34),str);asch*=1+.22*smoothstep(.045,.085,aux);s.alb=mix(float3(.070,.050,.036),asch*(nass?.60:1.),g*(.80+.20*str));s.bm=nass?.14:.30+.10*sh;s.bn=nass?.24:.34;}
    break;}
  case 13:{ // Auge
    float an=uv.x,az=uv.y;float3 k=float3(cos(az),sin(az),0);float fa=fb(float3(k.xy*15,an*7),3),fb2=fb(float3(k.xy*46,an*5),2);float ir=smoothstep(.405,.375,an),pu=smoothstep(.236,.222,an+.006*(fa-.5));
    float ve=fb(float3(k.xy*(7+an*9),an*13),4);float sk=.60-.22*smoothstep(.50,.62,ve)*smoothstep(.42,.9,an)-.20*smoothstep(.8,1.5,an);float iris=mix(.13,.40,smoothstep(.30,.75,fa*.6+fb2*.5))*(.65+.6*smoothstep(.39,.27,an))*(1-.75*smoothstep(.345,.392,an));
    float al=mix(mix(sk*.24,iris*.5,ir),.004,pu); /* gerötet und im Schatten der Maske: der Blick bleibt dunkel, nur der Glanzpunkt lebt */ s.alb=float3(al*1.02,al,al*.96);s.f0=float3(.030);s.rough=.055;s.sss=0;break;}
  case 10:{ // Mandy: dunkler Kristallstaub
    float v=uv.x;s.alb=v>.90?float3(.16,.105,.060):mix(float3(.010,.009,.010),float3(.050,.040,.034),v*v);s.f0=float3(.075);s.rough=.12+.25*uv.y;s.trans=v>.90?.35:0;break;}
  case 11:{ // Charly: feiner weißer Staub
    s.alb=float3(.86,.86,.85)*(.86+.14*uv.x);s.f0=float3(.04);s.rough=uv.y>.85?.18:.75;s.trans=.28;break;}
  default:s.alb=float3(.03);s.rough=.9;}
  // Unter den Körnern: Haut und Stoff sind eingestaubt, trocken und dunkel
  if(F.fx.w>0&&(m<=3||m==6)){float2 q=(p.xy-F.dom.xy)*F.dom.zw;if(all(q>.002)&&all(q<.998)){float cv=flu.sample(smp,q).x*smoothstep(-.5,.1,rn.z*(dot(rn,n)<0?-1.:1.))*(m==0?1.:.55);if(cv>0){float d=.55+.45*fb(p*420,2);s.alb=mix(s.alb,s.alb*.30*d,cv);s.rough=mix(s.rough,.85,cv);s.f0=mix(s.f0,float3(.02),cv);s.sss*=1-cv;s.n=normalize(mix(s.n,bump(n,p,700,.35,2),cv));}}}
  if(F.fx.w<0&&m==0&&!fern)nasseHaut(s,p,rn,n,ft,F.dom.x);
  if(dot(s.n,wo)<.02)s.n=normalize(s.n+wo*(.04-dot(s.n,wo)));return s;}
static void onb(float3 n,thread float3&t,thread float3&b){float s=n.z>=0?1.:-1.,a=-1/(s+n.z),c=n.x*n.y*a;t=float3(1+s*n.x*n.x*a,s*c,-s*n.x);b=float3(c,s+n.y*n.y*a,-n.y);}
static float D(float nh,float a){float a2=a*a,d=nh*nh*(a2-1)+1;return a2/(M_PI_F*d*d+1e-9);}
static float G1(float x,float a){float a2=a*a;return 2*x/(x+sqrt(a2+(1-a2)*x*x));}
static float specP(thread const Surf&s,float3 wo){float f=max3(s.f0.x,s.f0.y,s.f0.z);if(f<=0)return 0;float fr=f+(1-f)*pow(1-saturate(dot(s.n,wo)),5.0);float d=luma(s.alb)*(1-fr);if(d<=0)return 1;return clamp(fr/(fr+d+1e-4),.15,.92);}
static float3 haarF(thread const Surf&u,float3 wo,float3 wi,thread float&pdf);
static float3 evalB(thread const Surf&s,float3 wo,float3 wi,thread float&pdf){if(s.kind==2)return haarF(s,wo,wi,pdf);float nl=dot(s.n,wi),nv=max(dot(s.n,wo),1e-3);float ps=specP(s,wo);
  if(nl<=0){pdf=(1-ps)*s.trans*(-nl)/M_PI_F;return s.alb*s.trans*(-nl)/M_PI_F;}
  float a=max(s.rough*s.rough,.003);float3 h=normalize(wo+wi);float nh=saturate(dot(s.n,h)),vh=saturate(dot(wo,h));float3 F=ps>0?s.f0+(1-s.f0)*pow(1-vh,5.0):float3(0);float d=D(nh,a),g=G1(nl,a)*G1(nv,a);
  pdf=ps*d*nh/(4*vh+1e-6)+(1-ps)*(1-s.trans)*nl/M_PI_F;return F*d*g/(4*nv)+(1-F)*s.alb*(1-s.trans)*nl/M_PI_F;}
// Haar als Glasfaser mit Farbkern (Chiang u. a. 2016): Glanz auf der Schuppe, Durchlicht, innerer Rückglanz
static float I0(float x){float v=0,x2=1,i4=1;float f=1;for(int i=0;i<10;i++){if(i>1)f*=i;v+=x2/(i4*f*f);x2*=x*x;i4*=4;}return v;}
static float lI0(float x){return x>12?x+.5*(-1.837877+log(1/x)+1/(8*x)):log(I0(x));}
static float Mp(float ci,float co,float si,float so,float v){float a=ci*co/v,b=si*so/v;return v<=.1?exp(lI0(a)-b-1/v+.6931+log(1/(2*v))):exp(-b)*I0(a)/(sinh(1/v)*2*v);}
static float logi(float x,float s){x=abs(x);float e=exp(-x/s);return e/(s*(1+e)*(1+e));}
static float logC(float x,float s){return 1/(1+exp(-x/s));}
static float tlog(float x,float s){return logi(x,s)/(logC(M_PI_F,s)-logC(-M_PI_F,s));}
static float frD(float c,float eta){c=saturate(c);float s2=(1-c*c)/(eta*eta);float ct=sqrt(max(0.,1-s2));float a=(eta*c-ct)/(eta*c+ct),b=(c-eta*ct)/(c+eta*ct);return .5*(a*a+b*b);}
struct Faser{float3 A[4];float v[4],pp[4],so,co,go,gt,s;float3 y,z;};
static Faser faser(thread const Surf&u,float3 wo){Faser f;float so=clamp(dot(wo,u.tg),-.9999,.9999);f.so=so;f.co=sqrt(1-so*so);f.y=normalize(wo-u.tg*so+1e-7);f.z=cross(u.tg,f.y);const float eta=1.55;float bn=u.bn,bm=u.bm;
  float w=5.969-.215*bn+2.532*bn*bn-10.73*bn*bn*bn+5.574*bn*bn*bn*bn+.245*bn*bn*bn*bn*bn;float3 sa=log(clamp(u.alb,.004,.985))/w;sa*=sa;
  float v0=.726*bm+.812*bm*bm+3.7*pow(bm,20.);v0*=v0;f.v[0]=v0;f.v[1]=.25*v0;f.v[2]=4*v0;f.v[3]=4*v0;f.s=.626657*(.265*bn+1.194*bn*bn+5.372*pow(bn,22.));
  float ct=sqrt(1-so*so/(eta*eta));float ep=sqrt(eta*eta-so*so)/f.co;float sg=clamp(u.h/ep,-1.,1.),cg=sqrt(1-sg*sg);f.gt=asin(sg);f.go=asin(clamp(u.h,-1.,1.));float3 T=exp(-sa*(2*cg/ct));
  float F=frD(f.co*sqrt(max(0.,1-u.h*u.h)),eta);f.A[0]=F;f.A[1]=(1-F)*(1-F)*T;f.A[2]=f.A[1]*T*F;f.A[3]=f.A[2]*F*T/(1-T*F);float S=0;for(int i=0;i<4;i++){f.pp[i]=luma(f.A[i]);S+=f.pp[i];}for(int i=0;i<4;i++)f.pp[i]/=max(S,1e-6);return f;}
static float2 kipp(int p,float so,float co){const float s1=.0348995,c1=.9993908,s2=.0697565,c2=.9975641,s4=.1391731,c4=.9902681;float2 o;if(p==0)o=float2(so*c2-co*s2,co*c2+so*s2);else if(p==1)o=float2(so*c1+co*s1,co*c1-so*s1);else if(p==2)o=float2(so*c4+co*s4,co*c4-so*s4);else o=float2(so,co);o.y=abs(o.y);return o;}
static float wPi(float x){return x-6.2831853*floor(x/6.2831853+.5);}
static float3 haarF(thread const Surf&u,float3 wo,float3 wi,thread float&pdf){Faser f=faser(u,wo);float si=clamp(dot(wi,u.tg),-.9999,.9999),ci=sqrt(1-si*si);float ph=atan2(dot(wi,f.z),dot(wi,f.y));float3 r=0;pdf=0;for(int p=0;p<3;p++){float2 k=kipp(p,f.so,f.co);float m=Mp(ci,k.y,si,k.x,f.v[p])*tlog(wPi(ph-(2*p*f.gt-2*f.go+p*M_PI_F)),f.s);r+=m*f.A[p];pdf+=m*f.pp[p];}float m=Mp(ci,f.co,si,f.so,f.v[3])/6.2831853;r+=m*f.A[3];pdf+=m*f.pp[3];return r;}
static float3 haarS(thread const Surf&u,float3 wo,thread Rng&r){Faser f=faser(u,wo);float q=r.u();int p=0;while(p<3&&q>=f.pp[p]){q-=f.pp[p];p++;}float2 k=kipp(p,f.so,f.co);float u1=max(r.u(),1e-5),v=f.v[p];float ct=1+v*log(u1+(1-u1)*exp(-2/v)),st=sqrt(max(0.,1-ct*ct));float si=clamp(-ct*k.x+st*cos(6.2831853*r.u())*k.y,-.9999,.9999),ci=sqrt(1-si*si);float u2=r.u(),dp;if(p<3){float a=logC(-M_PI_F,f.s),b=logC(M_PI_F,f.s);dp=2*p*f.gt-2*f.go+p*M_PI_F+clamp(-f.s*log(1/(u2*(b-a)+a)-1),-M_PI_F,M_PI_F);}else dp=6.2831853*u2;return u.tg*si+f.y*(ci*cos(dp))+f.z*(ci*sin(dp));}
static float hitL(constant Light&l,float3 o,float3 d,thread float&pdf){float3 n=cross(l.u.xyz,l.v.xyz);float ar=4*length(n);n=normalize(n);float dn=dot(d,n);if(dn>-1e-5)return -1;float t=dot(l.c.xyz-o,n)/dn;if(t<1e-3)return -1;float3 q=o+d*t-l.c.xyz;
  if(abs(dot(q,l.u.xyz))>dot(l.u.xyz,l.u.xyz)||abs(dot(q,l.v.xyz))>dot(l.v.xyz,l.v.xyz))return -1;pdf=t*t/(-dn*ar);return t;}
static float3 burley(float r,float3 d){return (exp(-r/d)+exp(-r/(3*d)))/(8*M_PI_F*d*r);}
kernel void trace(uint2 id[[thread_position_in_grid]],constant Frame&F[[buffer(0)]],device float4*acc[[buffer(1)]],const device Vtx*vb[[buffer(2)]],const device uint*ib[[buffer(3)]],primitive_acceleration_structure as[[buffer(4)]],
  constant uint2&dim[[buffer(5)]],constant MatDef*MT[[buffer(6)]],device float4*aovA[[buffer(7)]],device float4*aovN[[buffer(8)]],const device packed_float3*rb[[buffer(9)]],texture2d<float> skin[[texture(0)]],texture2d<float> prt[[texture(1)]],texture2d<float> flu[[texture(2)]],texture2d<float> ink[[texture(3)]],texture2d<float> film[[texture(4)]],texture2d<float> g0[[texture(5)]],texture2d<float> g1[[texture(6)]],texture2d<float> wnd[[texture(7)]]){
  uint px=id.y*dim.x+id.x;uint base=uint(F.misc.z);int spp=int(F.misc.y),nL=int(F.misc.w);float3 sum=0;float4 sA=0,sN=0;bool fm=F.fx.x>0;int nA=int(F.fx.z);intersector<triangle_data> is;is.assume_geometry_type(geometry_type::triangle);
  for(int si=0;si<spp;si++){Rng r{hashu(px+hashu(uint(F.misc.x)*7919u+hashu(base+si)))|1u};
    float2 j=float2(r.u()+r.u()-.5,r.u()+r.u()-.5)+float2(id);float2 q=(j/float2(dim)*2-1)*float2(F.lens.y,-1)*F.lens.x;float tm=r.u();bool fl=fm&&((base+uint(si))&1)==0;if(fl)tm=0;int l0=fl?nA:0,l1=fl?nA+1:nA;float lw=fm?2:1;bool first=true;float lastDiv=1;
    float4x4 C=F.cam0+(F.cam1-F.cam0)*tm;float3 o=C[3].xyz,dir=normalize(C[0].xyz*q.x+C[1].xyz*q.y-C[2].xyz);
    float ft=F.lens.z/dot(dir,-normalize(C[2].xyz));float3 fp=o+dir*ft;float a=6.28318*r.u(),rr=F.lens.w*(F.pj[2].w>0&&F.pj[2].w<1?.62*sqrt(-log(1-.965*r.u())):sqrt(r.u()));o+=(C[0].xyz*cos(a)+C[1].xyz*sin(a))*rr;dir=normalize(fp-o);
    float3 T=1,Lo=0;float lastPdf=0;int gl=0,hb=0;
    float ek=F.pj[2].w>0&&F.pj[2].w<1?F.pj[2].w:1.;for(int b=0;b<(ek<1?8:5);b++){ray R(o,dir,1e-4*ek,60);is.accept_any_intersection(false);auto h=is.intersect(R,as);float th=h.type==intersection_type::none?1e9:h.distance;
      if(lastPdf>0)for(int l=l0;l<l1;l++){float lp;float t=hitL(F.L[l],o,dir,lp);if(t>0&&t<th){float pl=lp/lastDiv;Lo+=min(T*tint(l,o,dir,F,film)*F.L[l].e.xyz*lastPdf/(lastPdf+pl),float3(6));}}
      if(h.type==intersection_type::none){Lo+=T*F.amb.xyz;break;}
      auto fetch=[&](uint prim,float2 bc,thread float3&ng,thread float3&n,thread float2&uv,thread float&ax,thread uint&mt){uint k=prim*3;const device Vtx&A=vb[ib[k]],&B=vb[ib[k+1]],&Cc=vb[ib[k+2]];float w=1-bc.x-bc.y;float3 a0=A.p,b0=B.p,c0=Cc.p;ng=normalize(cross(b0-a0,c0-a0));n=normalize(float3(A.n)*w+float3(B.n)*bc.x+float3(Cc.n)*bc.y);uv=float2(A.uv)*w+float2(B.uv)*bc.x+float2(Cc.uv)*bc.y;ax=A.aux*w+B.aux*bc.x+Cc.aux*bc.y;mt=A.mat;};
      float3 ng,n;float2 uv;float ax;uint mt;fetch(h.primitive_id,h.triangle_barycentric_coord,ng,n,uv,ax,mt);float3 p=o+dir*h.distance;float3 wo=-dir;if(dot(ng,wo)<0)ng=-ng;if(dot(n,ng)<0)n=-n;
      if(mt>=16){int ak=int(MT[mt-16].b.w);if((ak==22&&b>0)||(ak==23&&b>0)){if(lastPdf>0&&l0==0){float lp;float t=hitL(F.L[0],o,dir,lp);if(t>0){float pl=lp/lastDiv;Lo+=min(T*tint(0,o,dir,F,film)*F.L[0].e.xyz*lastPdf/(lastPdf+pl),float3(6));}}Lo+=T*F.amb.xyz;break;}}
      if(mt==10||mt==11)n=ng;float3 rp=p,rn=n;{uint k=h.primitive_id*3,i0=ib[k],i1=ib[k+1],i2=ib[k+2];if(i0<uint(F.amb.w)){float2 bc=h.triangle_barycentric_coord;float w=1-bc.x-bc.y;rp=float3(rb[i0*2])*w+float3(rb[i1*2])*bc.x+float3(rb[i2*2])*bc.y;rn=normalize(float3(rb[i0*2+1])*w+float3(rb[i1*2+1])*bc.x+float3(rb[i2*2+1])*bc.y);if(dot(rn,rn)<.5)rn=n;}}float pft=b==0?h.distance*2*F.lens.x/float(dim.y):.004;if(mt==0)n=hautN(rp,rn,n,uv,pft,1,F,g0,g1);Surf s=shade(mt,rp,rn,n,uv,ax,wo,skin,prt,ink,MT,flu,F,pft,r.u(),g0,g1,wnd,b>0);float e=(2e-4+2e-5*h.distance)*ek;
      if(s.kind==1){float c=abs(dot(s.n,wo));float fr=s.f0.x+(1-s.f0.x)*pow(1-c,5.0);fr=2*fr/(1+fr);if(r.u()<fr){dir=reflect(dir,s.n);if(dot(dir,ng)<0)dir=reflect(dir,ng);o=p+ng*e;lastPdf=1e8;lastDiv=1;}else{o=p-ng*e;T*=s.alb;}if(++gl<10)b--;if(b<0&&lastPdf<1)lastPdf=0;continue;}
      if(s.kind==2){uint k=h.primitive_id*3;const device Vtx&A=vb[ib[k]],&B=vb[ib[k+1]],&Cc=vb[ib[k+2]];s.tg=normalize(float3(Cc.p)-(A.uv[0]==B.uv[0]?float3(B.p):float3(A.p))+1e-9);s.n=normalize(wo-s.tg*dot(wo,s.tg)+1e-6);s.trans=1;s.sss=0;}
      if(first){first=false;if(!fm||fl){sA+=float4(saturate(s.alb+s.f0*.6+min(s.em,1.)),1);sN+=float4(s.n,1);}}
      Lo+=T*s.em;if(mt>=16&&int(MT[mt-16].b.w)==23)break;
      // Streuung unter der Oberfläche: Licht tritt neben dem Einfallspunkt wieder aus
      if(s.sss.x>0&&b<3){float ps=specP(s,wo);if(r.u()<ps){T/=ps;s.alb=0;s.sss=0;}
        else{float fr=s.f0.x+(1-s.f0.x)*pow(1-saturate(dot(s.n,wo)),5.0);T*=(1-fr)/(1-ps);s.f0=0;int c=min(int(r.u()*3),2);float d=s.sss[c]*(r.u()<.25?1.:3.);float rd=max(-d*log(1-r.u()*.996),1e-6);float an=r.u()*6.28318;float3 t,bt;onb(ng,t,bt);float hh=max(2.5*rd,.003);
          float3 oo=p+(t*cos(an)+bt*sin(an))*rd+ng*hh;ray P(oo,-ng,0,2*hh);auto hp=is.intersect(P,as);if(hp.type!=intersection_type::none){float3 g2,n2;float2 u2;float a2;uint m2;fetch(hp.primitive_id,hp.triangle_barycentric_coord,g2,n2,u2,a2,m2);if(m2==mt){float3 pr=burley(rd,s.sss);T*=pr/max(dot(pr,float3(1./3)),1e-9);p=oo-ng*hp.distance;if(dot(g2,ng)<0)g2=-g2;if(dot(n2,g2)<0)n2=-n2;ng=g2;if(m2==0){uint k3=hp.primitive_id*3,i0=ib[k3],i1=ib[k3+1],i2=ib[k3+2];float2 bc=hp.triangle_barycentric_coord;float w=1-bc.x-bc.y;float3 rq=float3(rb[i0*2])*w+float3(rb[i1*2])*bc.x+float3(rb[i2*2])*bc.y,rm=normalize(float3(rb[i0*2+1])*w+float3(rb[i1*2+1])*bc.x+float3(rb[i2*2+1])*bc.y);n2=hautN(rq,rm,n2,u2,max(pft,.0003),.55,F,g0,g1);}n=n2;s.n=n2;wo=n2;}}
          s.rough=1;}}
      bool fst=b==0&&hb==0;int nl=l1-l0,reps=fst?nl:1;float div=fst?1:nl;lastDiv=div;for(int k=0;k<reps;k++){int l=fst?l0+k:l0+min(int(r.u()*nl),nl-1);constant Light&K=F.L[l];float3 lp=K.c.xyz+K.u.xyz*(2*r.u()-1)+K.v.xyz*(2*r.u()-1);float3 d=lp-p;float dd=length(d);d/=dd;float3 ln=cross(K.u.xyz,K.v.xyz);float ar=4*length(ln);ln=normalize(ln);float cl=-dot(ln,d);
        if(cl>0){float bp;float3 f=evalB(s,wo,d,bp);if(luma(f)>1e-7&&(dot(d,ng)>0||s.trans>0)){float pl=dd*dd/(cl*ar)/div;float sw=dd-2e-3;if(l==0&&F.pj[2].w>=1&&K.c.x<-2.1&&p.x>-2.095&&d.x<0)sw=min(sw,(p.x+(p.x>-1.999?2.0015:2.095))/-d.x);ray S(s.kind==2?p+d*1.3e-4:p+ng*(dot(d,ng)>0?e:-e),d,1e-4*ek,max(sw,2e-4)); /* die Lampe wird nur vom Rohbau beschnitten, nicht von Rahmen und Scheibe */is.accept_any_intersection(true);auto hs=is.intersect(S,as);float vis=hs.type==intersection_type::none?1:0;
            if(vis==0&&vb[ib[hs.primitive_id*3]].mat>=16&&int(MT[vb[ib[hs.primitive_id*3]].mat-16].b.w)%5==1){is.accept_any_intersection(false);vis=1;for(int g=0;g<8;g++){auto hg=is.intersect(S,as);if(hg.type==intersection_type::none)break;uint mm=vb[ib[hg.primitive_id*3]].mat;if(mm<16||int(MT[mm-16].b.w)%5!=1){vis=0;break;}vis*=.88;float adv=hg.distance+1e-4*ek;S.origin+=S.direction*adv;S.max_distance-=adv;if(S.max_distance<=1e-4*ek)break;}}
            if(vis==0&&ek<1&&vb[ib[hs.primitive_id*3]].mat==11){is.accept_any_intersection(false);vis=1;ray Q=S;for(int g=0;g<13;g++){auto hg=is.intersect(Q,as);if(hg.type==intersection_type::none)break;if(vb[ib[hg.primitive_id*3]].mat!=11||g==12){vis=0;break;}vis*=.84;float adv=hg.distance+1e-4*ek;Q.origin+=Q.direction*adv;Q.max_distance-=adv;}} // Makro: feines Pulver scheint am Rand durch
            if(vis>0){float3 c=vis*tint(l,p,d,F,film)*T*f*K.e.xyz/(pl+bp);Lo+=fst?min(c,float3(80)):min(c,float3(6));}}}}
      if(s.kind==2){float3 wi=haarS(s,wo,r);float bp;float3 f=haarF(s,wo,wi,bp);if(!(bp>1e-6))break;T*=f/bp;lastPdf=bp;o=p+wi*1.3e-4;dir=wi;if(++hb<9)b--;if(hb>3){float qk=min(.95,max3(T.x,T.y,T.z));if(r.u()>qk)break;T/=qk;}continue;}
      float ps=specP(s,wo);float3 t,bt;onb(s.n,t,bt);float u1=r.u(),u2=r.u()*6.28318;float3 wi;
      if(r.u()<ps){float al=max(s.rough*s.rough,.003);float ct=sqrt((1-u1)/(1+(al*al-1)*u1)),st=sqrt(max(0.,1-ct*ct));float3 hh=t*(st*cos(u2))+bt*(st*sin(u2))+s.n*ct;wi=reflect(-wo,hh);if(dot(wi,s.n)<=0)break;}
      else{float sr=sqrt(u1);wi=t*(sr*cos(u2))+bt*(sr*sin(u2))+s.n*sqrt(1-u1);if(r.u()<s.trans)wi=-reflect(-wi,s.n);}
      float bp;float3 f=evalB(s,wo,wi,bp);if(bp<1e-6)break;T*=f/bp;lastPdf=bp;o=p+ng*(dot(wi,ng)>0?e:-e);if(dot(wi,ng)<0&&s.trans==0)break;dir=wi;
      if(b>1||(b>0&&mt>=16)){float qk=min(.95,max3(T.x,T.y,T.z));if(r.u()>qk)break;T/=qk;}}
    if(any(isnan(Lo))||any(isinf(Lo)))Lo=0;sum+=Lo*lw;}
  if(base==0){acc[px]=float4(0);aovA[px]=float4(0);aovN[px]=float4(0);}acc[px]+=float4(sum,spp);aovA[px]+=sA;aovN[px]+=sN;}
