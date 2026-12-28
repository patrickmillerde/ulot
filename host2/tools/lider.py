# Lider auf: Auslenkung und neue Normale je Hautpunkt gegenüber dem geschlossenen Auge, dazu Lage der Augäpfel in der liegenden Haltung.
# Aufruf: Blender -b --python tools/lider.py -- data/lider.bin <temporärer koerper.bin>
import sys,array,struct
ziel,temp=sys.argv[sys.argv.index('--')+1:][:2]
sys.argv=sys.argv[:sys.argv.index('--')+1]+[temp]
exec(open('tools/koerper.py').read())
import numpy as np
order=np.array([vi for (vi,_,_),_i in sorted(key.items(),key=lambda q:q[1])])
def snap():
    bpy.context.view_layer.update();dg=bpy.context.evaluated_depsgraph_get();e=b.evaluated_get(dg);m=e.to_mesh();a=np.empty(len(m.vertices)*3,np.float32);m.vertices.foreach_get("co",a);n=np.empty(len(m.vertices)*3,np.float32);m.vertices.foreach_get("normal",n);r=[]
    for q in(a,n):q=q.reshape(-1,3)[order];r.append(np.stack([q[:,0],q[:,2],-q[:,1]],1).copy())
    e.to_mesh_clear();return r
p0,n0=snap();kb=b.data.shape_keys.key_blocks;print("SCHLUESSEL",[k.name for k in kb if 'clos' in k.name])
for k in kb:
    if 'closure' in k.name:k.value=0
p1,n1=snap();d=np.linalg.norm(p1-p0,axis=1);ix=np.nonzero(d>2e-6)[0]
print("LIDER",len(ix),"max",d.max(),[bn.name for bn in r_.pose.bones if 'eye' in bn.name] if 'r_' in globals() else [x.name for x in P if 'eye' in x.name])
# Augäpfel aus dem Hilfsnetz des Grundkörpers
mix=np.array([v.co[:] for v in b.data.vertices],np.float32);ref=np.empty(len(b.data.vertices)*3,np.float32)
kb0=kb[0];kb0.data.foreach_get("co",ref);base_=ref.reshape(-1,3).copy();mix=base_.copy()
for k in kb[1:]:
    if k.value==0 or 'closure' in k.name:continue
    c=np.empty_like(ref);k.data.foreach_get("co",c);mix+=(c.reshape(-1,3)-base_)*k.value
aug=[]
for s,bone in(("l",".L"),("r",".R")):
    g=[vg for vg in b.vertex_groups if vg.name=="helper-%s-eye"%s]
    if not g:print("kein Hilfsauge",[vg.name for vg in b.vertex_groups if 'eye' in vg.name][:20]);continue
    gi=g[0].index;id_=[v.index for v in b.data.vertices if any(w.group==gi and w.weight>.5 for w in v.groups)]
    q=mix[id_];c=(q.max(0)+q.min(0))/2;R=float(np.linalg.norm(q-c,axis=1).mean());B_=P["head"];M_=B_.matrix@B_.bone.matrix_local.inverted()
    w=M_@V(c.tolist());f=(M_.to_3x3()@V((0,-1,0))).normalized();u=(M_.to_3x3()@V((0,0,1))).normalized();print("AUGE",s,len(id_),"Mitte",[round(float(x),4) for x in c],"Radius",round(R,5));aug.append([w.x,w.z,-w.y,R,f.x,f.z,-f.y,u.x,u.z,-u.y])
with open(ziel,"wb") as f:
    f.write(struct.pack("<II",len(ix),len(aug)));f.write(ix.astype(np.uint32).tobytes());f.write((p1-p0)[ix].astype(np.float32).tobytes());f.write((n1-n0)[ix].astype(np.float32).tobytes())
    for a in aug:f.write(struct.pack("<10f",*a))
