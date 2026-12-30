"""Icônes du clerc soûl (Drunken Master) : T_Sort_vin_messe et ses cartes (T_Amel_<id>).
Usage : python vin.py [--brouillon] [id ...]   (sans id : tout)"""
from renforts import *
ICO.clear()
VERRE=lambda:clay('#2f6b4a','#4a9468','#1f4d34',rough=.25)
VIN=lambda:clay('#a01838','#d03a5c','#7a1028',rough=.25,emit=.08)
VINC=lambda:clay('#e0506e','#ff8aa0',rough=.25,emit=.12)
def bouteille(g,croix=True):
    """bouteille ronde de vin de messe, étiquette crème à croix dorée"""
    par(lathe([(.0005,-.8),(.34,-.79),(.4,-.68),(.4,-.02),(.33,.2),(.15,.38),(.13,.68),(.0005,.68)],VERRE(),None,seg=32,wob=.02),g)
    par(torus((0,0,.62),.135,.05,VERRE()),g); par(lathe([(.0005,.64),(.11,.64),(.13,.86),(.0005,.88)],wood(),None,seg=18,wob=.03),g)
    par(box((0,-.36,-.36),(.56,.14,.5),cream(),bevel=.05,wob=.02,sub=1),g)
    if croix:
        par(box((0,-.46,-.36),(.09,.07,.38),OR(),bevel=.02),g); par(box((0,-.46,-.29),(.27,.07,.09),OR(),bevel=.02),g)
    par(bow([(-.24,-.27,.0),(-.27,-.26,-.08)],[.03,.03],foam()),g)
def calice(g,plein=True):
    """coupe dorée, vin à ras bord"""
    M=OR(); par(lathe([(.0005,-.78),(.36,-.78),(.34,-.68),(.1,-.56),(.09,-.2),(.3,-.06),(.46,.2),(.48,.5),(.4,.5),(.0005,.42)],M,None,seg=32,wob=.02),g)
    par(torus((0,0,-.36),.13,.055,JAUNE()),g); par(torus((0,0,.5),.45,.05,JAUNE()),g)
    par(sph((0,-.42,.16),(.09,.06,.09),VINC()),g)
    if plein: par(sph((0,0,.5),(.41,.4,.13),VIN(),wob=.05),g)
def gouttes(P,y=-.3):
    for x,z,s in P: drop(x,z,s,VIN(),y=y)
@sort_('vin_messe','#ff6a90')
def _():
    rayons(.1,.05,.62,1.02,clay('#ffe9a0','#ffd060',emit=.3),12,y=.6)
    bouteille(grp(-16,(-.3,.05,.12),s=.98)); calice(grp(12,(.42,-.35,-.24),s=.84)); gouttes(((.82,.44,.13),(.3,.5,.1)))
@amel('pas_titubant','#b080ff')
def _():
    # il penche d'un côté, la flèche passe de l'autre
    bow([(-.72,.35,-.86),(.1,.35,-.7),(-.3,.35,-.3),(.42,.35,-.05)],[.03,.09,.09,.05],clay('#b48cff','#d8c0ff',emit=.2),wob=.03)
    calice(grp(-32,(-.28,-.1,.12),s=.96)); gouttes(((-.9,.52,.13),(-.72,.86,.1)))
    g=grp(-58,(.52,-.3,.42),s=.95); par(bow([(0,0,-.6),(0,0,.42)],[.05,.05],wood()),g); par(lathe([(1,0),(.6,.4),(.0005,1)],steel(),None,seg=14,loc=(0,0,.4),scale=(.13,.13,.3)),g)
    for q in(-1,1): par(puff([(0,-.38),(q*.16,-.5),(q*.16,-.76),(0,-.66)],.07,red(),bevel=.02),g)
@amel('encore_un_verre','#ffb050')
def _():
    calice(grp(14,(-.42,.2,.1),s=.78)); calice(grp(-12,(.3,-.15,-.08),s=.9)); gouttes(((-.1,.72,.14),(.16,.9,.1),(-.3,.94,.09)))
    plus(.72,-.66,.4,JAUNE(),-.7)
@amel('cracheur_feu','#ff5a20')
def _():
    for a,l,w,m,y in((62,1.25,.3,fireD(),.3),(28,1.2,.26,fireD(),.3),(45,1.35,.28,fire(),.1),(45,1.0,.16,fireY(),-.1)):
        t=math.radians(a); d=(math.sin(t),math.cos(t)); o=(-.18,-.12); bow([(o[0]+d[0]*l*u,y,o[1]+d[1]*l*u) for u in(0,.35,.72,1)],[w*.4,w,w*.7,.004],m,wob=.06)
    bouteille(grp(45,(-.4,-.3,-.36),s=.8)); etincelles(((.1,.86,.13),(.9,.12,.15)),fireY(),y=-.3)
if __name__=='__main__': rendre()
