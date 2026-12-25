"""Parures : ce que chaque amélioration ajoute sur le héros, et l'arme de chaque élément.
Une pièce par amélioration, nommée comme elle (ArcUpgrades.cpp) ; id_2, id_3 = autres morceaux de la même amélioration.
Une pièce qui porte le nom d'un sort apparaît dès que ce sort a une amélioration (le marteau dans le dos, le nuage...).
arme_<élément> remplace l'arme. Vue du jeu : de haut et de loin, donc peu de formes, grosses, qui dépassent de la silhouette.
Export : python3 parures.py [guerrier,mage,clerc,archer]"""
import lib, chars
from lib import *
from chars import iron,diron,gold,leath,wood,bone,void
FEU,JAUNE='#ff4a08','#ffb81e'; GLACE,GIVRE='#7fd8ff','#d4f4ff'; ECLAIR='#ffe22e'; EAU,ECUME='#1f78e8','#a8dcff'; VENIN,VENIN2='#6be01f','#2f6a1c'; SACRE,LUMIERE='#ffc83a','#fff0b0'; HUILE='#241a1c'; NUIT='#7a3cff'
def lu(c,e=.35): return mat(c,.5,emit=e)            # lueur : douce sur les grandes formes, le jeu la multiplie par 12
def or_(): return mat('#e8b040',.38,.6)
def blanc(): return mat('#f2ead8',.8)
# ---------------------------------------------------------------- petites formes
def pic(p,loc,rot,r,l,m,seg=10): return lathe([(1,0),(.72,.45),(.0005,1)],m,p,loc=loc,rot=rot,scale=(r,r,l),seg=seg)
def cristal(p,loc,rot,r,l,m=None): return lathe([(.55,-.12),(1,.18),(.8,.62),(.0005,1)],m or lu(GLACE,.22),p,loc=loc,rot=rot,scale=(r,r,l),seg=6,smooth=False)
def boule(p,loc,r,m,seg=14,**k): return sph(loc,r if hasattr(r,'__len__') else (r,)*3,m,p,seg=seg,**k)
def flamme(p,loc,h,r,rot=(0,0,0),c=FEU,c2=JAUNE,s=1):
    e=empty('f',p,loc,rot)
    tube([(0,0,-r*.5),(s*r*.25,0,h*.25),(-s*r*.35,0,h*.62),(s*r*.55,0,h)],[r*.7,r,r*.55,.004],lu(c,.45),e,res=3)
    tube([(0,-r*.35,-r*.3),(s*r*.1,-r*.5,h*.22),(-s*r*.15,-r*.3,h*.55)],[r*.5,r*.68,.004],lu(c2,.7),e,res=3); return e
def eclair(p,loc,rot,l,w,m=None,n=3,th=None):
    """éclair de bande dessinée : des biais larges qui se rejoignent par un cran, une pointe au bout"""
    G=[];Q=[]; n=max(2,min(n,int(l/(w*1.25))))  # crans trop serrés = on dirait une plume
    for i in range(n):
        z0,z1=l*i/n,l*(i+1)/n; k=w*(.62-.4*i/n); d=w*.42; f=i==n-1
        G+=[(-d-k*.5+w*.25*(i>0),z0)]; Q+=[(-d+k+w*.25*(i>0),z0)]
        if f: G+=[(d*.9,l*1.1)]
        else: G+=[(d*.55-k*.55,z1+l*.03)]; Q+=[(d+k*.75,z1+l*.03)]
    return poly(G+Q[::-1],th or w*.36,m or lu(ECLAIR,.6),p,loc=loc,rot=rot,bevel=w*.035)
def goutte(p,loc,r,m,rot=(0,0,0)): return lathe([(.0005,-1),(.72,-.68),(1,-.1),(.6,.7),(.0005,1.9)],m,p,loc=loc,rot=rot,scale=r,seg=12)
def lame(p,loc,rot,l,w,m=None):
    """lame courbe qui sort vers +x"""
    return poly([(0,-w*.5),(l*.55,-w*.42),(l,w*.5),(l*.55,w*.35),(0,w*.5)],w*.28,m or mat('#d6dde6',.4,.3),p,loc=loc,rot=rot,bevel=w*.07)
def marteau(p,loc,rot,s=1.,tete=None,manche=None):
    e=empty('mt',p,loc,rot,s); cyl((0,0,-.38),.04,.04,.7,manche or wood(),e,seg=10)
    t=tete or iron(); box((0,0,.38),(.44,.24,.24),t,e,bevel=.04)
    for q in(-1,1): box((q*.2,0,.38),(.09,.29,.29),or_() if tete is None else mat('#fff0c0',.5),e,bevel=.03)
    boule(e,(0,0,-.4),.06,or_()); return e
def aile(p,loc,rot,s,m,m2=None,n=4,cote=1):
    e=empty('al',p,loc,rot,s)
    for i in range(n):
        a=78-i*24; l=.62-.09*i
        lathe([(.0005,-.08),(.6,.12),(1,.55),(.7,.88),(.0005,1)],m2 if m2 and i%2 else m,e,loc=(cote*.02,.02*i,-.05*i),rot=(0,cote*a,0),scale=(.105,.04,l),seg=10)
    return e
def nuage(p,s,c='#8f8aa8'):
    for x,y,z,r in((0,0,0,.2),(-.2,.02,-.04,.15),(.2,0,-.03,.16),(.07,.03,.12,.15),(-.1,-.04,.08,.13),(.03,-.1,-.05,.15)): boule(p,(x*s,y*s,z*s),r*s,mat(c,.9),wob=.02)
def vague(p,r,z,n,h,m,m2,sens=1):
    """couronne de vagues qui déferlent"""
    torus((0,0,z),r,h*.34,m,p,scale=(1,1,.8))
    for i in range(n):
        e=empty('v',p,(0,0,z),(0,0,360*i/n)); q=sens
        tube([(r,-q*.1,-h*.1),(r+.02,0,h*.6),(r+.05,q*h*.62,h*.92),(r+.07,q*h*.98,h*.55)],[h*.36,h*.34,h*.22,h*.08],m,e,res=3)
        boule(e,(r+.07,q*h*.98,h*.55),h*.17,m2,seg=10)
def anneau(n,r,z,f):
    for i in range(n): a=2*math.pi*i/n; f(i,(r*math.cos(a),r*math.sin(a),z),math.degrees(a))
def etend(p,pts,rad,m,**k): return tube(pts,rad,m,p,res=3,**k)
class Atelier:
    """accroche une pièce à une articulation ; t = taille, comparée par comparer.py"""
    def __init__(s,r,t=1.): s.r=r; s.t=t; s.pieces={}
    def __call__(s,nom,art,loc=(0,0,0),rot=(0,0,0)):
        arme=nom.startswith('arme_'); e=empty(nom,s.r[art],loc,rot,1. if arme else s.t); s.pieces[nom]=(e,art); return e
def communs(A,z,x):
    for i,q in enumerate((-1,1)):
        e=A('double_glas'+('' if i==0 else '_2'),'body',(q*x,.12,z))
        lathe([(1.,-.6),(.86,-.42),(.62,.2),(.4,.55),(.0005,.62)],lu(GLACE,.2),e,scale=.2,seg=14); torus((0,0,-.115),.2,.025,blanc(),e); boule(e,(0,0,-.16),.055,mat(GIVRE,.4)); torus((0,0,.15),.05,.018,iron(),e,rot=(90,0,0))
        e=A('double_tonnerre'+('' if i==0 else '_2'),'body',(q*(x+.02),.02,z+.3))
        boule(e,(0,0,0),.13,lu(ECLAIR,.6))
        for j in range(4): eclair(e,(0,0,0),(0,45+90*j,0),.34,.17,None,2)
# ---------------------------------------------------------------- GUERRIER
def guerrier(A):
    e=A('belier','head',(0,0,.1))
    for q in(-1,1):
        P=[(q*.3,0,.05),(q*.5,.06,.2),(q*.62,.24,.12),(q*.62,.28,-.12),(q*.6,.08,-.22),(q*.66,-.08,-.1)]; etend(e,P,[.13,.13,.11,.085,.055,.01],bone())
        for (x,y,z),t in zip(P[1:4],(.128,.108,.084)): torus((x,y,z),t,.02,mat('#a08a5c',.8),e,rot=(60,q*40,0))
    for i,(k,q) in enumerate((('footL',-1),('footR',1))):
        e=A('elan'+('' if i==0 else '_2'),k,(q*.14,.06,.2)); aile(e,(0,0,0),(-10,0,q*-14),1.5,or_(),blanc(),3,q)
    e=A('charge_ardente','head',(0,.02,.33))
    for y,h,r in((-.12,.36,.11),(.06,.52,.14),(.25,.4,.115)): flamme(e,(0,y,0),h,r,(-14-60*max(0,y),0,90))
    for i,(k,q) in enumerate((('footL',-1),('footR',1))):
        e=A('charge_ardente_'+str(i+2),k,(q*.06,.04,.08))
        for a in(-1,0,1): flamme(e,(a*.08,.1,0),.3-.05*abs(a),.085,(-50,0,a*32),s=1 if a else -1)
    e=A('tempete_lames','body',(0,0,.34))
    anneau(3,.3,0,lambda i,p,a:lame(e,p,(-70,0,a),.6,.26)); torus((0,0,0),.31,.03,mat('#8e2a26',.7),e)
    e=A('lames_folles','body',(0,0,.62)); anneau(3,.62,0,lambda i,p,a:lame(e,p,(-78,0,a+70),.44,.2,mat('#ff6a55',.5,emit=.25)))
    e=A('cyclone','body',(0,0,.08))
    for k in range(2):
        P=[((.42+.2*u)*math.cos(k*math.pi+u*6.6),(.42+.2*u)*math.sin(k*math.pi+u*6.6),u*.62) for u in [i/11 for i in range(12)]]; etend(e,P,[.012]+[.05]*9+[.035,.006],lu('#a8f0dc',.25))
    e=A('marteau','body',(-.22,.42,.78),(0,-36,0)); marteau(e,(0,0,0),(0,0,0),1.2)
    e=A('ricochet','body',(-.5,.44,1.3))
    for x,y,z,r in((-.3,0,-.1,.11),(-.08,.02,.13,.13),(.24,0,.16,.1)): boule(e,(x,y,z),r,mat('#8fb4e8',.35,.3)); torus((x,y,z),r*1.02,.018,or_(),e,rot=(60,20,0))
    e=A('retour','body',(0,.02,.5),(0,-24,0))   # la chaîne qui ramène le marteau, en bandoulière
    anneau(15,.4,0,lambda i,p,a:torus(p,.075,.027,lu(SACRE,.35),e,rot=(90 if i%2 else 0,0,a+90),scale=(1.35,1,1)))
    e=A('marteau_foudre','body',(-.49,.45,1.15),(0,-36,0))
    for a in(-75,-25,25,75): eclair(e,(0,0,0),(0,a,0),.55,.24)
    e=A('ralliement','body',(.24,.36,.86),(-4,9,0)); cyl((0,0,-.62),.032,.032,1.77,wood(),e,seg=10); boule(e,(0,0,1.18),.06,or_()); cyl((-.02,0,1.05),.02,.02,.46,wood(),e,rot=(0,90,0),seg=8)
    poly([(0,1.03),(.44,1.03),(.44,.52),(.33,.62),(.22,.48),(.11,.62),(0,.52)],.035,mat('#c22e24',.9),e); poly([(.16,.72),(.22,.66),(.28,.72),(.28,.9),(.22,.96),(.16,.9)],.06,or_(),e)
    e=A('soif_sang','head',(0,0,.3)); s=mat('#d01222',.25,emit=.12)
    lathe([(1.,-.06),(1.02,.02),(.75,.22),(.0005,.36)],s,e,scale=(.375,.375,.32),seg=18,wob=.02)
    anneau(9,.375,-.08,lambda i,p,a:p[1]>-.3 and goutte(e,(p[0],p[1],p[2]-.07*(i%3)),.065,s))
    for q in(-1,1): pic(e,(q*.3,-.25,-.06),(174,0,0),.05,.2,s)
    for i,q in enumerate((-1,1)):
        e=A('cri_givre'+('' if i==0 else '_2'),'body',(q*.32,.03,.58))
        for a,l,t in((62,.36,20),(30,.5,-14),(4,.34,12)): cristal(e,(0,0,0),(t,q*a,0),.09,l,lu(GLACE if a!=30 else GIVRE,.22))
    # épées : même garde, une lame par élément
    def garde(e): box((0,0,.12),(.38,.085,.08),gold(),e,bevel=.02); cyl((0,0,-.13),.032,.032,.24,leath(),e,seg=10); boule(e,(0,0,-.16),.055,gold())
    e=A('arme_feu','weapon'); garde(e)
    N=9; W=[(.15*(1-.55*i/N)*(1+.35*math.sin(i*2.1)),.16+1.02*i/N) for i in range(N+1)]; poly([(-x,z) for x,z in W]+[(.04,1.42)]+[(x,z) for x,z in W[::-1]],.055,lu(FEU,.4),e,bevel=.015)
    poly([(-.045,.18),(-.07,.5),(-.03,.8),(.01,1.12),(.04,.8),(.075,.5),(.045,.18)],.085,lu(JAUNE,.7),e,bevel=.01)
    for q,z in((-1,.42),(1,.66),(-1,.88)): flamme(e,(q*.11,0,z),.26,.06,(0,q*34,0),s=q)
    e=A('arme_froid','weapon'); garde(e); cristal(e,(0,0,.2),(0,0,0),.17,1.2,lu(GLACE,.25))
    for q,z,l in((-1,.3,.42),(1,.46,.4),(-1,.72,.3),(1,.86,.26)): cristal(e,(q*.05,0,z),(0,q*36,0),.075,l,lu(GIVRE,.3))
    e=A('arme_foudre','weapon'); garde(e); eclair(e,(0,0,.16),(0,0,0),1.2,.32,lu(ECLAIR,.55),3,.08); eclair(e,(.08,0,.5),(0,58,0),.36,.17,None,2); eclair(e,(-.06,0,.8),(0,-52,0),.32,.15,None,2)
    e=A('arme_eau','weapon'); garde(e); etend(e,[(0,0,.14),(-.05,0,.5),(.06,0,.88),(.0,0,1.2),(.2,0,1.36),(.34,0,1.2),(.24,0,1.1)],[.1,.14,.13,.12,.085,.05,.015],lu(EAU,.2),scale=(1,.6,1))
    for q,z in((-1,.42),(1,.78)): etend(e,[(q*.04,0,z),(q*.2,0,z+.16),(q*.3,0,z+.06)],[.08,.06,.01],mat(ECUME,.4),scale=(1,.6,1))
    for x,z,r in((.22,1.5,.05),(-.2,1.12,.045),(.26,.5,.04)): boule(e,(x,0,z),r,mat(ECUME,.3))
    e=A('arme_poison','weapon'); garde(e); poly([(-.09,.16),(-.12,.38),(-.2,.36),(-.12,.52),(-.13,.68),(-.22,.66),(-.12,.84),(-.1,1.02),(.02,1.3),(.1,1.02),(.13,.84),(.21,.76),(.12,.62),(.2,.48),(.11,.36),(.09,.16)],.06,mat(VENIN2,.45),e,bevel=.015)
    poly([(-.035,.18),(-.04,.95),(.01,1.14),(.045,.95),(.035,.18)],.09,lu(VENIN,.4),e,bevel=.01)
    for x,z in((-.2,.3),(.2,.42),(-.21,.6)): goutte(e,(x,0,z-.05),.05,lu(VENIN,.45))
    communs(A,.86,.62)
# ---------------------------------------------------------------- MAGE
def mage(A):
    e=A('arc_fourchu','handL',(-.1,-.03,.04),(0,-24,0)); eclair(e,(0,0,0),(0,0,0),.34,.26,None,2)
    for q in(-1,1): eclair(e,(q*.02,0,.24),(0,q*38,0),.6,.27)
    e=A('surcharge','handL',(-.1,-.04,0)); boule(e,(0,0,0),.2,lu('#fff6a0',.8))
    for i in range(3): torus((0,0,0),.3,.027,lu(ECLAIR,.6),e,rot=(60*i+20,60*i,0))
    e=A('arc_givre','handL',(-.08,-.03,0))
    for a,b,l in((-14,0,.68),(48,10,.42),(-60,-10,.6),(0,55,.42),(0,-55,.42)): cristal(e,(0,0,.02),(b,a,0),.115,l,lu(GIVRE if l>.5 else GLACE,.25))
    N=(-.52,.14,.56); e=A('orage','head',N); nuage(e,1.05)
    e=A('deluge','head',(N[0],N[1],N[2]-.2))
    for x,y,z in((-.22,0,0),(-.08,-.1,-.1),(.06,.06,-.02),(.2,-.03,-.1),(-.15,.08,-.17)): goutte(e,(x*1.2,y,z-.03),.075,lu(EAU,.25))
    e=A('nuage_chasseur','head',N)
    for q in(-1,1):
        boule(e,(q*.095,-.235,.03),(.062,.03,.08),lu(ECLAIR,.9)); box((q*.1,-.26,.135),(.13,.035,.04),mat('#3a3450',.9),e,rot=(0,q*24,0),bevel=.01)
    for x,a in((-.16,14),(.14,-12)): eclair(e,(x,0,-.12),(0,180+a,0),.42,.2)
    e=A('nuage_fidele','head',N); etend(e,[(.02,-.02,-.12),(.16,-.1,-.34),(.34,-.08,-.3)],.016,gold()); torus((0,0,-.1),.2,.03,mat('#d8402e',.7),e); boule(e,(0,-.21,-.14),.06,or_())
    for q in(-1,1): etend(e,[(q*.14,-.24,.02),(q*.09,-.255,.07),(q*.04,-.25,.02)],.017,lu(LUMIERE,.9))
    e=A('sol_ardent','body',(0,0,.06)); anneau(8,.4,0,lambda i,p,a:flamme(e,p,.36 if i%2 else .27,.1,(0,24,a),s=1 if i%2 else -1))
    e=A('eclats_feu','body',(0,0,.5))
    def f(i,p,a): boule(e,p,.085,lu(JAUNE,.8)); flamme(e,p,.3,.085,(90,0,a))
    anneau(5,.66,0,f)
    e=A('soleil_lent','body',(0,.52,.95)); boule(e,(0,0,0),.19,lu(JAUNE,.7),seg=16)
    for i in range(9): pic(e,(.2*math.sin(i*.698),0,.2*math.cos(i*.698)),(0,40*i,0),.07,.2,lu(FEU,.5),8)
    e=A('sillage','body',(0,.3,.1))
    for a,l in((-46,.75),(0,.95),(46,.75)): eclair(e,(.004*a,0,0),(-72,0,-a),l,.32)
    e=A('double_pas','body',(0,.3,.55))
    for q in(-1,1):
        for a,l in((66,.85),(38,.7),(94,.6)): eclair(e,(q*.06,0,0),(-14,q*a,0),l,.27,lu('#fff08a',.5))
    for i,(k,q) in enumerate((('footL',-1),('footR',1))):
        e=A('pas_braise'+('' if i==0 else '_2'),k,(q*.12,-.1,.06)); boule(e,(0,-.05,.02),(.15,.2,.1),mat('#2a1716',.9),wob=.03); torus((0,-.05,.05),.13,.025,lu(FEU,.6),e,scale=(1,1.3,1))
        for a in(-1,1): flamme(e,(q*.06,.02+a*.09,.05),.28,.075,(a*-24,q*42,0),s=a)
    # bâtons : la même fourche, une tête par élément
    T=(.02,0,.8)
    def baton(e,fourche=True):
        etend(e,[(0,0,-.46),(.02,0,-.1),(-.015,0,.3),(.02,0,.62)],[.028,.032,.034,.042],wood())
        if fourche:
            for q in(-1,1): etend(e,[(.02,0,.6),(q*.15+.02,0,.7),(q*.15+.02,0,.86)],[.042,.034,.01],wood())
    e=A('arme_feu','weapon'); baton(e)
    for x,h,r,q in((0,.62,.16,1),(-.13,.38,.09,-1),(.13,.4,.09,1)): flamme(e,(T[0]+x,0,.7),h,r,(0,x*90,0),s=q)
    e=A('arme_froid','weapon'); baton(e,False)
    for a,b,l,w in((0,0,.62,.13),(42,0,.42,.08),(-42,0,.42,.08),(0,42,.36,.08),(0,-42,.36,.08)): cristal(e,(T[0],0,.64),(b,a,0),w,l,lu(GLACE if l<.5 else GIVRE,.25))
    e=A('arme_foudre','weapon'); baton(e); boule(e,T,.13,lu('#fff6a0',.8))
    for a in(0,-68,68): eclair(e,T,(0,a,0),.55 if a==0 else .45,.25)
    e=A('arme_eau','weapon'); baton(e); boule(e,T,.17,lu(EAU,.25),wob=.02)
    etend(e,[(T[0]-.26,0,.72),(T[0]-.12,-.16,.78),(T[0]+.14,-.16,.86),(T[0]+.28,0,.98),(T[0]+.12,.12,1.12),(T[0]-.06,.02,1.2)],[.01,.05,.06,.06,.05,.01],mat(ECUME,.35))
    for x,z,r in((-.22,1.08,.05),(.2,1.24,.04)): boule(e,(x,0,z),r,mat(ECUME,.3))
    e=A('arme_poison','weapon'); baton(e,False)
    lathe([(.0005,-.8),(.7,-.66),(1,-.1),(.72,.5),(.32,.72),(.32,1.1),(.44,1.2)],lu(VENIN,.35),e,loc=T,scale=.19,seg=14); cyl((T[0],0,1.),.06,.075,.1,mat('#8a5a34',.9),e,seg=10)
    etend(e,[(.09,0,.2),(-.08,-.05,.32),(.1,-.05,.46),(-.08,-.03,.58),(-.2,-.1,.72),(-.22,-.2,.86)],[.01,.035,.042,.045,.045,.05],mat(VENIN2,.5)); boule(e,(-.22,-.24,.88),(.065,.09,.055),mat('#4a9a2a',.5))
    for x,z in((.2,.62),(.13,.5)): goutte(e,(x,0,z),.045,lu(VENIN,.45))
    communs(A,.86,.62)
# ---------------------------------------------------------------- CLERC
def clerc(A):
    e=A('raz_maree','body'); vague(e,.4,.1,8,.24,lu(EAU,.12),mat(ECUME,.4))
    e=A('ressac','body'); vague(e,.42,.36,6,.2,mat('#6cc0f5',.35),blanc(),-1)
    e=A('vague_lumiere','body',(0,0,.22)); torus((0,0,0),.4,.05,lu(SACRE,.45),e)
    anneau(10,.42,0,lambda i,p,a:pic(e,p,(0,72,a),.075,.32 if i%2 else .22,lu(LUMIERE if i%2 else SACRE,.45)))
    e=A('purification','head',(0,0,.17)); torus((0,0,0),.345,.035,mat('#4c8a3a',.9),e)
    def f(i,p,a):
        for j in range(5): t=j*1.257; boule(e,(p[0]*1.04+.062*math.cos(t),p[1]*1.04+.062*math.sin(t),.04),(.05,.05,.028),blanc(),seg=8)
        boule(e,(p[0]*1.04,p[1]*1.04,.065),.035,or_(),seg=8)
    anneau(7,.345,0,f)
    for i,q in enumerate((-1,1)):
        e=A('armure_foi'+('' if i==0 else '_2'),'body',(q*.31,0,.55),(0,q*26,0)); lathe([(1.08,-.35),(1.12,-.1),(.86,.5),(.4,.82),(.0005,.9)],or_(),e,scale=(.24,.25,.22),seg=16); torus((0,0,-.05),.26,.03,mat('#f6e6b0',.5),e)
        box((0,0,.21),(.05,.17,.05),blanc(),e,bevel=.012); box((0,0,.21),(.15,.05,.05),blanc(),e,bevel=.012)
    e=A('resurrection','body',(0,.33,.6))
    for q in(-1,1): aile(e,(q*.05,0,.05),(-16,0,q*-16),1.15,blanc(),mat('#ffe3a0',.7),4,q)
    e=A('priere_vengeresse','head',(.03,0,.52),(14,-13,0)); torus((0,0,0),.24,.038,lu('#ff3a1a',.5),e)
    anneau(9,.25,0,lambda i,p,a:pic(e,p,(0,90,a),.06,.26 if i%2 else .17,lu('#ff5a2a' if i%2 else SACRE,.45)))
    H=lambda:mat('#f0b52e',.4,.5)
    e=A('marteau_sacre','body',(0,.44,.7)); marteau(e,(0,0,0),(0,0,0),1.,H(),mat('#f2ead8',.7))
    e=A('trio_sacre','body',(0,.47,.55))
    for q in(-1,1): marteau(e,(q*.18,0,.08),(0,q*42,0),.9,H(),mat('#f2ead8',.7))
    e=A('jugement','body',(0,.56,.84)); lathe([(.0005,-.5),(1,-.4),(1,.4),(.0005,.5)],lu(LUMIERE,.35),e,scale=(.3,.3,.05),rot=(90,0,0),seg=18)
    for i in range(12): pic(e,(.3*math.sin(i*.5236),0,.3*math.cos(i*.5236)),(0,30*i,0),.065,.3 if i%2 else .2,lu(SACRE,.45),8)
    e=A('orbite','body',(0,0,.5))
    for q in(-1,1): marteau(e,(q*.8,0,0),(q*62,0,0),.75,lu(SACRE,.3),blanc())
    e=A('sanctuaire_errant','body',(0,0,.03)); torus((0,0,0),.68,.028,lu(SACRE,.5),e,scale=(1,1,.7)); torus((0,0,0),.52,.016,lu(LUMIERE,.5),e)
    def f(i,p,a): box(p,(.2,.055,.045),lu(LUMIERE,.6),e,rot=(0,0,a),bevel=.01); box(p,(.055,.15,.045),lu(LUMIERE,.6),e,rot=(0,0,a),bevel=.01)
    anneau(4,.68,.01,f)
    e=A('dernier_jugement','body',(-.4,.42,.7)); lathe([(1.12,-.72),(.98,-.5),(.66,.2),(.5,.62),(.0005,.78)],mat('#c98a2c',.4,.6),e,scale=.26,seg=16); torus((0,0,-.17),.275,.03,or_(),e); boule(e,(0,0,-.22),.075,lu('#ff5a2a',.5)); torus((0,0,.24),.06,.022,iron(),e,rot=(90,0,0))
    e=A('bastion','body',(0,0,.2)); q=mat('#8d8a92',.9); shell([(.43,0),(.44,.2)],q,e,th=.07,seg=24,wob=.01); anneau(8,.435,.25,lambda i,p,a:box(p,(.09,.19,.13),q,e,rot=(0,0,a),bevel=.015))
    anneau(4,.47,.1,lambda i,p,a:box(p,(.04,.1,.12),mat('#39506b',.9),e,rot=(0,0,a+45),bevel=.01))
    # masses
    T=(0,0,.8)
    def manche(e): cyl((0,0,-.2),.032,.036,.88,wood(),e,seg=10); torus((0,0,.6),.055,.024,gold(),e)
    e=A('arme_feu','weapon'); manche(e); boule(e,T,.18,mat('#3a1c18',.8),wob=.03); torus(T,.18,.03,lu(FEU,.6),e,rot=(25,20,0)); torus(T,.18,.03,lu(JAUNE,.7),e,rot=(80,40,0))
    for a in(-80,-38,0,38,80): flamme(e,(.1*math.sin(math.radians(a)),0,.82),.42 if a==0 else .33,.1,(0,a,0),s=1 if a>0 else -1)
    e=A('arme_froid','weapon'); manche(e); boule(e,T,.16,lu(GLACE,.25))
    for a in range(0,360,60): cristal(e,T,(0,a,0),.09,.36,lu(GIVRE if a%120 else GLACE,.28))
    for a in(90,-90): cristal(e,T,(a,0,0),.09,.3,lu(GIVRE,.28))
    e=A('arme_foudre','weapon'); manche(e); boule(e,T,.17,mat('#5a5f7a',.5,.3)); torus(T,.175,.028,or_(),e)
    for a in(0,72,144,216,288): eclair(e,T,(0,a,0),.45,.24,None,2)
    e=A('arme_eau','weapon'); manche(e); boule(e,T,.2,lu(EAU,.22),wob=.03)
    for i in range(5): a=i*72; g=empty('v',e,T,(0,a,0)); etend(g,[(0,0,.14),(.05,0,.3),(.18,0,.34),(.22,0,.24)],[.08,.065,.04,.01],lu(EAU,.2)); boule(g,(.21,0,.23),.04,mat(ECUME,.3))
    e=A('arme_poison','weapon'); manche(e); boule(e,T,.18,mat(VENIN2,.5),wob=.03)
    for a in range(0,360,45): pic(e,(.15*math.sin(math.radians(a)),0,.8+.15*math.cos(math.radians(a))),(0,a,0),.055,.19,lu(VENIN,.4),8)
    for x,y,r in((-.08,-.15,.07),(.09,-.14,.05),(.02,-.17,.045)): boule(e,(x,y,.82+x),r,lu(VENIN,.5))
    for x,z in((-.1,.5),(.09,.54)): goutte(e,(x,0,z),.05,lu(VENIN,.45))
    communs(A,.88,.62)
# ---------------------------------------------------------------- ARCHER
def fleche(p,loc,rot,l,m,plume,pointe=None,s=1.):
    e=empty('fl',p,loc,rot); cyl((0,0,0),.024*s,.024*s,l,wood(),e,seg=6,bevel=0)
    if pointe: pointe(e,(0,0,l))
    for a in(0,90): poly([(-.085*s,-.02),(0,.06),(.085*s,-.02),(.085*s,.18*s),(0,.26*s),(-.085*s,.18*s)],.025,plume,e,loc=(0,0,l*.98 if not pointe else 0),rot=(0,0,a),bevel=0)
    return e
def archer(A):
    e=A('salve_givre','body',(.08,.36,.62))
    for a in(-14,18,50): fleche(e,(0,.02*a/20,0),(-10,a,0),.62,None,mat(GIVRE,.5),lambda q,p:cristal(q,p,(0,0,0),.13,.42,lu(GLACE,.3)),1.1)
    e=A('echo_givre','body',(0,0,.55)); anneau(3,.72,0,lambda i,p,a:cristal(e,(p[0],p[1],-.16),(0,14,a),.1,.42,lu(GIVRE,.35)))
    e=A('trait_orage','body',(.12,.36,.6))
    for a,l in((-16,.75),(14,.9),(44,.75)): eclair(e,(.003*a,0,0),(-12,a,0),l,.28)
    e=A('grappe','body',(0,0,.35))
    def f(i,p,a): boule(e,p,.15,mat('#b8281e',.45)); cyl((p[0]*1.12,p[1]*1.12,.12),.036,.03,.06,or_(),e,seg=8); boule(e,(p[0]*1.18,p[1]*1.18,.24),.06,lu(JAUNE,.9),seg=8)
    anneau(5,.38,0,lambda i,p,a:f(i,(-p[1],-p[0],0),a))
    e=A('napalm','body',(.42,.08,.3)); lathe([(.0005,-1),(.8,-.95),(1,-.4),(.85,.3),(.4,.62),(.4,1.)],mat('#c2561e',.35),e,scale=.2,seg=14); torus((0,0,-.03),.2,.028,or_(),e); flamme(e,(0,0,.24),.5,.15)
    e=A('aspirante','body',(-.46,.22,.42)); boule(e,(0,0,0),.15,mat('#140a26',.3))
    for k in range(3): P=[((.13+.17*u)*math.cos(k*2.09+u*3.4),(.13+.17*u)*math.sin(k*2.09+u*3.4),.03*k-.03) for u in [i/6 for i in range(7)]]; etend(e,P,[.05,.05,.045,.04,.03,.02,.005],lu(NUIT,.5))
    e=A('trois_nappes','body',(0,.42,.32))
    for q in(-1,0,1):
        g=empty('j',e,(q*.4,-.2*abs(q),.05*(1-abs(q))),(-8,q*14,0)); lathe([(.0005,-1),(.7,-.96),(1,-.3),(.85,.35),(.36,.7),(.36,.95),(.5,1.02)],mat(HUILE,.22),g,scale=.2,seg=14); torus((0,0,-.02),.197,.03,or_(),g); goutte(g,(.05,.14,-.1),.035,mat('#5a3c1a',.2))
    e=A('incendiaire','body',(-.3,.34,.45),(-22,-24,0)); cyl((0,0,-.25),.04,.055,.62,wood(),e,seg=10); lathe([(.7,0),(1,.5),(.9,1)],diron(),e,loc=(0,0,.34),scale=(.1,.1,.14),seg=12); flamme(e,(0,0,.46),.46,.135)
    e=A('venin','body',(0,-.01,.64)); etend(e,[(.05,.36,-.12),(-.3,.2,-.03),(-.32,-.12,0),(0,-.32,-.03),(.32,-.12,.0),(.34,.16,.05),(.42,.1,.2),(.46,-.08,.27)],[.012,.055,.08,.09,.09,.085,.075,.08],mat('#4a9a2a',.45)); boule(e,(.46,-.15,.29),(.11,.15,.085),mat('#5fb834',.45))
    for q in(-1,1): boule(e,(.46+q*.065,-.2,.35),.034,lu(JAUNE,1.),seg=8)
    etend(e,[(.46,-.28,.27),(.46,-.38,.25),(.5,-.43,.27)],[.014,.012,.004],mat('#d0283a',.5))
    for x,y,z in((-.33,-.1,.07),(-.02,-.33,.06),(.32,-.1,.08),(-.27,.22,.03)): boule(e,(x,y,z),(.05,.05,.03),lu(VENIN,.5),seg=8)
    e=A('averse_errante','body',(0,.38,.42))
    for i in range(7): fleche(e,(0,.006*i,0),(-10,-75+25*i,0),.74,None,mat(['#d9cba6','#c23a2c'][i%2],.85),None,1.25)
    e=A('pluie_chasse','body',(.38,.06,.66)); e.scale=(1.5*A.t,)*3; boule(e,(0,0,.15),(.12,.15,.17),mat('#8a5a34',.85)); boule(e,(0,-.05,.34),.105,mat('#e8dcc0',.85)); pic(e,(0,-.13,.33),(108,0,0),.04,.11,or_(),8)
    for q in(-1,1):
        boule(e,(q*.05,-.125,.375),.028,lu(JAUNE,1.),seg=8); lathe([(.0005,-1),(.8,-.3),(1,.3),(.0005,.9)],mat('#5d3a20',.9),e,loc=(q*.12,.04,.15),rot=(24,q*-14,0),scale=(.045,.11,.19),seg=10)
    box((0,.2,.05),(.14,.2,.03),mat('#5d3a20',.9),e,rot=(28,0,0),bevel=.01)
    e=A('pluie_feu','body',(0,.42,.62))
    for a in(-64,-32,0,32,64): flamme(e,(.13*math.sin(math.radians(a)),0,.1*math.cos(math.radians(a))),.6 if a==0 else .5,.115,(-8,a,0),s=1 if a>0 else -1)
    # arcs : même poignée, des branches par élément ; corde du côté x=.19
    B=[(.2,0,.72),(.13,0,.62),(-.02,0,.3),(0,0,0),(-.02,0,-.3),(.13,0,-.52),(.2,0,-.6)]
    def arc(e,m,corde,ep=1.):
        etend(e,B,[.012*ep,.03*ep,.04*ep,.044,.04*ep,.03*ep,.012*ep],m); torus((0,0,.1),.042,.016,gold(),e); torus((0,0,-.1),.042,.016,gold(),e); etend(e,[(.19,0,.7),(.19,0,-.58)],.012,corde)
    HB=((-.02,.3,-62),(.1,.56,-20),(-.02,-.3,-118),(.1,-.48,-160))
    e=A('arme_feu','weapon'); arc(e,mat('#5a2018',.8),lu(JAUNE,.8),1.3)
    for x,z,a in HB: flamme(e,(x,0,z),.36,.095,(0,a,0),s=1 if z>0 else -1)
    e=A('arme_froid','weapon'); arc(e,lu(GLACE,.2),lu(GIVRE,.7),1.3)
    for x,z,a in HB: cristal(e,(x,0,z),(0,a,0),.09,.36,lu(GIVRE,.28)); cristal(e,(x,0,z-.09),(0,a-24,0),.06,.24,lu(GLACE,.25))
    e=A('arme_foudre','weapon'); arc(e,mat('#5a5f8a',.6),lu(ECLAIR,.9),1.2)
    for x,z,a in HB: eclair(e,(x,0,z),(0,a,0),.45,.24)
    e=A('arme_eau','weapon'); arc(e,lu(EAU,.2),mat(ECUME,.3),1.6)
    for x,z,a in HB: g=empty('v',e,(x,0,z),(0,a,0)); etend(g,[(0,0,0),(.02,0,.18),(.14,0,.26),(.2,0,.16)],[.085,.07,.045,.01],lu(EAU,.2)); boule(g,(.19,0,.15),.045,mat(ECUME,.3))
    e=A('arme_poison','weapon'); arc(e,mat(VENIN2,.5),lu(VENIN,.7),1.4)
    for x,z,a in HB: pic(e,(x,0,z),(0,a,0),.07,.27,lu(VENIN,.4),8)
    for x,z in((-.06,.12),(-.08,-.16),(.16,-.66)): goutte(e,(x,0,z-.06),.05,lu(VENIN,.5))
    communs(A,.9,.66)
# ---------------------------------------------------------------- MUSICIEN
FETE=['#e8345a','#ffb02a','#1fb09a','#f4722a','#f06ab8','#7cc23a']
def petite_note(p,loc,r,m,rot=0,s=1.):
    e=empty('nt',p,loc,(0,rot,0),s); boule(e,(0,0,-r),(r*.62,r*.45,r*.48),m,seg=10); etend(e,[(r*.48,0,-r),(r*.5,0,r*1.05)],r*.17,m); etend(e,[(r*.5,0,r),(r*.95,0,r*.55),(r*.9,0,0)],[r*.24,r*.2,.01],m)
def petit_ane(p,loc,rot,s,d=0):
    """la piñata en miniature, pendue par le dos"""
    C=lambda i:mat(FETE[(i+d)%6],.85); e=empty('an',p,loc,rot,s)
    for i in range(4): lathe([(.0005,-.06),(.13,-.06),(.155,.03),(.0005,.06)],C(i),e,loc=(-.15+.1*i,0,0),rot=(0,90,0),seg=12)
    for x in(-.12,.12):
        for y in(-.08,.08): cyl((x,y,-.2),.05,.055,.18,C(4 if x>0 else 1),e,seg=8)
    boule(e,(.27,0,.15),(.11,.09,.13),C(2),seg=10); boule(e,(.35,0,.23),(.13,.085,.08),C(5),seg=10)
    for q in(-1,1): pic(e,(.27,q*.05,.29),(q*-18,-14,0),.035,.17,C(4),8); boule(e,(.37,q*.08,.27),.025,void(),seg=6)
    etend(e,[(0,0,.1),(0,0,.42)],.014,mat('#d8c090',.9))
def musicien(A):
    # danse
    e=A('bis','body',(-.27,.5,.62))
    for q in(-1,1):
        g=empty('mr',e,(0,.03*q,0),(-8,q*30-14,0)); m=mat('#e8347a' if q<0 else '#1fae9a',.6); etend(g,[(0,0,-.34),(0,0,.12)],[.045,.035],wood()); boule(g,(0,0,.3),(.16,.15,.2),m); torus((0,0,.22),.145,.022,or_(),g); torus((0,0,.38),.14,.022,or_(),g)
    e=A('danse_errante','head',(0,0,.12))
    anneau(4,.74,0,lambda i,p,a:petite_note(e,(p[0],p[1],.08*(i%2)),.17,lu(FETE[i],.3),0))
    e=A('chenille','body',(0,0,.13))
    def f(i,p,a):
        if i==0:
            boule(e,(p[0],p[1],.05),.145,lu('#a8e03a',.12))
            for q in(-1,1):
                g=empty('y',e,(p[0],p[1],.05),(0,0,a)); boule(g,(q*.055,-.12,.05),.036,void(),seg=8); etend(g,[(q*.05,0,.12),(q*.09,-.02,.24)],.014,void()); boule(g,(q*.09,-.02,.26),.032,lu(JAUNE,.5),seg=8)
        else: boule(e,(p[0],p[1],.03*(i%2)),.125-.003*i,mat('#7cc23a' if i%2 else '#4f9a2c',.7),seg=10)
    anneau(13,.5,0,f)
    # piñata
    e=A('pinata','body',(.46,.24,.42)); petit_ane(e,(0,0,0),(0,0,-50),.85)
    e=A('deux_pinatas','body',(-.5,.2,.42)); petit_ane(e,(0,0,0),(0,0,-130),.85,3)
    e=A('bonbons','shield',(0,0,.1))
    def f(i,p,a):
        m=lu(FETE[i%6],.12); g=empty('b',e,p,(0,0,a)); etend(g,[(0,0,.02),(0,0,-.09)],.01,blanc()); boule(g,(0,0,-.13),(.075,.065,.065),m,seg=10)
        for q in(-1,1): lathe([(.0005,-.02),(.06,.07),(.0005,.075)],m,g,loc=(q*.06,0,-.13),rot=(0,q*90,0),seg=8)
    anneau(8,.55,0,f)
    e=A('pinata_piment','body',(0,0,.44)); torus((0,0,.02),.36,.022,mat('#5a7a2a',.9),e)
    def f(i,p,a): g=empty('pm',e,p,(0,0,a+90)); etend(g,[(0,0,.02),(.09,0,-.05),(.14,0,-.18),(.12,0,-.28)],[.05,.062,.045,.006],lu('#e0201a',.2)); boule(g,(-.01,0,.03),.036,mat('#4a8a2a',.7),seg=8)
    anneau(12,.37,0,f)
    # grito
    e=A('courage','body',(.27,.5,.62),(-16,42,0)); etend(e,[(0,0,-.42),(0,0,.2)],.036,or_()); lathe([(.0005,.14),(.05,.16),(.085,.3),(.2,.46),(.185,.47),(.06,.33),(.0005,.3)],or_(),e,seg=14); cyl((0,0,-.45),.055,.03,.05,or_(),e,seg=8)
    torus((.05,0,-.1),.1,.022,or_(),e,rot=(90,0,0),scale=(1,1.9,1)); poly([(-.02,.12),(-.3,.1),(-.24,-.02),(-.3,-.16),(-.02,-.12)],.03,mat('#c22e24',.9),e)
    e=A('echo_montagne','shield',(0,0,.06)); lathe([(.29,0),(.25,.12),(.17,.27),(.1,.36)],mat('#6d7684',.9),e,seg=9,smooth=False); lathe([(.185,.24),(.15,.31),(.09,.43),(.0005,.5)],mat('#f4f8ff',.7),e,seg=9,smooth=False)
    for x,y,h,r in((.27,.1,.3,.15),(-.26,.13,.26,.14)): lathe([(1,0),(.55,.5),(.0005,1)],mat('#7d8694',.9),e,loc=(x,y,0),scale=(r,r,h),seg=7,smooth=False); lathe([(.5,.58),(.0005,1.06)],mat('#f4f8ff',.7),e,loc=(x,y,0),scale=(r,r,h),seg=7,smooth=False)
    e=A('a_tue_tete','head',(0,-.02,-.06))
    for q in(-1,1):
        for r,w in((.42,.036),(.54,.045)): etend(e,[(q*r*math.cos(t),0,r*math.sin(t)) for t in(-.6,-.3,0,.3,.6)],[.008,w,w,w,.008],lu('#ff5a2a' if r<.5 else JAUNE,.45))
    # fiesta
    e=A('buffet','shield',(0,-.02,.09))
    lathe([(.0005,-.13),(.09,-.1),(.115,.02),(.08,.14),(.0005,.16)],mat('#e0982a',.8),e,loc=(.38,-.08,.1),seg=9)
    for a in(-50,-20,15,48): pic(e,(.38,-.08,.22),(a*.4,a,0),.04,.22,mat('#4a9a3a',.8),6)
    for x,y,r,c in((-.34,-.18,.1,'#f4722a'),(-.42,.0,.085,'#d8283a'),(-.27,-.33,.075,'#d8283a'),(.24,-.32,.08,'#8a3aa8'),(.32,-.27,.07,'#8a3aa8')): boule(e,(x,y,.05),r,mat(c,.45),seg=10)
    etend(e,[(-.14,-.36,.02),(0,-.41,.07),(.15,-.36,.02)],[.02,.055,.018],mat('#ffd23a',.6))
    e=A('fanfare','body',(-.08,.62,.46)); lathe([(.0005,-.13),(1,-.13),(1,.13),(.0005,.13)],mat('#c22e24',.7),e,rot=(90,0,0),scale=(.38,.38,1),seg=18)
    for q in(-1,1): torus((0,q*.13,0),.38,.032,or_(),e,rot=(90,0,0)); lathe([(.0005,0),(.35,0),(.0005,.02)],blanc(),e,loc=(0,q*.135,0),rot=(q*-90,0,0),seg=16)
    for q in(-1,1): etend(e,[(q*.1,.02,.28),(q*.24,.02,.58)],.02,wood()); boule(e,(q*.25,.02,.61),.05,blanc(),seg=8)
    e=A('piste_folle','body',(0,0,.035)); anneau(12,.68,0,lambda i,p,a:box(p,(.2,.3,.045),lu(FETE[i%6],.3),e,rot=(0,0,a),bevel=.015))
    # guitares : la même silhouette, une matière par élément ; face vers -Y, manche vers -X
    S=.92; G=chars.contour_guitare(S)
    def corps(e,cote,face,manche,k=1.,corde=None):
        poly([(x*k,z*k) for x,z in G],.13*S,cote,e,bevel=.02); poly([(x*.95*k,z*.94*k) for x,z in G],.03,face,e,loc=(0,-.06,0),bevel=.008)
        cyl((-.046,-.068,0),.07,.07,.02,void(),e,rot=(90,0,0),bevel=0); box((-.48,-.069,0),(.5,.05,.075),manche,e,bevel=.012); box((.25,-.08,0),(.03,.03,.14),manche,e,bevel=.006)
        for i in(-1,0,1): etend(e,[(.25,-.1,i*.022),(-.7,-.1,i*.02)],.006,corde or blanc())
    def tete(e,m): poly([(-.7,-.042),(-.88,-.07),(-.93,0),(-.88,.07),(-.7,.042)],.055,m,e,loc=(0,-.065,0),bevel=.012)
    e=A('arme_feu','weapon'); corps(e,mat('#4a1a14',.8),lu(FEU,.3),mat('#2a1716',.9),corde=lu(JAUNE,.8)); flamme(e,(-.72,-.065,0),.36,.085,(0,-90,0))
    for x,z,a in((.36,.02,90),(.27,.19,48),(.27,-.19,132),(.05,.21,8),(-.2,.17,-24)): flamme(e,(x*S,-.01,z),.34,.09,(0,a,0),s=1 if z>0 else -1)
    e=A('arme_froid','weapon'); corps(e,mat('#3f9ad0',.35),lu(GIVRE,.2),lu(GLACE,.2),.96)
    for x,z,a,l in((.33,.02,90,.3),(.27,.18,45,.34),(.27,-.18,135,.3),(.05,.19,5,.28),(-.2,.17,-30,.3),(-.2,-.17,-150,.26),(-.7,0,-90,.3),(-.7,.02,-50,.2),(-.7,-.02,-130,.2)): cristal(e,(x*S,-.03,z*S),(0,a,0),.08,l,lu(GLACE if l<.29 else GIVRE,.28))
    e=A('arme_foudre','weapon')
    poly([(-.1,.07),(-.16,.3),(.06,.16),(.36,.36),(.2,.08),(.42,.02),(.22,-.1),(.34,-.34),(.04,-.17),(-.2,-.24),(-.1,-.07)],.11,mat('#4a3f8a',.45,.2),e,bevel=.02); poly([(-.06,.05),(-.1,.21),(.06,.1),(.25,.24),(.13,.04),(.28,.0),(.13,-.06),(.22,-.22),(.03,-.1),(-.12,-.15),(-.06,-.05)],.04,lu(ECLAIR,.5),e,loc=(0,-.06,0),bevel=.01)
    box((-.45,-.069,0),(.62,.05,.075),mat('#2a2648',.6),e,bevel=.012); eclair(e,(-.72,-.065,0),(0,-90,0),.34,.2,None,2)
    for i in(-1,0,1): etend(e,[(.2,-.1,i*.022),(-.7,-.1,i*.02)],.006,lu(ECLAIR,.9))
    e=A('arme_eau','weapon'); corps(e,lu(EAU,.15),lu('#4aa8f0',.15),mat('#1450b0',.4),corde=mat(ECUME,.3))
    etend(e,[(-.68,-.065,0),(-.84,-.065,.02),(-.94,-.065,.12),(-.86,-.065,.2),(-.78,-.065,.13)],[.05,.065,.06,.045,.012],lu(EAU,.2))
    for x,z,a in((.32,.05,75),(.2,.21,25),(.24,-.2,140),(-.18,.18,-20)): g=empty('v',e,(x*S,-.02,z),(0,a,0)); etend(g,[(0,0,-.03),(.02,0,.12),(.12,0,.2),(.17,0,.12)],[.08,.07,.045,.01],lu(EAU,.2)); boule(g,(.16,0,.11),.045,mat(ECUME,.3),seg=8)
    e=A('arme_poison','weapon'); corps(e,mat(VENIN2,.6),mat('#8a5a9a',.6),mat('#3a2a3a',.8),corde=lu(VENIN,.7)); tete(e,mat(VENIN2,.6))
    for x,z,r in((.2,.1,.06),(.22,-.1,.045),(.08,.14,.035),(-.18,-.08,.04)): boule(e,(x,-.075,z),(r,.03,r),lu(VENIN,.45),seg=8)
    for x,z,a in((.33,.05,80),(.24,.2,40),(.02,.2,0),(-.2,.17,-25),(.24,-.2,140)): pic(e,(x*S,-.01,z),(0,a,0),.06,.22,lu(VENIN,.4),8)
    for x in(.0,.12): goutte(e,(x,-.03,-.27),.05,lu(VENIN,.45))
    communs(A,.86,.66)
# ---------------------------------------------------------------- NÉCROMANCIEN
def page(e,m):
    """la moitié du livre qu'il tient, repeinte ; e est au dos du livre, comme l'arme d'origine"""
    import necro; h=empty('livre',e); necro.livre_vivant(h,1.05,encre=m)[1].name='de_trop'
    for o in [o for o in h.children if o.name.startswith('de_trop')]:
        for c in o.children_recursive+[o]: D.objects.remove(c)
def necromancien(A):
    """les armes seulement : les pièces d'améliorations seront dessinées avec Benjamin"""
    # l'arme est la moitié gauche du livre : mêmes pages, une reliure et des crocs par élément
    B=1.05; bord=[(-.43*B,y*B) for y in(-.24,-.08,.08,.24)]+[(-.31*B,-.31*B),(-.13*B,-.31*B)]
    e=A('arme_feu','weapon'); page(e,'#5a1a12'); [flamme(e,(x,y,.06),.36 if i%2 else .28,.095,(0,-26,0),s=1 if i%2 else -1) for i,(x,y) in enumerate(bord)]
    e=A('arme_froid','weapon'); page(e,'#2a4a6a'); [cristal(e,(x,y,.04),(0,-34 if i%2 else -14,0),.085,.36 if i%2 else .27,lu(GIVRE if i%2 else GLACE,.28)) for i,(x,y) in enumerate(bord)]
    e=A('arme_foudre','weapon'); page(e,'#4a4a78'); [eclair(e,(x,y,.04),(0,a,0),.42,.22,None,2) for (x,y),a in zip(bord,(-50,-15,-50,-15,-24,8))]
    e=A('arme_eau','weapon'); page(e,'#184a86')
    for i,(x,y) in enumerate(bord): g=empty('v',e,(x,y,.02),(0,-20,0)); etend(g,[(0,0,0),(-.02,0,.18),(-.13,0,.25),(-.2,0,.15)],[.085,.07,.045,.01],lu(EAU,.2)); boule(g,(-.19,0,.14),.045,mat(ECUME,.3),seg=8)
    e=A('arme_poison','weapon'); page(e,VENIN2); [pic(e,(x,y,.03),(0,-30,0),.065,.26,lu(VENIN,.4),8) for x,y in bord]; [boule(e,(x,y,.16),r,lu(VENIN,.5),seg=8) for x,y,r in((-.12,-.2,.05),(-.3,-.12,.04),(-.1,.22,.045))]
HEROS={'guerrier':guerrier,'mage':mage,'clerc':clerc,'archer':archer,'necromancien':necromancien,'musicien':musicien}
def modele(nom):
    if nom=='necromancien': import necro; return necro.necromancien()
    return getattr(chars,nom)()
def habille(nom,t=1.):
    """le héros et toutes ses parures d'un coup : renvoie (héros, {pièce: (objet, articulation)})"""
    lib.R.seed(7); r=modele(nom); A=Atelier(r,t); HEROS[nom](A); return r,A.pieces
# ---------------------------------------------------------------- export
# des petites formes nettes que la réduction de triangles effacerait
BUDGET={'salve_givre':700,'grappe':700,'averse_errante':600}
def exporter(nom,sortie=None,t=1.,budget=420,arme=900):
    import export_ue as X; from mathutils.bvhtree import BVHTree
    reset(); r,P=habille(nom,t); bpy.context.view_layer.update(); dg=bpy.context.evaluated_depsgraph_get(); sc=X.H[nom]/X.HEAD[nom]; mir=lambda p:Vector((-p.x,p.y,p.z))
    if sortie: X.OUT=sortie
    noeuds=[];man=[]
    for piece,(e,art) in P.items():
        objs=[o for o in e.children_recursive if o.type=='MESH']; piv=e.matrix_world.translation.copy(); pa=r[art].matrix_world.translation
        me,mats=X.gather(objs,dg,piv,sc); bvh=BVHTree.FromPolygons([v.co+mir(piv*sc) for v in me.vertices],[p.vertices[:] for p in me.polygons]); n=X.tris(me)
        d=X.bake(me,mats,min(1,(arme if piece.startswith('arme_') else BUDGET.get(piece,budget))/n),mir(piv*sc),bvh,False,len(piece)); w=mir(piv*sc); rel=mir((piv-pa)*sc)
        noeuds.append((piece,None,w,d)); man.append({'nom':piece,'parent':X.NOM[art],'pivot_parent_m':[round(c,4) for c in rel],'pivot_monde_m':[round(c,4) for c in w],'triangles':len(d[4])//3,'visible_au_depart':False})
    import os; os.makedirs(X.OUT+'parures',exist_ok=True); X.glb(f'{X.OUT}parures/parures_{nom}.glb',noeuds)
    return {'fichier':f'parures/parures_{nom}.glb','triangles_affiches':max(m['triangles'] for m in man),'hauteur_totale_m':0,'objets':man}
if __name__=='__main__':
    import sys,json,os; f=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','manifest.json'); M=json.load(open(f,encoding='utf-8'))
    for n in (sys.argv[1] if len(sys.argv)>1 else ','.join(HEROS)).split(','):
        e=exporter(n,arme=1500 if n=='necromancien' else 900); M['fichiers']=[x for x in M['fichiers'] if x['fichier']!=e['fichier']]+[e]; print('OK',n,[(o['nom'],o['triangles']) for o in e['objets']])
    json.dump(M,open(f,'w',encoding='utf-8'),ensure_ascii=False,indent=1)
