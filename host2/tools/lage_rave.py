# LAGE=rave: er tanzt, von hinten gesehen. Bewegung aus tools/tanz.py (er), Haut aus tools/koerper.py über tools/lage.py.
# Aufruf: /Applications/Blender.app/Contents/MacOS/Blender -b --python tools/lage_rave.py
exec(open('tools/lage.py').read())
sys.path.insert(0,os.path.abspath('tools'))
import tanz
B_=r.data.bones;namen=[x.name for x in B_];SK=tanz.Skelett(namen,[namen.index(x.parent.name) if x.parent else -1 for x in B_],[list(x.head_local) for x in B_],[list(x.tail_local) for x in B_])
for x in B_:x.use_connect if False else None
LB=[np.array(x.matrix_local) for x in B_];LI=[np.linalg.inv(m) for m in LB]
RAUM=Matrix(((-1,0,0,0),(0,-1,0,0),(0,0,1,-.5),(0,0,0,1)))
def haltung(t):
    tanz.er(SK,t/tanz.BEAT);G=[]
    for k,nm in enumerate(namen):
        m=np.eye(4);m[:3,:3]=SK.R[k]@LB[k][:3,:3];m[:3,3]=SK.h[k];G.append(m);q=SK.vat[k];rel=LB[k] if q<0 else LI[q]@LB[k];ber=G[k] if q<0 else np.linalg.inv(G[q])@G[k];P[nm].matrix_basis=Matrix((np.linalg.inv(rel)@ber).tolist())
    upd();return RAUM
D8=tanz.BEAT/4;K_=43
def zieht(ruhe,grund):x=np.abs(ruhe[:,0]);return ~((x>.20)&(ruhe[:,2]<1.36)&(ruhe[:,2]>.7)) # Arme gehen durch die Luft
schreibe('data/rave',haltung,-D8,-D8+(K_-1)*D8,D8,tanz.BEAT*1.5,zieht)
# Für die Hose: Grundnetz und Knochen, gleiches Format wie tanz.bin
kb=b.data.shape_keys.key_blocks;a=np.empty(len(b.data.vertices)*3,np.float32);kb[0].data.foreach_get('co',a);g0=a.copy();m0=a.copy()
for k in kb[1:]:
    if k.value:c=np.empty_like(a);k.data.foreach_get('co',c);m0+=(c-g0)*k.value
NV0=struct.unpack('<4I',open('data/rave/leute.bin','rb').read(16))[1];FB=.125;N0=int(round((11+4)/FB))+1
with open('data/rave/er.bin','wb') as f:
    f.write(struct.pack('<2I2f',NV0,N0,-4*tanz.BEAT,FB*tanz.BEAT));f.write(m0.reshape(-1,3)[:NV0].tobytes());f.write(np.array([[*x.head_local,*x.tail_local] for x in B_],np.float32).tobytes())
    for k in range(N0):tanz.er(SK,-4+k*FB);f.write(tanz.quat(SK.R).tobytes());f.write(SK.h.astype(np.float32).tobytes())
# Probe: stimmt die eigene Rechnung mit Blender überein?
haltung(1.);e_=max(float((P[nm].head-Vector(SK.h[k].tolist())).length) for k,nm in enumerate(namen));print('ABWEICHUNG Skelett',round(e_*1000,3),'mm')
