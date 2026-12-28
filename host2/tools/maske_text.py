# Lippentext der Sturmhaube für den ganzen Song. Zeiten: Spracherkennung auf dem Rechner plus Spektrogramm der freigestellten Stimme; die Loops liegen auf dem Taktraster.
# Aufruf: python3 tools/maske_text.py > src/maske_text.h
B=.347644
L={ # Wort -> Laute mit Anteil
'mandy':"M 2 A 4 N 1.4 T .8 IY 2.4",'met':"M 2 E 3 T 1",'charlie':"CH 2 AR 4.4 L 1.4 IY 2.4",'somewhere':"S 1.2 AH 2 M 1.8 W 1.5 E 3",'in':"I 1.2 N 1",'my':"M 1.6 AR 1.8 IY 1.2",'chest':"CH 1.8 E 4 S 2 T 1",
'both':"P 1.8 O 2.4 TH 1",'fell':"F 2 E 3 L 2",'love':"L 1.5 AH 3 F 1.8",'loves':"L 1.4 AH 3 F 1.6 S 1.2",'i':"AR 1.6 IY 1",'aint':"E 1.2 IY .8 N .8",'slept':"S 1.4 L 1 E 2.6 P 1.8 T .6",'since':"S 1 I 1.4 N .8 S .8",'they':"TH 1.2 E 1.6 IY 1",
'two':"T 1 U 4",'little':"L 1.4 I 1.6 T 1 L 1.4",'lovers':"L 1.2 AH 3 F 1.8 OE 1.8 S 1",'a':"OE 1",'room':"R 1.4 U 3 M 2",'that':"TH 1 A 1.8 T .7",'let':"L 1.4 E 3 T 1",
'neither':"N 1.4 AR 2.4 IY .8 TH 1.6 OE 1",'paid':"P 2 E 3 IY 2 T .8",'rent':"R 1.4 E 3 N 1.4 T .6",'but':"P 1.6 AH 2.2 T .8",'im':"AR 1.6 IY .8 M 1.6",'deep':"T 1 IY 4 P 1.7",'debt':"T 1 E 4 T 1",
'she':"CH 1.8 IY 2.6",'likes':"L 1.2 AR 2.2 IY 1 S 1.2",'to':"T 1 U 1.4",'talk':"T 1 O 3 T .8",'he':"IY 2",'wont':"W 1.6 O 2.2 N .8 T .5",'her':"OE 1.6",'finish':"F 2 I 2 N 1 I 1.4 CH 2",
'want':"W 1.6 O 2 N .8 T .5",'forever':"F 1.6 O 1.6 R 1 E 2.4 F 1.6 OE 1.6",'night':"N 1.2 AR 2.8 IY 1.4 T .9",'full':"F 1.8 U 2 L 1",'of':"O 1 F 1",'minutes':"M 1.6 I 1.8 N 1 I 1.4 T .8 S 1",
'twos':"T 1 U 3 S 1.4",'company':"T .8 AH 2.6 M 1.6 P 1.2 AH 1 N .9 IY 2.2",'threes':"TH 1.4 R 1.2 IY 3 S 1.2",'crowd':"T .8 R 1.2 A 3 U 1.8 T .8",'funny':"F 1.8 AH 2.6 N 1.2 IY 2",'da':"T .8 AH 1",'one':"W 1.6 AH 2.4 N 1",'left':"L 1.2 E 2.6 F 1.4 T .6",'out':"A 3.4 U 2.6 T .8",
'under':"AH 2.4 N 1 T .6 OE 1.6",'skin':"S 1.8 I 3 N 1.2",'over':"O 2.4 F 1.4 OE 1.4",'head':"E 3.4 T 1",'theyre':"TH 1.2 E 2",'makin':"M 1.8 E 2 IY .8 T .6 I 1.4 N .8",'single':"S 1.8 I 2 N 1 OE 1.2 L .8",'bed':"P 1.6 E 4 T 1",'mine':"M 2 AR 3 IY 1.4 N 1.2",
'nobody':"N 1.4 O 2.6 P 1.4 O 2 T .8 IY 2",'me':"M 1.4 IY 2.4",'when':"W 1.4 E 2 N 1",'morning':"M 1.8 O 2.6 N 1 I 1.6 N .8",'comes':"T .7 AH 2.6 M 1.8 S 1",'get':"T .7 E 2 T .7",'sun':"S 1.6 AH 3 N 1.2",
'third':"TH 1.4 OE 2.4 T .8",'wheel':"W 1.6 IY 2.6 L 1",'first':"F 1.8 OE 2.2 S 1.2 T .6",'light':"L 1.2 AR 2.4 IY 1.2 T .8",'birds':"P 1.6 OE 2.4 T .6 S 1",'sing':"S 1.4 I 2.2 N 1",'curtains':"T .8 OE 2.2 T .8 I 1.2 N .8 S .8",'more':"M 1.8 O 2.6",'turnt':"T 1 OE 2.2 N .8 T .6",'into':"I 1.6 N 1 T .7 U 1.6",'another':"OE 1 N .8 AH 2 TH 1.4 OE 1.4",'person':"P 1.8 OE 2.6 S 1.2 AH 1.2 N 1",
'suns':"S 1.4 AH 2.4 N .8 S .8",'up':"AH 2.6 P 1.6",'funds':"F 1.8 AH 2.4 N 1 S .9",'down':"T .8 A 3 U 1.8 N 1",'face':"F 1.8 E 2.4 IY 1 S 1.4",'looks':"L 1.2 U 2.2 S 1.2",'different':"T .8 I 1.6 F 1.6 R 1 E 1.6 N .8 T .6",'id':"AR 1.8 IY 1.4 T .6 IY 2",'needs':"N 1.2 IY 2.6 S 1.2",'second':"S 1.4 E 2.4 T .6 AH 1.4 N .8",'opinion':"OE 1 P 1.6 I 2 N 1 I 1.4 AH 1.6 N 1",
'guests':"T .7 E 2.6 S 1.8 T .6",'checked':"CH 1.8 E 2.6 T 1",'wiv':"W 1.4 I 1.8 F 1.2",'mess':"M 1.8 E 2.8 S 1.6",'cant':"T .6 AR 2.6 N .8 T .6",'check':"CH 1.8 E 2.4 T .6",
'hearts':"AR 3.4 T .8 S 1.2",'doin':"T .8 U 2 I 1.4 N .8",'overtime':"O 2.2 F 1.4 OE 1.4 T .8 AR 2.6 IY 1.2 M 1.8",'heads':"E 3 T .6 S 1.2",'on':"O 2 N .8",'strike':"S 1.6 T .5 R 1.2 AR 2.6 IY 1.2 T .7",'had':"A 2.4 T .8",'time':"T .9 AR 3 IY 1.4 M 1.8",'life':"L 1.2 AR 2.6 IY 1.2 F 1.8",'last':"L 1.2 AR 2.6 S 1.4 T .5",'not':"N 1.2 O 2.4 T .8",'theirs':"TH 1.4 E 3 S 1.6",
'fall':"F 1.8 O 3.6 L 1.4",'apart':"AH 1 P 1.8 AR 3.8 T .8",'share':"CH 1.8 E 3",'kiss':"T .7 I 2.4 S 1.6",'lend':"L 1.2 E 2.4 N 1 T .5",'heart':"AR 4 T .9",'leave':"L 1.4 IY 3 F 1.4",'stay':"S 1.6 T .6 E 3 IY 2",'sleep':"S 1.4 L 1 IY 2.6 P 1.4",'together':"T .7 OE 1 T .5 E 2.2 TH 1.4 OE 2",'wide':"W 1.6 AR 2.8 IY 1.4 T .6",'awake':"OE 1 W 1.6 E 2.6 IY 1.2 T .7",
'what':"W 1.6 O 2.4 T .8",'about':"OE .8 P 1.4 A 2.6 U 1.4 T .7",'who':"U 3"}
W=[] # (Anfang, Ende, Wort, Stärke)
def z(t,st=1.0): # "wort a e, …"
    for q in t.replace('\n',' ').split(','):
        q=q.split()
        if q:W.append((float(q[1]),float(q[2]),q[0],st))
def loop(o,teile,st=1.0): # Zeilen des Loops, Zeiten wie im Intro, um o verschoben
    P={'M':[(0,.28,'mandy'),(.29,.59,'loves'),(.59,1.27,'charlie')],'C':[(2.69,3.15,'charlie'),(3.15,3.44,'loves'),(3.46,3.98,'mandy')],'N':[(5.53,6.22,'nobody'),(6.24,6.68,'loves'),(6.69,7.02,'me')],'W':[(7.31,7.47,'when'),(7.47,7.57,'da'),(7.58,8.10,'morning'),(8.14,8.72,'comes')],
       'T':[(5.08,5.24,'they'),(5.24,5.42,'get'),(5.42,5.52,'da'),(5.53,5.95,'night')],'I':[(7.15,7.29,'i'),(7.29,7.46,'get'),(7.46,7.56,'da'),(7.57,8.03,'morning'),(8.05,8.60,'sun')]}
    for k in teile:
        for a,e,w in P[k]:W.append((o+a,o+e,w,st))
z("what 5.08 5.30,about 5.30 5.72,me 5.74 6.02,what 7.94 8.12,about 8.12 8.52,me 8.53 8.84",.95)
loop(11.33,'MCNW')
z("""mandy 21.76 22.13,met 22.13 22.35,charlie 22.35 22.82,somewhere 22.82 23.28,in 23.28 23.32,my 23.32 23.44,chest 23.44 23.95,
both 24.70 24.87,fell 24.87 25.15,in 25.15 25.26,love 25.26 25.48,i 25.48 25.57,aint 25.57 25.69,slept 25.69 26.02,since 26.02 26.20,they 26.20 26.32,met 26.32 26.60,
two 27.50 27.73,little 27.73 27.97,lovers 27.97 28.45,in 28.45 28.59,a 28.60 28.69,room 28.69 28.96,that 28.96 29.08,i 29.08 29.20,let 29.20 29.46,
neither 30.19 30.46,paid 30.46 30.86,rent 30.86 31.16,but 31.16 31.35,im 31.35 31.52,deep 31.52 31.80,in 31.80 31.91,debt 31.91 32.20,
she 33.04 33.36,likes 33.54 33.80,to 33.80 33.88,talk 33.88 34.06,he 34.06 34.13,wont 34.13 34.33,let 34.33 34.46,her 34.46 34.57,finish 34.58 35.10,
both 35.85 36.02,want 36.04 36.20,forever 36.20 36.76,in 36.78 36.88,a 36.89 36.96,night 36.97 37.30,full 37.30 37.44,of 37.44 37.50,minutes 37.51 37.98,
twos 38.04 38.34,company 38.35 38.94,threes 39.16 39.56,a 39.58 39.68,crowd 39.86 40.26,
funny 41.27 41.63,im 41.64 41.78,da 41.78 41.88,one 41.88 42.10,they 42.10 42.30,left 42.30 42.50,out 42.64 43.20""",1.05)
z("""under 43.94 44.17,my 44.20 44.45,skin 44.52 45.10,over 45.41 45.62,my 45.63 45.88,head 45.95 46.44,theyre 46.80 46.92,makin 46.93 47.46,love 47.47 47.92,in 47.94 47.99,a 48.00 48.06,single 48.07 48.60,bed 48.90 49.50,mine 50.26 50.66,mine 53.05 53.40""",1.05)
D=55.83
loop(D,'MCNW',1.12);loop(D+32*B,'MCTI',1.12)
z("""third 89.78 89.89,wheel 89.89 90.20,first 90.24 90.55,light 90.56 90.90,birds 90.92 91.20,sing 91.21 91.54,curtains 91.55 91.98,
one 92.38 92.65,more 92.66 92.91,night 92.92 93.40,turnt 93.40 93.60,into 93.60 93.84,another 93.84 94.26,person 94.32 94.84,
suns 95.22 95.52,up 95.54 95.78,funds 95.84 96.12,down 96.13 96.48,face 96.52 96.90,looks 96.91 97.19,different 97.20 97.66,
face 98.26 98.55,id 98.55 98.98,needs 98.99 99.40,a 99.41 99.50,second 99.50 100.0,opinion 100.03 100.50,
two 100.68 101.0,guests 101.01 101.38,one 101.38 101.70,bed 101.70 102.02,both 102.03 102.34,checked 102.34 102.83,out 102.84 103.20,
left 103.80 104.01,me 104.01 104.10,wiv 104.10 104.32,a 104.33 104.39,mess 104.39 104.70,i 104.70 104.78,cant 104.79 105.04,check 105.05 105.28,out 105.28 105.44,of 105.44 105.58,
hearts 106.22 106.57,doin 106.58 106.93,overtime 106.94 107.67,heads 107.74 108.01,on 108.02 108.15,strike 108.16 108.76,
both 109.50 109.70,had 109.70 109.80,da 109.80 109.95,time 109.96 110.44,of 110.44 110.52,my 110.53 110.71,life 110.71 111.10,last 111.10 111.45,night 111.45 111.80,
my 112.63 112.76,life 112.76 113.20,not 114.00 114.18,theirs 114.20 114.60""",1.05)
z("""they 115.92 116.12,fall 116.13 116.75,in 116.76 116.94,love 116.95 117.58,i 117.60 117.72,fall 117.73 117.98,apart 118.00 118.70,
they 118.82 118.95,share 118.95 119.42,a 119.44 119.66,kiss 119.72 120.38,i 120.39 120.52,lend 120.53 120.76,a 120.77 120.88,heart 120.90 121.70,
they 121.74 121.86,get 121.90 122.20,to 122.26 122.60,leave 122.62 123.10,i 123.12 123.27,get 123.28 123.48,to 123.52 123.67,stay 123.68 124.46,
they 124.47 124.56,sleep 124.56 125.18,together 125.24 125.92,im 126.02 126.16,wide 126.17 126.55,awake 126.56 127.10""",.95)
loop(128.13,'MC',.95);loop(133.69,'M',.95);z("charlie 136.40 136.88,loves 136.88 137.12,mandy 137.14 137.70,but 138.26 138.42,who 138.54 138.88,loves 138.90 139.20,me 139.21 139.50",.95)
z("but 143.98 144.14,who 144.15 144.36,loves 144.36 144.86,me 144.90 145.24",.9)
loop(D+272*B,'MCNW',1.15);loop(D+304*B,'MCTI',1.15)
for k,t in enumerate([171.82,174.60,177.38,180.16,182.94]):
    if k%2==0:W+=[(t-.20,t-.03,'they',.8),(t-.02,t+.28,'fall',.8),(t+.28,t+.38,'in',.8),(t+.38,t+.74,'love',.8)]
    else:W+=[(t-.16,t-.03,'i',.8),(t-.02,t+.28,'fall',.8),(t+.30,t+.92,'apart',.8)]
z("they 188.30 188.47,fall 188.48 188.78,in 188.78 188.88,love 188.88 189.22",.7)
loop(183.70,'M',.95);loop(189.25,'MC',.95)
z("what 194.11 194.33,about 194.33 194.72,me 194.73 195.00,what 204.69 204.90,about 204.90 205.14,me 205.15 205.50",.9)
W.sort()
o=[]
def r(a,e,l):o.append('{%.2ff,%.2ff,"%s"}'%(a,e,l))
r(0,W[0][0]-.05,"- 1")
for i,(a,e,w,st) in enumerate(W):
    n=W[i+1][0] if i+1<len(W) else 215
    e=min(e,n) # nichts überlappt
    o.append('{%.2ff,%.2ff,"%s",%.2ff}'%(a,e,L[w],st))
    g=n-e
    if g>2.2:r(e+.14,n-1.0,"- 1 - 1");r(n-.70,n-.06,"~ 1 ~ 1")
    elif g>.30:r(e+.10,n-.04,"- 1 ~ 2")
print("// erzeugt mit tools/maske_text.py: Worte, Laute und Zeiten für den ganzen Song\nstruct Wort{float a,e;const char*l;float s=1;};\nconst Wort TEXT[]={")
for i in range(0,len(o),6):print('  '+','.join(o[i:i+6])+',')
print("};")
