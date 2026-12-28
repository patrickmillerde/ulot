# Macht aus gemeinfreien Drucken Tätowiervorlagen: weiß = Farbe, 8 Bildpunkte je mm.   python flash.py <ordner mit drucken> <ordner für vorlagen>
import numpy as np,subprocess,sys
from concurrent.futures import ThreadPoolExecutor as T
Q=8;A,B=sys.argv[1:3]
def lade(n,h_mm,crop=(0,0,1,1)): # Ausschnitt in Anteilen, Zielhöhe in mm
    w,h=map(int,subprocess.run(['magick','identify','-format','%w %h',f'{A}/{n}.jpg'],capture_output=True,text=True).stdout.split());x0,y0,x1,y1=crop;W=int((x1-x0)*w);H=int((y1-y0)*h);zh=int(h_mm*Q);zw=int(round(zh*W/H))
    r=subprocess.run(['magick',f'{A}/{n}.jpg','-crop',f'{W}x{H}+{int(x0*w)}+{int(y0*h)}','+repage','-colorspace','Gray','-filter','Mitchell','-resize',f'{zw}x{zh}!','-depth','8','gray:-'],capture_output=True).stdout
    return np.frombuffer(r,np.uint8).reshape(zh,zw)/255.
def blur(a,mm):
    s=mm*Q;p=int(s*3)+1;b=np.pad(a,p,mode='edge');fy=np.fft.fftfreq(b.shape[0])[:,None];fx=np.fft.rfftfreq(b.shape[1])[None];return np.fft.irfft2(np.fft.rfft2(b)*np.exp(-2*(np.pi*s)**2*(fy*fy+fx*fx)),b.shape)[p:-p,p:-p]
def papier(a,mm=14): # Papierton herausrechnen: Umgebungshell als Weiß
    m=blur(a,.4)
    for _ in range(3):m=np.maximum(blur(np.maximum(m,a),mm/2.5),blur(m,1))
    return np.clip(1-a/np.maximum(m,.05),0,1)
def tinte(k,linie=1.,ton=.5,fein=.17,grob=1.5,st=11): # Linien kräftigen wie von der Nadel, dazu Schattierung
    d=blur(k,fein)-blur(k,grob);l=1/(1+np.exp(-st*(d-.07)*2.2));t=np.maximum(blur(k,.45),0);return np.clip(linie*l*np.clip(k*2.6+.1,0,1)+ton*t**1.25,0,1)
def poly(sh,pts,weich=.9,innen=1.):
    H,W=sh;cx=sum(a for a,b in pts)/len(pts);cy=sum(b for a,b in pts)/len(pts);pts=[(cx+(a-cx)*innen,cy+(b-cy)*innen) for a,b in pts];y,x=np.mgrid[0:H,0:W];x=(x+.5)/W;y=(y+.5)/H;i=np.zeros(sh,bool);n=len(pts)
    for a in range(n):
        (xa,ya),(xb,yb)=pts[a],pts[a-1]
        if ya==yb:continue
        i^=((ya>y)!=(yb>y))&(x<(xb-xa)*(y-ya)/(yb-ya)+xa)
    return np.clip(blur(i.astype(float),weich)*1.6-.3,0,1)
def aus(px,x0,y0,w,h):return [((a-x0)/w,(b-y0)/h) for a,b in px] # aus dem Kontaktbogen abgelesen
rng=np.random.default_rng(3)
def punkte(a,von,bis,achse=0): # läuft in Punkten aus
    H,W=a.shape;t=(np.arange(H)/H)[:,None] if achse==0 else (np.arange(W)/W)[None];g=np.clip((t-von)/(bis-von),0,1);r=blur(rng.random(a.shape),.14);r=(r-r.mean())/r.std()*.22+.5;return a*(1-g)*.6+a*np.clip((r-g)*5+.5,0,1)*.4*(1-g**4)
def speichere(n,a):
    a=np.clip(a,0,1);r=max(6,int(1.2*Q));e=np.ones(a.shape);e[0]=e[-1]=0;e[:,0]=e[:,-1]=0;a=a*e;a=np.clip(np.maximum(a,blur(a,.24)*1.55),0,1)**.82 # Tinte läuft in der Haut etwas aus
    subprocess.run(['magick','-size',f'{a.shape[1]}x{a.shape[0]}','-depth','8','gray:-',f'{B}/{n}.png'],input=(a*255).astype(np.uint8).tobytes());return n,a.shape[1]/Q,a.shape[0]/Q
def wappen():
    k=papier(lade(131200,186,(.045,.03,.955,.955)));a=tinte(k,1,.62);return speichere('wappen',punkte(a,.86,.99))
def paar():
    k=papier(lade(130372,150,(.03,.02,.98,.99)));m=poly(k.shape,[(x/.95-.03/.95,y/.97-.02/.97) for x,y in aus([(88,718),(108,684),(170,682),(217,698),(247,720),(259,743),(284,738),(300,712),(326,716),(334,750),(320,787),(302,812),(300,850),(296,900),(330,960),(370,1040),(390,1100),(340,1130),(215,1150),(120,1140),(150,1040),(126,940),(72,908),(128,880),(128,810),(143,778),(174,765),(168,734),(140,727),(98,732)],52,612,373,600)]);a=tinte(k,1,.55)*m;return speichere('paar',punkte(a[:int(a.shape[0]*.72)],.72,1))
def kopf():
    l=lade(98102,78,(.12,.10,.86,.68));k=np.clip((.80-l)/.62,0,1);k=np.clip((k-blur(k,9)*.35)*1.5,0,1);P=[(116,132),(150,99),(200,81),(250,79),(302,94),(342,124),(360,165),(364,200),(368,240),(350,292),(346,340),(344,392),(300,402),(240,404),(190,402),(158,394),(153,370),(138,345),(142,310),(124,270),(106,230),(106,205),(119,178)]
    m=poly(k.shape,[((x-.12)/.74,(y-.10)/.58) for x,y in aus(P,36,4,416,600)],.7,.965);r=np.abs(np.gradient(blur(m,.25))[0])+np.abs(np.gradient(blur(m,.25))[1]);a=np.clip(tinte(k,.75,.95)+r/r.max()*.35,0,1)*np.maximum(m,r/r.max());return speichere('kopf',punkte(a,.86,1))
def gorgo():
    l=lade(146210,84,(.09,.10,.91,.96));k=np.clip((.52-l)/.46,0,1);P=[(712,88),(757,88),(792,98),(832,96),(868,128),(872,170),(848,215),(832,240),(863,270),(898,320),(915,370),(908,420),(882,472),(840,478),(800,504),(772,540),(740,552),(712,548),(688,518),(660,494),(620,494),(576,468),(552,420),(542,370),(557,310),(582,270),(607,230),(587,180),(585,130),(620,99),(660,97)]
    m=poly(k.shape,[((x-.09)/.82,(y-.10)/.86) for x,y in aus(P,492,26,480,555)]);k=np.clip(k*1.05-.12,0,1)**1.35;return speichere('gorgo',tinte(k,.7,.9)*m)
def blume():
    l=lade(109192,62,(.255,.085,.70,.80));k=np.clip((.70-l)/.56,0,1);H,W=k.shape;y,x=np.mgrid[0:H,0:W];n=blur(rng.random(k.shape),1.6);n=(n-n.mean())/n.std();r=np.hypot((x/W-.5)/.50,(y/H-.52)/.46);return speichere('blume',np.clip(tinte(k,.8,.62),0,1)*np.clip((1.-r+n*.07)*4,0,1))
def blick():
    l=lade(133681,92,(.20,.10,.97,.86));k=np.clip((.80-l)/.68,0,1);H,W=k.shape;y,x=np.mgrid[0:H,0:W];r=np.hypot((x/W-.50)/.50,(y/H-.50)/.52);n=blur(rng.random(k.shape),1.3);n=(n-n.mean())/n.std();f=np.clip((1.0-r+n*.06)*6,0,1);return speichere('blick',tinte(k,.4,.85)*f)
def herkules():
    k=papier(lade(523229,82,(.17,.055,.84,.44)));P=[(676,668),(702,644),(737,650),(748,684),(802,710),(834,735),(843,765),(870,795),(860,818),(835,830),(838,872),(712,872),(706,820),(690,770),(660,810),(618,800),(602,745),(610,718),(650,698),(680,688)]
    m=poly(k.shape,[((x-.17)/.67,(y-.055)/.385) for x,y in aus(P,515,612,433,600)]);return speichere('herkules',punkte(tinte(k,1,.6)*m,.74,1))
def daemonen():
    k=papier(lade(104356,132,(.045,.045,.965,.935)),9);k=np.clip(k*1.9-.13,0,1);H,W=k.shape;y,x=np.mgrid[0:H,0:W];n=blur(rng.random(k.shape),3);n=(n-n.mean())/n.std();r=np.hypot((x/W-.5)/.53,(y/H-.49)/.53);k[int(.945*H):,int(.36*W):int(.64*W)]=0;return speichere('daemonen',tinte(k,1.05,.5,.15,1.3,13)*np.clip((1.0-r+n*.03)*7,0,1))
def ranke():
    l=lade(378674,190,(.12,.09,.90,.92));k=papier(l,8);k=np.clip(k*3.4-.12,0,1);a=tinte(k,1.05,.35,.22,1.8,12);H,W=a.shape
    for n,(x,y,w,h) in dict(ranke_a=(.05,.62,.90,.36),ranke_b=(.05,.55,.90,.44)).items(): # Ausschnitte laufen unregelmäßig aus, keine geraden Kanten
        q=a[int(y*H):int((y+h)*H),int(x*W):int((x+w)*W)].copy();hh,ww=q.shape;yy,xx=np.mgrid[0:hh,0:ww];m=blur(np.random.default_rng(len(n)+hh).random(q.shape),5);m=(m-m.mean())/m.std();r=((np.abs(xx/ww-.5)*2)**2.4+(np.abs(yy/hh-.5)*2)**2.4)**(1/2.4);speichere(n,q*np.clip((.98-r+m*.09)*7,0,1))
    return speichere('ranke',a)
def filigran():
    l=lade(130153,124,(.035,.08,.31,.64));lo=blur(l,3);k=np.clip((blur(l,.2)-lo)/(np.sqrt(blur((l-lo)**2,3))+.02)*.42+.30,0,1);a=tinte(k,1.,.25,.2,1.6,10);H,W=k.shape;y,x=np.mgrid[0:H,0:W];n=blur(rng.random(k.shape),4);n=(n-n.mean())/n.std();r=((np.abs(x/W-.5)*2)**2.6+(np.abs(y/H-.5)*2)**2.6)**(1/2.6);return speichere('filigran',a*np.clip((.97-r+n*.07)*9,0,1))
def rose():
    k=papier(lade(122875,105,(.10,.06,.92,.86)),16);k[int(.88*k.shape[0]):,int(.80*k.shape[1]):]=0;return speichere('rose',tinte(np.clip(k*1.6-.06,0,1),.9,.8))
with T(5) as e:
    for f in [e.submit(f) for f in (wappen,paar,kopf,gorgo,blume,blick,herkules,daemonen,ranke,filigran,rose)]:print(f.result())
