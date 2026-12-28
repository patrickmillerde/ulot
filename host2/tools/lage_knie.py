# Einstellungen 51 und 52 „knie“: Rückenlage, das linke Knie steht unter der Decke hoch, beide Hände liegen auf dem Gesicht.
# Aufruf: /Applications/Blender.app/Contents/MacOS/Blender -b --python tools/lage_knie.py      schreibt data/knie/{koerper,bewegung,lider,kopf}.bin
# Baut auf tools/lage_seite.py auf (gleiches Skelett, gleiche Hilfen). GROB=1 rechnet nur wenige Stellungen zum Ansehen.
KNIE_NUR_HILFEN=globals().get('KNIE_NUR_HILFEN',False)
VORSCHAU=True
if 'fingerdreh' not in globals():exec(open('tools/lage_seite.py').read())
RR_RUECKEN=Mx(((1,0,0),(0,0,1),(0,-1,0)))          # Ruhelage -> Raum in Rückenlage: Kopf nach +y, Gesicht nach +z, linke Seite nach +x
OBEN={s:(RH["lowerleg01"+s]-RH["upperleg01"+s]).length for s in(".L",".R")};UNTEN={s:(RH["foot"+s]-RH["lowerleg01"+s]).length for s in(".L",".R")}
def bein_ik(s,S,A,pol):          # Hüfte, Knöchel, Richtung des Knies -> Kniepunkt
    a,c=OBEN[s],UNTEN[s];d=A-S;L=min(d.length,(a+c)*.998);d.normalize();x=(a*a-c*c+L*L)/(2*L);h=math.sqrt(max(0,a*a-x*x));q=(pol-d*pol.dot(d)).normalized();return S+d*x+q*h,S+d*L
def stelle(W,setzen=True):       # wie in lage_seite.py, dazu Beine über Knöchel und Kniepol (W['bein']) und feste Raumlagen (W['fest'])
    D={};H={};E={};R0=W['rr']
    for n in REIHE:
        e=ELT[n]
        if e is None:D[n]=R0@W['becken'];H[n]=W['ort'].copy()
        else:
            Dp=D[e];H[n]=H[e]+Dp@(RH[n]-RH[e]);D[n]=Dp
            if n in W['dreh']:
                for a,g in W['dreh'][n]:D[n]=D[n]@dreh(a,g)
            if n in W.get('raum',{}):D[n]=dreh(*W['raum'][n])@D[n]
            s=n[-2:];k=n[:-2]
            if s in W['arm']:
                A=W['arm'][s]
                if k=='upperarm01':
                    B,Wr=arm_ik(s,H[n],A['ort'],A['pol']);u=B-H[n];f=Wr-B;E[s]=(B,Wr);u0=RH['lowerarm01'+s]-RH[n];f0=RH['wrist'+s]-RH['lowerarm01'+s]
                    A['Dh']=A['dreh'](H[n]) if callable(A['dreh']) else A['dreh'];A['Do']=rahmen(u,u.cross(f))@rahmen(u0,u0.cross(f0)).transposed();A['Du']=rahmen(f,u.cross(f))@rahmen(f0,u0.cross(f0)).transposed()
                    sw=(Dp@u0).rotation_difference(u).to_matrix()@Dp;D[n]=halb(sw,A['Do'],A.get('roll',.45))
                elif k=='upperarm02':D[n]=A['Do']
                elif k in('lowerarm01','lowerarm02'):
                    f0=(RH['wrist'+s]-RH['lowerarm01'+s]).normalized();f=A['Du']@f0;hd=(A['Dh']@f0).rotation_difference(f).to_matrix()@A['Dh'];D[n]=halb(A['Du'],hd,.22 if k=='lowerarm01' else .72)
                elif k=='wrist':D[n]=A['Dh']
            if s in W.get('bein',{}):
                A=W['bein'][s]
                if k=='upperleg01':
                    B,An=bein_ik(s,H[n],A['ort'],A['pol']);u=B-H[n];f=An-B;E['b'+s]=(B,An);u0=RH['lowerleg01'+s]-RH[n];f0=RH['foot'+s]-RH['lowerleg01'+s];q0=Ve((1,0,0));q=u.cross(f).normalized()
                    if q.dot(Dp@q0)<0:q=-q
                    A['Do']=rahmen(u,q)@rahmen(u0,q0).transposed();A['Du']=rahmen(f,q)@rahmen(f0,q0).transposed();sw=(Dp@u0).rotation_difference(u).to_matrix()@Dp;D[n]=halb(sw,A['Do'],.45)
                elif k=='upperleg02':D[n]=A['Do']
                elif k in('lowerleg01','lowerleg02'):D[n]=A['Du']
                elif k=='foot' and 'dreh' in A:D[n]=A['dreh']
    W['H']=H;W['D']=D;W['E']=E
    if not setzen:return
    G=Mx.Translation(W['ort'])@R0.to_4x4()@Mx.Translation(-RH['root']);GI=R0.transposed()
    for n in REIHE:
        e=ELT[n];Dp=(GI@D[e]) if e else Mx.Identity(3);Dn=GI@D[n];P[n].matrix_basis=(RM[n].transposed()@Dp.transposed()@Dn@RM[n]).to_4x4()
    return G
def sammler():                   # sammelt Drehungen je Knochen
    d={}
    def zu(n,x,g):d.setdefault(n,[]).append((x,g))
    return d,zu
def kopfpunkt(W,p):return W['H']['head']+W['D']['head']@(Ve(p)-RH['head'])      # Punkt der Ruhelage am Kopf -> Raum
def kopfdreh(W,v):return W['D']['head']@Ve(v)
def kopfbahn(ziel,TE,DT,TB):     # Kopf gegenüber der Grundhaltung, zeilenweise 3x4 je Zeitschritt: treibt das Kissen
    def kopf(t):
        W=haltung_w(t);stelle(W,False);M=W['D']['head'].to_4x4();M.translation=W['H']['head'];return M
    K0=kopf(TB).inverted();n=round(TE/DT)+1
    with open(ziel+'/kopf.bin','wb') as f:
        f.write(struct.pack('<If',n,TE/(n-1)))
        for i in range(n):M=kopf(TE*i/(n-1))@K0;f.write(struct.pack('<12f',*[M[z][s_] for z in range(3) for s_ in range(4)]))
# Atem in der Haut: Brust und Bauch heben sich, das Skelett allein kann das nicht. HUB (m Brust, m Bauch) setzt haltung(t), _netz legt es auf die fertige Fläche
HUB=[0.,0.,0.]
_ru=np.array([m2.vertices[i].co[:] for i in ORD],np.float32) if 0 else np.frombuffer(open(os.path.join(_t,'k.bin'),'rb').read(),np.float32,NV*3,os.path.getsize(os.path.join(_t,'k.bin'))-NV*12).reshape(-1,3)
_vo=np.clip((.015-_ru[:,1])/.05,0,1);_brust=(np.exp(-(_ru[:,0]/.135)**4-((_ru[:,2]-1.345)/.125)**2)*_vo)[:,None].astype(np.float32);_bauch=(np.exp(-(_ru[:,0]/.120)**4-((_ru[:,2]-1.135)/.090)**2)*_vo)[:,None].astype(np.float32)
_flanke=(np.exp(-((_ru[:,2]-1.29)/.14)**2)*(np.abs(_ru[:,0])<.19)*np.clip(np.abs(_ru[:,0])/.09-.4,0,1))[:,None].astype(np.float32)
if '_netz_starr' not in globals():_netz_starr=_netz
def _netz(R):
    p,n=_netz_starr(R);return p+n*(_brust*HUB[0]+_bauch*HUB[1]+_flanke*HUB[2]),n
# ---- Einstellungen 51/52
BX,HUEFTE=0.,.985
def atem_k(t):return spur(t,(-1,0),(1.75,1),(2.3,.96),(3.5,.35),(5.6,-.35),(6.3,-.3))       # ein langer Zug, dann alles hinaus
def schub(t):return spur(t,(0,0),(1.9,0),(3.35,1),(3.75,1),(5.7,.06),(6.2,0))              # Hände: 0 auf den Augen, 1 im Haar
def druck(t):return spur(t,(0,.25),(.9,1),(1.75,.95),(2.3,.1),(4.6,0),(6,.15))
def pendel(t):return 3*math.sin(t*1.05-.4)+.7*math.sin(t*2.3+1)
def rumpf_k(t):
    a=atem_k(t);s=schub(t);d,zu=sammler()
    for n,g in(("spine05",2.5),("spine04",2),("spine03",1.5-.6*a),("spine02",.5-1.0*a),("spine01",1-.6*a)):zu(n,X,g)
    for n,y,z in(("spine05",1,1.5),("spine04",1.5,1.5),("spine03",1,.5),("spine02",0,-1),("spine01",-1,-1.5)):zu(n,Y,y);zu(n,Z,z)
    for n,g in(("neck01",4),("neck02",7),("neck03",6),("head",3)):zu(n,X,g)
    for n,w in(("neck02",.2),("neck03",.25),("head",.55)):zu(n,X,-5*s*w-1.0*druck(t)*w)
    zu("neck02",Z,2);zu("head",Z,3);zu("head",Y,-2)
    for s_,v in((".L",1),(".R",-1)):
        zu("clavicle"+s_,Y,-v*(9+2*a+4*s));zu("clavicle"+s_,Z,-v*10);zu("shoulder01"+s_,Z,-v*12);zu("shoulder01"+s_,Y,-v*6)
    return d
# ---- Hände auf dem Gesicht, gegen die echte Haut gelöst (6 mm Luft für die Strickmaske, linke Hand liegt halb auf der rechten).
# Je Hand und Weg nach oben (m), im Rahmen des Kopfes: Handgelenk x y z; Finger nach innen, zum Hinterkopf, Kippung; Beugung Grundgelenk 2-5, Mittelgelenk 2-5, Spreizung 2-5; Daumen (5); Ellenbogen nach außen
GRIFF_K={
    ('R',0.000):(-0.0565,-0.1920,1.6744,22.3,4.1,-8.6,14.9,13.9,12.4,6.0,6.5,12.5,11.3,5.1,17.5,-1.9,-8.4,-16.6,1.8,-3.4,1.6,7.7,8.1,7.9),
    ('L',0.000):(0.0455,-0.2186,1.6889,22.6,3.2,-13.7,19.7,15.2,16.8,12.7,8.4,21.8,20.3,12.1,-17.4,1.4,8.1,16.5,-0.7,-6.1,0.9,2.9,9.0,17.5),
    ('R',0.015):(-0.0554,-0.1960,1.6886,22.4,8.9,-11.8,16.5,14.7,13.9,8.7,8.0,15.0,12.7,6.6,17.4,-1.9,-8.2,-16.7,3.6,-7.8,-3.9,8.7,11.0,11.5),
    ('L',0.015):(0.0447,-0.2229,1.7018,22.5,7.3,-14.4,20.7,15.9,15.8,12.3,9.4,21.0,21.4,13.3,-17.5,1.4,7.6,16.5,0.7,-2.7,3.2,0.9,7.7,18.8),
    ('R',0.030):(-0.0535,-0.2005,1.7036,22.8,14.8,-14.7,18.3,15.9,15.4,11.4,7.0,15.1,13.3,6.5,17.4,-1.7,-8.2,-16.7,5.0,-8.2,-6.1,8.0,10.2,13.3),
    ('L',0.030):(0.0423,-0.2300,1.7168,24.1,14.0,-14.9,19.3,16.2,15.3,11.8,8.1,18.6,22.0,14.4,-17.6,0.9,7.5,16.6,0.3,0.8,2.9,1.9,7.7,20.1),
    ('R',0.045):(-0.0535,-0.2012,1.7188,22.4,20.3,-18.1,19.0,16.0,15.3,11.4,8.4,17.3,15.5,8.4,17.4,-1.7,-8.0,-16.7,3.9,-10.3,-6.2,11.3,10.7,14.7),
    ('L',0.045):(0.0418,-0.2279,1.7290,24.8,15.6,-17.2,21.3,16.8,17.2,14.6,9.0,20.2,21.9,13.8,-17.5,0.9,6.8,16.4,2.6,1.0,4.0,3.6,7.6,22.2),
}
def griff_k(s,t):
    w=schub(t)*.045;x=[spur(w,*[(k[1],GRIFF_K[k][i]) for k in sorted(GRIFF_K) if k[0]==s]) for i in range(24)];d=druck(t)
    for i in range(6,10):x[i]-=2.2*d
    for i in range(10,14):x[i]+=3.6*d
    x[23]+=2.5*d*(1 if s=='R' else .6);return x
def handlage(v,phi,nick,roll):   # Rahmen der Hand am Kopf (Fingerrichtung, Handfläche); v +1 links
    F=Ve((-v*math.sin(phi),0,math.cos(phi)));T=Ve((v*math.cos(phi),0,math.sin(phi)));N=Ve((0,1,0));F2=F*math.cos(nick)+N*math.sin(nick);N2=N*math.cos(nick)-F*math.sin(nick);return F2,N2*math.cos(roll)+T*math.sin(roll)
def ellpol(v,S,o,pol):           # Richtung des Ellenbogens: Drehung um die Achse Schulter-Hand, 0 vom Bett weg, + nach außen
    d=(o-S).normalized();a=Ve((0,-1,0));a=(a-d*a.dot(d)).normalized();c=Ve((v,0,0));c=(c-d*c.dot(d)-a*c.dot(a)).normalized();return a*math.cos(pol)+c*math.sin(pol)
def haltung_w(t):
    W={'rr':RR_RUECKEN,'becken':dreh(X,-3)@dreh(Z,-2),'ort':Ve((BX,HUEFTE,-.013)),'dreh':rumpf_k(t),'arm':{},'bein':{},'raum':{}}
    p=math.radians(pendel(t))
    W['bein']['.L']=dict(ort=Ve((BX+.155,.600,.052)),pol=Ve((math.sin(p+.10),0,math.cos(p+.10))),dreh=dreh(Z,-10)@dreh(X,4))
    W['bein']['.R']=dict(ort=Ve((BX-.215,.150,.026)),pol=Ve((-.55,0,.85)),dreh=dreh(Y,-38)@RR_RUECKEN@dreh(X,46))      # der Fuß fällt unter dem Gewicht der Decke nach außen und streckt sich
    x={s:griff_k(s,t) for s in 'RL'}
    for s in 'RL':
        q=x[s];W['dreh'].update(fingerdreh('.'+s,tuple((q[6+i],q[10+i],max(0,q[10+i])*.62+2) for i in range(4)),tuple(q[14:18]),daumen=(tuple(q[18:21]),q[21],q[22])))
    stelle(W,False);M=W['D']['head'];MT=M.transposed()
    for s,v in(('L',1),('R',-1)):
        q=x[s];o=Ve(q[:3]);F,N=handlage(v,*[math.radians(g) for g in q[3:6]]);S=MT@(W['H']['upperarm01.'+s]-W['H']['head'])+RH['head']
        W['arm']['.'+s]=dict(ort=kopfpunkt(W,o),pol=M@ellpol(v,S,o,math.radians(q[23])),dreh=handdreh('.'+s,M@F,M@N))
    return W
def haltung(t):
    a=atem_k(t);HUB[:]=[.0085*a,.0100*a+.002*(1-a),.004*a];return stelle(haltung_w(t))
TB,DT,TE=2.6,.16,6.08
def zieht(ruhe,g):return g[:,1]>9        # Decke und Kissen rechnet src/lage_knie.cpp selbst, nichts wird vom Feld gezogen
if not KNIE_NUR_HILFEN:
    if os.environ.get('GROB'):DT=1.52
    schreibe('data/knie',haltung,0,TE,DT,tb=TB,zieht=zieht);kopfbahn('data/knie',TE,.08,TB)
