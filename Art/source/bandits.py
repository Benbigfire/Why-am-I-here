"""Hors-la-loi du train : trois bandits (revolver, fusil, dynamite), le cheval et sa selle, le bandit en selle, le galop.
Mêmes règles que chars.py : morceaux séparés, pivot à l'articulation, visage vers -Y, pieds à z=0, un seul détail ridicule par personnage.
Couleurs : argile ardoise comme les petits ennemis (sobre.py), pour que les héros restent les seuls à porter une couleur vive ; seuls les yeux et ce qui brûle brillent.
  bandit(loc,yaw,scale,variante='revolver',pose='vise',tir=False)      poses : POSES
  cheval(loc,yaw,scale,robe='bai',phase=None)                          phase : 0 à 1 du galop, None = debout
  monte(loc,yaw,scale,robe='bai',variante='revolver',phase=0.,pose='selle_vise',poussiere=True)
  galop(r,phase) et  trot(r,t) reposent les morceaux : appeler à chaque image pour animer."""
import lib, chars
from lib import *
from chars import rig,void,bone,faces,disc,oval,moustache
P={'manteau':'#7889a8','ombre':'#4c5873','chapeau':'#56658a','clair':'#c3cde0','chemise':'#94a2bd','cuir':'#5b586b','boucle':'#c3cbd8','acier':'#7f8a9c','crosse':'#8c8795'}
ROBES={'bai':('#8a6450','#3c3038','#c9b8a4'),'creme':('#c4b49c','#6b5a52','#8c7a6c'),'noir':('#4e505f','#2c2c3a','#a9adba')}   # poil, crins, bout du nez et balzanes
YEUX='#ffb42e'
COUPE=dict(long=.475,evase=.235,dechire=1.,ouvert=34)   # le manteau : longueur, ampleur du bas, bord déchiré, demi-ouverture devant (degrés)
c=lambda k,rough=.85,metal=0.,**q:mat(P[k],rough,metal,**{'bump':.55,'scale':8.,**q})
acier=lambda:c('acier',.42,.55); cuir=lambda:c('cuir',.75); boucle=lambda:c('boucle',.4,.5)
# ---------------------------------------------------------------- outils
def surface(fn,nu,nv,m,parent=None,th=.03,ferme=True,**k):
    """nappe épaissie : fn(u,v) -> (x,y,z), u de 0 à 1 (fait le tour si ferme), v de 0 à 1"""
    nc=nu if ferme else nu+1; v=[fn(i/nu,j/nv) for j in range(nv+1) for i in range(nc)]; f=[]
    for j in range(nv):
        for i in range(nu): a=j*nc+i; b=j*nc+(i+1)%nc; f.append((a,b,b+nc,a+nc))
    o=mesh(v,f)
    if th: s=o.modifiers.new('t','SOLIDIFY'); s.thickness=th; s.offset=0
    return link(o,m,parent,**k)
def fonte(objs,m,parent,vox=.028,lisse=6,wob=.012):
    """fond des morceaux en une seule masse d'argile, comme des boules pressées ensemble ; objs dans le repère du parent"""
    bpy.context.view_layer.update(); dg=bpy.context.evaluated_depsgraph_get(); V=[];F=[]; inv=parent.matrix_world.inverted() if parent else Matrix()
    for o in objs:
        me=o.evaluated_get(dg).data; n=len(V); M=inv@o.matrix_world; V+=[tuple(M@v.co) for v in me.vertices]; F+=[[n+i for i in p.vertices] for p in me.polygons]
    for o in objs: D.objects.remove(o)
    t=mesh(V,F); bpy.context.scene.collection.objects.link(t)
    r=t.modifiers.new('r','REMESH'); r.mode='VOXEL'; r.voxel_size=vox
    s=t.modifiers.new('s','SMOOTH'); s.factor=.6; s.iterations=lisse
    bpy.context.view_layer.update(); me=D.meshes.new_from_object(t.evaluated_get(bpy.context.evaluated_depsgraph_get())); D.objects.remove(t); me.materials.clear()
    return link(D.objects.new('fonte',me),m,parent,wob=wob)
def rot(e,x=0,y=0,z=0): e.rotation_euler=[math.radians(a) for a in(x,y,z)]
# ---------------------------------------------------------------- chapeaux (origine : tour de tête)
def bord(h,R0,R1,m,cote=.17,avant=.05,arriere=-.02,th=.035,wob=.02):
    """bord mou : relevé sur les côtés, un peu devant pour laisser voir les yeux"""
    def f(u,v):
        a=2*math.pi*u; x,y=math.cos(a),math.sin(a); r=R0+(R1-R0)*v; av=max(0,-y); ar=max(0,y)
        return (r*x*(1-.10*v*x*x),r*y*(1.08+.06*ar),v**1.7*(cote*abs(x)**2.4+avant*av**2+arriere*ar**2))
    return surface(f,44,6,m,h,th=th,wob=wob)
def calotte(h,R,H,m,pince=.09,haut=.8):
    """calotte pincée devant et creusée sur le dessus"""
    n=[(1,0),(1.0,.18),(.97,.42),(.92,.66),(haut,.88),(haut*.72,.99),(haut*.36,1.02),(.001,1.02)]
    def f(u,v):
        i=min(int(v*7),6); k=v*7-i; r=n[i][0]*(1-k)+n[i+1][0]*k; z=(n[i][1]*(1-k)+n[i+1][1]*k)*H; a=2*math.pi*u; x,y=r*R*math.cos(a),r*R*1.08*math.sin(a); q=z/H
        z-=pince*q**3*math.exp(-(x/(R*.33))**2)*(1-.25*y/R); av=max(0,-y/R)*q**2; x*=1-.42*av*av
        return (x,y,z)
    return surface(f,40,14,m,h,th=0,wob=.018)
def trou(h,x,y,z,s=.034):
    """trou de balle : pastille noire, bourrelet d'argile"""
    d=Vector((x,y,0)).normalized(); a=math.degrees(math.atan2(d.y,d.x)); e=empty('trou',h,(x,y,z),(0,90,a)); sph((0,0,0),(s,s,.014),void(),e,seg=14); torus((0,0,.0),s,.011,c('clair',.8),e)
def chapeau_cowboy(h):
    m=c('chapeau',.9); bord(h,.25,.56,m,.21,.11,-.05); calotte(h,.275,.36,m)
    torus((0,0,.045),.285,.032,c('clair',.85),h,scale=(1,1.08,.95)); trou(h,.10,-.268,.19); trou(h,-.17,-.225,.155,.028)
def chapeau_tuyau(h):
    m=c('chapeau',.85); bord(h,.24,.47,m,.10,.04,-.01)
    lathe([(.262,.0),(.25,.12),(.268,.26),(.245,.38),(.285,.52),(.30,.60),(.0005,.60)],m,h,wob=.03); torus((0,0,.05),.266,.035,c('clair',.85),h)
    tube([(0,.24,.50),(0,.285,.60),(0,.27,.70)],.035,c('chapeau',.85),h); e=empty('couvercle',h,(0,.255,.585),(-50,0,6)); lathe([(.0005,-.02),(.29,-.02),(.305,.01),(.29,.035),(.0005,.04)],m,e,loc=(0,-.29,.0),wob=.015)   # dessus ouvert comme une boîte de conserve
    for x in(-.1,0,.1): tube([(x,-.0,.62),(x*1.2,-.04,.72),(x*1.8-.02,-.02,.78)],[.03,.03,.005],c('clair',.9),h)  # la paille qui dépasse
    box((.13,-.245,.33),(.13,.04,.12),c('manteau'),h,rot=(4,10,28),bevel=.012)
def chapeau_melon(h):
    m=c('chapeau',.8); bord(h,.23,.40,m,.09,.05,.05); lathe([(.255,0),(.262,.10),(.235,.21),(.15,.285),(.0005,.31)],m,h,wob=.018); torus((0,0,.04),.262,.028,c('clair',.85),h)
    tube([(0,0,.29),(.02,.02,.42),(.10,.03,.47),(.15,.0,.56)],.018,c('clair',.95),h); braise(h,(.155,-.005,.575),1.)   # mèche allumée : il s'est coiffé d'une bombe
def braise(h,p,s=1.):
    lathe([(.0005,-1),(.62,-.45),(.5,.2),(.0005,1.25)],mat('#ff8a1e',emit=3),h,loc=p,scale=(.055*s,.055*s,.085*s),seg=14)
    for i in range(6):
        a=i*1.05; sph((p[0]+.10*s*math.cos(a),p[1]+.05*s*math.sin(a*2),p[2]+.09*s*math.sin(a)+.03),(.014*s,)*3,mat('#ffd070',emit=3),h,seg=8)
# ---------------------------------------------------------------- armes (origine : la main ; canon vers -Y)
def eclair(w,y,z,s=1.):
    e=empty('eclair',w,(0,y,z)); 
    for i in range(7):
        a=i*2*math.pi/7; l=.26 if i%2 else .17; lathe([(1,0),(.7,.4),(.0005,1)],mat('#ff9a2a',emit=2.6),e,rot=(90-0,0,0),scale=(.045*s,.045*s,l*s),seg=10).rotation_euler=Vector((math.cos(a)*.8,-1,math.sin(a)*.8)).to_track_quat('Z','Y').to_euler()
    lathe([(1,0),(.9,.3),(.0005,1)],mat('#ffe9a8',emit=5),e,rot=(90,0,0),scale=(.08*s,.08*s,.42*s),seg=14); sph((0,-.03,0),(.1*s,.1*s,.1*s),mat('#ffe9a8',emit=5),e,seg=16); plight((0,-.2,.05),'#ffa040',14*s,.12,e); return e
def revolver(w,s=1.35):
    e=empty('rev',w,scale=s); A=acier(); B=c('ombre',.4,.5)
    tube([(0,.05,.03),(0,.09,-.05),(0,.14,-.15)],[.036,.045,.055],c('crosse',.6),e,scale=(.8,1,1))
    box((0,-.06,.085),(.062,.24,.09),A,e,bevel=.022); lathe([(.0005,-.075),(.07,-.07),(.076,0),(.07,.07),(.0005,.075)],B,e,loc=(0,-.08,.095),rot=(90,0,0))
    for i in range(6): a=i*math.pi/3; sph((.07*math.cos(a),-.08,.095+.07*math.sin(a)),(.014,.055,.014),A,e,seg=10)
    cyl((0,-.16,.115),.04,.043,.36,A,e,rot=(90,0,0)); cyl((0,-.17,.065),.02,.02,.2,A,e,rot=(90,0,0)); torus((0,-.52,.115),.043,.014,A,e,rot=(90,0,0)); cyl((0,-.515,.115),.03,.03,.025,void(),e,rot=(90,0,0),bevel=0)
    box((0,-.48,.17),(.016,.05,.035),A,e,bevel=.006); tube([(0,.05,.12),(0,.085,.16),(0,.12,.165)],[.02,.017,.012],A,e); torus((0,-.02,.012),.036,.009,A,e,rot=(0,90,0)); return (-.55*s,.115*s)
def tromblon(w,s=1.):
    e=empty('tro',w,scale=s); A=acier(); W=c('crosse',.7)
    tube([(0,-.45,.06),(0,-.1,.055),(0,.08,.03),(0,.26,-.03),(0,.42,-.07)],[.04,.055,.05,.07,.095],W,e,scale=(.75,1,1)); box((0,.45,-.075),(.085,.03,.19),A,e,bevel=.012)
    lathe([(.05,0),(.046,.35),(.05,.62),(.085,.78),(.135,.88),(.145,.90),(.12,.89),(.06,.78),(.0005,.74)],A,e,loc=(0,-.02,.105),rot=(90,0,0),wob=.008); sph((0,-.875,.105),(.122,.03,.122),void(),e,seg=20)
    for y in(-.2,-.42,-.6): torus((0,y,.10),.055,.014,boucle(),e,rot=(90,0,0))
    tube([(0,.02,.12),(0,.06,.18),(0,.02,.21)],[.022,.018,.014],A,e); torus((0,.0,.0),.04,.01,A,e,rot=(0,90,0)); return (-.92*s,.105*s)
def dynamite(w,s=1.,n=3,feu=True):
    e=empty('dyn',w,scale=s); m=mat('#a8604e',.85)
    for i in range(n): a=i*2*math.pi/3+.5; q=.062 if n>1 else 0; x,y=q*math.cos(a),q*math.sin(a); cyl((x,y,-.17),.058,.058,.36,m,e,wob=.008); cyl((x,y,.185),.05,.045,.012,c('clair',.9),e)
    for z in(-.09,.09): torus((0,0,z),.11 if n>1 else .058,.016,c('clair',.9),e)
    tube([(0,0,.18),(.02,0,.28),(.09,-.02,.32),(.13,-.03,.4)],.013,c('clair',.95),e)
    if feu: braise(e,(.135,-.03,.42),1.15); plight((.14,-.12,.46),'#ff9a40',4,.08,e)
# ---------------------------------------------------------------- bandit
# mains (x,y,z), angle de l'arme, penché du corps, tête, pieds (y,z,angle)
POSES={
 'repos':dict(L=(-.40,-.10,.38),R=(.42,-.20,.41),arme=(8,0,0),corps=(0,0,0),tete=(-14,0,0),G=(0,0,0),Dr=(0,0,0)),
 'vise':dict(L=(-.42,.12,.50),R=(.22,-.52,.66),arme=(0,0,0),corps=(5,0,16),tete=(-16,0,-12),G=(-.14,0,0),Dr=(.13,0,0)),
 'deux_mains':dict(L=(-.10,-.62,.62),R=(.27,-.26,.60),arme=(0,0,-14),corps=(4,0,20),tete=(-15,4,-18),G=(-.15,0,0),Dr=(.14,0,0)),
 'court':dict(L=(-.38,-.34,.52),R=(.44,.16,.44),arme=(-24,0,0),corps=(17,0,-10),tete=(-28,0,8),G=(-.24,.13,-24),Dr=(.26,.09,42)),
 'accroupi':dict(L=(-.44,-.14,.24),R=(.24,-.50,.60),arme=(4,0,0),corps=(12,0,12),tete=(-24,0,-10),G=(-.2,0,0),Dr=(.2,.06,40)),
 'lance':dict(L=(-.40,-.46,.60),R=(.46,.18,1.14),arme=(24,14,0),corps=(-10,0,-16),tete=(-10,0,14),G=(-.20,.10,-24),Dr=(.16,0,0)),
 'saute':dict(L=(-.56,-.10,.74),R=(.52,-.22,.72),arme=(-20,0,0),corps=(14,0,-8),tete=(-26,0,6),G=(-.26,.30,-30),Dr=(.20,.42,48),z=.34),
 'touche':dict(L=(-.54,-.16,.80),R=(.56,-.06,.70),arme=(-50,30,0),corps=(-24,0,12),tete=(-6,10,-10),G=(-.20,.12,-34),Dr=(.05,0,-8),z=.03,visage='touche'),
 'selle_vise':dict(L=(-.16,-.46,.40),R=(.40,-.46,.70),arme=(0,0,0),corps=(12,0,6),tete=(-24,0,-6),selle=1),
 'selle_cote':dict(L=(-.14,-.46,.40),R=(.60,-.16,.72),arme=(-6,0,78),corps=(10,4,14),tete=(-20,0,44),selle=1),
 'selle_lance':dict(L=(-.16,-.46,.40),R=(.46,.16,1.12),arme=(20,14,0),corps=(4,0,-10),tete=(-18,0,20),selle=1),
}
POSES['selle_repos']=dict(POSES['repos'],selle=1)   # à cheval dans le jeu : les bras au repos, animés par le code
PRISE={'revolver':(0,-.115,.075),'fusil':(0,-.02,-.05),'dynamite':(0,-.085,.05)}   # où glisser l'arme pour que la crosse soit dans la paume, doigts autour
def tenir(w,variante,k=1.): e=w.children[0]; e.location=Vector(PRISE[variante])*k
ARME={'revolver':revolver,'fusil':tromblon,'dynamite':dynamite}; COIFFE={'revolver':chapeau_cowboy,'fusil':chapeau_tuyau,'dynamite':chapeau_melon}
def botte(e,z=0,selle=False):
    m=cuir(); lathe([(.0005,0),(.86,0),(1.,.3),(.86,.75),(.5,1.),(.0005,1.06)],m,e,scale=(.108,.185,.115),loc=(0,-.055,.02),wob=.008); box((0,.06,.018),(.12,.09,.045),c('ombre'),e,bevel=.014)
    lathe([(.082,.05),(.084,.16),(.104,.25),(.108,.275),(.0005,.27)],m,e,loc=(0,.03,0),wob=.01); torus((0,.03,.275),.1,.014,c('clair',.8),e)
    tube([(-.085,.04,.075),(0,.135,.08),(.085,.04,.075)],.012,boucle(),e); cyl((-.008,.175,.08),.045,.045,.014,boucle(),e,rot=(0,90,0),seg=7,smooth=False,bevel=0)
    if selle: s=-1 if e.location.x>0 else 1; tube([(0,.03,.22),(s*.03,-.07,.42),(s*.15,-.05,.56),(s*.33,.03,.60)],[.085,.115,.13,.13],c('ombre',.9),e,wob=.012)
def bras_(r,cote,ep,main):
    """bras d'un seul morceau, pivot à l'épaule ; rend le repère de la main"""
    e=empty('bras',r.body,ep); r[cote]=e; d=Vector(main)-Vector(ep); s=1 if ep[0]>0 else -1; m=c('manteau',.9)
    mid=d*.5+Vector((s*.07,.03,-.07)); q=d-(d-mid).normalized()*.05
    tube([(0,0,0),tuple(mid),tuple(q)],[.098,.088,.10],m,e,wob=.018)
    sph((-s*.012,0,-.004),(.118,.112,.114),m,e,seg=20)   # l'épaule : une boule autour du pivot, le bras reste collé au corps dans tous les gestes
    k=empty('m',e,tuple(d)); k.rotation_euler=(d-mid).to_track_quat('Z','Y').to_euler(); torus((0,0,-.045),.082,.03,c('ombre'),k,wob=.006)
    h=empty('main',e,tuple(d)); sph((0,0,0),(.09,.095,.088),cuir(),h,wob=.012)
    sph((-s*.07,-.03,.045),(.032,.045,.034),cuir(),h,seg=12)
    for i in range(3): sph((s*.03,-.07,.05-.045*i),(.058,.04,.027),cuir(),h,seg=12)
    for o in h.children: o['franc']=True
    r['main_'+cote]=h; return h
def bandit(loc=(0,0,0),yaw=0,scale=1.,variante='revolver',pose=None,tir=False,vent=0.):
    if pose is None: pose='repos'
    if pose=='vise' and variante=='fusil': pose='deux_mains'
    p=dict(POSES[pose]); selle=p.get('selle')
    if pose.endswith('repos') and variante=='fusil': p.update(R=(.40,-.24,.42),arme=(-78,16,0))
    if pose.endswith('repos') and variante=='dynamite': p.update(R=(.50,-.20,.52),arme=(6,14,0))
    if variante=='fusil' and pose=='selle_vise': p.update(L=(.10,-.74,.90),R=(.34,-.36,.82),arme=(0,0,-12))
    r=rig('bandit',loc,yaw,scale); b=r.body; r['pose']=None; gros={'dynamite':1.16,'fusil':.92}.get(variante,1.); haut={'dynamite':.93,'fusil':1.05}.get(variante,1.)
    M=c('manteau',.92); O=c('ombre',.92); vent=vent or (1. if pose=='court' or selle else .35)
    for s,n,k in((-1,'footL','G'),(1,'footR','Dr')):
        q=p.get(k,(0,0,0)); e=empty(n,b if selle else r.root,(s*.44,-.05,-.34) if selle else (s*.155,q[0],q[1]),(8,0,s*14) if selle else (q[2],0,s*12)); r[n]=e; botte(e,selle=selle)
    if not selle:   # pantalon : deux boudins qui partent vers les bottes
        for s,k in((-1,'G'),(1,'Dr')): q=p[k]; tube([(s*.1,0,.36),(s*.14,q[0]*.45+.0,.27+q[1]*.4),(s*.155,q[0]*.9+.02,.2+q[1])],[.115,.105,.088],c('ombre',.95),b,wob=.012)
    t=empty('tronc',b,(0,0,0),scale=1); t.scale=(gros,gros,haut)
    lathe([(.0005,.2),(.19,.2),(.225,.3),(.235,.42),(.2,.55),(.12,.65),(.0005,.67)],c('chemise',.9),t,wob=.012)
    # cache-poussière : ouvert devant, bas déchiré, pans soulevés par le vent
    def pan(u,v):
        a=math.radians(-90+COUPE['ouvert']+(360-2*COUPE['ouvert'])*u); R0=.158+COUPE['evase']*(1-v)**.8+.02*math.sin(a*5)*(1-v); z=.645-COUPE['long']*(1-v); ar=max(0,math.sin(a)); w=vent*(1-v)**1.6*ar
        if v==0: z+=COUPE['dechire']*(.055*math.sin(u*37)+.04*math.sin(u*83+1))
        return (R0*math.cos(a),R0*.94*math.sin(a)+.24*w,z+.17*w)
    surface(pan,46,9,M,t,th=.034,ferme=False,wob=.028)
    for s in(-1,1): tube([(s*.09,-.165,.62),(s*.145,-.215,.52),(s*.15,-.245,.42)],[.045,.055,.012],O,t,scale=(1,1,1))   # revers
    torus((0,0,.60),.165,.05,O,t,wob=.012)
    # ceinturon et cartouchière
    torus((0,0,.325),.238,.03,cuir(),t); box((0,-.25,.325),(.13,.045,.10),boucle(),t,bevel=.018); box((0,-.272,.325),(.07,.02,.045),cuir(),t,bevel=.008)
    k=empty('cart',t,(0,-.0,.44),(0,-38,0)); tube([(.30*math.cos(i*math.pi/8),.262*math.sin(i*math.pi/8),0) for i in range(16)],.026,cuir(),k,cyc=True,scale=(1,1,1.5))
    for i in range(8):
        a=math.radians(-90+(i-3.5)*15); lathe([(.9,-1),(1,-.2),(.95,.35),(.45,.85),(.0005,1)],boucle(),k,loc=(.325*math.cos(a),.287*math.sin(a),0),scale=(.019,.019,.058),seg=10)
    if variante=='dynamite':
        for i in(-1,0,1): e=empty('b',t,(i*.115,-.275+.02*abs(i),.27),(0,i*7,0)); dynamite(e,.62,1,False)
    # tête
    h=empty('head',b,(0,-.01,.645*haut+.235)); r['head']=h; sph((0,.0,0),(.285,.268,.26),void(),h)
    S=(0,0,0,.285,.268,.26); G=mat(YEUX,emit=2.6); faces(r,h,S,glow=G,dx=.105,z=.035,rx=.056,rz=.07,bcol=c('clair',.9),bz=.098,bl=.07,bt=.021,neutral='determine',nm=False,nang=14)
    fou=c('clair',.95,scale=9.)
    def foul(u,v):                                                               # foulard remonté sur le nez, pointe sur la poitrine
        a=2*math.pi*u-math.pi/2; av=max(0,math.cos(2*math.pi*u)); top=-.055+.035*av**8-.02*(1-av); bas=-.235-.20*av**5; z=top+(bas-top)*v
        q=max(0,1-(min(abs(z),.25)/.262)**2)**.5; R=max(.17+.05*av,q*.285)+.022+.035*av**14*math.exp(-((z+.07)/.05)**2)+(.05*av*max(0,(-z-.23)/.2)); return (R*math.cos(a),R*.955*math.sin(a),z)
    surface(foul,48,10,fou,h,th=.024,wob=.012); r['foul']=foul
    for u,v in((-.05,.3),(.05,.3),(0,.52),(-.085,.6),(.085,.6),(0,.85),(.14,.35),(-.14,.35)):                # pois
        x,y,z=foul(u%1,v); x2,y2,_=foul(u%1,v); n=Vector((x,y,0)).normalized(); o=sph((x+n.x*.012,y+n.y*.012,z),(.019,.019,.007),c('ombre',.9),h,seg=10); o.rotation_euler=n.to_track_quat('Z','Y').to_euler()
    f=empty('foulard',h,(0,.262,-.12)); r['foulard']=f; sph((0,.02,0),(.055,.045,.05),fou,f,wob=.01)
    for s in(-1,1): 
        L=.62 if s>0 else .48; surface(lambda u,v,s=s,L=L:(s*(.03+.07*v)+(u-.5)*(.05+.13*v**.8),.03+L*v*(.25+.75*min(1,vent)),.02-(1-min(1,vent))*L*.7*v+.055*math.sin(v*7+s)*min(1,vent)+.03*(u-.5)),4,12,fou,f,th=.022,ferme=False,wob=.012)
    e=empty('chapeau',h,(0,.045,.105),({'dynamite':-17}.get(variante,-15),{'dynamite':9,'fusil':-5}.get(variante,4),0)); r['chapeau']=e; COIFFE[variante](e)
    if variante=='dynamite': moustache(h,-.285,-.055,1.12,-.35,c('ombre',.6))
    # bras et arme
    sx=.215*gros; sz=.565*haut
    bras_(r,'handL',(-sx,0,sz),p['L']); m=bras_(r,'handR',(sx,0,sz),p['R'])
    w=empty('weapon',m,(0,-.02,.0),p['arme']); r['weapon']=w; bout=ARME[variante](w); tenir(w,variante)
    if tir and bout: eclair(w,bout[0],bout[1],1.1)
    rot(b,*p['corps']); hx,hy,hz=p['tete']; rot(h,hx,hy,hz)
    b.location.z=p.get('z',-.09 if pose=='accroupi' else 0); expression(r,p.get('visage','neutre'))
    r['base']=p['corps']; r['chap']=[math.degrees(a) for a in e.rotation_euler]
    return r
def expression(r,k):
    """montre un des visages : neutre, attaque, touche, mort, content, peur"""
    for n,e in r.items():
        if n.startswith('visage_'):
            for o in e.children: o.hide_render=n!='visage_'+k
# ---------------------------------------------------------------- cheval
def cheval(loc=(0,0,0),yaw=0,scale=1.,robe='bai',phase=None,main=None):
    """main : où finissent les rênes, dans le repère de l'encolure (la main du cavalier)"""
    r=rig('cheval',loc,yaw,scale); b=r.body; poil,crin,nez=ROBES[robe]; m=mat(poil,.85,scale=7.,bump=.85); k=mat(crin,.95,scale=9.,bump=.8); n=mat(nez,.85,bump=.5); sab=mat('#3a3844',.6)
    B=empty('tronc',b,(0,0,1.0)); r['tronc']=B; j=[]
    j+=[sph((0,.02,-.03),(.375,.70,.375),m,B),sph((0,-.46,.02),(.315,.33,.36),m,B),sph((0,.46,.05),(.365,.38,.36),m,B),sph((0,-.30,.24),(.15,.34,.14),m,B),sph((0,.05,-.17),(.34,.48,.29),m,B)]
    for s in(-1,1): j+=[sph((s*.17,-.46,-.08),(.17,.21,.27),m,B),sph((s*.19,.46,-.06),(.185,.26,.30),m,B)]
    fonte(j,m,B)
    # encolure et crinière
    C=empty('cou',B,(0,-.52,.12)); r['cou']=C
    fonte([tube([(0,.16,-.12),(0,-.06,.08),(0,-.25,.36),(0,-.33,.62)],[.30,.27,.205,.175],m,C),sph((0,-.33,.66),(.16,.17,.16),m,C)],m,C)
    for i in range(7):                                                             # mèches plates, soufflées en arrière
        t=i/6; y,z=-.35+.44*t+.02*math.sin(i*2),.86-.60*t; L=.30+.05*math.sin(i*1.7)
        tube([(0,y-.03,z-.05),(.02*(-1)**i,y+.10,z+.075),(.05*(-1)**i,y+.10+L*.55,z+.03),(.06*(-1)**i,y+.10+L,z-.06)],[.085,.105,.07,.008],k,C,wob=.02)
    # tête : grosse, longue, un peu bête
    T=empty('head',C,(0,-.36,.70)); r['head']=T
    fonte([sph((0,-.02,.05),(.205,.22,.215),m,T),sph((0,-.10,-.02),(.185,.23,.20),m,T),tube([(0,-.08,.03),(0,-.30,-.07),(0,-.52,-.17)],[.19,.15,.155],m,T)],m,T,vox=.024)
    fonte([sph((0,-.545,-.175),(.178,.15,.148),n,T),sph((-.085,-.64,-.135),(.075,.055,.065),n,T),sph((.085,-.64,-.135),(.075,.055,.065),n,T)],n,T,vox=.02,lisse=4)
    for s in(-1,1): sph((s*.088,-.692,-.118),(.026,.018,.034),void(),T,rot=(0,s*24,0),seg=14)
    tube([(0,-.02,.255),(0,-.16,.225),(0,-.30,.085),(0,-.43,.0)],[.045,.055,.05,.01],n,T,scale=(1.15,1,1))   # liste
    J=empty('machoire',T,(0,-.22,-.19),(15,0,0)); r['jaw']=J
    fonte([tube([(0,.02,-.0),(0,-.20,-.10),(0,-.33,-.155)],[.10,.095,.10],n,J)],n,J,vox=.02,lisse=3); sph((0,-.27,-.075),(.105,.12,.05),mat('#3a0f16',.7,wear=0,bump=0),J)
    for i in range(4): box(((i-1.5)*.052,-.40+abs(i-1.5)*.014,-.065),(.046,.04,.062),bone(),J,rot=(8,0,(i-1.5)*5),bevel=.012)
    for i in range(4): box(((i-1.5)*.058,-.655+abs(i-1.5)*.016,-.305),(.052,.045,.085),bone(),T,rot=(-6,0,(i-1.5)*6),bevel=.014)
    tube([(.03,-.24,-.055),(.10,-.34,-.06),(.185,-.32,-.13),(.215,-.22,-.22)],[.05,.055,.055,.035],mat('#b5606a',.5),J,scale=(1,1,1),wob=.008)       # langue au vent
    for s in(-1,1):
        e=empty('oeil',T,(s*.148,-.165,.115)); sph((0,0,0),(.088,.088,.094),mat('#efe8d2',.35,wear=0,bump=.05),e,seg=24)                        # gros yeux ronds qui ne regardent pas au même endroit
        d=Vector((s*.80,-.62,.22 if s>0 else .02)).normalized(); o=sph(tuple(d*.074),(.043,.043,.022),mat('#14101a',.25,wear=0,bump=0),e,seg=16); o.rotation_euler=d.to_track_quat('Z','Y').to_euler(); sph(tuple(d*.094+Vector((0,-.012,.020))),(.012,)*3,mat('#ffffff',emit=1.2),e,seg=10)
        L_=lathe([(math.cos(math.radians(22+68*i/6)),math.sin(math.radians(22+68*i/6))) for i in range(6)]+[(.0005,1)],m,e,seg=20,sub=0,scale=(.099,.099,.104)); L_.rotation_euler=(math.radians(-34),math.radians(s*-34 if s>0 else s*-14),0)
        o=empty('oreille',T,(s*.115,.05,.20),(-14,s*20,s*-10)); r['oreille'+('L' if s<0 else 'R')]=o
        lathe([(.55,-.12),(.95,.2),(.88,.5),(.42,.86),(.0005,1.05)],m,o,scale=(.082,.055,.25),seg=20); lathe([(.4,0),(.9,.25),(.8,.5),(.35,.8),(.0005,.95)],n,o,loc=(0,-.024,.01),scale=(.052,.042,.21),seg=16)
    for x,l in((-.05,.17),(.045,.22),(0,.14)): tube([(x*.5,.04,.24),(x,-.10,.32),(x*1.9,-.16-l*.4,.25-l*.3)],[.06,.07,.008],k,T,wob=.012)            # toupet
    # bride
    q=cuir(); tube([(.165*math.cos(a),-.40+.035*math.cos(a)**2,-.115+.165*math.sin(a)) for a in [2*math.pi*i/14 for i in range(14)]],.018,q,T,cyc=True,scale=(1,1,1))
    for s in(-1,1):
        tube([(s*.166,-.37,-.12),(s*.192,-.20,-.01),(s*.20,-.02,.10),(s*.15,.05,.22)],.017,q,T); torus((s*.175,-.385,-.13),.036,.010,boucle(),T,rot=(0,90,0))
        tube([(s*.18,-.74,.56),(s*.28,-.50,.38),(s*.27,-.22,.32),main or (s*.13,.02,.31)],.015,q,C)                                                      # rênes
    # queue en deux morceaux
    Q=empty('queue',B,(0,.76,.20)); r['queue']=Q; tube([(0,-.08,-.02),(0,.10,.10),(0,.30,.08)],[.07,.095,.125],k,Q,wob=.02)
    Q2=empty('queue2',Q,(0,.28,.08)); r['queue2']=Q2
    for x,z,l in((0,.03,.56),(-.07,-.04,.44),(.07,-.05,.48)): tube([(0,-.05,0),(x*.8,.16,z+.02),(x*1.4,.16+l*.45,z*1.6-.02),(x*1.1,.12+l,z*2.6-.10)],[.10,.115,.08,.006],k,Q2,wob=.02)
    # jambes : cuisse, canon, sabot avec de gros fanons
    for s,cn in((-1,'L'),(1,'R')):
        for av in(1,0):
            nm=('avant' if av else 'arriere')+cn; y=-.46 if av else .47; e=empty(nm,B,(s*.185,y,-.06)); r[nm]=e; gx=0; gy=0. if av else .05; kz=-.43
            fonte([tube([(0,0,.06),(0,-.01 if av else -.03,-.16),(0,gy,kz)],[.155,.135,.092] if av else [.19,.165,.098],m,e),sph((0,gy-.012,kz),(.10,.105,.10),m,e)],m,e,vox=.024)
            g=empty(nm+'2',e,(0,gy,kz)); r[nm+'2']=g; pas=-gy
            tube([(0,0,.02),(0,pas*.5,-.18),(0,pas,-.345)],[.088,.07,.078],m,g,wob=.008)
            fonte([sph((0,pas,-.35),(.098,.105,.075),n,g)]+[sph((.085*math.cos(a),pas+.09*math.sin(a),-.405),(.052,.055,.065),n,g) for a in [i*2*math.pi/7+.4 for i in range(7)]],n,g,vox=.02,lisse=2,wob=.018)
            lathe([(.0005,0),(.125,0),(.128,.03),(.10,.12),(.0005,.125)],sab,g,loc=(0,pas-.02,-.51),scale=(1,1.12,1)); torus((0,pas-.02,-.505),.112,.013,acier(),g,scale=(1,1.12,1))
    if phase is not None: galop(r,phase)
    return r
def selle(r):
    """tapis, selle, sacoches, couverture roulée ; sur le tronc du cheval"""
    B=r.tronc; Y0=.0
    def tapis(u,v):
        a=math.radians(-28+236*u); y=Y0-.30+.66*v; k=1.0+.035*math.sin(v*9)*(1 if u<.12 or u>.88 else .2); return (.405*k*math.cos(a),y,-.02+.39*k*math.sin(a)-(.05 if u in(0,1) else 0)*(1+math.sin(v*40)))
    surface(tapis,26,14,c('clair',.95),B,th=.03,ferme=False,wob=.012)
    def bande(v0,v1,m): surface(lambda u,v:(lambda p:(p[0]*1.045,p[1],p[2]*1.045+.0))(tapis(.03+.94*u,v0+(v1-v0)*v)),24,2,m,B,th=.016,ferme=False,wob=.008)
    for v0,v1 in((.05,.12),(.16,.19),(.81,.84),(.88,.95)): bande(v0,v1,c('ombre',.95))
    L=c('cuir',.6,scale=5.); S=empty('selle',B,(0,.03,.36)); r['selle']=S
    fonte([sph((0,0,0),(.24,.29,.075),L,S),sph((0,.24,.09),(.23,.085,.14),L,S),sph((0,-.24,.05),(.14,.09,.11),L,S),sph((-.30,.02,-.17),(.055,.20,.20),L,S),sph((.30,.02,-.17),(.055,.20,.20),L,S)],L,S,vox=.024,lisse=5)
    cyl((0,-.27,.12),.035,.028,.10,L,S); sph((0,-.275,.235),(.062,.062,.03),boucle(),S); torus((0,-.005,-.39),.41,.024,cuir(),S,rot=(90,0,0),scale=(1,1,1))
    z=empty('roul',S,(0,.40,.10)); cyl((-.30,0,0),.10,.10,.60,c('chemise',.95),z,rot=(0,90,0),wob=.02)
    for s in(-1,1): torus((s*.17,0,0),.105,.018,cuir(),z,rot=(0,90,0)); tube([(s*.301,.0,.055),(s*.302,-.05,0),(s*.302,0,-.045),(s*.302,.03,.005)],.012,c('clair'),z)
    for s in(-1,1):
        e=empty('sac',S,(s*.43,.37,-.20),(0,s*-8,0)); box((0,0,0),(.13,.28,.26),L,e,bevel=.05,wob=.02,sub=1); box((s*.022,0,.07),(.13,.30,.15),c('ombre',.8),e,bevel=.045,sub=1); box((s*.095,0,.005),(.02,.05,.06),boucle(),e,bevel=.008)
    return S
def pas_(p): return math.sin(2*math.pi*p)
def galop(r,phase,force=1.):
    """pose le cheval (et son cavalier s'il y en a un) à cet instant du galop. 0 : tout étiré, en l'air ; 0.5 : ramassé, jambes sous lui"""
    A=46*force; K=82*force
    for nm,off,av in(('avantL',.0,1),('avantR',.10,1),('arriereL',.04,0),('arriereR',.13,0)):
        q=2*math.pi*(phase-off); co,si=math.cos(q),math.sin(q)
        if av: a=-A*co-6; f=K*max(0,-si)**1.2*(1-.35*max(0,co)); f=max(f,6)
        else: a=A*co*(1. if co>0 else .92)-4; f=K*.85*max(0,si)**1.2+8*max(0,-co); f=max(f,4)
        rot(r[nm],a); rot(r[nm+'2'],f)
    q=2*math.pi*phase; co,si=math.cos(q),math.sin(q)
    rot(r.tronc,5.5*math.sin(q-.5)*force); r.tronc.location=(0,0,1.0)
    rot(r.cou,(12+11*math.cos(q-.3))*force); rot(r.head,-9-9*math.cos(q-.8)); rot(r.jaw,15+7*math.cos(q-1.4))
    rot(r.queue,8+15*math.cos(q-1.)); rot(r.queue2,10*math.cos(q-2.),0,9*math.sin(q))
    for s,n in((1,'oreilleR'),(-1,'oreilleL')): rot(r[n],-34-10*math.cos(q-1.),s*20,s*-10)
    # hauteur : le sabot le plus bas touche terre, sauf pendant le saut
    bpy.context.view_layer.update(); inv=r.root.matrix_world.inverted(); low=9.
    for nm in('avantL','avantR','arriereL','arriereR'):
        M=inv@r[nm+'2'].matrix_world; pas=0 if nm[:2]=='av' else -.05
        low=min(low,min((M@Vector((x,pas-.02+y,-.518))).z for x,y in((0,-.14),(0,.14))))
    r.body.location.z=-low+.17*max(0,math.cos(q-.35))**1.5
    if r.get('poussiere'): pose_poussiere(r.poussiere,phase)
    k=r.get('cavalier')
    if k:
        rot(k.body,k.base[0]+6*math.cos(q-.9),k.base[1],k.base[2]); k.body.location.z=.055*max(0,math.cos(q-.9)); rot(k.foulard,7*math.sin(q*1-.5),0,8*math.sin(2*q)); rot(k.chapeau,k.chap[0]+3*math.cos(q-1.6),k.chap[1],0)
def poussiere(parent,phase=0.,m=None):
    """bouffées de poussière en argile, deux files (une par côté) ; pose_poussiere les fait défiler"""
    m=m or mat('#d8ab84',.95,scale=5.,bump=.4); rr=random.Random(8); e=empty('poussiere',parent); a=empty('a',e)
    t=[sph(p,(q*1.1,q*1.15,q),m,a,seg=18) for p,q in(((0,0,0),.62),((.36,-.22,.26),.40),((-.40,.05,.20),.42),((.05,.42,.30),.44),((-.08,-.12,.55),.36),((.42,.34,-.05),.33),((-.30,-.45,-.12),.32))]
    me=fonte(t,m,a,vox=.055,lisse=14,wob=.05); e['n']=0; r=[]
    for cote in(-1,1):
        for k in range(5): o=D.objects.new('bouffee',me.data); o['cote']=cote; o['k']=k; link(o,None,e); d=o.modifiers.new('d','DISPLACE'); d.texture=tex(); d.strength=.03; r.append(o)
    D.objects.remove(me); pose_poussiere(e,phase); return e
def pose_poussiere(e,phase):
    for o in e.children:
        if 'k' not in o: continue
        c_=o['cote']; u=((o['k']+(phase+(.45 if c_>0 else 0))%1)/5); g=.34*min(1,(u*5)**.7)*max(.001,1-u)**.75*(1 if c_<0 else .85)
        o.location=(c_*(.20+.16*u),.55+2.5*u,g*.55+.26*u*(1-u)*2); o.scale=(g*c_,g*1.15,g); o.rotation_euler=(u*1.6,0,1.1*c_+u)
def course(r,t):
    """bandit à pied qui court ; t : 0 à 1, deux foulées"""
    q=2*math.pi*t; s=math.sin(q)
    for n,k in(('footL',1),('footR',-1)): a=k*s; v=k*math.cos(q); e=r[n]; e.location.y=-.30*a; e.location.z=.24*max(0,v)**1.2; rot(e,-26*a+30*max(0,v),0,e.rotation_euler.z*57.3)
    r.body.location.z=.10*abs(math.cos(q)); rot(r.body,15,6*s,10*s); rot(r.head,-26,-5*s,-8*s); rot(r.handL,-34*s); rot(r.handR,26*s); rot(r.chapeau,r.chap[0]+5*math.cos(2*q-1),r.chap[1],0); rot(r.foulard,9*math.sin(2*q),0,10*s)
def tire(r,t):
    """recul du tir ; t : 0 à 1, le coup part à 0"""
    k=math.exp(-7*t)*min(1,t*30+.35); x,y,z=r.base; rot(r.handR,-52*k); rot(r.body,x-13*k,y,z); r.body.location.y=.09*k; rot(r.chapeau,r.chap[0]-16*math.exp(-5*t)*math.sin(min(1,t*6)*math.pi*.5+.2),r.chap[1],0)
def lance_(r,t):
    """armer, lancer, revenir ; t : 0 à 1, la dynamite part à 0.5"""
    x,y,z=r.base; a=-22*min(1,t/.38) if t<.4 else (-22+118*min(1,(t-.4)/.12) if t<.66 else 96*(1-(t-.66)/.34)); rot(r.handR,-a*-1); rot(r.body,x+.32*a,y,z+.30*a); rot(r.handL,-.45*a)
def monte(loc=(0,0,0),yaw=0,scale=1.,robe='bai',variante='revolver',phase=0.,pose=None,tir=False,poussiere_=True,sable=None):
    pose=pose or {'dynamite':'selle_lance'}.get(variante,'selle_vise'); r=cheval(loc,yaw,scale,robe,main=(-.17,.06,.50)); S=selle(r)
    k=bandit((0,.0,-.16),0,1.,variante,pose,tir); k.root.parent=S; r['cavalier']=k
    if phase is not None: galop(r,phase)
    if poussiere_: r['poussiere']=poussiere(r.root,phase or 0.,sable)
    return r
# ---------------------------------------------------------------- le chariot (tiré par deux chevaux, placés par le code)
BOIS={'planche':'#9a7350','sombre':'#6d4f3a','fer':'#5d6472','toile':'#cdbfa2'}
def roue(parent,nom,x,y,R):
    """roue à rayons, pivot au moyeu ; un rayon manque et un autre est rafistolé"""
    e=empty(nom,parent,(x,y,R)); W=mat(BOIS['sombre'],.85,scale=6.,bump=.7); F=mat(BOIS['fer'],.5,.5)
    torus((0,0,0),R-.055,.05,W,e,rot=(0,90,0),wob=.008); torus((0,0,0),R-.012,.022,F,e,rot=(0,90,0),scale=(1,1,2.2))
    lathe([(.0005,-.13),(.075,-.12),(.10,-.04),(.10,.04),(.075,.12),(.0005,.13)],W,e,rot=(0,90,0)); torus((0,0,0),.098,.016,F,e,rot=(0,90,0))
    n=9
    for i in range(n):
        if i==4 and nom=='roueArG': continue
        a=2*math.pi*i/n; tube([(0,.07*math.cos(a),.07*math.sin(a)),(0,(R-.05)*math.cos(a),(R-.05)*math.sin(a))],[.036,.028],W,e,res=2)
    return e
def caravane(loc=(0,0,0),yaw=0,scale=1.):
    """origine au sol, au milieu de la caisse ; plancher à z=.74 ; avant vers -Y"""
    r=rig('caravane',loc,yaw,scale); B=empty('tronc',r.root,(0,0,.74)); r['body']=B; A=empty('caisse',B,scale=1); A.scale=(1.05,1.2,1)
    P1=mat(BOIS['planche'],.88,scale=5.,bump=.85); P2=mat('#8a6545',.9,scale=5.,bump=.85); S=mat(BOIS['sombre'],.88,scale=6.,bump=.8); F=mat(BOIS['fer'],.5,.5); T=mat(BOIS['toile'],.95,scale=8.,bump=.5)
    rr=random.Random(4)
    for i in range(6): box((-.525+i*.21,0,-.03),(.20,2.5+rr.uniform(-.06,.06),.06),(P1,P2)[i%2],A,rot=(0,0,rr.uniform(-.7,.7)),bevel=.02,wob=.012)
    for y in(-.92,.0,.92): box((0,y,-.10),(1.34,.12,.10),S,A,bevel=.025,wob=.01)
    # ridelles : planches de travers, une cassée
    for s in(-1,1):
        for k,(z,L) in enumerate(((.10,2.46),(.30,2.5))):
            if s>0 and k==1: box((s*.645,-.55,z),(.055,1.35,.17),P1,A,rot=(-1.5,0,1),bevel=.02,wob=.012); box((s*.66,.86,z-.05),(.055,.80,.17),P2,A,rot=(9,0,-3),bevel=.02,wob=.012); continue
            box((s*.645,0,z),(.055,L,.18),(P1,P2)[(k+(s>0))%2],A,rot=(rr.uniform(-1.4,1.4),0,rr.uniform(-.8,.8)),bevel=.02,wob=.012)
        for y in(-1.10,-.30,.45,1.12): box((s*.70,y,.16),(.06,.09,.60),S,A,rot=(0,s*4,0),bevel=.02); 
        for y in(-1.10,1.12): sph((s*.735,y,.30),(.02,.03,.03),F,A,seg=10)
    box((0,1.25,.16),(1.28,.055,.34),P2,A,rot=(-6,0,0),bevel=.02,wob=.012); box((0,-1.23,.13),(1.28,.055,.28),P1,A,bevel=.02,wob=.012)
    # banc du cocher, repose-pieds
    for s in(-1,1): box((s*.48,-.98,.17),(.07,.30,.36),S,A,bevel=.02)
    box((0,-.98,.36),(1.20,.38,.07),P1,A,rot=(2,0,1),bevel=.025,wob=.012); box((0,-1.42,.02),(1.10,.32,.05),P2,A,rot=(22,0,0),bevel=.02,wob=.01)
    # arceaux nus, un tordu : la toile a presque tout perdu, il en reste derrière
    def arceau(y,lean,h=1.0,bent=0.): tube([(-.70,y,.30),(-.72,y+lean*.4,.62),(-.56,y+lean*.8,h*.98),(0+bent,y+lean,h*1.14-abs(bent)*.8),(.56,y+lean*.8,h*.98),(.72,y+lean*.4,.62),(.70,y,.30)],.028,S,A,wob=.004)
    arceau(1.12,.06); arceau(.62,.02)
    # caisses et tonneau à l'arrière
    box((-.40,.98,.17),(.40,.36,.34),P2,A,rot=(0,0,9),bevel=.03,wob=.012); 
    for z in(.06,.28): box((-.40,.98,z),(.42,.38,.045),S,A,rot=(0,0,9),bevel=.012)
    lathe([(.0005,0),(.15,0),(.185,.13),(.195,.23),(.185,.33),(.15,.46),(.135,.46),(.0005,.44)],P1,A,loc=(.40,1.0,.0),wob=.01)
    for z in(.10,.35): torus((.40,1.0,z),.186,.018,F,A)
    # essieux, frein
    for y in(-.86,.86): cyl((-.86,y,-.27 if y<0 else -.19),.045,.045,1.72,S,A,rot=(0,90,0)); box((0,y,-.17),(.9,.14,.10),S,A,bevel=.02)
    tube([(.80,-.62,.0),(.82,-.70,.42),(.80,-.66,.56)],.026,F,A); sph((.80,-.655,.58),(.045,.045,.05),S,A,seg=12)
    # roues
    for n,x,y,R in(('roueAvG',-.96,-1.03,.47),('roueAvD',.96,-1.03,.47),('roueArG',-.96,1.03,.55),('roueArD',.96,1.03,.55)): r[n]=roue(r.root,n,x,y,R)
    # la toile : un lambeau tendu sur l'arceau du fond, qui claque derrière
    K=empty('bache',B,(0,.74,1.10)); r['bache']=K
    def toile(u,v):
        a=math.pi*(1.04-1.08*u); x=.74*math.cos(a); z=.84*max(0,math.sin(a))**.62-.80; dechire=.10*math.sin(u*29)+.07*math.sin(u*61+1)
        y=-.06+v*(.78+dechire); return (x*(1-.10*v),y,z+.03+(.05*math.sin(v*7+u*5)-.16*v*v)*(math.sin(a) if v>.6 else 1))
    surface(toile,40,12,T,K,th=.026,ferme=False,wob=.014)
    for q,(x,y,z) in enumerate(((.33,.30,.02),(-.30,.42,-.06))): box((x,y,z+.02),(.17,.16,.03),mat('#94a2bd',.95),K,rot=(-8,x*70,12),bevel=.012,wob=.008)   # pièces cousues
    # le détail ridicule : un crâne de vache en figure de proue, mâchoire qui claque, avec un bandeau de pirate de bandit
    H=empty('crane',B,(0,.70,1.24),(-10,0,0)); r['crane']=H; O=bone()
    fonte([sph((0,0,.04),(.17,.16,.15),O,H),tube([(0,-.05,.02),(0,-.22,-.08),(0,-.36,-.16)],[.13,.095,.085],O,H)],O,H,vox=.022)
    for s in(-1,1):
        sph((s*.095,-.10,.07),(.052,.05,.058),void(),H,seg=14); sph((s*.032,-.425,-.165),(.018,.02,.03),void(),H,seg=10)
        tube([(s*.13,.02,.10),(s*.30,.02,.13),(s*.42,-.02,.24),(s*.40,-.06,.37)],[.055,.05,.036,.006],mat('#8b8272',.7),H)
    for i in range(4): box(((i-1.5)*.036,-.40+abs(i-1.5)*.012,-.245),(.03,.028,.05),O,H,bevel=.008)
    m=empty('machoire',H,(0,-.06,-.09)); r['jaw']=m; fonte([tube([(0,.0,-.02),(0,-.17,-.12),(0,-.29,-.18)],[.075,.06,.065],O,m)],O,m,vox=.02)
    torus((0,.0,.10),.165,.03,mat(P['clair'],.95),H,rot=(18,0,0),scale=(1,.98,1.6))
    tube([(0,.0,-.16),(0,.04,.02)],.05,S,H)
    # timon et palonnier : les chevaux courent de chaque côté
    N=empty('timon',r.root,(0,-1.50,.52)); r['timon']=N
    tube([(0,.10,0),(0,-1.2,.04),(0,-2.55,.22)],[.062,.055,.045],S,N,wob=.008); torus((0,-2.52,.22),.07,.02,F,N,rot=(90,0,0))
    for y,z,L in((-.16,.06,1.45),(-2.42,.24,1.30)): cyl((-L/2,y,z),.04,.04,L,S,N,rot=(0,90,0),wob=.008)
    for s in(-1,1):
        for x in(.20,.68): tube([(s*x,-.16,.06),(s*(x*.92+.03),-1.0,.24),(s*(x*.9+.035),-2.0,.38)],.014,cuir(),N,res=3)   # traits
    # rênes : du cocher aux deux bouches
    J=empty('renes',B,(0,-1.42,.86)); r['renes']=J
    for s in(-1,1):
        for q in(-1,1): tube([(s*.12,0,0),(s*(.26+q*.05),-1.0,-.10),(s*(.44+q*.14),-2.05,.06),(s*(.44+q*.15),-2.62,.12)],.013,cuir(),J,res=3)
    return r
# ---------------------------------------------------------------- modèles pour le jeu (export_ue.py)
def _b(v): return lambda **k: bandit(variante=v,pose='repos',**k)
bandit_revolver,bandit_fusil,bandit_dynamite=_b('revolver'),_b('fusil'),_b('dynamite')
def _s(v): return lambda **k: bandit(variante=v,pose='selle_repos',**k)
bandit_revolver_selle,bandit_fusil_selle,bandit_dynamite_selle=_s('revolver'),_s('fusil'),_s('dynamite')   # jambes écartées sur la selle
def _c(robe):
    def f(**k): r=cheval(robe=robe,**k); selle(r); r['body']=r.pop('tronc'); return r   # le jeu veut un morceau « corps » avec de la matière
    return f
cheval_bai,cheval_creme,cheval_noir=_c('bai'),_c('creme'),_c('noir')
