"""Le butin : un vrai objet par arme, armure et relique, les soins, l'essence, le socle qui les porte et le coffre.
Et les formes du décor qui étaient encore brutes : relais de foudre, champignons, eau, bouche et fontaine.
   python butin.py                 exporte tout et met manifest.json à jour (puis : python Art/generer_pivots.py)
   python butin.py nom,nom         seulement ceux-là
Un objet au sol porte le nom butin_<id du code> (ArcAbilities.cpp, BuildItems). Hauteur : environ 1 m, il flotte et tourne."""
import sys,os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from chars import *
import decor as DE
go=lambda:mat(GOLD,.4); gof=lambda:mat('#8f6420',.6)
def base(n): return rig(n,(0,0,0),0)
def oeil(b,x,y,z,s,blanc='#f4efe0',lueur=0): sph((x,y,z),(s,s*.6,s*1.15),mat(blanc,.5,emit=lueur),b,seg=14); sph((x+s*.12,y-s*.5,z-s*.05),(s*.42,s*.25,s*.62),void(),b,seg=10)
def eclair(b,loc,s,m,th=.13,rot=(0,0,0)): return poly([(.12,1.),(-.42,.02),(-.04,.02),(-.3,-1.),(.46,.2),(.06,.2),(.36,1.)],th/s,m,b,loc=loc,scale=s,bevel=.05,rot=rot)
def cristal(b,loc,h,w,m,rot=(0,0,0)): return lathe([(.0005,0),(.7,.02),(1.,.6),(.0005,1.)],m,b,seg=6,loc=loc,rot=rot,scale=(w,w,h),smooth=False,bevel=.02)
def poignee(b,garde,cuir=LEATH,z=.0):
    """poignée d'épée trop grosse : pommeau, cuir en spirale, garde"""
    cyl((0,0,z+.06),.055,.055,.2,mat(cuir,.8),b)
    for i in range(3): torus((0,0,z+.1+i*.06),.056,.014,mat('#3a2418',.9),b,rot=(14,0,0))
    sph((0,0,z+.03),(.085,.085,.08),garde,b,seg=16); tube([(-.27,0,z+.33),(-.14,0,z+.27),(0,0,z+.28),(.14,0,z+.27),(.27,0,z+.33)],[.055,.05,.065,.05,.055],garde,b)
# ----------------------------------------------------------------- armes
def lame_orage():
    r=base('o'); b=r.body; poignee(b,go()); J=mat('#ffc81e',.5,emit=.55)
    eclair(b,(.0,0,.76),.5,J,.15); eclair(b,(.02,-.05,.77),.3,mat('#fff3b0',.5,emit=1.),.1)
    return r
def eclat_nord():
    r=base('o'); b=r.body; poignee(b,mat('#8fa4b8',.5,.3),'#2f4a6a'); G=mat('#5cc4f0',.35,emit=.28); W=mat('#d8f6ff',.4,emit=.55)
    cristal(b,(0,0,.29),.98,.155,G); cristal(b,(.1,-.03,.3),.56,.09,W,(0,20,0)); cristal(b,(-.11,-.02,.3),.44,.085,W,(0,-26,0)); cristal(b,(.05,.06,.3),.4,.07,G,(-18,36,0))
    for x in(-.24,-.12,.13,.25): lathe([(.0005,-1),(.5,-.4),(1.,.1),(.0005,.2)],W,b,seg=8,loc=(x,-.02,.26),scale=(.035,.035,.13))   # stalactites de la garde
    return r
def lame_venin():
    r=base('o'); b=r.body; poignee(b,mat('#6a7a3a',.6),'#3c2a48'); V=mat('#3f8f2a',.5); L=mat('#9cf03a',.35,emit=.6)
    poly([(-.13,.3),(-.2,.5),(-.1,.62),(-.22,.8),(-.06,.92),(-.1,1.12),(.14,1.36),(.17,1.05),(.08,.93),(.19,.76),(.1,.62),(.17,.48),(.12,.3)],.1,V,b,bevel=.035)
    tube([(0,-.05,.34),(.03,-.06,.56),(-.02,-.06,.76),(.04,-.06,.96),(.08,-.05,1.2)],[.03,.045,.05,.04,.012],L,b)
    for x,z,l in((-.2,.79,.13),(.18,.74,.18),(-.18,.5,.1)): lathe([(.0005,1.),(.25,.5),(1.,-.3),(.0005,-.8)],L,b,seg=12,loc=(x,-.03,z-l*.7),scale=(.045,.045,l*.7))
    return r
def eventail_cimes():
    r=base('o'); b=r.body; n=7; T=[mat('#8fdcc6',.7,emit=.32),mat('#dff5ea',.7,emit=.32)]; B=mat('#7a5230',.8)
    for i in range(n):
        a=math.radians((i-(n-1)/2)*23); e=empty('l',b,(0,.012*(i-3),.2),(0,math.degrees(a),0))
        poly([(-.045,.18),(-.155,.86),(-.08,.95),(0,.98),(.08,.95),(.155,.86),(.045,.18)],.045,T[i%2],e,bevel=.015); tube([(0,-.03,0),(0,-.035,.5),(0,-.03,.92)],[.032,.024,.016],B,e,res=3)
    sph((0,-.03,.19),(.085,.07,.085),go(),b,seg=16); tube([(0,-.03,.12),(.05,-.03,.0),(-.02,-.03,-.09)],[.022,.02,.03],mat('#c23a2c',.9),b)
    W=mat('#eafff6',.5,emit=.45)   # une bourrasque enroulée
    pts=[];rad=[]
    for i in range(22): a=i*.36; q=.05+.0095*i; pts.append((-.02+q*math.cos(a)*1.25,-.13,.72+q*math.sin(a))); rad.append(.012+.0016*i)
    tube(pts+[(.5,-.12,.62),(.66,-.1,.7)],rad+[.035,.006],W,b,res=3); return r
def trident():
    r=base('o'); b=r.body; T=mat('#1d9c94',.45,.2); C=mat('#e07a5a',.7); L=mat('#7ff0dc',.4,emit=.55)
    tube([(0,0,0),(.015,0,.4),(0,0,.8)],[.05,.045,.05],mat('#3a5a66',.7),b,wob=.01)
    for i in range(5): torus((0,0,.1+i*.075),.05,.018,C,b,rot=(16,0,0))
    tube([(-.27,0,1.02),(-.27,0,.86),(-.14,0,.76),(0,0,.78),(.14,0,.76),(.27,0,.86),(.27,0,1.02)],[.05,.06,.065,.075,.065,.06,.05],T,b)
    for x,h in((-.27,.32),(0,.48),(.27,.32)): lathe([(.4,0),(.45,.35),(1.,.4),(.0005,1.)],T,b,seg=10,loc=(x,0,(.98 if x else .8)),scale=(.09,.06,h),smooth=False)
    sph((0,-.05,.79),(.1,.07,.1),L,b,seg=18); sph((0,-.115,.79),(.025,.02,.07),void(),b,seg=10)
    for q in(-1,1): tube([(q*.05,-.03,.7),(q*.15,-.06,.6),(q*.1,-.07,.5),(q*.17,-.06,.42)],[.035,.028,.02,.006],mat('#6a3f8a',.6),b)
    return r
def croc_vorgath():
    r=base('o'); b=r.body; I=mat('#ecd9a8',.55); F=mat('#ff6a14',.5,emit=.9)
    tube([(0,0,.3),(-.05,0,.6),(-.02,0,.9),(.16,0,1.2),(.36,0,1.36)],[.16,.175,.14,.08,.008],I,b,res=7,wob=.012); lathe([(.9,0),(1.15,.15),(1.1,.5),(.8,.7)],mat('#8c2a1c',.8),b,loc=(0,0,.24),scale=(.17,.15,.2),wob=.03)
    for p,q in(((-.13,-.13,.5),(.0,-.17,.62)),((0,-.17,.62),(-.08,-.16,.76)),((-.08,-.16,.76),(.05,-.12,.92))): tube([p,q],[.022,.018],F,b,res=3)
    for a in range(4): t=a*1.57+.5; tube([(.17*math.cos(t),.15*math.sin(t),.3),(.24*math.cos(t),.2*math.sin(t),.38)],[.045,.006],bone(),b,res=3)
    cyl((0,0,.04),.06,.06,.22,leath(),b); sph((0,0,.03),(.09,.09,.08),go(),b)
    for x,z,h,m in((-.25,.72,.32,F),(.27,.78,.28,mat('#ffb52e',emit=1.1)),(-.17,1.0,.24,mat('#ffb52e',emit=1.1))): tube([(x,.02,z),(x*1.15,.02,z+h*.4),(x*.95,.02,z+h)],[.05,.045,.003],m,b,res=4)
    return r
# ----------------------------------------------------------------- armures : posées sur un porte-manteau, pour qu'on lise « vêtement »
def portant(b,h=.92):
    w=mat('#7a5434',.85); cyl((0,.02,0),.24,.2,.07,w,b,wob=.02); tube([(0,.03,.05),(0,.03,h+.12)],[.045,.04],w,b); sph((0,.03,h+.17),(.085,.085,.1),w,b,seg=16)
def cuirasse():
    r=base('o'); b=r.body; portant(b); S=mat('#b4bcc8',.42,.45); K=mat('#7d8696',.5,.4)
    lathe([(.0005,-.02),(.74,0),(.9,.2),(1.02,.55),(.9,.88),(.5,1.02),(.0005,1.0)],S,b,loc=(0,0,.3),scale=(.33,.24,.6),wob=.012)
    lathe([(1.,0),(1.12,.3),(.96,.6)],K,b,loc=(0,0,.22),scale=(.27,.21,.2)); torus((0,0,.36),.29,.035,leath(),b,scale=(1,.76,1)); box((0,-.235,.36),(.13,.05,.11),go(),b,bevel=.02)
    for q in(-1,1):
        lathe([(1.05,-.35),(1.1,-.05),(.85,.5),(.4,.8),(.0005,.88)],S,b,scale=(.19,.19,.18),loc=(q*.36,0,.78),rot=(0,q*24,0)); torus((q*.385,0,.72),.195,.02,go(),b,rot=(0,q*24,0))
    poly([(-.13,.1),(0,.13),(.13,.1),(.1,-.05),(0,-.15),(-.1,-.05)],.05,go(),b,loc=(0,-.262,.63),rot=(-5,0,0),bevel=.02)
    torus((0,0,.915),.17,.035,go(),b,scale=(1,.8,1)); return r
def ecailles():
    r=base('o'); b=r.body; portant(b); A=[mat('#c23a1c',.5),mat('#e0601e',.5),mat('#8f2416',.55)]
    lathe([(1.2,0),(1.05,.35),(.8,.75),(.42,1.)],mat('#5a1a12',.8),b,loc=(0,.02,.16),scale=(.34,.26,.76))
    for j in range(6):
        z=.2+j*.118; k=1-(j/6.)**1.6*.56; n=max(7,int(15*k))
        for i in range(n):
            a=2*math.pi*(i+.5*(j%2))/n; c,s=math.cos(a),math.sin(a); sph((.41*k*c,.02+.315*k*s,z),(.098,.04,.115),A[(i+j*2)%3],b,rot=(-14,0,math.degrees(a)+90),seg=10)
    for i in range(9): a=2*math.pi*i/9; tube([(.17*math.cos(a),.02+.14*math.sin(a),.86),(.22*math.cos(a),.02+.18*math.sin(a),.97)],[.05,.006],bone(),b,res=3)
    sph((0,-.17,.84),(.075,.05,.075),mat('#ffb52e',.4,emit=1.),b,seg=14); return r
def noye():
    r=base('o'); b=r.body; B=mat('#2f62a8',.55); C=mat('#e8d9b0',.8); W=mat('#7fd8ff',.3,emit=.4)
    for q in(-1,1):
        e=empty('b',b,(q*.21,0,0),(0,0,q*-16)); lathe([(.0005,0),(.9,0),(.95,.2),(.8,.55),(1.05,1.),(.9,1.),(.0005,.9)],B,e,loc=(0,.06,.08),scale=(.17,.17,.66),wob=.015)
        sph((0,-.13,.13),(.165,.24,.14),B,e); box((0,-.06,.03),(.33,.56,.08),mat('#3a2a22',.9),e,bevel=.03,sub=1); torus((0,.06,.71),.175,.05,C,e)
        poly([(0,-.12),(.2,.02),(.26,.2),(.12,.12),(.1,.24),(-.02,.14)],.05,W,e,loc=(q*.14,.08,.42),rot=(0,0,0 if q>0 else 180),bevel=.015)   # nageoires
        oeil(e,-.07,-.33,.17,.045); oeil(e,.07,-.33,.17,.045)
        tube([(-.05,-.365,.08),(0,-.375,.065),(.05,-.365,.08)],[.01,.014,.01],void(),e,res=2)
    return r
def robe_orage():
    r=base('o'); b=r.body; portant(b); V=mat('#4a3a92',.9); V2=mat('#6c58c0',.85); J=mat('#ffd02a',.5,emit=.7)
    lathe([(.0005,.02),(1.,.0),(1.04,.06),(.72,.5),(.58,.8),(.4,1.),(.0005,1.02)],V,b,loc=(0,.01,.1),scale=(.4,.31,.82),wob=.03); torus((0,.01,.14),.41,.035,J,b,scale=(1,.78,1))
    for q in(-1,1): lathe([(.0005,0),(1.,0),(.6,.7),(.45,1.),(.0005,1.)],V2,b,loc=(q*.47,-.03,.42),rot=(0,q*-28,0),scale=(.15,.14,.44),wob=.02); torus((q*.465,-.03,.43),.145,.026,J,b,rot=(0,q*-28,0))
    torus((0,.01,.93),.19,.06,V2,b,scale=(1,.85,1)); eclair(b,(0,-.26,.52),.24,J,.07,(-14,0,0)); torus((0,.0,.68),.235,.026,go(),b,scale=(1,.8,1)); return r
# ----------------------------------------------------------------- reliques
def relique_tentacules():
    r=base('o'); b=r.body; J=mat('#3f6f7c',.6); P=mat('#7a4096',.5); V=mat('#e6a0c4',.5)
    lathe([(.0005,0),(.7,0),(1.,.4),(.85,.8),(.6,.95),(.72,1.05),(.0005,1.0)],J,b,scale=(.31,.31,.5),wob=.02); torus((0,0,.5),.215,.04,go(),b); torus((0,0,.2),.31,.02,go(),b)
    for k,(a,h,l) in enumerate(((-90,.62,.2),(30,.44,.3),(150,.5,.28))):
        c,s=math.cos(math.radians(a)),math.sin(math.radians(a)); p=[(.07*c,.07*s,.46),(.13*c,.13*s,.46+h*.4),(l*.6*c-.1*s,l*.6*s+.1*c,.46+h*.8),(l*1.2*c,l*1.2*s,.46+h),(l*1.35*c+.06*s,l*1.35*s-.06*c,.46+h*.78)]
        tube(p,[.1,.085,.065,.045,.012],P,b,res=6)
        for i,t in enumerate((1,2,3)): x,y,z=p[t]; sph((x+.05*c,y-.075+.03*i,z-.02),(.034-.006*i,.024,.034-.006*i),V,b,seg=10)
    oeil(b,0,-.29,.24,.085,'#ffe27a',.6); return r
def relique_souffle():
    r=base('o'); b=r.body; E=mat('#a83220',.55); E2=mat('#d85a2a',.55); F=mat('#ff6a14',emit=1.); Y=mat('#ffc84a',emit=1.2)
    sph((0,.05,.42),(.3,.32,.27),E,b,wob=.02); sph((0,-.26,.45),(.2,.26,.12),E,b); 
    for q in(-1,1):
        tube([(q*.17,.12,.6),(q*.3,.2,.8),(q*.27,.12,1.02)],[.075,.055,.008],bone(),b); sph((q*.17,-.13,.6),(.085,.09,.085),mat('#ffe27a',.4,emit=.7),b,seg=16); sph((q*.17,-.21,.6),(.018,.02,.06),void(),b,seg=8); tube([(q*.27,-.1,.7),(q*.09,-.2,.665)],[.04,.045],E2,b,res=3); sph((q*.08,-.5,.5),(.05,.04,.045),E2,b,seg=10)
        for i in range(3): lathe([(1.,0),(.0005,-1.)],bone(),b,seg=8,loc=(q*(.09+.03*i),-.42+.09*i,.38),scale=(.028,.028,.075))
    sph((0,-.2,.2),(.17,.24,.07),E2,b,rot=(16,0,0))
    for x,z,l,w,m in((0,.27,.5,.12,F),(-.13,.25,.36,.085,F),(.13,.25,.36,.085,F),(.05,.33,.36,.06,Y),(-.06,.31,.42,.06,Y)): tube([(x*.4,-.2,.3),(x*.8,-.2-l*.5,z-.02),(x*1.1,-.2-l*.8,z+.05),(x*1.5,-.2-l,z+.2)],[w*.8,w,w*.6,.004],m,b,res=5,wob=.015)
    for i in range(3): lathe([(1.,0),(.0005,1.)],E2,b,seg=8,loc=(0,.08+i*.1,.67-i*.06),rot=(-18*i,0,0),scale=(.05,.05,.15))
    return r
def relique_glas():
    r=base('o'); b=r.body; C=mat('#4f9ccc',.42,.2); W=mat('#e4f8ff',.4,emit=.4); w=mat('#6a5a52',.85)
    lathe([(1.12,0),(1.02,.1),(.78,.35),(.68,.7),(.42,.95),(.0005,1.)],C,b,loc=(0,0,.24),scale=(.33,.33,.58),wob=.012); shell([(1.1*.33,.24),(.3,.32)],C,b,th=.05); torus((0,0,.27),.36,.035,W,b); torus((0,0,.56),.245,.02,go(),b)
    sph((0,0,.2),(.09,.09,.1),go(),b,seg=14); box((0,0,.88),(.5,.13,.12),w,b,bevel=.03,wob=.02); torus((0,0,1.),.08,.026,go(),b,rot=(90,0,0))
    for x,l in((-.21,.2),(-.08,.12),(.1,.18),(.22,.13)): lathe([(.0005,-1),(.45,-.4),(1.,0),(.0005,.1)],W,b,seg=8,loc=(x,-.06,.83),scale=(.032,.032,l))
    for i in range(3): tube([(-.12*math.cos(i*1.047),-.285,.46-.12*math.sin(i*1.047)),(.12*math.cos(i*1.047),-.285,.46+.12*math.sin(i*1.047))],[.022,.022],W,b,res=3)
    return r
def relique_tonnerre():
    r=base('o'); b=r.body; J=mat('#ffd02a',.5,emit=.75); W=mat('#fff6c8',.5,emit=1.15)
    lathe([(.0005,0),(1.,0),(.9,.25),(.4,.5),(.5,1.),(.0005,1.)],go(),b,scale=(.26,.26,.24),wob=.01); sph((0,0,.58),(.32,.32,.32),mat('#6a48c8',.35,emit=.2),b,wob=.01)
    for i in range(3): t=math.radians(-30+i*120); c,s=math.cos(t),math.sin(t); tube([(.1*c,.1*s,.2),(.34*c,.34*s,.34),(.36*c,.36*s,.56),(.27*c,.27*s,.7)],[.045,.045,.035,.012],go(),b)
    for a in(0,120,240): t=math.radians(a-90); c,s=math.cos(t),math.sin(t); eclair(b,(.315*c,.315*s,.6),.2,W,.05,(0,0,a))
    for x,q,h in((-.15,-24,.2),(0,0,.27),(.15,24,.2)): eclair(b,(x*1.25,0,.86+h*.42),h,J,.08,(0,q,0))
    return r
ARMES=['lame_orage','eclat_nord','lame_venin','eventail_cimes','trident','croc_vorgath']; ARMURES=['cuirasse','ecailles','noye','robe_orage']; RELIQUES=['relique_tentacules','relique_souffle','relique_glas','relique_tonnerre']
# ----------------------------------------------------------------- vie, essence, socle
def butin_vie():
    r=base('v'); pts=[]
    for i in range(36): t=2*math.pi*i/36; pts.append((16*math.sin(t)**3/17,(13*math.cos(t)-5*math.cos(2*t)-2*math.cos(3*t)-math.cos(4*t)+2)/17))
    poly(pts,.55,mat('#e0303a',.4,emit=.4),r.body,scale=.27,bevel=.2); sph((-.12,-.075,.1),(.055,.03,.04),mat('#ffd0cc',.4,emit=.8),r.body,rot=(0,-35,0),seg=12); return r
def butin_essence():
    r=base('e'); lathe([(.0005,-1),(.62,-.86),(.98,-.35),(.86,.15),(.42,.72),(.0005,1.3)],mat('#2f7af0',.35,emit=.4),r.body,scale=(.21,.21,.24)); sph((-.09,-.16,-.02),(.035,.03,.075),mat('#d8f0ff',.4,emit=.9),r.body,rot=(0,-14,0),seg=12); return r
def butin_socle():
    """anneau de perles de pâte, blanc : le jeu lui donne la couleur de l'objet"""
    r=base('s'); m=mat('#ffffff',.6,emit=.3,wear=0)
    torus((0,0,.02),.78,.032,m,r.body,wob=.015)
    for i in range(6): a=2*math.pi*i/6; sph((.78*math.cos(a),.78*math.sin(a),.03),(.085,.085,.05),m,r.body,seg=14)
    return r
# ----------------------------------------------------------------- le coffre
def coffre():
    r=base('coffre'); b=r.body; R.seed(41); P=['#96582f','#7d4526','#8a4e2a']; F=mat('#4b4a5c',.5,.4); G=go(); L,D_,H=1.5,.94,.62
    for q in(-1,1):
        for k in range(3): box((0,q*(D_/2-.04),.14+k*.19),(L-.06,.1,.18),mat(P[(k+(q>0))%3],.85,scale=3),b,rot=(0,R.uniform(-.8,.8),0),bevel=.03,wob=.025)
        for k in range(3): box((q*(L/2-.06),0,.14+k*.19),(.1,D_-.1,.18),mat(P[(k+1)%3],.85,scale=3),b,bevel=.03,wob=.025)
    box((0,0,.08),(L-.1,D_-.1,.08),mat(P[1],.9),b)
    for x in(-.52,.52): box((x,-D_/2-.01,.33),(.17,.07,.62),F,b,bevel=.025,wob=.01); box((x,D_/2+.01,.33),(.17,.07,.62),F,b,bevel=.025); [sph((x,-D_/2-.05,z),(.035,.025,.035),G,b,seg=10) for z in(.14,.34,.54)]
    for x in(-1,1):
        for y in(-1,1): box((x*(L/2-.05),y*(D_/2-.05),.1),(.2,.2,.2),F,b,bevel=.04,wob=.02); sph((x*(L/2-.03),y*(D_/2-.03),.03),(.1,.1,.06),G,b,seg=12)
        torus((x*(L/2+.03),0,.38),.13,.032,G,b,rot=(0,90,0)); box((x*(L/2),0,.5),(.07,.14,.09),F,b,bevel=.02)
    for q in(-1,1): box((0,q*(D_/2-.02),H+.02),(L+.02,.1,.07),G,b,bevel=.025,wob=.012); box((q*(L/2-.03),0,H+.02),(.1,D_,.07),G,b,bevel=.025,wob=.012)
    # l'intérieur : de l'or jusqu'au bord, une couronne, et un canard qui n'a rien à faire là
    g=mat('#e0a52c',.4,emit=.12); lathe([(1.,0),(.96,.35),(.6,.8),(.0005,1.)],g,b,loc=(0,0,.34),scale=(.64,.37,.36),wob=.07)
    for i in range(44): x,y=R.uniform(-.56,.56),R.uniform(-.3,.3); z=.35+.36*max(0,1-(x/.72)**2-(y/.42)**2)**.6+.02; cyl((x,y,z),.075,.075,.028,g,b,rot=(R.uniform(-35,35),R.uniform(-35,35),0),seg=10,bevel=0,smooth=False)
    sph((-.36,-.18,.62),(.075,.075,.085),mat('#d02a3c',.3,emit=.4),b,seg=8); sph((.44,-.14,.6),(.07,.07,.08),mat('#2ac0a0',.3,emit=.4),b,seg=8); sph((-.12,-.28,.61),(.06,.06,.07),mat('#6a5cf0',.3,emit=.4),b,seg=8)
    Y=mat('#ffd21e',.5,emit=.1); O=mat('#f07a1a',.5); d=empty('canard',b,(.16,-.02,.74),(0,0,-18),1.1); sph((0,.03,.04),(.13,.16,.1),Y,d); sph((0,-.07,.17),(.09,.09,.09),Y,d); sph((0,-.165,.155),(.05,.05,.02),O,d,seg=10); tube([(0,.15,.07),(0,.22,.14)],[.05,.008],Y,d); oeil(d,-.04,-.14,.2,.022); oeil(d,.04,-.14,.2,.022)
    # couvercle : charnière à l'arrière
    c=empty('couvercle',b,(0,D_/2-.03,H+.05)); r['couvercle']=c; oy=-(D_/2-.03); n=7
    for i in range(n):
        a=math.pi*(i+.5)/n; box((0,oy-math.cos(a)*.42,.02+math.sin(a)*.36),(L-.04,.215,.1),mat(P[i%3],.85,scale=3),c,rot=(90-math.degrees(a),0,0),bevel=.03,wob=.025)
    for q in(-1,1): poly([(-math.cos(math.pi*i/12)*.42,.02+math.sin(math.pi*i/12)*.36) for i in range(13)],.08,mat(P[1],.85),c,loc=(q*(L/2-.07),oy,0),rot=(0,0,90),bevel=.02)
    lathe([(1.,0),(.9,.5),(.0005,1.)],mat('#7c2630',.95),c,loc=(0,oy,0),scale=(.62,.37,.27))
    for x in(-.52,.52): tube([(x,oy-math.cos(math.pi*i/8)*.485,.0+math.sin(math.pi*i/8)*.425) for i in range(9)],.062,F,c,res=2); [sph((x,oy-math.cos(a)*.54,.0+math.sin(a)*.48),(.035,.035,.03),G,c,seg=10) for a in(.35,.95,1.57)]
    for q in(-1,1): box((0,oy+q*.43,.02),(L+.03,.1,.08),G,c,bevel=.025,wob=.012)
    # serrure : un crâne en or qui dort
    s=skull(c,mat('#dba83a',.4),(0,oy-.5,.0),(-6,0,0),.62,0); return r
# ----------------------------------------------------------------- décor
def relais():
    """relais de foudre : socle, bobine de cuivre, griffe de fer et bille d'orage. La bille est à 2 m, comme le point du jeu"""
    r=base('r'); b=r.body; R.seed(51); F=mat('#565468',.5,.4); C=mat('#c8743a',.45,.3); W=mat('#eafaff',.4,emit=1.2)
    box((0,0,.12),(.86,.86,.24),mat(DE.SC[2],.9),b,bevel=.06,wob=.05); cyl((0,0,.24),.33,.27,.2,mat(DE.SC[0],.9),b,wob=.04); cyl((0,0,.42),.15,.13,1.05,F,b)
    pts=[(.2*math.cos(i*.7),.2*math.sin(i*.7),.5+i*.0138) for i in range(64)]; tube(pts,.034,C,b,res=2)
    for z in(.47,1.42): torus((0,0,z),.2,.05,F,b)
    for i in range(4): t=math.radians(45+i*90); c,s=math.cos(t),math.sin(t); tube([(.1*c,.1*s,1.42),(.32*c,.32*s,1.56),(.38*c,.38*s,1.82),(.26*c,.26*s,2.06)],[.06,.055,.045,.012],F,b)
    sph((0,0,1.86),(.25,.25,.25),mat('#2f9be8',.35,emit=.42),b)
    for a in(-60,0,75,180): t=math.radians(a-90); c,s=math.cos(t),math.sin(t); tube([(.18*c-.05*s,.18*s+.05*c,2.03),(.245*c,.245*s,1.93),(.25*c-.06*s,.25*s+.06*c,1.86),(.235*c+.04*s,.235*s-.04*c,1.72)],[.006,.024,.024,.006],W,b,res=2)
    return r
def houle(x,y):
    """hauteur de l'eau, en mètres : elle se répète tous les 2 m, les 4 carreaux de 1 m se raccordent"""
    u,v=math.pi*x,math.pi*y; return .021*math.sin(u+1.5*math.sin(v))+.015*math.sin(2*v+1.2*math.sin(u+.8))+.009*math.sin(3*u-2*v+.6)
def eau():
    """eau_<i><j> : carreau dont le coin est à (i, j) mètres dans le repère d'Unreal. Creux sombres, crêtes claires"""
    import export_ue as X
    n=8; c0,c1=lin('#123f4a'),lin('#2c7f82'); N=[];man=[]
    for i in(0,1):
        for j in(0,1):
            P=[];Q=[];U=[];C=[];I=[]
            for p in range(n+1):
                for q in range(n+1):
                    x,y=i+p/n,j+q/n; h=houle(x,y); d=.01; k=max(0,min(1,(h+.03)/.065))**1.3; g=Vector((-(houle(x+d,y)-h)/d,1,-(houle(x,y+d)-h)/d)).normalized()
                    P.append((p/n-.5,h,q/n-.5)); Q.append(tuple(g)); U.append((x*2,y*2)); C.append(tuple(a+(b-a)*k for a,b in zip(c0,c1))+(.01+.02*k,))
            for p in range(n):
                for q in range(n): a=p*(n+1)+q; b=a+n+1; I+=[a,a+1,b,b,a+1,b+1]
            N.append((f'eau_{i}{j}',None,Vector(),(P,Q,U,C,I))); man.append({'nom':f'eau_{i}{j}','parent':None,'pivot_parent_m':[0.,0.,0.],'pivot_monde_m':[0.,0.,0.],'triangles':len(I)//3,'visible_au_depart':True})
    X.glb(X.OUT+'decor/eau.glb',N); return {'fichier':'decor/eau.glb','triangles_affiches':n*n*8,'hauteur_totale_m':.06,'objets':man}
def ecume():
    """crêtes claires posées sur l'eau : le jeu les fait dériver"""
    r=base('e'); m=mat('#a8e4da',.5,emit=.14)
    for x,y,l,a,w in((-.16,.1,.36,12,.035),(.2,-.16,.26,-8,.028),(.1,.27,.17,30,.022)):
        c,s=math.cos(math.radians(a)),math.sin(math.radians(a)); tube([(x+(u*l)*c-(.09*(1-4*u*u))*s,y+(u*l)*s+(.09*(1-4*u*u))*c,.03) for u in(-.5,-.25,0,.25,.5)],[.004,w*.8,w,w*.8,.004],m,r.body,res=3,scale=(1,1,.8))
    return r
# ----------------------------------------------------------------- objets des quêtes
def quete_pioche():
    """la pioche du mineur, posée debout sur son manche ; couleurs unies, grandes formes rondes (style BD)"""
    r=base('o'); b=r.body; M=mat('#a8683a',.8,wear=0); F=mat('#7f8ea3',.5,wear=0); C=mat('#c8382c',.8,wear=0)
    tube([(0,0,.05),(.02,0,.35),(-.01,0,.7),(0,0,1.06)],[.075,.06,.062,.072],M,b,res=5)
    tube([(-.56,0,.68),(-.4,0,.84),(-.18,0,.93),(0,0,.95),(.18,0,.93),(.4,0,.84),(.56,0,.68)],[.012,.066,.1,.118,.1,.066,.012],F,b,res=6)
    torus((0,0,.8),.075,.032,C,b); torus((0,0,.86),.078,.032,C,b)
    return r
def quete_croix():
    """le X des quêtes du téléphone : deux planches rouges mal clouées, à plat sur un peu de terre remuée"""
    r=base('o'); b=r.body; R=mat('#c8382c',.8,wear=0); T=mat('#a8623a',.9,wear=0); F=mat('#7f8ea3',.5,wear=0)
    for x,y,s in((-.34,.1,.17),(.3,-.16,.19),(.06,.34,.15),(-.1,-.3,.16),(0,0,.24)): sph((x,y,0),(s,s*.9,.05),T,b)
    for a,z in((43,.075),(-50,.115)):
        c,s=math.cos(math.radians(a)),math.sin(math.radians(a))
        tube([(u*c,u*s,(z+.012*math.sin(9*u))/.4) for u in(-.6,-.55,-.2,.2,.55,.6)],[.06,.1,.092,.096,.1,.06],R,b,res=4,scale=(1,1,.4))
    sph((0,0,.16),(.035,.035,.02),F,b)
    return r
BUT={'butin_'+n:(globals()[n],2600) for n in ARMES+ARMURES+RELIQUES}
BUT.update(butin_ecailles=(ecailles,3600),butin_vie=(butin_vie,600),butin_essence=(butin_essence,420),butin_socle=(butin_socle,900),coffre=(coffre,8000),relais=(relais,2800),champignons=(DE.champignons,1500),bouche=(DE.bouche,1700),fontaine=(DE.fontaine,3800),quete_pioche=(quete_pioche,1500),quete_croix=(quete_croix,1200),ecume=(ecume,200),eau=(eau,0))
def exporte(n):
    import export_ue as X
    f,b=BUT[n]
    if n=='eau': return f()
    X.TACHE=5.5; e=X.export(n,f,None,b,'decor' if n in('relais','champignons','ecume','bouche','fontaine') else 'butin'); return e
if __name__=='__main__':
    import json,export_ue as X
    noms=sys.argv[1].split(',') if len(sys.argv)>1 else list(BUT)
    neuf={}
    for n in noms: e=exporte(n); neuf[e['fichier']]=e; print('OK',n,e['triangles_affiches'],e['hauteur_totale_m'])
    p=X.OUT+'manifest.json'; m=json.load(open(p,encoding='utf-8'))
    m['fichiers']=[neuf.pop(x['fichier'],x) for x in m['fichiers']]+list(neuf.values()); json.dump(m,open(p,'w',encoding='utf-8'),ensure_ascii=False,indent=1)
