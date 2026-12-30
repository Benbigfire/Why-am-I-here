"""Icônes des coups de la bagarre du saloon (T_Sort_coup_*) : ce que le héros tient.
Usage : python bagarre.py [coup_bouteille ...] [--brouillon]"""
from necromancien import *
from necromancien import rendre
ICO.clear()
@ico('sorts','T_Sort_coup_bouteille','#4f8f62')
def _():
    V=clay('#3f9a5c','#69c486','#256b3c',rough=.3,emit=.08); E=clay('#f4e6c2','#fff6e2'); B=clay('#c98f50','#e2b273')
    g=grp(38,(.05,0,.02)); g.scale=(.94,)*3
    par(lathe([(.0005,-.95),(.42,-.95),(.48,-.86),(.48,.02),(.42,.2),(.19,.42),(.17,.86),(.0005,.86)],V,None,seg=40),g)
    par(lathe([(.0005,-.66),(.53,-.66),(.53,-.14),(.0005,-.14)],E,None,seg=40),g); par(torus((0,0,.78),.18,.055,V),g); par(lathe([(.0005,.84),(.14,.84),(.16,1.06),(.0005,1.08)],B,None,seg=24),g)
@ico('sorts','T_Sort_coup_verre','#f0a51e')
def _():
    B=clay('#f0a51e','#ffc640','#d07f10',rough=.35,emit=.12); M=clay('#fff6e2','#ffe9c2',emit=.12); C=clay('#8a4a1e','#a8622c',rough=.5)
    g=grp(-34,(-.14,0,-.08)); g.scale=(.86,)*3
    par(lathe([(.0005,-.7),(.5,-.7),(.55,-.62),(.54,.3),(.0005,.32)],B,None,seg=40),g)
    for z in(-.62,.18): par(torus((0,0,z),.54,.075,C),g)
    par(bow([(.5,0,.06),(.92,0,.04),(.94,0,-.42),(.5,0,-.48)],[.12,.13,.13,.12],C),g)
    for x,z,r in((-.36,.38,.24),(-.06,.46,.3),(.28,.4,.26)): par(sph((x,-.1,z),(r,r*.95,r),M,wob=.05),g)
    for x,z,r in((.42,.72,.14),(.7,.52,.1),(.7,.84,.08),(.18,.92,.09)): sph((x,-.1,z),(r,r,r),B)
@ico('sorts','T_Sort_coup_baguette','#d9a968')
def _():
    F=clay('#7a4030','#9a5642','#552a20'); W=clay('#e0b06c','#f2cd94','#b98743'); O=clay('#ffc640','#ffe08a',rough=.35); P=clay('#fff6e2','#ffffff'); U=clay('#3f86e0','#74aef2')
    g=grp(-45,(0,0,0)); g.scale=(.92,)*3
    par(lathe([(.0005,-1.3),(.15,-1.3),(.17,-1.22),(.145,-.3),(.0005,-.3)],F,None,seg=28),g); par(lathe([(.14,-.3),(.09,1.12),(.0005,1.12)],W,None,seg=28),g)
    par(torus((0,0,-.3),.145,.05,O),g); par(lathe([(.0005,1.1),(.092,1.1),(.088,1.25),(.0005,1.25)],P,None,seg=24),g); par(lathe([(.0005,1.25),(.085,1.25),(.07,1.34),(.0005,1.35)],U,None,seg=24),g)
    sph((.62,-.2,-.42),(.33,.33,.33),clay('#d8352c','#f0665a','#a01c18',rough=.25)); sph((.55,-.5,-.32),(.1,.06,.1),P)
@ico('sorts','T_Sort_coup_boule','#d8352c')
def _():
    sph((.1,0,-.02),(.82,.82,.82),clay('#d8352c','#f0665a','#a01c18',rough=.22)); sph((0,-.66,.06),(.36,.2,.36),clay('#fff6e2','#ffffff'))
    bow([(-.06,-.9,.2),(.1,-.9,.2),(-.0,-.9,-.08)],[.035,.035,.035],clay('#2a2030'))
if __name__=='__main__': rendre()
