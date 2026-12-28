# Sturmhaube: straffe Strickfläche über dem Kopf in Ruhelage. Das Muster zeichnet src/maske_muster.mm.
# Aufruf: python -I tools/maske_bau.py     liest data/maske/koerper.bin, schreibt data/maske/netz.bin
# Fläche: Gitter aus Winkel th (0 = Nase, + = seine linke Seite) und Reihe (0 = Saum am Hals, NV = Scheitel).
import numpy as np,subprocess,struct,os
NT,NV=384,240;D='data/maske/'
d=open(D+'koerper.bin','rb').read();n,f,j=map(int,np.frombuffer(d,np.uint32,3));r=np.frombuffer(d,np.float32,n*3,12+n*32+f*12+j*12).reshape(-1,3).astype(np.float64);r=r[r[:,2]>1.44]
A,B=.078,.100                                                          # Halbachsen: Winkel zählen auf der Ellipse
ZC=1.735;CY=lambda z:np.interp(z,[1.48,1.56,1.62,1.68],[-.014,-.034,-.062,-.058])
th=(np.arange(NT)/NT-.5)*2*np.pi                                      # -pi..pi, Mitte = Nase
dx=A*np.sin(th);dy=-B*np.cos(th);l=np.hypot(dx,dy);dx/=l;dy/=l
hem=1.526+.028*np.sin(th)**2+.020*(np.cos(th)<0)*np.cos(th)**2           # Saum: vorn tief, über den Schultern höher
NZ=132                                                                  # Reihen bis ZC, darüber die Kuppel
v=np.arange(NV+1)
def strahl(i):                                                          # Reihe -> Ursprung und Richtung je Winkel
    if i<=NZ:
        u=i/NZ;z=hem+(ZC-hem)*u;return np.stack([0*z,CY(z),z],-1),np.stack([dx,dy,0*dx],-1)
    e=(i-NZ)/(NV-NZ)*np.pi/2*.985;c,s=np.cos(e),np.sin(e);return np.tile([0,CY(ZC),ZC],(NT,1)),np.stack([dx*c,dy*c,0*dx+s],-1)
OD=[strahl(i) for i in v];O=np.array([o for o,_ in OD]);Q=np.array([q for _,q in OD])  # [Reihe][Winkel]
# Hindernis: Haut entlang der Strahlen
def winkel(x,y):return np.arctan2(x/A,-y/B)
ob=np.full((NV+1,NT),-1.0)
ohr=(abs(r[:,0])>np.where((r[:,1]>-.080)&(r[:,1]<.008)&(r[:,2]>1.655)&(r[:,2]<1.752),.0665,.0745))&(r[:,1]>-.085)&(r[:,1]<.02)&(r[:,2]>1.64)&(r[:,2]<1.775);print('Ohr',ohr.sum(),r[ohr].min(0).round(3),r[ohr].max(0).round(3))
p=r[~ohr];ze=p[:,2]<=ZC;y0=CY(p[:,2]);t=np.where(ze,winkel(p[:,0],p[:,1]-y0),winkel(p[:,0],p[:,1]-CY(ZC)))
ti=np.round((t/(2*np.pi)+.5)*NT).astype(int)%NT;rad=np.where(ze,np.hypot(p[:,0],p[:,1]-y0),np.linalg.norm(p-[0,CY(ZC),ZC],axis=1))
el=np.arctan2(p[:,2]-ZC,np.hypot(p[:,0],p[:,1]-CY(ZC)));u=np.where(ze,(p[:,2]-hem[ti])/(ZC-hem[ti])*NZ,NZ+el/(np.pi/2*.985)*(NV-NZ));ri=np.round(u).astype(int)
hals=np.where(p[:,2]<1.60,.083,1.);ok=(ri>=0)&(ri<=NV)&(rad<hals);np.maximum.at(ob,(ri[ok],ti[ok]),rad[ok])
for _ in range(40):                                                     # Lücken im Raster schließen
    leer=ob<0
    if not leer.any():break
    s=np.zeros_like(ob);w=np.zeros_like(ob)
    for a,b in((0,1),(0,-1),(1,0),(-1,0)):
        q=np.roll(ob,b,1) if b else np.vstack([ob[1:],ob[-1:]]) if a>0 else np.vstack([ob[:1],ob[:-1]]);g=q>0;s+=np.where(g,q,0);w+=g
    ob=np.where(leer&(w>0),s/np.maximum(w,1),ob)
print('Hindernis',ob.min().round(4),ob.max().round(4))
# Membran: liegt auf der Haut auf, spannt über Augenhöhlen, Nasenflügel, Kinn; der Ringzug des Rippenstricks holt sie am Hals herein
gap=np.full((NV+1,NT),.0016)                                            # am Schädel liegt das Haar darunter: runder und voller als der kahle Kopf
_st=lambda a,b,x:(lambda t:t*t*(3-2*t))(np.clip((x-a)/(b-a),0,1));_z=X_z=np.where(v[:,None]<=NZ,hem[None]+(ZC-hem[None])*np.minimum(v,NZ)[:,None]/NZ,ZC+.09*np.sin(np.clip((v[:,None]-NZ)/(NV-NZ),0,1)*np.pi/2))
_h=_st(1.715,1.775,_z)*(.0045+.0055*_st(.95,.2,np.cos(th))[None])+_st(1.63,1.70,_z)*(1-_st(1.715,1.775,_z))*.0060*_st(.0,-.75,np.cos(th))[None];gap=gap+_h
R=ob+gap+.03
zugv=np.interp(v,[0,20,45,62,82,NZ,NV],[.00005,.00008,.00010,.00004,.00001,.00001,.00001])[:,None]
for it in range(5000):
    up=np.vstack([R[1:],2*R[-1:]-R[-2:-1]]);dn=np.vstack([2*R[:1]-R[1:2],R[:-1]]);h=(np.roll(R,1,1)+np.roll(R,-1,1))/2;R=np.maximum(ob+gap,.5*(up+dn)*.5+h*.5-zugv);R[-1]=R[-1].mean()
for it in range(6):                                                     # Kanten der Auflage weich, bleibt über der Haut
    up=np.vstack([R[1:],R[-1:]]);dn=np.vstack([R[:1],R[:-1]]);R=np.maximum(R,(up+dn+np.roll(R,1,1)+np.roll(R,-1,1))/4)
X=O+Q*R[...,None]
def laenge(a):return np.linalg.norm(np.diff(a,axis=0),axis=1).sum()
for i in(0,30,60,NZ*7//10,NZ,NZ+40):print('Reihe',i,'z %.3f Umfang %.3f'%(X[i,NT//2,2],np.linalg.norm(X[i]-np.roll(X[i],1,0),axis=1).sum()))
print('vorn Saum bis Scheitel',laenge(X[:,NT//2]).round(3),'hinten',laenge(X[:,0]).round(3))
pr=X[:,NT//2];print('Profil vorn y,z:',[(round(a,3),round(b,3)) for a,b in pr[::16,1:]]);print('Profil hinten',[(round(a,3),round(b,3)) for a,b in X[::16,0,1:]])
with open(D+'netz.bin','wb') as f_:f_.write(struct.pack('<II',NT,NV));f_.write(X.astype(np.float32).tobytes())
