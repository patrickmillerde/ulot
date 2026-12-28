#include <metal_stdlib>
#include <metal_raytracing>
using namespace metal;using namespace raytracing;
struct Lampe{float4 ort,nach,e;};
struct Satz{float4x4 cam0,cam1;float4 linse,neb,wind;uint4 z;}; // neb: Dichte, g, Grund, frei; z: Breite, Höhe, Lampen, Proben
struct Rng{uint s;float u(){s^=s<<13;s^=s>>17;s^=s<<5;return float(s>>8)*(1.0/16777216.0);}};
static uint hu(uint x){x^=x>>16;x*=0x7feb352dU;x^=x>>15;x*=0x846ca68bU;x^=x>>16;return x;}
static float h3(int3 p){uint h=uint(p.x)*374761393u+uint(p.y)*668265263u+uint(p.z)*2246822519u;h=(h^(h>>13))*1274126177u;h^=h>>16;return float(h&0xffffff)/16777216.0;}
static float vn(float3 p){float3 i=floor(p),f=p-i;f=f*f*(3-2*f);int3 q=int3(i);return mix(mix(mix(h3(q),h3(q+int3(1,0,0)),f.x),mix(h3(q+int3(0,1,0)),h3(q+int3(1,1,0)),f.x),f.y),mix(mix(h3(q+int3(0,0,1)),h3(q+int3(1,0,1)),f.x),mix(h3(q+int3(0,1,1)),h3(q+int3(1,1,1)),f.x),f.y),f.z);}
// Schwaden: große weiche Wolken, darin feinere, über der Menge dichter
static float schwade(float3 p,float3 w){float3 q=p*float3(.55,.55,.8)-w*.55;q+=.5*(vn(p*.9-w)-.5);float a=vn(q),b=vn(q*2.6+7.1-w*.4),c=vn(q*6.1+3.3-w*.8);float d=.50*a+.32*b+.18*c;return mix(.25,1.9,smoothstep(.22,.78,d))*mix(1.15,.55,smoothstep(1.2,4.6,p.z));}
// Vor der Kamera ist die Luft klarer, zur Bühne hin steht der Nebel. Weg durch den Dunst in Stützstellen
static float dicht(float3 p){return mix(.16,1.35,smoothstep(-1.2,5.,p.y));}
static float weg(float3 o,float3 d,float t){float s=0;for(int k=0;k<5;k++)s+=dicht(o+d*(t*(k+.5)/5));return s*t/5;}
static float hg(float c,float g){float d=1+g*g-2*g*c;return (1-g*g)/(12.566*d*sqrt(d));}
kernel void dunst(uint2 id[[thread_position_in_grid]],constant Satz&S[[buffer(0)]],constant Lampe*L[[buffer(1)]],primitive_acceleration_structure as[[buffer(2)]],const device packed_float3*V[[buffer(3)]],const device uint*I[[buffer(4)]],device float4*aus[[buffer(5)]],device float4*nor[[buffer(6)]]){
  Rng r{hu(id.y*S.z.x+id.x+hu(S.z.y*0u+uint(S.wind.w)*7919u))|1u};intersector<triangle_data> is;is.assume_geometry_type(geometry_type::triangle);float s=S.neb.x,g=S.neb.y;float4 o4=0;float3 nn=0;int N=int(S.z.w);
  for(int k=0;k<N;k++){float2 q=((float2(r.u()+r.u()-.5,r.u()+r.u()-.5)+float2(id))/float2(S.z.xy)*2-1)*float2(S.linse.y,-1)*S.linse.x;float4x4 C=S.cam0+(S.cam1-S.cam0)*r.u();float3 o=C[3].xyz,d=normalize(C[0].xyz*q.x+C[1].xyz*q.y-C[2].xyz);float3 fp=o+d*(S.linse.z/dot(d,-normalize(C[2].xyz)));float a=6.28318*r.u(),rr=S.linse.w*sqrt(r.u());o+=(C[0].xyz*cos(a)+C[1].xyz*sin(a))*rr;d=normalize(fp-o);
    is.accept_any_intersection(false);auto h=is.intersect(ray(o,d,1e-3,40),as);float th=40;if(h.type!=intersection_type::none){th=h.distance;uint3 t=uint3(I[h.primitive_id*3],I[h.primitive_id*3+1],I[h.primitive_id*3+2]);float3 p0=V[t.x];float3 n=normalize(cross(float3(V[t.y])-p0,float3(V[t.z])-p0));nn+=dot(n,d)>0?-n:n;}
    float T=exp(-s*weg(o,d,th)),su=S.neb.z*(1-T),la=0;is.accept_any_intersection(true);
    for(uint l=0;l<S.z.z;l++){constant Lampe&K=L[l];float3 c=K.ort.xyz,z=K.nach.xyz;float ca=K.nach.w,ci=K.e.y;
      // sichtbare Scheibe
      {float dn=dot(d,z);if(dn<-.05&&K.e.z>0){float t=dot(c-o,z)/dn;if(t>.01&&t<th){float3 e=o+d*t-c;float rq=dot(e,e)/(K.ort.w*K.ort.w);if(rq<1)la+=K.e.z*smoothstep(ca,mix(ca,ci,.8),-dn)*(1.25-.6*rq)*exp(-s*weg(o,d,t));}}}
      if(K.e.x<=0)continue;float A=0,B=th;
      if(ca>.5){ // Kegel: nur der Abschnitt des Strahls im Kegel zählt
        float3 w=o-c;float dz=dot(d,z),wz=dot(w,z),c2=ca*ca;float qa=dz*dz-c2,qb=2*(wz*dz-c2*dot(w,d)),qc=wz*wz-c2*dot(w,w);float D=qb*qb-4*qa*qc;if(abs(qa)<1e-6)continue;if(D<0){if(qa<0)continue;continue;}float sq=sqrt(D),t0=(-qb-sq)/(2*qa),t1=(-qb+sq)/(2*qa);if(t0>t1){float x=t0;t0=t1;t1=x;}
        if(qa<0){A=max(0.,t0);B=min(th,t1);if(wz+dz*(t0+t1)*.5<=0)continue;}else{if(dz>0)A=max(0.,t1);else B=min(th,t0);if(wz+dz*(A+min(B,A+1))*.5<=0&&dz<=0&&wz<=0)continue;}if(B<=A+1e-4)continue;}
      // Abstand entlang des Strahls nach dem Winkel zur Lampe wählen: hebt das Abstandsquadrat auf
      float dl=dot(c-o,d);float D=max(length(o+d*dl-c),.02);float ta=atan2(A-dl,D),tb=atan2(B-dl,D);float t=clamp(dl+D*tan(mix(ta,tb,r.u())),A,B);float3 p=o+d*t;
      float an=6.28318*r.u(),ra=K.ort.w*sqrt(r.u());float3 u=normalize(cross(z,abs(z.z)>.9?float3(1,0,0):float3(0,0,1))),v=cross(z,u);float3 lp=c+(u*cos(an)+v*sin(an))*ra+z*.03;float3 e=p-lp;float R=length(e);e/=R;float wk=smoothstep(ca,ci,dot(e,z));if(wk<=0)continue;
      if(is.intersect(ray(p,-e,1e-3,R-.02),as).type!=intersection_type::none)continue;
      su+=min(s*dicht(p)*schwade(p,S.wind.xyz)*hg(dot(e,-d),g)*K.e.x*wk*exp(-s*(weg(o,d,t)+weg(p,-e,R)))*(tb-ta)/D,12.);}
    o4+=float4(su,T,la,1);}
  aus[id.y*S.z.x+id.x]=o4;nor[id.y*S.z.x+id.x]=float4(nn,float(N));}
