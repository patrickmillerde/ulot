# Die Menge: holt verschiedene erwachsene Körper aus MPFB (CC0) und schreibt sie roh (Grundnetz, Gewichte, Knochen) nach data/rave/leute.bin.
# Haltung, Kleidung und Haare entstehen danach in tools/tanz.py (Bewegung) und src/menge.cpp (Stoff, Haar).
# Aufruf (einmal, rund 20 s): /Applications/Blender.app/Contents/MacOS/Blender -b --python tools/menge.py
import bpy,os,struct
import numpy as np
from bl_ext.blender_org.mpfb.services.humanservice import HumanService
ZIEL='data/rave/leute.bin';os.makedirs('data/rave',exist_ok=True)
# Geschlecht, Alter (.5=25, .61=39), Muskeln, Gewicht, Proportion, Größe, asiatisch, europäisch, afrikanisch
L=[(1,.52,.50,.45,.55,.56,.1,.8,.1),(0,.51,.45,.38,.60,.56,.1,.85,.05),(1,.55,.55,.55,.50,.62,.05,.9,.05),(1,.57,.75,.62,.55,.53,.0,.3,.7),
   (0,.50,.55,.42,.65,.50,.6,.35,.05),(1,.59,.45,.88,.40,.56,.2,.6,.2),(1,.51,.40,.30,.55,.58,.7,.25,.05),(0,.53,.50,.50,.60,.57,.05,.45,.5),
   (1,.54,.60,.48,.55,.50,.05,.9,.05),(0,.56,.45,.58,.50,.52,.1,.85,.05),(1,.50,.72,.28,.62,.60,.05,.35,.6),(0,.60,.50,.45,.55,.59,.1,.8,.1),
   (1,.61,.50,.66,.45,.53,.1,.85,.05),(1,.53,.42,.36,.55,.635,.05,.9,.05),(0,.52,.55,.66,.55,.50,.05,.2,.75),(1,.56,.62,.52,.55,.57,.4,.5,.1)]
def werte(b): # Grundnetz mit allen Formen, ohne Skelett
    kb=b.data.shape_keys.key_blocks if b.data.shape_keys else None;n=len(b.data.vertices);a=np.empty(n*3,np.float32)
    if not kb:b.data.vertices.foreach_get('co',a);return a.reshape(-1,3)
    kb[0].data.foreach_get('co',a);g=a.copy();m=a.copy()
    for k in kb[1:]:
        if k.value:c=np.empty_like(a);k.data.foreach_get('co',c);m+=(c-g)*k.value
    return m.reshape(-1,3)
def main():
    aus=[];kopf=None
    for li,q in enumerate(L):
        for o in list(bpy.data.objects):bpy.data.objects.remove(o)
        b=HumanService.create_human(scale=.1,macro_detail_dict={"gender":q[0],"age":q[1],"muscle":q[2],"weight":q[3],"proportions":q[4],"height":q[5],"cupsize":.45,"firmness":.6,"race":{"asian":q[6],"caucasian":q[7],"african":q[8]}})
        r=HumanService.add_builtin_rig(b,"default");bpy.context.view_layer.update();v=werte(b);B=r.data.bones;namen=[x.name for x in B]
        if kopf is None:
            gi={g.name:g.index for g in b.vertex_groups};leib=gi['body'];NV=1+max(x.index for x in b.data.vertices if any(w.group==leib and w.weight>.5 for w in x.groups))
            tri=[]
            for p in b.data.polygons:
                if max(p.vertices)<NV:
                    e=list(p.vertices);tri+=[(e[0],e[1],e[2]),(e[0],e[2],e[3])] if len(e)==4 else [tuple(e)]
            W=np.zeros((NV,4),np.float32);J=np.zeros((NV,4),np.int32);S=np.zeros(NV,np.float32);bi={gi[n]:k for k,n in enumerate(namen) if n in gi}
            for x in b.data.vertices[:NV]:
                w=sorted(((g.weight,bi[g.group]) for g in x.groups if g.group in bi),reverse=True)[:4];s=sum(a for a,_ in w) or 1
                for k,(a,j) in enumerate(w):W[x.index,k]=a/s;J[x.index,k]=j
                S[x.index]=max([g.weight for g in x.groups if g.group==gi['scalp']],default=0)
            kopf=(NV,np.array(tri,np.int32),W,J,S,namen,[namen.index(x.parent.name) if x.parent else -1 for x in B])
        assert namen==kopf[5]
        k=np.array([[*x.head_local,*x.tail_local] for x in B],np.float32);aus.append((v[:kopf[0]].copy(),k));print('MENSCH',li,'Höhe',round(float(np.ptp(v[:kopf[0],2])),3),'min z',round(float(v[:kopf[0],2].min()),3))
    NV,tri,W,J,S,namen,vat=kopf
    with open(ZIEL,'wb') as f:
        f.write(struct.pack('<4I',len(aus),NV,len(tri),len(namen)));f.write(tri.tobytes());f.write(W.tobytes());f.write(J.tobytes());f.write(S.tobytes());f.write(np.array(vat,np.int32).tobytes())
        for n in namen:f.write(n.encode().ljust(24,b'\0'))
        for v,k in aus:f.write(v.tobytes());f.write(k.tobytes())
    print('MENGE',len(aus),NV,len(tri),len(namen))
if __name__=='__main__':main()
