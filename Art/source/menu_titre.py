import sys; sys.path.insert(0,'/home/user/art')
from chars import *
out,w,spp,font=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]),sys.argv[4]
reset(); R.seed(3); F=D.fonts.load(font)
def txt(ch,x,z,size,m,rot=0):
    c=D.curves.new('t','FONT'); c.body=ch; c.font=F; c.size=size; c.extrude=.12; c.bevel_depth=.022; c.bevel_resolution=4; c.align_x='CENTER'; c.offset=0
    t=D.objects.new('t',c); bpy.context.scene.collection.objects.link(t); bpy.context.view_layer.update()
    me=D.meshes.new_from_object(t.evaluated_get(bpy.context.evaluated_depsgraph_get())); D.objects.remove(t); me.materials.clear()
    o=D.objects.new('L',me); rm=o.modifiers.new('r','REMESH'); rm.mode='VOXEL'; rm.voxel_size=.013; rm.use_smooth_shade=True
    s=o.modifiers.new('s','SMOOTH'); s.factor=.5; s.iterations=4
    link(o,m,None,wob=.03,loc=(x,0,z),rot=(90,0,0)); o.rotation_euler=(math.radians(90),math.radians(rot),0); return o
def width(ch,size):
    c=D.curves.new('t','FONT'); c.body=ch; c.font=F; c.size=size; t=D.objects.new('t',c); bpy.context.scene.collection.objects.link(t); bpy.context.view_layer.update(); d=t.dimensions.x; D.objects.remove(t); return d
bo=mat('#f3e6c4',.7,scale=4,bump=.4); rd=mat('#e0523a',.75,scale=4,bump=.4)
def line_(word,z,size,m,gap=.09):
    ws=[width(c,size) for c in word]; tot=sum(ws)+gap*(len(word)-1); x=-tot/2
    for c,wd in zip(word,ws): txt(c,x+wd/2,z+R.uniform(-.04,.04),size*R.uniform(.97,1.04),m,R.uniform(-4,4)); x+=wd+gap
    return tot
line_('Why',1.5,1.75,bo)
# « Am I » : le I est un os
t=line_('Am',.36,1.35,bo); 
for o in D.objects:
    if o.name.startswith('L') and abs(o.location.z-.36)<.1: o.location.x-=.38
X=t/2+.32
tube([(X,0,.42),(X+.02,0,.72),(X,0,1.0)],[.135,.105,.135],bo,wob=.03)
for z in(.39,1.05):
    for q in(-1,1): sph((X+q*.1,0,z),(.13,.13,.13),bo,wob=.03)
line_('Here?',-.78,1.75,rd)
area((-3,-5,5),(0,0,.8),'#fff0d8',420,2.); area((4,-3,-2),(0,0,.5),'#ff8430',200,2.); area((3,2,4),(0,0,.8),'#6a9bd0',300,2.)
c=camera((0,-14,.95),(0,0,.95)); c.data.type='ORTHO'; c.data.ortho_scale=4.9
bpy.context.scene.render.film_transparent=True
s=bpy.context.scene
import lib; render(out,w,int(w*.92),spp,amb='#33485a',ambs=.4,glare=False)
