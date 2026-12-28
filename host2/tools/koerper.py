# Holt den Menschen aus MakeHuman/MPFB (CC0), legt ihn schlafend hin und schreibt ein einfaches Binärnetz für den C++-Teil.
# Aufruf: Blender -b --python tools/koerper.py -- data/koerper.bin [vorschau.png]
import bpy,sys,math,struct,os,array
from mathutils import Vector as V,Matrix as M,Quaternion as Q
from bl_ext.blender_org.mpfb.services.humanservice import HumanService
from bl_ext.blender_org.mpfb.services.targetservice import TargetService
import bl_ext.blender_org.mpfb as mp
out=sys.argv[sys.argv.index('--')+1:]
for o in list(bpy.data.objects):bpy.data.objects.remove(o)
# Erfundene Figur, Mitte zwanzig: schmal, sehnig, übernächtigt
macro={"gender":1.0,"age":.52,"muscle":.50,"weight":.04,"proportions":.60,"height":.57,"cupsize":.5,"firmness":.5,"race":{"asian":.05,"caucasian":.90,"african":.05}}
b=HumanService.create_human(scale=.1,macro_detail_dict=macro)
T=os.path.join(os.path.dirname(mp.__file__),"data","targets","expression","units","caucasian")
for n in("eye-left-closure","eye-right-closure"):TargetService.load_target(b,os.path.join(T,n+".target.gz"),weight=1.0,name=n)
D=os.path.join(os.path.dirname(mp.__file__),"data","targets")
for n,w in(("cheek/l-cheek-volume-decr",.75),("cheek/r-cheek-volume-decr",.70),("cheek/l-cheek-bones-incr",.45),("cheek/r-cheek-bones-incr",.45),("cheek/l-cheek-inner-decr",.35),("cheek/r-cheek-inner-decr",.35),("eyes/l-eye-bag-incr",.55),("eyes/r-eye-bag-incr",.62),("eyes/l-eye-push1-in",.25),("eyes/r-eye-push1-in",.25),("chin/chin-width-decr",.30),("chin/chin-height-incr",.22),("mouth/mouth-angles-down",.30),("mouth/mouth-lowerlip-volume-incr",.20),("neck/measure-neck-circ-decr",.35),
    # Kein Gesicht ist symmetrisch; Lippen stehen einen Spalt offen, Stirn arbeitet
    ("expression/units/caucasian/mouth-open",.065),("expression/units/caucasian/mouth-parling",.24),("expression/units/caucasian/eyebrows-left-inner-up",.30),("expression/units/caucasian/eyebrows-right-down",.25),
    ("asym/asym-jaw-1-l",.45),("asym/asym-mouth-1-r",.45),("asym/asym-nose-2-r",.45),("asym/asym-brown-1-r",.45),("asym/asym-cheek-1-l",.40),("asym/asym-eye-3-r",.35),("asym/asym-ear-1-l",.4),
    ("nose/nose-hump-incr",.22),("nose/nose-point-width-incr",.15),("mouth/mouth-upperlip-volume-incr",.22),("mouth/mouth-cupidsbow-incr",.30),("mouth/mouth-philtrum-volume-incr",.30)):
    f=os.path.join(D,n+".target.gz")
    if os.path.exists(f):TargetService.load_target(b,f,weight=w,name=n.replace("/","-"))
    else:print("fehlt",n)
r=HumanService.add_builtin_rig(b,"default");bpy.context.view_layer.update();P=r.pose.bones
def upd():bpy.context.view_layer.update()
def rot(n,q):p=P[n];h=p.head.copy();p.matrix=M.Translation(h)@q.to_matrix().to_4x4()@M.Translation(-h)@p.matrix;upd()
def ax(n,a,deg):rot(n,Q(V(a),math.radians(deg)))
def aim(n,d,roll=0):p=P[n];c=(p.tail-p.head).normalized();d=V(d).normalized();rot(n,Q(d,math.radians(roll))@c.rotation_difference(d))
# Rumpf: leicht verdreht und geneigt, niemand liegt symmetrisch
for n,s,t in(("spine05",1.5,-2),("spine04",1.5,-1.5),("spine03",1.5,0),("spine02",1,2),("spine01",.5,2)):ax(n,(0,1,0),s);ax(n,(0,0,1),t)
ax("clavicle.L",(0,1,0),-9);ax("clavicle.R",(0,1,0),6)
# Arme offen, Hände weit außen
def arm(s,ua,fa,ha,tw,roll):
    aim("shoulder01"+s,(P["shoulder01"+s].tail-P["shoulder01"+s].head).normalized()*.6+V(ua).normalized()*.4)
    aim("upperarm01"+s,ua,tw*.5);aim("upperarm02"+s,ua,tw*.5);aim("lowerarm01"+s,fa,roll*.4);aim("lowerarm02"+s,fa,roll*.4);aim("wrist"+s,ha,roll*.2)
arm(".L",(.90,.13,-.10),(.40,.0,.915),(.22,-.06,.97),-40,-30)
arm(".R",(-.80,.13,-.60),(-.90,-.02,-.42),(-.93,.0,-.33),40,40)
def fingers(s,curl,thumb):
    # Beugung zur Handfläche; die Handfläche zeigt nach oben (MakeHuman: -y)
    d=(P["finger3-1"+s].tail-P["finger3-1"+s].head).normalized();q=(P["finger2-1"+s].head-P["finger5-1"+s].head).normalized();n=d.cross(q).normalized()
    if n.y>0:n=-n
    for f in range(2,6):
        c=P["finger%d-1%s"%(f,s)];e=(c.tail-c.head).normalized();aim("finger%d-1%s"%(f,s),e*.38+d*.62)
        for k in(1,2,3):
            c=P["finger%d-%d%s"%(f,k,s)];e=(c.tail-c.head).normalized();ax(c.name,e.cross(n),curl[f-2]*(.8,1.25,.75)[k-1])
    c=P["finger1-1"+s];e=(c.tail-c.head).normalized();aim(c.name,e*.6+d*.45+n*.25)
    for k in(2,3):c=P["finger1-%d%s"%(k,s)];e=(c.tail-c.head).normalized();ax(c.name,e.cross(d*.8+n*.4),thumb)
fingers(".L",(20,26,31,35),13);fingers(".R",(15,22,28,34),11)
# Kopf zur Seite gesunken
for n,a in(("neck01",9),("neck02",10),("neck03",11),("head",15)):ax(n,(0,0,1),a)
for n in("neck01","neck02","neck03"):ax(n,(1,0,0),6.5)
ax("head",(0,1,0),-7);ax("neck02",(0,1,0),-4)
# Beine: eins gestreckt, eins angewinkelt nach außen
aim("upperleg01.L",(.38,.0,-.92),12);aim("upperleg02.L",(.46,-.10,-.88),14);aim("lowerleg01.L",(-.40,.06,-.91));aim("lowerleg02.L",(-.40,.06,-.91));aim("foot.L",(.35,-.55,-.75))
aim("upperleg01.R",(-.12,.0,-.99),-8);aim("upperleg02.R",(-.13,-.01,-.99),-8);aim("lowerleg01.R",(-.10,.03,-.99));aim("lowerleg02.R",(-.10,.03,-.99));aim("foot.R",(-.35,-.62,-.70))
s=b.modifiers.new("fein","SUBSURF");s.levels=3;s.render_levels=3
dg=bpy.context.evaluated_depsgraph_get();e=b.evaluated_get(dg);m=e.to_mesh();m.calc_loop_triangles();uv=m.uv_layers.active.data
# Ecken nach (Punkt,UV) zusammenfassen; Bettkoordinaten: x bleibt, Kopf nach +y, Vorderseite nach +z
key={};vb=[];ib=array.array('I')
for t in m.loop_triangles:
    for l in t.loops:
        vi=m.loops[l].vertex_index;u=uv[l].uv;k=(vi,round(u.x,5),round(u.y,5));i=key.get(k)
        if i is None:
            i=key[k]=len(vb);c=m.vertices[vi].co;n=m.vertices[vi].normal;vb.append((c.x,c.z,-c.y,n.x,n.z,-n.y,u.x,u.y))
        ib.append(i)
J=("head","neck01","spine01","spine02","upperarm01.L","lowerarm01.L","wrist.L","upperarm01.R","lowerarm01.R","wrist.R","finger3-3.L","finger3-3.R","upperleg01.L","upperleg01.R")
with open(out[0],"wb") as f:
    f.write(struct.pack("<III",len(vb),len(ib)//3,len(J)));f.write(array.array('f',[x for v in vb for x in v]).tobytes());f.write(ib.tobytes())
    for n in J:h=P[n].head;f.write(struct.pack("<3f",h.x,h.z,-h.y))
# Ruhelage (für Haare, Brauen, Bartschatten)
for md in b.modifiers:
    if md.type=='ARMATURE':md.show_viewport=False
bpy.context.view_layer.update();dg=bpy.context.evaluated_depsgraph_get();e2=b.evaluated_get(dg);m2=e2.to_mesh()
with open(out[0],"ab") as f:f.write(array.array('f',[c for (vi,_,_),_i in sorted(key.items(),key=lambda q:q[1]) for c in m2.vertices[vi].co]).tobytes())
print("KOERPER",len(vb),len(ib)//3,"min",[round(min(v[i] for v in vb),3) for i in range(3)],"max",[round(max(v[i] for v in vb),3) for i in range(3)])
for n in J:h=P[n].head;print("  ",n,round(h.x,3),round(h.z,3),round(-h.y,3))
for md in b.modifiers:
    if md.type=='ARMATURE':md.show_viewport=True
if len(out)>1:
    sc=bpy.context.scene;cam=bpy.data.objects.new("c",bpy.data.cameras.new("c"));sc.collection.objects.link(cam);cam.data.type='ORTHO';cam.data.ortho_scale=2.1;cam.location=(0,-5,.95);cam.rotation_euler=(math.pi/2,0,0);sc.camera=cam
    r.hide_render=True;sc.render.engine='BLENDER_WORKBENCH';sc.display.shading.light='STUDIO';sc.display.shading.show_cavity=True;sc.render.resolution_x=1200;sc.render.resolution_y=1200;sc.render.filepath=os.path.abspath(out[1]);bpy.ops.render.render(write_still=True)
    cam.location=(0,.95-.95,-5+.9);cam.rotation_euler=(0,0,0)
