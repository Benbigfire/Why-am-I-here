"""Pâte à modeler pour les icônes : matière marbrée, traces de doigts, éclairage et rendu transparent."""
import sys, os, math
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'source'))
import lib
from lib import *
CLAY={}
def clay(a, b=None, c=None, rough=.52, metal=0., emit=0., scale=2.4, bump=1., cut=(.40,.60), prints=1., spec=.45):
    """a, b, c : teintes marbrées (b = veines, c = petites touches). emit = lueur de la pâte claire."""
    k=(a,b,c,rough,metal,emit,scale,bump,cut,prints)
    if k in CLAY: return CLAY[k]
    m=D.materials.new('A_'+a.strip('#')); m.use_nodes=True; nt=m.node_tree; N=nt.nodes; L=nt.links; p=N['Principled BSDF']
    p.inputs['Roughness'].default_value=rough; p.inputs['Metallic'].default_value=metal; p.inputs['Specular IOR Level'].default_value=spec
    if not metal:
        p.inputs['Subsurface Weight'].default_value=.12; p.inputs['Subsurface Radius'].default_value=(.12,.06,.04); p.inputs['Subsurface Scale'].default_value=.5
        p.inputs['Coat Weight'].default_value=.12; p.inputs['Coat Roughness'].default_value=.35
    g=N.new('ShaderNodeNewGeometry'); P=g.outputs['Position']
    def noise(s,d=3.,dist=0.):
        n=N.new('ShaderNodeTexNoise'); n.inputs['Scale'].default_value=s; n.inputs['Detail'].default_value=d; n.inputs['Distortion'].default_value=dist; L.new(P,n.inputs['Vector']); return n.outputs['Fac']
    def ramp(f,stops):
        r=N.new('ShaderNodeValToRGB'); e=r.color_ramp.elements
        while len(e)<len(stops): e.new(.5)
        for x,(pos,col) in zip(e,stops): x.position=pos; x.color=(*col,1)
        L.new(f,r.inputs['Fac']); return r.outputs[0]
    def mix(f,x,y,mode='MIX'):
        q=N.new('ShaderNodeMix'); q.data_type='RGBA'; q.blend_type=mode
        if hasattr(f,'node'): L.new(f,q.inputs[0])
        else: q.inputs[0].default_value=f
        for v,i in((x,6),(y,7)):
            if hasattr(v,'node'): L.new(v,q.inputs[i])
            else: q.inputs[i].default_value=(*v,1)
        return q.outputs[2]
    def math_(op,x,y):
        q=N.new('ShaderNodeMath'); q.operation=op
        for v,i in((x,0),(y,1)):
            if hasattr(v,'node'): L.new(v,q.inputs[i])
            else: q.inputs[i].default_value=v
        return q.outputs[0]
    A=lin(a); col=ramp(noise(scale*.9,2),[(.3,[x*.74 for x in A]),(.7,[min(1,x*1.18+.01) for x in A])])
    if b: col=mix(ramp(noise(scale,2.5,1.3),[(cut[0],(0,0,0)),(cut[1],(1,1,1))]),col,lin(b))
    if c: col=mix(ramp(noise(scale*1.7,2,1.8),[(.58,(0,0,0)),(.68,(1,1,1))]),col,lin(c))
    # creux sombres et arêtes pincées plus claires
    cav=ramp(g.outputs['Pointiness'],[(.43,(.42,.36,.48)),(.5,(1,1,1)),(.57,(1.35,1.3,1.22))]); base=mix(1.,col,cav,'MULTIPLY')
    L.new(base,p.inputs['Base Color'])
    if emit: L.new(base,p.inputs['Emission Color']); p.inputs['Emission Strength'].default_value=emit
    # relief : bosses du modelage, coups de pouce, empreintes digitales par plaques, grain
    w=N.new('ShaderNodeTexWave'); w.wave_type='RINGS'; w.rings_direction='SPHERICAL'; w.inputs['Scale'].default_value=9.; w.inputs['Distortion'].default_value=5.; w.inputs['Detail'].default_value=1.; w.inputs['Detail Scale'].default_value=.7
    mp=N.new('ShaderNodeMapping'); mp.inputs['Location'].default_value=(.31,.2,-.23); L.new(P,mp.inputs['Vector']); L.new(mp.outputs[0],w.inputs['Vector'])
    mask=ramp(noise(2.6,0),[(.5,(0,0,0)),(.6,(1,1,1))])
    v=N.new('ShaderNodeTexVoronoi'); v.feature='SMOOTH_F1'; v.inputs['Scale'].default_value=4.2; v.inputs['Smoothness'].default_value=.6; L.new(P,v.inputs['Vector'])
    h=math_('ADD',math_('MULTIPLY',noise(5,2),.9),math_('MULTIPLY',v.outputs['Distance'],.55))
    h=math_('ADD',h,math_('MULTIPLY',math_('MULTIPLY',w.outputs['Fac'],mask),.075*prints)); h=math_('ADD',h,math_('MULTIPLY',noise(38,2),.07))
    bp=N.new('ShaderNodeBump'); bp.inputs['Strength'].default_value=min(1,.62*bump); bp.inputs['Distance'].default_value=.1
    L.new(h,bp.inputs['Height']); L.new(bp.outputs[0],p.inputs['Normal'])
    CLAY[k]=m; return m
def reset_():
    reset(); CLAY.clear(); R.seed(7)
def bow(pts,rad,m,**k): return tube(pts,rad,m,res=7,**k)
def flame(x,z,h,w,m,lean=0.,y=0.,curl=.25,wob=.03):
    """langue de feu en goutte tordue"""
    return tube([(x,y,z),(x-lean*.25*h-curl*.12*h,y,z+h*.3),(x+curl*.16*h+lean*.3*h,y,z+h*.66),(x+lean*h,y,z+h)],[w*.62,w,w*.5,.004],m,res=8,wob=wob)
def drop(x,z,s,m,rot=0.,y=0.,sq=1.):
    """goutte, pointe vers le haut"""
    p=[(.0005,-1)]+[(math.sin(a)*1.,-math.cos(a)) for a in [math.pi*i/14 for i in range(1,9)]]+[(.82,.62),(.52,1.12),(.24,1.62),(.0005,2.05)]
    return lathe(p,m,None,seg=32,loc=(x,y,z),rot=(0,rot,0),scale=(s*sq,s*.8,s),wob=s*.08)
def star(x,z,r,m,y=0.,rot=0.,n=5,k=.5,th=.16,bevel=.05):
    pts=[]
    for i in range(2*n):
        a=math.pi/2+math.radians(rot)+math.pi*i/n; q=r if i%2==0 else r*k; pts.append((q*math.cos(a),q*math.sin(a)))
    return puff(pts,th,m,loc=(x,y,z),bevel=bevel)
def puff(pts,th,m,loc=(0,0,0),rot=(0,0,0),bevel=.05,wob=.02,sub=1,scale=1):
    """contour (x,z) en pâte épaisse aux bords arrondis"""
    a=sum(pts[i][0]*pts[(i+1)%len(pts)][1]-pts[(i+1)%len(pts)][0]*pts[i][1] for i in range(len(pts)))
    if a<0: pts=pts[::-1]
    o=poly(pts,th,m,None,bevel=0,loc=loc,rot=rot,scale=scale,smooth=True)
    b=o.modifiers.new('b','BEVEL'); b.width=min(bevel,th*.48); b.segments=5; b.limit_method='ANGLE'; b.angle_limit=.9; b.harden_normals=False
    r=o.modifiers.new('r','REMESH'); r.mode='VOXEL'; r.voxel_size=.014; r.use_smooth_shade=True
    s=o.modifiers.new('s','SMOOTH'); s.factor=.5; s.iterations=6
    if wob: d=o.modifiers.new('d','DISPLACE'); d.texture=tex(); d.strength=wob; d.mid_level=.5; d.texture_coords='GLOBAL'
    return o
def bolt(m,pts=None,th=.2,loc=(0,0,0),rot=(0,0,0),scale=1.):
    pts=pts or [(.12,1.),(-.42,-.02),(-.08,.02),(-.3,-1.),(.44,.2),(.08,.14),(.42,.92)]
    return puff(pts,th,m,loc=loc,rot=rot,scale=scale,bevel=.07)
def lights(tint='#7a5cff',key=1.,rim=1.):
    area((-2.6,-4.2,3.6),(0,0,0),'#fff0dc',330*key,2.2); area((3.4,-2.,.2),(0,0,0),tint,90*rim,2.5)
    area((2.2,2.6,2.6),(0,0,0),'#ffd9a8',330*rim,1.6); area((-3.,2.2,-1.),(0,0,0),tint,230*rim,1.8)
def shoot(path,size=512,spp=48,cam=1.,look=(0,0,0),tilt=.0,outline=.013,amb='#3a3350',ambs=.55):
    s=bpy.context.scene; s.render.film_transparent=True; s.render.image_settings.color_mode='RGBA'
    c=camera((0,-7.2,tilt*7.2),look,85); c.data.type='ORTHO'; c.data.ortho_scale=2.2*cam
    bpy.context.view_layer.update()
    render(path,*(size if isinstance(size,tuple) else (size,size)),spp,amb=amb,ambs=ambs,glare=False); finish(path,outline)
def finish(path,outline):
    """liseré sombre fin : l'icône se détache sur n'importe quel fond"""
    from PIL import Image, ImageFilter
    im=Image.open(path).convert('RGBA')
    if not outline: return
    n=max(1,round(im.width*outline)); al=im.getchannel('A'); d=al.filter(ImageFilter.GaussianBlur(n*.8)).point(lambda v:min(255,int(v*3.2)))
    bg=Image.new('RGBA',im.size,(24,14,30,0)); bg.putalpha(d); bg.alpha_composite(im); bg.save(path)
