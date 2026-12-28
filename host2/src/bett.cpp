// Bett: Matratze gibt nach, Laken/Kissen/Decke sind echte Stoffsimulationen (XPBD, Jacobi, parallel)
#include "common.h"
#include <atomic>
bool Body::load(const char*path,const Body*vor){FILE*f=fopen(path,"rb");if(!f)return false;uint32_t h[3];fread(h,4,3,f);std::vector<float> v(h[0]*8);fread(v.data(),4,v.size(),f);i.resize(h[1]*3);fread(i.data(),4,i.size(),f);joint.resize(h[2]);for(auto&j:joint){float q[3];fread(q,4,3,f);j=V(q[0],q[1],q[2]);}std::vector<float> rs(h[0]*3);if(fread(rs.data(),4,rs.size(),f)==rs.size())for(uint32_t k=0;k<h[0];k++)rest.push_back(V(rs[k*3],rs[k*3+1],rs[k*3+2]));fclose(f);
  float lo=1;for(uint32_t k=0;k<h[0];k++)lo=std::min(lo,v[k*8+2]);float dz=vor?0:-lo-.046f;hub=dz; // 4,6 cm tief eingesunken. Eigene Haltungen liegen schon in Raumkoordinaten
  for(uint32_t k=0;k<h[0];k++){float*q=&v[k*8];p.push_back(V(q[0],q[1],q[2]+dz));n.push_back(simd_normalize(V(q[3],q[4],q[5])));uv.push_back(simd_make_float2(q[6],q[7]));}for(auto&j:joint)j.z+=dz;if(vor){h1=vor->h1;form=vor->form;for(size_t k=0;k<p.size();k++)p[k]+=n[k]*form[k];}else formen(*this);
  f3 a=p[0],b=p[0];for(auto&q:p){a=simd_min(a,q);b=simd_max(b,q);}sdf.init(a-.03f,b+.03f,.004f,9);const int SL=40;const float R=.022f;std::vector<float> best(sdf.d.size(),1e9f);
  pfor(SL,[&](size_t s){int y0=sdf.ny*s/SL,y1=sdf.ny*(s+1)/SL;for(size_t k=0;k<p.size();k++){f3 q=(p[k]-sdf.lo)/sdf.h;int r=R/sdf.h;int cy=q.y;if(cy+r<y0||cy-r-1>=y1)continue;
      for(int z=std::max(0,(int)q.z-r);z<=std::min(sdf.nz-1,(int)q.z+r+1);z++)for(int y=std::max(y0,cy-r);y<=std::min(y1-1,cy+r+1);y++)for(int x=std::max(0,(int)q.x-r);x<=std::min(sdf.nx-1,(int)q.x+r+1);x++){f3 e=V(x,y,z)-q;float d2=simd_dot(e,e);size_t id=sdf.id(x,y,z);if(d2<best[id]){best[id]=d2;float dn=simd_dot(e,n[k]);sdf.d[id]=(dn<0?-1:1)*std::max(fabsf(dn),sqrtf(d2)*.55f)*sdf.h;}}}});
  pfor(sdf.ny,[&](size_t y){for(int x=0;x<sdf.nx;x++){float last=.03f;for(int z=0;z<sdf.nz;z++){float&d=sdf.d[sdf.id(x,(int)y,z)];if(d>8)d=last<0?-.03f:.03f;else last=d;}}});return true;}
float Body::d(f3 q)const{f3 g=(q-sdf.lo)/sdf.h;if(g.x<0||g.y<0||g.z<0||g.x>=sdf.nx-1||g.y>=sdf.ny-1||g.z>=sdf.nz-1)return .03f;int x=g.x,y=g.y,z=g.z;float u=g.x-x,v=g.y-y,w=g.z-z;auto D=[&](int a,int b,int c){return sdf.d[sdf.id(x+a,y+b,z+c)];};
  return mixf(mixf(mixf(D(0,0,0),D(1,0,0),u),mixf(D(0,1,0),D(1,1,0),u),v),mixf(mixf(D(0,0,1),D(1,0,1),u),mixf(D(0,1,1),D(1,1,1),u),v),w);}
f3 Body::g(f3 q)const{float e=.004f;return simd_normalize(V(d(q+V(e,0,0))-d(q-V(e,0,0)),d(q+V(0,e,0))-d(q-V(0,e,0)),d(q+V(0,0,e))-d(q-V(0,0,e)))+V(0,0,1e-7f));}
void normals(const std::vector<f3>&x,const std::vector<uint32_t>&i,std::vector<f3>&n){n.assign(x.size(),V(0,0,0));for(size_t t=0;t<i.size();t+=3){f3 a=x[i[t]],c=simd_cross(x[i[t+1]]-a,x[i[t+2]]-a);n[i[t]]+=c;n[i[t+1]]+=c;n[i[t+2]]+=c;}for(auto&q:n)q=simd_normalize(q+V(0,0,1e-12f));}
#include "stoff.h"
float Bed::mat(float x,float y)const{float u=std::clamp((x-HX0)/HS,0.f,HX-1.01f),v=std::clamp((y-HY0)/HS,0.f,HY-1.01f);int a=u,b=v;u-=a;v-=b;auto h=[&](int i,int j){return H[j*HX+i];};return mixf(mixf(h(a,b),h(a+1,b),u),mixf(h(a,b+1),h(a+1,b+1),u),v);}
#include "lage.h"
bool Bed::build(const char*bp,const char*cache,const Body*vor){if(!body.load(bp,vor))return false;if(vor){const Lage*l=lageJetzt();return l&&l->bett&&l->bett(*this,cache);}
  H.assign(HX*HY,0);BOT.assign(HX*HY,1.f);auto&bot=BOT;for(auto&q:body.p){int x=(q.x-HX0)/HS+.5f,y=(q.y-HY0)/HS+.5f;for(int b=-1;b<=1;b++)for(int a=-1;a<=1;a++)if(x+a>=0&&y+b>=0&&x+a<HX&&y+b<HY){float&m=bot[(y+b)*HX+x+a];m=std::min(m,q.z);}}
  // Kissen hebt den Kopf: dort trägt nicht die Matratze
  for(int it=0;it<900;it++){std::vector<float> o=H;pfor(HY-2,[&](size_t yy){int y=yy+1;for(int x=1;x<HX-1;x++){float m=(o[y*HX+x-1]+o[y*HX+x+1]+o[(y-1)*HX+x]+o[(y+1)*HX+x])*.25f;H[y*HX+x]=std::min(m*.985f,bot[y*HX+x]-.003f);}});}
  if(FILE*f=fopen(cache,"rb")){bool ok=get(f,sheet)&&get(f,pillow)&&get(f,blanket);fclose(f);if(ok)return true;}
  Rng r(4);
  auto relax=[&](Sim&s,int steps,int its,float dt,std::function<void(float)> fn){for(int k=0;k<steps;k++){if(fn)fn((k+1)/(float)steps);s.step(dt,its);}};
  auto mk=[&](Sim&s,Cloth&c,float bend,float slack){s.x=c.x;s.v.assign(c.x.size(),V(0,0,0));s.i=c.i;std::vector<std::vector<std::pair<int,float>>> L(c.x.size());int nx=c.nx;gridLinks(c.nx,c.ny,0,L,[nx](int a,int b){return b*nx+a;},bend);s.link(L);(void)slack;};
  // --- Laken: leicht zu groß, unter dem Körper verzogen ---
  {float sp=.0125f;int nx=2.42f/sp,ny=2.62f/sp;Cloth c=plane(nx,ny,V(-1.21f,-.42f,0),V(sp,0,0),V(0,sp,0));float w=sp;
    for(int lv=0;lv<3;lv++){Sim s{*this};s.above=false;s.grav=lv?2.5f:3.5f;s.thick=.0025f;s.muM=.62f;if(lv){c=refine(c);w*=.5f;}mk(s,c,lv==2?.10f:.07f,0);
      for(size_t a=0;a<s.x.size();a++){int gx=a%c.nx,gy=a/c.nx;for(int e=s.off[a];e<s.off[a+1];e++){int b=s.nb[e];int dx=b%c.nx-gx,dy=b/c.nx-gy;s.rest[e]=w*sqrtf(dx*dx*1.055f*1.055f+dy*dy*1.045f*1.045f);}}
      if(lv==0){for(auto&q:s.x)q.z=.022f+.017f*wave(q,.17f,3,.9f,1.f)+.006f*wave(q,.07f,8,2.2f,1.f);s.drag=s.pdrag=V(.10f,-.09f,0);s.dragRot=s.pdragRot=.20f;relax(s,60,10,1/90.f,nullptr);s.muM=.45f;
        relax(s,150,12,1/90.f,[&](float t){s.pdrag=s.drag;s.pdragRot=s.dragRot;float u=t<.45f?t/.45f:1;float wob=t>.45f?sinf((t-.45f)/.55f*6.283f)*.012f:0;s.drag=V(.10f*(1-u)+wob,-.09f*(1-u)-wob,0);s.dragRot=.20f*(1-u)-wob*1.5f;});s.muM=.6f;relax(s,50,12,1/90.f,[&](float){s.pdrag=s.drag;s.pdragRot=s.dragRot;s.drag*=.0f;s.dragRot=0;});}
      else{s.muM=.7f;s.damp=.96f;relax(s,lv==1?60:26,lv==1?12:10,1/140.f,nullptr);}
      c.x=s.x;}
    sheet=c;fprintf(stderr,"Laken: %zu Punkte\n",c.x.size());}
  auto field=[&](std::vector<float>&U,const Cloth&c){for(auto&q:c.x){int ux=(q.x+1.3f)/.006f,uy=(q.y+.3f)/.006f;for(int b=0;b<2;b++)for(int a=0;a<2;a++)if(ux+a>=0&&uy+b>=0&&ux+a<434&&uy+b<434)U[(uy+b)*434+ux+a]=std::max(U[(uy+b)*434+ux+a],q.z);}};
  std::vector<float> U(434*434,-1.f);field(U,sheet);
  // --- Kissen: zwei Stoffbahnen, aufgeblasen, unter den Kopf gedrückt ---
  {const float sp=.0078f;const int nx=.74f/sp,ny=.50f/sp;Cloth c;f3 o=V(body.joint[J_HEAD].x+.02f,1.795f,.09f);float an=-.10f;std::vector<int> top(nx*ny),bt(nx*ny);auto at=[&](int x,int y,float z){float u=(x-(nx-1)*.5f)*sp,v=(y-(ny-1)*.5f)*sp;return o+V(u*cosf(an)-v*sinf(an),u*sinf(an)+v*cosf(an),z);};
    for(int y=0;y<ny;y++)for(int x=0;x<nx;x++){bool e=x==0||y==0||x==nx-1||y==ny-1;top[y*nx+x]=c.x.size();c.x.push_back(at(x,y,e?0:.012f));if(e)bt[y*nx+x]=top[y*nx+x];else{bt[y*nx+x]=c.x.size();c.x.push_back(at(x,y,-.012f));}}
    for(int y=0;y+1<ny;y++)for(int x=0;x+1<nx;x++){uint32_t a=top[y*nx+x],b=top[y*nx+x+1],d=top[(y+1)*nx+x],e=top[(y+1)*nx+x+1];c.i.insert(c.i.end(),{a,b,e,a,e,d});a=bt[y*nx+x],b=bt[y*nx+x+1],d=bt[(y+1)*nx+x],e=bt[(y+1)*nx+x+1];c.i.insert(c.i.end(),{a,e,b,a,d,e});}
    Sim s{*this};s.x=c.x;s.v.assign(c.x.size(),V(0,0,0));s.i=c.i;std::vector<std::vector<std::pair<int,float>>> L(c.x.size());gridLinks(nx,ny,0,L,[&](int a,int b){return top[b*nx+a];},.10f);gridLinks(nx,ny,0,L,[&](int a,int b){return bt[b*nx+a];},.10f);s.link(L);for(auto&q:s.rest)q=std::min(q,2.01f*sp);
    s.UH=U;s.press=70;s.vol0=.0190f;s.thick=.004f;s.muM=.5f;s.muB=.4f;s.damp=.97f;
    // Kopf kommt von oben herab
    relax(s,420,14,1/140.f,[&](float t){s.pdrag=s.drag;s.drag=V(0,0,.14f*(1-sstep(.30f,.85f,t)));});c.x=s.x;c.nx=0;pillow=c;fprintf(stderr,"Kissen: %zu Punkte\n",c.x.size());}
  // --- Decke: zwei Stoffbahnen mit Füllung, zur Taille hin zusammengeschoben ---
  {const float sp=.0092f;const float L=1.98f,W=2.12f;const int nx=W/sp,ny=L/sp;Cloth c;std::vector<int> top(nx*ny),bt(nx*ny);std::vector<float> Y(ny);float yy=0,an=.11f;for(int y=0;y<ny;y++){Y[y]=yy;yy+=sp*mixf(.90f,.50f,sstep(.50f,.97f,y/(float)ny));}
    auto at=[&](int x,int y,float z){float t=y/(float)ny,k=sstep(.40f,.95f,t);float u=(x-(nx-1)*.5f)*sp*.90f+.02f,v=Y[y]-yy+.945f;v+=.09f*(fbm(V(u*2.3f,t*1.5f,4),3)-.45f);f3 q=V(u*cosf(an)-(v-.9f)*sinf(an),.9f+u*sinf(an)+(v-.9f)*cosf(an),0);
      q.z=.36f+z+mixf(.025f,.070f,k)*wave(V(u*mixf(1,.40f,k),v,0),mixf(.30f,.17f,k),5,1.45f,.45f);return q;};
    for(int y=0;y<ny;y++)for(int x=0;x<nx;x++){bool e=x==0||y==0||x==nx-1||y==ny-1;top[y*nx+x]=c.x.size();c.x.push_back(at(x,y,e?0:.010f));if(e)bt[y*nx+x]=top[y*nx+x];else{bt[y*nx+x]=c.x.size();c.x.push_back(at(x,y,-.010f));}}
    for(int y=0;y+1<ny;y++)for(int x=0;x+1<nx;x++){uint32_t a=top[y*nx+x],b=top[y*nx+x+1],d=top[(y+1)*nx+x],e=top[(y+1)*nx+x+1];c.i.insert(c.i.end(),{a,b,e,a,e,d});a=bt[y*nx+x],b=bt[y*nx+x+1],d=bt[(y+1)*nx+x],e=bt[(y+1)*nx+x+1];c.i.insert(c.i.end(),{a,e,b,a,d,e});}
    Sim s{*this};s.x=c.x;s.v.assign(c.x.size(),V(0,0,0));s.i=c.i;std::vector<std::vector<std::pair<int,float>>> K(c.x.size());gridLinks(nx,ny,0,K,[&](int a,int b){return top[b*nx+a];},.12f);gridLinks(nx,ny,0,K,[&](int a,int b){return bt[b*nx+a];},.12f);
    // Steppung: Ober- und Unterseite sind locker verbunden, sonst wird es ein Ballon
    s.link(K);std::vector<f3> flat(c.x.size());for(int y=0;y<ny;y++)for(int x=0;x<nx;x++)flat[top[y*nx+x]]=flat[bt[y*nx+x]]=V(x*sp,y*sp,0);for(size_t a=0;a<s.x.size();a++)for(int e=s.off[a];e<s.off[a+1];e++)s.rest[e]=std::max(simd_length(flat[a]-flat[s.nb[e]]),1e-4f);
    { // Decke liegt auf einer weichen Hülle des Körpers, nicht auf jeder Kontur
      std::vector<float> T(434*434,-1.f);for(auto&q:body.p){if(q.y>1.02f)continue;int ux=(q.x+1.3f)/.006f,uy=(q.y+.3f)/.006f;for(int b=-1;b<=1;b++)for(int a=-1;a<=1;a++)if(ux+a>=0&&uy+b>=0&&ux+a<434&&uy+b<434)T[(uy+b)*434+ux+a]=std::max(T[(uy+b)*434+ux+a],q.z);}
      auto pass=[&](std::vector<float> A,int rad,bool mx){std::vector<float> O=A;for(int ax=0;ax<2;ax++){std::vector<float> I=O;pfor(434,[&](size_t l){for(int k=0;k<434;k++){float v=mx?-9.f:9.f;for(int e=-rad;e<=rad;e++){int j=std::clamp(k+e,0,433);float q=ax?I[j*434+l]:I[l*434+j];v=mx?std::max(v,q):std::min(v,q);}(ax?O[k*434+l]:O[l*434+k])=v;}});}return O;};
      std::vector<float> M=T;for(auto&v:M)v=std::max(v,.0f);M=pass(pass(M,15,true),13,false);for(int it=0;it<60;it++){auto O=M;pfor(432,[&](size_t yy){int y=yy+1;for(int x=1;x<433;x++)M[y*434+x]=std::max(T[y*434+x],(O[y*434+x-1]+O[y*434+x+1]+O[(y-1)*434+x]+O[(y+1)*434+x])*.25f);});}
      for(size_t k=0;k<U.size();k++){float y=-.3f+.006f*(k/434);if(y<1.02f&&M[k]>.012f)U[k]=std::max(U[k],M[k]+.004f);}}
    s.UH=U;s.press=9;s.vol0=.105f;s.thick=.0085f;s.muM=.7f;s.muB=.6f;s.damp=.975f;s.grav=6;relax(s,330,16,1/120.f,nullptr);s.damp=.93f;relax(s,60,16,1/160.f,nullptr);c.x=s.x;c.nx=0;blanket=c;fprintf(stderr,"Decke: %zu Punkte\n",c.x.size());}
  if(FILE*f=fopen(cache,"wb")){put(f,sheet);put(f,pillow);put(f,blanket);fclose(f);}return true;}
