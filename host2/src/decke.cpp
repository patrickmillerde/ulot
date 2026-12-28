// Unter der Decke: Mandy (schwarz) und Charly (weiß) nehmen auch die Beine. Man sieht nie die Hände selbst, nur wie sie von unten gegen den Stoff drücken,
// an Schenkel, Knie und Schienbein entlangkriechen, und das Pulver, das dort durch das Gewebe kommt, wo sie waren. Die Knie zucken dazu.
// Steigerung: Drop 1 schlüpfen sie unter den Saum, im Roller bis zu den Knien, Strophe 2 kriechen sie langsam weiter, im letzten Drop gehören ihnen die Beine ganz.
#include "decke.h"
#include "regie_bewegung.h"
namespace{
f2 v2(float x,float y){return simd_make_float2(x,y);}
struct Bein{std::vector<f2> p;std::vector<float> l;};Bein BE[2]; // 0: −x (Charly, weiß), 1: +x (Mandy, schwarz). Achse von der Hüfte zum Fuß, von oben gesehen
f2 ort(const Bein&b,float u){u=std::clamp(u,0.f,1.f)*b.l.back();size_t i=std::upper_bound(b.l.begin(),b.l.end(),u)-b.l.begin();i=std::clamp(i,(size_t)1,b.l.size()-1);float f=(u-b.l[i-1])/std::max(b.l[i]-b.l[i-1],1e-5f);return b.p[i-1]*(1-f)+b.p[i]*f;}
float nah(const Bein&b,f2 q,float&u){float d=9;for(size_t i=1;i<b.p.size();i++){f2 a=b.p[i-1],e=b.p[i]-a;float t=std::clamp(simd_dot(q-a,e)/simd_length_squared(e),0.f,1.f);float r=simd_length(q-a-e*t);if(r<d){d=r;u=(b.l[i-1]+(b.l[i]-b.l[i-1])*t)/b.l.back();}}return d;}
struct Hand{bool da=false;float h=0,z=.15f;f2 c,x,y;float bieg[5],spr=1,arm=.2f;int sp=1;};Hand HA[2];float FLECK[2]={0,0},PULS=0,SONG=0;
// Regie über Schlag. u: 0 am Saum, 1 am Fuß
struct Weg{float b,u,h;};
const Weg W0[]={{46,-.12f,0},{49,.02f,1},{56,.14f,1},{64,.20f,1},{72,.34f,1},{80,.46f,1},{88,.40f,1},{92,.56f,1},{97,.50f,.8f},{112,.46f,.55f},{124,.44f,.6f},{128,.60f,.8f},{136,.62f,.5f},{160,.58f,.35f},{170,.55f,0},{270,.10f,0},{273,.12f,1.1f},{280,.36f,1.1f},{288,.62f,1.15f},{293,.68f,1.15f},{300,.46f,1.1f},{308,.72f,1.15f},{316,.30f,1.15f},{326,.78f,1.15f},{334,.42f,1.1f},{348,.80f,1.2f},{352,.44f,1.2f},{360,.82f,1.2f},{372,.60f,1.f},{384,.50f,.9f},{392,.40f,.6f},{399,.36f,.4f},{401.5f,.30f,0}};
const Weg W1[]={{54,-.12f,0},{58,.03f,1},{64,.10f,1},{70,.26f,1},{78,.38f,1},{86,.52f,1},{92,.38f,1},{97,.36f,.8f},{116,.40f,.6f},{126,.50f,.8f},{131,.38f,.7f},{144,.36f,.5f},{160,.34f,.3f},{170,.30f,0},{271,.05f,0},{274,.10f,1.1f},{282,.30f,1.1f},{290,.48f,1.15f},{297,.74f,1.15f},{304,.60f,1.1f},{312,.34f,1.15f},{320,.66f,1.15f},{330,.36f,1.1f},{344,.70f,1.2f},{350,.78f,1.2f},{358,.40f,1.2f},{368,.76f,1.f},{384,.66f,.9f},{392,.60f,.6f},{399,.58f,.4f},{401.5f,.5f,0}};
template<int N> f2 lies(const Weg(&w)[N],float b){if(b<=w[0].b)return v2(w[0].u,w[0].h);for(int i=1;i<N;i++)if(b<w[i].b){float f=(b-w[i-1].b)/(w[i].b-w[i-1].b);f=f*f*(3-2*f);return v2(mixf(w[i-1].u,w[i].u,f),mixf(w[i-1].h,w[i].h,f));}return v2(w[N-1].u,w[N-1].h);}
// Höhe der gekrümmten Hand unter dem Stoff in ihren eigenen Achsen (x: Finger voraus, y: Daumen bei +), Meter
float druck(const Hand&h,f2 q){float o=0;auto k=[&](f2 a,f2 b,float ra,float rb,float ha,float hb){f2 e=b-a;float t=std::clamp(simd_dot(q-a,e)/std::max(simd_length_squared(e),1e-8f),0.f,1.f);float d=simd_length(q-a-e*t),r=mixf(ra,rb,t),z=mixf(ha,hb,t);float v=z*expf(-powf(d/r,2.f)*.9f);o=powf(powf(o,5)+powf(v,5),.2f);};
  k(v2(-.045f,.004f),v2(.030f,0),.050f,.048f,.034f,.046f);                                                       // Handrücken, zu den Knöcheln hin höher
  k(v2(-.045f,.004f),v2(-.045f-h.arm,.01f),.036f,.040f,.032f,.004f);                                               // Unterarm, verliert sich
  k(v2(.026f,-.001f),v2(.082f,-.001f),.046f,.040f,.040f,.024f);                                                   // Stoff spannt sich zwischen den Fingern: sie zeichnen sich als Rippen ab, nicht als einzelne Stränge
  static const float Y[4]={.030f,.010f,-.011f,-.031f},L[4]={.078f,.088f,.082f,.064f};
  for(int f=0;f<4;f++){float a=(Y[f]/.031f)*.12f*h.spr,bi=h.bieg[f+1];f2 r=v2(cosf(a),sinf(a)),m0=v2(.034f,Y[f]),m1=m0+r*(L[f]*.46f*(1-.25f*bi)),m2=m1+r*(L[f]*.54f*(1-.62f*bi));k(m0,m1,.0145f,.0135f,.049f,.044f+.016f*bi);k(m1,m2,.0135f,.0130f,.044f+.016f*bi,.027f);}
  {float bi=h.bieg[0];f2 a=v2(-.020f,.036f),b=v2(.012f,.066f),c=b+v2(.036f*(1-.4f*bi),.014f);k(a,b,.022f,.016f,.036f,.034f);k(b,c,.0145f,.0125f,.034f,.020f);}
  return o;}
}
void deckeVor(const Bed&bd){const Body&b=bd.body;for(auto&e:BE)e=Bein();for(int k=0;k<=14;k++){const float z=mixf(.86f,.10f,k/14.f);f2 m[2]={v2(0,0),v2(0,0)};int n[2]={0,0};
    for(size_t i=0;i<b.p.size();i+=5){f3 q=b.rest[i];if(fabsf(q.z-z)>.018f||fabsf(q.x)>.32f||fabsf(q.x)<.004f)continue;int e=q.x>0;m[e]+=v2(b.p[i].x,b.p[i].y);n[e]++;}
    if(!n[0]||!n[1])continue;for(int e=0;e<2;e++)BE[e].p.push_back(m[e]/(float)n[e]);}
  if(BE[0].p.back().x>BE[1].p.back().x)std::swap(BE[0],BE[1]); // das Bein auf der Fensterseite (−x) gehört Charly
  for(auto&e:BE){float L=0;for(size_t i=0;i<e.p.size();i++){if(i)L+=simd_length(e.p[i]-e.p[i-1]);e.l.push_back(L);if(getenv("DBG"))fprintf(stderr,"Bein %.2f %.2f\n",e.p[i].x,e.p[i].y);}}}
void deckeZeit(double T){const float b=(T-DROP)/BEAT;SONG=T;PULS=expf(-fmodf(b+800.f,2.f)*3.2f);
  for(int s=0;s<2;s++){auto weg=[&](float x){return s?lies(W1,x):lies(W0,x);};Hand&h=HA[s];
    // sie kriecht: auf jedem zweiten Schlag ein Griff nach vorn, dann zieht sie den Arm nach
    float k=floorf(b/2),f=b/2-k,st=sstep(.0f,.34f,f);f2 A=weg(k*2),B=weg(k*2+2);float u=mixf(A.x,B.x,st);if(!s&&u>0)u=mixf(.50f,.84f,u);h.h=weg(b).y;h.da=h.h>.01f;if(!h.da)continue;
    const Bein&e=BE[s];float vor=u<=.94f?1.f:-1.f;f2 c=ort(e,u),d=simd_normalize(ort(e,std::min(u+.06f,1.f))-ort(e,std::max(u-.06f,0.f)));float zu=weg(b+3).x-weg(b-3).x;static float dreh[2]={0,0};(void)vor;dreh[s]=zu<-.02f?.30f:-.0f; // auf dem Rückweg dreht sie sich quer
    // Beide kommen aus der dunklen Bettseite (+x) und greifen quer über das Bein, nie an ihm entlang: die Finger liegen im Streiflicht. Am Bein der Fensterseite nur unterhalb des Knies
    f2 aus=v2(-d.y,d.x);if(aus.x<0)aus=-aus;const float an=.62f+.16f*wob(b*.13f,40+s)-dreh[s];h.x=simd_normalize(d*sinf(an)-aus*cosf(an));h.y=v2(-h.x.y,h.x.x)*(s?-1.f:1.f);
    c+=aus*(.050f+.010f*wob(b*.21f,50+s));h.c=c;h.spr=1.f+.20f*st;h.arm=.26f;for(int g=0;g<5;g++)h.bieg[g]=.38f+.26f*(1-sstep(.02f+.03f*g,.30f+.03f*g,f))+.08f*wob(b*.6f,60+g+s*7);
    h.h*=1+.10f*PULS;}
  // Pulver im Stoff: so weit waren sie schon
  static const Ky f0[]={{56,0},{92,.40f},{128,.50f},{170,.50f},{272,.45f},{300,.80f},{350,1.02f},{384,1.02f},{394,.8f},{401.5f,0}},f1[]={{64,0},{92,.32f},{128,.42f},{170,.42f},{272,.38f},{300,.74f},{350,1.02f},{384,1.02f},{394,.8f},{401.5f,0}};FLECK[0]=key(f0,b);FLECK[1]=key(f1,b);}
// Höhe des Stoffs unter jeder Hand: Finger sind so lang wie der Weg über den Stoff, nicht wie ihr Schatten von oben. Sonst laufen sie am Schienbein wie Tropfen herunter
void deckeBoden(const std::vector<Vtx>&v){for(Hand&h:HA)if(h.da){float z=-9;for(const Vtx&a:v){f2 d=v2(a.p[0],a.p[1])-h.c;if(simd_length_squared(d)<.02f*.02f)z=std::max(z,a.p[2]);}if(z>-9)h.z=z;}}
static float weit(const Hand&h,f3 p,float r){return r<.012f?1.f:std::min(2.4f,sqrtf(1+(p.z-h.z)*(p.z-h.z)/(r*r)));}
float decke(f3 p,float&we,float&sw){we=sw=0;float o=0;const f2 q=v2(p.x,p.y);
  for(int s=0;s<2;s++){const Hand&h=HA[s];if(h.da&&loesung()!=4/* seit Fassung 19 bewegt sich nichts mehr unter der Decke */){f2 d=q-h.c;float r=simd_length(d);if(r<.42f){const float wt=weit(h,p,r);f2 l=v2(simd_dot(d,h.x),simd_dot(d,h.y))*wt;r*=wt;float v=loesung()?.052f*expf(-l.x*l.x/(.095f*.095f)-l.y*l.y/(.050f*.050f)):1.10f*druck(h,l/1.22f);
        float zelt=.016f*expf(-r*r/(.105f*.105f)); // der Stoff spannt sich über der ganzen Hand
        // Spannfalten: laufen von den Fingerspitzen und vom Handgelenk weg
        float an=atan2f(l.y,l.x),fa=sstep(.055f,.105f,r)*sstep(.27f,.12f,r)*(.35f+.65f*fabsf(cosf(an)));float n=vnoise(V(an*3.1f,r*5.f,s*7.f+3));float ri=1-fabsf(2*fmodf(an*1.9f+n*1.3f+10,1.f)-1);v+=zelt+.0075f*fa*ri*ri;o=std::max(o,v*h.h);}}
    if(FLECK[s]>.005f&&loesung()!=4){float u=0,d=nah(BE[s],q,u);float n=vnoise(V(p.x*9,p.y*9,s*5.f))*.6f+vnoise(V(p.x*31,p.y*31,s*5.f+2))*.4f;float a=sstep(FLECK[s]+.03f,FLECK[s]-.14f,u+(n-.5f)*.18f)*sstep(.30f,.44f,u+(n-.5f)*.12f)*sstep(.105f,.015f,d+(n-.5f)*.085f);(s?sw:we)=std::max(s?sw:we,a*.62f);}
    if(h.da&&loesung()!=4){f2 d=q-h.c;const float r=simd_length(d);if(r<.40f){float v=loesung()?.052f*expf(-r*r/(.06f*.06f)):druck(h,v2(simd_dot(d,h.x),simd_dot(d,h.y))*weit(h,p,r)/1.22f);float n=vnoise(V(p.x*60,p.y*60,s*3.f+9));(s?sw:we)=std::max(s?sw:we,sstep(.030f,.062f,v+(n-.5f)*.016f)*.30f*sat(h.h)*sat((SONG-DROP)/BEAT-60));}}}
  return o;}
float beinruck(double T,int k){if(loesung()==4)return 0;/* unter der Decke bleibt es still */const float b=(T-DROP)/BEAT;static const Ky a[]={{40,0},{52,.18f},{64,.45f},{92,.60f},{97,.20f},{124,.22f},{128,.40f},{134,.10f},{170,0},{271.8f,0},{272.2f,.75f},{304,.90f},{350,1.05f},{382,.85f},{389,.45f},{396,.10f},{399.8f,0}};float A=key(a,b);if(A<.005f)return 0;
  float o=0;for(int i=0;i<4;i++){float s=floorf(b/2)*2-i*2+(k?1:0);float d=b-s;if(d<0)continue;float r=vnoise(V(s*.77f,k*9.f,2.2f));if(r<.42f)continue;float v=(r-.30f)*2.1f*(vnoise(V(s*1.3f,k*5.f,8.f))>.5f?1:-1);o+=v*sstep(0,.16f,d)*expf(-std::max(0.f,d-.16f)*1.9f);}return A*o;}
f3 deckeHand(int s,double T){deckeZeit(T);const Hand&h=HA[s];return h.da?V(h.c.x,h.c.y,.15f):V(ort(BE[s],.5f).x,ort(BE[s],.5f).y,.13f);}
