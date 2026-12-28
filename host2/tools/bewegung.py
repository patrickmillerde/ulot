# Bewegungsformen des Körpers: jede Form als Auslenkung (+1 / -1) der liegenden Grundhaltung, aus dem Skelett gerechnet.
# Aufruf: Blender -b --python tools/bewegung.py -- data/bewegung.bin <temporärer koerper.bin>
import sys,struct,array,math
ziel,temp=sys.argv[sys.argv.index('--')+1:][:2]
sys.argv=sys.argv[:sys.argv.index('--')+1]+[temp]
exec(open('tools/koerper.py').read())
dg=bpy.context.evaluated_depsgraph_get();NV=len(vb);order=[vi for (vi,_,_),_i in sorted(key.items(),key=lambda q:q[1])]
import numpy as np
order=np.array(order)
def snap():
    dg=bpy.context.evaluated_depsgraph_get();e=b.evaluated_get(dg);m=e.to_mesh();a=np.empty(len(m.vertices)*3,np.float32);m.vertices.foreach_get("co",a);a=a.reshape(-1,3)[order].copy();e.to_mesh_clear();return np.stack([a[:,0],a[:,2],-a[:,1]],1)
base={p.name:p.matrix_basis.copy() for p in P};W0={s:P["wrist"+s].head.copy() for s in(".L",".R")};R0={s:P["upperarm01"+s].matrix.to_quaternion() for s in(".L",".R")}
def reset():
    for p in P:p.matrix_basis=base[p.name]
    upd()
def arms():
    # Arme bleiben auf der Matratze liegen, nur die Schultern ziehen
    for s in(".L",".R"):
        p=P["upperarm01"+s];rot(p.name,R0[s]@p.matrix.to_quaternion().inverted());h=p.head;rot(p.name,(P["wrist"+s].head-h).rotation_difference(W0[s]-h))
SP=("spine05","spine04","spine03","spine02","spine01")
def fing(s,g):
    d=(P["finger3-1"+s].tail-P["finger3-1"+s].head).normalized();q=(P["finger2-1"+s].head-P["finger5-1"+s].head).normalized();n=d.cross(q).normalized()
    if n.y>0:n=-n
    for f in range(1,6):
        for k in(1,2,3):
            if f==1 and k==1:continue
            c=P["finger%d-%d%s"%(f,k,s)];e=(c.tail-c.head).normalized();ax(c.name,e.cross(n),g*(.55 if f==1 else .8+.09*f)*(.9,1.2,.8)[k-1])
def mode(i,w):
    if i==0:
        for n,a in(("neck01",7),("neck02",8),("neck03",9),("head",14)):ax(n,(0,0,1),a*w)
    elif i==1:
        for n,a in(("neck01",3),("neck02",3),("neck03",3),("head",5)):ax(n,(1,0,0),a*w)
    elif i==2:
        for n,a in(("neck01",3),("neck02",3),("head",5)):ax(n,(0,1,0),a*w)
    elif i==3:
        for n in SP:ax(n,(0,0,1),2.7*w)
        arms()
    elif i==4:
        for n in SP:ax(n,(0,1,0),2.1*w)
        arms()
    elif i==5:ax("clavicle.L",(0,1,0),9*w);arms()
    elif i==6:ax("clavicle.R",(0,1,0),9*w);arms()
    elif i==7:ax("lowerarm01.L",(0,1,0),12*w)
    elif i==8:ax("upperarm01.R",(0,1,0),5*w);ax("lowerarm01.R",(0,1,0),6*w)
    elif i==9:fing(".L",(30 if w>0 else 12)*w)
    elif i==10:fing(".R",(30 if w>0 else 12)*w)
    elif i==11:ax("wrist.L",(0,1,0),10*w)
    elif i==12:ax("wrist.R",(0,1,0),10*w)
    elif i==13:ax("jaw",(1,0,0),6*w)
    elif i==14:ax("jaw",(0,0,1),5*w)
    elif i==15:ax("upperleg01.L",(0,1,0),6*w);ax("upperleg01.L",(1,0,0),7*w);ax("lowerleg01.L",(1,0,0),-9*w)
    elif i==16:ax("upperleg01.R",(0,1,0),5*w);ax("upperleg01.R",(1,0,0),5*w);ax("lowerleg01.R",(1,0,0),-8*w)
    elif i==17:
        # Brücke: Gesäß und Hinterkopf bleiben auf dem Bett, die Wirbelsäule spannt sich als Bogen dazwischen
        A=46*w
        def bogen(f):
            reset();ax("root",(1,0,0),A)
            for s in(".L",".R"):ax("upperleg01"+s,(1,0,0),-A*1.02)
            for n,q in zip(SP,(.10,.24,.36,.40,.40)):ax(n,(1,0,0),-A*q*f)
            for n,q in(("neck01",.22),("neck02",.22),("neck03",.20),("head",.10)):ax(n,(1,0,0),-A*q*f)
            return -P["head"].head.y-.35*(P["head"].tail-P["head"].head).normalized().dot(Vector((0,1,0)))*0
        lo,hi=.3,2.0
        for _ in range(16):
            m=(lo+hi)/2
            if bogen(m)>KOPF:lo=m
            else:hi=m
        bogen((lo+hi)/2);print("BOGEN Faktor",w,round(lo,3));arms()
from mathutils import Vector
KOPF=-P["head"].head.y+.012
K=18;reset();g=snap();print("KNOCHEN",[p.name for p in P if "jaw" in p.name])
with open(ziel,"wb") as f:
    f.write(struct.pack("<II",NV,K))
    for i in range(K-1):
        for w in(1,-1):
            reset();mode(i,w);d=(snap()-g).astype(np.float32);f.write(d.tobytes());k=int(np.abs(d).sum(1).argmax());print("FORM",i,w,"max",np.round(d[k],3),"Mittel z",round(float(d[:,2].mean()),4))
    # Brücke geht nur in eine Richtung: Parabel durch halbe und ganze Auslenkung
    reset();mode(17,.5);dh=(snap()-g).astype(np.float32);J={n:P[n].head.copy() for n in("root","spine03","spine01","neck01","head")};reset();mode(17,1);d1=(snap()-g).astype(np.float32)
    f.write(d1.tobytes());f.write((3*d1-8*dh).astype(np.float32).tobytes())
    for n in J:h=P[n].head;print("BOGEN",n,"y",round(h.z,3),"hoch",round(-h.y,3))
    for a,z in((.95,1.05),(1.05,1.15),(1.15,1.25),(1.25,1.35),(1.35,1.45),(1.45,1.55),(1.6,1.8)):
        m=(g[:,1]>a)&(g[:,1]<z)&(np.abs(g[:,0])<.16);print("BOGEN y %.2f-%.2f Unterseite %.3f -> %.3f  Oberseite %.3f -> %.3f"%(a,z,g[m,2].min(),(g+d1)[m,2].min(),g[m,2].max(),(g+d1)[m,2].max()))
