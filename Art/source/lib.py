import bpy, math, random
from mathutils import Vector, Matrix, Euler
R=random.Random(7)
D=bpy.data
def reset():
    bpy.ops.wm.read_factory_settings(use_empty=True); MATS.clear(); global TEX; TEX=None
MATS={}; TEX=None
def lin(h):
    h=h.lstrip('#'); c=[int(h[i:i+2],16)/255 for i in (0,2,4)]
    return tuple((x/12.92 if x<=.04045 else ((x+.055)/1.055)**2.4) for x in c)
def mat(hexc,rough=.75,metal=0.,emit=0.,wear=1.,bump=.25,scale=6.,alpha=1.):
    k=(hexc,rough,metal,emit,wear,bump,scale,alpha)
    if k in MATS: return MATS[k]
    emit=min(emit,1.25)
    m=D.materials.new('M_'+hexc.strip('#')); m.use_nodes=True
    nt=m.node_tree; N=nt.nodes; L=nt.links; b=N['Principled BSDF']; c=lin(hexc)
    b.inputs['Roughness'].default_value=rough; b.inputs['Metallic'].default_value=metal
    if emit:
        b.inputs['Base Color'].default_value=(0,0,0,1); b.inputs['Specular IOR Level'].default_value=0; b.inputs['Emission Color'].default_value=(*c,1); b.inputs['Emission Strength'].default_value=emit
    else:
        # peinture à la main : taches, creux sombres, arêtes usées
        tc=N.new('ShaderNodeTexCoord')
        n=N.new('ShaderNodeTexNoise'); n.inputs['Scale'].default_value=scale; n.inputs['Detail'].default_value=3; L.new(tc.outputs['Object'],n.inputs['Vector'])
        r=N.new('ShaderNodeValToRGB'); r.color_ramp.elements[0].position=.3; r.color_ramp.elements[1].position=.72
        r.color_ramp.elements[0].color=(c[0]*.72,c[1]*.7,c[2]*.78,1); r.color_ramp.elements[1].color=(min(1,c[0]*1.25),min(1,c[1]*1.2),min(1,c[2]*1.12),1)
        L.new(n.outputs['Fac'],r.inputs['Fac'])
        g=N.new('ShaderNodeNewGeometry'); p=N.new('ShaderNodeValToRGB'); e=p.color_ramp.elements
        e[0].position=.44; e[0].color=(.35,.33,.42,1); e[1].position=.5; e[1].color=(1,1,1,1)
        x=e.new(.58); x.color=(1+1.1*wear,1+1.*wear,1+.85*wear,1)
        L.new(g.outputs['Pointiness'],p.inputs['Fac'])
        mx=N.new('ShaderNodeMix'); mx.data_type='RGBA'; mx.blend_type='MULTIPLY'; mx.inputs[0].default_value=1
        L.new(r.outputs[0],mx.inputs[6]); L.new(p.outputs[0],mx.inputs[7]); L.new(mx.outputs[2],b.inputs['Base Color'])
        if bump:
            bp=N.new('ShaderNodeBump'); bp.inputs['Strength'].default_value=bump; bp.inputs['Distance'].default_value=.03
            n2=N.new('ShaderNodeTexNoise'); n2.inputs['Scale'].default_value=scale*2.2; n2.inputs['Detail'].default_value=4; L.new(tc.outputs['Object'],n2.inputs['Vector'])
            L.new(n2.outputs['Fac'],bp.inputs['Height']); L.new(bp.outputs[0],b.inputs['Normal'])
    if alpha<1: b.inputs['Alpha'].default_value=alpha
    MATS[k]=m; return m
def tex():
    global TEX
    if TEX is None: TEX=D.textures.new('c','CLOUDS'); TEX.noise_scale=.28
    return TEX
def link(o,m=None,parent=None,sub=0,bevel=0,wob=0.,smooth=True,loc=(0,0,0),rot=(0,0,0),scale=(1,1,1)):
    bpy.context.scene.collection.objects.link(o)
    o.location=loc; o.rotation_euler=[math.radians(a) for a in rot]; o.scale=scale if hasattr(scale,'__len__') else (scale,)*3
    if m: o.data.materials.append(m)
    if bevel:
        b=o.modifiers.new('b','BEVEL'); b.width=bevel; b.segments=3; b.limit_method='ANGLE'; b.angle_limit=.6
    if sub:
        s=o.modifiers.new('s','SUBSURF'); s.levels=s.render_levels=sub
    if wob and o.type=='MESH':
        d=o.modifiers.new('d','DISPLACE'); d.texture=tex(); d.strength=wob; d.mid_level=.5; d.texture_coords='GLOBAL'
    if smooth and o.type=='MESH':
        for p in o.data.polygons: p.use_smooth=True
    if parent: o.parent=parent
    return o
def mesh(v,f): 
    me=D.meshes.new('m'); me.from_pydata(v,[],f); me.update(); return D.objects.new('o',me)
def empty(name,parent=None,loc=(0,0,0),rot=(0,0,0),scale=1):
    o=D.objects.new(name,None); bpy.context.scene.collection.objects.link(o); o.location=loc; o.rotation_euler=[math.radians(a) for a in rot]; o.scale=(scale,)*3
    if parent: o.parent=parent
    return o
def lathe(prof,m,parent=None,seg=32,**k):
    v=[];f=[];n=len(prof)
    for (r,z) in prof:
        for i in range(seg):
            a=2*math.pi*i/seg; v.append((r*math.cos(a),r*math.sin(a),z))
    for j in range(n-1):
        for i in range(seg):
            a=j*seg+i;b=j*seg+(i+1)%seg; f.append((a,b,b+seg,a+seg))
    if k.get('smooth',True) and seg>=20 and 'sub' not in k and n<12: k['sub']=1; k.pop('bevel',None)
    if prof[0][0]>1e-3: f.append(tuple(reversed(range(seg))))
    if prof[-1][0]>1e-3: f.append(tuple(range((n-1)*seg,n*seg)))
    return link(mesh(v,f),m,parent,**k)
def shell(prof,m,parent=None,th=.03,seg=32,arc=(0,360),jag=0,**k):
    """surface de révolution ouverte et épaissie ; jag = bas déchiré"""
    v=[];f=[];n=len(prof); full=arc[1]-arc[0]>=360; c=seg if full else seg+1
    for j,(r,z) in enumerate(prof):
        for i in range(c):
            a=math.radians(arc[0]+(arc[1]-arc[0])*i/seg); zz=z+(jag*(R.random()-.3) if j==0 else 0)
            v.append((r*math.cos(a),r*math.sin(a),zz))
    for j in range(n-1):
        for i in range(seg):
            a=j*c+i;b=j*c+(i+1)%c; f.append((a,b,b+c,a+c))
    o=mesh(v,f); s=o.modifiers.new('t','SOLIDIFY'); s.thickness=th; s.offset=0
    return link(o,m,parent,**k)
def sph(loc,sc,m,parent=None,rot=(0,0,0),wob=0.,seg=32,**k):
    p=[(math.sin(math.pi*i/16),-math.cos(math.pi*i/16)) for i in range(17)]; p[0]=(0.0005,-1);p[-1]=(0.0005,1)
    return lathe(p,m,parent,seg=seg,loc=loc,rot=rot,scale=sc,wob=wob,**k)
def cyl(loc,r0,r1,h,m,parent=None,rot=(0,0,0),bevel=.015,seg=28,**k):
    return lathe([(r0,0),((r0*2+r1)/3,h/3),((r0+r1*2)/3,h*2/3),(r1,h)],m,parent,seg=seg,loc=loc,rot=rot,bevel=bevel,**k)
def box(loc,s,m,parent=None,rot=(0,0,0),bevel=.03,wob=0.,taper=1.,sub=0,smooth=False,**k):
    x,y,z=[a/2 for a in s]; t=taper
    v=[(-x,-y,-z),(x,-y,-z),(x,y,-z),(-x,y,-z),(-x*t,-y*t,z),(x*t,-y*t,z),(x*t,y*t,z),(-x*t,y*t,z)]
    f=[(3,2,1,0),(4,5,6,7),(0,1,5,4),(1,2,6,5),(2,3,7,6),(3,0,4,7)]
    return link(mesh(v,f),m,parent,loc=loc,rot=rot,bevel=bevel,wob=wob,sub=sub,smooth=True,**k)
def tube(pts,rad,m,parent=None,res=5,cyc=False,**k):
    c=D.curves.new('c','CURVE'); c.dimensions='3D'; c.bevel_depth=1; c.bevel_resolution=res; c.use_fill_caps=True; c.resolution_u=10
    s=c.splines.new('BEZIER'); s.bezier_points.add(len(pts)-1); s.use_cyclic_u=cyc
    for i,(p,b) in enumerate(zip(pts,s.bezier_points)):
        b.co=p; b.handle_left_type=b.handle_right_type='AUTO'; b.radius=rad[i] if hasattr(rad,'__len__') else rad
    t=D.objects.new('t',c); bpy.context.scene.collection.objects.link(t); bpy.context.view_layer.update()
    me=D.meshes.new_from_object(t.evaluated_get(bpy.context.evaluated_depsgraph_get())); D.objects.remove(t); me.materials.clear()
    return link(D.objects.new('tube',me),m,parent,**k)
def torus(loc,r,t,m,parent=None,rot=(0,0,0),**k):
    v=[];f=[];A=40;B=12
    for i in range(A):
        for j in range(B):
            a=2*math.pi*i/A;b=2*math.pi*j/B; v.append(((r+t*math.cos(b))*math.cos(a),(r+t*math.cos(b))*math.sin(a),t*math.sin(b)))
            f.append((i*B+j,((i+1)%A)*B+j,((i+1)%A)*B+(j+1)%B,i*B+(j+1)%B))
    return link(mesh(v,f),m,parent,loc=loc,rot=rot,**k)
def poly(pts,th,m,parent=None,bevel=.015,**k):
    """contour 2D (x,z) extrudé en y"""
    n=len(pts); v=[(x,-th/2,z) for x,z in pts]+[(x,th/2,z) for x,z in pts]
    f=[tuple(range(n)),tuple(reversed(range(n,2*n)))]+[((i+1)%n,i,i+n,(i+1)%n+n) for i in range(n)]
    return link(mesh(v,f),m,parent,bevel=bevel,**k)
def plight(loc,col,e,r=.15,parent=None):
    l=D.lights.new('p','POINT'); l.color=lin(col); l.energy=e; l.shadow_soft_size=r
    o=D.objects.new('p',l); bpy.context.scene.collection.objects.link(o); o.location=loc
    if parent:o.parent=parent
    return o
def area(loc,target,col,e,size):
    l=D.lights.new('a','AREA'); l.color=lin(col); l.energy=e; l.size=size
    o=D.objects.new('a',l); bpy.context.scene.collection.objects.link(o); o.location=loc
    o.rotation_euler=(Vector(target)-Vector(loc)).to_track_quat('-Z','Y').to_euler(); return o
def camera(loc,target,lens=50,fov=None):
    c=D.cameras.new('c'); c.lens=lens
    if fov: c.angle=math.radians(fov)
    o=D.objects.new('c',c); bpy.context.scene.collection.objects.link(o); o.location=loc
    o.rotation_euler=(Vector(target)-Vector(loc)).to_track_quat('-Z','Y').to_euler(); bpy.context.scene.camera=o; return o
def render(path,w=1280,h=720,spp=40,amb='#1a2340',ambs=.25,expo=0.,look='None',glare=True):
    s=bpy.context.scene; s.render.engine='CYCLES'; s.cycles.device='CPU'; s.cycles.samples=spp; s.cycles.use_denoising=True
    s.cycles.use_adaptive_sampling=True; s.cycles.adaptive_threshold=.05; s.cycles.max_bounces=5; s.cycles.sample_clamp_indirect=3
    s.render.resolution_x=w; s.render.resolution_y=h; s.render.filepath=path; s.render.image_settings.file_format='PNG'
    s.render.threads_mode='AUTO'; s.view_settings.view_transform='Khronos PBR Neutral'; s.view_settings.look=look; s.view_settings.exposure=expo
    if not s.world:
        s.world=D.worlds.new('w'); s.world.use_nodes=True
    bg=s.world.node_tree.nodes.get('Background') or s.world.node_tree.nodes.new('ShaderNodeBackground')
    out=s.world.node_tree.nodes.get('World Output') or s.world.node_tree.nodes.new('ShaderNodeOutputWorld')
    s.world.node_tree.links.new(bg.outputs[0],out.inputs[0])
    bg.inputs[0].default_value=(*lin(amb),1); bg.inputs[1].default_value=ambs
    bpy.ops.render.render(write_still=True)
    if glare: bloom(path)
setup_only=False
def bloom(path):
    from PIL import Image, ImageFilter, ImageChops
    im=Image.open(path).convert('RGB'); w,h=im.size
    q=im.resize((w//4,h//4)).point(lambda x:max(0,int((x-185)*2.2)))
    a=q.filter(ImageFilter.GaussianBlur(w/4/60)).resize((w,h),Image.BICUBIC).point(lambda x:int(x*.45))
    b=q.filter(ImageFilter.GaussianBlur(w/4/18)).resize((w,h),Image.BICUBIC).point(lambda x:int(x*.4))
    ImageChops.screen(ImageChops.screen(im,a),b).save(path)
