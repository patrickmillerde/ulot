# Lage „maske“ (Einst. 49 bis 51): Er steht am Fenster, Sturmhaube auf, singt die ersten vier Zeilen der Strophe. x=0 liegt bei 21,64 s im Song.
# Aufruf: Blender -b --python tools/lage_maske.py          schreibt data/maske/{koerper,bewegung,lider,formen,mundraum}.bin
#   PROBE=ordner  nur Vorschaubilder einiger Stellungen     GROB=1 wenige Stellungen     NURFORMEN=1 nur Mundformen
import os
BLENDER_PROBE=True
exec(open('tools/lage_sitz.py').read())            # Hilfen: arm_ik, hand, kruemme, ruhepunkt, ss
SONG0=21.64;ENDE=10.72;BEAT=60/172.59;B0=.17132
def spur(t,*p):                                     # weicher Verlauf durch Stützpunkte (Zeit, Wert)
    if t<=p[0][0]:return p[0][1]
    for a,b_ in zip(p,p[1:]):
        if t<=b_[0]:return a[1]+(b_[1]-a[1])*ss(a[0],b_[0],t)
    return p[-1][1]
def schlag(t):return (t+SONG0-B0)/BEAT
def nick(t):                                        # Kopfnicken auf jeden zweiten Schlag: schnell hinunter, langsamer zurück
    s=schlag(t)-62;u=(s/2)%1.0;return math.exp(-((u if u<.62 else u-1)/.17)**2)
def wog(t):return math.sin(math.pi*(schlag(t)-62)/2) # Gewicht von einem Bein aufs andere, je vier Schläge
KRAFT=lambda t:spur(t,(0,.55),(1.7,.9),(2.6,.35),(3.1,.9),(5.2,.6),(5.8,1.05),(8.0,.7),(8.6,1.0),(10.0,1.25),(10.6,.6))
def finger(s,beuge,spreiz,daumen):   # wie kruemme, aber mit fester Beugeachse je Finger (sonst kippt sie bei der Faust); daumen: (herein, beugen, beugen Spitze)
    d,n=handachsen(s);sgn=1 if s=='.R' else -1
    for f in range(2,6):
        c=P['finger%d-1%s'%(f,s)];a=(c.tail-c.head).normalized().cross(n).normalized()
        for k in(1,2,3):ax('finger%d-%d%s'%(f,k,s),a,beuge[f-2][k-1])
        ax('finger%d-1%s'%(f,s),n,sgn*spreiz[f-2])
    q=d.cross(n).normalized()
    ax('finger1-1'+s,d,sgn*daumen[0]);ax('finger1-1'+s,q,daumen[0]*DQ)
    for k,g in((2,daumen[1]),(3,daumen[2])):ax('finger1-%d%s'%(k,s),n*math.cos(DA)+d*math.sin(DA)*sgn,sgn*g*DS)
DQ,DA,DS=.6,0,1;DAU=(-34,18,16)
def haltung(t):
    frei();n=nick(t)*KRAFT(t);w=wog(t);at=math.sin(t*1.9)
    vor=spur(t,(0,3),(1.6,4),(2.4,7),(3.2,3),(5.6,2),(8.2,5),(9.0,13),(10.0,14),(10.5,18))     # Oberkörper lehnt sich in die Kamera
    dre=spur(t,(0,5),(1.4,2),(2.3,-4),(3.4,8),(5.2,4),(6.0,-7),(7.6,-4),(8.7,2),(10.6,0))+2.6*w
    for k,g in(('spine05',.14),('spine04',.18),('spine03',.24),('spine02',.24),('spine01',.20)):ax(k,X,vor*g+n*1.0+at*.22);ax(k,Z,dre*g);ax(k,Y,(1.5*w+1.2)*g)
    hub=2.2*n+1.0*at
    for s,q in(('.L',1),('.R',-1)):ax('clavicle'+s,Y,q*(5+hub-(3.5 if s=='.R' else 0)*spur(t,(1.2,0),(1.8,1),(3.6,1),(4.3,0))));ax('clavicle'+s,Z,q*(-7))
    # Kopf: nickt, sucht die Kamera, schaut bei „chest“ auf die Hand, schüttelt sich bei „ain't slept“, kippt am Ende weg
    kx=spur(t,(0,-3),(1.5,-2),(2.05,11),(2.75,10),(3.2,-3),(5.0,1),(5.7,-5),(7.8,-1),(8.6,-6),(10.15,-4),(10.6,20))+7.5*n
    kz=spur(t,(0,-10),(.9,-3),(1.9,8),(2.6,8),(3.2,-6),(3.95,-10),(4.12,7),(4.35,-6),(4.7,3),(5.5,4),(6.2,9),(7.0,-6),(7.9,-3),(8.6,3),(9.5,-3),(10.6,2))+1.4*w
    ky=spur(t,(0,4),(1.8,-3),(3.2,3),(4.3,-2),(6.0,-6),(7.2,3),(8.6,-2),(9.6,4),(10.6,2))+1.2*w
    for k,g in(('neck01',.18),('neck02',.20),('neck03',.24),('head',.38)):ax(k,Z,kz*g);ax(k,ruhedir('head',X),kx*g+1.5);ax(k,ruhedir('head',Y),ky*g)
    ax('head',ruhedir('head',X),-3)
    # Beine stehen, tragen nur
    for s,q in(('.L',1),('.R',-1)):
        for k in('upperleg01','upperleg02'):aim(k+s,(q*.10,-.02,-1))
        for k in('lowerleg01','lowerleg02'):aim(k+s,(q*.05,.06,-1))
    # linker Arm hängt, die Hand steckt in der Hosentasche
    aim('shoulder01.L',(P['shoulder01.L'].tail-P['shoulder01.L'].head).normalized()*.6+Vector((.35,-.1,-.93)).normalized()*.4)
    arm_ik('.L',ruhepunkt('root',Vector((.235,-.05,.93))),Vector((.75,.9,-.1)));hand('.L',Vector((-.08,-.18,-.98)).normalized(),Vector((-.95,.1,.05)).normalized());kruemme('.L',((22,30,18),(26,34,20),(30,38,22),(34,40,24)),(0,0,0,0),((8,0),(12,0),(14,0)))
    # rechter Arm: hängt -> flach auf die Brust („in my chest“) -> hängt -> zwei Finger („Two little lovers“) -> hängt
    brust=ss(1.30,1.86,t)*(1-ss(3.55,4.25,t));zwei=ss(5.28,5.92,t)*(1-ss(7.35,8.05,t));tipp=.007*math.exp(-((t-2.02)/.05)**2)
    aim('shoulder01.R',(P['shoulder01.R'].tail-P['shoulder01.R'].head).normalized()*.6+(Vector((-.35,-.1,-.93)).normalized()*(1-.8*zwei-.5*brust)+Vector((-.75,-.62,.1)).normalized()*(.8*zwei+.5*brust))*.4)
    H0=ruhepunkt('root',Vector((-.285,-.03,.86)));d0=Vector((.05,-.20,-.98)).normalized();n0=Vector((.96,.22,.02)).normalized();p0=Vector((-.45,.95,-.1))
    f=ruhedir('spine01',Vector((0,-1,0)));r_=ruhedir('spine01',X);u=ruhedir('spine01',Z)
    H1=ruhepunkt('spine01',Vector((-.075,VORN-.040+tipp,1.318)));d1=(r_*.90+u*.40+f*.05).normalized();n1=(-f*.97+r_*.12-u*.05).normalized();p1=(-r_*.75-u*.65+f*.35).normalized()
    H2=ruhepunkt('spine01',Vector((-.235,VORN-.150-.012*nick(t),1.455)));d2=(u*.96+r_*.16+f*.14).normalized();n2=(f*.93-r_*.10-u*.12).normalized();p2=(-u*.92-r_*.45-f*.10).normalized()
    def misch3(a,b_,c,o):return (a*(1-brust-zwei)+b_*brust+c*zwei)+(o if o else Vector((0,0,0)))
    bg=brust*(1-brust)*4+zwei*(1-zwei)*4
    W_=misch3(H0,H1,H2,f*(.10*bg));d_=misch3(d0,d1,d2,f*(.55*bg)).normalized();nn=misch3(n0,n1,n2,-u*.15*bg).normalized();pol=misch3(p0,p1,p2,-r_*.35*bg).normalized()
    arm_ik('.R',W_,pol);hand('.R',d_,nn)
    lo=((20,28,16),(25,33,19),(30,37,21),(34,40,23));fl=((5,8,5),(6,9,5),(7,10,6),(9,12,7));zw=((-2,3,2),(0,4,2),(72,92,48),(74,92,48))
    bm=lambda i:tuple(lo[i][k]*(1-brust-zwei)+fl[i][k]*brust+zw[i][k]*zwei for k in range(3))
    finger('.R',tuple(bm(i) for i in range(4)),(6*zwei+3*brust,-7*zwei,-1.5*brust,-4*brust),(8+DAU[0]*zwei,12+DAU[1]*zwei,14+DAU[2]*zwei))
    # Raum: er steht zwischen Bett und Fenster, halb zum Licht gedreht
    R=Matrix.Rotation(math.radians(DREH_M),4,'Z');h=(P['upperleg01.L'].head+P['upperleg01.R'].head)/2;h=Vector((h.x,h.y,0));return Matrix.Translation(ORT_M+Vector((.012*w,0,-.006*nick(t))))@R@Matrix.Translation(-h)
ORT_M=Vector((-1.33,2.16,-.5));DREH_M=-14           # Gesicht nach -y, etwas zum Fenster (-x)
frei();_g=_netz(STEHEND)[0];VORN=float(_g[(abs(_g[:,0])<.05)&(abs(_g[:,2]-1.36)<.02)][:,1].min());print('BRUSTBEIN',VORN)
def zieht(ruhe,g):return np.zeros(len(ruhe),bool)
def formen():
    """Mundformen als Auslenkung der Haut in Ruhehaltung, dazu Lage der Zähne und die Zunge je Form."""
    frei();E_=os.path.join(D_,"expression","units","caucasian");kb=b.data.shape_keys.key_blocks
    N_=("open","retraction","pursing","protusion","compression","upward-retraction","depression-retraction","corner-puller")
    for n in N_:TargetService.load_target(b,os.path.join(E_,"mouth-"+n+".target.gz"),weight=0,name="F-"+n)
    kb=b.data.shape_keys.key_blocks;off={k.name:k.value for k in kb if k.name.endswith("mouth-open") or k.name.endswith("mouth-parling")};off={k:v for k,v in off.items() if not k.startswith("F-")};print("OFFEN",off)
    m_=[m for m in b.modifiers if m.type=='MASK'][0];s_=[m for m in b.modifiers if m.type=='SUBSURF'][0]
    gr={n:[v.index for v in b.data.vertices if any(w.group==b.vertex_groups[n].index and w.weight>.5 for w in v.groups)] for n in("helper-upper-teeth","helper-lower-teeth","helper-tongue")}
    def innen():                                    # Zähne und Zunge: Rohpunkte ohne Glättung
        m_.show_viewport=False;s_.show_viewport=False;upd();dg=bpy.context.evaluated_depsgraph_get();e=b.evaluated_get(dg);m=e.to_mesh();q=np.array([v.co[:] for v in m.vertices],np.float32);e.to_mesh_clear();m_.show_viewport=True;s_.show_viewport=True;return {n:q[i] for n,i in gr.items()}
    ruh,rn=_netz(STEHEND);I0=innen();F=[]
    def stell(**k):
        for q in kb:
            if q.name.startswith("F-"):q.value=0
        for n,v in off.items():kb[n].value=v*(1-k.get('zu',0))
        for n,v in k.items():
            if n!='zu':kb["F-"+n.replace('_','-')].value=v
    for name,k in(("auf",dict(open=1)),("breit",dict(retraction=1)),("spitz",dict(pursing=1)),("vor",dict(protusion=1)),("zu",dict(zu=1)),("press",dict(compression=1)),("ober",dict(upward_retraction=1)),("unter",dict(depression_retraction=1)),("winkel",dict(corner_puller=1))):
        stell(**k);p,n=_netz(STEHEND);I=innen();dp=p-ruh;ix=np.nonzero(np.linalg.norm(dp,axis=1)>8e-6)[0];F.append((name,ix,dp[ix],(n-rn)[ix],I));print("FORM",name,len(ix),"max %.4f"%np.linalg.norm(dp,axis=1).max(),"Zähne unten",(I["helper-lower-teeth"]-I0["helper-lower-teeth"]).mean(0).round(4))
    stell()
    with open('data/maske/formen.bin','wb') as f:
        f.write(struct.pack('<I',len(F)))
        for name,ix,dp,dn,I in F:f.write(struct.pack('<8sI',name.encode(),len(ix)));f.write(ix.astype(np.uint32).tobytes());f.write(dp.astype(np.float32).tobytes());f.write(dn.astype(np.float32).tobytes())
    fz={n:[tuple(p.vertices) for p in b.data.polygons if all(v in set_ for v in p.vertices)] for n,set_ in((n,set(i)) for n,i in gr.items())}
    with open('data/maske/mundraum.bin','wb') as f:
        f.write(struct.pack('<I',3))
        for n in("helper-upper-teeth","helper-lower-teeth","helper-tongue"):
            lk={v:i for i,v in enumerate(gr[n])};tr=[]
            for p in fz[n]:
                for a in range(1,len(p)-1):tr+=[lk[p[0]],lk[p[a]],lk[p[a+1]]]
            f.write(struct.pack('<II',len(gr[n]),len(tr)));f.write(np.array(tr,np.uint32).tobytes());f.write(I0[n].astype(np.float32).tobytes())
            for q in F:f.write((q[4][n]-I0[n]).astype(np.float32).tobytes())
            print("INNEN",n,len(gr[n]),len(tr)//3,I0[n].min(0).round(4),I0[n].max(0).round(4))
os.makedirs('data/maske',exist_ok=True)
D_=os.path.join(os.path.dirname(mp.__file__),"data","targets")
if os.environ.get('PROBE'):
    z=os.environ['PROBE'];s.levels=1;sc=bpy.context.scene;cam=bpy.data.objects.new("c",bpy.data.cameras.new("c"));sc.collection.objects.link(cam);cam.data.lens=60;r.hide_render=True;sc.camera=cam
    sc.render.engine='BLENDER_WORKBENCH';sc.display.shading.light='STUDIO';sc.display.shading.show_cavity=True;sc.render.resolution_x=360;sc.render.resolution_y=300;cam.location=(0,-2.0,1.45);cam.rotation_euler=(math.radians(89),0,0);s.render_levels=1
    for i,t in enumerate([float(q) for q in os.environ.get('ZEITEN','0,1.0,1.6,2.0,2.8,3.9,4.2,5.4,6.2,7.0,7.8,8.6,9.2,9.8,10.3,10.7').split(',')]):haltung(t);sc.render.filepath=os.path.abspath(z+'/%02d.png'%i);bpy.ops.render.render(write_still=True)
else:
    if not os.environ.get('NURPOSE'):formen()
    if not os.environ.get('NURFORMEN'):schreibe('data/maske',haltung,0,ENDE,1.34 if os.environ.get('GROB') else .1072,tb=.9,zieht=zieht)
