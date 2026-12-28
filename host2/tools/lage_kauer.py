# Einstellungen 49 und 50 „kauer“: zusammengekauert auf der linken Seite, die Decke bis über die Schulter, die rechte Faust zieht den Saum ans Kinn.
# Aufruf: /Applications/Blender.app/Contents/MacOS/Blender -b --python tools/lage_kauer.py      schreibt data/kauer/{koerper,bewegung,lider,kopf,hand}.bin
# Baut auf tools/lage_seite.py und den Hilfen aus tools/lage_knie.py auf. Er liegt auf der Fensterseite, Gesicht nach +x (Kamera), die andere Betthälfte ist leer.
KAUER_NUR_HILFEN=globals().get('KAUER_NUR_HILFEN',False)
KNIE_NUR_HILFEN=True
exec(open('tools/lage_knie.py').read())
RR_SEITE=Mx(((0,-1,0),(0,0,1),(-1,0,0)))           # Ruhelage -> Raum auf der linken Seite: Kopf nach +y, Gesicht nach +x, linke Seite nach unten
BX=-.40
def atem(t):return math.sin(t*1.75-.5)              # schwer und langsam, 3,6 s je Zug
def zug(t):return spur(t,(0,0),(2.0,0),(2.75,.62),(3.7,1),(6.2,1))                       # die Faust zieht die Decke höher, er rollt sich enger
def zittern(t):                  # kurzes Frösteln in der Schulter
    h=glatt(1.12,1.24,t)*(1-glatt(1.34,1.62,t));return h*math.sin((t-1.12)*2*math.pi*7.5)
def koerper_k(t):
    a=atem(t);z=zug(t);q=zittern(t);d,zu=sammler()
    for n,g in(("spine05",9),("spine04",14),("spine03",16),("spine02",16),("spine01",12)):zu(n,X,g*(1+.055*z)-a*.35)
    for n,g in(("spine05",-3),("spine04",-4),("spine03",-3),("spine02",0),("spine01",1)):zu(n,Y,g)
    for n,g in(("spine03",2),("spine02",3),("spine01",3)):zu(n,Z,g)
    for n,g in(("neck01",8),("neck02",7),("neck03",3),("head",-1)):zu(n,X,g*(1+.10*z)+a*.25-.25*q)          # Kinn auf der Brust
    for n,g in(("neck01",5),("neck02",5),("neck03",5),("head",4)):zu(n,Y,g)
    for n,w in(("neck01",.2),("neck02",.25),("neck03",.25),("head",.3)):zu(n,Z,6*w)
    zu("clavicle.L",Z,-26);zu("clavicle.L",Y,-10);zu("shoulder01.L",Z,-20)
    v=20+3*z;h=-7+a*1.1-1.5*z+1.5*q
    zu("clavicle.R",Z,v);zu("clavicle.R",Y,h);zu("shoulder01.R",Z,v*.9);zu("shoulder01.R",Y,h*.6)
    return d
FAUST_K=dict(beuge=((50,78,40),(57,82,42),(62,82,42),(66,78,40)),spreiz=(-1,0,1,2),daumen=((6,-22,0),19,22))      # Faust um den Stoff: Finger außen herum, Daumen innen am Zeigefinger
def haltung_k(t):
    z=zug(t);a=atem(t);W={'rr':RR_SEITE,'becken':dreh(X,-54-1.5*z)@dreh(Z,4),'ort':Ve((BX-.010*z,.985+.006*z,.176)),'dreh':koerper_k(t),'arm':{},'bein':{},'raum':{}}
    W['dreh'].update(fingerdreh('.R',**FAUST_K));W['dreh'].update(fingerdreh('.L',((24,34,18),(28,38,20),(32,42,22),(36,42,22)),(4,1,-3,-6),((4,-10,0),8,10)))
    # Beine: Knie an der Brust, das obere etwas weiter vorn und tiefer gesunken
    W['bein']['.L']=dict(ort=Ve((BX+.28,.765+.012*z,.030)),pol=Ve((.75,1,-.02)))
    W['bein']['.R']=dict(ort=Ve((BX+.33,.740+.015*z,.120)),pol=Ve((.75,1,.06)))
    stelle(W,False);K=lambda p:kopfpunkt(W,p)
    # rechte Hand: von innen über den Saum, Handfläche nach vorn, Fingerspitzen zur Kamera
    f=K((-.030,-.252-.004*z,1.563+.030*z));F=Ve((.18,.90,.10));N=Ve((.95,-.22,.05));D=handdreh('.R',F,N)
    W['arm']['.R']=dict(ort=f-D@HR['.R']@Ve((.10,0,.02)),pol=Ve((.55,-.85,-.55)),dreh=D)
    # linke Hand: unter der Decke vor der Brust
    W['arm']['.L']=dict(ort=Ve((BX+.235,1.285,.030)),pol=Ve((.35,-1,.05)),dreh=handdreh('.L',Ve((.62,.78,-.04)),Ve((.05,.05,-1))))
    W['faust']=f;return W
def haltung(t):
    a=atem(t);q=zittern(t);HUB[:]=[.003*a,.004*a,.0075*a+.0015*q];return stelle(haltung_k(t))
TB,TE=1.0,6.08
def zeit_k(u):                   # Stellungen dicht im Frösteln (alle 0,04 s), sonst alle 0,16 s
    s=[.16*i for i in range(7)]+[1.04+.04*i for i in range(17)]+[1.84+.16*i for i in range(27)];return s
def zieht(ruhe,g):return g[:,1]>9
def bahnen(ziel,TE,DT,TB):       # Kopf und Faust gegenüber der Grundhaltung bzw. als Rahmen (F,T,N), zeilenweise 3x4
    global haltung_w
    haltung_w=haltung_k;kopfbahn(ziel,TE,DT,TB);n=round(TE/DT)+1
    with open(ziel+'/hand.bin','wb') as f:
        f.write(struct.pack('<If',n,TE/(n-1)))
        for i in range(n):W=haltung_k(TE*i/(n-1));stelle(W,False);M=(W['D']['wrist.R']@HR['.R']).to_4x4();M.translation=W['H']['wrist.R'];f.write(struct.pack('<12f',*[M[z][s_] for z in range(3) for s_ in range(4)]))
if not KAUER_NUR_HILFEN:
    ZS=zeit_k(0) if not os.environ.get('GROB') else [0,1.,2.,3.,4.,6.08]
    schreibe('data/kauer',lambda i:haltung(ZS[round(i)] if i==round(i) else i),0,len(ZS)-1,1,tb=0,zieht=zieht)      # laufende Nummer statt Zeit, die Zeiten kommen danach in die Datei
    with open('data/kauer/bewegung.bin','r+b') as f:f.seek(12);f.write(np.array(ZS,np.float32).tobytes())
    bahnen('data/kauer',TE,.04,0)
