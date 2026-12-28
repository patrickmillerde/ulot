# Einstellung 44 „allein“, das Schlussbild von oben: Er liegt in Löffelstellung, niemand liegt vor ihm. Die Hand streicht ins Leere, schließt sich um nichts, kommt zurück.
# Aufruf: /Applications/Blender.app/Contents/MacOS/Blender -b --python tools/lage_allein.py      schreibt data/allein2/{koerper,bewegung,lider,handy}.bin
# Baut auf tools/lage_seite.py auf (gleiches Skelett, gleiche Hilfen). GROB=1 rechnet nur wenige Stellungen zum Ansehen.
VORSCHAU=True
exec(open('tools/lage_seite.py').read())
BX=-.38                          # er liegt auf der Fensterseite, die andere Betthälfte ist leer
TB,DT,TE=.8,.16,6.08
def atem(t):return math.sin(t*1.75)
def zurueck(t):return spur(t,(2.75,0),(3.3,.10),(4.7,.93),(5.4,1))
HOHL=dict(beuge=((22,30,16),(28,38,20),(32,42,22),(34,38,22)),spreiz=(15,-3,-13,-18),daumen=((3,-8,0),12,16))
FAUST=dict(beuge=((46,62,34),(52,66,36),(54,66,36),(52,60,34)),spreiz=(17,-4,-15,-19),daumen=((4,-22,-4),22,26))
FLACH=dict(beuge=((1,7,4),(2,9,5),(3,10,6),(4,11,6)),spreiz=(9,0,-8,-14),daumen=((14,-4,0),-2,0))
def finger_a(t):
    def hand(x):
        such=.5+.5*math.sin((t+x)*3.4);w=misch(misch(OFFEN,FLACH,glatt(.1+x,.9+x,t)),SCHLAFF,.22*such*(1-glatt(1.7,2.1,t)));return misch(misch(w,FAUST,.80*glatt(1.95+x,2.75+x,t)),HOHL,glatt(3.4+x,4.6+x,t))
    b_=[hand(x) for x in(.09,.06,.03,0)];d=hand(.12)['daumen'];return dict(beuge=tuple(b_[i]['beuge'][i] for i in range(4)),spreiz=tuple(b_[i]['spreiz'][i] for i in range(4)),daumen=d)
def koerper_a(t):
    a=atem(t);z=zurueck(t);d={}
    def zu(n,x,g):d.setdefault(n,[]).append((x,g))
    roll=spur(t,(0,4),(1.6,8),(2.8,7),(4.8,-1),(5.6,-2))
    for n,g,w in(("spine05",4,.10),("spine04",8,.18),("spine03",9,.22),("spine02",8,.26),("spine01",5,.24)):zu(n,Z,roll*w);zu(n,X,g*(1+.16*z)-a*.28)
    for n,g in(("spine05",-3),("spine04",-4),("spine03",-3),("spine02",0),("spine01",1)):zu(n,Y,g)
    for n,g in(("neck01",4),("neck02",2),("neck03",-3),("head",-7)):zu(n,X,g+3.2*z)          # Kinn geht zur Brust
    for n,g in(("neck01",5),("neck02",5),("neck03",5),("head",4)):zu(n,Y,g)
    for n,w in(("neck01",.2),("neck02",.25),("neck03",.25),("head",.3)):zu(n,Z,11*w-max(0,roll)*w*.7)
    zu("clavicle.L",Z,-24);zu("clavicle.L",Y,-10);zu("shoulder01.L",Z,-18)
    v=spur(t,(0,20),(1.5,27),(2.7,25),(4.7,15),(5.5,14));h=-3+a*.9+2*z
    zu("clavicle.R",Z,v);zu("clavicle.R",Y,h);zu("shoulder01.R",Z,v*.9);zu("shoulder01.R",Y,h*.6)
    k=1+.13*z                    # die Knie kommen ein Stück höher
    for n,g in(("upperleg01.L",-28),("upperleg02.L",-34),("lowerleg01.L",52),("lowerleg02.L",54)):zu(n,X,g*k)
    for n,g in(("upperleg01.R",-37),("upperleg02.R",-46),("lowerleg01.R",62),("lowerleg02.R",64)):zu(n,X,g*k)
    zu("upperleg01.L",Y,5);zu("upperleg02.L",Y,3);zu("upperleg01.R",Y,-13);zu("upperleg02.R",Y,-13);zu("foot.L",X,25);zu("foot.R",X,20)
    return d
def haltung_w(t):                # überschreibt die der Einstellung 41, damit handy_ort, nebenbei und gelenke weiter gehen
    z=zurueck(t);O=Ve((BX,.985,.160));W={'becken':dreh(X,-22)@dreh(Z,3),'ort':O,'dreh':koerper_a(t),'arm':{},'raum':{}}
    li=dict(ort=Ve((BX+.385,1.70,.085)),pol=Ve((1,-.6,-.05)))      # enger gebeugt als in 41: die Hand liegt lose vor der Stirn auf dem Kissen
    W['dreh'].update(fingerdreh('.L',**LOCKER));W['dreh'].update(fingerdreh('.R',**finger_a(t)))
    stelle(W,False);S_=W['H']['upperarm01.R'];W['handy']=handy_tisch()
    li['dreh']=handnatur('.L',W['H']['upperarm01.L'],li['ort'],li['pol'],-10,4,40);W['arm']['.L']=li
    g=spur3(t,(0,(BX+.520,1.385,.068)),(.75,(BX+.575,1.430,.056)),(1.55,(BX+.620,1.385,.052)),(2.15,(BX+.610,1.365,.060)),(2.80,(BX+.575,1.355,.070)),(3.6,(BX+.455,1.330,.088)),(4.7,(BX+.335,1.375,.105)),(5.5,(BX+.325,1.385,.103)))
    pol=spur3(t,(0,(-.08,-.95,.10)),(2.8,(-.08,-.95,.10)),(4.7,(.05,-.95,-.10)))
    flach=lambda a:handdreh('.R',Ve((math.cos(math.radians(a)),math.sin(math.radians(a)),-.04)),Ve((-.10,.03,-1)));gd=folge_dreh(t,(0,flach(24)),(.75,flach(34)),(1.55,flach(8)),(2.8,flach(12)),(4.7,handdreh('.R',Ve((.62,.74,-.12)),Ve((-.70,.45,-.62)))))
    W['arm']['.R']=dict(ort=g,pol=pol,dreh=gd);return W
def zieht(ruhe,g):return (g[:,1]<1.27)&~((np.abs(ruhe[:,0])>.215)&(ruhe[:,2]>1.02))
if os.environ.get('GROB'):DT=1.52
schreibe('data/allein2',haltung,0,TE,DT,tb=TB,zieht=zieht);nebenbei('data/allein2')
for q in(0,1.5,2.8,4.7,5.8):print('GELENKE',q,gelenke(q))
