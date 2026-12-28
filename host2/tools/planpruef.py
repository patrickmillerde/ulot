# Prüft src/plan_mitte.h über ./schneiden --alles: Lücken, Blenden zwischen zwei Zimmerbildern, hb neben dem Beat, doppelt benutzte Filmstellen
import subprocess,os,re
frei=[];
for t in ("anfang","strophe1","","roller","strophe2","bruecke","final","ende"):
    r=[l.split('|') for l in subprocess.run(["./schneiden","--alles"],env={**os.environ,"TEIL":t},capture_output=True,text=True).stdout.splitlines()]
    v=None
    for nr,(a,b,cam,film,src,tempo,bl,ln,hb) in enumerate(r):
        a,b,src,tempo,ln,hb=map(float,(a,b,src,tempo,ln,hb));cam=int(cam)
        if v and abs(a-v[0])>1e-6:print(t,nr,"Lücke",v[0],a)
        if v and ln>0 and v[1]>0 and cam>0:print(t,nr,"Blende zwischen zwei Zimmerbildern bei",a)
        if hb>-900 and abs((a-hb)%4)>1e-6 and abs((a-hb)%4-4)>1e-6:print(t,nr,"hb neben dem Beat",a,hb)
        if film!="-":
            s0=src-ln/2*.34764*tempo;s1=src+(b-a)*.34764*tempo;D=float(subprocess.run(["ffprobe","-v","error","-show_entries","format=duration","-of","csv=p=0",f"archiv/{film}.mp4"],capture_output=True,text=True).stdout)
            if s0<0 or s1+.3>D:print(t,nr,film,"reicht nicht: %.2f..%.2f von %.2f"%(s0,s1,D))
            for u in frei:
                if u[0]==film and min(s1,u[2])-max(s0,u[1])>.12:print(t,nr,film,"%.2f..%.2f schon benutzt in %s %d: %.2f..%.2f"%(s0,s1,u[3] or 'drop',u[4],u[1],u[2]))
            frei.append((film,s0,s1,t,nr))
        v=(b,cam)
