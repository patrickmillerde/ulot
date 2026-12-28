// Entrauscht das Lichtergebnis (Open Image Denoise, liegt Blender bei). Danach kommt echtes Filmkorn statt Rechenrauschen drauf.
#include <dlfcn.h>
#include "common.h"
typedef void*Dev;typedef void*Buf;typedef void*Fil;
#define FN(r,n,...) static r(*n)(__VA_ARGS__)
FN(Dev,oidnNewDevice,int);FN(void,oidnCommitDevice,Dev);FN(Buf,oidnNewBuffer,Dev,size_t);FN(void*,oidnGetBufferData,Buf);FN(Fil,oidnNewFilter,Dev,const char*);FN(void,oidnSetFilterImage,Fil,const char*,Buf,int,size_t,size_t,size_t,size_t,size_t);FN(void,oidnSetFilterBool,Fil,const char*,bool);FN(void,oidnSetFilterInt,Fil,const char*,int);FN(void,oidnCommitFilter,Fil);FN(void,oidnExecuteFilter,Fil);FN(int,oidnGetDeviceError,Dev,const char**);
bool denoise(int W,int H,const f4*col,const f4*alb,const f4*nrm,std::vector<f4>&out){static Dev D=nullptr;static Buf bc,ba,bn,bo;static Fil F,Fa,Fn;static int w0=0,h0=0;static bool bad=false;size_t n=(size_t)W*H,B=n*16;if(bad)return false;
  auto err=[&](const char*w){const char*m=nullptr;if(oidnGetDeviceError(D,&m)){fprintf(stderr,"Entrauscher (%s): %s\n",w,m?m:"?");bad=true;return true;}return false;};
  if(!D){void*h=dlopen("/Applications/Blender.app/Contents/Resources/lib/libOpenImageDenoise.dylib",RTLD_NOW);if(!h){fprintf(stderr,"Kein Entrauscher: %s\n",dlerror());bad=true;return false;}
#define LD(n) n=(decltype(n))dlsym(h,#n)
    LD(oidnNewDevice);LD(oidnCommitDevice);LD(oidnNewBuffer);LD(oidnGetBufferData);LD(oidnNewFilter);LD(oidnSetFilterImage);LD(oidnSetFilterBool);LD(oidnSetFilterInt);LD(oidnCommitFilter);LD(oidnExecuteFilter);LD(oidnGetDeviceError);
    D=oidnNewDevice(5);oidnCommitDevice(D);if(err("Metal")){bad=false;D=oidnNewDevice(0);oidnCommitDevice(D);if(err("CPU"))return false;}}
  if(w0!=W||h0!=H){w0=W;h0=H;bc=oidnNewBuffer(D,B);ba=oidnNewBuffer(D,B);bn=oidnNewBuffer(D,B);bo=oidnNewBuffer(D,B);auto img=[&](Fil f,const char*k,Buf b){oidnSetFilterImage(f,k,b,3,W,H,0,16,(size_t)W*16);};
    Fa=oidnNewFilter(D,"RT");img(Fa,"albedo",ba);img(Fa,"output",ba);oidnCommitFilter(Fa);Fn=oidnNewFilter(D,"RT");img(Fn,"normal",bn);img(Fn,"output",bn);oidnCommitFilter(Fn);
    F=oidnNewFilter(D,"RT");img(F,"color",bc);img(F,"albedo",ba);img(F,"normal",bn);img(F,"output",bo);oidnSetFilterBool(F,"hdr",true);oidnSetFilterBool(F,"cleanAux",true);oidnSetFilterInt(F,"quality",6);oidnCommitFilter(F);if(err("Aufbau"))return false;}
  f4*c=(f4*)oidnGetBufferData(bc),*a=(f4*)oidnGetBufferData(ba),*m=(f4*)oidnGetBufferData(bn);
  pfor(H,[&](size_t y){for(int x=0;x<W;x++){size_t i=y*W+x;c[i]=col[i]/std::max(col[i].w,1.f);a[i]=alb[i]/std::max(alb[i].w,1.f);m[i]=nrm[i]/std::max(nrm[i].w,1.f);}});
  oidnExecuteFilter(Fa);oidnExecuteFilter(Fn);oidnExecuteFilter(F);if(err("Lauf"))return false;out.resize(n);const f4*o=(const f4*)oidnGetBufferData(bo);pfor(H,[&](size_t y){memcpy(&out[y*W],o+y*W,W*16);});return true;}
