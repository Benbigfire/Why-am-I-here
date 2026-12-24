"""Icônes de l'Écho, de la Berceuse et du Boléro du musicien : les sorts (T_Sort_<id>), leurs cartes (T_Amel_<id>) et l'effet Endormi (T_Effet_Asleep).
Usage : python trio.py [--brouillon] [id ...]   (sans id : tout)"""
from necromancien import *
from necromancien import ame, bloc, plus, rendre
from chars import guitare, sombrero
ICO.clear()
OR=lambda:clay('#ffd257','#ffb52e','#fff0b0',emit=.25)
ciel=lambda:clay('#4fb4f0','#8ad4ff','#2a86c8',emit=.14)
cielC=lambda:clay('#bfe8ff','#e6f7ff',emit=.35)
nuit=lambda:clay('#8a8af0','#b4b0ff','#6460c8',emit=.12)
lune=lambda:clay('#ffe9a0','#fff6d0','#f0c860',emit=.3)
braise=lambda:clay('#e0301c','#ff6a2a','#a8161a',emit=.1)
def s_(nom,**k): return bloc(SORTS_[nom],**k)
SORTS_={}
def sort_(nom,tint):
    def d(f): SORTS_[nom]=f; ICO['T_Sort_'+nom]=('sorts',f,tint,.013,512,1.); return f
    return d
def zed(x,z,s,m,y=0.,rot=0):
    g=grp(rot,(x,y,z),s=s); par(bow([(-.42,0,.42),(0,-.02,.44),(.42,0,.42)],[.13,.13,.13],m),g); par(bow([(.4,-.03,.4),(0,-.05,0),(-.4,-.03,-.4)],[.12,.12,.12],m),g); par(bow([(-.42,0,-.42),(0,-.02,-.44),(.42,0,-.42)],[.13,.13,.13],m),g)
def croissant(x,z,r,m,y=0.):
    pts=[(r*math.cos(math.radians(a)),r*math.sin(math.radians(a))) for a in range(60,301,16)]+[(r*(.34+.78*math.cos(math.radians(a))),r*.86*math.sin(math.radians(a))) for a in range(268,91,-16)]
    puff(pts,r*.5,m,loc=(x,y,z),bevel=r*.12,wob=.02)
def oreille(x,z,s,y=0.):
    P=clay('#d99a5a','#eab47a','#b87a42'); D_=clay('#8a4a2a','#a8623a'); g=grp(8,(x,y,z),s=s)
    par(puff([(-.3,-.72),(-.42,-.2),(-.46,.4),(-.2,.86),(.24,.92),(.54,.6),(.52,.16),(.26,-.14),(.2,-.52),(.0,-.84)],.4,P,bevel=.16,wob=.03),g)
    par(bow([(-.2,-.24,.2),(-.12,-.3,.6),(.18,-.3,.68),(.32,-.28,.4),(.16,-.28,.08),(.0,-.26,-.2),(-.02,-.24,-.5)],[.03,.08,.08,.08,.08,.08,.03],D_),g)
@sort_('echo','#5ac0ff')
def _():
    # la note de l'allié, et la même qui revient en s'estompant
    croche(OR(),-.46,-.06,.88,-6,y=-.3,double=True,t=1.25); croche(ciel(),.18,.08,.68,4,y=.05,double=True,t=1.1); croche(cielC(),.62,.22,.44,12,y=.3,double=True)
    for r,w in((.84,.045),(.98,.06)): arcband(r,-38,18,w,ciel(),y=.4)
@sort_('berceuse','#a0a0ff')
def _():
    croissant(-.12,-.14,.76,lune(),y=.1); N=dark()
    for q in(-.62,-.36): bow([(q-.09,-.3,.06),(q,-.34,-.0),(q+.09,-.3,.06)],[.025,.032,.025],N)
    bow([(-.58,-.3,-.3),(-.46,-.34,-.36),(-.34,-.3,-.3)],[.02,.03,.02],N)
    # un bonnet de nuit rayé, qui retombe
    B=clay('#4a52c8','#6a74e8','#30389a'); lathe([(1.,0),(.92,.35),(.6,.75),(.0005,1.)],B,None,seg=24,loc=(-.12,.02,.46),rot=(0,24,0),scale=(.42,.34,.5)); bow([(-.5,-.2,.52),(-.14,-.36,.46),(.26,-.2,.3)],[.1,.11,.1],cream()); sph((.2,-.1,.9),(.12,.12,.12),cream(),wob=.03)
    zed(.42,-.12,.34,nuit(),-.3,8); zed(.72,.36,.24,nuit(),-.2,14)
@sort_('bolero','#ff6a3a')
def _():
    # le tambour qui tape, et trois notes de plus en plus grosses
    croche(OR(),-.74,.32,.3,-10,y=-.1,t=1.2); croche(clay('#ff9a2a','#ffb850','#f07a10',emit=.15),-.24,.42,.44,-4,y=-.1,t=1.2)
    star(.52,.46,.56,fireY(),y=.2,n=9,k=.62,th=.14); croche(braise(),.5,.34,.66,8,y=-.2,t=1.3)
    g=grp(-6,(-.04,-.5,-.5),tilt=24); par(lathe([(.0005,-.34),(.6,-.34),(.62,0),(.6,.34),(.0005,.34)],red(),None,seg=32,scale=(.95,.95,.8)),g)
    for z in(-.26,.26): par(torus((0,0,z),.585,.06,gold()),g)
    par(lathe([(.0005,.0),(.56,.0),(.0005,.03)],cream(),None,seg=32,loc=(0,0,.28),scale=(.98,.98,1)),g)
    for a,b in(((-.92,-.9,.06),(-.2,-1.,-.2)),((.86,-.9,.04),(.14,-1.,-.2))): bow([a,b],[.045,.055],wood()); sph(b,(.09,.09,.09),wood())
# ================================================================ CARTES
@amel('oreille_fine','#5ac0ff')
def _():
    oreille(-.24,0,.98)
    for r,w in((.42,.06),(.64,.075),(.86,.09)): arcband(r,-40,40,w,ciel(),y=.1,c=(.16,.1))
    croche(OR(),.72,-.66,.32,8,y=-.4)
@amel('double_reponse','#5ac0ff')
def _():
    s_('echo',loc=(-.06,.1,.12),s=.8)
    for i,x in enumerate((.34,.76)): puff([(-.16,.24),(.16,0),(-.16,-.24),(-.04,0)],.16,OR(),loc=(x,-.5,-.7),bevel=.05,scale=1.05)
@amel('a_toi','#ffc050')
def _():
    # la guitare tendue à l'allié
    guitare(grp(-52,(.02,-.1,.26)),1.35); A=ciel()
    bow([(-.86,-.4,-.5),(-.3,-.5,-.86),(.36,-.5,-.72)],[.05,.1,.12],A); puff([(-.2,.3),(.36,0),(-.2,-.3)],.2,A,loc=(.52,-.5,-.6),rot=(0,-32,0),bevel=.05)
    spark(.8,.66,.2,OR()); spark(-.76,.56,.15,OR())
@amel('sommeil_plomb','#a0a0ff')
def _():
    # un oreiller, écrasé par un poids de fonte
    O=clay('#d8dcff','#f4f5ff','#b0b6ea'); puff([(-.94,-.86),(-.5,-.78),(.5,-.78),(.94,-.86),(.86,-.5),(.9,-.2),(.4,-.32),(-.4,-.32),(-.9,-.2),(-.86,-.5)],.7,O,bevel=.16,wob=.04)
    F=dsteel(); puff([(-.5,-.42),(.5,-.42),(.34,.42),(-.34,.42)],.55,F,loc=(0,-.1,.02),bevel=.08,wob=.02); torus((0,-.1,.56),.17,.06,F,rot=(90,0,0)); zed(0,-.0,.36,cielC(),-.5)
    zed(.74,.46,.24,nuit(),-.2,12); zed(-.72,.5,.2,nuit(),-.2,-12)
@amel('doux_reves','#80ff90')
def _():
    N=clay('#e8ecff','#ffffff','#bcc6f0',emit=.05); cloud(0,-.5,1.15,N,clay('#cfd8ff','#e6ecff'),y=.1); heart(clay('#2fbf68','#5fe08a',emit=.14),.6,(-.06,-.3,.28),-8,.5); croissant(.72,.56,.26,lune(),y=-.1); plus(-.72,.42,.28,clay('#7af0a0','#b0ffc8',emit=.4),-.4)
@amel('cauchemar','#c060ff')
def _():
    V=clay('#5a2a8a','#7a44b4','#381460',emit=.05); cloud(-.02,.06,1.16,V,clay('#48207a','#6434a0'),y=.15); E=clay('#ff4a5a','#ff9aa0',emit=.55)
    for s in(-1,1): sph((s*.3,-.4,.16),(.19,.09,.15),E); sph((s*.27,-.5,.15),(.05,.03,.11),dark()); bow([(s*.08,-.5,.24),(s*.5,-.46,.46)],[.07,.03],dark())
    puff([(-.5,-.16),(-.3,-.3),(-.1,-.2),(.1,-.3),(.3,-.2),(.5,-.14),(.34,-.52),(0,-.62),(-.34,-.52)],.2,dark(),loc=(0,-.36,0),bevel=.04); dents([(q,-.24,180) for q in(-.3,0,.3)],.15,cream(),None,-.52)
    zed(-.7,-.74,.24,nuit(),-.3,-10); zed(.72,-.72,.24,nuit(),-.3,10)
@amel('reprise','#ff6a3a')
def _():
    s_('bolero',loc=(-.1,.1,-.08),s=.84); plus(.7,-.64,.4,OR(),-.8)
@amel('coup_final','#ffc050')
def _():
    # deux cymbales qui s'écrasent
    boom(0,.02,.98,y=.5,m=(clay('#e0360c','#f7780f',emit=.1),clay('#ff930f','#ffbe1c',emit=.25),fireY())); G=clay('#e5a52c','#f8cc5a','#b87a1a',rough=.35,metal=.3)
    for s in(-1,1): g=grp(s*66,(s*.3,-.25,-.02),tilt=14); par(lathe([(.0005,.2),(.22,.17),(.28,.06),(.7,.02),(.72,-.01),(.0005,.0)],G,None,seg=40),g); par(sph((0,0,.26),(.09,.09,.12),red()),g)
@amel('bolero_ardent','#ff5a20')
def _():
    flammes(-.72,.72,-.96,1.0,5,y=.3); s_('bolero',loc=(0,-.1,.12),s=.78); flammes(-.8,.8,-1.,.42,5,y=-.75)
@ico('effets','T_Effet_Asleep','#a8a8ff',size=256)
def _(): M=clay('#a8a8ff','#ccccff','#8080e0',emit=.12); zed(-.26,-.28,.92,M,-.1,6); zed(.52,.52,.52,M,-.05,12)
if __name__=='__main__': rendre()
