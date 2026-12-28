#include "common.h"
void surfaceNets(const Grid&g,std::vector<f3>&P,std::vector<f3>&N,std::vector<uint32_t>&I){
  int nx=g.nx,ny=g.ny,nz=g.nz;std::vector<int> map((size_t)nx*ny*nz,-1);
  std::vector<std::vector<f3>> sp(nz),sn(nz);std::vector<std::vector<uint32_t>> si(nz);
  pfor(nz-1,[&](size_t z){for(int y=0;y<ny-1;y++)for(int x=0;x<nx-1;x++){
    float c[8];int m=0;for(int k=0;k<8;k++){c[k]=g.d[g.id(x+(k&1),y+((k>>1)&1),(int)z+(k>>2))];if(c[k]<0)m|=1<<k;}
    if(m==0||m==255)continue;f3 s=V(0,0,0);int n=0;
    for(int a=0;a<8;a++)for(int ax=0;ax<3;ax++){int b=a|(1<<ax);if(b==a)continue;if(((m>>a)&1)==((m>>b)&1))continue;
      float t=c[a]/(c[a]-c[b]);f3 q=V(a&1,(a>>1)&1,a>>2);q[ax]+=t;s+=q;n++;}
    s/=n;f3 gr=V(0,0,0);for(int k=0;k<8;k++){float wx=(k&1)?s.x:1-s.x,wy=(k&2)?s.y:1-s.y,wz=(k&4)?s.z:1-s.z;
      gr.x+=((k&1)?1:-1)*c[k]*wy*wz;gr.y+=((k&2)?1:-1)*c[k]*wx*wz;gr.z+=((k&4)?1:-1)*c[k]*wx*wy;}
    map[g.id(x,y,(int)z)]=(int)sp[z].size();sp[z].push_back(g.lo+g.h*(V(x,y,z)+s));sn[z].push_back(simd_normalize(gr+V(1e-9,0,0)));}});
  std::vector<int> off(nz+1,0);for(int z=0;z<nz;z++)off[z+1]=off[z]+(int)sp[z].size();
  P.resize(off[nz]);N.resize(off[nz]);
  pfor(nz,[&](size_t z){std::copy(sp[z].begin(),sp[z].end(),P.begin()+off[z]);std::copy(sn[z].begin(),sn[z].end(),N.begin()+off[z]);});
  auto M=[&](int x,int y,int z){return (uint32_t)(map[g.id(x,y,z)]+off[z]);};
  pfor(nz-1,[&](size_t zz){int z=(int)zz;auto&o=si[z];if(z==0)return;for(int y=1;y<ny-1;y++)for(int x=1;x<nx-1;x++){bool a=g.d[g.id(x,y,z)]<0;
    auto Q=[&](uint32_t p,uint32_t q,uint32_t r,uint32_t s,bool f){if(f)std::swap(q,s);o.insert(o.end(),{p,q,r,p,r,s});};
    if(a!=(g.d[g.id(x+1,y,z)]<0))Q(M(x,y-1,z-1),M(x,y,z-1),M(x,y,z),M(x,y-1,z),!a);
    if(a!=(g.d[g.id(x,y+1,z)]<0))Q(M(x-1,y,z-1),M(x-1,y,z),M(x,y,z),M(x,y,z-1),!a);
    if(z<nz-2&&a!=(g.d[g.id(x,y,z+1)]<0))Q(M(x-1,y-1,z),M(x,y-1,z),M(x,y,z),M(x-1,y,z),!a);}});
  size_t n=0;for(auto&s:si)n+=s.size();I.clear();I.reserve(n);for(auto&s:si)I.insert(I.end(),s.begin(),s.end());}
