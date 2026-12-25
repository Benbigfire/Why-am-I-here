"""Icônes de la Danse macabre du musicien : le sort (T_Sort_danse_macabre) et ses trois cartes (T_Amel_<id>).
Usage : python macabre.py [--brouillon] [id ...]   (sans id : tout)"""
from necromancien import *
from necromancien import ame, ameC, bloc, crane, main_os, os_, sang, terre
ICO.clear()
def danseur(x,z,s,sens=1,y=0.,tete=True):
    """un squelette qui danse, un bras en l'air, un genou levé"""
    g=grp(0,(x,y,z),s=s); O=os_(); k=sens
    if tete: crane(k*.03,.62,.52,y=-.05,g=g).rotation_euler=(0,math.radians(k*12),0)
    par(bow([(0,.05,.34),(-k*.04,.05,.05),(0,.05,-.22)],[.06,.06,.07],O),g)
    for q,w in((.2,.24),(.06,.22),(-.07,.17)): par(bow([(-w,-.02,q-.05),(0,-.1,q+.03),(w,-.02,q-.05)],[.035,.05,.035],O),g)
    par(sph((0,0,-.26),(.2,.12,.11),O,wob=.03),g)
    for P in([(k*.2,0,.26),(k*.5,-.05,.34),(k*.6,-.08,.72)],[(-k*.2,0,.26),(-k*.5,-.05,.1),(-k*.3,-.12,-.1)],[(k*.12,0,-.3),(k*.44,-.1,-.42),(k*.3,-.1,-.8)],[(-k*.12,0,-.3),(-k*.18,0,-.62),(-k*.3,0,-.96)]):
        par(bow(P,[.06,.055,.045],O),g); par(sph(P[-1],(.09,.08,.07),O),g); par(sph(P[1],(.075,.075,.075),O),g)
    return g
@ico('sorts','T_Sort_danse_macabre','#3dff80')
def _():
    terre(-.98,.8); danseur(-.12,.06,1.0)
    croche(ame(),.78,-.12,.44,12,y=-.2,double=True); croche(ame(),-.86,.5,.4,-12,y=-.2)
@amel('cortege','#3dff80')
def _():
    terre(-.92,1.); danseur(-.62,-.06,.74,-1,.2); danseur(.62,-.06,.74,1,.2); danseur(0,-.02,.88,1,-.35)
@amel('chant_coq','#ffc050')
def _():
    # le coq devant la lune qui s'en va : tant qu'il se tait, ils dansent
    sph((.12,.5,.1),(.9,.12,.9),clay('#ffe9a0','#fff6d0','#f0c860',emit=.3),wob=.02); R=clay('#e0342a','#ff6a4a','#a81a18'); C=clay('#c8612a','#e88a44','#8a3a1a'); N=clay('#1c4a44','#2a7a68','#0f2c2a')
    sph((.02,-.05,-.22),(.46,.32,.38),C,wob=.03); par(bow([(-.2,-.08,-.1),(-.32,-.1,.25),(-.3,-.12,.5)],[.3,.22,.18],C),grp()); sph((-.32,-.14,.56),(.21,.19,.2),C)
    for i,a in enumerate((8,34,60,86)): t=math.radians(a); bow([(.34,.02,-.16),(.34+.42*math.cos(t),.05,-.1+.5*math.sin(t)),(.34+.62*math.cos(t+.35),.06,-.1+.66*math.sin(t+.35))],[.1,.13,.04],N if i%2 else clay('#2f8f5a','#4fc07a'))
    for x,z,r in((-.44,.76,.09),(-.31,.82,.11),(-.18,.76,.09)): sph((x,-.14,z),(r,.07,r),R)
    lathe([(1,0),(.6,.55),(.0005,1)],clay('#ffb52e','#ffd257'),None,seg=14,loc=(-.48,-.18,.58),rot=(0,-70,0),scale=(.09,.08,.26)); sph((-.44,-.24,.4),(.06,.06,.12),R)
    sph((-.38,-.32,.6),(.06,.04,.065),cream()); sph((-.395,-.355,.6),(.03,.02,.035),dark()); par(bow([(.0,-.36,-.12),(.2,-.38,-.2),(.36,-.32,-.12)],[.12,.12,.04],clay('#e88a44','#ffb070')),grp())
    for x in(-.1,.14): bow([(x,-.05,-.55),(x,-.08,-.82),(x-.13,-.14,-.88)],[.05,.045,.03],clay('#ffb52e','#ffd257'))
@amel('bal_vampires','#ff4a50')
def _():
    P_=clay('#d8ccd4','#efe6ec','#a898a8'); N=clay('#1a1018','#38202e','#0c060a',prints=.4)
    # le col rouge et noir, puis la figure
    for s in(-1,1): puff([(0,-.9),(s*.98,-.62),(s*.92,.52),(s*.34,-.1)],.16,N,loc=(0,.3,0),bevel=.05); puff([(0,-.86),(s*.8,-.6),(s*.76,.3),(s*.28,-.16)],.12,sang(),loc=(0,.14,0),bevel=.04)
    sph((0,0,.12),(.52,.42,.6),P_,wob=.03)
    for s in(-1,1): lathe([(1,0),(.7,.5),(.0005,1)],P_,None,seg=14,loc=(s*.46,.05,.16),rot=(0,s*58,0),scale=(.13,.09,.34)); sph((s*.2,-.38,.18),(.12,.07,.09),dark()); sph((s*.2,-.44,.18),(.065,.04,.065),clay('#ff3a3a','#ff8a6a',emit=.6)); bow([(s*.07,-.43,.28),(s*.36,-.36,.42)],[.045,.03],N)
    puff([(-.54,.2),(-.5,.62),(0,.82),(.5,.62),(.54,.2),(.3,.5),(0,.28),(-.3,.5)],.5,N,loc=(0,-.1,0),bevel=.08)
    sph((0,-.4,-.2),(.24,.08,.08),clay('#5a0a14','#8a1a22'))
    dents([(-.13,-.2,180),(.13,-.2,180)],.2,cream(),None,-.47); sph((.13,-.5,-.45),(.045,.04,.07),sang())
    croche(sang(),.82,.78,.3,12,y=-.3); croche(sang(),-.82,.78,.3,-12,y=-.3)
if __name__=='__main__': rendre()
