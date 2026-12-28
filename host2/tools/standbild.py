# Standbilder genau wie im Schnitt (Kamera, Regiezeit, eigene Haltung), mit Maske, noch ohne Korn und Entwicklung:
#   python3 tools/standbild.py name "roller:64.6 drop:12 final:313" [640x360] [spalten] [spp]     -> out/standbild/name.png
# Teile: anfang strophe1 drop roller strophe2 bruecke final ende. Die Zahl ist der Schlag im Song (0 = erster Drop).
import subprocess,sys,os,shutil
H=os.path.dirname(os.path.dirname(os.path.abspath(__file__)));S=H+'/out/standbild'
n,qs=sys.argv[1],sys.argv[2].split();sz=sys.argv[3] if len(sys.argv)>3 else '640x360';sp=int(sys.argv[4]) if len(sys.argv)>4 else 3;spp=sys.argv[5] if len(sys.argv)>5 else '14'
o=f'{S}/{n}';shutil.rmtree(o,ignore_errors=True);os.makedirs(o);env={**os.environ,'MASKE':'1'};G={}
for i,q in enumerate(qs):
    t,b=q.split(':');T='' if t=='drop' else t;e={**env,'TEIL':T};t0=float(subprocess.run(['./schneiden','--teil'],cwd=H,env=e,capture_output=True,text=True).stdout.split()[0]);z=55.79431+float(b)*.347644;f=(z-t0)*25;L='-';arg=(z,-1);sing=''
    for l in subprocess.run(['./schneiden','--plan'],cwd=H,env=e,capture_output=True,text=True).stdout.splitlines():
        _,cam,lage,a,en,x=l.split()
        if int(a)<=f<int(en) and lage!='-':L=lage;arg=(float(x)+(f-int(a))/25,int(cam));sing=str(t0+int(a)/25-float(x))
    G.setdefault((T,L,sing),[]).append((i,arg))
for (T,L,sing),v in G.items():
    e={**env,'TEIL':T}
    if L!='-':e.update(LAGE=L,SINGT=sing)
    a=[]
    for i,(z,c) in v:a+=['--still',str(z),f'{o}/{i:02d}.png',str(c)]
    r=subprocess.run(['./host2',*a,'--size',sz,'--spp',spp],cwd=H,env=e,capture_output=True,text=True);open(o+'/log','a').write(r.stderr)
    if r.returncode:print('FEHLER',T,L,r.returncode,r.stderr[-200:])
w,h=map(int,sz.split('x'));ff=[];fl=''
for i in range(len(qs)):
    p=f'{o}/{i:02d}.png';ff+=['-i',p] if os.path.exists(p) else ['-f','lavfi','-i',f'color=black:s={sz}:d=1'];fl+=f'[{i}]scale={w}:{h},setsar=1,format=gray[a{i}];'
k=len(qs);lay='|'.join(f'{i%sp*w}_{i//sp*h}' for i in range(k))
fl+=''.join(f'[a{i}]' for i in range(k))+(f'xstack=inputs={k}:layout={lay}:fill=black' if k>1 else 'copy')
subprocess.run(['ffmpeg','-v','error','-y',*ff,'-filter_complex',fl,'-frames:v','1',f'{S}/{n}.png']);print('fertig',n)
