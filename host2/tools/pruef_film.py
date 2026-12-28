# Prüft einen fertigen Film: Bildraster, Blitze (höchstens 3 je Sekunde auf 25 % der Fläche), eingefrorene Bilder, Ton gegen den Song. python3 tools/pruef_film.py film.mp4 [Beginn im Song in s]
import subprocess,sys,numpy as np
f=sys.argv[1];o=float(sys.argv[2]) if len(sys.argv)>2 else 0
run=lambda a:subprocess.run(a,capture_output=True).stdout
pts=np.array(sorted(float(x.strip(',')) for x in run(['ffprobe','-v','error','-select_streams','v','-show_entries','packet=pts_time','-of','csv=p=0',f]).decode().split()))
print('Bilder',len(pts),'Abstand min/max ms %.1f %.1f'%(np.diff(pts).min()*1e3,np.diff(pts).max()*1e3),'erstes',pts[0])
d=np.frombuffer(run(['ffmpeg','-v','error','-i',f,'-vf','scale=96:54:flags=area,format=gray','-f','rawvideo','-']),np.uint8).reshape(-1,54,96).astype(np.float32)/255
L=d**2.2;n=len(L);ext=L[0].copy();ri=np.zeros(L[0].shape,int);W=np.zeros(L.shape,bool)
for k in range(1,n):
    up=(L[k]-ext>.1)&(ext<.8)&(ri<=0);dn=(ext-L[k]>.1)&(L[k]<.8)&(ri>=0);W[k]=up|dn;ri=np.where(up,1,np.where(dn,-1,ri))
    ext=np.where(up|dn|((ri>0)&(L[k]>ext))|((ri<0)&(L[k]<ext)),L[k],ext)
q=np.concatenate([np.zeros((1,)+L[0].shape),np.cumsum(W,0)]);a=np.array([((q[min(n,k+25)]-q[k])/2>3).mean() for k in range(n)])
t=lambda k:'%d:%05.2f (Schlag %.1f)'%((k/25+o)//60,(k/25+o)%60,(k/25+o-55.794)/.34764)
print('Fläche mit >3 Blitzen/s: max %.1f %% bei %s, Grenze 25 %%'%(a.max()*100,t(int(a.argmax()))));k=0
while k<n:
    if a[k]>.12:
        e=k
        while e<n and a[e]>.12:e+=1
        print('   über 12 %%: %s bis %s, %.0f %%'%(t(k),t(e),a[k:e].max()*100));k=e
    k+=1
fr=np.abs(np.diff(d,axis=0)).mean((1,2))*255;ei=[i+1 for i,x in enumerate(fr) if x<.12 and d[i+1].mean()>.02];print('eingefroren (ohne Schwarz)',len(ei),[t(i) for i in ei[:12]])
h=L.mean((1,2));print('Helligkeit je s',' '.join('%.2f'%h[i:i+25].mean() for i in range(0,n,25)))
ton=lambda p,s,l:np.frombuffer(run(['ffmpeg','-v','error','-ss',str(s),'-i',p,'-t',str(l),'-ac','1','-ar','8000','-f','f32le','-']),np.float32)
for s in np.linspace(1,n/25-13,5 if n>1500 else 1):
    x=ton(f,s,12);y=ton('../Mandy & Charly Mastered.wav',s+o,12);m=min(len(x),len(y));x,y=x[:m],y[:m];c=np.fft.irfft(np.fft.rfft(x,2*m)*np.conj(np.fft.rfft(y,2*m)));k=int(c.argmax());k=k-2*m if k>m else k;print('Ton bei %.0f s: Versatz %.2f ms, Korrelation %.4f'%(s,k/8,c.max()/np.sqrt((x*x).sum()*(y*y).sum())))
