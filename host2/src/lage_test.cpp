#include "stoff.h"
#include "lage.h"
static bool bett(Bed&B,const char*){B.H.assign(HX*HY,0);if(FILE*f=fopen("data/bett.bin","rb")){bool ok=get(f,B.sheet)&&get(f,B.pillow)&&get(f,B.blanket);fclose(f);return ok;}return false;}
static Cam kam(int,float x,double,bool){Cam c;c.p=V(2.3f,1.5f,.45f);c.t=V(.2f,1.45f,.05f);c.fov=32;c.roll=0;c.ap=.004f;c.focus=2.1f;(void)x;return c;}
static void licht(const Licht&L,int,float,double,const Audio&){L(V(-6.2f,3.6f,2.8f),V(0,1.35f,.1f),.03f,.03f,V(1,.85f,.65f)*86000.f);L(V(-2.04f,2.23f,1.05f),V(0,2.23f,1.05f),.49f,.43f,V(1,1,1)*4.f);L(V(-2.04f,2.03f,0),V(0,2.03f,0),.69f,.30f,V(1,1,1)*2.f);}
static void dinge(Mesh&m,int,float x,double,const Motion&,Phone&ph){m4 T=matrix_identity_float4x4;T.columns[3]=simd_make_float4(1.0f,1.5f,.3f+.1f*x,1);handy(m,T,true);ph.c=V(1.0f,1.5f,.31f+.1f*x);ph.u=V(.034f,0,0);ph.v=V(0,.072f,0);}
static const Lage L{"test",420,bett,kam,licht,nullptr,nullptr,dinge,nullptr,nullptr,true,true,false};
MELDE(L)
