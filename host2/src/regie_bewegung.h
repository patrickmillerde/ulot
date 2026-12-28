// Regie der Körperbewegung: Rausch im Liegen. Unruhig, nie dramatisch, nie still.
#pragma once
struct Ky{float t,v;};
template<int N> static float key(const Ky(&k)[N],float t){if(t<=k[0].t)return k[0].v;for(int i=1;i<N;i++)if(t<k[i].t){float u=(t-k[i-1].t)/(k[i].t-k[i-1].t);u=u*u*u*(u*(u*6-15)+10);return mixf(k[i-1].v,k[i].v,u);}return k[N-1].v;}
static float wob(float t,float s){return (vnoise(V(t,s,4.7f))-.5f)*2;}
// Lider: die ganze Nacht zu. Zum letzten „What about me?“ gehen sie flatternd auf.
static float lidauf(double T){float b=(T-DROP)/BEAT;if(const char*e=getenv("LID"))return atof(e);static const Ky k[]={{426.7f,0},{427.1f,.34f},{427.35f,.12f},{428.1f,.86f},{430.05f,.90f},{430.25f,.0f},{430.55f,.92f},{436,.95f}};static const Ky v[]={{-2.15f,0},{-1.85f,1.f},{-1.0f,1.f},{-.3f,0}};return b<0?key(v,b):b<426?0:key(k,b);}
constexpr float BLICK0=.04f,BLICK1=-.06f;
extern float BLICK; // 0..1: Singporträt, der Kopf bleibt der Kamera zugewandt (main.mm setzt es je Einstellung)
float beinruck(double T,int bein); // decke.cpp: die Knie zucken, wenn die beiden unter der Decke sind
static void moves(double T,float*w){float s=T-DROP,t=T; // s: Sekunden ab dem Drop
  // Kopf: rollt weg, kommt zurück, presst sich beim Drop ins Kissen
  {static const Ky k[]={{-6.2f,.05f},{-4.4f,.10f},{-2.7f,-.80f},{-1.7f,-.70f},{-.35f,-.15f},{0,-.15f},{.28f,-.62f},{1.1f,-.50f},{2.5f,.30f},{3.4f,.22f},{5.0f,-.55f},{5.6f,-.45f},{7.2f,.10f}};w[0]=key(k,s)+.09f*wob(t*.55f,1)+.03f*wob(t*1.9f,2);}
  {static const Ky k[]={{-6.2f,0},{-3.2f,.35f},{-.4f,-.15f},{0,-.2f},{.24f,-1.25f},{1.3f,-.1f},{3.0f,.45f},{4.8f,-.35f},{7,.1f}};w[1]=key(k,s)+.14f*wob(t*.7f,3);}
  w[2]=.45f*wob(t*.33f,5)+.12f*wob(t*1.2f,6);
  // Rumpf wälzt sich langsam
  {static const Ky k[]={{-6.2f,-.1f},{-4.6f,0},{-2.6f,.95f},{-1.2f,.55f},{0,.05f},{.3f,-.10f},{2.1f,-1.10f},{3.3f,-.95f},{5.5f,.75f},{7.2f,.35f}};w[3]=key(k,s)+.08f*wob(t*.5f,7);}
  {static const Ky k[]={{-6.2f,0},{-3.7f,.42f},{-1.6f,-.35f},{0,0},{1.9f,.55f},{4.2f,-.50f},{6.3f,.25f},{7.4f,.1f}};w[4]=key(k,s);}
  w[5]=.35f*w[3]+.45f*wob(t*.45f,8);w[6]=-.35f*w[3]+.45f*wob(t*.41f,9);
  // Arme schieben übers Laken, Hände suchen
  {static const Ky k[]={{-6.2f,0},{-4.9f,.05f},{-3.0f,.70f},{-1.0f,.20f},{0,.1f},{.3f,-.35f},{2.4f,.75f},{4.9f,-.30f},{7,.25f}};w[7]=key(k,s)+.08f*wob(t*.8f,10);}
  {static const Ky k[]={{-6.2f,0},{-2.4f,-.55f},{-.2f,.10f},{.3f,.50f},{2.9f,-.60f},{5.4f,.40f},{7.2f,0}};w[8]=key(k,s)+.06f*wob(t*.7f,11);}
  auto grip=[&](float a,float on,float off){float d=s-a;return d<0?0.f:sstep(0,on,d)*(1-sstep(on+.25f,on+off,d));};
  w[9]=.28f*wob(t*.85f,12)+.12f*wob(t*2.7f,13)+.95f*grip(0,.14f,1.1f)+.55f*grip(3.4f,.4f,1.3f)+.45f*grip(-3.6f,.5f,1.4f);
  w[10]=.28f*wob(t*.78f,14)+.12f*wob(t*2.4f,15)+.85f*grip(.03f,.16f,1.3f)+.55f*grip(4.6f,.4f,1.2f)+.5f*grip(-2.2f,.5f,1.2f);
  w[11]=.5f*wob(t*.6f,16);w[12]=.5f*wob(t*.52f,17);
  // Kiefer mahlt
  float g=sstep(.38f,.6f,vnoise(V(t*.45f,3,8)));w[13]=.10f+.10f*wob(t*1.1f,18)+.9f*grip(0,.10f,.9f)-.25f*g;w[14]=.95f*g*sinf(t*6.1f+.6f*sinf(t*1.7f));
  // Knie unter der Decke
  {static const Ky k[]={{-6.2f,0},{-3.3f,.95f},{-1.0f,.20f},{0,.2f},{.35f,.75f},{2.2f,-.55f},{4.3f,1.05f},{6.6f,.15f}};w[15]=key(k,s);}
  {static const Ky k[]={{-6.2f,.1f},{-4.4f,-.2f},{-1.9f,.65f},{0,.15f},{.35f,-.35f},{3.1f,.70f},{5.6f,-.40f},{7.2f,.1f}};w[16]=key(k,s);}
  // Lange davor: träges Wälzen, damit er nie daliegt wie eine Leiche
  {float v=std::max(sstep(-6.2f,-8.6f,s),.85f*sstep(32*BEAT,38*BEAT,s)*(1-sstep(362*BEAT,376*BEAT,s))); /* nach dem Drop wälzt er sich weiter */w[0]+=v*.75f*wob(t*.34f,31);w[3]+=v*.95f*wob(t*.27f,32);w[4]+=v*.55f*wob(t*.22f,33);w[7]+=v*.8f*wob(t*.30f,34);w[8]+=v*.7f*wob(t*.26f,35);w[15]+=v*1.0f*wob(t*.24f,36);w[16]+=v*.8f*wob(t*.21f,37);w[17]=0;}
  // Gesamtmaß: deutlich unruhig, aber nie so stark, dass es das Spiel der beiden stört
  w[0]*=1.12f;w[3]*=1.35f;w[4]*=1.40f;w[7]*=1.35f;w[8]*=1.35f;w[15]=w[15]*1.25f+beinruck(T,0);w[16]=w[16]*1.25f+beinruck(T,1);
  // Songende: er wird ruhig. Wenn die Hand loslässt, sackt er zusammen; dann dreht sich der Kopf dem Licht nach
  if(s>380*BEAT){float b=s/BEAT,r=1-.55f*sstep(394,404,b);for(int k=0;k<17;k++)w[k]*=r;static const Ky k0[]={{384,-.30f},{388.5f,-.55f},{392,-.80f},{393.4f,-.35f},{402,-.10f},{412,-.10f},{422,-.40f},{434,-.46f}};w[0]=w[0]*.35f+key(k0,b);static const Ky k1[]={{384,-.2f},{388.5f,-.9f},{393,.25f},{404,.05f},{424,-.25f},{434,-.30f}};w[1]=w[1]*.35f+key(k1,b);w[13]*=.4f;w[14]*=1-sstep(396,402,b);}
  // Rücken drückt sich durch
  {static const Ky k[]={{-1.4f,0},{-.35f,.14f},{-.05f,.05f},{.24f,1.0f},{.62f,.90f},{1.15f,.97f},{1.75f,.62f},{2.6f,.03f},{3.9f,0},{4.42f,.72f},{5.0f,.60f},{5.9f,.02f},{7,0}};float a=key(k,s);if(s>380*BEAT){static const Ky e[]={{384,.10f},{388.6f,.16f},{390.4f,.62f},{391.8f,.55f},{392.8f,.0f},{393.6f,.05f},{395,0}};a=key(e,s/BEAT);}w[17]=a+(.05f+.05f*a)*kickAt(T)+.018f*a*sinf(t*39.f);}
  if(getenv("DBGW"))fprintf(stderr,"w0 %.2f w1 %.2f w2 %.2f w3 %.2f w17 %.2f\n",w[0],w[1],w[2],w[3],w[17]);
  // Singporträt: das Gesicht bleibt lesbar, wiegt sich im Takt, der Rest der Bewegung lebt gedämpft weiter
  if(BLICK>0){const float b=s/BEAT,n=.16f*sinf(b*3.14159f)*(b>-900?1:0)+.10f*wob(t*.6f,71);w[0]=mixf(w[0],BLICK0+.22f*(w[0]-BLICK0)+n,BLICK);w[1]=mixf(w[1],BLICK1+.15f*(w[1]-BLICK1)+.10f*kickAt(T)-.10f*n,BLICK);w[2]=mixf(w[2],.18f+.35f*w[2],BLICK);}
}
