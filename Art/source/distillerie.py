"""La distillerie à bonbons : le bâtiment, sa porte à briser, l'atelier des bandits, le petit sorcier otage et le bonbon.
Mètres, mêmes repères que village.py : une façade regarde vers -Y, sa face est à y=0 ; un meuble mural a son dos à y=0.
Style « BD avec empreintes » : une couleur unie par morceau, bords ronds. Seuls les bonbons ont des couleurs vives ; jamais de rose vif, c'est la couleur du danger.
   python distillerie.py                 exporte tout et met manifest.json à jour (puis : python Art/generer_pivots.py)
   python distillerie.py nom,nom         seulement ceux-là"""
import sys,os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from village import *
import ouest as O
from ouest import uni,palette,boutons,barbe,moustache,calot,poser
SUCRE=['#e2574c','#f3c546','#4fb3a4','#8a6cc4','#f4ead2','#ec8f43','#86b552']; CREMEUX='#f4ead2'; CUIVRE='#c9743c'; CUIVRE2='#8f4f2c'; MUR_D='#5d6f62'; SIROP='#4fd0b0'
cui=lambda h=CUIVRE:uni(h,.35); bois=lambda i=1:uni(PLANCHES[i%5],.85); verre=lambda:uni('#a9cfc8',.2)
def cercle(n,r,z=0,a0=0.): return [(r*cos(a0+2*pi*i/n),r*sin(a0+2*pi*i/n),z) for i in range(n)]
# ---------------------------------------------------------------- les bonbons
def papillote(p,loc,rot,s,c,c2=CREMEUX,seg=12):
    """un bonbon emballé : une boule rayée et ses deux papillotes"""
    e=empty('bb',p,loc,rot,s); sph((0,0,0),(.5,.46,.46),uni(c,.35),e,seg=seg)
    for x in(-.2,.2): torus((x,0,0),.40,.07,uni(c2,.4),e,rot=(0,90,0)) if seg>10 else None
    for q_ in(-1,1): lathe([(.10,0),(.16,.06),(.42,.42),(.30,.40),(.0005,.14)],uni(c,.45),e,loc=(q_*.44,0,0),rot=(0,q_*90,0),seg=max(7,seg-4),smooth=seg>10)
    return e
def boule(p,loc,r,c): return sph(loc,(r,r,r),uni(c,.35),p,seg=8)
def sucette(p,loc,rot,s,c,c2=CREMEUX):
    e=empty('su',p,loc,rot,s); tube([(0,0,0),(0,0,.62)],.035,uni(CREMEUX,.6),e,res=1); lathe([(.0005,-.1),(.26,-.09),(.32,0),(.26,.09),(.0005,.1)],uni(c,.35),e,loc=(0,0,.9),rot=(90,0,0),seg=16)
    for y in(-.1,.1): tube([(.24*(1-i/9)*cos(i*1.05),y,.9+.24*(1-i/9)*sin(i*1.05)) for i in range(9)],.034,uni(c2,.4),e,res=1)
    return e
def canne(p,loc,rot,s,c):
    e=empty('ca',p,loc,rot,s); P=[(0,0,0),(0,0,.3),(0,0,.6),(.05,0,.76),(.18,0,.82),(.30,0,.74),(.32,0,.62)]; tube(P,.06,uni(CREMEUX,.4),e,res=2)
    for i in range(5): torus((0,0,.08+.13*i),.05,.026,uni(c,.4),e,rot=(28,0,0))
    return e
def tas(p,loc,R_,h,n,s=.085,graine=3):
    """un monticule de boules de sucre et de papillotes"""
    Q=random.Random(graine); lathe([(R_,0),(R_*.75,h*.5),(R_*.35,h*.85),(.0005,h*.92)],uni('#b98a5c',.8),p,loc=loc,seg=12)
    for i in range(n):
        u=((i+.5)/n)**.5; a=i*2.4; z=h*(1-u*u)**.8; k=s*Q.uniform(.85,1.2); P=(loc[0]+R_*u*cos(a),loc[1]+R_*u*sin(a),loc[2]+z+k*.35)
        if i%4==0: papillote(p,P,(Q.uniform(-30,30),Q.uniform(-30,30),Q.uniform(0,360)),k*2.,SUCRE[i%7],seg=7)
        else: boule(p,P,k,SUCRE[i%7])
def bonbon_magique():
    """celui qu'on ramasse : une grosse papillote rayée de toutes les couleurs, debout en biais, avec des étincelles de sucre"""
    r=base('bonbon'); b=r.body; e=empty('b',b,(0,0,.62),(0,-28,0),1.); n=9
    for i in range(n):  # des tranches de couleur, comme un berlingot
        u=-1+2*(i+.5)/n; w=.36; lathe([(.36*math.sqrt(max(.0,1-(u-1/n)**2))+.004,-1/n*w),(.36*math.sqrt(max(0.,1-u*u))+.012,0),(.36*math.sqrt(max(0.,1-(u+1/n)**2))+.004,1/n*w)],mat(SUCRE[[0,4,1,4,2,4,3,4,5][i]],.3,wear=0,bump=0,emit=.22),e,loc=(u*w,0,0),rot=(0,90,0),seg=22,smooth=False)
    for s in(-1,1):
        torus((s*.36,0,0),.085,.04,uni('#f3c546',.35),e,rot=(0,90,0))
        lathe([(.07,0),(.14,.06),(.36,.32),(.33,.36),(.12,.16),(.0005,.12)],uni(SUCRE[2] if s>0 else SUCRE[0],.4),e,loc=(s*.36,0,0),rot=(0,s*90,0),seg=11,smooth=False)
    return r
def bonbon_miette():
    """un éclat de sucre : ce que le héros sème derrière lui ; blanc, le jeu le teinte"""
    r=base('miette'); lathe([(.0005,-.5),(.38,-.2),(.42,.1),(.0005,.5)],uni('#ffffff',.35),r.body,scale=(.16,.16,.16),seg=6,smooth=False); return r
# ---------------------------------------------------------------- le bâtiment
def facade():
    """10 m : une ancienne savonnerie penchée, une cheminée qui crache un nuage en forme de bonbon, l'enseigne mal corrigée"""
    r=base('distillerie'); b=r.body; W=10.; c=MUR_D
    bardage(b,-W/2,W/2,0,5.3,0,c,h=.4,trous=[(-.95,.95,0,2.6)]); corps(b,W,5.3,5.6,c,toit='#5a3f3a',haut=.7); corniche(b,W,5.4,CREME)
    # le pignon et l'enseigne : « SAVONS » barré, « MÉLASSE » par-dessus ; la fenêtre montre ce qu'on y fait vraiment
    poly([(-3.4,5.45),(3.4,5.45),(2.7,7.),(.0,7.75),(-2.7,7.)],.18,uni(teinte(c,1.12)),b,bevel=.03)
    panneau_nom(b,'SAVONS',4.6,6.42,.9,'#7a6a4e','#b9a988',y=-.16); pl(b,(0,-.29,6.42),(4.3,.03,.13),'#7a3d34',n=1,rot=(0,4,0))
    e=empty('n',b,(.35,-.36,5.62),(0,-5,0)); pl(e,(0,0,0),(4.9,.07,.86),'#caa66a',n=2); texte(e,'DISTILLERIE',(0,-.05,0),.46,'#4a2a22',larg=4.4); [sph((s*2.3,-.05,.3),(.05,.03,.05),laiton(),e,seg=8) for s in(-1,1)]
    # l'entrée, noire ; la porte est un modèle à part, on la brise
    box((0,.55,1.3),(1.95,.05,2.6),uni('#1b1620'),b,bevel=0)
    for s in(-1,1): pl(b,(s*1.02,-.06,1.35),(.2,.22,2.7),CREME)
    pl(b,(0,-.06,2.75),(2.5,.24,.22),CREME); auvent(b,W-.6,3.45,'#7b4a34')
    # deux fenêtres rondes, planches clouées, lumière turquoise du chaudron
    for x in(-3.2,3.2):
        torus((x,-.08,1.75),.78,.11,uni(CREME),b,rot=(90,0,0)); lathe([(.0005,0),(.76,0),(.76,.05),(.0005,.05)],mat('#3fae97',emit=.55),b,loc=(x,-.03,1.75),rot=(90,0,0),seg=18)
        [pl(b,(x,-.17,1.75+dz),(1.95,.06,.24),GRIS[k%4],n=1,rot=(0,a,0)) for k,(dz,a) in enumerate(((.32,9),(-.28,-13)))]
    # la vieille cheminée de brique et les deux tuyaux de cuivre qui ressortent du mur
    lathe([(.62,0),(.55,2.2),(.5,4.2),(.62,4.3),(.62,4.65),(.46,4.65),(.46,4.4),(.0005,4.4)],uni('#8a5a44'),b,loc=(-3.4,2.6,4.6),seg=12)
    torus((-3.4,2.6,7.),.56,.07,uni('#6d4334'),b)
    tube([(3.9,-.02,2.75),(3.9,-.42,2.75),(3.9,-.46,3.3),(3.9,-.46,4.4),(4.3,-.42,4.75),(4.75,-.2,4.75)],.13,cui(),b,res=3); torus((3.9,-.06,2.75),.17,.06,cui(CUIVRE2),b,rot=(90,0,0)); torus((3.9,-.46,3.85),.14,.05,cui(CUIVRE2),b)
    # au pied du mur : des sacs de sucre, et une sucette plantée comme une fleur
    for x,y,z,a in((-4.2,-.62,.0,8),(-3.45,-.55,0,-12),(-3.85,-.6,.46,3)): sac(b,(x,y,z),a)
    sucette(b,(4.55,-.6,0),(0,6,14),1.05,SUCRE[0]); lanterne(b,(-1.45,-.35,2.55),1.1,0)
    return r
def nuage():
    """ce que souffle la cheminée : un petit nuage en forme de papillote ; le jeu le fait monter"""
    r=base('nuage'); b=r.body; m=uni('#e9e2f2',.9)
    for x,z,s in((-.24,.02,.42),(.22,-.03,.44),(0,.16,.44),(0,-.12,.4)): sph((x,0,z),(s,s*.8,s*.9),m,b,seg=12)
    for s in(-1,1): [sph((s*(.66+.18*k),0,dz*(.5+.5*k)),(.18+.04*k,.18,.17+.04*k),m,b,seg=10) for k in(0,1) for dz in(-.24,.24)]
    return r
def porte_clouee():
    """la porte à briser : 1,9 m sur 2,55, trois planches en travers et le mot des bandits"""
    r=base('porte'); b=r.body; [pl(b,(-.76+.38*i,0,1.27),(.37,.1,2.52),PLANCHES[i%3],n=2) for i in range(5)]; [pl(b,(0,.07,z),(1.86,.07,.2),teinte(PLANCHES[0],.8),n=1) for z in(.4,2.1)]
    for z,a in((.62,12),(1.92,-10)): pl(b,(0,-.1,z),(2.25,.08,.26),GRIS[1],n=1,rot=(0,a,0)); [sph((s*.92,-.16,z-s*.92*math.tan(math.radians(a))),(.045,.03,.045),fonte(),b,seg=8) for s in(-1,1)]
    e=empty('a',b,(.02,-.17,1.3),(0,-6,0)); pl(e,(0,0,0),(1.18,.05,.66),'#d9c9a0',n=1,wob=.0); texte(e,'PAS DE\nBONBONS\nICI',(0,-.03,0),.52,'#7a2f2a',larg=.9,ep=.012); return r
# ---------------------------------------------------------------- l'atelier
def sac(p,loc,rz=0,ouvert=False):
    e=empty('sac',p,loc,(0,0,rz)); m=uni('#d9c7a0',.95); lathe([(.0005,0),(.86,.02),(1.,.22),(.97,.6),(.7,.86),(.0005,.92)] if not ouvert else [(.0005,0),(.86,.02),(1.,.25),(.95,.75),(1.02,.95),(.88,1.),(.80,.80),(.0005,.80)],m,e,scale=(.36,.27,.50 if not ouvert else .62),seg=16)
    if ouvert: lathe([(.80,0),(.5,.2),(.0005,.3)],uni('#fbf6ea',.9),e,loc=(0,0,.48),scale=(.35,.26,.45),seg=14)
    texte(e,'SUCRE',(0,-.275,.24),.13,'#7a4a34',larg=.42,ep=.012); return e
def sacs():
    r=base('sacs'); b=r.body
    for loc,a in(((-.40,.0,0),6),((.42,.02,0),-7),((.0,.05,.44),3)): sac(b,loc,a)
    sac(b,(.98,-.32,0),-22,True); lathe([(.30,0),(.16,.07),(.0005,.1)],uni('#fbf6ea',.9),b,loc=(1.12,-.72,0),scale=(1,.8,1),seg=12); return r
def chaudron():
    """1,9 m de large, sur trois pieds et un feu ; « liquide » bout à part, « louche » tourne"""
    r=base('chaudron'); b=r.body; F=uni('#3d4350',.5)
    lathe([(.0005,.30),(.45,.33),(.78,.52),(.93,.86),(.88,1.18),(.80,1.32),(.93,1.42),(.93,1.52),(.80,1.52),(.74,1.36),(.80,1.18),(.0005,1.1)],F,b,seg=30); torus((0,0,1.02),.905,.045,uni('#555d6e',.5),b)
    for a in(30,150,270): t=math.radians(a); tube([(.62*cos(t),.62*sin(t),.55),(.80*cos(t),.80*sin(t),.25),(.84*cos(t),.84*sin(t),0)],[.13,.10,.11],F,b,res=2)
    for s in(-1,1): torus((s*.98,0,1.14),.17,.045,cui(CUIVRE2),b,rot=(90,0,0))
    for i in range(5): a=i*pi/5; tube([(-.55*cos(a),-.55*sin(a),.09),(.55*cos(a),.55*sin(a),.09)],.085,uni('#5a3a28'),b,res=1)
    for i,(c_,s) in enumerate((('#ff7a1c',1.),('#ffc04a',.62))):
        e=empty('flamme_%d'%(i+1),b,(0,-.12*i,.12)); r['flamme_%d'%(i+1)]=e
        for x,y,h in((-.34,-.1,.8),(0,-.25,1.),(.33,-.05,.85),(0,.28,.7)): lathe([(.0005,0),(.9,.2),(.75,.45),(.0005,1.)],mat(c_,emit=1.25),e,loc=(x,y,0),scale=(.17*s,.17*s,.42*h*s),seg=8)
    e=empty('liquide',b,(0,0,1.37)); r['liquide']=e; lathe([(.0005,-.06),(.80,-.06),(.80,.0),(.0005,.02)],mat(SIROP,emit=.55),e,seg=24)
    tube([(.62*(1-i/11)*cos(i*.95),.62*(1-i/11)*sin(i*.95),.025) for i in range(11)],.05,uni('#d8fff0',.3),e,res=1)
    for x,y,s in((-.38,.3,.15),(.40,.22,.11),(.2,-.45,.13),(-.42,-.25,.09)): sph((x,y,.01),(s,s,s*.8),mat('#9df0d6',emit=.45),e,seg=12)
    e=empty('louche',b,(.0,.0,1.35)); r['louche']=e; tube([(.32,-.05,-.1),(.42,.12,.45),(.58,.40,1.15)],.045,uni('#8a5a38'),e,res=2); sph((.59,.42,1.18),(.075,.075,.075),uni('#8a5a38'),e,seg=10); return r
def alambic():
    """2,9 m de haut : une cuve de cuivre en forme d'oignon, son col de cygne, un serpentin et une bonbonne qui se remplit"""
    r=base('alambic'); b=r.body; box((-.35,-.75,.2),(1.9,1.3,.4),uni('#8a5a44'),b,bevel=.06)
    lathe([(.0005,.38),(.70,.40),(.82,.75),(.80,1.25),(.60,1.55),(.42,1.68),(.52,1.95),(.40,2.28),(.2,2.45),(.14,2.6),(.0005,2.6)],cui(),b,loc=(-.45,-.75,0),seg=26)
    for z,R_ in((.62,.80),(1.32,.79),(1.70,.44)): torus((-.45,-.75,z),R_,.05,cui(CUIVRE2),b)
    tube([(-.45,-.75,2.5),(-.38,-.75,2.85),(.1,-.75,2.9),(.62,-.75,2.45),(.95,-.75,1.95)],[.14,.13,.11,.10,.09],cui(),b,res=3)
    S=[(.95+.27*cos(i*1.05),-.75+.27*sin(i*1.05),1.95-.056*i) for i in range(22)]; tube(S,.05,cui('#e09a55'),b,res=2); [tube([(.95+sx*.38,-.75+sy*.3,0),(.95+sx*.38,-.75+sy*.3,2.05)],.04,uni('#5a3a28'),b,res=1) for sx in(-1,1) for sy in(-1,1)]
    lathe([(.0005,0),(.24,.0),(.30,.12),(.29,.34),(.10,.50),(.09,.62),(.12,.64),(.0005,.64)],verre(),b,loc=(.95,-.75,0),seg=16); lathe([(.0005,0),(.31,.10),(.302,.26),(.0005,.27)],mat(SIROP,emit=.4),b,loc=(.95,-.75,.02),seg=16)
    # un cadran, et la soupape rafistolée avec un pansement
    lathe([(.0005,0),(.20,0),(.22,.05),(.0005,.07)],uni(CREMEUX,.4),b,loc=(-.45,-1.53,1.0),rot=(82,0,0),seg=18); torus((-.45,-1.55,1.0),.21,.035,laiton(),b,rot=(82,0,0)); tube([(-.45,-1.62,1.0),(-.34,-1.62,1.1)],.018,uni('#7a2f2a'),b,res=1)
    for a in(32,-32): box((-.88,-1.42,.72),(.34,.05,.10),uni('#e9c9a0',.9),b,rot=(0,a,-34),bevel=.03)
    return r
def table():
    """2,5 m : les plaques de bonbons, la balance, les moules"""
    r=base('table'); b=r.body; pl(b,(0,0,.86),(2.5,1.1,.1),PLANCHES[3],n=2); [pl(b,(sx*1.08,sy*.42,.41),(.14,.14,.82),PLANCHES[0],n=1) for sx in(-1,1) for sy in(-1,1)]; pl(b,(0,.0,.28),(2.2,.8,.07),PLANCHES[1],n=1)
    box((-.72,-.12,.94),(.88,.66,.06),uni('#7b8494',.4),b,bevel=.02)
    for i in range(5):
        for j in range(3): c_=SUCRE[(i+2*j)%7]; (papillote(b,(-1.06+.17*i,-.32+.2*j,1.0),(0,0,20),.15,c_,seg=7) if j==1 else sph((-1.06+.17*i,-.32+.2*j,.99),(.06,.06,.05),uni(c_,.35),b,seg=8))
    # la balance penche : un bonbon d'un côté, un lingot de l'autre
    cyl((.35,.1,.91),.16,.12,.06,laiton(),b,seg=14); tube([(.35,.1,.95),(.35,.1,1.45)],.03,laiton(),b,res=1); tube([(.0,.1,1.5),(.35,.1,1.45),(.7,.1,1.38)],.025,laiton(),b,res=1)
    for x,z in((.0,1.5),(.7,1.38)): [tube([(x,.1,z),(x+s*.13,.1,z-.24)],.01,laiton(),b,res=1) for s in(-1,1)]; lathe([(.0005,0),(.12,0),(.17,.05),(.0005,.03)],laiton(),b,loc=(x,.1,z-.28),seg=14)
    papillote(b,(.70,.1,1.19),(0,0,20),.2,SUCRE[0],seg=9); box((0.,.1,1.29),(.16,.09,.07),uni('#eeb23c',.35),b,bevel=.015)
    for i in range(3): sucette(b,(.92+.13*i,.32,.9),(8*(i-1),10*(i-1),0),.42,SUCRE[(i*2+1)%7])
    cyl((1.05,.32,.9),.19,.17,.16,uni('#6d7f8c',.5),b,seg=14); box((.9,-.28,.93),(.5,.34,.04),uni('#cfc3a2',.9),b,rot=(0,0,-9),bevel=0); [box((.78+.12*i,-.28,.955),(.05,.2,.01),uni('#4a2a22'),b,rot=(0,0,-9),bevel=0) for i in range(3)]
    tas(b,(-.6,.05,.31),.34,.26,16,.07,5); return r
def bocaux():
    """une étagère de 2,6 m : des bocaux pleins, et une paire de moustaches fausses mises à sécher"""
    r=base('bocaux'); b=r.body; [pl(b,(s*1.3,-.24,1.2),(.1,.46,2.4),PLANCHES[0],n=2) for s in(-1,1)]; [pl(b,(0,-.24,z),(2.6,.48,.08),PLANCHES[2],n=2) for z in(.12,.86,1.6,2.36)]; pl(b,(0,-.02,1.2),(2.6,.04,2.3),teinte(PLANCHES[0],.75),n=1)
    k=0
    for z in(.16,.9,1.64):
        for i in range(5):
            x=-1.02+.51*i; c_=SUCRE[(k*3)%7]; k+=1
            if k==9: tube([(x-.16,-.3,z+.1),(x-.05,-.33,z+.16),(x,-.33,z+.12),(x+.05,-.33,z+.16),(x+.16,-.3,z+.1)],[.012,.05,.04,.05,.012],uni('#3a2620'),b,res=2); continue
            lathe([(.0005,0),(.17,0),(.19,.06),(.19,.34),(.13,.42),(.0005,.42)],uni(c_,.3),b,loc=(x,-.26,z),seg=12); lathe([(.0005,0),(.15,0),(.15,.08),(.05,.11),(.0005,.12)],uni('#7b5a3c'),b,loc=(x,-.26,z+.42),seg=12)
            box((x,-.455,z+.2),(.2,.02,.14),uni(CREMEUX,.9),b,bevel=.005)
    return r
def presse():
    """1,9 m : la machine à emballer ; une manivelle (« roue ») et une rampe d'où tombent les papillotes"""
    r=base('presse'); b=r.body; F=uni('#56657a',.5); box((0,-.45,.45),(1.2,.9,.9),F,b,bevel=.08); box((0,-.45,.95),(1.35,1.02,.12),uni('#3f4a5c',.5),b,bevel=.04)
    lathe([(.16,0),(.22,.25),(.52,.72),(.56,.80),(.46,.80),(.0005,.62)],cui(),b,loc=(0,-.45,1.0),seg=20); tas(b,(0,-.45,1.62),.42,.24,14,.08,8)
    e=empty('roue',b,(.70,-.45,.62)); r['roue']=e; torus((0,0,0),.36,.05,uni('#a4483a',.5),e,rot=(0,90,0)); [box((0,0,0),(.05,.68,.06),uni('#a4483a',.5),e,rot=(45*k,0,0),bevel=.01) for k in range(4)]; tube([(0,.0,.34),(.22,.0,.34)],.045,uni('#5a3a28'),e,res=1); sph((0,0,0),(.09,.09,.09),laiton(),e,seg=10)
    pl(b,(-.92,-.45,.52),(.95,.5,.06),'#8d97a6',n=1,rot=(0,-28,0)); [pl(b,(-.92,-.45+s*.26,.58),(.95,.05,.14),'#6d7888',n=1,rot=(0,-28,0)) for s in(-1,1)]
    for i in range(3): papillote(b,(-.70-.24*i,-.45+.08*(i%2),.74-.13*i),(0,28,30*i),.22,SUCRE[(2*i+1)%7],seg=9)
    [lathe([(.0005,0),(.09,0),(.1,.03),(.0005,.05)],laiton(),b,loc=(x,-.905,z),rot=(90,0,0),seg=10) for x,z in((-.4,.7),(.4,.7),(-.4,.2),(.4,.2))]; return r
def caisse_pleine():
    """une caisse prête à partir, débordant de bonbons ; « MÉLASSE » au pochoir"""
    r=base('caisse'); b=r.body; s=1.05
    for sy in(-1,1): [pl(b,(0,sy*.42,.12+.21*i),(s,.06,.19),PLANCHES[(i+1)%3],n=1) for i in range(3)]
    for sx in(-1,1): [pl(b,(sx*s/2,0,.12+.21*i),(.06,.84,.19),PLANCHES[i%3],n=1) for i in range(3)]; [pl(b,(sx*s*.47,sy*.45,.33),(.12,.08,.68),teinte(PLANCHES[3],1.1),n=1) for sy in(-1,1)]
    tas(b,(0,0,.5),.46,.30,26,.09,11); texte(b,'MÉLASSE',(0,-.46,.33),.17,'#3a2620',larg=.7,ep=.012); canne(b,(.28,-.05,.62),(12,22,-20),.62,SUCRE[0]); return r
def guirlande():
    """3 m de fil au mur : des sucettes et des cannes à sécher, une chaussette à qui elle appartient"""
    r=base('guirlande'); b=r.body; Z=lambda x:-.28*(1-(x/1.5)**2); tube([(x,-.12,Z(x)) for x in(-1.5,-.75,0,.75,1.5)],.02,uni('#5a4632'),b,res=1); [sph((s*1.5,-.06,0),(.06,.08,.06),fonte(),b,seg=8) for s in(-1,1)]
    for i in range(8):
        x=-1.25+.36*i; z=Z(x)
        if i==5: tube([(x,-.13,z),(x,-.14,z-.32),(x+.16,-.15,z-.42)],[.09,.085,.06],uni('#f4ead2'),b,res=2); torus((x,-.13,z-.1),.09,.025,uni('#4b6f8c'),b); torus((x,-.135,z-.22),.09,.025,uni('#4b6f8c'),b); continue
        if i%2: canne(b,(x+.0,-.14,z-.56),(0,0,180),.7,SUCRE[(i//2)*2%7])
        else: sucette(b,(x,-.14,z+.02),(180,0,0),.55,SUCRE[(i+1)%7])
    return r
def paillasse():
    """le coin de l'otage : une paillasse, une gamelle, des jours comptés au mur"""
    r=base('paillasse'); b=r.body; box((0,-.55,.11),(1.75,.85,.22),uni('#c9a55c',.95),b,bevel=.09,wob=.03,sub=1); box((.18,-.58,.25),(1.2,.86,.07),uni('#5f7f86',.95),b,bevel=.03,wob=.03,sub=1); sph((-.66,-.55,.28),(.26,.32,.12),uni('#f1ead8',.95),b,seg=14)
    lathe([(.0005,0),(.13,0),(.2,.08),(.17,.08),(.0005,.03)],uni('#7b8494',.4),b,loc=(1.2,-.7,0),seg=14); boule(b,(1.2,-.7,.07),.06,SUCRE[2])
    for g in range(3):
        for i in range(4): pl(b,(-.72+.62*g+.1*i,-.01,1.2),(.04,.03,.34),'#e6dcc4',n=1,wob=0,rot=(0,q.uniform(-5,5),0))
        pl(b,(-.57+.62*g,-.025,1.2),(.52,.03,.04),'#e6dcc4',n=1,wob=0,rot=(0,-24,0))
    return r
def robe():
    """sa robe d'étoiles, pendue trop haut pour lui"""
    r=base('robe'); b=r.body; pl(b,(0,-.04,.0),(.9,.08,.16),PLANCHES[1],n=1); tube([(0,-.06,0),(0,-.22,.02),(0,-.24,.1)],.03,fonte(),b,res=1); m=uni('#33608a',.9)
    lathe([(.09,-.08),(.24,-.16),(.27,-.45),(.33,-.9),(.44,-1.35),(.38,-1.35),(.0005,-1.2)],m,b,loc=(0,-.22,.05),scale=(1,.42,1),seg=18)
    for s in(-1,1): tube([(s*.18,-.22,-.12),(s*.40,-.23,-.42),(s*.44,-.24,-.78)],[.09,.11,.15],m,b,res=3); torus((s*.44,-.24,-.80),.13,.035,uni('#f3c546'),b,rot=(0,0,0))
    torus((0,-.22,-1.28),.42,.04,uni('#f3c546'),b,scale=(1,.42,1))
    for x,z,s in((-.1,-.42,.09),(.12,-.72,.11),(-.16,-1.02,.10)): O.etoile(b,s,uni('#f3c546'),(x,-.36-.02*abs(z),z),(6,0,0),.02)
    return r
def boulet():
    """le boulet et sa chaîne, vers la cheville du sorcier (à x=0) ; c'est un gros caramel dur"""
    r=base('boulet'); b=r.body; sph((.95,.1,.24),(.25,.25,.24),uni('#7a4526',.3),b,seg=20); torus((.95,.1,.24),.247,.03,uni('#4a2a1a',.4),b); torus((.68,.08,.22),.07,.025,fonte(),b,rot=(0,60,0))
    for i in range(5): torus((.10+.115*i,.06*sin(i*1.4),.045),.06,.02,uni('#6d7484',.4),b,rot=(90 if i%2 else 0,0,20*sin(i*2)))
    return r
def tapis():
    """des ronds de sucre fondu par terre, collants et plats"""
    r=base('flaque'); b=r.body
    for x,y,R_,c_ in((0,0,.62,'#d98a3a'),(.72,.34,.3,'#d98a3a'),(-.66,-.28,.22,'#4fb3a4')): lathe([(R_,0),(R_*.93,.022),(.0005,.026)],uni(c_,.2),b,loc=(x,y,0),scale=(1.15,.85,1),seg=20)
    papillote(b,(.12,.05,.09),(0,8,35),.2,SUCRE[3],seg=9); return r
# ---------------------------------------------------------------- le petit sorcier
def sorcier_bonbon(**k):
    """l'otage : des bobettes à pois trop grandes, une seule chaussette, son chapeau pointu et une barbe où des bonbons sont restés collés"""
    pal=dict(manteau=O.PEAU['rose'],ombre=O.PEAU['rouge'],chapeau='#33608a',clair='#f3c546',cuir=O.PEAU['rose'],boucle='#f3c546',acier='#8a95a6')
    r,t,h,m=O.corps('sorcier',pal,'rose','#efe9dc',jambes=None,mains=((-.40,-.16,.42),(.40,-.28,.48)),yeux=dict(rx=.078,rz=.10,dx=.102,z=.0,mz=-.175,mw=.045),sourcil=(.135,.085,.034),nez=(.075,.09,.065))
    peau=uni(O.PEAU['rose'])
    for n,chausse in(('footL',True),('footR',False)):   # pieds nus, une chaussette
        e=r[n]; [D.objects.remove(o) for o in list(e.children)]; c_=uni('#f4ead2') if chausse else peau
        lathe([(.0005,0),(.86,0),(1.,.3),(.8,.75),(.4,1.),(.0005,1.06)],c_,e,scale=(.10,.165,.10),loc=(0,-.05,.01),wob=.006); tube([(0,.02,.06),(0,.02,.30)],[.07,.08],c_,e)
        if chausse: [torus((0,.02,z),.078,.022,uni('#e2574c'),e) for z in(.13,.21)]; sph((-.02,-.195,.06),(.035,.03,.03),peau,e,seg=10)
        else: [sph((.055-.032*i,-.205+.008*abs(i-1),.035),(.024,.026,.024),peau,e,seg=8) for i in range(4)]
    lathe([(.0005,.30),(.215,.30),(.25,.38),(.235,.48),(.19,.57),(.11,.65),(.0005,.67)],peau,t,wob=.008)
    # les bobettes : larges, à pois, l'élastique bien haut
    b=uni('#f6efe0',.9); lathe([(.0005,.17),(.23,.17),(.29,.21),(.30,.29),(.265,.375),(.0005,.38)],b,t,wob=.012); torus((0,0,.375),.255,.030,uni('#4b6f8c',.8),t)
    for s in(-1,1): lathe([(.150,0),(.158,.05),(.13,.12),(.0005,.12)],b,t,loc=(s*.125,-.0,.115),wob=.006); torus((s*.125,0,.125),.145,.018,uni('#4b6f8c',.8),t)
    for i,(a,z) in enumerate(((-150,.27),(-118,.225),(-62,.225),(-30,.27),(-90,.30),(20,.26),(70,.28),(120,.25),(165,.28))): A_=math.radians(a); sph((.272*cos(A_),.272*sin(A_),z),(.045,.045,.045),uni(['#e2574c','#4fb3a4','#f3c546'][i%3]),t,seg=10)
    w_=uni('#efe9dc'); barbe(h,w_,.40,.92); moustache(h,-.30,-.095,.95,.55,w_); calot(h,w_,bas=-.12,R=1.11)
    papillote(h,(.10,-.335,-.24),(0,24,10),.085,'#e2574c',seg=9); boule(h,(-.08,-.345,-.32),.032,'#4fb3a4')
    # le chapeau : petit, pointu, la pointe cassée
    e=poser(h,-11,6,.15,.04); r['chapeau']=e; q_=uni('#33608a',.9); lathe([(.24,0),(.41,-.02),(.43,.015),(.27,.06),(.0005,.06)],q_,e,wob=.012); tube([(0,0,.02),(0,.02,.2),(.02,.05,.36),(.10,.08,.50),(.21,.06,.53)],[.265,.20,.13,.07,.025],q_,e); torus((0,0,.06),.262,.034,uni('#f3c546'),e); sph((.23,.055,.53),(.045,.045,.045),uni('#f3c546'),e,seg=12)
    O.etoile(e,.075,uni('#f3c546'),(-.03,-.225,.20),(-14,0,0),.022)
    w=empty('weapon',m,(0,-.02,0),(10,0,0)); r['weapon']=w; tube([(0,0,-.22),(0,0,.40)],.026,uni('#8a5a38'),w); lathe([(.0005,-.06),(.08,-.03),(.11,.05),(.09,.05),(.0005,.0)],uni('#8a95a6',.4),w,loc=(0,-.07,.44),rot=(20,0,0),seg=14); sph((0,-.075,.47),(.075,.075,.035),mat(SIROP,emit=.5),w,seg=12)
    return r
# ---------------------------------------------------------------- EXPORT : nom -> (fabrique, budget, écrit-on dessus)
TOUT={'western_distillerie':(facade,11000,1),'distillerie_porte':(porte_clouee,2200,1),'distillerie_nuage':(nuage,900,0),'distillerie_chaudron':(chaudron,4200,0),'distillerie_alambic':(alambic,4800,0),'distillerie_table':(table,5200,0),
 'distillerie_bocaux':(bocaux,4200,0),'distillerie_presse':(presse,4600,0),'distillerie_caisse':(caisse_pleine,3600,1),'distillerie_sacs':(sacs,2600,1),'distillerie_guirlande':(guirlande,3800,0),'distillerie_paillasse':(paillasse,1800,0),
 'distillerie_robe':(robe,1900,0),'distillerie_boulet':(boulet,1500,0),'distillerie_sirop':(tapis,700,0),'bonbon_magique':(bonbon_magique,1500,0),'bonbon_miette':(bonbon_miette,40,0),'sorcier_bonbon':(sorcier_bonbon,7900,0)}
if __name__=='__main__':
    import json,export_ue as X
    neuf={}
    for n in sys.argv[1].split(',') if len(sys.argv)>1 else TOUT:
        f,t,mots=TOUT[n]; q.seed(sum(map(ord,n))*7); X.TACHE=5.5; X.MARBRURE=0.; perso=n=='sorcier_bonbon'
        e=X.export(n,droit(f) if mots else f,X.H.get(n),t,'personnages' if perso else 'decor'); neuf[e['fichier']]=e; print('OK',n,e['triangles_affiches'],e['hauteur_totale_m'],[o['nom'] for o in e['objets']],flush=True)
    p=X.OUT+'manifest.json'; m=json.load(open(p,encoding='utf-8'))
    m['fichiers']=[neuf.pop(x['fichier'],x) for x in m['fichiers']]+list(neuf.values()); json.dump(m,open(p,'w',encoding='utf-8'),ensure_ascii=False,indent=1)
