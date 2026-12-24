"""Champions : des ennemis connus, dans une autre couleur, avec l'équipement volé aux héros tombés avant vous (épée, heaume, cape).
Mêmes morceaux et mêmes noms que l'original, donc mêmes animations. Export : python3 export_ue.py gobelin_champion,...
Signature commune, lisible de haut : cape et cimier magenta (loin des couleurs des héros, du sol et des alertes, et rien d'autre ne la porte), or, une vraie épée."""
import lib, chars
from lib import *
from chars import iron,diron,gold,leath,wood,bone,void
TISSU='#d6338a'; ORC='#f0bd4a'
# peau d'origine -> peau du champion ; la version gardée est la première, les autres sont les essais comparés
PEAUX={
 'gobelin':[{'#6f8a3a':'#b5482c','#4d6630':'#7c2c20','#33451f':'#3a1210'},{'#6f8a3a':'#6a4a9c','#4d6630':'#45306c','#33451f':'#21163a'},{'#6f8a3a':'#cfc8b8','#4d6630':'#8d8478','#33451f':'#3a332c'}],
 'squelette':[{'#d9cba6':'#3a3540','#b3a27a':'#e0a63a','#2fc8ff':'#ff4a20','#4a3b52':TISSU},{'#d9cba6':'#a8412f','#b3a27a':'#f0d9a0','#2fc8ff':'#ffd040','#4a3b52':'#2a2030'},{'#d9cba6':'#e0a63a','#b3a27a':'#7a5520','#2fc8ff':'#ff4a20','#4a3b52':TISSU}],
 'armure':[{'#6f8599':'#33303c','#22b4ff':'#ff4a18','#4fd8ff':'#ff6a30','#c9963a':ORC},{'#6f8599':'#d39a34','#22b4ff':'#ff4a18','#4fd8ff':'#ff6a30','#c9963a':'#7c2420'},{'#6f8599':'#8e2a26','#22b4ff':'#ffd040','#4fd8ff':'#ffc040','#c9963a':ORC}],
 'ogre':[{'#a08074':'#9c3a2c','#75564e':'#6a221c','#c9a48c':'#c9694a','#3f2a26':'#2e0f0c'},{'#a08074':'#5d6a78','#75564e':'#3c4652','#c9a48c':'#8794a0','#3f2a26':'#1c222a'},{'#a08074':'#5c7a4a','#75564e':'#3c5432','#c9a48c':'#93ab74','#3f2a26':'#1f2c18'}],
}
def corps(nom,peau,**k):
    """le personnage d'origine, repeint"""
    m0=lib.mat; chars.mat=lambda c,*a,**q: m0(peau.get(c,c),*a,**q)
    try: return getattr(chars,nom)(**k)
    finally: chars.mat=m0
def vide(e,sauf=()):
    for o in list(e.children):
        if o not in sauf: vide(o); D.objects.remove(o)
def epee(w,L=1.,l=1.,fil=None):
    """l'épée du guerrier, plus large, à la lame ébréchée ; w = objet « arme » """
    X=lambda x:x*l; Z=lambda z:z*L
    poly([(X(-.1),Z(.14)),(X(-.115),Z(.5)),(X(-.07),Z(.56)),(X(-.115),Z(.62)),(X(-.11),Z(1.02)),(0,Z(1.27)),(X(.11),Z(1.02)),(X(.11),Z(.84)),(X(.07),Z(.79)),(X(.11),Z(.73)),(X(.1),Z(.14))],.055*l,fil or mat('#e4eaf0',.4,.15),w,bevel=.02)
    poly([(X(-.025),Z(.16)),(X(-.02),Z(.98)),(0,Z(1.1)),(X(.02),Z(.98)),(X(.025),Z(.16))],.075*l,mat(ORC,.4,.7),w,bevel=.008)
    box((0,0,.12),(.42*l,.1*l,.085),mat(ORC,.4,.7),w,bevel=.025); cyl((0,0,-.15),.034*l,.034*l,.26,leath(),w)
    sph((0,0,-.18),(.065*l,.065*l,.065*l),mat(TISSU,.4),w)
def cape(b,r,z,h,ark=(12,168)):
    shell([(r*1.45,z-h),(r*1.25,z-h*.5),(r*.95,z)],mat(TISSU,.9),b,th=.035,arc=ark,seg=22,jag=h*.3,wob=.05)
    tube([(-r*.95,-.02,z),(0,-r*.8,z-.02),(r*.95,-.02,z)],.03,mat(ORC,.4,.7),b)
def cimier(h,z,s=1.,y=0.):
    """grand plumet en crête, d'avant en arrière : c'est lui qu'on voit d'en haut"""
    for i in range(6):
        a=math.radians(-48+i*29); sph((0,y+.25*s*math.sin(a),z+.17*s*math.cos(a)),(.055*s,.1*s,.15*s),mat(TISSU,.9),h,rot=(-math.degrees(a),0,0),wob=.03,seg=16)
def heaume(p,s=1.):
    lathe([(.35,-.08),(.375,.02),(.37,.16),(.24,.29),(.0005,.33)],iron(),p,scale=s,wob=.015)
    torus((0,0,-.07*s),.355*s,.03*s,mat(ORC,.4,.7),p); torus((0,0,.13*s),.372*s,.02*s,mat(ORC,.4,.7),p)
def epaule(b,x,z,s):
    for q in(-1,1):
        lathe([(1.,-.4),(1.05,-.1),(.8,.5),(.4,.8),(.0005,.88)],iron(),b,scale=(.17*s,.18*s,.16*s),loc=(q*x,0,z),rot=(0,q*24,0),bevel=.01)
        lathe([(.5,0),(.4,.5),(.0005,1)],mat(ORC,.4,.7),b,loc=(q*(x+.05*s),0,z+.09*s),rot=(0,q*30,0),scale=(.09*s,.09*s,.17*s),seg=12)
def gobelin_champion(loc=(0,0,0),yaw=0,scale=1.,v=0):
    r=corps('gobelin',PEAUX['gobelin'][v],loc=loc,yaw=yaw,scale=scale); b=r.body
    # sa casserole, dorée et couronnée de pointes, avec un plumet
    vide(r.pot); q=mat(ORC,.4,.7); lathe([(.325,0),(.335,.02),(.32,.18),(.28,.23),(.0005,.24)],q,r.pot,wob=.02,bevel=.01); torus((0,0,.01),.33,.026,q,r.pot); tube([(.3,0,.06),(.55,0,.1),(.72,0,.07)],[.034,.03,.04],q,r.pot)
    for i in range(8): t=i*math.pi/4+.39; lathe([(1,0),(.9,.15),(.0005,1)],q,r.pot,loc=(.31*math.cos(t),.31*math.sin(t),.16),rot=(-12*math.sin(t),12*math.cos(t),0),scale=(.06,.06,.17),seg=10)
    cimier(r.pot,.18,1.)
    vide(r.weapon); r.weapon.rotation_euler=[math.radians(a) for a in(24,20,0)]; epee(r.weapon,1.0,1.25)
    cape(b,.27,.52,.44); epaule(b,.27,.46,.72)
    return r
def squelette_champion(loc=(0,0,0),yaw=0,scale=1.,v=0):
    r=corps('squelette',PEAUX['squelette'][v],loc=loc,yaw=yaw,scale=scale); b=r.body; h=r.head
    c=empty('cour',h,(0,.02,.27)); torus((0,0,0),.29,.035,mat(ORC,.4,.7),c)
    for i in range(7): t=i*2*math.pi/7-math.pi/2; lathe([(1,0),(.9,.15),(.0005,1)],mat(ORC,.4,.7),c,loc=(.29*math.cos(t),.29*math.sin(t),0),scale=(.055,.055,.2 if i%2 else .27),seg=10)
    vide(r.weapon); epee(r.weapon,.85,1.)
    cape(b,.24,.68,.5); epaule(b,.24,.62,.8)
    return r
def armure_champion(loc=(0,0,0),yaw=0,scale=1.3,v=0):
    r=corps('armure',PEAUX['armure'][v],loc=loc,yaw=yaw,scale=scale); b=r.body
    vide(r.weapon); epee(r.weapon,1.2,1.45)
    cape(b,.4,.76,.6); cimier(r.head,.2,1.)
    return r
def ogre_champion(loc=(0,0,0),yaw=0,scale=1.7,v=0):
    r=corps('ogre',PEAUX['ogre'][v],loc=loc,yaw=yaw,scale=scale); b=r.body; h=r.head
    # le heaume d'un héros, minuscule sur sa tête
    p=empty('petit',h,(.02,.03,.15),(-8,10,0)); heaume(p,.52); cimier(p,.13,.75)
    vide(r.weapon); epee(r.weapon,1.05,1.9)
    cape(b,.44,.98,.7,(20,160)); epaule(b,.44,.88,1.15)
    return r
CHAMPIONS=[gobelin_champion,squelette_champion,armure_champion,ogre_champion]
