# Einstellungen 55 und 56 „gebrochen“: der Morgen danach. Er sitzt auf den Dielen an der Bettkante (Fensterseite), Stirn auf den Knien, ein Arm um die Schienbeine, die linke Hand am Hinterkopf, und weint.
# Aufruf: /Applications/Blender.app/Contents/MacOS/Blender -b --python tools/lage_gebrochen.py      schreibt data/gebrochen/{koerper,bewegung,lider}.bin und er.bin (Skelett für die Hose, siehe src/lage_gebrochen.cpp)
# PROBE=<Ordner> rechnet nur Vorschaubilder und misst Abstände. Hilfen (Beine und Arme über Zielpunkte) aus tools/lage_knie.py.
KNIE_NUR_HILFEN=True
exec(open('tools/lage_knie.py').read())
BO=-.5
RR_SITZ=dreh(Z,1)@Mx(((0,1,0),(-1,0,0),(0,0,1)))       # Ruhelage -> Raum: Gesicht zum Fenster (-x), linke Seite nach -y (zur Kamera 55), Kopf oben
ORT=Ve((-1.022,.78))                                     # Beckenwurzel im Raum
SOHLE=RH['foot.L'].z                                      # Knöchel über der Sohle
# ---- Weinen: einzelne Stöße, unregelmäßig. (Zeit, Stärke)
SCHL=((.28,.75),(.56,1.),(.92,.55),(2.62,1.),(2.86,.6),(3.05,.85),(3.60,.45),(4.86,.55),(5.12,.8))
def stoss(u):                    # ein Schluchzer: 0,13 s hinauf, dann weich zurück
    if u<=0:return 0.
    a=.13;return (u/a)**2*math.exp(2-2*u/a)*(1-.20*math.exp(-((u-.27)/.07)**2))
def schluchz(t,vor=0):return sum(k*stoss(t-z+vor) for z,k in SCHL)
def luft(t):                     # Füllung der Lunge: nach den ersten Stößen leer, dann ein tiefer, zittriger Zug, in Stößen wieder hinaus
    zit=glatt(1.30,1.55,t)*(1-glatt(2.25,2.5,t))
    return spur(t,(-1,.15),(0,.25),(.3,.1),(1.12,-.25),(2.30,1.),(2.55,.95),(3.25,.25),(4.0,.0),(4.70,-.45),(5.3,-.35),(6.3,.45))+zit*(.075*math.sin(6.283*5.1*t+.6)+.045*math.sin(6.283*7.7*t))
def sinken(t):return spur(t,(0,0),(3.85,0),(4.18,.55),(4.62,1.),(5.2,.96),(6.3,1.02))
def zehen(t):return spur(t,(0,0),(3.95,0),(4.22,.8),(4.55,1.),(5.3,.75),(6.2,.35))
FORM=dict(becken=39,spine=(9,13,17,18,16),neck=(14.5,14.5,14.5),head=11)
def rumpf(t):
    a=luft(t);q=schluchz(t);k=schluchz(t,-.045);s=sinken(t);d,zu=sammler()
    for n,g,l,o,m in zip(("spine05","spine04","spine03","spine02","spine01"),FORM['spine'],(.2,.7,1.5,1.7,1.0),(.2,.5,1.0,1.1,.7),(.4,.7,.7,.6,.3)):zu(n,X,g-l*a+o*q+m*s)
    for n,y,z in(("spine05",0,0),("spine04",-.8,.6),("spine03",-.8,1.2),("spine02",-.4,1.5),("spine01",0,1.2)):zu(n,Y,y);zu(n,Z,z)
    for n,g,l in(("neck01",FORM['neck'][0],2.0),("neck02",FORM['neck'][1],2.0),("neck03",FORM['neck'][2],1.6),("head",FORM['head'],1.2)):zu(n,X,g+l*a-.55*k*l+.4*s)     # Kopf bleibt liegen, wenn der Rücken sich hebt, und nickt den Stößen nach
    zu("neck02",Z,-2);zu("head",Z,-3);zu("head",Y,2.5)
    for s_,v in((".L",1),(".R",-1)):
        hoch=(3 if v>0 else 1)+2.4*a+3.2*q*(1 if v<0 else .85)-1.6*s;vorn=20 if v>0 else 14
        zu("clavicle"+s_,Y,-v*hoch);zu("clavicle"+s_,Z,-v*vorn);zu("shoulder01"+s_,Z,-v*vorn*.7);zu("shoulder01"+s_,Y,-v*hoch*.6)
    return d
HAND_L=dict(beuge=((14,20,10),(16,23,12),(18,25,13),(21,27,14)),spreiz=(-15,1.5,12,21),daumen=((-5,-12,0),12,14))      # flach auf der Haube, Finger aneinander
HAND_R=dict(beuge=((24,34,18),(27,38,20),(30,42,22),(34,44,24)),spreiz=(15,-2,-12,-20),daumen=((6,-16,0),14,18))
FUSS={'.L':Ve((-1.612,.678)),'.R':Ve((-1.582,.888))}
# Hände über ihren Berührpunkt: c auf der Haut, F Fingerrichtung, N Handfläche, luft Abstand (Strickhaube, Jeans)
_kopf_i=np.nonzero((_ru[:,2]>1.55)&(np.abs(_ru[:,0])<.095))[0];_kopf_m=np.array((0,-.03,1.70),np.float32)
def schaedel(d):                 # Punkt des Kopfes in Richtung d von der Mitte aus, in der Ruhelage
    d=np.array(d,np.float32);d/=np.linalg.norm(d);q=_ru[_kopf_i]-_kopf_m;l=q@d;w=np.linalg.norm(q-l[:,None]*d,axis=1);k=(w<.012)&(l>0);return Ve([float(x) for x in _kopf_m+d*l[k].max()])
def auflage(s_,c,F,N,luft_,vor=.085):
    D=handdreh(s_,F,N);M=D@HR[s_];return c-M@Ve((vor,0,.020+luft_)),D
KOPFHAND=dict(d=(.10,.80,.62),F=(-.42,.42,-.80),pol=(-.62,-.75,-.30),luft=.012)
SCHIEN=dict(c=(-1.512,.680,-.215),F=(-.02,-1,-.12),N=(.80,-.05,-.58),pol=(-.30,1,.20),luft=.012)
# Finger anlegen: jedes Glied beugt sich, bis es mit Luft auf der Fläche liegt (Kopf oder Schienbein), die Finger liegen seitlich aneinander
from mathutils.kdtree import KDTree
def anlegen(s_,o,D,pkt,nor,luft_,H):
    k=KDTree(len(pkt))
    for i,q in enumerate(pkt):k.insert(q,i)
    k.balance()
    def ab(q):c,i,d=k.find(q);return (q-c).dot(Ve(nor[i].tolist()))
    def kette(f,be,sp):
        fd=fingerdreh(s_,tuple(be if j==f-2 else (0,0,0) for j in range(4)),tuple(sp if j==f-2 else 0 for j in range(4)));h=o+D@(RH['finger%d-1%s'%(f,s_)]-RH['wrist'+s_]);M=D;out=[]
        for j in(1,2,3):
            n='finger%d-%d%s'%(f,j,s_)
            for a,g in fd[n]:M=M@dreh(a,g)
            e=h+M@(RE[n]-RH[n]);out.append((h.copy(),e.copy()));h=e
        return out
    R_=(.0072,.0064,.0058);be=[list(x) for x in H['beuge']];sp=list(H['spreiz']);dick=(.0163,.0160,.0146)
    for runde in range(3):
        for f in(3,2,4,5):
            def tief(g):         # der ganze Finger rollt sich, bis ein Glied aufliegt; danach legen sich Mittel- und Endglied nach
                return min(ab(a.lerp(e,u))-R_[j]-luft_ for j,(a,e) in enumerate(kette(f,g,sp[f-2])) for u in(.5,.75,1.))
            def suche(mach,lo,hi):
                for _i in range(13):
                    m=(lo+hi)/2
                    if tief(mach(m))>0:lo=m
                    else:hi=m
                return lo
            c=suche(lambda c:(c,c*1.1,c*.6),-12,60);be[f-2]=[c,c*1.1,c*.6];b_=be[f-2];b_[1]=suche(lambda g:(b_[0],g,b_[2]),b_[1],b_[1]+25);b_[2]=suche(lambda g:(b_[0],b_[1],g),b_[2],b_[2]+25)
            if f!=3:         # seitlich an den Nachbarn
                g_=f+1 if f==2 else f-1;K_=kette(g_,be[g_-2],sp[g_-2]);vz=(1 if f>3 else -1)*(1 if s_=='.L' else -1)
                def weit(g):
                    A=kette(f,be[f-2],g);return min((A[1][1]-(K_[1][0].lerp(K_[1][1],u))).length for u in(.4,.7,1.,1.) ) if f in(2,5) else (A[1][1]-K_[1][1]).length
                best=min((abs(weit(sp[f-2]+q)-dick[0 if f==2 else f-3]),q) for q in [x*.5 for x in range(-24,25)]);sp[f-2]=min(30,max(-30,sp[f-2]+best[1]))
    return dict(beuge=tuple(tuple(x) for x in be),spreiz=tuple(sp),daumen=H['daumen'])
def haltung_w(t):
    a=luft(t);q=schluchz(t);s=sinken(t);z_=zehen(t)
    W={'rr':RR_SITZ,'becken':dreh(X,-FORM['becken']-2.2*s)@dreh(Z,1),'ort':Ve((ORT.x+.004*s,ORT.y,BO+HOCH-.002*s)),'dreh':rumpf(t),'arm':{},'bein':{},'raum':{}}
    for s_,v in((".L",1),(".R",-1)):
        W['bein'][s_]=dict(ort=Ve((*FUSS[s_],BO+SOHLE+.001)),pol=Ve((-.30,(.02-.06*s if v>0 else -.05),1)),dreh=dreh(Z,v*-6)@RR_SITZ)
    W['dreh'].update(fingerdreh('.L',**HAND_L));W['dreh'].update(fingerdreh('.R',**HAND_R))
    for n in P.keys():
        if n.startswith('toe') and n.endswith('.L'):
            g=int(n.split('-')[1][0]);W['dreh'][n]=[(X,(-10*z_ if g==1 else 26*z_))]
    stelle(W,False);M=W['D']['head'];K=KOPFHAND;c=schaedel(K['d']);N=-(c-Ve(_kopf_m.tolist())).normalized();o,D=auflage('.L',kopfpunkt(W,c),M@Ve(K['F']),M@N,K['luft']);W['arm']['.L']=dict(ort=o,pol=Ve(K['pol']),dreh=D)
    K=SCHIEN;o,D=auflage('.R',Ve(K['c'])+Ve((0,0,.004*q-.004*s)),Ve(K['F']),Ve(K['N']),K['luft']);W['arm']['.R']=dict(ort=o,pol=Ve(K['pol']),dreh=D)
    return W
HOCH=.028
def haende():                   # einmal lösen: linke Hand in der Ruhelage des Kopfes, rechte gegen die Beine bei t=0
    global HAND_L,HAND_R
    K=KOPFHAND;c=schaedel(K['d']);N=-(c-Ve(_kopf_m.tolist())).normalized();o,D=auflage('.L',c,Ve(K['F']),N,K['luft']);kn=_rn[_kopf_i];HAND_L=anlegen('.L',o,D,_ru[_kopf_i].tolist(),kn,K['luft']-.001,HAND_L)
    R=haltung(0);p,n=_netz_atem(R);i=np.nonzero((_ru[:,2]<.62)&(_ru[:,2]>.10))[0][::2];K=SCHIEN;o,D=auflage('.R',Ve(K['c']),Ve(K['F']),Ve(K['N']),K['luft']);HAND_R=anlegen('.R',o,D,p[i].tolist(),n[i],K['luft']-.001,HAND_R)
    print('HAND_L',HAND_L);print('HAND_R',HAND_R)
def haltung(t):
    a=luft(t);q=schluchz(t);HUB[:]=[.004*a,.003*a-.003*q,.0065*a-.0030*q];return stelle(haltung_w(t))
frei();_p0,_rn=_netz_starr(Mx.Identity(4))
_hose=np.clip((1.055-_ru[:,2])/.02,0,1)*np.clip((_ru[:,2]-.10)/.02,0,1)*(np.abs(_ru[:,0])<.27)*(~((np.abs(_ru[:,0])>.20)&(_ru[:,2]>.72)));_hose=_hose[:,None].astype(np.float32)
_netz_atem=_netz
def _netz(R):                    # unter der Hose zieht sich die Haut 5 mm zurück, damit sie an Knie und Leiste nie durchsticht
    p,n=_netz_atem(R);return p-n*(.005*_hose),n
haende()
def messen(t):
    R=haltung(t);p,n=_netz(R);r=_ru;o={}
    ges=(r[:,2]<1.05)&(r[:,2]>.70)&(np.abs(r[:,0])<.2);fu=(r[:,2]<.08);kopf=(r[:,2]>1.52)&(np.abs(r[:,0])<.12);o['Gesäß']=p[ges][:,2].min()-BO;o['Fuß']=p[fu][:,2].min()-BO
    ru=(r[:,2]>.85)&(r[:,2]<1.5)&(np.abs(r[:,0])<.2);o['Rücken x']=p[ru][:,0].max();sch=(r[:,2]>1.35)&(r[:,2]<1.5)&(np.abs(r[:,0])<.2);o['Schulter z']=p[sch][:,2].max();o['Kopf']=(p[kopf].min(0).round(3).tolist(),p[kopf].max(0).round(3).tolist())
    # Abstände zwischen Körperteilen (kleinste, negativ = drin), über den nächsten Punkt mit Normale
    from mathutils.kdtree import KDTree
    knie=(r[:,2]>.35)&(r[:,2]<.80)&(np.abs(r[:,0])<.22);schien=(r[:,2]<.50)&(r[:,2]>.10);bauch=(r[:,2]>1.02)&(r[:,2]<1.45)&(np.abs(r[:,0])<.17)&(r[:,1]<0);x=np.abs(r[:,0])
    # Arme über die Ruhelage der Knochen: Abstand zur Strecke
    def nahe(a,b_,rad):
        a=np.array(a);b_=np.array(b_);d=b_-a;u=np.clip(((r-a)@d)/(d@d),0,1);return np.linalg.norm(r-(a+u[:,None]*d),axis=1)<rad
    ha={s_:nahe(RH['wrist'+s_],RE['finger3-3'+s_],.075) for s_ in('.L','.R')};ua={s_:nahe(RH['lowerarm01'+s_],RH['wrist'+s_],.06)&~ha[s_] for s_ in('.L','.R')};oa={s_:nahe(RH['upperarm02'+s_],RH['lowerarm01'+s_],.06) for s_ in('.L','.R')}
    def ab(A,B,name):
        ia=np.nonzero(A)[0][::7];ib=np.nonzero(B)[0][::3];k=KDTree(len(ib))
        for j,i in enumerate(ib):k.insert(p[i],j)
        k.balance();m=9;wo=None
        for i in ia:
            c,j,d=k.find(p[i]);v=p[i]-p[ib[j]];e=float(v@n[ib[j]]);e=d if e>0 else -min(d,abs(e))
            if e<m and d<.05 or m==9:m=min(m,e);wo=p[i].round(3).tolist()
        o[name]=(round(m*1000),wo)
    ab(kopf,knie,'Kopf/Knie');ab(ha['.L'],kopf,'HandL/Kopf');ab(ua['.L'],kopf,'UnterarmL/Kopf');ab(ua['.L'],knie,'UnterarmL/Bein');ab(oa['.L'],knie,'OberarmL/Bein');ab(oa['.R'],knie,'OberarmR/Bein');ab(ua['.R'],knie|schien,'UnterarmR/Bein');ab(ha['.R'],knie|schien,'HandR/Bein');ab(bauch,knie,'Bauch/Bein');ab(knie&(r[:,0]>0),knie&(r[:,0]<0),'Knie/Knie')
    W=haltung_w(t);stelle(W,False);o['Orte']={n:[round(q,3) for q in W['H'][n]] for n in('root','upperleg01.L','lowerleg01.L','lowerleg01.R','foot.L','spine01','neck01','head','upperarm01.L','lowerarm01.L','wrist.L','upperarm01.R','lowerarm01.R','wrist.R')};o['Stirn']=[round(q,3) for q in kopfpunkt(W,(0,-.135,1.735))];o['reich']={s_:round((W['arm'][s_]['ort']-W['H']['upperarm01'+s_]).length/(OBER[s_]+UNTER[s_]),2) for s_ in W['arm']}
    return R,o
if os.environ.get('PROBE'):
    zi=os.environ['PROBE'];sc=bpy.context.scene;cam=bpy.data.objects.new("c",bpy.data.cameras.new("c"));sc.collection.objects.link(cam);sc.camera=cam;r.hide_render=True;sc.render.engine='BLENDER_WORKBENCH';sc.display.shading.light='STUDIO';sc.display.shading.show_cavity=True;sc.render.resolution_x=560;sc.render.resolution_y=460
    def kiste(a,c):
        bpy.ops.mesh.primitive_cube_add(size=1,location=[(x+y)/2 for x,y in zip(a,c)]);q=bpy.context.object;q.scale=[y-x for x,y in zip(a,c)];return q
    K=[kiste((-.92,-.12,-.5),(.92,2.06,0)),kiste((-2,-2.4,-.52),(2.7,2.78,-.5))]
    bpy.context.view_layer.update();grund=[k.matrix_world.copy() for k in K]
    ans=[((-1.55,-1.25,-.02),(-1.18,.78,-.17),32),((-2.0+.02,1.9,.75),(-1.2,.78,-.1),36),((-.45,.55,.85),(-1.18,.78,-.05),40),((-2.6,.7,.1),(-1.2,.78,-.15),36),((-1.2,.779,2.2),(-1.2,.78,-.1),26),((-1.15,2.7,.0),(-1.18,.78,-.17),32)]
    for t in [float(x) for x in os.environ.get('ZEITEN','1').split(',')]:
        R,o=messen(t);print('MASS',t);[print('   ',k,v) for k,v in o.items()]
        RI=R.inverted()
        for k_,g_ in zip(K,grund):k_.matrix_world=RI@g_
        for k,(p_,q_,f_) in enumerate(ans):
            if os.environ.get('ANS') and str(k) not in os.environ['ANS']:continue
            p_=Ve(p_);q_=Ve(q_);cam.matrix_world=RI@Mx.Translation(p_)@(q_-p_).to_track_quat('-Z','Y').to_matrix().to_4x4();cam.data.angle=math.radians(f_);cam.data.clip_start=.02
            K[0].hide_render=k in(2,4) and False;sc.render.filepath='%s/p_%04d_%d.png'%(zi,round(t*100),k);bpy.ops.render.render(write_still=True)

def zeiten():                    # Stellungen: alle 0,04 s, wo er zuckt oder zittert, sonst gröber
    o=[0.];enge=[(z-.04,z+.34) for z,k in SCHL]+[(1.28,2.52)]
    while o[-1]<6.06:o.append(round(o[-1]+(.04 if any(a<=o[-1]<=b_ for a,b_ in enge) else .08),2))
    return o
def zieht(ruhe,g):return g[:,1]>9
def skelett(ziel,t0=-3.6,dt=.04): # für die Hose: er setzt sich aus dem Stand hin (bis -1,3 s), der Stoff kommt zur Ruhe, dann läuft die Folge
    sys.path.insert(0,os.path.abspath('tools'));import tanz
    B_=r.data.bones;namen=[x.name for x in B_];kb=b.data.shape_keys.key_blocks;a=np.empty(len(b.data.vertices)*3,np.float32);kb[0].data.foreach_get('co',a);g0=a.copy();m0=a.copy()
    for k in kb[1:]:
        if k.value:c=np.empty_like(a);k.data.foreach_get('co',c);m0+=(c-g0)*k.value
    NV0=struct.unpack('<4I',open('data/rave/leute.bin','rb').read(16))[1];N=int(round((6.08-t0)/dt))+1;W0=haltung_w(0);stelle(W0,False);RS=RR_SITZ
    L0={n:((W0['D'][ELT[n]].transposed() if ELT[n] else RS.transposed())@W0['D'][n]).to_quaternion() for n in REIHE};E0=Mx.Identity(3).to_quaternion()
    with open(ziel+'/er.bin','wb') as f:
        f.write(struct.pack('<2I2f',NV0,N,t0,dt));f.write(m0.reshape(-1,3)[:NV0].tobytes());f.write(np.array([[*x.head_local,*x.tail_local] for x in B_],np.float32).tobytes())
        for i in range(N):
            t=t0+i*dt
            if t>=0:W=haltung_w(t);stelle(W,False);D,H=W['D'],W['H']
            else:
                w=glatt(t0+.1,-1.3,t);D={};H={}
                for n in REIHE:
                    e=ELT[n];q=E0.slerp(L0[n],w).to_matrix()
                    if e is None:D[n]=RS@q;H[n]=Ve((0,0,0))
                    else:D[n]=D[e]@q;H[n]=H[e]+D[e]@(RH[n]-RH[e])
                fu=(H['foot.L']+H['foot.R'])/2;zu=(W0['H']['foot.L']+W0['H']['foot.R'])/2-fu;st=W0['H']['root']-H['root'];v=zu.lerp(st,glatt(.75,1,w));v.z=max(v.z,BO+HOCH if w>.999 else -9)
                if w>=1:v=st
                H={n:h+v for n,h in H.items()}
            f.write(tanz.quat([np.array(D[n]) for n in namen]).tobytes());f.write(np.array([[H[n].x,H[n].y,H[n].z-BO] for n in namen],np.float32).tobytes())
if not os.environ.get('PROBE'):
    ZS=zeiten();skelett('data/gebrochen')
    schreibe('data/gebrochen',lambda i:haltung(ZS[round(i)]),0,len(ZS)-1,1,tb=0,zieht=zieht)      # laufende Nummer, die echten Zeiten kommen danach in die Datei
    with open('data/gebrochen/bewegung.bin','r+b') as f:f.seek(12);f.write(np.array(ZS,np.float32).tobytes())
