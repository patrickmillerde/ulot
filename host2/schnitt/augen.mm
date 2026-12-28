// Augen: sucht in den Filmausschnitten (data/clips/*.raw) Gesichter und schreibt je Bild, wo der Glitch-Streifen liegt (data/clips/<name>.aug).
// Rechnet nur auf diesem Rechner (Vision-Bibliothek von macOS). Aufruf: ./augen c10 k00 ...   ohne Namen: alle
// Von Hand: data/augen_hand.txt, je Zeile  name bild x y breite winkelgrad  (Bildpunkte im Ausschnitt 960x540). Mehrere Zeilen mit derselben Spur: name#2 ...  Breite 0: Spur endet. "name aus": keine Automatik für diesen Ausschnitt. "name ohne x y a b": die gefundene Spur, die in Bild a bis b am nächsten an x y liegt, dort weglassen (die Reihenfolge der Spuren wechselt von Lauf zu Lauf)
#import <Vision/Vision.h>
#import <CoreGraphics/CoreGraphics.h>
#include <vector>
#include <string>
#include <map>
#include <fstream>
#include <sstream>
#include <filesystem>
#include <thread>
#include <atomic>
constexpr int W=960,H=540;struct P{float x,y,b,w;};struct Spur{std::map<int,P> p;};
static std::vector<Spur> suche(const std::string&n,int&N){std::vector<Spur> S;FILE*f=fopen(("data/clips/"+n+".raw").c_str(),"rb");if(!f)return S;fseek(f,0,SEEK_END);size_t s=ftell(f);rewind(f);std::vector<uint8_t> d(s);fread(d.data(),1,s,f);fclose(f);N=s/((size_t)W*H);
  for(int k=0;k<N;k++)@autoreleasepool{std::vector<uint8_t> g(d.begin()+(size_t)k*W*H,d.begin()+(size_t)(k+1)*W*H);long h[256]={};for(auto v:g)h[v]++;long c=0;int lo=0,hi=255;for(int i=0;i<256;i++){c+=h[i];if(c<W*H*.01)lo=i;if(c<W*H*.985)hi=i;}hi=std::max(hi,lo+24);for(auto&v:g)v=255*powf(std::clamp((v-lo)/(float)(hi-lo),0.f,1.f),.70f);
    CGColorSpaceRef cs=CGColorSpaceCreateDeviceGray();CGContextRef cx=CGBitmapContextCreate(g.data(),W,H,8,W,cs,kCGImageAlphaNone);CGImageRef im=CGBitmapContextCreateImage(cx);
    VNDetectFaceLandmarksRequest*r=[VNDetectFaceLandmarksRequest new];VNImageRequestHandler*hd=[[VNImageRequestHandler alloc] initWithCGImage:im options:@{}];[hd performRequests:@[r] error:nil];
    for(VNFaceObservation*o in r.results){if(o.confidence<.35)continue;CGRect b=o.boundingBox;float bw=b.size.width*W,bh=b.size.height*H;if(bw<26)continue;auto mitte=[&](VNFaceLandmarkRegion2D*q,float&x,float&y){x=y=0;const CGPoint*p=[q pointsInImageOfSize:CGSizeMake(W,H)];for(NSUInteger i=0;i<q.pointCount;i++){x+=p[i].x;y+=H-p[i].y;}x/=q.pointCount;y/=q.pointCount;};
      float ax,ay,bx,by;VNFaceLandmarkRegion2D*l=o.landmarks.leftEye,*re=o.landmarks.rightEye;P p;if(l.pointCount&&re.pointCount){mitte(l,ax,ay);mitte(re,bx,by);if(ax>bx){std::swap(ax,bx);std::swap(ay,by);}float e=hypotf(bx-ax,by-ay);p={(ax+bx)/2,(ay+by)/2,std::max(2.1f*e,.62f*bw),e>.16f*bw?atan2f(by-ay,bx-ax):0};}else p={(float)(b.origin.x*W+bw/2),(float)(H-b.origin.y*H-bh*.62f),.8f*bw,0};
      Spur*best=nullptr;float bd=1e9;for(auto&t:S){auto&q=*t.p.rbegin();if(q.first==k||k-q.first>14)continue;float dd=hypotf(q.second.x-p.x,q.second.y-p.y);if(dd<bd&&dd<(.55f+.12f*(k-q.first))*p.b){bd=dd;best=&t;}}if(!best){S.push_back({});best=&S.back();}best->p[k]=p;}
    CGImageRelease(im);CGContextRelease(cx);CGColorSpaceRelease(cs);}
  return S;}
int main(int c,char**v){std::vector<std::string> L;for(int i=1;i<c;i++)L.push_back(v[i]);if(L.empty())for(auto&e:std::filesystem::directory_iterator("data/clips"))if(e.path().extension()==".raw")L.push_back(e.path().stem());std::sort(L.begin(),L.end());
  std::map<std::string,std::map<std::string,Spur>> hand;std::map<std::string,bool> aus;struct Oh{float x,y;int a,b;};std::map<std::string,std::vector<Oh>> ohne;{std::ifstream f("data/augen_hand.txt");std::string z;while(std::getline(f,z)){if(z.empty()||z[0]=='#')continue;std::istringstream q(z);std::string n,m;q>>n>>m;if(m=="aus"){aus[n]=true;continue;}if(m=="ohne"){Oh o{0,0,0,9999};q>>o.x>>o.y>>o.a>>o.b;ohne[n].push_back(o);continue;}P p;q>>p.x>>p.y>>p.b>>p.w;p.w*=M_PI/180;hand[n.substr(0,n.find('#'))][n].p[atoi(m.c_str())]=p;}}
  std::vector<std::string> A(L.size());std::atomic<int> nx{0};std::vector<std::thread> T;for(int t=0;t<5;t++)T.emplace_back([&]{for(int i;(i=nx++)<(int)L.size();){int N=0;auto S=suche(L[i],N);const int roh=S.size();if(aus[L[i]])S.clear();
      std::erase_if(S,[&](const Spur&s){return s.p.size()<3&&N>8;}); // Eintagsfliegen sind Fehltreffer
      std::vector<std::map<int,P>> E;auto fuelle=[&](const Spur&s,int vor,bool glatt){std::map<int,P> o;int a=s.p.begin()->first,e=s.p.rbegin()->first;for(int k=std::max(0,a-vor);k<=std::min(N-1,e+vor);k++){auto h=s.p.lower_bound(k);P q;if(h==s.p.end())q=s.p.rbegin()->second;else if(h->first==k||h==s.p.begin())q=h->second;else{auto g=std::prev(h);float u=(k-g->first)/(float)(h->first-g->first);const P&x=g->second,&y=h->second;q={x.x+(y.x-x.x)*u,x.y+(y.y-x.y)*u,x.b*y.b==0?0:x.b+(y.b-x.b)*u,x.w+(y.w-x.w)*u};}o[k]=q;}
        if(glatt){auto r=o;for(auto&[k,q]:o){P m{0,0,0,0};float w=0;for(int d=-3;d<=3;d++){auto h=r.find(k+d);if(h==r.end())continue;float g=expf(-d*d/4.5f),gb=g;m.x+=g*h->second.x;m.y+=g*h->second.y;m.b+=gb*h->second.b;m.w+=g*h->second.w;w+=g;}q={m.x/w,m.y/w,m.b/w,m.w/w};}}E.push_back(o);};
      for(auto&s:S)fuelle(s,10,true);for(auto&o:ohne[L[i]]){int w=-1;float bd=1e9;for(size_t j=0;j<E.size();j++){float x=0,y=0,m=0;for(auto&[k,q]:E[j])if(k>=o.a&&k<=o.b){x+=q.x;y+=q.y;m++;}if(m<1)continue;float d=hypotf(x/m-o.x,y/m-o.y);if(d<bd){bd=d;w=j;}}if(w>=0)std::erase_if(E[w],[&](const auto&q){return q.first>=o.a&&q.first<=o.b;});}for(auto&[k,s]:hand[L[i]])fuelle(s,0,false);
      FILE*f=fopen(("data/clips/"+L[i]+".aug").c_str(),"w");int z=0;for(size_t j=0;j<E.size();j++)for(auto&[k,q]:E[j])if(q.b>1){fprintf(f,"%zu %d %.1f %.1f %.1f %.4f\n",j,k,q.x,q.y,q.b,q.w);z++;}fclose(f);char b[200];snprintf(b,200,"%s: %d Bilder, %d Spuren gefunden, %zu benutzt, %d Streifen",L[i].c_str(),N,roh,E.size(),z);A[i]=b;}});
  for(auto&t:T)t.join();for(auto&a:A)puts(a.c_str());return 0;}
