# Einstellungen 53 und 54 „euphorie“ (Charly): er steht barfuß in Jeans auf der Matratze und reißt es hoch. Fühlt sich unbesiegbar.
# Aufruf: /Applications/Blender.app/Contents/MacOS/Blender -b --python tools/lage_euphorie.py      schreibt data/euphorie/{koerper,bewegung,lider,er}.bin
#         python3 tools/lage_euphorie.py bild.png [Zeiten]      schnelle Vorschau der Bewegung ohne Blender
# Bewegung als numpy-Skelett aus tools/tanz.py (Blenderraum: z hoch, Gesicht nach -y, linker Arm +x). Alles hängt an b = x_/Schlag.
# Becken: Flugbahnen und Hocken aus Stützstellen. Rumpf, Kopf und Arme laufen dem Ziel über gedämpfte Federn nach, dadurch Nachschwingen und Gewicht.
import sys,os,math
import numpy as np
sys.path.insert(0,os.path.abspath('tools'))
import tanz
from tanz import V,n as _n,dreh,sst,ns
BEAT=tanz.BEAT;G_=9.81
# ---- Becken: (Schlag, Höhe gegen Ruhestand in m, Geschwindigkeit in m/s). Absprung auf jedem vierten Schlag
FLUG={-8:.86,-4:.80,0:.92,4:.80,8:.98,12:.84,16:.94}          # Dauer in der Luft, in Schlägen
AB,LA=.080,.026
def _keys():
    K=[]
    for j,T in FLUG.items():
        t=T*BEAT;v=(LA-AB+.5*G_*t*t)/t;h=1+.10*math.sin(j*1.7)
        K+=[(j-.50,-.175*h,0),(j,AB,v),(j+T,LA,v-G_*t),(j+T+.40,-.165*h,0),(j+T+.88,-.055,0)]
        K+=[(j+2.12,-.125-.018*math.sin(j),0),(j+2.60,-.046,0),(j+3.06,-.100-.015*math.cos(j),0)]
    return sorted(K)
KEYS=_keys()
def becken(b):
    i=0
    while i+2<len(KEYS) and KEYS[i+1][0]<=b:i+=1
    (a,z0,v0),(c,z1,v1)=KEYS[i],KEYS[i+1];D=(c-a)*BEAT;u=min(1,max(0,(b-a)/(c-a)))
    if a in FLUG:t=u*D;return z0+v0*t-.5*G_*t*t
    return z0*(1+2*u)*(1-u)**2+v0*D*u*(1-u)**2+z1*u*u*(3-2*u)+v1*D*u*u*(u-1)
def luft(b):                                                   # (in der Luft?, Anteil, Absprungschlag)
    for j,T in FLUG.items():
        if j<b<j+T:return True,(b-j)/T,j
    return False,0,0
# ---- Ziele. hock: 0..1 Ausholen vor dem Absprung, wurf: 0..1 nach oben geworfen, puls: Druck auf jeden Schlag
def rel(b):j=4*math.floor((b+.95)/4);return b-j,j                # Schlag gegen den nächsten Absprung (-.95 .. 3.05)
def hock(b):q,j=rel(b);return sst(-.98,-.50,q)*(1-sst(-.40,-.06,q))
def wurf(b):q,j=rel(b);return sst(-.34,-.02,q)*(1-sst(1.0,2.4,q))
def puls(b):q=(b+.12)%1;return sst(0,.16,q)*math.exp(-max(0,q-.16)*3.2)
# Armhaltungen im Rahmen der Brust, in Armlängen ab der Schulter: (außen, vorn negativ, oben), dazu Ellbogenrichtung
HOCH=((.30,-.10,.92),(1,.05,-.35));VAU=((.62,.04,.74),(.9,.1,-.6));WEIT=((.90,.16,.26),(.15,.45,-1));AUS=((.50,-.40,-.08),(.9,.45,-.45));BOX=((.40,-.36,.42),(1,.05,-.55));SCHLAG=((.16,-.20,.94),(1,-.1,-.2))
# (Schlag ab dem Absprung, links, rechts) je Takt: nie zweimal gleich
TAKT={0:[(-1.0,AUS,AUS),(-.55,HOCH,VAU),(1.15,VAU,VAU),(2.05,BOX,VAU),(2.55,VAU,BOX)],1:[(-1.0,AUS,AUS),(-.55,VAU,SCHLAG),(1.05,WEIT,BOX),(1.45,WEIT,SCHLAG),(2.05,WEIT,BOX),(2.42,VAU,SCHLAG)],
      2:[(-1.0,AUS,AUS),(-.55,VAU,VAU),(1.10,WEIT,WEIT),(2.40,VAU,WEIT)],3:[(-1.0,AUS,AUS),(-.55,SCHLAG,HOCH),(1.05,BOX,VAU),(1.45,SCHLAG,WEIT),(2.05,BOX,WEIT),(2.45,HOCH,VAU)]}
def armziel(b,s):
    q,j=rel(b);L=TAKT[(j//4)%4];a=L[-1] if False else L[0]
    for e in L:
        if e[0]<=q:a=e
    if q<L[0][0]:a=TAKT[(j//4-1)%4][-1]
    p,o=a[1+s];p=np.array(p);d=puls(b-.03*s)
    return np.concatenate([p+V(.02*ns(b/3,40+s),.05*ns(b/2.6,42+s),.05*d-.05*(1-d)+.04*ns(b/2.2,44+s)),np.array(o,float)])
def ziele(b):
    h,w,p=hock(b),wurf(b),puls(b);q,j=rel(b);k=(j//4)
    vor=-5+30*h-6*w+7*p*(1-w)+2.5*ns(b/3,1);seit=6*math.sin(math.pi*b/2+.7*math.sin(b*.6))*(1-.5*h)+3*ns(b/2.7,2)
    dr=(17*math.sin(math.pi*b/2.0+.9+.5*math.sin(b*.37))+6*ns(b/2.3,3))*(1-.6*h)
    kv=-24+27*h-9*w+9*p*(1-w)+5*ns(b/2.4,4);ks=9*math.sin(math.pi*b/2+2.2)+5*ns(b/2.1,5);kd=-.45*dr+9*ns(b/2.6,6)
    bx=.026*math.sin(math.pi*b/2+.4)*(1-h)+.010*ns(b/3,7);by=-.016-.010*w+.070*h+.010*ns(b/3.3,8);yaw=7*math.sin(math.pi*b/2+.2)+4*ns(b/4,9);bs=3.5*math.sin(math.pi*b/2+.4)
    return np.concatenate([[vor,seit,dr,kv,ks,kd,bx,by,yaw,bs],armziel(b,0),armziel(b,1)])
# Eigenfrequenz (Hz) und Dämpfung je Kanal; stoss: wie stark die Beckenbeschleunigung mitreißt (Grad bzw. Armlängen je g)
FQ=np.array([3.4,2.6,2.7,3.0,2.4,2.6,2.2,3.0,2.2,2.6]+[3.0,2.9,3.1,2.4,2.4,2.4]+[2.85,2.75,2.95,2.3,2.3,2.3]);DZ=np.array([.62,.6,.55,.50,.55,.55,.8,.8,.7,.7]+[.66,.66,.60,.9,.9,.9]*2)
ST=np.array([2.6,0,0,4.2,0,0,0,0,0,0]+[0,0,-.030,0,0,0]*2)
BA,BE,DT=-7.0,18.2,1/480
_T=None
def folge():
    global _T
    if _T is not None:return _T
    N=int((BE-BA)*BEAT/DT)+2;y=ziele(BA);v=np.zeros_like(y);w=2*math.pi*FQ;O=np.empty((N,len(y)));E=1/480/BEAT;sink=np.empty(N);sk,sv=.045,0.
    for i in range(N):
        b=BA+i*DT/BEAT;O[i]=y;a=(becken(b+3*E)-2*becken(b)+becken(b-3*E))/(3*DT)**2/G_;a=max(-1.,min(3.,a))
        v+=((ziele(b)-y)*w*w-2*DZ*w*v+ST*w*w*a)*DT;y=y+v*DT
        l=0 if luft(b)[0] else 1+a;z=.044*max(0,l)**.75;sv+=((z-sk)*(2*math.pi*7)**2-2*.8*(2*math.pi*7)*sv)*DT;sk+=sv*DT;sink[i]=sk
    _T=(O,sink);return _T
def tab(b):
    O,S=folge();u=(b-BA)*BEAT/DT;i=max(0,min(len(O)-2,int(u)));u-=i;return O[i]*(1-u)+O[i+1]*u,S[i]*(1-u)+S[i+1]*u
# Standplätze: bei jedem Sprung landet er ein paar Zentimeter woanders. Zwischen den Sprüngen steht der Ballen fest
def stand_(j,sg):r=np.random.RandomState(1000+j*3+(5 if sg>0 else 0));return V(sg*(.050+.030*r.rand())+.035*(r.rand()-.5),.07*(r.rand()-.5)+(.045 if (j//4)%2==(sg>0) else -.035),0),sg*(9+12*r.rand())
def flach(b):                                                   # Ferse: Grad, um die sie über dem Ballen steht
    q,j=rel(b);T=FLUG.get(j,.9)
    if q<=0:return 46*sst(-.24,0,q)
    if q<T:u=q/T;return 46+(20-46)*u*u*(3-2*u)
    return 20*(1-sst(T,T+.17,q))
def er(s,b):
    s.ruhe();y,sink=tab(b);vor,seit,dr,kv,ks,kd,bx,by,yaw,bs=y[:10];s.schieb((bx,by,becken(b)))
    s.rumpf(vor*1.0,seit,dr,(vor*.20-1,bs,yaw),(.16,.18,.22,.24,.20));atem=1.4*math.sin(b*BEAT*2*math.pi*.75);s.kopf(kv,ks,kd)
    C=s.R[s.i['spine01']].copy();i=s.i
    for S,sg,o in(('.L',1,10),('.R',-1,16)):
        s.rot('clavicle'+S,dreh(C@V(0,1,0),-sg*(3+atem)));q=y[o:o+6];L=np.linalg.norm(s.h0[i['lowerarm01'+S]]-s.h0[i['upperarm01'+S]])+np.linalg.norm(s.h0[i['wrist'+S]]-s.h0[i['lowerarm01'+S]])
        z=q[:3].copy();l=np.linalg.norm(z);z*=min(1,.965/l);o_=i['upperarm01'+S];H0,h_,R_=s.h[o_].copy(),s.h.copy(),s.R.copy();ziel=H0+C@(z*V(sg,1,1)*L);pol=C@(_n(q[3:6])*V(sg,1,1))
        s.arm(S,ziel,pol,roll=-sg*14,hand='gerade');d=s.h[o_]-H0;s.h[:]=h_;s.R[:]=R_;s.arm(S,ziel+d*.9,pol,roll=-sg*14,hand='gerade') # das Schulterblatt hebt mit: der Arm streckt sich trotzdem
        offen=(.55 if S=='.L' else .25)*sst(8.9,9.6,b)*(1-sst(10.8,11.5,b))+.12+.08*ns(b/2,60+sg);A=tanz.HAND[1];O_=tanz.HAND[4]
        s.hand(S,[tuple(p*(1-offen)+r*offen for p,r in zip(f,g)) for f,g in zip(A[0],O_[0])],1.5*offen,[tuple(p*(1-offen)+r*offen for p,r in zip(f,g)) for f,g in zip(A[2],O_[2])])
    q,j=rel(b);T=FLUG.get(j,.9);fl,u,_=luft(b)
    for S,sg in(('.L',1),('.R',-1)):
        p0,g0=stand_(j-4,sg);p1,g1=stand_(j,sg);w=0 if q<=0 else 1 if q>=T else sst(0,1,q/T);p=p0*(1-w)+p1*w;g=g0*(1-w)+g1*w
        F=dreh((0,0,1),g);pi=flach(b)*(1 if sg>0 else .93);hoch=-sink
        if fl:
            t=u*T*BEAT;v=(LA-AB+.5*G_*(T*BEAT)**2)/(T*BEAT);hoch=v*t-.5*G_*t*t+(LA-AB)*0+.022*math.sin(math.pi*u)*(1.5 if sg>0 else .6);hoch+=-sink*(1-sst(0,.22,u))-.0*u
        fo=i['foot'+S];ba=s.h0[i['toe2-1'+S]].copy();ba[2]=.012;R=F@dreh((1,0,0),pi);kn=s.h0[fo]+p-ba*0;ball=V(*(ba+p));ball[2]=.012+hoch
        s.bein(S,ball+R@(s.h0[fo]-ba),dreh((0,0,1),yaw*.5)@V(sg*.34,-1,0),R)
        for k in range(1,6):
            nm='toe%d-1%s'%(k,S)
            if nm in i:s.setze(nm,F@dreh((1,0,0),(pi*.35 if fl else 0)+(0 if fl else 2)))
    return s
ORT=V(-.06,.86,0)                                               # wo er auf dem Bett steht
def _vorschau(ziel,zeiten):
    import struct
    d=open('data/rave/leute.bin','rb').read();nl,nv,nt,nk=struct.unpack('<4I',d[:16]);o=16;TR=np.frombuffer(d,np.uint32,nt*3,o).reshape(-1,3);o+=nt*12;W=np.frombuffer(d,np.float32,nv*4,o).reshape(-1,4);o+=nv*16;J=np.frombuffer(d,np.int32,nv*4,o).reshape(-1,4)
    e=open('data/rave/er.bin','rb').read();p0=np.frombuffer(e,np.float32,nv*3,16).reshape(-1,3).astype(float);k=np.frombuffer(e,np.float32,nk*6,16+nv*12).reshape(nk,6);L=tanz.lies()[0];s=tanz.Skelett(L.namen,L.vat,k[:,:3],k[:,3:])
    B,H,M=170,260,98.;Z=[]
    ba=np.array([[1,0,0],[0,1,0],[0,0,1],[1,1,1],[1,1,0],[1,0,1],[0,1,1],[4,1,1],[1,4,1],[1,1,4]],float);ba/=ba.sum(1)[:,None]
    for ax in(0,1):
        im=np.full((H,B*len(zeiten)),18.)
        for n_,x in enumerate(zeiten):
            er(s,x/BEAT);q=np.zeros_like(p0)
            for e_ in range(4):j=J[:,e_];q+=W[:,e_:e_+1]*(np.einsum('nij,nj->ni',s.R[j],p0-s.h0[j])+s.h[j])
            T3=q[TR];nn=np.cross(T3[:,1]-T3[:,0],T3[:,2]-T3[:,0]);nn/=np.linalg.norm(nn,axis=1)[:,None]+1e-12;bl=V(0,-1,0) if ax==0 else V(1,0,0);li=np.clip(nn@_n(V(-.6,-.5,.6) if ax==0 else V(.5,-.6,.6)),0,1)*200+45;P_=np.einsum('ke,nec->nkc',ba,T3).reshape(-1,3);li=np.repeat(li,len(ba));f=np.repeat(nn@bl>0,len(ba));P_=P_[f];li=li[f];o_=np.argsort(P_@bl);P_=P_[o_];li=li[o_]
            u=(n_*B+B/2+P_[:,0 if ax==0 else 1]*M).astype(int);v=(H-26-P_[:,2]*M).astype(int);im[H-26,n_*B:n_*B+B]=110
            ok=(v>=0)&(v<H-1)&(u>=0)&(u<im.shape[1]-1);u,v,li=u[ok],v[ok],li[ok]
            im[v,u]=li;im[:,n_*B]=70
        Z.append(im)
    A=np.vstack(Z).astype(np.uint8);open(ziel,'wb').write(b'P5 %d %d 255\n'%(A.shape[1],A.shape[0])+A.tobytes())
if __name__=='__main__' and not any('blender' in a.lower() for a in sys.argv[:1]) and '--python' not in sys.argv:
    _vorschau(sys.argv[1],[float(q) for q in sys.argv[2:]] or [i*.12 for i in range(14)]);sys.exit()
# ---------------------------------------------------------------- in Blender: Haut je Bild, dazu das Skelett für die Hose (Format wie data/rave/er.bin)
_q=open('tools/lage.py').read()                                 # Bilder gleich gepackt ablegen, sonst brauchen 152 Stellungen über 3 GB
for a_,b_ in(("D.append(((p_-g),n_))","D.append(np.concatenate([np.round((p_-g)/(2.4/32000)),np.round(n_*32000)],1).astype(np.int16));print('Bild',round(t,2),flush=True)"),
           ("sk=max(1e-4,max(float(np.abs(x[0]).max()) for x in D))/32000","sk=2.4/32000"),
           ("for dp,nn in D:f.write(np.concatenate([np.round(dp/sk),np.round(nn*32000)],1).astype(np.int16).tobytes())","for d_ in D:f.write(d_.tobytes())")):
    assert a_ in _q,a_;_q=_q.replace(a_,b_)
_er,_V=er,V;exec(_q);er=_er;V=_V                                # koerper.py belegt V neu
from mathutils import Vector,Matrix
B_=r.data.bones;namen=[x.name for x in B_];SK=tanz.Skelett(namen,[namen.index(x.parent.name) if x.parent else -1 for x in B_],[list(x.head_local) for x in B_],[list(x.tail_local) for x in B_])
LB=[np.array(x.matrix_local) for x in B_];LI=[np.linalg.inv(m) for m in LB];RAUM=Matrix.Translation(Vector(ORT.tolist()))
def haltung(t):
    er(SK,t/BEAT);G=[]
    for k,nm in enumerate(namen):
        m=np.eye(4);m[:3,:3]=SK.R[k]@LB[k][:3,:3];m[:3,3]=SK.h[k];G.append(m);q=SK.vat[k];rel_=LB[k] if q<0 else LI[q]@LB[k];ber=G[k] if q<0 else np.linalg.inv(G[q])@G[k];P[nm].matrix_basis=Matrix((np.linalg.inv(rel_)@ber).tolist())
    upd();return RAUM
os.makedirs('data/euphorie',exist_ok=True)
kb=b.data.shape_keys.key_blocks;a=np.empty(len(b.data.vertices)*3,np.float32);kb[0].data.foreach_get('co',a);g0=a.copy();m0=a.copy()
for k in kb[1:]:
    if k.value:c=np.empty_like(a);k.data.foreach_get('co',c);m0+=(c-g0)*k.value
NV0=struct.unpack('<4I',open('data/rave/leute.bin','rb').read(16))[1];FB=.04/BEAT;B0=-1.2;N0=int(round((6.16/BEAT-B0)/FB))+1
with open('data/euphorie/er.bin','wb') as f:                    # Zeiten hier in s; 0,30 höher, damit der Boden der Stoffrechnung nicht stört
    f.write(struct.pack('<2I2f',NV0,N0,B0*BEAT,FB*BEAT));f.write(m0.reshape(-1,3)[:NV0].tobytes());f.write(np.array([[*x.head_local,*x.tail_local] for x in B_],np.float32).tobytes())
    for k in range(N0):er(SK,B0+k*FB);f.write(tanz.quat(SK.R).tobytes());f.write((SK.h+V(0,0,.30)).astype(np.float32).tobytes())
haltung(1.);print('ABWEICHUNG Skelett',round(max(float((P[nm].head-Vector(SK.h[k].tolist())).length) for k,nm in enumerate(namen))*1000,3),'mm')
if not os.environ.get('NUR_HOSE'):schreibe('data/euphorie',haltung,0,6.04,.04,2.0,lambda ruhe,g:ruhe[:,2]>1.40)
