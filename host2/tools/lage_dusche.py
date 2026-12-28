# Einstellungen 57 bis 59 „dusche“: Morgen danach. Er steht unter dem Wasser, Kopf hängt, rechte Hand flach an den Fliesen, linker Arm hängt.
# Aufruf: /Applications/Blender.app/Contents/MacOS/Blender -b --python tools/lage_dusche.py      schreibt data/dusche/{koerper,bewegung,lider}.bin
# Skelett aus tools/tanz.py. Raum = Blenderraum: Boden z=0, Gesicht nach -y (Fliesenwand bei y=WAND), linker Arm +x.
import sys,os,math
import numpy as np
sys.path.insert(0,os.path.abspath('tools'))
import tanz
from tanz import V,n as _n,dreh,sst,ns
WAND=-.60
def atem(t):                      # schwer: rasch ein, lange aus, jeder Zug anders
    P=[-1.2,1.35,4.05,7.0];A=[1.0,1.25,.95]
    for a,e,k in zip(P,P[1:],A):
        if a<=t<e:u=(t-a)/(e-a);return k*(sst(0,.38,u)-sst(.44,.97,u))
    return 0
def er(s,t):
    s.ruhe();a=atem(t);z=sst(1.45,2.35,t);w=ns(t/7,1)
    s.schieb((-.022+.004*w,.035,-.012))
    s.rumpf(27+2.6*z-2.0*a,-5+.8*w,-6,(7,3.0,5),(.08,.14,.22,.30,.26))
    s.kopf(56+9.5*z-1.2*a,-7-1.5*z,9+2.5*z)
    C=s.R[s.i['spine01']].copy();i=s.i
    # Schultern: rechts hochgeschoben vom Stützen, links hängt; beide gehen mit dem Atem
    s.rot('clavicle.L',dreh(C@V(0,1,0),-(-3+4.2*a-1.5*z))@dreh(C@V(0,0,1),-7));s.rot('clavicle.R',dreh(C@V(0,1,0),(7+3.0*a+1.5*z)))
    j=i['wrist.R'];H=lambda k:s.h0[i[k+'.R']];d=_n(H('finger3-1')-H('wrist'));q=H('finger2-1')-H('finger5-1');q=_n(q-d*(q@d));m=np.cross(d,q);c=_n(s.t0[i['finger3-3.R']]-H('finger3-3'))
    if m@c<0:m=-m
    F0=np.stack([d,q,m],1);m1=_n(V(.0,-1,-.10));d1=_n(V(.20,0,1));d1=_n(d1-m1*(d1@m1));q1=np.cross(m1,d1)*np.sign(np.dot(np.cross(d,q),m))
    W=np.stack([d1,q1,m1],1)@F0.T
    if np.linalg.det(W)<0:q1=-q1;W=np.stack([d1,q1,m1],1)@F0.T
    s.arm('.R',V(-.255,WAND+.034,1.40),V(-.8,.25,-.75));s.setze('wrist.R',W);s.hand('.R',((3,5,6),(2,5,6),(3,6,7),(5,8,8)),-1.0,((.70,.66,.10),(.84,.52,.04),(.90,.42,.02)))
    S=s.h[i['upperarm01.L']];s.arm('.L',S+V(.085,-.085+.004*w,-.525),V(.55,.8,-.1),roll=-12);s.hand('.L',tanz.HAND[4][0],1,tanz.HAND[4][2])
    for S_,sg in(('.L',1),('.R',-1)):f=s.h0[i['foot'+S_]]+V(sg*.015,-.05 if sg>0 else .03,0);s.bein(S_,f,V(sg*.2,-1,0),dreh((0,0,1),sg*11))
    return s
_er,_V=er,V;exec(open('tools/lage.py').read());er=_er;V=_V
from mathutils import Vector,Matrix
B_=r.data.bones;namen=[x.name for x in B_];SK=tanz.Skelett(namen,[namen.index(x.parent.name) if x.parent else -1 for x in B_],[list(x.head_local) for x in B_],[list(x.tail_local) for x in B_])
LB=[np.array(x.matrix_local) for x in B_];LI=[np.linalg.inv(m) for m in LB]
def haltung(t):
    er(SK,t);G=[]
    for k,nm in enumerate(namen):
        m=np.eye(4);m[:3,:3]=SK.R[k]@LB[k][:3,:3];m[:3,3]=SK.h[k];G.append(m);q=SK.vat[k];rel_=LB[k] if q<0 else LI[q]@LB[k];ber=G[k] if q<0 else np.linalg.inv(G[q])@G[k];P[nm].matrix_basis=Matrix((np.linalg.inv(rel_)@ber).tolist())
    upd();return Matrix.Identity(4)
schreibe('data/dusche',haltung,0,5.2,.2,0,lambda ruhe,g:ruhe[:,2]>9)
