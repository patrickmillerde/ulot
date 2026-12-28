# Gemeinsames Werkzeug für eigene Haltungen (LAGE=name). Aus einem Skript tools/lage_<name>.py benutzen:
#   exec(open('tools/lage.py').read())      legt den Menschen an wie tools/koerper.py (gleiche Punktfolge, gleiche UV)
#   def haltung(t): frei(); ... aim()/ax()/rot() ...; return RAUM      stellt das Skelett für die Zeit t und liefert die Lage im Raum (4x4)
#   schreibe('data/<name>', haltung, t0, t1, dt, tb, zieht)
# Skelett: MakeHuman-Standard. Figur steht in Blender aufrecht, z hoch, Gesicht nach -y, linker Arm (.L) bei +x.
# LIEGEND = Umrechnung wie in koerper.py (x bleibt, Kopf nach +y, Vorderseite nach +z). STEHEND = z bleibt hoch.
# RAUM bildet Blenderkoordinaten auf Raumkoordinaten ab: x quer zum Bett (Fensterwand x=-2), y zum Kopfende, z hoch, Boden -0,5, Matratze ~0.
import sys,os,struct,array,math,tempfile
_t=tempfile.mkdtemp();sys.argv=sys.argv[:sys.argv.index('--')+1]+[os.path.join(_t,'k.bin')] if '--' in sys.argv else sys.argv+['--',os.path.join(_t,'k.bin')]
exec(open('tools/koerper.py').read())
import numpy as np
from mathutils import Vector,Matrix,Quaternion
ORD=np.array([vi for (vi,_,_),_i in sorted(key.items(),key=lambda q:q[1])]);NV=len(vb);RUHE=np.array([m2.vertices[i].co[:] for i in ORD],np.float32) if False else None
LIEGEND=Matrix(((1,0,0,0),(0,0,1,0),(0,-1,0,0),(0,0,0,1)));STEHEND=Matrix.Identity(4)
GRUNDLIEGE={p.name:p.matrix_basis.copy() for p in P}
def frei():                      # gerade stehend, Arme schräg ab (Ruhelage des Skeletts)
    for p in P:p.matrix_basis.identity()
    upd()
def liegen():                    # die Rückenlage aus koerper.py
    for p in P:p.matrix_basis=GRUNDLIEGE[p.name]
    upd()
def mische(a,b,w):               # zwei gemerkte Stellungen verbinden (Drehungen über Quaternionen)
    for p in P:
        la,qa,sa=a[p.name].decompose();lb,qb,sb=b[p.name].decompose();p.matrix_basis=Matrix.LocRotScale(la.lerp(lb,w),qa.slerp(qb,w),sa.lerp(sb,w))
    upd()
def merke():return {p.name:p.matrix_basis.copy() for p in P}
def _netz(R):
    upd();dg=bpy.context.evaluated_depsgraph_get();e=b.evaluated_get(dg);m=e.to_mesh();n=len(m.vertices);a=np.empty(n*3,np.float32);c=np.empty(n*3,np.float32);m.vertices.foreach_get("co",a);m.vertices.foreach_get("normal",c);e.to_mesh_clear();R3=np.array(R.to_3x3(),np.float32);T=np.array(R.translation,np.float32)
    return a.reshape(-1,3)[ORD]@R3.T+T,c.reshape(-1,3)[ORD]@R3.T
def schreibe(ziel,haltung,t0,t1,dt,tb=None,zieht=None):
    """tb: Zeit der Grundhaltung, um die herum Stoff und Haare gebaut werden (sonst t1). zieht(ruhe NVx3, grund NVx3)->bool je Punkt: zieht Haare und Stoff mit (Arme, die durch die Luft gehen, besser False)."""
    os.makedirs(ziel,exist_ok=True);tb=t1 if tb is None else tb;alt=open(os.path.join(_t,'k.bin'),'rb').read();nv,nt,nj=struct.unpack('<III',alt[:12]);A=np.frombuffer(alt,np.float32,nv*8,12).reshape(nv,8).copy();ruhe=np.frombuffer(alt,np.float32,nv*3,len(alt)-nv*12).reshape(nv,3)
    R=haltung(tb);g,gn=_netz(R);A[:,:3]=g;A[:,3:6]=gn
    with open(ziel+'/koerper.bin','wb') as f:
        f.write(alt[:12]);f.write(A.tobytes());f.write(alt[12+nv*32:12+nv*32+nt*12])
        for n in J:h=R@P[n].head;f.write(struct.pack('<3f',*h));print('GELENK',n,[round(x,3) for x in h])
        f.write(ruhe.tobytes())
    print('GRUND min',g.min(0).round(3),'max',g.max(0).round(3))
    # Lider und Augäpfel wie tools/lider.py, in der Grundhaltung
    kb=b.data.shape_keys.key_blocks;zu={k.name:k.value for k in kb if 'closure' in k.name}
    for n in zu:kb[n].value=0
    p1,n1=_netz(R)
    for n,v in zu.items():kb[n].value=v
    d=np.linalg.norm(p1-g,axis=1);ix=np.nonzero(d>2e-6)[0]
    ref=np.empty(len(b.data.vertices)*3,np.float32);kb[0].data.foreach_get("co",ref);bas=ref.reshape(-1,3).copy();mix=bas.copy()
    for k in kb[1:]:
        if k.value==0 or 'closure' in k.name:continue
        c=np.empty_like(ref);k.data.foreach_get("co",c);mix+=(c.reshape(-1,3)-bas)*k.value
    aug=[];R3=R.to_3x3()
    for s in("l","r"):
        gi=[vg for vg in b.vertex_groups if vg.name=="helper-%s-eye"%s][0].index;id_=[v.index for v in b.data.vertices if any(w.group==gi and w.weight>.5 for w in v.groups)];q=mix[id_];c=(q.max(0)+q.min(0))/2;rad=float(np.linalg.norm(q-c,axis=1).mean());B_=P["head"];M_=R@B_.matrix@B_.bone.matrix_local.inverted();w=M_@Vector(c.tolist());f_=(M_.to_3x3()@Vector((0,-1,0))).normalized();u=(M_.to_3x3()@Vector((0,0,1))).normalized();aug.append([*w,rad,*f_,*u])
    with open(ziel+'/lider.bin','wb') as f:
        f.write(struct.pack("<II",len(ix),len(aug)));f.write(ix.astype(np.uint32).tobytes());f.write((p1-g)[ix].astype(np.float32).tobytes());f.write((n1-gn)[ix].astype(np.float32).tobytes())
        for a in aug:f.write(struct.pack("<10f",*a))
    # Folge der Stellungen
    ts=[t0] if t1<=t0 else [t0+(t1-t0)*i/max(1,round((t1-t0)/dt)) for i in range(max(1,round((t1-t0)/dt))+1)];D=[]
    for t in ts:p_,n_=_netz(haltung(t));D.append(((p_-g),n_))
    sk=max(1e-4,max(float(np.abs(x[0]).max()) for x in D))/32000
    z=np.ones(nv,np.uint8) if zieht is None else np.asarray(zieht(ruhe,g)).astype(np.uint8)
    with open(ziel+'/bewegung.bin','wb') as f:
        f.write(struct.pack('<IIf',nv,len(ts),sk));f.write(np.array(ts,np.float32).tobytes());f.write(z.tobytes())
        for dp,nn in D:f.write(np.concatenate([np.round(dp/sk),np.round(nn*32000)],1).astype(np.int16).tobytes())
    print('LAGE',ziel,'Stellungen',len(ts),'größte Auslenkung',round(sk*32000,3),'m, zieht',round(float(z.mean()),2))
