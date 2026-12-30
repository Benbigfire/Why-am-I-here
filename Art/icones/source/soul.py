"""Icône de l'effet Soûl (T_Effet_Drunk) : une chope qui déborde, penchée.
Usage : python soul.py [--brouillon]"""
from necromancien import *
from necromancien import rendre
ICO.clear()
@ico('effets','T_Effet_Drunk','#f2c14a',size=256)
def _():
    B=clay('#f0a51e','#ffc640','#d07f10',rough=.35,emit=.12); M=clay('#fff6e2','#ffe9c2',emit=.12); C=clay('#8a4a1e','#a8622c',rough=.5)
    g=grp(-16,(-.1,0,-.12))
    par(lathe([(.0005,-.78),(.56,-.78),(.62,-.7),(.6,.34),(.0005,.36)],B,None,seg=40),g)
    for z in(-.7,.2): par(torus((0,0,z),.6,.085,C),g)
    par(bow([(.56,0,.06),(1.0,0,.04),(1.02,0,-.46),(.56,0,-.52)],[.13,.14,.14,.13],C),g)
    for x,z,r in((-.42,.42,.27),(-.08,.52,.34),(.3,.44,.29),(.06,.36,.36),(-.56,.2,.17),(-.5,-.04,.12)): par(sph((x,-.12,z),(r,r*.95,r),M,wob=.05),g)
    for x,z,r in((.36,.82,.13),(.66,.62,.09),(.6,.98,.075)): sph((x,-.1,z),(r,r,r),M)
if __name__=='__main__': rendre()
