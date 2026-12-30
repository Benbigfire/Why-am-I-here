"""Icônes du pistolero : ses attaques et ses sorts (T_Sort_<id>), puis ses améliorations (T_Amel_<id>).
Usage : python western.py [--brouillon] [id ...]   (sans id : tout)"""
from necromancien import *
from necromancien import plus, rendre
ICO.clear()
SORTS_={}
def sort_(nom,tint,cam=1.):
    def d(f): SORTS_[nom]=f; ICO['T_Sort_'+nom]=('sorts',f,tint,.013,512,cam); return f
    return d
def s_(nom,**k): return bloc(SORTS_[nom],**k)
LAITON=lambda:clay('#f0a828','#ffcf5a','#c8801c',rough=.36,metal=.15,emit=.05)
BLANC=lambda:clay('#fff8e8','#ffffff',emit=.3)
CORDE=lambda:clay('#d9a45a','#f0c988','#a8743a')
CANON=lambda:clay('#7f8ca6','#9fb0cc','#5f6a84',rough=.36,metal=.2)
CROSSE=lambda:clay('#8a4a2c','#b0683c','#6b3420')
ORANGE=lambda:clay('#ff8a1c','#ffb04a','#ffd890',emit=.14)
def rev(g,m=None):
    """revolver de profil, canon vers la droite"""
    M=m or CANON()
    par(bow([(-.2,0,.26),(.3,0,.27),(.92,0,.27)],[.13,.125,.125],M),g); par(torus((.93,0,.27),.1,.05,M,rot=(0,90,0)),g); par(sph((.84,0,.44),(.045,.05,.08),LAITON()),g)
    par(box((-.12,0,.16),(.66,.26,.5),M,bevel=.09,wob=.02,sub=1),g); par(lathe([(.0005,-.24),(.23,-.22),(.25,0),(.23,.22),(.0005,.24)],LAITON(),None,seg=30,loc=(.02,-.1,.17),rot=(0,90,0),wob=.01),g)
    for q in(-1,0,1): par(bow([(-.13,-.34+.05*abs(q),.17+q*.13),(.17,-.34+.05*abs(q),.17+q*.13)],[.028,.028],CROSSE()),g)
    par(bow([(-.42,0,.32),(-.58,0,.46),(-.7,0,.48)],[.09,.07,.05],M),g)
    par(bow([(-.38,0,.12),(-.5,0,-.16),(-.66,0,-.5),(-.7,0,-.66)],[.15,.16,.19,.16],CROSSE()),g); par(bow([(-.12,0,-.08),(-.02,0,-.26),(-.2,0,-.33),(-.36,0,-.2)],[.045]*4,M),g)
def trom(g):
    """tromblon de profil, gueule en trompette vers la droite"""
    M=LAITON(); par(lathe([(.0005,-.5),(.13,-.5),(.12,.1),(.15,.42),(.3,.72),(.36,.8),(.27,.8),(.12,.5),(.0005,.45)],M,None,seg=32,loc=(.2,0,.16),rot=(0,90,0),wob=.01),g)
    par(torus((1.,0,.16),.33,.055,M,rot=(0,90,0)),g); par(sph((.98,0,.16),(.06,.25,.25),dark()),g)
    par(bow([(.42,0,.02),(-.1,0,.03),(-.42,0,.0),(-.72,0,-.2),(-.98,0,-.42)],[.09,.14,.15,.17,.23],CROSSE()),g)
    par(box((-.3,-.12,.18),(.34,.12,.2),CANON(),bevel=.04),g); par(bow([(-.26,-.1,.26),(-.36,-.1,.46)],[.055,.045],CANON()),g); par(bow([(-.2,0,-.12),(-.24,0,-.3),(-.44,0,-.28)],[.04]*3,CANON()),g)
def bal(x,z,s,rot=90,m=None,y=0.,bord=True):
    """balle ronde au bout, cernée de blanc ; rot=0 vers le haut"""
    g=grp(rot,(x,y,z),s=s); pr=[(.0005,-.6),(.3,-.6),(.33,-.5),(.33,.1),(.27,.42),(.13,.62),(.0005,.68)]
    if bord: P=[(-.44,-.72),(.44,-.72),(.46,.14),(.36,.54),(.16,.82),(-.16,.82),(-.36,.54),(-.46,.14)]; par(puff(P,.08,BLANC(),loc=(0,.3,0),bevel=.03,wob=0),g)
    par(lathe(pr,m or LAITON(),None,seg=28,wob=.01),g); par(torus((0,0,-.38),.325,.045,m or LAITON()),g)
def fil(x,z,L,m,w=.07,a=180,y=.2):
    p,q=pol(L,a,(x,z)); bow([(x,y,z),(p,y,q)],[w,.006],m)
def baton(g,m=None,meche=True):
    """bâton de dynamite debout, sa mèche allumée"""
    M=m or red(); par(lathe([(.0005,-.62),(.24,-.62),(.27,-.56),(.27,.5),(.24,.56),(.0005,.56)],M,None,seg=30,wob=.015),g)
    for z in(-.36,.3): par(torus((0,0,z),.265,.05,cream()),g)
    if meche: par(bow([(0,0,.54),(.04,0,.74),(.2,-.02,.86),(.3,-.04,.8)],[.045,.04,.04,.035],CORDE()),g); par(star(.36,.8,.2,zapW(),y=-.12,n=7,k=.45,th=.1),g)
def feu_(x,z,r,y=.3): boom(x,z,r,y=y,m=(fire(),ORANGE(),fireY()))
def corde_(x,z,r,w=.075,y=0.,rz=.45,m=None):
    pts=[(x+r*math.cos(math.radians(a)),y-.35*math.sin(math.radians(a+180))*-1,z+r*rz*math.sin(math.radians(a))) for a in range(0,360,30)]; tube(pts,[w]*12,m or CORDE(),res=7,cyc=True)
def gel(): return clay('#4fc4f0','#a8ecff','#2f9ad8',rough=.3,emit=.1)
# ================================================================ ATTAQUES
@sort_('revolver','#ffb040')
def _():
    rev(grp(-24,(-.1,0,-.12),s=.98)); feu_(.78,.62,.3,y=.25)
@sort_('tromblon','#ffb040',1.16)
def _():
    trom(grp(-24,(-.16,0,-.18),s=.86))
    for a,r in((2,.62),(24,.7),(46,.62)): x,z=pol(r,a,(.42,.2)); sph((x,-.1,z),(.085,.085,.085),dsteel())
@sort_('akimbo','#ffb040')
def _():
    g=grp(-42,(.12,.16,-.02),s=.86); rev(g); g=grp(42,(-.12,-.3,-.02),s=.86); g.scale=(-.86,.86,.86); rev(g)
# ================================================================ SORTS
@sort_('dynamite','#ff7030')
def _():
    feu_(0,-.02,1.02); baton(grp(24,(-.24,-.15,-.12),s=.84)); baton(grp(24,(.2,-.3,-.18),s=.84),meche=False)
@sort_('barillet','#ffb040')
def _():
    lathe([(.0005,-.3),(.78,-.3),(.84,-.2),(.84,.2),(.78,.3),(.0005,.3)],CANON(),None,seg=40,rot=(90,0,0),wob=.02); sph((0,-.34,0),(.13,.08,.13),dsteel())
    for i in range(6): x,z=pol(.5,i*60+30); torus((x,-.31,z),.19,.04,dsteel(),rot=(90,0,0)); sph((x,-.32,z),(.175,.1,.175),LAITON()); sph((x,-.42,z),(.07,.05,.07),CROSSE())
@sort_('lasso','#ffc870',1.05)
def _():
    tube([(math.cos(math.radians(a))*.7+.1,0,math.sin(math.radians(a))*.42+.4) for a in range(0,360,30)],[.085]*12,CORDE(),res=7,cyc=True)
    bow([(-.46,-.05,.12),(-.6,-.05,-.12),(-.2,-.05,-.36),(.2,-.05,-.5),(.0,-.05,-.76),(-.5,-.05,-.92)],[.085]*6,CORDE()); sph((-.48,-.1,.14),(.17,.15,.15),CORDE(),wob=.03)
@sort_('recul','#ff8030')
def _():
    feu_(.48,.3,.66); trom(grp(-24,(-.18,-.2,-.12),s=.78))
    for z in(.42,.12): bow([(-.98,.1,z),(-.5,.1,z+.12)],[.01,.07],cream())
@sort_('ricochet','#ffd050')
def _():
    P=[(-.92,.5),(-.4,-.55),(.12,.42)]
    for (a,b),(c,d) in zip(P,P[1:]+[(.52,-.3)]): bow([(a,.1,b),(c,.1,d)],[.05,.075],ORANGE())
    for x,z in P[1:]: star(x,z,.26,zapW(),y=.0,n=7,k=.5,th=.1)
    bal(.62,-.44,.52,151,y=-.2)
@sort_('midi_pile','#ffc040')
def _():
    lathe([(.0005,-.14),(.8,-.14),(.86,0),(.8,.14),(.0005,.14)],cream(),None,seg=44,rot=(90,0,0)); torus((0,0,0),.86,.11,LAITON(),rot=(90,0,0))
    for i in range(12): x,z=pol(.68,i*30); sph((x,-.17,z),(.055,.03,.055) if i%3 else (.085,.04,.085),dark())
    bal(.0,.3,.42,0,red(),y=-.24,bord=False); bow([(.06,-.22,0),(.06,-.22,.44)],[.05,.03],dark()); sph((0,-.3,0),(.11,.08,.11),LAITON())
# ================================================================ AMÉLIORATIONS
def amelio(nom,tint,cam=1.): return amel(nom,tint,cam)
@amelio('gros_barillet','#ffb040')
def _():
    s_('barillet',s=.86,loc=(-.1,0,-.08))
    for i in range(3): bal(.36+.24*i,.72-.2*i,.3,30,y=-.6)
@amelio('triple_canon','#ffb040',1.14)
def _():
    for a,z,y in((-46,.2,.25),(-4,-.34,.1),(-24,-.08,-.3)): trom(grp(a,(-.14,y,z),s=.7))
@amelio('akimbo','#ff7ad0')
def _(): feu_(-.62,.68,.3,y=.4); feu_(.62,.68,.3,y=.4); s_('akimbo',s=.92,loc=(0,0,-.1))
@amelio('eclats','#ff7030')
def _():
    feu_(0,0,.62)
    for i in range(5): a=90+i*72; x,z=pol(.68,a); baton(grp(90-a,(x,-.25,z),s=.42),meche=i<2)
@amelio('collante','#60e060')
def _():
    G=clay('#6fd83a','#a8f060','#48a824',rough=.2,emit=.08); flaque(0,-.62,.8,G,h=.3); 
    for x,h in((-.36,.5),(.3,.36)): drop(x,-.4-h*.2,.14,G,180,y=-.5)
    baton(grp(16,(0,-.1,.06),s=.98)); sph((0,-.24,-.42),(.42,.24,.24),G,wob=.05); sph((.12,-.36,-.12),(.12,.08,.18),G)
@amelio('detonateur','#ff5040')
def _():
    box((-.02,0,-.46),(1.1,.7,.72),wood(),bevel=.08,wob=.03,sub=1); box((-.02,-.36,-.46),(.62,.08,.34),red(),bevel=.03); bow([(-.02,0,-.1),(-.02,0,.5)],[.08,.08],CANON()); bow([(-.5,0,.54),(-.02,0,.58),(.46,0,.54)],[.11,.1,.11],CROSSE())
    bow([(.5,-.1,-.5),(.84,-.1,-.3),(.72,-.1,.1),(.86,-.1,.42)],[.04]*4,dark()); star(.84,.56,.24,zapW(),y=-.2,n=7,k=.45,th=.1)
@amelio('dynamite_ardente','#ff6020',1.14)
def _(): flammes(-.72,.72,-.86,1.5,5,y=.2); baton(grp(20,(-.04,-.4,-.12),s=.94),fire())
@amelio('dix_coups','#ffb040')
def _():
    for i in range(10): x=-.72+.36*(i%5); z=.42-.86*(i//5); bal(x,z,.42,0,y=-.1*(i%2),bord=False)
@amelio('balles_percantes','#c0d8ff')
def _():
    for x in(-.42,.12): torus((x,0,0),.42,.09,red(),rot=(0,72,0)); torus((x,0,0),.2,.07,cream(),rot=(0,72,0))
    fil(-.05,0,.95,ORANGE(),.1,180,-.1); bal(.5,0,.66,90,steel(),y=-.3)
@amelio('balles_ardentes','#ff6020',1.14)
def _():
    for x,z in((.36,.42),(-.02,-.38)): 
        g=grp(90,(x-.1,.2,z)); par(bow([(0,0,.3),(0.05,0,-.4),(-.03,0,-1.)],[.36,.26,.01],fire()),g); par(bow([(0,-.2,.3),(0,-.2,-.2),(0,-.2,-.62)],[.26,.17,.01],fireY()),g); bal(x+.1,z,.5,90,y=-.4)
@amelio('grand_lasso','#ffc870')
def _():
    for x,z,s,y in((-.36,.4,.56,.3),(.42,.34,.56,.1),(.0,-.28,.62,-.3)): s_('lasso',loc=(x,y,z),s=s)
@amelio('noeud_serre','#ffc870')
def _():
    lathe([(.0005,-.8),(.42,-.76),(.5,-.2),(.4,.3),(.46,.62),(.0005,.78)],clay('#7cc23a','#9ade5a','#5a9428'),None,seg=30,wob=.04); yeux(0,.46,.17,.09,-.5)
    for z in(-.44,-.22,.0,.2): torus((0,0,z),.5,.085,CORDE(),rot=(R.uniform(-9,9),R.uniform(-9,9),0))
    sph((0,-.56,-.1),(.17,.14,.15),CORDE()); 
    for q in(-1,1): bow([(0,-.56,-.1),(q*.26,-.6,-.06),(q*.38,-.58,-.34)],[.07,.065,.055],CORDE())
@amelio('rodeo','#ffa060')
def _():
    s_('lasso',s=.7,loc=(.3,.2,.32)); g=grp(38,(-.42,-.2,-.4),s=.62); par(bow([(0,0,.62),(0,0,.1),(.0,0,-.3)],[.27,.24,.26],CROSSE(),wob=.02),g); par(box((.2,0,-.42),(.76,.5,.32),CROSSE(),bevel=.1,sub=1),g); par(torus((0,0,.62),.26,.06,red()),g); par(star(-.44,-.24,.24,LAITON(),n=6,k=.45,th=.08),g)
    for z in(-.1,-.34): bow([(-1.,.2,z-.4),(-.7,.2,z-.16)],[.01,.06],cream())
@amelio('double_canon','#ff8030')
def _():
    feu_(.5,.34,.62); trom(grp(-24,(-.1,.05,.1),s=.76)); trom(grp(-24,(-.16,-.4,-.3),s=.76))
@amelio('recul_charge','#60d8ff')
def _(): ronde(.86,120,410,.1,ORANGE(),y=.2); bal(-.26,-.02,.62,0,y=-.2); bal(.26,-.02,.62,0,red(),y=-.3)
@amelio('tir_au_sol','#ff8030',1.14)
def _():
    star(0,-.24,.86,ORANGE(),y=.3,n=13,k=.7,th=.1); feu_(0,-.3,.5,y=.1); trom(grp(90,(0,-.4,.36),s=.7))
@amelio('billard','#60d060')
def _():
    box((0,.35,0),(1.84,.12,1.3),clay('#1f8a4a','#2fa85c'),bevel=.1,sub=1)
    for x,z,c,d in((-.5,.26,'#ffd257','#ffb52e'),(.1,-.3,'#e0452b','#c8281f'),(.56,.3,'#4f9af0','#2f78d0')): sph((x,-.05,z),(.24,.24,.24),clay(c,d,rough=.25)); sph((x-.03,-.25,z+.05),(.1,.05,.1),cream())
    bow([(-.86,-.3,-.62),(-.5,-.3,-.02),(-.1,-.3,-.02+.0)],[.03,.04,.05],BLANC()); bal(-.1,.08,.34,60,y=-.5)
@amelio('encore_une','#ffd050')
def _(): ronde(.84,110,400,.1,JAUNE_(),y=.2); crane(0,.0,.62,y=.0); bal(.5,-.5,.42,151,y=-.6)
@amelio('balle_givre','#80e0ff',1.14)
def _():
    for i,(x,z,r) in enumerate(((-.2,.2,-60),(-.1,-.12,-95),(-.16,-.0,-78))): crystal(x-.0,z,.84,.13,ice(),r,y=.1+.1*i)
    bal(.32,.02,.86,90,gel(),y=-.3); bloc(lambda:flake(iceW(),.9,.13),loc=(.62,-.7,.62),s=.3)
@amelio('deuxieme_coup','#ffc040')
def _(): s_('midi_pile',s=.74,loc=(-.24,.2,.22)); s_('midi_pile',s=.6,loc=(.42,-.4,-.4))
@amelio('pas_de_quartier','#ff5070')
def _(): s_('midi_pile',s=.86,loc=(-.1,0,.1)); heart(clay('#f0344f','#ff6a80','#c01f38',emit=.08),.42,(.52,-.6,-.5))
@amelio('duel','#ff6030')
def _():
    lathe([(.0005,-.1),(.92,-.1),(.96,0),(.92,.1),(.0005,.1)],clay('#ff8a2a','#ffb04a',emit=.2),None,seg=44,rot=(90,0,0),loc=(0,.4,0)); bow([(-.98,.1,-.66),(0,.1,-.72),(.98,.1,-.66)],[.07,.1,.07],CROSSE())
    for q in(-1,1): 
        x=q*.52; sph((x,-.1,.1),(.17,.15,.17),dark()); torus((x,-.1,.2),.17,.075,dark()); sph((x,-.1,.3),(.17,.16,.14),dark()); lathe([(.0005,-.62),(.3,-.62),(.17,0),(.0005,.02)],dark(),None,seg=24,loc=(x,-.1,0)); bow([(x-q*.12,-.2,-.12),(x-q*.32,-.2,-.24)],[.07,.05],dark())
JAUNE_=lambda:clay('#ffd257','#ffb52e','#fff0b0',emit=.25)
if __name__=='__main__': rendre()
