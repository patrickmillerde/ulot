# Haltung „sitz“: er sitzt am Bettrand, runder Rücken, schaut aus dem Fenster und raucht. 0 bis 0,9 s Zug, dann sinkt die Hand, ab 1,5 s atmet er aus.
# Aufruf: Blender -b --python tools/lage_sitz.py     schreibt data/sitz/{koerper,bewegung,lider}.bin und punkte.bin (Mund, Kippe, Blick je Stellung)
import os
if 'schreibe' not in globals():exec(open('tools/lage.py').read())
ORT=Vector((-.70,1.40,.035))      # Mitte zwischen den Hüftgelenken im Raum
DREH=16                           # Körper zum Fenster gedreht (Grad von -x nach +y)
X,Y,Z=Vector((1,0,0)),Vector((0,1,0)),Vector((0,0,1))
def ss(a,b,x):u=min(1,max(0,(x-a)/(b-a)));return u*u*(3-2*u)
def lerp(a,b,w):return a.lerp(b,w)
def laenge(*n):return sum((P[k].tail-P[k].head).length for k in n)
def arm_ik(s,W,pol):              # Oberarm und Unterarm so, dass das Handgelenk bei W liegt; pol: wohin der Ellenbogen zeigt
    S=P['upperarm01'+s].head.copy();a=(P['lowerarm01'+s].head-P['upperarm01'+s].head).length;c=(P['wrist'+s].head-P['lowerarm01'+s].head).length
    d=W-S;l=min(d.length,(a+c)*.995);d.normalize();x=(a*a-c*c+l*l)/(2*l);h=math.sqrt(max(0,a*a-x*x));q=(pol-d*pol.dot(d)).normalized();E=S+d*x+q*h;W=S+d*l
    aim('upperarm01'+s,E-P['upperarm01'+s].head);aim('upperarm02'+s,E-P['upperarm02'+s].head);aim('lowerarm01'+s,W-P['lowerarm01'+s].head);aim('lowerarm02'+s,W-P['lowerarm02'+s].head)
def handachsen(s):                # Fingerrichtung und Handflächennormale
    d=(P['finger3-1'+s].head-P['wrist'+s].head).normalized();q=(P['finger5-1'+s].head-P['finger2-1'+s].head).normalized();n=d.cross(q)*(1 if s=='.R' else -1);n=(n-d*n.dot(d)).normalized();return d,n
def hand(s,d,n):                  # Hand ausrichten; die Drehung um die Unterarmachse übernimmt zum Teil der Unterarm
    n=(n-d*n.dot(d)).normalized();ax_=(P['wrist'+s].head-P['lowerarm01'+s].head).normalized()
    for name,teil in(('lowerarm01'+s,.30),('lowerarm02'+s,.62),('wrist'+s,1.)):
        a,b=handachsen(s);A=Matrix((a,b,a.cross(b))).transposed();B=Matrix((d,n,d.cross(n))).transposed();q=(B@A.transposed()).to_quaternion()
        if teil==1.:rot(name,q);break
        if q.w<0:q=-q
        v=Vector((q.x,q.y,q.z)).dot(ax_);w=2*math.atan2(v,q.w);rot(name,Quaternion(ax_,w*teil))
def kruemme(s,beuge,spreiz,daumen):  # beuge je Finger (2..5): drei Winkel; spreiz: seitlich
    d,n=handachsen(s);sgn=1 if s=='.R' else -1
    for f in range(2,6):
        for k in(1,2,3):
            c=P['finger%d-%d%s'%(f,k,s)];e=(c.tail-c.head).normalized();a=e.cross(n).normalized();ax(c.name,a,beuge[f-2][k-1])
            if k==1:ax(c.name,n,sgn*spreiz[f-2])
    for k,(g1,g2) in zip((1,2,3),daumen):
        c=P['finger1-%d%s'%(k,s)];e=(c.tail-c.head).normalized();ax(c.name,e.cross(n).normalized(),g1);ax(c.name,n,sgn*g2)
# ---- rechte Hand mit der Kippe. Alle Winkel in Grad, je Finger (Zeige, Mittel, Ring, Klein)
#   beuge: Grund-, Mittel-, Endgelenk; seit: Abweichung vom Mittelfinger in der Handfläche (+ zum kleinen Finger); kipp: Neigung der Beugeebene, damit gebeugte Finger aneinanderliegen
#   daumen: Richtung der Mittelhand als (vor, quer zum kleinen Finger, zur Handfläche), Ort der Kuppe, Drehung des Knicks
#   eng, bogen: Mittelhand schließen und wölben; stelle: Griffstelle auf den Mittelgliedern; winkel: Kippe gegen die Fingerquere, + zur Kuppe
def handform(H,s='.R'):
    d,n=handachsen(s);q=n.cross(d)*(1 if s=='.R' else -1)
    for k,(e,w) in zip((1,3,4),((H['eng'][0],0),(H['eng'][1],H['bogen'][0]),(H['eng'][2],H['bogen'][1]))):ax('metacarpal%d%s'%(k,s),n,e);ax('metacarpal%d%s'%(k,s),q,-w) # Mittelhand schließt sich und wölbt sich zur Handfläche
    d,n=handachsen(s);q=n.cross(d)*(1 if s=='.R' else -1)
    for i,f in enumerate(range(2,6)):
        a=math.radians(H['seit'][i]);k=math.radians(H['kipp'][i]);v=d*math.cos(a)+q*math.sin(a);m=n*math.cos(k)+q*math.sin(k);m=(m-v*m.dot(v)).normalized();w=0
        for j in(1,2,3):w+=math.radians(H['beuge'][i][j-1]);aim('finger%d-%d%s'%(f,j,s),v*math.cos(w)+m*math.sin(w))
    x,y,z=H['daumen'][0];aim('finger1-1'+s,d*x+q*y+n*z);x,y,z=H['daumen'][1];A,B_=P['finger1-2'+s],P['finger1-3'+s];T=P['wrist'+s].head+(d*x+q*y+n*z)*.001-A.head # Daumen: Mittelhand als Richtung, Kuppe als Ort (mm ab Handgelenk), der Knick zeigt zur Speichenseite
    a,c=A.length,B_.length;l=min(T.length,(a+c)*.998);T.normalize();x=(a*a-c*c+l*l)/(2*l);x,y,z=(x,math.sqrt(max(0,a*a-x*x)),H['daumen'][2]);k=-q*math.cos(math.radians(z))-n*math.sin(math.radians(z));k=(k-T*k.dot(T)).normalized()
    aim('finger1-2'+s,T*x+k*y);aim('finger1-3'+s,T*l-(T*x+k*y))
def handquer(s):d,n=handachsen(s);return d.cross(n)
def mischform(a,b,w):             # w je Finger verschieden: nie alle zugleich
    m=lambda x,y,u:tuple(m(p,q,u) for p,q in zip(x,y)) if isinstance(x,(tuple,list)) else x+(y-x)*u
    return {k:tuple(m(a[k][i],b[k][i],w[i] if k not in('daumen','bogen','eng') else w[4]) for i in range(len(a[k]))) if isinstance(a[k],tuple) else m(a[k],b[k],w[0]) for k in a}
def griff(H):                     # Kippe zwischen Zeige- und Mittelfinger kurz vor den Endgelenken: Griffstelle, Richtung zur Glut, Fingerrichtung
    A,B_=P['finger2-2.R'],P['finger3-2.R'];a=lerp(A.head,A.tail,H['stelle'][0]);b=lerp(B_.head,B_.tail,H['stelle'][1]);s=(b-a).normalized();e=(A.tail-A.head).normalized()+(B_.tail-B_.head).normalized();e=(e-s*e.dot(s)).normalized()
    h=s.cross(e);h=h if h.dot(handachsen('.R')[1])<0 else -h;k=math.radians(H['winkel']);return (a+b)/2+s*H['mitte'],(h*math.cos(k)+e*math.sin(k)).normalized(),e
MUND_RUHE=Vector((-.010,-.170,1.6405));GRIFF=.035   # Griffstelle ab Filterende
def ruhepunkt(bone,p):B_=P[bone];return B_.matrix@B_.bone.matrix_local.inverted()@p
def ruhedir(bone,v):B_=P[bone];return (B_.matrix@B_.bone.matrix_local.inverted()).to_3x3()@v
MUND=dict(beuge=((12,20,10),(16,24,12),(18,27,12),(27,36,18)),seit=(.3,0,.7,-2.5),kipp=(0,0,-8,-1),bogen=(2,6),eng=(0,-.5,-4),daumen=((.75,-.42,.50),(136,-40,36),30),stelle=(.80,.62),mitte=-.0006,winkel=-8)
RUHE=dict(beuge=((20,32,15),(25,37,18),(40,52,26),(46,56,28)),seit=(-.3,0,-1.9,-4.7),kipp=(0,0,-.3,-.6),bogen=(3,9),eng=(0,-.5,-4),daumen=((.75,-.42,.50),(132,-18.5,52),30),stelle=(.80,.62),mitte=-.0001,winkel=18)
ELLE=Vector((-.02,-.075,.243))     # Ellenbogen auf dem rechten Knie, ab Kniegelenk im Raum; dazwischen Oberschenkel und Decke
def rahmen(a,b):b=(b-a*b.dot(a)).normalized();return Matrix((a,b,a.cross(b))).transposed()
def drehe(v,achse,g):return Quaternion(achse,math.radians(g))@v
RAUM=Matrix.Rotation(math.radians(90+DREH),3,'Z');BR,BT=Vector((.345,.939,0)).normalized(),Vector((-.939,.345,0)).normalized() # Raum -> Figur; rechts und tief im Bild, gemittelt über die Einstellungen 42 und 43
ARM=dict(neig=28,tief=12,roll=44,knick=16,kante=14) # Unterarm: Neigung aus der Senkrechten nach rechts und in die Tiefe; roll: Handrücken zur Kamera; knick: Hand liegt so weit nach hinten; kante: zur Kleinfingerseite
KIPPE={}
TIPP=(131,-27,49)                 # so weit hebt der Daumen vor dem Klopfen vom Filter ab
KLOPF=2.25                        # wie in src/lage_sitz.cpp: noch im Bild, wenn Einstellung 42 im Film bei 2,6 s endet
def form(t):                      # Handform zur Zeit t: steht still, der Daumen liegt am Filter, hebt kurz ab und klopft einmal dagegen, die Kippe kippt mit
    H=dict(RUHE);k=ss(KLOPF-.27,KLOPF-.10,t)*(1-ss(KLOPF-.10,KLOPF-.01,t));e=ss(KLOPF-.06,KLOPF,t)*(1-ss(KLOPF+.02,KLOPF+.16,t));m,z,w=H['daumen']
    H['daumen']=(m,tuple(p+(q-p)*k+r*e for p,q,r in zip(z,TIPP,(.5,0,2.8))),w);H['winkel']-=4.6*e;return H
def haltung(t):
    frei();zug=ss(0,.85,t)*(1-ss(1.5,2.7,t))+.5*ss(3.1,4.6,t);aus=ss(1.5,2.75,t);w=ss(.88,1.66,t)
    # Rumpf: Becken nach hinten gekippt, Rücken rund, leicht zur rechten Seite gesunken
    ax('root',X,-15)
    for n,b_,s_,t_ in(('spine05',11,1.5,-1),('spine04',14+.5*aus,1.5,-2),('spine03',14+.6*aus,1,-2),('spine02',14+1.0*aus-1.2*zug,.5,-2),('spine01',12+1.2*aus-1.2*zug,-1,-2)):ax(n,X,b_);ax(n,Y,-s_);ax(n,Z,t_)
    hub=1.6*zug-2.6*aus           # Schultern: heben sich beim Zug, sinken beim Ausatmen
    ax('clavicle.L',Z,-15);ax('clavicle.L',Y,7-hub);ax('clavicle.R',Z,13);ax('clavicle.R',Y,-(4-hub))
    # Kopf: zum Fenster, müde
    for n,z,x in(('neck01',-6,0),('neck02',-9,-5),('neck03',-10,-6),('head',-13-2*w,-12+3.5*zug-3.5*aus)):ax(n,Z,z);ax(n,ruhedir('head',X),x)
    ax('head',ruhedir('head',Y),4)
    # Beine: Füße flach, Knie offen; die Füße stehen in den Lücken zwischen Flaschen, Kapseln und Jeans
    for s,a,b_,c in(('.L',(.20,-1,-.02),(.054,.05,-1),(.276,-.96,-.10)),('.R',(-.34,-1,-.04),(.145,.16,-1),(.22,-.97,-.10))):
        aim('upperleg01'+s,a);aim('upperleg02'+s,a);aim('lowerleg01'+s,b_);aim('lowerleg02'+s,b_)
        v=Vector(c).normalized();f0=(P['foot'+s].tail-P['foot'+s].head).normalized();tief=math.asin(-f0.z);soll=Vector((v.x,v.y,-.52)).normalized();aim('foot'+s,soll)
    # linker Arm: unter der Decke, hält sie vor der Brust zusammen
    aim('shoulder01.L',(P['shoulder01.L'].tail-P['shoulder01.L'].head).normalized()*.55+Vector((.35,-.35,-.85)).normalized()*.45)
    B_=P['root'].head.copy();arm_ik('.L',B_+Vector((.02,-.31,.17)),Vector((.75,.25,-.6)));hand('.L',Vector((-.72,-.55,.42)).normalized(),Vector((.2,.5,-.8)).normalized())
    kruemme('.L',((38,52,30),(42,55,32),(46,55,32),(48,55,30)),(0,0,0,0),((12,0),(18,0),(20,0)))
    # rechter Arm: der Ellenbogen steht auf dem Knie, der Unterarm steil, die Hand zeigt nach oben (im Bild etwa 1 Uhr). Zuerst die Hand formen: danach ist sie starr und wird als Ganzes geführt
    H=form(t);handform(H);f=ruhedir('head',Vector((0,-1,0)));M=ruhepunkt('head',MUND_RUHE);r,q=RAUM@BR,RAUM@BT
    aim('shoulder01.R',(P['shoulder01.R'].tail-P['shoulder01.R'].head).normalized()*.55+Vector((-.5,-.35,-.6)).normalized()*.45)
    S=P['upperarm01.R'].head.copy();E=S+(P['lowerleg01.R'].head+RAUM@ELLE-S).normalized()*(P['lowerarm01.R'].head-S).length
    zi=lambda g,h,i:.42*math.sin(6.283*1.15*t+g)+.33*math.sin(6.283*1.9*t+h)+.25*math.sin(6.283*2.7*t+i) # Zittern: müde Hand, 1 bis 2 mm an der Glut, dazu das Mitatmen des Unterarms
    v=(Z+r*math.tan(math.radians(ARM['neig']-.5*zug+.5*aus+.10*zi(4,1,5)))+q*math.tan(math.radians(ARM['tief']+.4*zug))).normalized();a=math.radians(ARM['roll']);n=q*math.sin(a)-r*math.cos(a);n=(n-v*n.dot(v)).normalized() # n: Handfläche zum Gesicht, etwas nach vorn gedreht
    k=n.cross(v);w=ARM['knick']+1.5*ss(.3,4.8,t)+.32*zi(0,2,3);d=drehe(v,k,w);n=drehe(n,k,w);d=drehe(d,n,ARM['kante']+.28*zi(1,5,2))
    arm_ik('.R',E+v*(P['wrist.R'].head-P['lowerarm01.R'].head).length,E-S);hand('.R',d,n);g,c,_e=griff(H);KIPPE[round(t,4)]=(g-c*GRIFF,c,M,f)
    R=Matrix.Rotation(math.radians(-90-DREH),4,'Z');h=(P['upperleg01.L'].head+P['upperleg01.R'].head)/2;return Matrix.Translation(ORT)@R@Matrix.Translation(-h)
def zieht(ruhe,g):                # der freie rechte Unterarm zieht weder Haare noch Decke mit
    return ~((ruhe[:,0]<-.33)&(ruhe[:,2]>.7))
TS=sorted([round(.1*i,2) for i in range(51)]+[round(KLOPF+d_,2) for d_ in(-.2,-.1,0,.1,.2)]) # Stellungen alle 0,1 s, beim Abklopfen doppelt so dicht. Bis 5 s: Einstellung 42 läuft im Film auch von 3,2 bis 4,94 s
if 'BLENDER_PROBE' not in globals():
    schreibe('data/sitz',lambda i:haltung(TS[round(i)]),0,len(TS)-1,1,TS.index(2.),zieht)
    with open('data/sitz/bewegung.bin','r+b') as f_:f_.seek(12);f_.write(np.array(TS,np.float32).tobytes()) # schreibe() zählt nur durch, hier stehen die echten Zeiten
    with open('data/sitz/punkte.bin','wb') as f_:
        f_.write(struct.pack('<I',len(TS)))
        for t in TS:R=haltung(t);R3=R.to_3x3();a,c,m_,f=KIPPE[round(t,4)];f_.write(struct.pack('<13f',t,*(R@a),*(R3@c),*(R@m_),*(R3@f)))
