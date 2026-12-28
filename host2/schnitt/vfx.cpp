// VFX für den Anfang: Übergabe im Klo. Freistellen gegen den leeren Hintergrund, neues Licht, aus Pillen werden Mandy (schwarze Kristalle) und Charly (weißes Pulver),
// die beiden laufen dem Käufer den Arm hoch.   ./vfx nah aus.mp4   ./vfx kapuze aus.mp4   (BILD=12,40 schreibt nur diese Bilder als PNG-Bogen)
#include "../src/common.h"
#include <cstdlib>
#include <cstring>
using Im=std::vector<float>;constexpr int W=1920,H=1080;constexpr size_t N=(size_t)W*H;
float kickAt(double){return 0;}
struct Lese{FILE*p;std::vector<uint8_t> d;int w,h;Lese(const char*datei,double ss,const char*vf,int w_=W,int h_=H):w(w_),h(h_){char k[900];snprintf(k,sizeof k,"ffmpeg -v error -ss %.3f -i archiv/neu/%s -vf \"fps=25,%s,scale=%d:%d:flags=lanczos,format=rgb24\" -f rawvideo -",ss,datei,vf,w,h);p=popen(k,"r");d.resize((size_t)w*h*3);}
  bool naechstes(){return fread(d.data(),1,d.size(),p)==d.size();} ~Lese(){pclose(p);}
  f3 at(size_t i)const{auto l=[](uint8_t v){static float t[256];static bool ok=false;if(!ok){for(int k=0;k<256;k++)t[k]=powf(k/255.f,2.2f);ok=true;}return t[v];};return V(l(d[i*3]),l(d[i*3+1]),l(d[i*3+2]));}};
static void kasten(Im&a,int w,int h,int r){if(r<1)return;Im t(a.size());float k=1.f/(2*r+1);pfor(h,[&](size_t y){const float*q=&a[y*w];float s=0;for(int i=-r;i<=r;i++)s+=q[std::clamp(i,0,w-1)];for(int x=0;x<w;x++){t[y*w+x]=s*k;s+=q[std::min(x+r+1,w-1)]-q[std::max(x-r,0)];}});
  pfor((w+31)/32,[&](size_t b){int x0=b*32,x1=std::min(w,x0+32);float s[32];for(int x=x0;x<x1;x++){s[x-x0]=0;for(int i=-r;i<=r;i++)s[x-x0]+=t[(size_t)std::clamp(i,0,h-1)*w+x];}for(int y=0;y<h;y++)for(int x=x0;x<x1;x++){a[(size_t)y*w+x]=s[x-x0]*k;s[x-x0]+=t[(size_t)std::min(y+r+1,h-1)*w+x]-t[(size_t)std::max(y-r,0)*w+x];}});}
static Im weich(Im a,int r){kasten(a,W,H,r);kasten(a,W,H,r);return a;}
static Im dehn(const Im&m,int r,bool zu){Im a=m;kasten(a,W,H,r);pfor(H,[&](size_t y){for(int x=0;x<W;x++){float&v=a[y*W+x];v=zu?sstep(.10f,.22f,v):sstep(.78f,.92f,v);}});return a;} // aufweiten oder schrumpfen
static Im schliess(const Im&m,int r){return dehn(dehn(m,r,true),r,false);}
// Hintergrund weit weg, stark unscharf wie bei offener Blende: Scheibe statt Glocke, Lichter bleiben rund
static Im bokeh(const Im&a,int w,int h,float r){Im o(a.size());int R=ceilf(r);pfor(h,[&](size_t y){for(int x=0;x<w;x++){float s=0,g=0;for(int j=-R;j<=R;j++){float q=r*r-j*j;if(q<0)continue;int e=sqrtf(q);int yy=std::clamp((int)y+j,0,h-1);for(int i=-e;i<=e;i++){float v=a[(size_t)yy*w+std::clamp(x+i,0,w-1)];float k=1+3*v;s+=v*k;g+=k;}}o[y*w+x]=s/g;}});return o;}
static Im gross(const Im&a,int w,int h){Im o(N);pfor(H,[&](size_t y){for(int x=0;x<W;x++){float fx=std::clamp((x+.5f)*w/W-.5f,0.f,w-1.01f),fy=std::clamp((y+.5f)*h/H-.5f,0.f,h-1.01f);int i=fx,j=fy;float u=fx-i,v=fy-j;const float*p=&a[(size_t)j*w+i];o[y*W+x]=(p[0]*(1-u)+p[1]*u)*(1-v)+(p[w]*(1-u)+p[w+1]*u)*v;}});return o;}
// Ein Korn: kantiges Bruchstück aus drei Flächen, hart, behält Form und Größe
struct Korn{float x,y,r,w,hell;bool schwarz;};
static void male(Im&L,const Korn&k){int R=ceilf(k.r*1.3f);int cx=k.x,cy=k.y;if(cx<-R||cy<-R||cx>=W+R||cy>=H+R)return;float ca=cosf(k.w),sa=sinf(k.w);for(int j=-R;j<=R;j++)for(int i=-R;i<=R;i++){int X=cx+i,Y=cy+j;if(X<0||Y<0||X>=W||Y>=H)continue;float dx=X+.5f-k.x,dy=Y+.5f-k.y,u=(dx*ca+dy*sa)/k.r,v=(-dx*sa+dy*ca)/k.r;
    float d=std::max({u*.9f+v*.35f,-u*.75f+v*.62f,-v*.95f+u*.1f});float a=sat((.78f-d)*k.r+.5f);if(a<=0)continue;int fl=u*.9f+v*.35f>-u*.75f+v*.62f?0:(v<-.1f?2:1);float s=fl==2?1.f:fl==0?.62f:.34f;
    float val=k.schwarz?(fl==2&&k.hell>.86f?.55f:.0035f):(.16f+.95f*s)*k.hell;float&o=L[(size_t)Y*W+X];o=o*(1-a)+val*a;}}
static float puls(double b){double p=fmod(b+4000,2);return exp(-p*2.4);} // im Intro spielt keine Bassdrum: der Bass atmet auf jeden zweiten Schlag
int main(int c,char**v){if(c<3)return 1;const bool nah=!strcmp(v[1],"nah");std::vector<int> bl;if(const char*e=getenv("BILD"))for(const char*q=e;q&&*q;q=strchr(q,',')?strchr(q,',')+1:nullptr)bl.push_back(atoi(q));
  const int NF=nah?82:70;const double b0=nah?-149.6:-153.4; // Schlag beim ersten Bild
  char k[700];if(bl.empty())snprintf(k,sizeof k,"ffmpeg -v error -y -f rawvideo -pix_fmt gray -s %dx%d -r 25 -i - -c:v libx264 -preset fast -crf 12 -pix_fmt yuv420p '%s'",W,H,v[2]);else snprintf(k,sizeof k,"ffmpeg -v error -y -f rawvideo -pix_fmt gray -s %dx%d -i - -vf scale=960:-1:flags=area,tile=2x%d -frames:v 1 '%s'",W,H,((int)bl.size()+1)/2,v[2]);FILE*out=popen(k,"w");
  Lese in(nah?"px7231747.mp4":"px7230306.mp4",nah?4.68:4.6,nah?"null":"crop=iw*.60:ih*.60:iw*.02:ih*.10");
  Im P[3];for(auto&q:P)q.assign(N,0);
  if(nah){Lese leer("px7231747.mp4",.4,"null");int n=0;while(n<30&&leer.naechstes()){n++;for(size_t i=0;i<N;i++){f3 q=leer.at(i);P[0][i]+=q.x;P[1][i]+=q.y;P[2][i]+=q.z;}}for(auto&q:P){for(float&x:q)x/=n;kasten(q,W,H,6);}}
  constexpr int bw=480,bh=270;const float bogen=nah?9.f:1.6f;Lese hint("px10188500.mp4",0,nah?"crop=iw*.60:ih*.60:0:ih*.12":"crop=iw*.50:iw*.50*9/16:iw*.47:ih*.10",bw,bh);
  std::vector<uint8_t> px(N);Im hg;f2 cp{0,0},hand{0,0};bool gef=false;std::vector<f2> mitte(W,f2{-1,0}); // Armmitte und halbe Dicke je Spalte
  for(int f=0;f<NF;f++){if(!in.naechstes())break;const double b=b0+f/25./BEAT;const float pu=puls(b);if(hint.naechstes()||hg.empty()){Im s((size_t)bw*bh);for(size_t i=0;i<s.size();i++){f3 q=hint.at(i);s[i]=q.x*.5f+q.y*.3f+q.z*.35f;}hg=gross(bokeh(s,bw,bh,bogen),bw,bh);}
    if(!nah&&f==0){ // kein leeres Bild vorhanden: Hintergrund als weiche Fläche aus den hellen Bildpunkten
      for(int ch=0;ch<3;ch++){double A[6][7]={};for(int y=4;y<H;y+=16)for(int x=4;x<W;x+=16){f3 q=in.at((size_t)y*W+x);if(q.y<.30f||q.x>q.z*1.02f)continue;double u=x/(double)W-.5,w=y/(double)H-.5,z[6]={1,u,w,u*u,w*w,u*w};for(int i=0;i<6;i++){for(int j=0;j<6;j++)A[i][j]+=z[i]*z[j];A[i][6]+=z[i]*(ch==0?q.x:ch==1?q.y:q.z);}}
        for(int i=0;i<6;i++){A[i][i]+=1e-6;for(int r=0;r<6;r++)if(r!=i){double g=A[r][i]/A[i][i];for(int j=i;j<7;j++)A[r][j]-=g*A[i][j];}}for(size_t i=0;i<N;i++){double u=(i%W)/(double)W-.5,w=(i/W)/(double)H-.5;P[ch][i]=A[0][6]/A[0][0]+A[1][6]/A[1][1]*u+A[2][6]/A[2][2]*w+A[3][6]/A[3][3]*u*u+A[4][6]/A[4][4]*w*w+A[5][6]/A[5][5]*u*w;}}}
    // 1. Freistellen
    Im a(N),Y(N),rosa(N),schein(N),haut(N),glanz(N);pfor(H,[&](size_t y){for(int x=0;x<W;x++){size_t i=y*W+x;f3 q=in.at(i),p=V(P[0][i],P[1][i],P[2][i]);f3 r=q/p;float mx=std::max({fabsf(r.x-1),fabsf(r.y-1),fabsf(r.z-1)}),sp=std::max({r.x,r.y,r.z})-std::min({r.x,r.y,r.z});a[i]=std::max(sstep(.07f,.20f,mx),sstep(.06f,.16f,sp));Y[i]=q.x*.45f+q.y*.40f+q.z*.15f;
        int R=in.d[i*3],G=in.d[i*3+1],B=in.d[i*3+2];float sat3=R-std::min(G,B);rosa[i]=nah?sstep(16,30,B-G)*sstep(150,185,R):0;haut[i]=sstep(16,34,sat3)*(1-rosa[i])*(1-sstep(18,32,G-B));schein[i]=a[i]*(1-haut[i])*(1-rosa[i])*sstep(.045f,.10f,Y[i]);glanz[i]=std::max(0.f,q.y-p.y*1.04f);}});
    Im dicht=schliess(a,nah?9:3);
    // 2. Tütchen und Schein
    Im mandy(N,0),charly(N,0),geld(N,0);if(nah){double sx=0,sy=0,sg=0;for(size_t i=0;i<N;i+=3)if(rosa[i]>.4f){sx+=i%W;sy+=i/W;sg++;}if(sg>60){f2 q{(float)(sx/sg),(float)(sy/sg)};cp=gef?cp+(q-cp)*.75f:q;gef=true;}
      mandy=schliess(rosa,13);Im hd=dehn(dehn(haut,7,false),10,true);geld=schliess(schein,16);
      pfor(H,[&](size_t y){for(int x=0;x<W;x++){size_t i=y*W+x;float fin=hd[i];float dx=x-cp.x,dy=y-cp.y;mandy[i]*=1-fin;float ex=(dx-98-.10f*dy)/46.f,ey=(dy-4)/50.f,e=ex*ex*ex*ex+ey*ey*ey*ey;float ob=-30+.28f*(dx-98)+22*(vnoise(V(dx*.045f,2,4))-.5f)+7*(vnoise(V(dx*.21f,6,4))-.5f);charly[i]=gef?(1-sstep(.84f,1.f,e))*sstep(ob-2,ob+2,dy)*(1-fin)*(1-mandy[i]):0;geld[i]*=(1-fin)*(1-mandy[i])*(1-charly[i])*(1-sstep(-62,-46,dy)*sstep(-170,-150,dx)*(1-sstep(138,152,dx)));}});}
    Im Yw=weich(Y,nah?15:4);
    // 3. Neues Licht: vorn fast nichts, hinten das Klo im Dunst. Kante läuft um die Umrisse.
    Im bg(N);const float fl=1+.10f*(vnoise(V(b*1.9f,1,1))-.5f)+(vnoise(V(b*.8f,7,3))>.66f?-.18f*vnoise(V(b*9.f,3,5)):0);const float lx=nah?.46f:.60f,ly=nah?.34f:.36f;
    pfor(H,[&](size_t y){for(int x=0;x<W;x++){size_t i=y*W+x;float X=(x/(float)W-lx)*W/H,Z=y/(float)H-ly,r2=X*X+Z*Z;float dunst=fbm(V(x*.0022f+b*.05f,y*.0030f-b*.03f,b*.06f),4);float pool=expf(-r2*(nah?3.2f:3.8f));float h=powf(hg[i]*(nah?2.2f:2.3f),nah?1.7f:1.6f)*(nah?.46f:.85f);bg[i]=(h*(.05f+1.5f*pool)+(nah?.045f:.035f)*pool*(.3f+1.4f*dunst))*fl;}});
    Im mb=weich(dicht,nah?22:12),mk=weich(dicht,nah?3:2),hb=weich(bg,24);Im L(N);
    pfor(H,[&](size_t y){for(int x=0;x<W;x++){size_t i=y*W+x;float m=dicht[i];float yy=Y[i];if(geld[i]>0)yy=mixf(yy,.34f*Yw[i]+.04f+.03f*(yy-Yw[i]),geld[i]);float gy=(mb[std::min(y+14,(size_t)H-1)*W+x]-mb[(y>14?y-14:0)*W+x]);float oben=sat(.18f+1.5f*gy);float fg=powf(yy*1.9f,nah?2.1f:1.45f)*(nah?.62f:.035f)*(nah?.12f+oben:1.f);
        float gk=mk[std::min(y+4,(size_t)H-1)*W+x]-mk[(y>4?y-4:0)*W+x];float kante=(1-mk[i])*(.25f+2.4f*sat(gk))+(1-mb[i])*.35f*sat(.2f+gy);fg+=hb[i]*kante*(nah?1.0f:.7f)*(.18f+3.2f*yy);
        if(mandy[i]>0){float dx=x-cp.x,dy=y-cp.y;float best=9,zw=9;int hx=0,hy=0;float g=9.5f;int gx=floorf(dx/g),gy=floorf(dy/g);for(int j=-1;j<=1;j++)for(int q=-1;q<=1;q++){float ux=(gx+q+.15f+.7f*h31(gx+q,gy+j,1))*g-dx,uy=(gy+j+.15f+.7f*h31(gx+q,gy+j,2))*g-dy,d=sqrtf(ux*ux+uy*uy)/g;if(d<best){zw=best;best=d;hx=gx+q;hy=gy+j;}else if(d<zw)zw=d;}
          float fac=h31(hx,hy,3);float kr=.004f+.03f*fac*fac+(fac>.72f?.60f*fl:0)*(1-best)+.13f*(1-sstep(0,.16f,zw-best));fg=mixf(fg,kr+glanz[i]*.5f,mandy[i]);}
        if(charly[i]>0){float dx=x-cp.x,dy=y-cp.y;float kl=fbm(V(dx*.055f,dy*.055f,3),4),fn=h31((int)floorf(dx*.5f),(int)floorf(dy*.5f),5);float pw=.20f+.75f*sstep(.30f,.72f,kl)+.22f*(fn-.5f);pw*=.62f+.5f*sat(.5f-dy*.008f);fg=mixf(fg,pw*.72f+glanz[i]*.4f,charly[i]);}
        // Folie der Tütchen: durchsichtig, aber sie fängt Licht
        float folie=(nah&&gef&&fabsf(x-cp.x-40)<190&&y-cp.y>-90&&y-cp.y<80)?glanz[i]*1.3f:0;L[i]=bg[i]*(1-m)+fg*m+folie*(1-m);}});
    // 4. Die beiden steigen über: vom Tütchen auf den Arm, der es nimmt
    if(nah&&gef){pfor(W,[&](size_t x){int best=0,bs=-1,s=-1;for(int y=0;y<=H;y++){bool on=y<H&&dicht[(size_t)y*W+x]>.5f;if(on&&s<0)s=y;if(!on&&s>=0){if(y-s>best){best=y-s;bs=s;}s=-1;}}f2 n=bs<0?f2{-1,0}:f2{bs+best*.5f,best*.5f};mitte[x]=mitte[x].y<=0||n.y<=0?n:mitte[x]+(n-mitte[x])*.6f;});
      std::vector<f2> g=mitte;for(int x=0;x<W;x++){float s=0,h=0,n=0;for(int q=-14;q<=14;q+=2){int X=std::clamp(x+q,0,W-1);if(mitte[X].y>0){s+=mitte[X].x;h+=mitte[X].y;n++;}}if(n>0)g[x]=f2{s/n,h/n};}
      const float seit=(b-(-147.4))*BEAT;const float x0=cp.x+30;const float front=seit<0?0:(230*seit+380*seit*seit);std::vector<Korn> K;K.reserve(200000);Rng r(77);const int NK=300000;
      for(int n=0;n<NK;n++){float s=-40+powf(r.u(),1.1f)*1190,q=r.r(-1,1),h1=r.u(),h2=r.u(),h3=r.u(),win=r.u()*6.28f;if(seit<0)continue;float X=x0+s;if(X>=W-1||X<0)continue;f2 m=g[(int)X];if(m.y<=4)continue;
        // Adern: Grate in einem verzogenen Rauschen, in Pixeln auf dem Arm, damit nichts gestreckt wirkt. Die Körner laufen darin vorwärts.
        float Q=q*m.y,z=b*.045f;const float Yo=m.x+Q;{size_t i0=(size_t)std::clamp(Yo,0.f,H-1.f)*W+(int)X;if(dicht[i0]<.5f||geld[i0]>.3f||mandy[i0]>.3f||charly[i0]>.3f)continue;if(haut[i0]<.3f&&Y[i0]>.03f)continue;}s=hypotf(X-x0,(Yo-cp.y+30)*.8f);if(s>front+90)continue;float wx=70*(fbm(V(s*.0075f,Q*.0085f,z+3),3)-.45f),wy=70*(fbm(V(s*.0075f,Q*.0085f,z+9),3)-.45f);auto ader=[&](float mst,float sd){float w=vnoise(V((s+wx)*mst*.62f,(Q+wy)*mst,sd+z));return 1-fabsf(2*w-1);};
        float a1=ader(.021f,1),a2=ader(.047f,20),a3=ader(.10f,40);float fr=front+260*(vnoise(V(Q*.035f,s*.003f,5))-.5f)*std::min(1.f,front/200);float nahe=1-sstep(60,900,s);
        float dick=sstep(fr,fr-330,s);float d=sstep(.955f-.10f*dick*nahe,1.f,a1)+.7f*sstep(.955f-.05f*dick*nahe,1.f,a2)*sstep(.45f,.75f,a1+nahe*.12f)+.35f*sstep(.96f,1.f,a3)*nahe*dick+.012f*nahe;d*=sstep(fr+6,fr-50,s)*(.45f+.55f*nahe);if(h2>d*.55f)continue;
        bool sch=fbm(V((s-wx)*.011f,(Q-wy)*.013f,z*2+60),3)+.05f*(h3-.5f)<.44f; // zwei Reviere mit scharfer Grenze
        float st=powf(vnoise(V(s*.06f,Q*.03f,floorf(b/2)*7.f+(sch?2:6))),5)*150*pu*sstep(fr,fr-120,s);float rand2=fabsf(q);float Yp=m.x+Q*.985f+(q>=0?1:-1)*st*rand2*h1*h1+1.6f*sinf(b*2.3f+win);X+=1.6f*cosf(b*1.9f+win*3)-st*.30f*h3*h1;
        float licht=.16f+1.05f*powf(sat(.62f-.62f*q),1.6f);K.push_back({X,Yp,h1<.86f?1.05f+.95f*h3:h1<.985f?2.1f+1.1f*h3:3.3f+1.5f*h3,win,licht*(.35f+.75f*h3*h3)*fl,sch});}
      // Staub am Tütchen: löst sich beim Griff, fällt, wird vom Licht hinten getroffen
      if(seit>-.1f)pfor(H,[&](size_t y){for(int x=0;x<W;x++){float t=seit+.1f,X=x-cp.x-60,Yq=y-cp.y-20-90*t*t,R=60+150*(1-expf(-2.2f*t));float q=(X*X+Yq*Yq*.6f)/(R*R);if(q>5)continue;float w=fbm(V(X*.011f+t*.5f,Yq*.009f-t*1.1f,t*.7f),5);L[y*W+x]+=.34f*expf(-q)*sstep(.36f,.74f,w)*expf(-1.1f*t)*sat(t*7)*fl;}});
      for(int n=0;n<9000;n++){float t0=-.12f+1.9f*powf(r.u(),1.7f),h1=r.u(),h2=r.u(),h3=r.u(),an=r.r(0,6.28f),win=r.u()*6.28f;float t=seit-t0;float sp=260*h1*h1*h1;if(t<0||t>1.5f)continue;float X=cp.x+50+r.n()*52+cosf(an)*sp*(1-expf(-2.6f*t)),Yq=cp.y+18+r.n()*16+sinf(an)*sp*.6f*(1-expf(-2.6f*t))+(50+330*h2*h2)*t*t;f3 wq=V(X*.012f,Yq*.012f,t*1.3f+n*.0004f);X+=95*t*(fbm(wq,3)-.45f);Yq+=60*t*(fbm(wq+V(20,0,0),3)-.45f);bool sch=h3<.30f;float he=powf(h3,5)*1.5f+.10f;K.push_back({X,Yq,h2<.96f?.75f+.75f*h1:2.1f+1.3f*h1,win+t*r.r(-9,9),he*(1-sstep(.8f,1.5f,t)),sch});}
      for(auto&q:K)male(L,q);}
    if(!nah){ // Staub in der Luft zwischen den beiden, das Tütchen glimmt
      Rng r(5);for(int n=0;n<900;n++){float h=r.u(),X=r.u()*W+30*sinf(b*.3f+n),Yq=fmodf(r.u()*H+b*9*(.3f+h),H);float d=fabsf(X/W-lx);male(L,{X,Yq,.9f+1.1f*h*h,r.u()*6.28f+(float)b,.30f*expf(-d*d*14)*h,false});}}
    if(!bl.empty()&&std::find(bl.begin(),bl.end(),f)==bl.end())continue;pfor(H,[&](size_t y){for(int x=0;x<W;x++){float q=std::max(L[y*W+x],0.f);q=q/(1+.25f*q);px[y*W+x]=sat(powf(q,1/2.2f))*255+.5f;}});fwrite(px.data(),1,N,out);}
  pclose(out);return 0;}
