"""Meubles et curiosités propres à chaque étage, un détail ridicule par objet.
v=0 : premier essai, v=1 : version gardée (celle du jeu). Les deux restent pour pouvoir comparer."""
from chars import *
SC=['#4c5557','#424c50','#575a58','#3b464c']  # pierres, comme decor.py
ROUILLE='#8a4a2c'; SLIME='#6ad03a'; BRAISE='#ff5a14'; LIVRES=['#7a2a30','#2f5a6a','#6a5a2a','#4a3468','#3f6a3a','#a8642a']
def base(n): r=rig(n,(0,0,0),0); return r
def _yeux(b,x,y,z,s=.05,c='#ffd84a',e=.09):
    for q in(-1,1): sph((x+q*e,y,z),(s,s*.6,s*1.2),mat(c,emit=1.),b,seg=10); sph((x+q*e*.9,y-s*.5,z),(s*.35,s*.3,s*.6),void(),b,seg=8)
def barque(v=1):
    r=base('b'); b=r.body; n=10; V=[];F=[]
    for i in range(n+1):
        u=i/n*2-1; w=.52*(1-abs(u)**2.6)+.015; h=.42+.22*abs(u)**2
        for (k,z) in((-1,h),(-.8,.12),(0,0),(.8,.12),(1,h)): V.append((k*w,u*1.25,z))
    for i in range(n):
        for j in range(4): a=i*5+j; F.append((a,a+1,a+6,a+5))
    o=mesh(V,F); q=o.modifiers.new('t','SOLIDIFY'); q.thickness=.07; q.offset=0; link(o,mat(WOOD,.85),b)
    for y in(-.45,.45): box((0,y,.32),(.86,.2,.05),mat('#6a4a2c',.85),b,bevel=.015)
    if v==0: tube([(-.75,-.3,.25),(.9,.5,.62)],.03,wood(),b)
    else:
        e=empty('s',b,(0,.42,.36),(0,0,12)); skull(e,bone(),(0,-.02,.5),(-10,0,0),.72,16); tube([(0,.02,0),(0,.05,.28)],[.13,.1],bone(),e) # un marin très patient
        lathe([(.3,0),(.27,.05),(.17,.1),(.15,.24),(.0005,.27)],mat('#c8a24a',.9),e,seg=16,loc=(0,0,.74),rot=(-8,6,0))
        tube([(.2,-.1,.2),(.5,-.5,.6),(.72,-1.,.95)],.018,wood(),e); tube([(.72,-1.,.95),(.74,-1.05,.1)],.006,bone(),e)
    return r
def cercueil(v=1):
    r=base('c'); b=r.body; e=empty('c',b,(0,.12,0),(-9,0,3)); P=[(-.28,0),(.28,0),(.5,1.45),(.27,2.0),(-.27,2.0),(-.5,1.45)]; w=mat('#5a3a26',.85)
    poly(P,.4,w,e,bevel=.03); poly([(x*.82,.07+z*.93) for x,z in P],.06,void(),e,loc=(0,-.2,0),bevel=0)
    skull(e,bone(),(0,-.26,1.52),(-6,0,10),.7,12)
    if v==0: box((.0,-.27,.8),(.5,.06,.1),bone(),e,bevel=.02)
    else:
        l=empty('l',e,(.52,-.18,0),(0,0,-62)); poly([(x+.5,z) for x,z in P],.07,w,l,bevel=.02); box((.5,-.05,1.25),(.09,.04,.7),mat(GOLD,.5),l,bevel=.01); box((.5,-.05,1.38),(.4,.04,.09),mat(GOLD,.5),l,bevel=.01)
        tube([(-.2,-.25,1.1),(-.48,-.42,1.15),(-.5,-.5,1.5)],[.05,.035,.03],bone(),e) # il fait coucou
        for i in range(4): tube([(-.5,-.5,1.5),(-.6+i*.065,-.52,1.7)],[.028,.018],bone(),e,res=2)
        for i in range(3): tube([(-.17,-.24,.95-i*.13),(0,-.31,.92-i*.13),(.17,-.24,.95-i*.13)],.03,bone(),e,res=2)
    return r
def statue(v=1):
    r=base('s'); b=r.body; m=mat('#8d9196',.9); box((0,0,.2),(.85,.85,.4),mat(SC[2],.9),b,bevel=.05,wob=.03)
    lathe([(.36,0),(.33,.3),(.24,.75),(.2,.95),(.0005,1.0)],m,b,loc=(0,0,.4),wob=.03); shell([(.27,.0),(.29,.2),(.2,.42),(.0005,.52)],m,b,loc=(0,.0,1.24),arc=(-60,240),th=.05); sph((0,-.02,1.42),(.18,.18,.2),void(),b,seg=16)
    for q in(-1,1): tube([(q*.23,0,1.18),(q*.26,-.2,.98),(q*.03,-.3,1.08)],[.08,.075,.05],m,b)
    if v: 
        lathe([(.27,0),(.29,.2),(.27,.24),(.0005,.25)],mat('#b8b4ac',.4),b,seg=18,loc=(0,0,1.62),rot=(-8,10,0)); tube([(.27,0,1.76),(.62,-.05,1.82)],.03,mat('#b8b4ac',.4),b); _yeux(b,0,-.18,1.44,.035,'#8fd8ff',.07) # casserole
    return r
def chandelier(v=1):
    r=base('c'); b=r.body; i_=diron(); lathe([(.32,0),(.28,.05),(.06,.12)],i_,b,seg=16); tube([(0,0,.05),(0,0,1.35)],.045,i_,b); n=3 if v==0 else 5
    for k in range(n):
        a=2*math.pi*k/n+.3; d=.38; x,y=d*math.cos(a),d*math.sin(a); z=1.25+(.12 if k%2 and v else 0); tube([(0,0,.95),(x*.6,y*.6,.88),(x,y,z-.1)],.028,i_,b,res=3); lathe([(.0005,0),(.1,.02),(.11,.05)],i_,b,seg=12,loc=(x,y,z-.1)); h=.16+.08*(k%3); cyl((x,y,z-.06),.05,.045,h,mat('#e4d3a4',.5),b,seg=12); lathe([(.0005,-.5),(.6,-.2),(.5,.2),(.0005,1)],mat('#ff9a2a',emit=1.25),b,loc=(x,y,z+h),scale=(.035,.035,.085),seg=10)
    if v: skull(b,bone(),(0,0,1.5),(-10,0,0),.5)
    return r
def ratelier(v=1):
    r=base('r'); b=r.body; w=wood()
    for q in(-1,1): box((q*.7,.0,.65),(.12,.14,1.3),w,b,rot=(-8,0,0),bevel=.02)
    for z in(.45,1.05): box((0,-.03-z*.07,z),(1.6,.1,.1),w,b,bevel=.02)
    s=mat('#c8ccd0',.35); tube([(-.5,-.3,.05),(-.45,-.1,1.5)],.03,w,b); poly([(-.1,0),(.1,0),(0,.38)],.04,s,b,loc=(-.45,-.08,1.5)) # lance
    box((-.12,-.17,.75),(.13,.04,.95),s,b,rot=(-8,0,3),bevel=.015); box((-.1,-.09,1.25),(.38,.07,.07),mat(GOLD,.5),b,bevel=.02); tube([(-.1,-.09,1.25),(-.08,-.06,1.48)],.032,leath(),b)
    if v==0: box((.35,-.17,.8),(.5,.06,.4),s,b,bevel=.03)
    else:
        tube([(.2,-.25,.1),(.24,-.08,1.3)],.025,w,b); sph((.24,-.1,1.42),(.14,.1,.15),s,b,seg=14); cyl((.52,-.2,.86),.27,.27,.05,s,b,rot=(82,0,0),seg=20); tube([(.52,-.17,1.1),(.52,-.13,1.5)],.028,leath(),b) # une louche et une poêle
        e=empty('p',b,(.52,-.26,.86)); sph((0,0,0),(.12,.02,.11),mat('#f4efe0',.5),e,seg=14); sph((0,-.02,0),(.045,.025,.045),mat('#ffb52e',.5),e,seg=10)
    return r
def wagonnet(v=1):
    r=base('w'); b=r.body; m=mat('#7a5a48',.7); i_=diron()
    box((0,0,.55),(.85,1.25,.55),m,b,taper=1.25,bevel=.04,wob=.02); box((0,0,.84),(.95,1.42,.05),i_,b,bevel=.015)
    for x in(-.42,.42):
        for y in(-.4,.4): cyl((x-.04,y,.2),.2,.2,.08,i_,b,rot=(0,90,0),seg=16); sph((x*1.12,y,.2),(.03,.05,.05),mat(GOLD,.5),b,seg=8)
    R.seed(38)
    for i in range(9 if v else 6): sph((R.uniform(-.32,.32),R.uniform(-.5,.5),.88+.1*R.random()),(.17,.17,.14),mat(BRAISE,emit=.9) if i%3==0 else mat('#2a2422',.95),b,seg=10,wob=.05)
    if v:
        for x in(-.33,.33): box((x,0,.02),(.07,2.1,.05),i_,b,bevel=0)
        for y in(-.8,-.27,.27,.8): box((0,y,.0),(1.05,.16,.05),wood(),b,bevel=.01)
        cyl((.1,.3,.95),.18,.2,.13,mat('#d8a02a',.5),b,seg=16,rot=(12,-10,0)); sph((.12,.12,1.05),(.07,.05,.07),mat('#ffe9a8',emit=1.),b,seg=10) # casque de mineur oublié
    return r
def bibliotheque(v=1):
    r=base('b'); b=r.body; w=mat('#6a4428',.85); R.seed(39); H_=2.05
    for q in(-1,1): box((q*.9,0,H_/2),(.1,.46,H_),w,b,bevel=.02)
    box((0,.2,H_/2),(1.8,.05,H_),mat('#3a2618',.9),b,bevel=0)
    for k in range(5): box((0,0,.06+k*.49),(1.9,.48,.08),w,b,bevel=.015)
    for k in range(4):
        x=-.8; z=.1+k*.49
        while x<.72:
            t=R.uniform(.07,.14); h=R.uniform(.27,.38)
            if R.random()<(.16 if v else .08): x+=t*1.4; continue
            box((x+t/2,-.03,z+h/2),(t*.94,.32,h),mat(R.choice(LIVRES),.8),b,rot=(0,R.choice([0,0,0,9]),0),bevel=.01); x+=t+.01
    if v:
        skull(b,bone(),(.5,-.08,H_+.2),(-8,0,-14),.55); box((-.45,-.02,H_+.06),(.42,.32,.09),mat(LIVRES[0],.8),b,rot=(0,0,12),bevel=.01); box((-.42,-.02,H_+.15),(.36,.28,.08),mat(LIVRES[1],.8),b,rot=(0,0,-10),bevel=.01)
        _yeux(b,.05,-.14,.1+2*.49+.16,.034,'#ffd84a',.06); box((-.35,-.42,.06),(.34,.26,.08),mat(LIVRES[3],.8),b,rot=(0,0,30),bevel=.01) # quelque chose vit entre les livres
    return r
def fauteuil(v=1):
    r=base('f'); b=r.body; m=mat('#7c2438' if v==0 else '#8a2a3c',.95); g=mat(GOLD,.5)
    box((0,0,.38),(.8,.75,.3),m,b,bevel=.09,wob=.03); box((0,.34,.85),(.86,.2,1.1),m,b,bevel=.09,wob=.03,rot=(-8,0,0))
    for q in(-1,1): box((q*.42,-.02,.55),(.18,.74,.4),m,b,bevel=.08,wob=.03); cyl((q*.34,-.28,0),.05,.06,.22,wood(),b,seg=10); sph((q*.42,-.4,.62),(.07,.03,.07),g,b,seg=10); sph((q*.4,.42,1.4),(.07,.07,.09),g,b,seg=10)
    if v:
        skull(b,bone(),(.02,.05,1.18),(-14,0,14),.68,20); tube([(0,.12,.5),(0,.14,.85)],[.12,.1],bone(),b) # il attend depuis longtemps
        for q in(-1,1): tube([(q*.1,.05,.8),(q*.36,.0,.82),(q*.42,-.3,.8)],.035,bone(),b,res=2); tube([(q*.1,-.05,.56),(q*.13,-.42,.55),(q*.13,-.45,.1)],.042,bone(),b,res=2); sph((q*.13,-.52,.06),(.07,.13,.06),bone(),b,seg=8)
        lathe([(.0005,0),(.09,.0),(.02,.03),(.02,.12),(.09,.2),(.08,.3)],g,b,loc=(.45,-.33,.84),seg=12)
    return r
def table(v=1):
    r=base('t'); b=r.body; w=mat('#6a4428',.85); box((0,0,.72),(1.0,2.0,.1),w,b,bevel=.02,wob=.02); R.seed(41)
    for x in(-.38,.38):
        for y in(-.82,.82): cyl((x,y,0),.07,.06,.7,w,b,seg=10)
    box((0,0,.775),(.5,2.06,.02),mat('#7c2438',.95),b,bevel=0); g=mat(GOLD,.5)
    lathe([(.0005,0),(.3,.02),(.36,.06)],mat('#c8ccd0',.35),b,loc=(0,-.1,.79),seg=18); sph((0,-.1,.92),(.2,.26,.15),mat('#b8682e',.6),b,seg=16)
    for q in(-1,1): tube([(q*.1,-.3,.92),(q*.13,-.5,.98)],.03,bone(),b,res=2); sph((q*.13,-.52,.98),(.045,.04,.045),bone(),b,seg=8)
    for x,y in((-.32,.5),(.32,.3),(.3,-.65)): lathe([(.0005,0),(.08,.0),(.02,.03),(.02,.12),(.08,.2),(.07,.28)],g,b,loc=(x,y,.77),seg=10)
    if v:
        for k,(x,y) in enumerate(((-.25,.75),(-.3,-.7))): cyl((x,y,.77),.05,.045,.16+.1*k,mat('#e4d3a4',.5),b,seg=10); lathe([(.0005,-.5),(.6,-.2),(.5,.2),(.0005,1)],mat('#ff9a2a',emit=1.25),b,loc=(x,y,.98+.1*k),scale=(.035,.035,.085),seg=10)
        e=empty('g',b,(.16,.62,.78)); poly([(0,0),(.4,0),(.4,.2),(0,.12)],.28,mat('#ffcf4a',.6),e,bevel=.02); _yeux(e,.2,-.17,.08,.03,'#ff5a3a',.055) # le fromage a mal tourné
    return r
def nid(v=1):
    r=base('n'); b=r.body; R.seed(42)
    for i in range(26 if v else 16):
        a=R.uniform(0,6.28); d=R.uniform(.72,.92); z=R.uniform(.05,.3); x,y=d*math.cos(a),d*math.sin(a); tx,ty=-math.sin(a),math.cos(a); l=R.uniform(.35,.6); q=R.uniform(-.12,.12)
        tube([(x-tx*l,y-ty*l,z-q),(x*1.08,y*1.08,z+.04),(x+tx*l,y+ty*l,z+q)],R.uniform(.035,.06),mat(R.choice([WOOD,'#5a3d26','#7a5a38']),.9),b,res=2)
    lathe([(.95,0),(.8,.12),(.0005,.06)],mat('#4a3626',.95),b,seg=20)
    for i,(x,y,s) in enumerate(((-.28,.12,1.),(.3,.2,.9),(.05,-.3,.95))):
        c=['#c8503a','#d8a05a','#7a3a6a'][i]; sph((x,y,.36*s),(.24*s,.24*s,.34*s),mat(c,.5),b,seg=16)
        for k in range(5): a=k*1.26+i; sph((x+.2*s*math.cos(a),y+.2*s*math.sin(a),.36*s+.12*math.sin(k*2.3)),(.05,.05,.05),mat('#f0d8a8',.6),b,seg=8)
    if v:
        e=empty('p',b,(.05,-.3,.62),(-12,0,8)); m=mat('#c8402a',.7); sph((0,0,.08),(.17,.17,.16),m,e,seg=16); _yeux(e,0,-.14,.13,.05,'#ffd84a',.075); lathe([(.25,0),(.2,.1),(.0005,.16)],mat('#7a3a6a',.5),e,loc=(0,.03,.17),rot=(8,12,0),seg=9,smooth=False) # il vient d'éclore, chapeau compris
        for q in(-1,1): sph((q*.05,-.18,.04),(.015,.015,.012),void(),e,seg=6)
    return r
def slime(): return mat('#4f9a2c',.25,emit=.16)
def flaque(b,x,y,s,z=.02):
    for dx,dy,k in((0,0,1.),(.32,.1,.55),(-.26,.18,.6),(.05,-.3,.5)): sph((x+dx*s*1.6,y+dy*s*1.6,z),(.36*s*k+.05,.3*s*k+.05,.055),slime(),b,seg=16)
    for dx,dy,k in((.08,-.05,.07),(-.15,.08,.05),(.3,.14,.045)): sph((x+dx*s,y+dy*s,z+.05),(k,k,k*.8),mat('#8fe05a',.2,emit=.35),b,seg=10)
def tuyau(v=1):
    r=base('t'); b=r.body; m=mat(ROUILLE,.7); m2=mat('#5a4a40',.75)
    tube([(-.75,.2,0),(-.75,.05,.5),(-.75,.0,1.15),(-.45,-.02,1.45),(.1,-.1,1.42),(.38,-.38,1.2),(.38,-.45,.8)],.2,m,b,res=4)
    for p,a in(((-.75,.02,.75),(0,0,0)),((-.2,-.05,1.45),(0,90,0)),((.38,-.45,.8),(0,0,0))): torus(p,.24,.07,m2,b,rot=a)
    torus((-.75,-.27,.95),.15,.035,mat('#c8302a',.6),b,rot=(90,0,0)); box((-.75,-.27,.95),(.28,.04,.04),mat('#c8302a',.6),b,bevel=0); box((-.75,-.27,.95),(.04,.04,.28),mat('#c8302a',.6),b,bevel=0)
    tube([(.38,-.45,.82),(.4,-.46,.45),(.36,-.45,.03)],[.17,.08,.14],slime(),b,res=3); flaque(b,.38,-.5,1.)
    if v: _yeux(b,.38,-.64,.74,.055,'#ffd84a',.08) # quelqu'un est coincé dedans
    return r
def tonneaux(v=1):
    r=base('t'); b=r.body; R.seed(32)
    def t(p,rot=(0,0,0),s=1.):
        e=empty('t',b,p,rot,s); lathe([(.3,0),(.38,.25),(.4,.45),(.38,.65),(.32,.9),(.27,.9),(.27,.8),(.0005,.8)],mat(WOOD,.85),e,seg=16,wob=.02)
        for z in(.2,.7): torus((0,0,z),.39,.032,diron(),e)
        return e
    t((-.42,.05,0)); t((.42,.1,0),(0,0,40)); t((.1,-.62,.36),(90,0,25),.85); sph((-.42,.05,.86),(.29,.29,.05),slime(),b,seg=16)
    s=1.35 if v==0 else 1.9; e=empty('canard',b,(-.42,.03,.92),(0,0,14),s); y=mat('#ffcf2a',.45); sph((0,.02,.05),(.12,.16,.09),y,e,seg=14); sph((0,.17,.1),(.05,.06,.05),y,e,seg=8); sph((0,-.09,.19),(.085,.085,.085),y,e,seg=14); sph((0,-.19,.175),(.05,.05,.02),mat('#ff6a1a',.5),e,seg=10)
    for q in(-1,1): sph((q*.042,-.155,.215),(.018,.012,.022),void(),e,seg=8)
    return r
def four(v=0):
    """v=0 gardée : cheminée plus basse, elle cache moins de sol"""
    r=base('f'); b=r.body; R.seed(36); m=lambda:mat(R.choice(['#6a5048','#5c4640','#745a4e']),.9)
    for k in range(4):
        for q in range(3): box(((q-1)*.52+(.1 if k%2 else -.05),.05,.24+k*.42),(.5,.8,.4),m(),b,bevel=.06,wob=.04)
    for k in range(3 if v==0 else 4): box((.02*(-1)**k,.12,1.84+k*.27),(.62-k*.07,.56-k*.06,.26),m(),b,bevel=.05,wob=.04)
    z=1.84+(3 if v==0 else 4)*.27; box((0,.12,z-.1),(.5,.46,.1),m(),b,bevel=.03); sph((0,.12,z-.05),(.14,.14,.05),mat(BRAISE,emit=.9),b,seg=12)
    box((0,-.36,.5),(.95,.06,.5),mat(BRAISE,emit=.95),b,bevel=.02)
    for i in range(6): x=(i-2.5)*.16; box((x,-.41,.7),(.12,.08,.2),mat('#d8cdb4',.8),b,taper=.5,bevel=.015); box((x,-.41,.3),(.12,.08,.16),mat('#d8cdb4',.8),b,bevel=.015)
    for q in(-1,1): sph((q*.33,-.38,1.18),(.19,.08,.16),mat('#ffb52e',emit=1.),b,seg=14); sph((q*.3,-.45,1.15),(.05,.03,.07),void(),b,seg=8); box((q*.33,-.44,1.37),(.44,.12,.1),m(),b,rot=(0,q*18,0),bevel=.03)
    return r
def baliste(v=1):
    r=base('b'); b=r.body; w=wood(); i_=diron()
    box((0,0,.5),(.3,1.9,.2),w,b,rot=(12,0,0),bevel=.03)
    for x in(-.42,.42):
        for y in(-.45,.5): cyl((x-.05,y,.24),.25,.25,.1,mat('#7a5230',.85),b,rot=(0,90,0),seg=16); torus((x,y,.24),.25,.03,i_,b,rot=(0,90,0)); sph((x*1.18,y,.24),(.05,.07,.07),i_,b,seg=8)
        box((x*.9,.02,.3),(.1,1.2,.12),w,b,bevel=.02)
    tube([(-1.05,-.2,.72),(-.5,-.62,.76),(0,-.75,.78)],[.045,.08,.1],w,b)
    if v==0: tube([(1.05,-.2,.72),(.5,-.62,.76),(0,-.75,.78)],[.045,.08,.1],w,b); tube([(-1.05,-.2,.74),(0,.5,.62),(1.05,-.2,.74)],.016,mat('#d8c49a',.95),b,res=2)
    else:
        tube([(0,-.75,.78),(.5,-.62,.76),(1.05,-.2,.72)],[.1,.08,.045],w,b); tube([(-1.05,-.2,.74),(0,.5,.62),(1.05,-.2,.74)],.016,mat('#d8c49a',.95),b,res=2)
        for q in range(3): torus((.52+q*.07,-.6+q*.05,.76),.1,.028,mat('#e8dcc0',.95),b,rot=(0,90,-35)) # réparée avec un pansement
    e=empty('fl',b,(0,.55,.66),(8,0,0)); tube([(0,0,0),(0,-1.75,0)],.05,mat('#8a6a42',.8),e,res=1)
    if v==0: lathe([(.13,0),(.0005,.36)],mat('#c8ccd0',.35),e,loc=(0,-1.75,0),rot=(90,0,0),seg=10)
    else: lathe([(.0005,0),(.16,.02),(.18,.14),(.1,.2),(.0005,.2)],mat('#c8302a',.5),e,loc=(0,-1.72,0),rot=(90,0,0),seg=14); torus((0,-1.76,0),.165,.02,mat('#f0e8d8',.6),e,rot=(90,0,0)) # la flèche est une ventouse
    for q in(-1,1): box((q*.07,-.08,.04),(.03,.3,.14),mat('#c8302a',.8),e,rot=(0,q*30,0),bevel=.005)
    return r
def cloche(v=1):
    r=base('c'); b=r.body; g=mat('#a87a34',.45); e=empty('c',b,(.05,.1,.12),(20,0,14))
    lathe([(.66,0),(.63,.08),(.48,.3),(.4,.7),(.31,.94),(.0005,1.05)],g,e,seg=24,wob=.02); torus((0,0,.06),.65,.06,mat('#8a6228',.45),e); torus((0,0,.72),.4,.035,mat('#8a6228',.45),e); torus((0,0,1.14),.11,.04,diron(),e,rot=(90,0,0))
    box((0,-.35,.16),(.95,.5,.28),void(),b,bevel=.1); _yeux(b,0,-.61,.17,.075 if v else .055,'#ffd84a',.14)
    if v:
        for q in(-1,1):
            sph((q*.36,-.68,.05),(.09,.12,.05),mat('#6a9a3a',.7),b,seg=10)
            for i in(-1,0,1): sph((q*.36+i*.055,-.78,.035),(.03,.06,.03),mat('#6a9a3a',.7),b,seg=8)
    tube([(.35,.3,1.0),(.7,.4,.5),(1.0,.1,.05),(1.05,-.4,.03)],.04,mat('#c8b48a',.95),b,res=3)
    for x,y,s in((-.8,-.2,.18),(-.7,-.5,.12),(.72,-.45,.13)): box((x,y,s*.5),(s*1.5,s*1.3,s),mat(SC[1],.9),b,rot=(0,0,x*70),bevel=.03,wob=.03)
    return r
def chaines(v=1):
    """Contre un mur, derrière en +Y : comme les tableaux"""
    r=base('c'); b=r.body; i_=mat('#6a6e72',.45)
    for q in(-1,1):
        torus((q*.42,-.05,1.95),.09,.03,i_,b,rot=(90,0,0))
        for k in range(4): torus((q*.42,-.1,1.8-k*.13),.06,.022,i_,b,rot=(90,0,0) if k%2 else (0,90,0))
        torus((q*.42,-.12,1.24),.085,.035,i_,b)
    if v==0: tube([(.42,-.12,1.2),(.4,-.13,.85)],.04,bone(),b); [tube([(.4,-.13,.85),(.34+i*.04,-.15,.7)],.018,bone(),b,res=1) for i in range(4)]
    else:
        skull(b,bone(),(0,-.2,1.42),(-6,0,16),.72,14); tube([(0,-.1,1.25),(0,-.1,.55)],.05,bone(),b)
        for i in range(4): tube([(-.2+.02*i,-.06,1.08-i*.12),(0,-.24,1.04-i*.12),(.2-.02*i,-.06,1.08-i*.12)],.032,bone(),b,res=2)
        for q in(-1,1): tube([(q*.18,-.1,1.12),(q*.36,-.14,1.0),(q*.42,-.12,1.36)],.036,bone(),b,res=2); tube([(q*.1,-.1,.55),(q*.14,-.2,.3),(q*.12,-.12,.05)],.042,bone(),b,res=2)
        lathe([(.0005,-.5),(.5,-.1),(.2,.5),(.0005,.55)],mat('#c8302a',.8),b,loc=(0,-.1,1.8),scale=(.42,.42,.36),seg=14); sph((.02,-.12,2.02),(.07,.07,.07),mat('#f0e8d8',.9),b,seg=10) # bonnet de nuit
    return r
def trophee(v=1):
    r=base('t'); b=r.body; w=mat('#5a3a26',.85); poly([(0,.75),(.5,1.05),(.55,1.75),(0,1.95),(-.55,1.75),(-.5,1.05)],.1,w,b,loc=(0,-.05,0),bevel=.03); g=mat('#7a9a4a' if v==0 else '#6a8fa0',.8)
    sph((0,-.36,1.42),(.33,.32,.33),g,b,seg=18); sph((0,-.6,1.27),(.2,.12,.12),mat('#d8a08a',.7),b,seg=14)
    for q in(-1,1):
        sph((q*.09,-.71,1.28),(.03,.02,.04),void(),b,seg=8); sph((q*.14,-.62,1.5),(.1,.07,.12),mat('#f4efe0',.4),b,seg=12); sph((q*.14+(.03 if q>0 else .035),-.685,1.5+(.03 if q>0 else -.03)),(.04,.02,.045),void(),b,seg=8)
        if v==0: sph((q*.42,-.3,1.5),(.17,.06,.1),g,b,seg=10)
        else: tube([(q*.2,-.32,1.68),(q*.48,-.34,1.8),(q*.56,-.38,2.05)],[.075,.06,.012],mat('#e8dcc0',.6),b,res=3); torus((q*.5,-.35,1.86),.085,.025,mat('#c8302a',.8),b,rot=(20,0,0))
    if v: poly([(-.02,-.17),(.1,-.2),(.12,.0),(-.02,.0)],.05,mat('#d8607a',.5),b,loc=(0,-.66,1.17),bevel=.02) # il tire la langue
    box((0,-.13,.92),(.4,.04,.12),mat(GOLD,.5),b,bevel=.01); return r
def horloge(v=1):
    r=base('h'); b=r.body; w=mat('#5a3a26',.85); g=mat(GOLD,.5); box((0,.05,.12),(.72,.5,.24),w,b,bevel=.03); box((0,.05,.8),(.5,.38,1.2),w,b,bevel=.03); box((0,.04,1.68),(.72,.5,.62),w,b,bevel=.04); poly([(-.42,0),(.42,0),(0,.3)],.5,w,b,loc=(0,.04,1.99),bevel=.03)
    cyl((0,-.2,1.68),.26,.26,.05,mat('#f0e4c0',.6),b,rot=(90,0,0),seg=20); torus((0,-.23,1.68),.26,.03,g,b,rot=(90,0,0)); box((0,-.15,.8),(.3,.03,.9),void(),b,bevel=.01); tube([(0,-.17,1.2),(.07,-.18,.62)],.015,g,b,res=1); sph((.075,-.19,.58),(.085,.03,.085),g,b,seg=12)
    box((0,-.27,1.74),(.03,.02,.17),void(),b,bevel=0) ; box((.05,-.27,1.66),(.13,.02,.03),void(),b,rot=(0,30,0),bevel=0)
    if v:
        tube([(0,-.2,2.1),(.02,-.42,2.16),(-.02,-.55,2.1)],.02,mat('#c8ccd0',.35),b,res=2); skull(b,bone(),(0,-.6,2.12),(-4,0,12),.42) # le coucou
        sph((0,-.84,2.09),(.035,.08,.03),mat('#ff8a2a',.5),b,seg=8)
        for q in(-1,1): sph((q*.18,-.5,2.14),(.1,.03,.07),mat('#ffcf2a',.7),b,seg=10)
    return r
MEUBLES={f.__name__:f for f in(tuyau,tonneaux,barque,cercueil,statue,chandelier,four,ratelier,wagonnet,bibliotheque,fauteuil,table,nid,baliste,cloche,chaines,trophee,horloge)}
BUDGETS={'tuyau':1500,'tonneaux':1700,'barque':1700,'cercueil':1700,'statue':1300,'chandelier':1500,'four':1800,'ratelier':1300,'wagonnet':1700,'bibliotheque':1900,'fauteuil':1700,'table':1800,'nid':2200,'baliste':1700,'cloche':1500,'chaines':1700,'trophee':1300,'horloge':1400}
