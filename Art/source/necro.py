"""Nécromancien et versions zombies de tous les modèles. Export : python3 export_ue.py necromancien,zombie_gobelin,...
Vert spectral commun au nécromancien et à tout ce qu'il relève : ni le jaune-vert de l'archer, ni celui du poison."""
import lib, chars
import faces as FC
from lib import *
from chars import iron,diron,gold,leath,wood,bone,void,rig,feet,hands,faces,disc,oval,line,surf,skull,shoulder
SPECTRE='#38ff9c'; NOIR='#191a24'; NOIR2='#2b2c3a'; SANG='#a3182f'
spectre=lambda e=2.2:mat(SPECTRE,emit=e); noir=lambda:mat(NOIR,.85); noir2=lambda:mat(NOIR2,.9); sang=lambda:mat(SANG,.6)
def dent(p,at,s,rot=(0,0,0)): lathe([(.5,0),(.42,.5),(.0005,1)],bone(),p,loc=at,scale=(s*.5,s*.5,s),rot=rot,seg=10)
def oeil(p,at,s,rot=(0,0,0)):
    """gros oeil vivant, posé sur une surface qui regarde -Y"""
    e=empty('oeil',p,at,rot); sph((0,0,0),(s,s*.7,s),mat('#e9f2c8',.3),e,seg=20); disc((0,0,0,s,s*.7,s),oval(0,0,s*.55,s*.6),spectre(1.8),e,off=.004); disc((0,0,0,s,s*.7,s),oval(0,0,s*.14,s*.5),void(),e,off=.02)
    for q in(-1,1): torus((0,-.0,0),s*1.04,s*.2,mat('#4a2230',.8),e,rot=(90,0,0),scale=(1,.86,1)) if q>0 else None
def livre_ouvert(w,s=1.):
    """w : pages vers le haut (+Z), haut du livre vers -Y"""
    for q in(-1,1):
        e=empty('p',w,(0,0,0),(0,-q*16,0))
        box((q*.2*s,0,-.02*s),(.42*s,.56*s,.045*s),mat('#4a2230',.8),e,bevel=.015)
        box((q*.185*s,0,.03*s),(.36*s,.5*s,.075*s),mat('#e6dab8',.9),e,bevel=.02,wob=.01)
        for i in range(4): box((q*.19*s,(-.17+.11*i)*s,.071*s),((.26-.05*(i%2))*s,.028*s,.012),spectre(1.6),e,bevel=.004)
        for y in(-.26,.26): box((q*.385*s,y*s,-.0),(.09*s,.08*s,.07*s),bone(),e,bevel=.015)
    tube([(0,-.28*s,.03),(0,0,.0),(0,.28*s,.03)],.04*s,mat('#33141f',.8),w)
    tube([(.02,.24*s,.06),(.03,.36*s,.04),(.06,.42*s,-.1),(.05,.4*s,-.22)],[.02,.045,.05,.02],sang(),w)      # marque-page : sa langue
def livre_vivant(m,s=1.,ang=14,encre='#4a2230'):
    """grimoire ouvert, pages vers le haut (+Z), haut du livre vers -Y. Deux moitiés articulées au dos : il se referme pour croquer."""
    P=[]
    for q in(-1,1):
        p=empty('moitie',m,(0,0,0)); P.append(p); e=empty('p',p,(0,0,0),(0,-q*ang,0))
        c=mat(encre,.8); box((q*.22*s,0,-.03*s),(.46*s,.6*s,.05*s),c,e,bevel=.018,wob=.01)
        box((q*.2*s,0,.035*s),(.38*s,.52*s,.085*s),mat('#e6dab8',.9),e,bevel=.02,wob=.012)
        for y in(-.28,.28): box((q*.42*s,y*s,-.01),(.1*s,.09*s,.08*s),bone(),e,bevel=.015)
        for i in range(5): dent(e,(q*(.405-.012*abs(i-2))*s,(-.2+.1*i)*s,.0),(.15 if i%2 else .19)*s,(0,-q*14,0))          # crocs sur la tranche
        for i in range(3): dent(e,(q*(.09+.12*i)*s,-.285*s,.0),(.12+.03*(i%2))*s,(14,0,0))                                  # et sur le bord du haut
        if q<0:
            g=empty('o',e,(-.2*s,.06*s,.075*s),(-90,0,0)); oeil(g,(0,0,0),.135*s)
            for i in(0,1): box((-.2*s,(-.13-.075*i)*s,.082*s),((.26-.08*i)*s,.028*s,.012),spectre(1.6),e,bevel=.004)
        else:
            for i in range(5): box(((.2-.02*(i%2))*s,(-.18+.09*i)*s,.082*s),((.28-.07*(i%2))*s,.028*s,.012),spectre(1.6),e,bevel=.004)
    tube([(0,-.31*s,-.01),(0,0,-.03),(0,.31*s,-.01)],.045*s,mat('#33141f',.8),P[0])
    tube([(.0,.1*s,.06*s),(.0,-.1*s,.1*s),(.02*s,-.3*s,.1*s),(.05*s,-.42*s,-.02*s),(.05*s,-.44*s,-.17*s)],[.03*s,.055*s,.065*s,.06*s,.025*s],sang(),P[0])   # sa langue pend par-dessus le bord
    return P
def livre_visage(w,s=1.):
    """grimoire fermé, épais, sa couverture (vers -Y) est un visage : oeil, dents, langue"""
    c=mat('#5a2836',.8)
    box((0,-.115*s,0),(.62*s,.06*s,.78*s),c,w,bevel=.03,wob=.02); box((0,.115*s,0),(.62*s,.06*s,.78*s),c,w,bevel=.03,wob=.02)
    box((.03*s,0,0),(.52*s,.19*s,.7*s),mat('#e6dab8',.9),w,bevel=.02,wob=.012); tube([(-.3*s,0,-.38*s),(-.33*s,0,0),(-.3*s,0,.38*s)],.12*s,c,w)
    for x in(-.27,.27):
        for z in(-.35,.35): box((x*s,-.13*s,z*s),(.13*s,.07*s,.13*s),bone(),w,rot=(0,45,0),bevel=.015)
    oeil(w,(.0,-.15*s,.13*s),.15*s)
    P=('plan',-.146*s); disc(P,[(.23*s*math.cos(a),(-.17+.1*math.sin(a)-.05*abs(math.cos(a)))*s) for a in [2*math.pi*i/24 for i in range(24)]],void(),w)
    for i in range(5): dent(w,((i-2)*.085*s,-.165*s,(-.075-.018*abs(i-2))*s),.095*s,(180,0,0))
    for i in range(4): dent(w,((i-1.5)*.085*s,-.165*s,(-.275+.012*abs(i-1.5))*s),.075*s)
    tube([(.05*s,-.15*s,-.22*s),(.07*s,-.25*s,-.27*s),(.08*s,-.25*s,-.42*s)],[.05*s,.055*s,.03*s],sang(),w)
def fumee(b,n=5,r0=.46,z=.06):
    """mèches d'âme qui montent du sol autour de la robe"""
    for i in range(n):
        a=2*math.pi*i/n+.5; x,y=r0*math.cos(a),r0*math.sin(a); h=.2+.1*(i%3)
        tube([(x*.9,y*.9,z-.03),(x*1.1,y*1.1,z+h*.45),(x*.98,y*1.03,z+h),(x*1.14,y*1.06,z+h*1.6)],[.055,.045,.026,.004],spectre(1.),b,res=4)
def robe(b,jag=.1):
    lathe([(.0005,.09),(.31,.09),(.36,.11),(.31,.3),(.24,.52),(.15,.66),(.0005,.68)],noir(),b,wob=.03)
    shell([(.43,.03),(.385,.16),(.33,.34)],noir2(),b,th=.025,jag=jag,wob=.03)
    for i in range(3):                                  # côtes cousues sur la robe
        z=.34+.09*i; w=.2-.015*i
        for q in(-1,1): tube([(q*.02,-.305+.03*i,z),(q*w*.7,-.27+.03*i,z+.02),(q*w*1.25,-.14+.02*i,z-.02)],[.02,.024,.01],bone(),b,res=3)
def visage(r,h,S,mw=.075,**k):
    G=spectre(2.6); faces(r,h,S,glow=G,dx=.095,z=-.02,rx=.052,rz=.072,mz=-.145,mw=mw,mcol=G,bcol=k.pop('bcol',bone()),bz=.095,bl=.055,bt=.02,neutral='determine',nang=14,**k)
def corne(h,m,s,P,W): tube([(s*x,y,z) for x,y,z in P],W,m,h,wob=.02)
def necromancien(loc=(0,0,0),yaw=0,scale=1.,v=3):
    r=rig('necromancien',loc,yaw,scale); b=r.body; feet(r,diron(),.12,(.11,.17,.09),-.12); robe(b); fumee(b)
    h=empty('head',b,(0,-.01,.93)); r['head']=h
    if v==0:      # capuche noire, crâne de bouc trop grand porté en chapeau, livre ouvert à bout de bras
        lathe([(.0005,-.86),(.5,-.85),(.86,-.6),(1.,-.1),(.96,.4),(.7,.82),(.3,1.),(.0005,1.04)],noir(),h,scale=(.35,.335,.33),wob=.02)
        sph((0,-.115,-.03),(.262,.235,.235),void(),h); torus((0,-.3,-.03),.2,.04,noir2(),h,rot=(97,0,0),scale=(1.12,1,1))
        visage(r,h,(0,-.115,-.03,.262,.235,.235))
        c=empty('crane',h,(0,-.05,.3),(-14,6,0)); lathe([(.0005,-.45),(.8,-.3),(1.,.1),(.85,.6),(.45,.9),(.0005,1.)],bone(),c,scale=(.29,.29,.23),wob=.02)
        lathe([(.16,-.3),(.15,0),(.11,.2),(.0005,.24)],bone(),c,loc=(0,-.17,.06),rot=(68,0,0),scale=(1,1,1.1),wob=.015)
        for q in(-1,1): sph((q*.13,-.2,.1),(.065,.06,.075),void(),c); sph((q*.12,-.25,.1),(.024,.02,.024),spectre(),c,seg=12)
        for q in(-1,1): corne(c,mat('#5b4a44',.7),q,[(.2,.05,.1),(.42,.1,.24),(.5,.22,.02),(.4,.12,-.16),(.52,-.02,-.2)],[.1,.09,.075,.05,.01])
        tube([(-.24,-.06,.62),(0,-.24,.57),(.24,-.06,.62),(0,.2,.64)],.075,noir2(),b,cyc=True,wob=.02)
        hands(r,bone(),(-.34,-.34,.46),(.44,-.2,.5),.09); w=empty('weapon',r.handL,(.1,-.14,.07),(-28,0,6)); r['weapon']=w; livre_ouvert(w,1.15); plight((0,0,.3),SPECTRE,5,.15,w)
    elif v in(1,3,4):    # grand col de cape, crâne en heaume, le grimoire à visage serré devant lui
        shell([(.5,.03),(.42,.3),(.3,.58)],noir(),b,th=.03,arc=(15,165),seg=22,jag=.18,wob=.05)
        shell([(.2,.58),(.33,.74),(.47,1.08)],noir2(),b,th=.03,arc=(-5,185),seg=24,wob=.02); shell([(.185,.6),(.31,.75),(.445,1.05)],sang(),b,th=.02,arc=(0,180),seg=24)
        sph((0,0,0),(.29,.27,.28),void(),h); visage(r,h,(0,0,0,.29,.27,.28))
        c=empty('crane',h,(0,.05,.13),(-20 if v==3 else -10,0,0))
        lathe([(1.02,-.1),(1.08,.15),(1.02,.5),(.72,.85),(.35,1.),(.0005,1.04)],bone(),c,scale=(.32,.31,.34),wob=.012)
        sph((0,-.24,.03),(.2,.12,.085),bone(),c)                                              # mâchoire du haut, en visière
        for q in(-1,1):
            sph((q*.125,-.265,.17),(.08,.06,.085),void(),c); sph((q*.12,-.32,.165),(.026,.014,.026),spectre(),c,seg=12)
            for x,l in((.04,.07),(.115,.09),(.185,.07)): dent(c,(q*x,-.345+x*.55,-.015),l,(180,0,0))
        poly([(-.03,-.04),(.03,-.04),(0,.04)],.1,void(),c,loc=(0,-.32,.085),bevel=.006)
        tube([(.1,-.2,.27),(.13,-.14,.31),(.09,-.06,.345),(.15,.02,.35)],[.008,.012,.012,.005],void(),c)   # fêlure
        if v!=4:
            for q in(-1,1): corne(c,mat('#4a3d45',.6),q,[(.24,.0,.2),(.43,.02,.27),(.52,.02,.46),(.43,.02,.66)] if q<0 else [(.24,.0,.2),(.43,.02,.27),(.51,.02,.4)],[.1,.088,.06,.008] if q<0 else [.1,.088,.07])
            sph((.512,.02,.415),(.066,.066,.03),mat('#b9a98a',.8),c)                          # corne cassée, un pansement dessus
            torus((.485,.02,.335),.078,.02,mat('#d8cdb0',.95),c,rot=(0,28,0))
        else:
            for i in range(5): t=math.radians(200+i*35); lathe([(1,0),(.9,.15),(.0005,1)],mat('#4a3d45',.6),c,loc=(.27*math.cos(t),.27*math.sin(t)+.03,.24),rot=(-20*math.sin(t),20*math.cos(t),0),scale=(.055,.055,.26-.03*abs(i-2)),seg=10)
        if v==4:                                                                               # bougies vertes sur les épaules
            for x,y,hh in((-.33,0,.16),(-.4,.08,.09),(.35,.02,.12)): cyl((x,y,.52),.05,.04,hh,mat('#d8cda8',.5),b,bevel=.012,wob=.012); lathe([(.0005,-.5),(.6,-.2),(.5,.2),(.0005,1)],spectre(1.2),b,loc=(x,y,.52+hh+.03),scale=(.03,.03,.07))
        hands(r,bone(),((-.4,-.3,.4) if v!=3 else (-.33,-.36,.4)),(.42,-.29,.44),.075)
        for k in('handL','handR'):
            for i in range(3): tube([((i-1)*.05,-.03,.0),((i-1)*.06,-.1,.03),((i-1)*.055,-.13,-.03)],[.028,.026,.02],bone(),r[k],res=3)
            q=-1 if k=='handL' else 1; tube([(0,.035,.0),(-q*.03,.12,.05),(-q*.16,.27,.12)],[.135,.115,.09],noir2(),r[k],wob=.02)   # manche, tenue par la main
        if v==3: w=empty('livre',r.handL,(.33,-.2,.1),(-20,0,0)); r['weapon'],r['shield']=livre_vivant(w,1.05); plight((0,0,.35),SPECTRE,4,.15,w)
        else: w=empty('weapon',r.handL,(.17,-.13,.0),(-14,8,10)); r['weapon']=w; livre_visage(w,.8); plight((0,-.3,.1),SPECTRE,3,.15,w)
    else:         # capuche immense et pointue qui retombe, bougies vertes, livre à visage ouvert à la main gauche
        lathe([(.0005,-.86),(.5,-.85),(.9,-.6),(1.06,-.1),(1.02,.4),(.74,.82),(.0005,1.04)],noir(),h,scale=(.36,.345,.34),wob=.025)
        tube([(0,.02,.2),(0,.12,.46),(.04,.3,.66),(.12,.48,.62),(.15,.55,.46)],[.27,.19,.12,.06,.012],noir(),h,wob=.04)
        sph((0,-.125,-.03),(.27,.24,.24),void(),h); torus((0,-.31,-.03),.21,.045,noir2(),h,rot=(97,0,0),scale=(1.12,1,1)); visage(r,h,(0,-.125,-.03,.27,.24,.24))
        skull(h,bone(),(0,-.26,.27),(14,0,0),.33,glow=None)
        for q in(-1,1): corne(h,bone(),q,[(.16,-.12,.28),(.34,-.12,.4),(.36,-.1,.6)],[.055,.045,.006])
        for q in(-1,1): skull(b,bone(),(q*.3,-.03,.6),(0,0,q*28),.4,glow=spectre())
        shell([(.5,.05),(.43,.3),(.28,.6)],noir(),b,th=.03,arc=(25,155),seg=22,jag=.18,wob=.05)
        hands(r,bone(),(-.4,-.3,.42),(.45,-.2,.48),.09); w=empty('weapon',r.handL,(.02,-.14,.1),(-10,-6,-8)); r['weapon']=w; livre_visage(w,.8); plight((0,-.3,.1),SPECTRE,3,.15,w)
    return r

# ---------------------------------------------------------------- ZOMBIES
from mathutils.bvhtree import BVHTree
def pourri(c,k=.5):
    """couleur d'origine -> couleur de cadavre : terne, verdâtre, mais on reconnaît encore qui c'était"""
    r,g,b=[int(c.lstrip('#')[i:i+2],16)/255 for i in(0,2,4)]; l=.3*r+.55*g+.15*b; t=(.40,.66,.52); t=[x*(.42+1.05*l) for x in t]
    o=[((x*.55+l*.45)*(1-k)+y*k) for x,y in zip((r,g,b),t)]; return '#%02x%02x%02x'%tuple(max(0,min(255,round(x*255))) for x in o)
GARDE={'#07060a','#3a0f16','#c4505a','#d9cba6'}
def cadavre(nom,**k):
    m0=lib.mat; vu={}
    def f(c,rough=.75,metal=0.,emit=0.,*a,**q):
        if emit: return m0(SPECTRE,rough,metal,emit,*a,**q)
        return m0(c if c in GARDE else pourri(c,.3 if metal else .62),min(1,rough+.1),metal*.5,emit,*a,**q)
    import champions
    lib.mat=chars.mat=champions.mat=f
    try: return getattr(champions if nom.endswith('_champion') else chars,nom)(**k)
    finally: lib.mat=chars.mat=champions.mat=m0
class Corps:
    """trouve la surface d'un morceau pour y coller un détail"""
    def __init__(s,r):
        s.r=r; bpy.context.view_layer.update(); s.dg=bpy.context.evaluated_depsgraph_get(); s.c={}
    def arbre(s,e):
        if e in s.c: return s.c[e]
        noms={v for k,v in s.r.items() if v is not None and hasattr(v,'type') and v is not e}; V=[];F=[]
        def va(o):
            for q in o.children:
                if q in noms: continue
                if q.type=='MESH':
                    ev=q.evaluated_get(s.dg); n=len(V); V.extend(q.matrix_world@v.co for v in ev.data.vertices); F.extend([n+i for i in p.vertices] for p in ev.data.polygons)
                va(q)
        va(e); lo=[min(v[i] for v in V) for i in range(3)]; hi=[max(v[i] for v in V) for i in range(3)]; s.c[e]=(BVHTree.FromPolygons(V,F),lo,hi); return s.c[e]
    def pose(s,part,u,v,yaw,sz,tourne=0,dessus=False):
        """u,v : place dans la boîte du morceau (0 à 1) ; yaw : côté d'où l'on regarde (0 = devant). Rend un objet dont -Y sort de la surface"""
        e=s.r.get(part) or s.r.body; T,lo,hi=s.arbre(e); c=Vector([(a+b)/2 for a,b in zip(lo,hi)])
        if dessus: o=Vector((lo[0]+(hi[0]-lo[0])*u,lo[1]+(hi[1]-lo[1])*v,hi[2]+1)); d=Vector((0,0,-1))
        else:
            a=math.radians(yaw); d=Vector((-math.sin(a),math.cos(a),0)); q=Vector((d.y,-d.x,0)); w=max(hi[0]-lo[0],hi[1]-lo[1]); o=c+q*(u-.5)*w-d*(w+1); o.z=lo[2]+(hi[2]-lo[2])*v
        p,n,_,_=T.ray_cast(o,d)
        if p is None: return None
        g=empty('detail',None,p); g.rotation_mode='QUATERNION'; g.rotation_quaternion=(Vector((0,0,1)) if dessus else n).to_track_quat('-Y','Z')@Euler((0,math.radians(tourne),0)).to_quaternion(); g.scale=(sz,)*3
        bpy.context.view_layer.update(); M=g.matrix_world.copy(); g.parent=e; g.matrix_parent_inverse=e.matrix_world.inverted(); g.matrix_world=M; return g
def couture(g):
    tube([(-.5,-.03,0),(-.15,-.05,.04),(.2,-.05,-.03),(.5,-.03,.03)],[.03,.045,.045,.03],mat('#1c1418',.9),g,res=2)
    for i in range(4): x=-.36+.24*i; tube([(x-.03,.0,-.15),(x,-.09,0),(x+.03,.0,.15)],.035,mat('#e8dfc4',.9),g,res=2)
def plaie(g):
    """trou aux bords déchirés : on voit la colonne et les côtes"""
    P=('plan',0); f=lambda k,q:[(k*math.cos(a)*(1+q*math.sin(5*a)),k*1.1*math.sin(a)*(1+q*math.cos(7*a))) for a in [2*math.pi*i/28 for i in range(28)]]
    disc(P,f(.5,.1),mat('#5a2130',.8),g,off=.02,bulge=.03); disc(P,f(.4,.07),void(),g,off=.06,bulge=.02)
    tube([(0,-.08,-.36),(0,-.13,0),(0,-.08,.36)],.05,bone(),g,res=3)
    for i in range(3):
        z=.2-.2*i
        for q in(-1,1): tube([(0,-.1,z),(q*.2,-.17,z+.05),(q*(.37-.05*abs(i-1)),-.05,z-.03)],[.05,.055,.035],bone(),g,res=3)
def eclat(g):
    tube([(0,.1,0),(0,-.25,.05),(.05,-.5,.15)],[.13,.11,.1],bone(),g,res=4)
    for q in(-1,1): sph((.05+q*.09,-.53,.17),(.12,.12,.12),bone(),g,seg=12)
def terre(g):
    """motte de terre et pissenlit : il sort tout juste de la tombe"""
    sph((0,.02,0),(.42,.16,.36),mat('#4a3526',.95),g,wob=.12,seg=20)
    for x,z,s in((-.3,.2,.12),(.33,-.12,.1),(.18,.3,.09)): sph((x,-.03,z),(s,s,s),mat('#5d4430',.95),g,seg=12)
    tube([(0,0,0),(.05,-.35,.03),(-.02,-.7,.0)],[.05,.04,.035],mat('#3f8a4c',.8),g,res=3)
    for q in(-1,1): poly([(0,-.04),(q*.26,.05),(q*.34,.16),(q*.1,.1)],.03,mat('#3f8a4c',.8),g,loc=(0,-.12,0),rot=(40,0,0),bevel=.008)
    for i in range(8): a=i*math.pi/4; sph((-.02+.17*math.cos(a),-.72,.17*math.sin(a)),(.1,.04,.1),mat('#f4efe0',.8),g,seg=10)
    sph((-.02,-.75,0),(.12,.08,.12),spectre(1.2),g,seg=14)
def pansement(g):
    for a in(32,-32): box((0,-.03,0),(.95,.07,.24),mat('#d8cdb0',.95),g,rot=(0,a,0),bevel=.02)
# (morceau, détail, u, v, côté, taille, tour) ; « + » = posé d'en haut
D_={
 'gobelin':[('pot','+terre',.4,.5,0,.24,0),('head','couture',.6,.3,25,.18,40),('body','plaie',.5,.62,0,.24,0),('body','eclat',.5,.7,130,.17,0)],
 'squelette':[('head','+terre',.42,.55,0,.25,0),('head','pansement',.75,.78,25,.17,0)],
 'armure':[('head','+terre',.45,.5,0,.26,0),('body','plaie',.4,.6,0,.33,0),('body','eclat',.5,.8,120,.24,0)],
 'follet':[('body','couture',.7,.6,30,.18,60)],
 'mutant':[('body','+terre',.42,.45,0,.24,0),('body','plaie',.42,.28,0,.32,0),('body','couture',.75,.55,40,.26,60)],
 'anguille':[('head','+terre',.45,.5,0,.22,0),('body','plaie',.5,.55,0,.22,0),('head','couture',.5,.6,75,.22,20)],
 'ogre':[('head','+terre',.5,.55,0,.24,0),('body','plaie',.36,.45,0,.42,0),('body','couture',.7,.38,20,.32,60),('body','eclat',.5,.9,140,.3,0)],
 'guerrier':[('head','+terre',.68,.42,0,.24,0),('head','pansement',.55,.86,30,.17,0),('body','plaie',.42,.7,0,.2,0)],
 'mage':[('head','+terre',.24,.35,0,.22,0),('body','plaie',.5,.45,0,.22,0),('head','couture',.6,.45,20,.18,50)],
 'clerc':[('head','+terre',.5,.45,0,.24,0),('head','couture',.85,.55,50,.2,60),('body','plaie',.5,.68,25,.2,0)],
 'archer':[('head','+terre',.5,.4,0,.24,0),('head','couture',.6,.3,55,.2,60),('body','plaie',.5,.68,0,.2,0)],
 'gobelin_champion':[('body','plaie',.5,.62,0,.24,0),('head','couture',.6,.3,25,.18,40),('head','+terre',.72,.45,0,.2,0)],
 'squelette_champion':[('head','+terre',.45,.55,0,.25,0),('head','pansement',.75,.75,25,.17,0)],
 'armure_champion':[('head','+terre',.72,.45,0,.24,0),('body','plaie',.45,.55,0,.33,0)],
 'ogre_champion':[('body','+terre',.72,.5,0,.4,0),('body','plaie',.36,.45,0,.42,0),('body','couture',.7,.38,20,.32,60)],
 'tentacule':[('body','couture',.5,.7,60,.5,20),('mid','plaie',.5,.4,-70,.4,0),('body','pansement',.5,.35,-60,.42,0)],
 'pieuvre':[('body','+terre',.4,.5,0,.8,0),('body','couture',.72,.8,30,.8,50),('body','plaie',.72,.32,30,.8,0),('body','pansement',.35,.86,-20,.55,0)],
 'dragon':[('head','+terre',.5,.62,0,.75,0),('body','plaie',.62,.55,90,1.5,0),('body','plaie',.38,.55,-90,1.5,0),('head','couture',.72,.55,35,.6,60),('head','pansement',.25,.6,-40,.5,0)],
 'micacael':[('head','+terre',.5,.5,0,.36,0),('milieu','couture',.65,.35,15,.34,60),('body','plaie',.35,.5,-15,.5,0)],
 'micacael_volant':[('body','+terre',.5,.5,0,.5,0),('body','couture',.75,.55,40,.5,60),('body','plaie',.3,.22,-30,.5,0)],
}
def zombie(nom,loc=(0,0,0),yaw=0,**k):
    r=cadavre(nom,**k); C=Corps(r)
    for part,f,u,v,cote,sz,t in D_[nom]:
        g=C.pose(part,u,v,cote,sz*(1.25 if 'terre' in f else 1),t,f[0]=='+')
        if g: globals()[f.lstrip('+')](g)
        else: print('RATÉ',nom,part,f)
    r.root.location=loc; r.root.rotation_euler=(0,0,math.radians(yaw)); return r
def _z(n):
    f=lambda loc=(0,0,0),yaw=0,**k: zombie(n,loc,yaw,**k); f.__name__='zombie_'+n; return f
for _n in D_: globals()['zombie_'+_n]=_z(_n)
