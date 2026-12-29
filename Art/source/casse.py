"""Les objets à briser, leurs morceaux et la pièce d'or ; les cages, les petits étrons et la mouche du donjon.
   python casse.py                 exporte tout et met manifest.json à jour (puis : python Art/generer_pivots.py)
   python casse.py nom,nom         seulement ceux-là
   python casse.py image x.png     une planche de tous les modèles
Règle : ce qui se brise montre toujours une pièce d'or, ce qui ne se brise pas n'en montre jamais."""
import sys,os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from chars import *
OR=lambda:mat('#ee8a14',.4,emit=.3); ORC=lambda:mat('#ffb23c',.35,emit=.4); BOIS=['#7a5632','#6d4a2d','#84603a','#5f4028']; CLAIR='#c49a62'
def base(n): return rig(n,(0,0,0),0)
def jeton(b,loc,rot,s=1.):
    """une pièce : tranche épaisse, rebord, un petit crâne qui sourit"""
    e=empty('j',b,loc,rot,s); cyl((0,0,-.022),.13,.13,.044,OR(),e,seg=18,bevel=.01); torus((0,0,.022),.108,.018,ORC(),e)
    sph((0,.008,.024),(.052,.05,.016),ORC(),e,seg=12)
    for q in(-1,1): sph((q*.02,.014,.038),(.013,.015,.008),mat('#6a4010',.8),e,seg=8)
    box((0,-.04,.026),(.05,.03,.02),ORC(),e,bevel=.006); return e
def eclat_(b,loc,rot,l=.16):  # écharde de bois clair
    lathe([(.5,0),(1.,.2),(.6,.6),(.0005,1.)],mat(CLAIR,.9),b,seg=5,loc=loc,rot=rot,scale=(.022,.016,l),smooth=False)
def caisse():
    r=base('c'); b=r.body; R.seed(61); s=.84; h=.76
    box((0,0,h/2),(s*.86,s*.86,h*.94),mat('#2c1d12',.95,wear=0),b,bevel=.02)
    for q in range(4):  # quatre faces de trois planches, jamais tout à fait droites
        e=empty('f',b,(0,0,0),(0,0,q*90))
        for k in range(3): box((R.uniform(-.008,.008),-s*.44,.14+k*.24),(s*.9,.07,.215),mat(BOIS[(k+q)%4],.9),e,rot=(R.uniform(-2,2),R.uniform(-1.6,1.6),0),bevel=.022,wob=.02)
        for x in(-1,1): box((x*s*.44,-s*.47,h/2),(.13,.09,h+.03),mat(BOIS[3],.9),e,rot=(0,R.uniform(-1.5,1.5),0),bevel=.025,wob=.015)
        for x in(-1,1):
            for z in(.12,h-.1): sph((x*s*.44,-s*.47-.05,z),(.024,.016,.024),diron(),e,seg=8)
        if q in(0,1,3): box((0,-s*.475,h/2),(.1,.045,s*1.02),mat(BOIS[2],.9),e,rot=(0,47 if q else -47,0),bevel=.018)
    # le couvercle a joué : une planche manque et l'or se voit
    for k,(y,a) in enumerate(((-.3,0),(.1,3),(.31,-2))): box((0,y,h+.03),(s*1.04,.2,.06),mat(BOIS[k],.9),b,rot=(0,0,a),bevel=.02,wob=.02)
    for i in range(7): jeton(b,(-.28+.095*i,-.1+.02*(i%2),h+.02+.012*(i%3)),(R.uniform(-22,22),R.uniform(-22,22),i*40),.62)
    jeton(b,(.2,-.2,h+.1),(62,0,-15),.8)
    for x,a in((-.38,30),(.36,-35)): eclat_(b,(x,-.17,h+.05),(0,a,0))
    return r
def tonneau():
    r=base('t'); b=r.body; R.seed(62); n=11; h=.92
    for i in range(n):
        a=2*math.pi*i/n; e=empty('d',b,(0,0,0),(0,0,math.degrees(a)))
        V=[];F=[];w=.108
        for k in range(6): z=k/5; q=.31+.085*math.sin(math.pi*z); V+=[(-w*(.86+.3*math.sin(math.pi*z)),-q-.02,z*h),(w*(.86+.3*math.sin(math.pi*z)),-q-.02,z*h),(w*.8,-q+.06,z*h),(-w*.8,-q+.06,z*h)]
        for k in range(5):
            for j in range(4): u=k*4+j; v=k*4+(j+1)%4; F.append((u,v,v+4,u+4))
        F+=[(3,2,1,0),(20,21,22,23)]; link(mesh(V,F),mat(BOIS[i%4],.9),e,bevel=.012)
    for z,q in((.13,.375),(.33,.412),(.62,.412),(.82,.372)): torus((0,0,z),q,.026,diron(),b,scale=(1,1,1.5))
    cyl((0,0,.8),.31,.31,.05,mat('#2c1d12',.95,wear=0),b,seg=18)
    for i in range(9): a=i*2.4; q=.075*i**.5; jeton(b,(q*math.cos(a),q*math.sin(a),.885+.012*(i%3)),(R.uniform(-24,24),R.uniform(-24,24),i*50),.72)
    jeton(b,(.1,-.2,.97),(58,0,12),.85); e=empty('bonde',b,(0,-.42,.47)); cyl((0,.02,0),.055,.05,.05,mat(CLAIR,.9),e,rot=(90,0,0),seg=12)
    return r
def _yeux(b,y,z,dx,s,c):
    for q in(-1,1): sph((q*dx,y,z),(s,s*.5,s*1.25),void(),b,seg=12,rot=(0,q*8,0)); sph((q*dx,y-s*.42,z-s*.1),(s*.3,s*.2,s*.42),mat(c,emit=.5),b,seg=8)
def vase():
    r=base('v'); b=r.body; R.seed(63); T=mat('#8a5a3c',.8); D=mat('#b98a5a',.8); K=mat('#4a3024',.85)
    lathe([(.0005,0),(.5,0),(.56,.06),(.86,.34),(1.,.62),(.9,.9),(.56,1.08),(.44,1.2),(.6,1.32),(.52,1.34),(.36,1.2),(.4,1.05),(.0005,1.0)],T,b,scale=(.36,.36,.62),wob=.018)
    for z,q in((.24,.32),(.52,.345)): torus((0,0,z),q,.02,D,b)
    for i in range(12): a=2*math.pi*i/12; sph((.355*math.cos(a),.355*math.sin(a),.385),(.035,.035,.05),D,b,seg=8)
    for q in(-1,1): tube([(q*.2,0,.76),(q*.36,0,.78),(q*.4,0,.64),(q*.32,0,.52)],[.035,.042,.04,.03],K,b)
    for i in range(6): a=i*2.4; jeton(b,(.09*math.cos(a)*(i>0),.09*math.sin(a)*(i>0),.775+.015*(i%3)),(R.uniform(-30,30),R.uniform(-30,30),0),.72)
    jeton(b,(.03,-.1,.86),(60,0,-10),.85); return r
def urne():
    """vase de crypte, au visage inquiet : il sait ce qui l'attend"""
    r=base('u'); b=r.body; R.seed(64); T=mat('#66727c',.85); D=mat('#8d99a0',.85)
    lathe([(.0005,0),(.62,0),(.64,.07),(.44,.13),(.8,.4),(1.,.78),(.94,.98),(.72,1.08),(.78,1.16),(.66,1.17),(.58,1.06),(.0005,1.0)],T,b,scale=(.34,.34,.66),wob=.016)
    torus((0,0,.705),.27,.03,D,b); torus((0,0,.09),.17,.03,D,b); _yeux(b,-.325,.53,.105,.05,'#8fd8ff')
    tube([(-.07,-.31,.38),(-.03,-.322,.405),(.02,-.322,.385),(.07,-.31,.405)],[.012,.016,.016,.012],void(),b,res=3)
    for q in(-1,1): tube([(q*.17,-.29,.63),(q*.07,-.32,.655)],[.014,.02],D,b,res=3)
    for i in range(7): a=i*2.4; q=.055*i**.5; jeton(b,(q*math.cos(a),q*math.sin(a),.755+.015*(i%3)),(R.uniform(-26,26),R.uniform(-26,26),0),.74)
    jeton(b,(-.06,-.13,.84),(58,0,14),.85); return r
def bout_bois():
    r=base('p'); poly([(-.24,-.05),(-.1,-.06),(.12,-.055),(.2,-.03),(.15,-.01),(.27,.015),(.16,.03),(.2,.05),(-.08,.06),(-.2,.05),(-.17,.02),(-.27,0),(-.19,-.02)],.05,mat(BOIS[0],.9),r.body,bevel=.012); return r
def tesson():
    r=base('t'); V=[];F=[]; P=[(-.13,-.08),(.02,-.13),(.14,-.03),(.08,.12),(-.07,.1)]
    for t in(0,.035): V+=[(x,t+1.6*(x*x+z*z),z) for x,z in P]+[(0,t,0)]
    for i in range(5): j=(i+1)%5; F+=[(i,j,5),(6+j,6+i,11),(j,i,6+i,6+j)]
    link(mesh(V,F),mat('#a8a29a',.85),r.body,bevel=.006); return r
def piece_or(): r=base('j'); jeton(r.body,(0,0,.022),(0,0,0),1.); return r
def etron(k):
    r=base('e'); b=r.body; R.seed(70+k); m=mat(('#4a2f1a','#573a20','#3f2a1c')[k],.7); m2=mat(('#5d3d22','#6a4828','#523624')[k],.7)
    if k==0:  # la spirale bien nette
        pts=[];rad=[]
        for i in range(26): u=i/25; a=u*15.5; q=.15*(1-u)**.8; pts.append((q*math.cos(a),q*math.sin(a),.055+.2*u)); rad.append(.066*(1-u*.62))
        tube(pts+[(.02,-.01,.31)],rad+[.006],m,b,res=4)
    elif k==1:
        for x,y,a,l in((-.05,.03,20,.17),(.08,-.05,-50,.13)): c,s=math.cos(math.radians(a)),math.sin(math.radians(a)); tube([(x-l*c,y-l*s,.05),(x,y,.062),(x+l*c,y+l*s,.045)],[.03,.058,.018],m if a>0 else m2,b,res=4)
        sph((.0,.13,.035),(.05,.045,.04),m2,b,seg=10)
    else:
        for i in range(7): a=i*2.4; q=.05*i**.6; sph((q*math.cos(a)*1.5,q*math.sin(a)*1.5,.035+.03*(i<3)),(.05,.045,.042),m if i%2 else m2,b,seg=10,wob=.01)
    return r
def mouche():
    """environ 9 cm : plus petite, on ne la verrait pas"""
    r=base('m'); b=r.body; K=mat('#1c2024',.4); W=mat('#c8d8e0',.4,emit=.12)
    sph((0,.015,0),(.022,.034,.022),K,b,seg=8); sph((0,-.026,.002),(.018,.016,.017),K,b,seg=8)
    for q in(-1,1): sph((q*.012,-.036,.006),(.009,.008,.01),mat('#a8352a',.4),b,seg=6); link(mesh([(q*.008,.0,.018),(q*.052,.045,.04),(q*.036,.066,.034),(q*.01,.03,.02)],[(0,1,2,3) if q>0 else (3,2,1,0)]),W,b); link(mesh([(q*.008,.0,.017),(q*.052,.045,.039),(q*.036,.066,.033),(q*.01,.03,.019)],[(3,2,1,0) if q>0 else (0,1,2,3)]),W,b)
    return r
HAUT=3.6  # du crochet, à l'origine, jusqu'au toit de la cage
def cage(k):
    r=base('g'); b=r.body; R.seed(80+k); F=mat('#8c8378',.75,.2); O=mat('#b0683c',.85); z0=-HAUT-1.32
    n=int(HAUT/.17)
    for i in range(n): box((0,0,-i*.17-.08),(.085,.03,.2) if i%2 else (.03,.085,.2),F if i%5 else O,b,bevel=0,smooth=False)
    torus((0,0,-HAUT+.0),.085,.026,F,b,rot=(90,0,0)); lathe([(1.,0),(.94,.05),(.5,.2),(.12,.3),(.0005,.31)],F,b,seg=12,loc=(0,0,-HAUT-.32),scale=(.46,.46,.9))
    lathe([(.0005,0),(1.,0),(1.05,.04),(1.,.09),(.0005,.09)],F,b,seg=14,loc=(0,0,z0-.04),scale=(.46,.46,1.)); torus((0,0,z0+.52),.47,.024,O,b)
    for i in range(10):
        a=2*math.pi*i/10
        if k==1 and i in(7,): continue  # un barreau manque : quelqu'un est parti
        c,s=math.cos(a),math.sin(a); tube([(.44*c,.44*s,z0+.03),(.475*c,.475*s,z0+.5),(.43*c,.43*s,z0+1.02)],.02,F,b,res=1)
    if k==0:  # il attend, assis, un bras qui pend dehors
        e=empty('s',b,(0,.05,z0+.06)); skull(e,bone(),(0,-.1,.58),(-4,14,0),.52,14); tube([(0,.04,.05),(0,.08,.25),(0,.0,.42)],[.075,.06,.05],bone(),e,res=3)
        for z in(.2,.28,.36): torus((0,.02,z),.115,.018,bone(),e,scale=(1,.75,1))
        for q in(-1,1): tube([(q*.05,.0,.05),(q*.16,-.22,.26),(q*.13,-.3,.03)],[.035,.032,.028],bone(),e,res=2)
        tube([(.13,.0,.4),(.3,-.24,.32),(.36,-.46,.12),(.35,-.48,-.1)],[.03,.028,.026,.03],bone(),e,res=2)
    else:  # vide, sauf un os et une gamelle
        tube([(-.2,-.05,z0+.09),(.1,-.18,z0+.1)],.03,bone(),b,res=2); lathe([(.6,0),(1.,.6),(.9,.6),(.5,.15),(.0005,.15)],mat('#8d8a84',.5),b,seg=12,loc=(.12,.1,z0+.06),scale=(.13,.13,.13))
    return r
TOUT={'casse_caisse':(caisse,2600),'casse_tonneau':(tonneau,2800),'casse_vase':(vase,2200),'casse_urne':(urne,2200),'casse_bois':(bout_bois,90),'casse_tesson':(tesson,60),'piece_or':(piece_or,220),
 'etron_1':(lambda:etron(0),420),'etron_2':(lambda:etron(1),320),'etron_3':(lambda:etron(2),320),'mouche':(mouche,110),'cage_1':(lambda:cage(0),3400),'cage_2':(lambda:cage(1),2000)}
if __name__=='__main__':
    if sys.argv[1:2]==['image']:
        reset()
        def pose(f,x,y,z=0,s=1.,yaw=0): r=f(); r.root.location=(x,y,z); r.root.rotation_euler[2]=math.radians(yaw); r.root.scale=(s,)*3
        box((0,0,-.1),(14,9,.2),mat('#424c50',.9),bevel=0); L=list(TOUT)
        for i,n in enumerate(L[:4]): pose(TOUT[n][0],-2.7+i*1.15,.1,yaw=-14+9*i)
        for i,n in enumerate(('casse_bois','casse_tesson','piece_or')): pose(TOUT[n][0],-2.6+i*.55,-1.,.03,yaw=20)
        for i,n in enumerate(('etron_1','etron_2','etron_3')): pose(TOUT[n][0],-.7+i*.55,-1.)
        for x,y,z in((-.6,-1.1,.45),(-.1,-1.,.35),(.5,-.95,.4)): pose(mouche,x,y,z,yaw=x*200)
        pose(TOUT['cage_1'][0],2.2,.2,6.1-.35); pose(TOUT['cage_2'][0],3.5,.3,6.1-.35,yaw=20)
        area((-4,-4,6),(0,0,0),'#ffd0a0',500,4); area((5,-2,5),(1,0,.5),'#9cc4ff',320,4); camera((.45,-7.4,4.2),(.45,0,.5),fov=48); render(sys.argv[2],1500,844,40,ambs=.35,expo=.2); sys.exit()
    import json,export_ue as X
    neuf={}
    for n in sys.argv[1].split(',') if len(sys.argv)>1 else TOUT:
        f,t=TOUT[n]; X.TACHE=5.5; e=X.export(n,f,None,t,'decor'); neuf[e['fichier']]=e; print('OK',n,e['triangles_affiches'],e['hauteur_totale_m'])
    p=X.OUT+'manifest.json'; m=json.load(open(p,encoding='utf-8'))
    m['fichiers']=[neuf.pop(x['fichier'],x) for x in m['fichiers']]+list(neuf.values()); json.dump(m,open(p,'w',encoding='utf-8'),ensure_ascii=False,indent=1)
