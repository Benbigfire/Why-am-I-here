"""Icônes du nécromancien : sorts (T_Sort_<id>) et améliorations (T_Amel_<id>, ids d'ArcUpgrades.cpp).
Usage : python necromancien.py [--brouillon] [id ...]   (sans id : tout)"""
import ameliorations as AM
from ameliorations import *
ICO.clear()
def sort_(nom,tint,**k): return ico('sorts','T_Sort_'+nom,tint,**k)
VERT,SANG='#3dff80','#ff4a50'
# --- matières
encre=lambda:clay('#17191a','#26302b','#0c0d0e',rough=.5,prints=.6)
ame=lambda:clay('#2fe878','#7dffb0','#12b050',emit=.35)
ameC=lambda:clay('#c8ffdc','#8dffb8',emit=.5)
sang=lambda:clay('#b00d18','#dd2430','#7a0810',rough=.28,emit=.05)
sangC=lambda:clay('#ff5a5a','#e8323c','#ff9a90',rough=.3,emit=.12)
os_=lambda:clay('#eadfbe','#cdbb8c','#fff6dc',rough=.55)
page=lambda:clay('#d9caa0','#bda877','#efe4c4',rough=.6)
langue=lambda:clay('#c41826','#e8404a',rough=.3)
peau=lambda:clay('#6f8f56','#8aa86c','#4c6a40',rough=.6)
# --- objets
def dents(P,s,m,g=None,y=0.):
    for x,z,a in P:
        o=lathe([(1,0),(.7,.45),(.0005,1)],m,None,seg=14,loc=(x,y,z),rot=(0,a,0),scale=(s*.42,s*.42,s))
        if g: par(o,g)
def livre(ouvre=1.,lang=True,oeil_=True):
    """le livre vu de face, ouvert vers nous : deux pages, des crocs tout autour, un oeil et la langue"""
    for s in(-1,1):
        g=grp(0,(0,.05,0),yaw=s*-(14+34*(1-ouvre)))
        par(box((s*.47,.06,0),(.96,.16,1.5),encre(),bevel=.07,wob=.03,sub=1),g); par(box((s*.44,-.08,0),(.8,.17,1.3),page(),bevel=.05,wob=.03,sub=1),g)
        for z in(-.72,.72): par(box((s*.88,-.05,z),(.24,.24,.24),os_(),bevel=.05,sub=1),g)
        for z in((.42,.27,.12,-.03,-.18,-.33) if s<0 or not oeil_ else (-.12,-.27,-.42)): par(box((s*.46,-.18,z),(.5,.03,.045),ame(),bevel=.012,sub=1),g)
        dents([(s*.9,z,s*90) for z in(-.45,-.15,.15,.45)],.26,os_(),g,-.1); dents([(s*x,.68,0) for x in(.22,.46,.7)]+[(s*x,-.68,180) for x in(.22,.46,.7)],.24,os_(),g,-.12)
    if oeil_: eye(.42,.3,.24,-.24,cream(),dark()); sph((.42,-.42,.3),(.06,.03,.1),ameC())
    if lang: bow([(0,-.1,.12),(0,-.34,-.2),(-.04,-.48,-.62),(.14,-.56,-.94)],[.12,.17,.15,.02],langue(),wob=.02)
def crane(x,z,s,y=0.,yeux_=True,g=None):
    b=grp(0,(x,y,z),s=s); b.parent=g
    par(sph((0,0,.1),(.5,.44,.46),os_(),wob=.03),b); par(box((0,-.12,-.32),(.5,.42,.3),os_(),bevel=.09,wob=.03,sub=1),b)
    for k in(-1,1):
        par(sph((k*.2,-.38,.05),(.15,.12,.16),dark()),b)
        if yeux_: par(sph((k*.2,-.47,.04),(.07,.05,.08),ameC()),b)
    par(puff([(0,.09),(.07,-.05),(-.07,-.05)],.1,dark(),loc=(0,-.44,-.14),bevel=.02),b)
    for i in range(4): par(box(((i-1.5)*.115,-.34,-.36),(.095,.07,.17),cream(),bevel=.02,sub=1),b)
    return b
def main_os(x,z,h,s=1.,y=0.,m=None,m2=None):
    """une main de zombie qui sort de terre, doigts écartés"""
    M=m or peau(); g=grp(0,(x,y,z),s=s)
    par(bow([(0,0,-.3),(.02,0,h*.5),(0,0,h)],[.15,.12,.13],M,wob=.03),g); par(sph((0,-.02,h+.1),(.23,.14,.2),M,wob=.03),g)
    for a,l in((-52,.3),(-22,.42),(2,.46),(26,.42),(62,.32)):
        t=math.radians(a); X=lambda r,b=0:(math.sin(t+b)*r,-.03,h+.12+math.cos(t+b)*r); par(bow([X(.12),X(.12+l*.55),(X(.12+l,.12)[0],-.16,X(.12+l,.12)[2])],[.075,.065,.045],M),g); par(sph((X(.12+l,.12)[0],-.18,X(.12+l,.12)[2]),(.05,.05,.07),m2 or os_()),g)
    return g
def terre(z=-.62,w=.92):
    T=clay('#3a2e26','#55443a','#241c18',rough=.8)
    for x,r in((-.6,.26),(-.25,.34),(.18,.36),(.58,.27),(.0,.3)): sph((x*w,-.02,z),(r*1.05,.34,r*.62),T,wob=.07)
def lance(g,L=1.,w=.2,m=None,m2=None):
    par(lathe([(.0005,-1.),(.35,-.6),(.5,0),(1.,.42),(.62,.6),(.0005,1.)],m or sang(),None,seg=7,scale=(w,w,L),smooth=False,bevel=.01),g); par(lathe([(.0005,-.5),(.5,.2),(.0005,.9)],m2 or sangC(),None,seg=6,loc=(-w*.2,-w*.62,.08),scale=(w*.36,w*.3,L*.7),smooth=False),g)
def mare(z=-.42,w=.86,m=None,m2=None):
    m=m or sang(); m2=m2 or sangC()
    sph((0,0,z),(w,.4,.27),m,wob=.03)
    for x,dz,r in((-.66,-.05,.24),(.64,-.03,.27),(.2,-.16,.24),(-.3,-.15,.22)): sph((x*w/.86,-.08,z+dz),(r,.3,r*.6),m,wob=.02)
    torus((0,-.26,z+.06),.42,.035,m2,rot=(30,0,0)); torus((0,-.33,z+.05),.2,.03,m2,rot=(30,0,0))
def zombie_(x,z,s,y=0.,g=None):
    """tête de gobelin zombie : oreilles, cicatrice, un oeil éteint"""
    b=grp(0,(x,y,z),s=s); b.parent=g; P=peau()
    par(sph((0,0,0),(.55,.46,.48),P,wob=.04),b)
    for k in(-1,1): par(lathe([(1,0),(.8,.5),(.0005,1)],P,None,seg=16,loc=(k*.44,.02,.08),rot=(0,k*72,0),scale=(.17,.1,.5)),b)
    par(sph((-.2,-.4,.08),(.14,.09,.15),dark()),b); par(sph((-.2,-.48,.08),(.075,.05,.08),ameC()),b); par(sph((.22,-.4,.06),(.16,.1,.17),cream()),b); par(sph((.25,-.5,.03),(.045,.03,.05),dark()),b)
    par(sph((0,-.4,-.22),(.26,.1,.1),dark()),b)
    for q in(-.14,0.,.13): par(box((q,-.47,-.17),(.08,.05,.09),os_(),bevel=.02,sub=1),b)
    par(bow([(.05,-.43,.4),(.3,-.36,.3)],[.03,.03],dark()),b)
    for q in(.1,.2): par(bow([(q,-.46,.44-q*.35),(q+.07,-.44,.27-q*.3)],[.022,.022],dark()),b)
    return b
# ================================================================ SORTS
@sort_('drain',VERT,cam=1.1)
def _():
    heart(sangC(),.42,(-.6,-.1,-.56),10,.6)
    n=22; P=lambda u,k:(-.46+1.02*u+k*.1*math.sin(u*9)*math.sin(math.pi*u),-.1*k*math.cos(u*9),-.42+1.0*u-k*.1*math.sin(u*9)*math.sin(math.pi*u))
    for k,m in((1,encre()),(-1,ame())): bow([P(i/(n-1),k) for i in range(n)],[.03+.1*math.sin(math.pi*min(1,i/(n-1)*1.05+.02)) for i in range(n)],m)
    b=bloc(lambda:livre(1.),(.44,.1,.48),.56,-22)
    for x,z,r in((-.1,-.52,.1),(-.72,.0,.09),(.1,.2,.07)): sph((x,-.3,z),(r,r,r),ame())
@sort_('relever',VERT)
def _():
    arcband(.86,20,160,.09,ame(),y=.4); terre()
    main_os(-.52,-.5,.42,.78,y=.02); main_os(.55,-.52,.3,.72,y=0.); main_os(.0,-.5,.78,1.,y=-.06)
    for x,z,r in((-.8,.32,.08),(.8,.28,.09),(.34,.86,.07)): sph((x,-.1,z),(r,r,r),ameC())
@sort_('lance_sang',SANG)
def _():
    for q,a,b in((.24,-.95,.1),(-.24,-.95,.1),(.0,-1.2,-.3)): bow([(.707*(a-q),.25,.707*(a+q)),(.707*((a+b)/2-q),.25,.707*((a+b)/2+q)),(.707*(b-q),.25,.707*(b+q))],[.005,.08,.02],sangC())
    lance(grp(45,(.08,0,.08)),1.12,.3)
    for x,z,s,r in((-.5,.34,.12,30),(.36,-.52,.13,20),(.02,-.72,.09,20)): drop(x,z,s,sang(),rot=r,y=-.2)
@sort_('mare_sang',SANG)
def _():
    mare()
    for x,z,s in((-.42,.1,.15),(.44,.02,.17),(.02,.5,.13)): drop(x,z,s,sangC(),y=-.1)
    heart(ame(),.22,(-.02,-.3,.12),0,.5)
@sort_('sacrifice',VERT)
def _():
    boom(0,.0,1.04,m=(clay('#0f6a38','#178a4a',emit=.05),ame(),ameC())); crane(0,-.02,.98,y=-.35)
    for a in(25,150,215,330): x,z=pol(.88,a); g=grp(90-a+20,(x,-.35,z)); par(bow([(0,0,-.14),(0,0,.14)],[.05,.05],os_()),g); [par(sph((k*.05,0,q),(.06,.05,.06),os_()),g) for k in(-1,1) for q in(-.16,.16)]
@sort_('morsure',VERT)
def _():
    # de profil : la gueule grande ouverte
    for s in(-1,1):
        g=grp(s*-24,(-.62,0,0)); par(box((.72,0,s*.2),(1.42,.8,.17),encre(),bevel=.07,wob=.03,sub=1),g); par(box((.7,0,s*.06),(1.24,.68,.16),page(),bevel=.05,wob=.03,sub=1),g)
        dents([(.34+i*.24,s*-.0,180 if s>0 else 0) for i in range(5)],.34,os_(),g,-.28); par(box((1.4,-.02,s*.2),(.2,.84,.24),os_(),bevel=.05,sub=1),g)
    sph((-.62,0,0),(.2,.42,.3),encre(),wob=.03)
    bow([(-.4,-.1,-.06),(.1,-.2,.0),(.55,-.26,-.1),(.8,-.3,.16),(.98,-.3,.3)],[.1,.15,.14,.1,.02],langue(),wob=.02)
    eye(-.1,.56,.22,-.34,cream(),dark(),.2,0); sph((-.06,-.52,.56),(.05,.03,.09),ameC())
    for x,z,s in((.88,-.12,.08),(.62,-.28,.07)): drop(x,z,s,sangC(),y=-.4)
@sort_('vol_livre',VERT)
def _():
    for x,z,l in((-.62,-.72,.5),(-.1,-.86,.55),(.42,-.74,.45)): bow([(x-l*.7,.3,z-.02),(x-l*.2,.3,z+.05),(x+l*.3,.3,z)],[.005,.05,.02],ame())
    # le livre est un oiseau : deux couvertures qui battent
    for s in(-1,1):
        g=grp(s*-30,(0,0,-.3)); par(box((s*.5,.02,.0),(1.02,.9,.14),encre(),bevel=.06,wob=.03,sub=1),g); par(box((s*.46,-.02,.12),(.86,.8,.14),page(),bevel=.05,wob=.03,sub=1),g); dents([(s*1.,.06,s*80)],.24,os_(),g,-.2); dents([(s*x,.18,0) for x in(.3,.55,.8)],.2,os_(),g,-.36)
    # la robe et la capuche
    corps=grp(0,(0,0,-.14)); avant=set(D.objects)
    lathe([(.0005,1.),(.42,.86),(.5,.55),(.62,.2),(.95,-.1),(.8,-.16),(.0005,-.12)],encre(),None,seg=28,loc=(0,-.05,.06),scale=(.4,.34,.62),wob=.03); crane(0,.72,.6,y=-.1)
    for s in(-1,1): bow([(s*.24,-.1,.96),(s*.46,-.1,1.0),(s*.5,-.1,1.16)],[.08,.06,.01],clay('#3a2c28','#57443c'))
    for o in set(D.objects)-avant:
        if o.parent is None: par(o,corps)
@sort_('festin',SANG,cam=1.08)
def _():
    # la gueule vue de face, une couronne de boss sur la langue
    bloc(lambda:livre(1.,False,False),(0,.1,-.02),1.04)
    sph((0,-.22,-.02),(.52,.2,.5),clay('#2a0408','#4a0a12',prints=0)); dents([(x,.5-abs(x)*.35,180) for x in(-.36,-.12,.12,.36)]+[(x,-.52+abs(x)*.35,0) for x in(-.36,-.12,.12,.36)],.26,os_(),None,-.42)
    bow([(0,-.3,-.05),(0,-.5,-.35),(.05,-.62,-.74),(.22,-.64,-.98)],[.2,.24,.18,.02],langue(),wob=.02)
    puff([(-.3,-.16),(-.36,.2),(-.17,.05),(0,.3),(.17,.05),(.36,.2),(.3,-.16)],.18,gold(),loc=(0,-.62,-.12),bevel=.05); [sph((x,-.76,-.2),(.05,.03,.05),ame()) for x in(-.16,0,.16)]
@sort_('commander',VERT,cam=1.04)
def _():
    # la main de l'encre qui montre, un crâne derrière elle
    for q in(.42,-.42): bow([(-.95,.3,q),(-.3,.3,q*1.05),(.3,.3,q*.8)],[.005,.07,.02],ame())
    crane(-.42,.1,.92,y=.1); N=encre(); g=grp(0,(.2,-.4,-.2))
    par(sph((0,0,0),(.32,.24,.29),N,wob=.03),g); par(bow([(-.55,0,-.36),(-.3,0,-.16),(0,0,0)],[.24,.2,.18],N),g); par(bow([(.1,-.02,.13),(.45,-.02,.18),(.76,-.02,.2)],[.12,.11,.08],N),g); par(lathe([(1,0),(.7,.5),(.0005,1)],os_(),None,seg=14,loc=(.76,-.02,.2),rot=(0,90,0),scale=(.075,.07,.2)),g)
    for z in(-.0,-.14,-.27): par(bow([(.1,-.18,z),(.3,-.2,z-.01),(.2,-.24,z-.03)],[.1,.095,.08],N),g)
    par(bow([(-.05,-.05,.16),(.04,-.08,.38),(.1,-.08,.46)],[.1,.09,.06],N),g)
SORTS=dict(ICO)
def n_(nom,**k): return bloc(SORTS['T_Sort_'+nom][1],**k)
def plus(x,z,s,m=None,y=-.7):
    m=m or ameC(); box((x,y,z),(s,s*.4,s*.32),m,bevel=s*.1,sub=1); box((x,y,z),(s*.32,s*.4,s),m,bevel=s*.1,sub=1)
poison=lambda:clay('#8fd020','#c4f04a','#5f9410',emit=.12)
# ================================================================ AMÉLIORATIONS
@amel('legion',VERT)
def _():
    terre(-.72,1.); main_os(-.72,-.55,.42,.62,y=.12); main_os(.72,-.55,.42,.62,y=.12); main_os(-.4,-.55,.98,.66,y=.16); main_os(.4,-.55,.98,.66,y=.16); main_os(0,-.5,.5,.86,y=-.2)
@amel('heros_dechu',VERT)
def _():
    terre(-.72,1.); b=zombie_(0,-.05,.92,y=-.1)
    # un heaume de chevalier, son cimier rouge délavé
    par(lathe([(1.02,-.05),(1.06,.2),(.9,.62),(.5,.9),(.0005,.98)],steel(),None,seg=28,scale=(.6,.55,.6),loc=(0,.03,.04),wob=.03),b); par(box((0,-.5,.2),(.1,.1,.62),dsteel(),bevel=.03,sub=1),b)
    for i in range(5): par(sph((0,.12*i-.2,.68+.1*math.sin(i*.8)),(.1,.12,.2),clay('#7a2f2a','#96463c')),b)
@amel('archers_os',VERT)
def _():
    crane(-.3,.05,.86,y=.1); W=wood()
    bow([(.12,-.3,.92),(.62,-.3,.62),(.8,-.3,.0),(.62,-.3,-.62),(.12,-.3,-.92)],[.04,.08,.09,.08,.04],W); bow([(.12,-.3,.92),(-.1,-.32,0),(.12,-.3,-.92)],[.018,.018,.018],cream())
    arrow(grp(90,(.2,-.5,0)),os_(),[ame(),ameC()],L=.8,t=.05)
@amel('trident_sang',SANG)
def _():
    for a,x,z,y,l in((14,-.34,.12,.1,.86),(76,.12,-.34,.1,.86),(45,.12,.12,-.2,1.08)): lance(grp(a,(x,y,z)),l,.24)
    drop(-.62,-.7,.13,sang(),y=-.2)
@amel('soif_sans_fin',SANG)
def _():
    crane(0,.28,.92,y=0.); lance(grp(-52,(.05,-.55,.32)),1.06,.18); heart(sangC(),.42,(0,-.5,-.56),0,.6); plus(.0,-.5,.3,cream(),y=-.75)
@amel('lance_os',VERT)
def _():
    g=grp(45,(.05,0,.05)); par(bow([(0,0,-.95),(.02,0,-.3),(0,0,.4)],[.12,.1,.11],os_()),g); [par(sph((k*.12,0,-.98),(.13,.12,.14),os_()),g) for k in(-1,1)]; par(lathe([(.0005,-.2),(1,.05),(.62,.4),(.0005,1.)],os_(),None,seg=7,loc=(0,0,.4),scale=(.24,.18,.68),smooth=False),g)
    for z in(-.1,.05,.2): par(torus((0,0,z),.125,.035,encre()),g)
    for x,z,r in((.72,-.2,.2),(-.2,.78,.17)): star(x,z,r,zap(),y=-.4,rot=10,th=.1)
@amel('mare_fidele',SANG)
def _():
    n_('mare_sang',loc=(0,.1,-.1),s=.94); ronde(.98,150,30,.07,ame(),y=-.3,c=(0,-.35))
@amel('geyser_sang',SANG)
def _():
    mare(-.62)
    for x,h,w in((-.3,1.05,.13),(.3,1.1,.13),(0,1.5,.2)): bow([(x*.6,-.1,-.6),(x*.9,-.12,-.6+h*.55),(x*1.6,-.12,-.6+h),(x*2.1,-.12,-.6+h*.92)],[w*1.3,w,w*.9,.02],[sang(),sangC()][x==0],wob=.03)
    for x,z,s in((-.76,.02,.12),(.8,.06,.13),(-.3,.78,.1),(.34,.8,.09)): drop(x,z,s,sangC(),y=-.2)
@amel('mare_peste','#a0ff40')
def _():
    mare(m=poison(),m2=clay('#e0ff8a','#c4f04a',emit=.2)); crane(0,.24,.62,y=-.1)
    for x,z,r in((-.6,.1,.13),(.6,.05,.16),(-.46,.5,.09),(.52,.52,.1)): sph((x,-.1,z),(r,r,r),poison())
@amel('eclats_os',VERT)
def _():
    boom(0,0,.8,m=(clay('#0f6a38','#178a4a',emit=.05),ame(),ameC()))
    for a in range(0,360,40): x,z=pol(.72,a); g=grp(90-a,(x,-.3,z)); par(lathe([(.0005,-.5),(.8,-.3),(.7,.1),(.0005,1)],os_(),None,seg=6,scale=(.11,.1,.34),smooth=False),g)
    crane(0,0,.6,y=-.5)
@amel('retour_tombe',VERT)
def _():
    P=clay('#7b8290','#5e6572','#9aa2b0',rough=.7); puff([(-.5,-.7),(-.5,.35),(-.36,.72),(0,.9),(.36,.72),(.5,.35),(.5,-.7)],.3,P,loc=(0,.2,0),bevel=.08,wob=.04); terre(-.76,1.); main_os(.0,-.66,.5,.86,y=-.35); ronde(.9,-30,-200,.08,ame(),y=-.1)
@amel('offrande',SANG)
def _():
    livre_=bloc(lambda:livre(1.,False),(0,.25,-.12),.92); zombie_(0,.38,.62,y=-.5); heart(sangC(),.4,(0,-.75,-.5),0,.6)
@amel('triple_croc',VERT)
def _():
    n_('morsure',loc=(.24,.5,.52),s=.5,rot=-12); n_('morsure',loc=(-.3,.1,.02),s=.56,rot=0); n_('morsure',loc=(.22,-.4,-.52),s=.6,rot=12)
@amel('glouton',SANG)
def _():
    n_('morsure',loc=(-.12,.1,0),s=.95); gobelin(.62,.04,.5,y=-.5,ko=True); plus(.62,-.68,.36,sangC())
@amel('livre_fugueur',VERT)
def _():
    n_('morsure',loc=(.2,0,.12),s=.74,rot=-10)
    bow([(-.98,.2,-.5),(-.7,.2,-.72),(-.3,.2,-.6),(-.12,.2,-.72),(.2,.2,-.62)],[.01,.05,.06,.05,.02],ame())
@amel('vol_long',VERT)
def _():
    L=clay('#fff0b0','#ffe07a',emit=.4); arcband(.78,60,300,.2,L,y=.5,c=(.1,.1)); n_('vol_livre',loc=(.1,-.1,.0),s=.8)
    for x,z,r in((-.8,.7,.1),(.86,-.5,.1)): spark(x,z,r,L)
@amel('pique',VERT)
def _():
    n_('vol_livre',loc=(0,-.1,.28),s=.74); P=clay('#6b5a48','#8a745c')
    boom(0,-.72,.46,y=.3,m=(clay('#0f6a38','#178a4a',emit=.05),ame(),ameC()))
    for x,z,r in((-.8,-.6,.15),(.8,-.6,.15),(-.55,-.88,.13),(.55,-.88,.13)): box((x,0,z),(r*1.6,r*1.4,r*1.3),P,rot=(0,x*60,0),bevel=.04,wob=.04,sub=1)
@amel('vol_peste','#a0ff40')
def _():
    n_('vol_livre',loc=(.08,-.1,.18),s=.82)
    for x,z,r in((-.8,-.72,.2),(-.42,-.8,.25),(.02,-.76,.22),(.42,-.82,.25),(.8,-.72,.18)): sph((x,.1,z),(r,r*.8,r),poison(),wob=.05)
@amel('grand_appetit',SANG)
def _():
    n_('festin',loc=(0,.1,0),s=.76)
    for a in(45,135,225,315): x,z=pol(1.0,a); pointe(x,z,a,.2,ameC(),y=-.4)
@amel('longue_digestion',VERT)
def _():
    n_('festin',loc=(-.16,.2,.12),s=.74); g=grp(8,(.56,-.8,-.5))
    for z in(-.4,.4): par(box((0,0,z),(.5,.3,.1),gold(),bevel=.03,sub=1),g)
    par(lathe([(.0005,-1),(.9,-.95),(.7,-.4),(.14,0),(.7,.4),(.9,.95),(.0005,1)],ameC(),None,seg=24,scale=(.2,.14,.36)),g)
# ================================================================ TITANS : la tête du boss, en zombie, dans l'aura verte
def titan(nom,f):
    @amel(nom,VERT)
    def _(): star(0,0,1.02,clay('#0f6a38','#178a4a',emit=.05),y=.6,n=14,k=.8,th=.1); f()
def t_mat():
    P=clay('#5b6f78','#7a9196','#44545c')
    for s in(-1,1):
        for a,l in((-10,.72),(-38,.8),(-66,.78)): X,Z=pol(l,a); bow([(s*.2,.05,-.1),(s*X*.7,.0,Z*.6-.02),(s*X,-.1,Z),(s*(X+.14),-.16,Z+.2)],[.2,.15,.1,.02],P,wob=.02)
    sph((0,0,.24),(.52,.46,.6),P,wob=.05); eye(-.2,.16,.17,-.4,cream(),dark()); sph((.2,-.42,.16),(.17,.1,.18),dark()); sph((.2,-.5,.16),(.08,.05,.09),ameC()); [bow([(q,-.44,.66-.02*i),(q+.02,-.44,.46)],[.025,.025],dark()) for i,q in enumerate((-.1,.02,.14))]; bow([(-.2,-.46,.52),(.26,-.46,.6)],[.025,.025],dark())
def t_mic():
    P=clay('#b9a98a','#d0c2a4','#8f8068'); B=clay('#3a3438','#57505a'); sph((0,0,.0),(.6,.5,.62),P,wob=.04)
    for s in(-1,1): sph((s*.62,.06,.5),(.27,.14,.27),B,wob=.02); eye(s*.22,.12,.14,-.42,cream() if s<0 else dark(),dark() if s<0 else ameC())
    sph((0,-.5,-.12),(.14,.12,.11),B); sph((0,-.42,-.36),(.26,.1,.09),dark()); dents([(q,-.3,180) for q in(-.12,.0,.12)],.12,os_(),None,-.5); bow([(-.3,-.42,.42),(-.05,-.46,.5)],[.025,.025],dark())
def t_forge():
    P=peau(); sph((0,0,.1),(.5,.45,.5),P,wob=.05); par(lathe([(1.02,.1),(.95,.5),(.5,.84),(.0005,.92)],dsteel(),None,seg=26,scale=(.55,.5,.56),loc=(0,.02,.12)),grp()); yeux(0,.1,.19,.12,-.4,.8,ameC()); [bow([(s*.13,-.42,-.32),(s*.2,-.46,-.1)],[.08,.01],os_()) for s in(-1,1)]
    hammer(grp(-48,(.1,-.6,-.38),yaw=8),dsteel(),clay('#ff7a1f','#ffb52f',emit=.35),wood(),.62)
def t_cons():
    P=clay('#8a9478','#a6b092','#5f694f'); sph((0,0,-.02),(.52,.45,.56),P,wob=.04); G=gold(); [torus((s*.22,-.46,.1),.17,.04,G,rot=(90,0,0)) for s in(-1,1)]; [sph((s*.22,-.42,.1),(.14,.06,.14),ameC() if s>0 else cream()) for s in(-1,1)]; bow([(-.06,-.48,.1),(.06,-.48,.1)],[.03,.03],G); sph((0,-.42,-.28),(.2,.08,.07),dark())
    box((0,-.05,.52),(1.2,.75,.09),encre(),bevel=.03,sub=1); box((0,0,.44),(.66,.6,.2),encre(),bevel=.06,sub=1); bow([(.0,-.1,.58),(.5,-.42,.55),(.56,-.44,.2)],[.03,.03,.05],ame()); [star(x,z,.16,zap(),y=-.55,th=.09) for x,z in((-.74,.3),(.8,-.2))]
def t_vor():
    P=clay('#6a3a34','#8a5248','#46241f'); sph((0,.05,.2),(.46,.4,.42),P,wob=.04); sph((0,-.3,-.18),(.34,.4,.26),P,wob=.03); [sph((s*.13,-.66,-.1),(.06,.05,.05),dark()) for s in(-1,1)]
    for s in(-1,1): bow([(s*.28,.0,.5),(s*.56,.05,.72),(s*.6,.05,1.02)],[.13,.1,.01],os_()); sph((s*.22,-.32,.26),(.12,.09,.1),ameC() if s<0 else dark()); bow([(s*.08,-.42,.3),(s*.36,-.36,.46)],[.06,.05],P)
    dents([(q,-.32,180) for q in(-.2,-.07,.07,.2)],.15,os_(),None,-.55); flammes(-.3,.3,-.98,.5,3,y=-.3); [sph((x,-.4,z),(.05,.04,.05),os_()) for x,z in((-.3,.0),(.32,.05))]
for n,f in(('matriarche',t_mat),('micacael',t_mic),('forge',t_forge),('conservateur',t_cons),('vorgath',t_vor)): titan('titan_'+n,f)
def rendre():
    a=sys.argv[1:]; br='--brouillon' in a; a=[x for x in a if x[0]!='-']
    for n,(d,f,t,o,s,c) in list(ICO.items()):
        if a and not any(n==x or n.split('_',2)[2]==x for x in a): continue
        reset_(); lights(t); f(); p=os.path.join('/home/user/out/br' if br else RACINE,d,n+'.png'); os.makedirs(os.path.dirname(p),exist_ok=True)
        shoot(p,256 if br else s,20 if br else 64,cam=c,outline=o); print('OK',n,flush=True)
if __name__=='__main__': rendre()
