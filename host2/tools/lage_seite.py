# Einstellung 41 „seite“: Er dreht sich zur Kamera in die Löffelstellung, greift das Handy vom Nachttisch und hält es vors Gesicht.
# Aufruf: /Applications/Blender.app/Contents/MacOS/Blender -b --python tools/lage_seite.py      schreibt data/seite2/{koerper,bewegung,lider,handy}.bin
# Er liegt auf der linken Seite: Kopf nach +y, Vorderseite nach +x (Kamera), linke Seite nach unten.
# Gerechnet wird mit eigenen Drehungen D[Knochen]: Ruhelage (Blender, z hoch, Gesicht -y) -> Raum. Kinder erben D vom Elternknochen.
import math
if 'P' not in globals():exec(open('tools/lage.py').read())
from mathutils import Vector as Ve,Matrix as Mx,Quaternion as Qu
RR=Mx(((0,-1,0),(0,0,1),(-1,0,0)));RT=RR.transposed()
def _tiefe(p):
    k=0
    while p.parent:p=p.parent;k+=1
    return k
REIHE=sorted([p.name for p in P],key=lambda n:_tiefe(P[n]));ELT={p.name:(p.parent.name if p.parent else None) for p in P}
RH={p.name:p.bone.head_local.copy() for p in P};RE={p.name:p.bone.tail_local.copy() for p in P};RM={p.name:p.bone.matrix_local.to_3x3() for p in P}
def dreh(a,g):return Mx.Rotation(math.radians(g),3,Ve(a))
def rahmen(a,b):                 # rechtwinkliger Rahmen: a genau, b ungefähr
    a=a.normalized();c=a.cross(b).normalized();b=c.cross(a);return Mx((a,b,c)).transposed()
def halb(A,B,w):return A.to_quaternion().slerp(B.to_quaternion(),w).to_matrix()
def glatt(a,b,x):
    t=min(1,max(0,(x-a)/(b-a)));return t*t*(3-2*t)
def spur(t,*k):                  # Stützstellen (Zeit, Wert): kubisch mit begrenzter Steigung, schwingt nicht über
    if t<=k[0][0]:return k[0][1]
    if t>=k[-1][0]:return k[-1][1]
    T=[q[0] for q in k];W=[q[1] for q in k];n=len(k);s=[(W[i+1]-W[i])/(T[i+1]-T[i]) for i in range(n-1)];m=[0]*n
    for i in range(1,n-1):m[i]=0 if s[i-1]*s[i]<=0 else 3*(T[i+1]-T[i-1])/((2*T[i+1]-T[i]-T[i-1])/s[i-1]+(T[i+1]+T[i]-2*T[i-1])/s[i])
    i=max(j for j in range(n-1) if T[j]<=t);h=T[i+1]-T[i];u=(t-T[i])/h
    return (2*u**3-3*u**2+1)*W[i]+(u**3-2*u**2+u)*h*m[i]+(3*u**2-2*u**3)*W[i+1]+(u**3-u**2)*h*m[i+1]
def spur3(t,*k):return Ve([spur(t,*[(q[0],q[1][e]) for q in k]) for e in range(3)])
# ---- Handrahmen: F Finger, N Handfläche, T Daumenseite; für rechts T=F x -N ...
def handruhe(s):
    F=(RH["finger3-1"+s]-RH["wrist"+s]).normalized();T=(RH["finger2-1"+s]-RH["finger5-1"+s]);T=(T-F*T.dot(F)).normalized();N=T.cross(F) if s==".R" else F.cross(T);return Mx((F,T,N)).transposed()
HR={s:handruhe(s) for s in(".L",".R")}
def handdreh(s,F,N):             # Drehung der Hand, damit die Finger nach F und die Handfläche nach N zeigen
    F=F.normalized();N=(N-F*N.dot(F)).normalized();T=F.cross(N) if s==".R" else N.cross(F);return Mx((F,T,N)).transposed()@HR[s].transposed()
OBER={s:(RH["lowerarm01"+s]-RH["upperarm01"+s]).length for s in(".L",".R")};UNTER={s:(RH["wrist"+s]-RH["lowerarm01"+s]).length for s in(".L",".R")}
def arm_ik(s,S,W,pol):           # Schulter, Handgelenk, Richtung des Ellenbogens -> Ellenbogenpunkt
    a,c=OBER[s],UNTER[s];d=W-S;L=min(d.length,(a+c)*.995);d.normalize();x=(a*a-c*c+L*L)/(2*L);h=math.sqrt(max(0,a*a-x*x));q=(pol-d*pol.dot(d)).normalized();return S+d*x+q*h,S+d*L
def handnatur(s,S,ort,pol,beuge,daumen,dreh_):      # Drehung der Hand aus Gelenkwinkeln: Beugung, zur Daumenseite, Unterarm (0 Daumen oben, + Handfläche zum Gesicht)
    B,Wr=arm_ik(s,S,ort,pol);f=(Wr-B).normalized();u=(B-S).normalized();q=(-u+f*u.dot(f)).normalized();v0=HR[s].transposed()@(RH['wrist'+s]-RH['lowerarm01'+s]).normalized()
    p=math.radians(dreh_)*(1 if s=='.R' else -1);T=q*math.cos(p)+f.cross(q)*math.sin(p);N=T.cross(f) if s=='.R' else f.cross(T)
    a=math.radians(beuge)+math.atan2(-v0.z,v0.x);b_=math.radians(daumen)+math.asin(-v0.y);F=f*math.cos(a)+N*math.sin(a);N=N*math.cos(a)-f*math.sin(a);return Mx((F*math.cos(b_)+T*math.sin(b_),T*math.cos(b_)-F*math.sin(b_),N)).transposed()@HR[s].transposed()
def stelle(W,setzen=True):
    """W: Wörterbuch der Stellung. Rechnet alle Knochen, setzt matrix_basis, liefert die 4x4-Lage im Raum."""
    D={};H={};E={}
    for n in REIHE:
        e=ELT[n]
        if e is None:D[n]=RR@W['becken'];H[n]=W['ort'].copy()
        else:
            Dp=D[e];H[n]=H[e]+Dp@(RH[n]-RH[e]);D[n]=Dp
            if n in W['dreh']:
                for a,g in W['dreh'][n]:D[n]=D[n]@dreh(a,g)
            if n in W.get('raum',{}):D[n]=dreh(*W['raum'][n])@D[n]
            s=n[-2:]
            if s in W['arm']:
                A=W['arm'][s];k=n[:-2]
                if k=='upperarm01':
                    B,Wr=arm_ik(s,H[n],A['ort'],A['pol']);u=B-H[n];f=Wr-B;E[s]=(B,Wr);u0=RH['lowerarm01'+s]-RH[n];f0=RH['wrist'+s]-RH['lowerarm01'+s]
                    A['Dh']=A['dreh'];A['Do']=rahmen(u,u.cross(f))@rahmen(u0,u0.cross(f0)).transposed();A['Du']=rahmen(f,u.cross(f))@rahmen(f0,u0.cross(f0)).transposed()
                    sw=(Dp@u0).rotation_difference(u).to_matrix()@Dp;D[n]=halb(sw,A['Do'],.45)
                elif k=='upperarm02':D[n]=A['Do']
                elif k in('lowerarm01','lowerarm02'):
                    f0=(RH['wrist'+s]-RH['lowerarm01'+s]).normalized();f=A['Du']@f0;hd=(A['Dh']@f0).rotation_difference(f).to_matrix()@A['Dh'];D[n]=halb(A['Du'],hd,.22 if k=='lowerarm01' else .72)
                elif k=='wrist':D[n]=A['Dh']
    W['H']=H;W['D']=D;W['E']=E
    if not setzen:return
    G=Mx.Translation(W['ort'])@RR.to_4x4()@Mx.Translation(-RH['root']);GI=RT
    for n in REIHE:
        e=ELT[n];Dp=(GI@D[e]) if e else Mx.Identity(3);Dn=GI@D[n];P[n].matrix_basis=(RM[n].transposed()@Dp.transposed()@Dn@RM[n]).to_4x4()
    return G
# ---- Finger: Beugung zur Handfläche je Glied in Grad, um die Achse quer zum Finger; Spreizung um die Handflächennormale
def fingerdreh(s,beuge,spreiz=(0,0,0,0),daumen=((0,0,0),0,0)):
    o={};M=HR[s];F,T,N=M.col[0],M.col[1],M.col[2]
    for f in range(2,6):
        for k in(1,2,3):
            n="finger%d-%d%s"%(f,k,s);c=(RE[n]-RH[n]).normalized();a=c.cross(N).normalized();o[n]=[(a,beuge[f-2][k-1])]
        n="finger%d-1%s"%(f,s);o[n].insert(0,(N,spreiz[f-2]))
    (abd,opp,rolle),b2,b3=daumen;n="finger1-1"+s;c=(RE[n]-RH[n]).normalized();o[n]=[(N,abd),(T,opp),(c,rolle)]
    c2,c3=[(RE["finger1-%d%s"%(k,s)]-RH["finger1-%d%s"%(k,s)]).normalized() for k in(2,3)];q=c2.cross(c3).normalized()     # Scharnier des Daumens aus der Ruhebeugung
    for k,g in((2,b2),(3,b3)):o["finger1-%d%s"%(k,s)]=[(q,g)]
    return o
# ---- Ablauf. Zeiten in s: Drehung bis 0,9, tasten bis 1,5, greifen bis 1,75, vors Gesicht bis 2,4, halten
X,Y,Z=(1,0,0),(0,1,0),(0,0,1)
def atem(t):return math.sin(t*1.95)      # gleicher Atem wie die Rippen in pose.cpp
def rumpfrolle(t):return spur(t,(-.4,-52),(0,-43),(.22,-31),(.50,-8),(.74,5),(.95,3),(1.18,5),(1.48,12),(1.80,9),(2.3,1),(2.7,0),(3.7,0),(4.07,1.2))
def koerper(t):
    roll=rumpfrolle(t);reich=spur(t,(.75,0),(1.45,1),(1.75,.9),(2.35,0));kopf=spur(t,(-.3,-10),(0,-14),(.30,-20),(.62,-9),(.86,3),(1.1,0),(1.5,-7),(1.9,-5),(2.35,0));vor=spur(t,(-.3,0),(.1,.1),(.9,1));a=atem(t);seufz=glatt(3.62,4.0,t)
    d={}
    def zu(n,a,g):d.setdefault(n,[]).append((a,g))
    for n,g,w in(("spine05",5,.10),("spine04",9,.18),("spine03",10,.22),("spine02",9,.26),("spine01",6,.24)):zu(n,Z,roll*w);zu(n,X,g*(.55+.45*vor)+reich*1.2+seufz*.5-a*.25)
    for n,g in(("spine05",-3),("spine04",-4),("spine03",-3),("spine02",0),("spine01",1)):zu(n,Y,g)
    for n,g in(("neck01",5),("neck02",1),("neck03",-5),("head",-9)):zu(n,X,g*(.4+.6*vor)-reich*1.5+seufz*.6)
    for n,g in(("neck01",5),("neck02",5),("neck03",5),("head",4)):zu(n,Y,g)
    for n,w in(("neck01",.2),("neck02",.25),("neck03",.25),("head",.3)):zu(n,Z,13*w+kopf*w-max(0,roll)*w*.8)
    zu("clavicle.L",Z,-24);zu("clavicle.L",Y,-10);zu("shoulder01.L",Z,-18)
    # rechtes Schulterblatt geht mit dem Arm: hinten, dann nach vorn, beim Greifen weit hinaus
    v=spur(t,(-.3,-12),(.05,-12),(.35,-6),(.80,16),(1.05,15),(1.48,27),(1.80,24),(2.35,16),(4.07,16));h=spur(t,(0,-3),(.45,7),(.85,-2),(1.45,-6),(2.3,0),(4.07,0))+a*.9-seufz*2.2
    zu("clavicle.R",Z,v);zu("clavicle.R",Y,h);zu("shoulder01.R",Z,v*.9);zu("shoulder01.R",Y,h*.6)
    for n,g in(("upperleg01.L",-24),("upperleg02.L",-28),("lowerleg01.L",48),("lowerleg02.L",50)):zu(n,X,g)
    for n,g in(("upperleg01.R",-34),("upperleg02.R",-42),("lowerleg01.R",62),("lowerleg02.R",64)):zu(n,X,g)
    zu("upperleg01.L",Y,5);zu("upperleg02.L",Y,3);zu("upperleg01.R",Y,-13);zu("upperleg02.R",Y,-13);zu("foot.L",X,25);zu("foot.R",X,20)
    return d
# ---- Handy: Ort c (Mitte der Rückseite), P lange Achse (oben), B Rückseite nach außen, Q=BxP Daumenseite
# Zwei Griffe, gegen die echte Haut gelöst (Druckstellen unter 1,6 mm, Endglied beugt mit dem Mittelglied). Die Finger liegen aneinander und beugen vom Zeige- zum kleinen Finger mehr.
# GT0 aufnehmen mit den Kuppen an den Kanten, GH0 halten: alle vier Finger um die lange Kante, der Daumen liegt an der anderen. Je Ort und Achsen des Handys im Handrahmen.
GT0=((.0964,.0039,.0574),((-.7501,.6441,-.1501),(.6527,.7575,-.0112),(-.1065,.1064,.9886)))
GH0=((.1033,.0271,.0423),((-.7471,.6592,-.0856),(.6615,.7247,-.1930),(.0652,.2008,.9775)))
KAM=Ve((2.35,1.50,.36));GR=1.07;KIPP=22     # KIPP: oberes Ende gegen die Gesichtsachse angehoben, damit das Handgelenk gerade bleibt
def handrahmen(c,P_,B_,w=1):     # Handgelenk und Drehung der Hand, wenn das Handy so in ihr liegt; w 0 aufnehmen, 1 halten
    P_=P_.normalized();B_=(B_-P_*B_.dot(P_)).normalized();S=Mx(((1,0,0),(0,1,0),(0,0,-1)));G=halb(Mx(GT0[1])@S,Mx(GH0[1])@S,min(1,max(0,w)))@S;X_=Mx((B_.cross(P_),P_,-B_)).transposed()@G.transposed()
    return c-X_@Ve(GT0[0]).lerp(Ve(GH0[0]),w),X_@HR['.R'].transposed()
def pose(P_,B_):return Mx((P_,B_,P_.cross(B_))).transposed()
def handy_tisch():
    g=math.radians(80);return Ve((1.045,1.476,.0152+.0082*GR)),pose(Ve((math.cos(g),math.sin(g),0)),Ve((0,0,1)))
def handy_gesicht(W):            # auf der Linie Kamera-Gesicht, lange Seite entlang der Gesichtsachse
    M=W['D']['head'];f=W['H']['head']+M@(Ve((.0,-.150,1.678))-RH['head']);z=(KAM-f).normalized();c=f+z*.19;u=dreh(z,KIPP)@(M@Ve((0,0,1)));return c,pose((u-z*u.dot(z)).normalized(),z)
def handy(t,W):
    c0,M0=handy_tisch()
    if t<=1.76:return c0,M0
    c1,M1=handy_gesicht(W);u=spur(t,(1.76,0),(1.90,.13),(2.16,.80),(2.34,1.015),(2.55,1));w=spur(t,(1.80,0),(1.98,.22),(2.20,.86),(2.38,1.02),(2.6,1))
    c=c0.lerp(c1,u)+Ve((-.02,-.015,.055))*math.sin(math.pi*min(1,max(0,u)))
    q=M0.to_quaternion().slerp(M1.to_quaternion(),min(1,max(0,w))).to_matrix()
    # halten: müde Hand, das Handy kippelt, nach dem Ausgehen sackt es etwas
    k=glatt(2.3,2.6,t);s_=glatt(3.68,4.05,t);k1=k*(1.3*math.sin(t*2.9+.4)+.7*math.sin(t*6.1+1))+2.2*(glatt(2.78,2.92,t)-glatt(2.98,3.30,t));k2=k*(.9*math.sin(t*2.3+2))-1.6*(glatt(2.80,2.95,t)-glatt(3.0,3.35,t))
    c+=k*Ve((.0015*math.sin(t*2.1),.0015*math.sin(t*2.7+1),.0022*math.sin(t*1.95+.5)))+s_*Ve((-.004,-.003,-.010))
    return c,q@dreh(X,k1)@dreh(Y,k2-3*s_)
GRIFF=dict(beuge=((-.9,27.3,17.0),(5.0,66.4,41.2),(19.3,71.0,44.0),(20.3,71.8,44.5)),spreiz=(21.8,-6.3,-18.2,-21.4),daumen=((-3.5,9.0,0),-1.5,-3.5))
NEHMEN=dict(beuge=((10.3,18.9,11.7),(6.0,44.1,27.3),(10.1,48.4,30.0),(16.3,45.5,28.2)),spreiz=(20,-5,-17,-23),daumen=((4.6,-8.2,0),4.1,-2.6))
OFFEN=dict(beuge=((-2,10,5),(0,24,13),(4,30,17),(8,33,19)),spreiz=(13,-1,-11,-17),daumen=((9,-12,-3),-4,-6))      # über dem Handy: Zeigefinger voraus, die anderen hängen
SCHLAFF=dict(beuge=((12,24,13),(16,32,18),(20,36,20),(24,38,22)),spreiz=(17,-3,-14,-20),daumen=((2,-2,0),6,10))
LOCKER=dict(beuge=((24,40,24),(30,48,29),(35,53,32),(39,55,33)),spreiz=(-17,3,15,21),daumen=((-6,-8,0),14,18))      # linke Hand, lose geschlossen (links zählt die Spreizung andersherum)
def misch(a,b,w):
    f=lambda x,y:tuple(f(i,j) for i,j in zip(x,y)) if isinstance(x,tuple) else x+(y-x)*w
    return {k:f(a[k],b[k]) for k in a}
def finger_r(t):
    dt=(0,.02,.04,.06)           # die Finger gehen nacheinander: Zeigefinger zuerst
    def hand(x):return misch(misch(misch(SCHLAFF,OFFEN,glatt(1.02+x,1.30+x,t)),NEHMEN,glatt(1.38+x,1.58+x,t)),GRIFF,glatt(1.68+x,1.96+x,t))
    b_=[hand(x) for x in dt];d=hand(.03)['daumen'];ab=d[0];wisch=glatt(2.72,2.86,t)-glatt(2.90,3.12,t);tipp=glatt(3.18,3.26,t)-glatt(3.28,3.40,t)
    z_=-2.5*wisch                # der Zeigefinger hebt dabei leicht ab
    w_=griffweite(t);auf=-8*4*w_*(1-w_)      # beim Umgreifen öffnen sich die Finger kurz, damit sie um die Kante kommen
    return dict(beuge=tuple(tuple(q+(z_ if i==0 and k==0 else 0)+(auf if i and k<2 else 0) for k,q in enumerate(b_[i]['beuge'][i])) for i in range(4)),spreiz=tuple(b_[i]['spreiz'][i] for i in range(4)),daumen=((ab[0]-7*wisch,ab[1]+6*wisch-3*tipp,ab[2]),d[1]+9*wisch+5*tipp+auf,d[2]+12*wisch+9*tipp+auf))
def griffweite(t):return glatt(1.68,1.98,t)
def folge_dreh(t,*k):            # Drehungen an Zeitpunkten, weich verbunden
    if t<=k[0][0]:return k[0][1]
    for (a,A),(b_,B) in zip(k,k[1:]):
        if t<=b_:return halb(A,B,glatt(a,b_,t))
    return k[-1][1]
def haltung_w(t):
    becken=spur(t,(-.3,-9),(0,-6),(.7,1.5),(1.0,0),(1.5,1.5),(2.3,0));O=Ve((.30+.012*glatt(1.0,1.45,t)-.012*glatt(1.75,2.3,t),.985,.160))
    senk=spur(t,(-.3,-18),(0,-15.5),(.22,-11.5),(.50,-4.5),(.74,0),(.95,.5),(1.18,1.5),(1.48,4.5),(1.80,3.5),(2.35,0))    # zurückgerollt liegt er auf dem Schulterblatt: der Rumpf sinkt
    W={'becken':dreh(X,-22)@dreh(Z,3+becken),'ort':O,'dreh':koerper(t),'arm':{},'raum':{n:(X,senk*w) for n,w in(('spine05',.3),('spine04',.4),('spine03',.3),('neck02',-.25),('head',-.25))}}
    li=dict(ort=Ve((.735,1.79,.075)),pol=Ve((1,-.6,-.05)))      # Unterarm vor dem Gesicht, die Hand liegt auf dem Kissenrand
    W['dreh'].update(fingerdreh('.L',**LOCKER))
    W['dreh'].update(fingerdreh('.R',**finger_r(t)))
    stelle(W,False);S_=W['H']['upperarm01.R'];W['handy']=handy(t,W);g,gd=handrahmen(W['handy'][0],W['handy'][1].col[0],W['handy'][1].col[1],griffweite(t));g0,gd0=handrahmen(handy_tisch()[0],handy_tisch()[1].col[0],handy_tisch()[1].col[1],0)
    li['dreh']=handnatur('.L',W['H']['upperarm01.L'],li['ort'],li['pol'],-14,6,50);W['arm']['.L']=li      # auf der Kleinfingerseite, Handfläche zum Gesicht
    pol=spur3(t,(0,(-.75,-.1,.65)),(.30,(-.35,-.70,.60)),(.50,(-.12,-.90,.38)),(.72,(-.05,-.93,.28)),(.95,(-.08,-.95,.05)),(1.25,(-.10,-.93,-.1)),(1.52,(-.15,-.89,-.40)),(1.75,(-.10,-.92,-.36)),(2.35,(.24,-.95,-.10)))
    if t<1.60:                   # Schlüsselposen nach der Vorlage: ablegen, Handgelenk hebt zuerst und die Finger hängen, über die Lücke, Zeigefinger voraus aufs Handy
        g=spur3(t,(-.2,(.32,1.06,.392)),(.0,(.325,1.06,.392)),(.24,(.40,1.075,.402)),(.46,(.615,1.145,.398)),(.66,(.750,1.27,.285)),(.82,(.800,1.350,.116)),(.92,(.808,1.355,.090)),(1.00,(.812,1.357,.090)),(1.12,(.836,1.366,.160)),(1.26,tuple(g0+Ve((-.045,-.022,.108)))),(1.40,tuple(g0+Ve((-.014,-.006,.053)))),(1.54,tuple(g0+Ve((-.001,0,.003)))),(1.60,tuple(g0)))
        w_=lambda *x:handnatur('.R',S_,g,pol,*x)
        gd=folge_dreh(t,(.05,w_(8,-6,28)),(.25,w_(24,-4,20)),(.50,w_(30,-6,2)),(.70,w_(6,-6,-25)),(.86,handdreh('.R',Ve((.80,.56,-.10)),Ve((-.12,.05,-1)))),(1.00,handdreh('.R',Ve((.80,.56,-.10)),Ve((-.12,.05,-1)))),(1.17,w_(17,-4,-40)),(1.30,w_(13,-4,-46)),(1.52,gd0))
    W['arm']['.R']=dict(ort=g,pol=pol,dreh=gd);return W
def handy_ort(t):                # 4x4 für handy() in dinge.mm: x quer, y lang, z zum Bildschirm
    W=haltung_w(t);c,m=W['handy'];p,b_=m.col[0],m.col[1];q=b_.cross(p);M=Mx((q,p,-b_)).transposed().to_4x4();M.translation=c;return M
def gelenke(t):                  # Prüfung: Handgelenk (Beugung, zur Daumenseite), Unterarmdrehung (0 Daumen oben, + Handfläche nach unten), Ellenbogen; Grad
    W=haltung_w(t);stelle(W,False);o={}
    for s in('.L','.R'):
        S=W['H']['upperarm01'+s];B,Wr=W['E'][s];X_=W['D']['wrist'+s]@HR[s];f=(Wr-B).normalized();u=(B-S).normalized();v=X_.transposed()@f;v0=HR[s].transposed()@(RH['wrist'+s]-RH['lowerarm01'+s]).normalized()
        be=math.degrees(math.atan2(-v.z,v.x)-math.atan2(-v0.z,v0.x));ra=math.degrees(math.asin(max(-1,min(1,-v.y)))-math.asin(max(-1,min(1,-v0.y))))
        q=(-u+f*u.dot(f)).normalized();T_=X_.col[1];T_=(T_-f*T_.dot(f)).normalized();pr=math.degrees(math.atan2(f.dot(q.cross(T_)),q.dot(T_)))*(1 if s=='.R' else -1)
        o[s]=dict(beuge=round(be),daumenseite=round(ra),drehung=round(pr),ellenbogen=round(math.degrees(u.angle(f))),reichweite=round((Wr-S).length/(OBER[s]+UNTER[s]),2))
    return o
def haltung(t):return stelle(haltung_w(t))
TB,DT,TE=3.0,.08,4.08            # Grundhaltung für Stoff und Haare, Schrittweite, Ende
def nebenbei(ziel):              # Handy und Kopf (gegenüber der Grundhaltung) an denselben Zeiten wie die Haut, zeilenweise 3x4
    def kopf(t):
        W=haltung_w(t);stelle(W,False);M=W['D']['head'].to_4x4();M.translation=W['H']['head'];return M
    K0=kopf(TB).inverted();n=round(TE/DT)+1
    with open(ziel+'/handy.bin','wb') as f:
        f.write(struct.pack('<If',n,TE/(n-1)))
        for i in range(n):
            t=TE*i/(n-1)
            for M in(handy_ort(t),kopf(t)@K0):f.write(struct.pack('<12f',*[M[z][s_] for z in range(3) for s_ in range(4)]))
def zieht(ruhe,g):               # nur Becken, Beine und Taille nehmen die Decke mit; Arme, Schultern und Kopf nicht
    return (g[:,1]<1.27)&~((np.abs(ruhe[:,0])>.215)&(ruhe[:,2]>1.02))
if not globals().get('VORSCHAU'):
    schreibe('data/seite2',haltung,0,TE,DT,tb=TB,zieht=zieht);nebenbei('data/seite2')
