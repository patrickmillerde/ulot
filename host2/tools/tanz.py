# Bewegung für den Rave: ein kleines Skelett in numpy, damit Menge und Hauptfigur dieselbe Sprache sprechen.
#   python tools/tanz.py            liest data/rave/leute.bin, schreibt data/rave/tanz.bin (Knochen je Person und Achtelschlag) und haende.bin
# tools/lage_rave.py lädt diese Datei ebenfalls und benutzt Skelett und er(b) für die Hauptfigur.
# Alles im Blenderraum des Menschen: z hoch, Gesicht nach -y, linker Arm bei +x. b = Zeit in Schlägen ab Beginn der Einstellung.
import numpy as np,struct,math,sys
BEAT=60/172.59
def V(*a):return np.array(a,float)
def n(v):v=np.asarray(v,float);return v/(np.linalg.norm(v)+1e-12)
def dreh(a,g): # Achse, Grad
    a=n(a);t=math.radians(g);K=np.array([[0,-a[2],a[1]],[a[2],0,-a[0]],[-a[1],a[0],0]]);return np.eye(3)+math.sin(t)*K+(1-math.cos(t))*K@K
def bogen(a,b): # kleinste Drehung a -> b
    a=n(a);b=n(b);c=np.cross(a,b);d=float(a@b)
    if d<-.9999:return dreh(np.cross(a,V(.31,.8,.5)),180)
    K=np.array([[0,-c[2],c[1]],[c[2],0,-c[0]],[-c[1],c[0],0]]);return np.eye(3)+K+K@K/(1+d)
def teil(R,w): # Bruchteil einer Drehung
    c=max(-1,min(1,(np.trace(R)-1)/2));g=math.degrees(math.acos(c))
    if g<1e-3:return np.eye(3)
    return dreh(V(R[2,1]-R[1,2],R[0,2]-R[2,0],R[1,0]-R[0,1])+1e-9,g*w)
def rahmen(u,m):u=n(u);m=n(m-u*(u@m));return np.stack([u,m,np.cross(u,m)],1)
def sst(a,b,x):t=min(1,max(0,(x-a)/(b-a)));return t*t*(3-2*t)
class Skelett:
    def __init__(s,namen,vat,kopf,ende):
        s.namen=list(namen);s.i={k:j for j,k in enumerate(s.namen)};s.vat=np.array(vat);s.h0=np.array(kopf,float);s.t0=np.array(ende,float);N=len(s.namen)
        s.nach=np.zeros((N,N),bool)
        for j in range(N):
            k=j
            while k>=0:s.nach[k,j]=True;k=s.vat[k]
        s.ruhe()
    def ruhe(s):s.R=np.repeat(np.eye(3)[None],len(s.namen),0);s.h=s.h0.copy()
    def rot(s,k,Q):
        k=s.i[k] if isinstance(k,str) else k;m=s.nach[k];p=s.h[k].copy();s.h[m]=(s.h[m]-p)@Q.T+p;s.R[m]=Q@s.R[m]
    def ax(s,k,a,g):s.rot(k,dreh(a,g))
    def setze(s,k,R):j=s.i[k];s.rot(j,R@s.R[j].T)
    def schieb(s,v):s.h+=np.asarray(v,float)
    def ort(s,k,p):j=s.i[k];return s.h[j]+s.R[j]@(np.asarray(p,float)-s.h0[j])
    # Bein: Knöchel bleibt am Ort, Knie nach vorn
    def bein(s,S,ziel,pol,fuss=None):
        a,k,f="upperleg01"+S,"lowerleg01"+S,"foot"+S;H=s.h[s.i[a]];l1=np.linalg.norm(s.h0[s.i[k]]-s.h0[s.i[a]]);l2=np.linalg.norm(s.h0[s.i[f]]-s.h0[s.i[k]]);d=ziel-H;L=np.linalg.norm(d);L2=min(L,(l1+l2)*.998);d=d/L;p=n(pol-d*(d@pol));e=(l1*l1-l2*l2+L2*L2)/(2*L2);kn=H+d*e+p*math.sqrt(max(0,l1*l1-e*e))
        s.rot(a,bogen(s.h[s.i[k]]-H,kn-H));s.rot(k,bogen(s.h[s.i[f]]-s.h[s.i[k]],H+d*L2-s.h[s.i[k]]));s.setze(f,np.eye(3) if fuss is None else fuss)
    # Arm: Handgelenk an den Ort, Ellbogen zum Pol. Schulterblatt hebt mit.
    def arm(s,S,ziel,pol,roll=0,hand=None):
        i=s.i;o,e,w="upperarm01"+S,"lowerarm01"+S,"wrist"+S;sg=1 if S=='.L' else -1;S0,E0,W0=s.h0[i[o]],s.h0[i[e]],s.h0[i[w]];u0=E0-S0;f0=W0-E0;l1=np.linalg.norm(u0);l2=np.linalg.norm(f0);m0=np.cross(u0,f0);C=s.R[i['spine01']]
        def loes():
            H=s.h[i[o]];d=ziel-H;L=np.linalg.norm(d)+1e-9;d=d/L;L=min(max(L,.30*(l1+l2)),(l1+l2)*.995);p=n(pol-d*(d@pol));q=(l1*l1-l2*l2+L*L)/(2*L);E=H+d*q+p*math.sqrt(max(0,l1*l1-q*q));return H,E,H+d*L,np.cross(p,d)
        H,E,W,m=loes();hoch=float(n(E-H)@(C@V(0,0,1)));vorn=float(n(E-H)@(C@V(0,-1,0)))
        s.rot('clavicle'+S,dreh(C@V(0,1,0),-sg*(6+22*max(0,hoch+.55)))@dreh(C@V(0,0,1),-sg*12*max(0,vorn)))
        H,E,W,m=loes();Qu=rahmen(E-H,m)@rahmen(u0,m0).T;Qf=rahmen(W-E,m)@rahmen(f0,m0).T
        A=s.R[i['shoulder01'+S]];sw=bogen(A@u0,E-H)@A;s.setze(o,teil(Qu@sw.T,.45)@sw);s.setze('upperarm02'+S,Qu);s.setze(e,Qf);f1=n(W-E)
        s.ax('lowerarm02'+S,f1,roll*.5);s.ax(w,f1,roll*.5)
        if hand is not None:
            j=i[w];hand=f1 if isinstance(hand,str) else hand;d0=n(s.h0[i['finger3-1'+S]]-s.h0[j]);s.rot(w,teil(bogen(s.R[j]@d0,hand),.8))
    def finger(s,S,beug,daumen=20): # beug: Grad je Finger 2..5
        i=s.i;d=n(s.t0[i['finger3-1'+S]]-s.h0[i['finger3-1'+S]]);c=n(s.t0[i['finger3-3'+S]]-s.h0[i['finger3-3'+S]]);m=n(c-d*(c@d))
        for f in range(2,6):
            for k in(1,2,3):
                nm='finger%d-%d%s'%(f,k,S);j=i[nm];e=n(s.t0[j]-s.h0[j]);s.ax(nm,s.R[j]@np.cross(e,m),beug[f-2]*(.8,1.15,.7)[k-1])
        for k in(2,3):nm='finger1-%d%s'%(k,S);j=i[nm];e=n(s.t0[j]-s.h0[j]);s.ax(nm,s.R[j]@np.cross(e,m),daumen)
    # Handhaltung aus Zielrichtungen im Rahmen der Hand (d längs, q zur Daumenseite, m zur Handfläche): Finger liegen nebeneinander, statt wie im Rohnetz zu spreizen.
    # beug: je Finger 2..5 der Winkel jedes Glieds gegen den Handrücken; weit: zusätzliches Spreizen in Grad; daumen: drei Richtungen (d,q,m)
    def hand(s,S,beug,weit,daumen):
        i=s.i;H=lambda k:s.h0[i[k+S]];d=n(H('finger3-1')-H('wrist'));q=H('finger2-1')-H('finger5-1');q=n(q-d*(q@d));m=np.cross(d,q);c=n(s.t0[i['finger3-3'+S]]-H('finger3-3'))
        if m@c<0:m=-m
        W=s.R[i['wrist'+S]].copy();b3=H('finger3-1')@q;F=np.stack([d,q,m],1)
        for f,sp,w in zip(range(2,6),(.0172,0,-.0172,-.0340),(.42,.08,-.28,-.58)):
            b=H('finger%d-1'%f);L=np.linalg.norm(s.t0[i['finger%d-3%s'%(f,S)]]-b);g=math.degrees(math.asin(max(-.3,min(.3,(b3+sp*L_(s,S)-b@q)/L))))+w*weit
            r=n(d*math.cos(math.radians(g))+q*math.sin(math.radians(g)));ax=np.cross(r,m)
            for k in(1,2,3):j=i['finger%d-%d%s'%(f,k,S)];s.setze('finger%d-%d%s'%(f,k,S),W@dreh(ax,beug[f-2][k-1])@bogen(s.t0[j]-s.h0[j],r))
        for k in(1,2,3):nm='finger1-%d%s'%(k,S);j=i[nm];s.setze(nm,W@bogen(s.t0[j]-s.h0[j],F@V(*daumen[k-1])))
    def rumpf(s,vor,seit,dreh_,becken=(0,0,0),teile=(.10,.15,.20,.30,.25)): # Grad: Beugen nach vorn, zur Seite, Verdrehen
        s.ax('root',(0,0,1),becken[2]);X=s.R[0]
        s.ax('root',X@V(1,0,0),becken[0]);s.ax('root',X@V(0,1,0),becken[1])
        for k,t in zip(('spine05','spine04','spine03','spine02','spine01'),teile):A=s.R[s.i[k]];s.rot(k,dreh(A@V(1,0,0),vor*t)@dreh(A@V(0,1,0),seit*t)@dreh(A@V(0,0,1),dreh_*t))
    def kopf(s,vor,seit,dreh_):
        for k,t in(('neck01',.24),('neck02',.24),('neck03',.22),('head',.30)):A=s.R[s.i[k]];s.rot(k,dreh(A@V(1,0,0),vor*t)@dreh(A@V(0,1,0),seit*t)@dreh(A@V(0,0,1),dreh_*t))
    def blick(s,g): # niemand dreht das Gesicht zur Kamera: Kopf höchstens g Grad aus der Richtung zur Bühne
        f=s.R[s.i['head']]@V(0,-1,0);y=math.degrees(math.atan2(f[0],-f[1]));zu=(abs(y)-g*math.tanh(abs(y)/g))*(1 if y>0 else -1)
        for k,t in(('neck01',.3),('neck02',.35),('head',.35)):s.ax(k,(0,0,1),-zu*t)
def ns(t,sd):r=np.random.RandomState(sd);a=r.rand(6);return .5*math.sin(6.283*(t*(.9+.3*a[0])+a[1]))+.32*math.sin(6.283*(t*(1.9+.5*a[2])+a[3]))+.18*math.sin(6.283*(t*(3.7+a[4])+a[5]))
FAUST=(78,82,84,80);LOCKER=(22,28,34,40);FLACH=(4,3,4,8);ZEIG=(3,6,84,86)
def L_(s,S):return np.linalg.norm(s.h0[s.i['finger3-1'+S]]-s.h0[s.i['wrist'+S]])/.114 # Handgröße gegen das Grundmodell
# Fünf Handhaltungen: 0 Gun Fingers, 1 lockere Faust, 2 offene Hand, 3 nur Zeigefinger, 4 hängend
EIN=((70,158,205),(74,163,212),(76,165,214),(74,160,208));DZU=((.80,.40,.45),(.74,-.22,.64),(.42,-.88,.20))
HAND=[(((4,9,12),(6,12,15),EIN[2],EIN[3]),-1.5,((.62,.76,.18),(.60,.79,.08),(.66,.75,.02))),
      (tuple((a-10,b-18,c-20) for a,b,c in EIN),0,DZU),
      (((9,20,28),(11,24,33),(13,27,37),(15,31,42)),6,((.76,.60,.25),(.86,.47,.20),(.93,.33,.16))),
      (((3,7,10),EIN[1],EIN[2],EIN[3]),0,DZU),
      (((20,45,60),(24,52,68),(27,57,74),(29,60,78)),4,((.78,.50,.38),(.88,.33,.34),(.93,.17,.33)))]
def haltung(s,S,f,sd): # kleine Unterschiede je Mensch
    r=np.random.RandomState(sd*10+f);b,w,d=HAND[f];s.hand(S,[tuple(a+r.uniform(-1,1)*(3 if a<100 else 6) for a in g) for g in b],w,d)
# ---------------------------------------------------------------- die Hauptfigur: schwer, versunken, halbes Tempo
SCHLAEGE=[-4,-1.5,0,2.5,4,6.5,8,10.5]
def stoss(b,an=.42,ab=.80): # Druck auf Bassdrum: kommt schnell, geht langsam
    o=0
    for h in SCHLAEGE:
        u=b-h
        if -an<u<4:o=max(o,sst(-an,.14,u)*(1 if u<.14 else math.exp(-(u-.14)*ab)))
    return o
def er(s,b):
    s.ruhe();p=stoss(b);pk=stoss(b-.30,.5,.7);w=2*math.pi*b
    yaw=9*math.sin(w/16+.6)+4*ns(b/8,1);s.schieb((.030*math.sin(w/8+.5)+.01*ns(b/6,2),-.02*p,-.018-.048*p))
    s.rumpf(10+19*p+2.5*ns(b/5,3),7*math.sin(w/8+.9)+3*ns(b/4,4),9*math.sin(w/8-.4)+4*ns(b/5,5),(-1+4*p,3.5*math.sin(w/8+.5),yaw))
    s.kopf(15+14*pk+4*ns(b/4,6),13*math.sin(w/8+2.1)+5*ns(b/3,7),12*math.sin(w/16+2.0)+5*ns(b/4,8))
    C=s.R[s.i['spine01']]
    for S,sg,ph in(('.L',1,0),('.R',-1,2.4)): # Schultern kreisen
        s.rot('clavicle'+S,dreh(C@V(0,1,0),-sg*(7*math.sin(w/4+ph)+6*p))@dreh(C@V(0,0,1),-sg*(6+8*math.cos(w/4+ph))))
    s.blick(13);s.kopfh=s.h[s.i['head']].copy();K=s.R[s.i['head']]
    for S,sg,ph,z0,z1 in(('.L',1,0.,3.3,7.5),('.R',-1,2.4,3.75,8.1)):
        g=sst(z0,z0+1.7,b)*(1-sst(z1,z1+1.6,b));L=.53;H=s.h[s.i['upperarm01'+S]]
        # halb angewinkelt, die Hände schwer; auf den Schlag nach unten gestoßen
        t0=H+C@(V(sg*(.10+.10*math.sin(w/4+ph)),-.47-.08*math.cos(w/4+ph),-.42-.20*p+.10*math.sin(w/8+ph))*L);p0=C@V(sg*.75,.70,-.35)
        t1=s.kopfh+K@V(sg*(.062+.012*ns(b/3,11)),.128,.028+.012*ns(b/3,12+sg));p1=C@V(sg*1.,.10+.25*p,.10-.35*p+.12*math.sin(w/4+ph)) # beide Hände im Nacken
        um=math.sin(math.pi*g);mid=H+C@(V(sg*.42,-.30,.30)*L);z=t0*(1-g)+t1*g+(mid-(t0+t1)/2)*um*.75;pol=n(n(p0)*(1-g)+n(p1)*g+C@V(sg*.5,0,0)*um)
        s.arm(S,z,pol,roll=sg*(-10-55*g),hand=None if g<.02 else n(n(K@V(-sg*.72,.10,.62))*g+n(C@V(0,-.6,-.6))*(1-g)));k=g;s.finger(S,[a*(1-k)+c*k for a,c in zip((48,54,60,64),(26,24,24,30))])
    for S,sg in(('.L',1),('.R',-1)):f=s.h0[s.i['foot'+S]]+V(-sg*.012,.045*sg,0);s.bein(S,f,dreh((0,0,1),yaw)@V(sg*.28,-1,0),dreh((0,0,1),sg*9))
    return s
# ---------------------------------------------------------------- die Menge
# Armhaltungen: Handgelenk in Armlängen ab der Schulter (außen, vorn negativ, oben), Pol des Ellbogens, Finger
def armziel(art,b,ph,A):
    w=2*math.pi*b
    if art=='tief':return V(.20,-.26+.10*math.sin(w/4+ph),-.80+.05*math.cos(w/2+ph)),V(.55,.8,-.1),LOCKER
    if art=='box':return V(-.06+.05*math.sin(w/4+ph),-.50-.14*math.sin(w/2+ph),-.24+.16*math.cos(w/2+ph)),V(.85,.45,-.45),FAUST
    if art=='weit':return V(.52+.06*math.sin(w/4+ph),-.34,-.10+.16*math.cos(w/2+ph)),V(.35,.7,-.7),LOCKER
    if art=='hoch':return V(.14+.08*math.sin(w/4+ph),-.17-.09*math.cos(w/2+ph),.93+.10*math.cos(w/2+ph)),V(1,.1,-.2),FAUST
    if art=='wink':return V(.08+.30*math.sin(w/4+ph),-.14,.97-.05*abs(math.sin(w/4+ph))),V(1,.2,-.1),FLACH
    if art=='zeig':return V(.12,-.34-.12*math.cos(w/2+ph),.72+.13*math.cos(w/2+ph)),V(1,.1,-.4),ZEIG
    if art=='kopf':return V(-.12,-.06,.52),V(1,.05,.12),FLACH
    if art=='becher':return V(-.05,-.50+.02*math.sin(w/2),-.20+.03*math.cos(w/2+ph)),V(.6,.3,-.8),(38,40,42,44)
    if art=='schulter':return V(.86,-.10,-.02+.02*math.sin(w/2)),V(.1,.5,-1),LOCKER
    if art=='taille':return V(.62,-.05,-.55),V(.4,.7,-.3),LOCKER
    raise KeyError(art)
# je Person: Takt in Schlägen, Versatz, Wippen, Sprung, Beugung, Pumpen, Schwanken, Drehen, Nicken, Arme links/rechts als (ab Schlag, Art)
def q(P,v,wi,sp,vo,pu,sc,dr,ni,l,r):return dict(P=P,v=v,wi=wi,sp=sp,vo=vo,pu=pu,sc=sc,dr=dr,ni=ni,l=l,r=r)
T=[q(2,.05,.035,0,10,10,3,5,10,[(-9,'box')],[(-9,'box'),(7,'zeig')]),
   q(2,.12,.030,0,2,5,6,10,6,[(-9,'weit'),(5,'hoch')],[(-9,'wink')]),
   q(2,-.05,.030,0,14,8,2,3,14,[(-9,'tief')],[(-9,'becher')]),
   q(2,.0,.045,0,12,14,4,8,8,[(-9,'box'),(3,'hoch'),(11,'box')],[(-9,'box')]),
   q(2,.08,.030,.10,0,5,3,4,6,[(-9,'hoch')],[(-9,'hoch')]),
   q(2,.15,.030,0,6,6,4,4,9,[(-9,'tief')],[(-9,'zeig'),(6,'tief')]),
   q(4,.0,.050,0,18,12,5,6,16,[(-9,'tief')],[(-9,'tief')]),
   q(2,.10,.035,0,3,6,8,12,5,[(-9,'wink')],[(-9,'weit')]),
   q(2,-.08,.040,.08,8,9,2,3,10,[(-9,'box')],[(-9,'hoch')]),
   q(4,.10,.030,0,6,6,6,8,8,[(-9,'becher')],[(-9,'tief'),(4,'hoch')]),
   q(2,.03,.045,.12,4,8,3,6,7,[(-9,'hoch'),(9,'kopf')],[(-9,'zeig')]),
   q(2,.18,.028,0,4,5,7,9,7,[(-9,'kopf'),(6,'weit')],[(-9,'weit')]),
   q(2,.06,.030,0,10,8,3,3,12,[(-9,'tief')],[(-9,'tief')]),
   q(2,.0,.035,0,16,10,3,5,14,[(-9,'schulter')],[(-9,'tief')]),
   q(2,.09,.035,0,5,6,6,8,6,[(-9,'weit')],[(-9,'taille')]),
   q(2,.02,.040,0,12,12,3,6,11,[(-9,'zeig')],[(-9,'tief'),(5,'zeig')])]
def person(s,b,i):
    a=T[i];s.ruhe();b=b-a['v'];P=a['P'];w=2*math.pi*b;u=(b/P)%1;p=sst(0,.16,u)*(1-sst(.16,.92,u))+(1-sst(-.0,.10,u))*0;p=max(p,sst(.90,1.02,u)*.0) # fällt auf den Schlag, kommt weich hoch
    j=a['sp'];hub=0
    if j:v=((b/2+.12)%1);hub=j*max(0,1-((v-.5)/.30)**2)
    e=100+i*17;yaw=6*ns(b/14,e)+a['dr']*.5*math.sin(w/(2*P)+i)
    s.schieb((.012*a['sc']*math.sin(w/(2*P)+i)*.6+.02*ns(b/9,e+1),.015*ns(b/7,e+2),-.022-a['wi']*p*(1.3 if not j else 1)+hub))
    s.rumpf(a['vo']*.7+a['pu']*p+2*ns(b/6,e+3),a['sc']*math.sin(w/(2*P)+i+.6)+1.5*ns(b/5,e+4),a['dr']*math.sin(w/(2*P)+i*1.7)+2*ns(b/7,e+5),(a['vo']*.3+a['pu']*.35*p,a['sc']*.5*math.sin(w/(2*P)+i),yaw))
    u2=((b-.18)/P)%1;pk=sst(0,.18,u2)*(1-sst(.18,.95,u2));s.kopf(a['vo']*.6+a['ni']*pk-(12 if j else 0)+3*ns(b/5,e+6),5*math.sin(w/(2*P)+i+1.2)+3*ns(b/6,e+7),7*ns(b/9,e+8));s.blick(15)
    C=s.R[s.i['spine01']]
    for S,sg,li,ph in(('.L',1,a['l'],i*1.3),('.R',-1,a['r'],i*1.3+math.pi*.9)):
        z=pol=None;fi=None
        for k,(ab,art) in enumerate(li):
            t,po,f=armziel(art,b,ph,1);g=1 if k==0 else sst(ab,ab+1.4,b)
            if k==0:z,pol,fi=t,n(po),np.array(f,float)
            else:z=z*(1-g)+t*g+V(.35,-.1,0)*math.sin(math.pi*g)*.6;pol=n(pol*(1-g)+n(po)*g+V(.4,0,0)*math.sin(math.pi*g));fi=fi*(1-g)+np.array(f)*g
        o,e_,h_=s.i['upperarm01'+S],s.i['lowerarm01'+S],s.i['wrist'+S];L=np.linalg.norm(s.h0[e_]-s.h0[o])+np.linalg.norm(s.h0[h_]-s.h0[e_]);z=z+V(ns(b/5,e+9+sg)*.05,ns(b/4,e+12+sg)*.05,ns(b/4,e+15+sg)*.05);m=V(sg,1,1);s.arm(S,s.h[o]+C@(z*m*L),C@(pol*m),roll=-sg*12,hand='gerade');s.finger(S,fi)
    for S,sg in(('.L',1),('.R',-1)):f=s.h0[s.i['foot'+S]]+V(-sg*(.055-.016*(i%4)),.05*sg*((i%3)-1),max(0,hub));s.bein(S,f,V(sg*.25,-1,0),dreh((0,0,1),sg*(5+i%7))@dreh((1,0,0),25 if hub>.01 else 0))
    return s
B0,B1,DB=-6.,20.,.125
def lies(pfad='data/rave/leute.bin'):
    d=open(pfad,'rb').read();nl,nv,nt,nk=struct.unpack('<4I',d[:16]);o=16+nt*12+nv*16+nv*16+nv*4;vat=np.frombuffer(d,np.int32,nk,o);o+=nk*4;na=[d[o+k*24:o+k*24+24].rstrip(b'\0').decode() for k in range(nk)];o+=nk*24;aus=[]
    for _ in range(nl):o+=nv*12;k=np.frombuffer(d,np.float32,nk*6,o).reshape(nk,6);o+=nk*24;aus.append(Skelett(na,vat,k[:,:3],k[:,3:]))
    return aus
def quat(R):
    o=np.empty((len(R),4),np.float32)
    for k,m in enumerate(R):
        t=np.trace(m)
        if t>0:r=math.sqrt(1+t)*2;v=(m[2,1]-m[1,2])/r,(m[0,2]-m[2,0])/r,(m[1,0]-m[0,1])/r,r/4
        else:
            i=int(np.argmax(np.diag(m)));j,l=(i+1)%3,(i+2)%3;r=math.sqrt(max(1e-12,1+m[i,i]-m[j,j]-m[l,l]))*2;v=[0]*4;v[i]=r/4;v[j]=(m[j,i]+m[i,j])/r;v[l]=(m[l,i]+m[i,l])/r;v[3]=(m[l,j]-m[j,l])/r
        o[k]=v
    return o
if __name__=='__main__':
    L=lies();N=int(round((B1-B0)/DB))+1
    with open('data/rave/tanz.bin','wb') as f:
        f.write(struct.pack('<3I2f',len(L),N,len(L[0].namen),B0*BEAT,DB*BEAT))
        for i,s in enumerate(L):
            for k in range(N):person(s,B0+k*DB,i);f.write(quat(s.R).tobytes());f.write(s.h.astype(np.float32).tobytes())
    with open('data/rave/haende.bin','wb') as f: # Hände in Ruhehaltung des Arms, je Person und Handhaltung alle Knochen
        f.write(struct.pack('<2I',len(L),len(HAND)))
        for i,s in enumerate(L):
            for k in range(len(HAND)):
                s.ruhe()
                for S in('.L','.R'):haltung(s,S,k,i*2+(S=='.R'))
                f.write(quat(s.R).tobytes());f.write(s.h.astype(np.float32).tobytes())
    print('TANZ',len(L),N)
