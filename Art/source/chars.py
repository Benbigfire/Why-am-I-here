from lib import *
import faces as FC
from faces import faces,disc,oval,line,surf
DARK=lambda:mat('#3a0f16',.7,wear=0,bump=0); TONG=lambda:mat('#c4505a',.6)
def shoulder(r,side,pos,objs):
    e=empty('arm',r.body,pos); h=r[side]
    for o in list(objs)+[h]: o.parent=e; o.location=o.location-Vector(pos)
    r['main_'+side]=h; r[side]=e
# Palette commune
IRON='#a9afb8'; DIRON='#666c78'; GOLD='#c9963a'; LEATH='#5a3a26'; WOOD='#6d4a2d'; BONE='#d9cba6'; VOID='#07060a'; CREAM='#ffe9b8'; LAQUE='#ab2d26'; PAILLE='#c99a4e'; FEUTRE='#1c9db0'   # laque rouge du guerrier, turquoise du musicien : la couleur de leur classe
iron=lambda:mat(IRON,.5,.45); diron=lambda:mat(DIRON,.55,.4); gold=lambda:mat(GOLD,.38,.8); leath=lambda:mat(LEATH,.8); wood=lambda:mat(WOOD,.85,scale=9); bone=lambda:mat(BONE,.7); void=lambda:mat(VOID,.95,wear=0,bump=0)
class Rig(dict): __getattr__=dict.get
def rig(name,loc,yaw,scale=1.):
    r=Rig(); r['root']=empty(name,None,loc,(0,0,yaw),scale)
    r['body']=empty(name+'_body',r.root); return r
def eyes(h,y,z,dx,m,sx=.05,sz=.085,tilt=0,asym=1.,depth=.03):
    for s in(-1,1):
        k=asym if s>0 else 1
        sph((s*dx,y,z),(sx*k,depth,sz*k),m,h,rot=(0,s*tilt,0),seg=20)
def feet(r,m,dx=.15,size=(.125,.18,.1),y=-.03):
    for s,n in((-1,'footL'),(1,'footR')):
        e=empty(n,r.root,(s*dx,y,0)); r[n]=e
        lathe([(.0,.0),(.9,.0),(1.,.35),(.85,.8),(.5,1.02),(0.0005,1.08)],m,e,scale=size,rot=(0,0,s*8),bevel=.01)
def hands(r,m,L=(-.44,-.1,.5),Rr=(.44,-.1,.5),s=.095):
    for p,n in((L,'handL'),(Rr,'handR')):
        e=empty(n,r.body,p); r[n]=e; sph((0,0,0),(s,s*1.05,s*.95),m,e,wob=.01)
def skull(parent,m,loc=(0,0,0),rot=(0,0,0),s=1.,jaw=0,glow=None,crack=True):
    h=empty('skull',parent,loc,rot,s)
    lathe([(.0005,-.78),(.42,-.76),(.6,-.62),(.68,-.42),(.92,-.15),(1.,.15),(.93,.5),(.7,.8),(.38,.96),(.0005,1.)],m,h,scale=(.36,.37,.36),wob=.012)
    for sx in(-1,1):
        sph((sx*.145,-.3,-.03),(.105,.09,.115),void(),h,rot=(0,sx*10,0))
        if glow: sph((sx*.14,-.375,-.04),(.034,.02,.034),glow,h,seg=16)
    poly([(-.035,-.05),(.035,-.05),(0,.045)],.1,void(),h,loc=(0,-.33,-.15),bevel=.006)
    j=empty('jaw',h,(0,-.04,-.27),(jaw,jaw*.25,0))
    sh=lathe([(.0005,0),(.8,.02),(.95,.35),(.88,1.)],m,j,scale=(.2,.23,.1),loc=(0,-.03,-.1),bevel=.01)
    for i in range(5): box(((i-2)*.062,-.245+abs(i-2)*.018,.012),(.048,.04,.06),m,j,bevel=.012)
    for i in range(5): box(((i-2)*.06,-.275+abs(i-2)*.018,-.265),(.048,.04,.055),m,h,bevel=.012)
    return h
# ---------------------------------------------------------------- HÉROS
def guerrier(loc=(0,0,0),yaw=0,scale=1.):
    r=rig('guerrier',loc,yaw,scale); red=mat('#a32a24',.85); b=r.body
    feet(r,diron(),.15,(.135,.19,.12))
    lathe([(.0005,.1),(.2,.12),(.27,.25),(.29,.4),(.25,.56),(.14,.64),(.0005,.65)],iron(),b,wob=.01)          # torse
    shell([(.36,.1),(.31,.24),(.275,.33)],red,b,th=.025,jag=.1,wob=.02)                                       # jupe déchirée
    torus((0,0,.33),.275,.028,leath(),b); box((0,-.29,.33),(.1,.04,.085),gold(),b,bevel=.015)
    for s in(-1,1): 
        lathe([(1.,-.4),(1.05,-.1),(.8,.5),(.4,.8),(.0005,.88)],iron(),b,scale=(.16,.17,.15),loc=(s*.29,0,.53),rot=(0,s*22,0),bevel=.01)
        torus((s*.31,0,.485),.155,.016,gold(),b,rot=(0,s*22,0))
    shell([(.46,.12),(.4,.35),(.27,.6)],red,b,th=.03,arc=(25,155),seg=20,jag=.16,wob=.05)                    # cape
    h=empty('head',b,(0,0,.98)); r['head']=h
    # heaume trop grand
    lathe([(.0005,-.36),(.3,-.36),(.35,-.33),(.365,-.1),(.375,.1),(.35,.27),(.22,.36),(.0005,.39)],mat(LAQUE,.5,.2),h,wob=.018)
    torus((0,0,-.33),.345,.026,gold(),h); torus((0,0,.13),.372,.018,gold(),h)
    pass
    C=(0,0,0,.372,.372,9.); win=[(.265*math.copysign(abs(math.cos(a))**.6,math.cos(a)),-.095+.165*math.copysign(abs(math.sin(a))**.6,math.sin(a))) for a in [2*math.pi*i/32 for i in range(32)]]
    disc(C,win,void(),h,off=.004,bulge=0); tube([(x,surf(C,x,z,.006),z) for x,z in win],.02,gold(),h,res=3,cyc=True)
    faces(r,h,C,glow=mat('#ffd98a',emit=2.6),dx=.115,z=-.045,rx=.052,rz=.07,mz=-.19,mw=.095,mcol=mat('#ffd98a',emit=2.6),bcol=mat('#c23a2c',.85),bz=.135,bl=.085,bt=.03,neutral='determine')
    # plumet cassé
    tube([(0,.02,.36),(0,.05,.5),(.03,.18,.62),(.1,.34,.56),(.14,.42,.42)],[.03,.085,.1,.075,.01],red,h,wob=.05)
    hands(r,leath(),(-.44,-.16,.42),(.46,-.14,.42),.105)
    # épée énorme, ébréchée
    w=empty('weapon',r.handR,(0,0,0),(18,14,0)); r['weapon']=w
    poly([(-.085,.14),(-.095,.55),(-.06,.6),(-.095,.66),(-.09,1.02),(.0,1.24),(.09,1.02),(.09,.8),(.06,.76),(.09,.7),(.085,.14)],.045,iron(),w,bevel=.018)
    box((0,0,.12),(.36,.075,.07),gold(),w,bevel=.02); cyl((0,0,-.13),.03,.03,.24,leath(),w); sph((0,0,-.16),(.05,.05,.05),gold(),w)
    # bouclier de planches rafistolé
    s=empty('shield',r.handL,(-.02,-.09,.02),(0,0,-14)); r['shield']=s
    for i in range(5):
        x=(i-2)*.125; hh=.62*math.sqrt(max(.15,1-(x/.36)**2)); box((x,0,0),(.12,.055,hh),[red,wood(),red,red,wood()][i],s,bevel=.018,rot=(0,R.uniform(-2,2),0))
    torus((0,0,0),.33,.03,iron(),s,rot=(90,0,0)); 
    skull(s,iron(),(0,-.045,.03),(0,0,0),.36)
    return r
def mage(loc=(0,0,0),yaw=0,scale=1.):
    r=rig('mage',loc,yaw,scale); b=r.body; rob=mat('#3b2f7a',.9); rob2=mat('#5a49a8',.9); glow=mat('#8a4dff',emit=4)
    feet(r,leath(),.12,(.11,.17,.09),-.12)
    lathe([(.0005,.09),(.3,.09),(.355,.11),(.31,.3),(.23,.52),(.13,.66),(.0005,.68)],rob,b,wob=.03)
    shell([(.375,.06),(.36,.14),(.345,.2)],rob2,b,th=.02,jag=.05,wob=.02)
    torus((0,0,.36),.29,.022,gold(),b); 
    box((.2,-.235,.3),(.13,.07,.16),leath(),b,rot=(0,8,38),bevel=.025); 
    tube([(-.22,-.08,.62),(0,-.22,.58),(.22,-.08,.62),(0,.2,.64)],.075,mat('#c8772e',.95),b,cyc=True,wob=.02)       # écharpe
    tube([(.12,.16,.6),(.24,.3,.45),(.22,.36,.22)],[.05,.07,.055],mat('#c8772e',.95),b,wob=.03)
    h=empty('head',b,(0,-.01,.9)); r['head']=h
    sph((0,0,0),(.29,.27,.27),void(),h)
    G=mat('#b88cff',emit=2.6); faces(r,h,(0,0,0,.29,.27,.27),glow=G,dx=.1,z=-.035,rx=.052,rz=.075,mz=-.165,mw=.07,mcol=G,bcol=mat('#8d78e6',.85),bz=.085,bl=.055,bt=.018)
    lathe([(.60,.0),(.62,.025),(.5,.075),(.31,.13),(.0005,.14)],rob,h,wob=.07,loc=(0,0,.05),rot=(-7,5,0))     # bord mou
    torus((0,0,.2),.293,.038,gold(),h,rot=(-7,5,0))
    tube([(0,0,.12),(.0,.02,.36),(.03,.06,.6),(.17,.1,.78),(.36,.06,.76),(.44,.03,.62)],[.31,.23,.155,.1,.055,.02],rob,h,wob=.045)
    box((.1,-.19,.38),(.13,.03,.12),mat('#7d5a3a',.95),h,rot=(-20,12,18),bevel=.01)                           # pièce cousue
    tube([(.44,.03,.62),(.445,.03,.55)],.007,gold(),h); sph((.445,.03,.5),(.05,.05,.055),mat('#ffb640',emit=4),h); torus((.445,.03,.545),.03,.01,gold(),h)
    hands(r,rob2,(-.36,-.2,.42),(.45,-.18,.48),.09)
    w=empty('weapon',r.handR,(0,0,0),(6,8,0)); r['weapon']=w
    tube([(0,0,-.46),(.02,0,-.1),(-.015,0,.3),(.02,0,.62)],[.026,.03,.032,.04],wood(),w,wob=.02)
    for s in(-1,1): tube([(.02,0,.6),(s*.13+.02,0,.7),(s*.12+.02,0,.86),(s*.03+.02,0,.95)],[.04,.032,.025,.008],wood(),w)
    lathe([(.0005,-1),(.6,-.3),(.62,.25),(.0005,1)],glow,w,seg=6,loc=(.02,0,.8),scale=(.09,.09,.13),smooth=False)
    plight((.02,-.15,.8),'#a070ff',7,.1,w)
    return r
def clerc(loc=(0,0,0),yaw=0,scale=1.):
    r=rig('clerc',loc,yaw,scale); b=r.body; wh=mat('#cfc4a8',.9); bl=mat('#39506b',.9); 
    feet(r,leath(),.14,(.12,.17,.1),-.08)
    lathe([(.0005,.08),(.31,.08),(.35,.1),(.325,.3),(.27,.5),(.15,.65),(.0005,.67)],wh,b,wob=.025)
    shell([(.365,.07),(.345,.3),(.285,.5),(.17,.645)],bl,b,th=.02,arc=(-112,-68),seg=8,wob=.02)
    shell([(.365,.07),(.345,.3),(.285,.5),(.17,.645)],bl,b,th=.02,arc=(68,112),seg=8,wob=.02)
    poly([(-.055,.02),(0,-.03),(.055,.02),(.05,.08),(.015,.11),(.02,.18),(-.03,.12),(-.055,.075)],.02,gold(),b,loc=(0,-.372,.26),rot=(-9,0,0),bevel=.006)
    lathe([(1.,0),(1.02,.25),(.7,.75),(.0005,1)],bl,b,scale=(.3,.28,.16),loc=(0,0,.52),wob=.02)
    # cierges fondus sur les épaules
    for x,y,hh in((-.24,.02,.15),(-.17,.1,.1),(-.29,.1,.08),(.25,.05,.11)):
        z=.59; cyl((x,y,z),.045,.035,hh,mat('#efe3c0',.5),b,bevel=.012,wob=.012); sph((x,y,z),(.07,.07,.025),mat('#efe3c0',.5),b)
        lathe([(.0005,-.5),(.6,-.2),(.5,.2),(.0005,1)],mat('#ff9a2a',emit=7),b,loc=(x,y,z+hh+.03),scale=(.022,.022,.045))
    plight((-.24,-.06,.85),'#ffa040',2.2,.05,b)
    h=empty('head',b,(0,0,.93)); r['head']=h
    lathe([(.0005,-.86),(.5,-.85),(.86,-.6),(1.,-.1),(.96,.4),(.7,.82),(.3,1.),(.0005,1.04)],wh,h,scale=(.345,.335,.33),wob=.02)  # capuche
    sph((0,-.115,-.03),(.262,.235,.235),void(),h); torus((0,-.3,-.03),.2,.04,bl,h,rot=(97,0,0),scale=(1.12,1,1))
    # yeux mi-clos, sereins et fatigués
    G=mat('#ffd98a',emit=2.6); faces(r,h,(0,-.115,-.03,.262,.235,.235),glow=G,dx=.088,z=.005,rx=.046,rz=.066,mz=-.125,mw=.07,mcol=G,bcol=mat('#efe3c0',.8),bz=.09,bl=.05,bt=.018,neutral='zen')
    # auréole tordue, tenue par un fil de fer
    tube([(0,.25,.2),(.02,.33,.42),(.03,.2,.52)],.011,diron(),h); torus((.03,-.0,.52),.225,.026,mat('#ffb52e',emit=1.6),h,rot=(14,-13,0))
    hands(r,wh,(-.41,-.18,.42),(.45,-.15,.42),.095)
    w=empty('weapon',r.handR,(0,0,0),(16,18,0)); r['weapon']=w
    cyl((0,0,-.2),.03,.034,.85,wood(),w); lathe([(.0005,-1),(.7,-.8),(1,-.3),(1,.3),(.7,.8),(.0005,1)],iron(),w,seg=8,loc=(0,0,.76),scale=.17,bevel=.015,smooth=False)
    for i in range(8):
        a=i*math.pi/4; cyl((.15*math.cos(a),.15*math.sin(a),.76),.04,.008,.1,gold(),w,rot=(0,90,math.degrees(a)),bevel=.004)
    torus((0,0,.6),.05,.022,gold(),w)
    # livre
    box((0,-.06,.05),(.22,.09,.28),leath(),r.handL,rot=(8,-12,-12),bevel=.02); box((.012,-.06,.05),(.215,.06,.25),mat('#e6dab8',.9),r.handL,rot=(8,-12,-12),bevel=.005)
    return r
def archer(loc=(0,0,0),yaw=0,scale=1.):
    r=rig('archer',loc,yaw,scale); b=r.body; gr=mat('#3f6135',.9); gr2=mat('#27402a',.9); 
    feet(r,leath(),.13,(.115,.18,.13))
    lathe([(.0005,.13),(.2,.14),(.25,.28),(.23,.45),(.13,.6),(.0005,.62)],leath(),b,wob=.012)
    shell([(.32,.17),(.28,.28),(.24,.36)],gr2,b,th=.025,jag=.1,wob=.02); torus((0,0,.35),.25,.024,mat('#2c1c12',.8),b); box((0,-.265,.35),(.08,.04,.07),iron(),b,bevel=.012)
    shell([(.47,.2),(.4,.4),(.27,.58),(.13,.66)],gr,b,th=.03,arc=(-35,215),seg=26,jag=.17,wob=.05)
    tube([(-.2,-.06,.6),(0,-.2,.57),(.2,-.06,.6),(0,.18,.62)],.075,mat('#9c3b2c',.95),b,cyc=True,wob=.02)
    h=empty('head',b,(0,0,.89)); r['head']=h
    lathe([(.0005,-.8),(.6,-.78),(.92,-.5),(1.,-.05),(.93,.4),(.68,.78),(.0005,1.)],gr,h,scale=(.35,.335,.325),wob=.025)
    for s in(-1,1): tube([(s*.15,.02,.21),(s*.25,.05,.4),(s*.33,.1,.56 if s<0 else .44),(s*.35+(.09 if s>0 else 0),.12,.68 if s<0 else .38)],[.13,.095,.05,.01],gr,h,wob=.02)   # oreilles de capuche, une pliée
    tube([(0,.2,.18),(0,.42,.12),(0,.55,-.05)],[.2,.11,.015],gr,h,wob=.03)
    sph((0,-.125,-.035),(.255,.225,.215),void(),h); torus((0,-.3,-.03),.195,.034,gr2,h,rot=(97,0,0),scale=(1.12,1,1))
    G=mat('#b6f25a',emit=2.2); faces(r,h,(0,-.125,-.035,.255,.225,.215),glow=G,dx=.088,z=.0,rx=.044,rz=.064,mz=-.12,mw=.075,mcol=G,bcol=mat('#a35a2c',.85),bz=.088,bl=.05,bt=.019,asym=1.22)
    q=empty('quiver',b,(.12,.27,.36),(-14,24,0)); cyl((0,0,-.12),.08,.1,.42,leath(),q); torus((0,0,.3),.1,.017,gold(),q)
    for i in range(7):
        a=i*.9; x,y=.05*math.cos(a),.05*math.sin(a); cyl((x,y,.2),.009,.009,.3,wood(),q,rot=(R.uniform(-9,9),R.uniform(-9,9),0),bevel=0)
        poly([(-.035,0),(.035,0),(.035,.1),(0,.13),(-.035,.1)],.008,mat(['#d9cba6','#9c3b2c'][i%2],.9),q,loc=(x*1.5,y*1.5,.46),rot=(0,0,i*50),bevel=0)
    hands(r,leath(),(-.52,-.26,.48),(.4,-.14,.4),.09)
    w=empty('weapon',r.handL,(0,-.02,0),(0,-8,150)); r['weapon']=w
    tube([(.2,0,.72),(.13,0,.62),(-.02,0,.3),(0,0,0),(-.02,0,-.3),(.13,0,-.52),(.2,0,-.6)],[.012,.026,.034,.04,.034,.026,.012],wood(),w)
    torus((0,0,.1),.036,.014,gold(),w); torus((0,0,-.1),.036,.014,gold(),w)
    tube([(.19,0,.7),(.19,0,-.58)],.006,mat('#d8ff9a',emit=1.5),w)
    return r
def contour_guitare(s=1.):
    """silhouette en huit : grosse hanche à droite, petite à gauche"""
    pts=[]
    for i in range(40):
        a=2*math.pi*i/40; c,q=math.cos(a),math.sin(a); r=.235*(1+.10*c)-.052*math.exp(-((abs(a-math.pi)-.98)/.34)**2)
        pts.append((s*(.33*c+.02),s*r*q*(1.12 if c>0 else .92)))
    return pts
def guitare(g,s=1.):
    """guitare rouge peinte, face vers -Y, manche vers -X ; origine au milieu de la caisse"""
    rg=mat('#b8321f',.45); bd=mat('#5a2415',.55); cr=mat('#f0d9a0',.6); tq=mat('#2aa79a',.6); jn=mat('#f2b632',.55); ro=mat('#e0608a',.6)
    pts=contour_guitare(s)
    poly(pts,.13*s,bd,g,bevel=.02)
    poly([(x*.955+.001,z*.95) for x,z in pts],.03*s,rg,g,loc=(0,-.062*s,0),bevel=.008)
    torus((-.05*s,-.08*s,0),.083*s,.02*s,jn,g,rot=(90,0,0)); cyl((-.05*s,-.066*s,0),.074*s,.074*s,.014*s,void(),g,rot=(90,0,0),bevel=0)
    for k in range(5):                                                             # fleur peinte et feuilles, dessin à nous
        a=math.radians(k*72+18); sph((s*(.165+.052*math.cos(a)),-.079*s,s*.052*math.sin(a)),(.033*s,.012*s,.033*s),[ro,jn][k%2],g,seg=12)
    sph((.165*s,-.084*s,0),(.026*s,.014*s,.026*s),cr,g,seg=12)
    for q in(-1,1):
        sph((.21*s,-.079*s,q*.145*s),(.07*s,.011*s,.026*s),tq,g,rot=(0,q*28,0),seg=14); sph((.09*s,-.079*s,q*.155*s),(.052*s,.011*s,.02*s),jn,g,rot=(0,-q*22,0),seg=14)
        sph((-.2*s,-.079*s,q*.1*s),(.045*s,.011*s,.018*s),tq,g,rot=(0,-q*30,0),seg=14)
    box((.272*s,-.085*s,0),(.03*s,.03*s,.15*s),bd,g,bevel=.006)
    box((-.52*s,-.075*s,0),(.52*s,.05*s,.075*s),mat('#3a2418',.6),g,bevel=.01)
    for i in range(5): box((s*(-.34-.085*i),-.102*s,0),(.012*s,.012*s,.075*s),jn,g,bevel=0)
    poly([(s*-.76,s*-.045),(s*-.95,s*-.075),(s*-1.0,0),(s*-.95,s*.075),(s*-.76,s*.045)],.055*s,rg,g,loc=(0,-.07*s,0),bevel=.012)
    for i in range(3):
        for q in(-1,1): sph((s*(-.80-.055*i),-.07*s,q*.085*s),(.02*s,.02*s,.025*s),jn,g,seg=10)
    for i in(-1,0,1): tube([(.27*s,-.107*s,i*.022*s),(-.76*s,-.107*s,i*.02*s)],.0045*s,cr,g,res=1)
def sombrero(h,B=.6,up=.13,H=.36,c=PAILLE,c2='#a87a38'):
    """grand chapeau de paille : bord relevé, tresse de couleur, calotte pointue"""
    st=mat(c,.9,scale=7.); st2=mat(c2,.9); C=['#b8321f','#f2b632','#2f8f4e','#2aa79a']
    lathe([(.0005,.02),(.27,.0),(B*.72,.0),(B*.93,up*.55),(B,up),(B*1.015,up+.02),(B*.99,up+.045),(B*.9,up*.62),(B*.7,.055),(.25,.06)],st,h,wob=.025)
    lathe([(.262,.02),(.255,.10),(.21,H*.55),(.15,H*.86),(.075,H),(.0005,H+.02)],st,h,wob=.02)
    for i,z in enumerate((.09,.125)): torus((0,0,z),.255-.012*i,.021,mat(C[0] if i==0 else C[3],.8),h)
    for r,z in((.4,.055),(.52,.075)): torus((0,0,z if B>.55 else z-.005),r*B/.6,.009,st2,h)
    n=26
    for i in range(n):                                                              # bord tressé
        a=2*math.pi*i/n; sph((B*1.0*math.cos(a),B*1.0*math.sin(a),up+.02),(.05,.074*B/.6,.036),mat(C[i%4],.8),h,rot=(0,0,math.degrees(a)),seg=10)
def moustache(h,y,z,k,pend,m):
    for s in(-1,1):
        P=[(s*.012,y,z+.01),(s*.09,y-.025,z+.02),(s*.185*k,y+.0,z-.03),(s*.235*k,y+.03,z-.14*pend),(s*.26*k,y+.03,z-.27*pend)]
        tube(P,[.05,.06,.046,.03,.008],m,h,wob=.012)
def musicien(loc=(0,0,0),yaw=0,scale=1.):
    """guitariste au visage caché dans l'ombre du foulard ; « arme » = guitare (sur le corps), « bouclier » = chapeau (sur la tête)"""
    r=rig('musicien',loc,yaw,scale); b=r.body; co=['#1c9db0','#f2b632','#1a8a9a','#b8321f','#1c9db0','#1a8a9a','#f2b632','#2aa79a']
    feet(r,mat('#4a2c1c',.7),.14,(.12,.19,.11))
    lathe([(.0005,.1),(.2,.11),(.235,.25),(.24,.4),(.16,.6),(.0005,.64)],mat('#e6d6b4',.9),b,wob=.015)          # chemise
    # poncho rayé, une bande de pâte par couleur
    prof=[(.45,.17),(.425,.235),(.395,.30),(.365,.365),(.33,.43),(.29,.495),(.24,.555),(.17,.61),(.1,.645)]
    for i in range(8): (r0,z0),(r1,z1)=prof[i],prof[i+1]; shell([(r0*1.012,z0-.006),((r0+r1)/2*1.02,(z0+z1)/2),(r1,z1+.008)],mat(co[i],.92),b,th=.032,jag=.075 if i==0 else 0,wob=.018)
    h=empty('head',b,(0,-.01,.9)); r['head']=h
    lathe([(.0005,-.86),(.5,-.85),(.86,-.6),(1.,-.1),(.96,.4),(.7,.82),(.0005,1.)],mat('#1a8a9a',.9),h,scale=(.335,.325,.31),wob=.02)   # foulard
    S=(0,-.115,-.02,.262,.24,.235); sph(S[:3],S[3:],void(),h); torus((0,-.3,-.02),.2,.038,mat('#2aa79a',.9),h,rot=(97,0,0),scale=(1.12,1,1))
    G=mat('#ffcf5a',emit=2.4); faces(r,h,S,glow=G,dx=.09,z=.03,rx=.046,rz=.066,mz=-.15,mw=.06,mcol=G,bcol=mat('#c98a4a',.7),bz=.085,bl=.055,bt=.02); moustache(h,-.35,-.075,.95,.8,mat('#c98a4a',.6,scale=8.))
    e=empty('chapeau',h,(0,.06,.13),(-19,5,0)); r['shield']=e; sombrero(e,.55,.11,.37,FEUTRE,'#f2b632')
    hands(r,mat('#e6d6b4',.85),(-.40,-.35,.60),(.2,-.46,.4),.088)
    w=empty('weapon',b,(.1,-.37,.38),(-14,24,8)); r['weapon']=w; guitare(w,.92)
    return r
HEROES=[guerrier,mage,clerc,archer,musicien]
# ---------------------------------------------------------------- ENNEMIS
def gobelin(loc=(0,0,0),yaw=0,scale=1.):
    r=rig('gobelin',loc,yaw,scale); b=r.body; g=mat('#6f8a3a',.7); g2=mat('#4d6630',.75)
    feet(r,g2,.13,(.12,.19,.08))
    lathe([(.0005,.1),(.17,.11),(.25,.22),(.24,.36),(.13,.5),(.0005,.52)],g,b,wob=.012)
    shell([(.29,.09),(.27,.2),(.24,.3)],leath(),b,th=.025,jag=.09,wob=.02); torus((0,0,.29),.245,.02,wood(),b)
    h=empty('head',b,(0,-.03,.72)); r['head']=h
    sph((0,0,0),(.37,.29,.25),g,h,wob=.015)
    for s in(-1,1):
        o=lathe([(.0005,-1),(.55,-.5),(.62,0),(.35,.5),(.0005,1)],g,h,loc=(s*.53,.03,.07+(.03*s)),rot=(0,s*68,0),scale=(.17,.07,.29),seg=20)
        lathe([(.0005,-1),(.55,-.5),(.62,0),(.35,.5),(.0005,1)],mat('#a85a4a',.8),h,loc=(s*.52,-.012,.07+(.03*s)),rot=(0,s*68,0),scale=(.11,.055,.21),seg=20)
    faces(r,h,(0,0,0,.37,.29,.25),ball=mat('#ffd84a',emit=.95),dx=.145,z=.045,rx=.105,rz=.11,ey=-.215,mz=-.135,mw=.16,mcol=DARK(),teeth=bone(),tongue=TONG(),bcol=mat('#33451f',.85),bz=.135,bl=.09,bt=.03,Sb=(0,-.05,0,.4,.31,.3),asym=.84,lid=g2)
    sph((0,-.31,-.05),(.055,.07,.045),g2,h)
    for x,l in((-.09,.09),(.1,.055)): lathe([(.5,0),(.4,.5),(.0005,1)],bone(),h,loc=(x,-.285,-.155),scale=(.045,.04,l),seg=12)
    # casserole-casque
    p=empty('pot',h,(.02,.02,.15),(-6,9,0)); lathe([(.315,0),(.325,.02),(.31,.18),(.27,.23),(.0005,.24)],diron(),p,wob=.02,bevel=.01); torus((0,0,.01),.32,.018,iron(),p)
    tube([(.3,0,.06),(.55,0,.1),(.72,0,.07)],[.03,.026,.034],diron(),p)
    hands(r,g,(-.36,-.14,.36),(.38,-.18,.38),.08)
    w=empty('weapon',r.handR,(0,0,0),(22,12,0)); r['weapon']=w; r['pot']=p       # fourchette volée, géante
    cyl((0,0,-.3),.024,.03,.85,iron(),w); box((0,0,.6),(.2,.04,.1),iron(),w,bevel=.02)
    for i in range(4): box(((i-1.5)*.057,0,.74),(.03,.032,.24),iron(),w,bevel=.01,taper=.6)
    return r
def squelette(loc=(0,0,0),yaw=0,scale=1.):
    r=rig('squelette',loc,yaw,scale); b=r.body; bo=bone(); gl=mat('#2fc8ff',emit=5)
    for s,n in((-1,'footL'),(1,'footR')):
        e=empty(n,r.root,(s*.11,0,0)); r[n]=e; sph((0,-.05,.045),(.08,.13,.045),bo,e); cyl((0,0,.05),.028,.024,.2,bo,e); sph((0,0,.24),(.045,.045,.04),bo,e)
    sph((0,0,.3),(.14,.09,.06),bo,b); cyl((0,.02,.3),.032,.03,.34,bo,b)
    for i in range(3): torus((0,0,.42+i*.085),.125+.02*i,.022,bo,b,rot=(8,0,0),scale=(1,.75,1))
    shell([(.3,.32),(.27,.45),(.2,.6),(.12,.66)],mat('#4a3b52',.95),b,th=.025,arc=(20,200),seg=20,jag=.2,wob=.05)
    h=skull(b,bo,(0,-.02,.98),(0,-7,0),1.,14,None); r['head']=h
    r['jaw']=[c for c in h.children if c.name.startswith('jaw')][0]
    faces(r,h,('plan',-.385),glow=gl,dx=.143,z=-.035,rx=.045,rz=.06,bcol=mat('#b3a27a',.75),bz=.125,bl=.095,bt=.034,Sb=(0,0,0,.37,.4,.37))
    tube([(-.1,-.27,.24),(-.05,-.23,.29),(-.08,-.16,.33),(.0,-.06,.36)],.007,void(),h)
    hands(r,bo,(-.34,-.14,.44),(.36,-.18,.46),.065)
    for s,k in((-1,'handL'),(1,'handR')): shoulder(r,k,(s*.16,0,.6),[tube([(s*.16,0,.6),(s*.32,.03,.55),(s*.35,-.13,.46)],[.024,.027,.022],bo,b)])
    w=empty('weapon',r.main_handR,(0,0,0),(14,14,0)); r['weapon']=w       # l'os d'un autre comme massue
    cyl((0,0,-.12),.032,.045,.62,bo,w)
    for s in(-1,1): sph((s*.055,0,.53),(.075,.07,.075),bo,w)
    return r
def armure(loc=(0,0,0),yaw=0,scale=1.3):
    r=rig('armure',loc,yaw,scale); b=r.body; m=mat('#6f8599',.5,.4); gl=mat('#22b4ff',emit=3.5)
    feet(r,m,.15,(.13,.18,.16))
    lathe([(.0005,.16),(.18,.17),(.22,.27),(.37,.5),(.4,.66),(.33,.77),(.2,.8)],m,b,wob=.015)
    sph((0,0,.78),(.17,.17,.07),gl,b)
    for i in range(3): torus((0,0,.26+i*.06),.225+i*.035,.015,gold(),b)
    for s in(-1,1): 
        lathe([(1.,-.4),(1.1,-.1),(.85,.5),(.4,.8),(.0005,.88)],m,b,scale=(.2,.2,.19),loc=(s*.42,0,.68),rot=(0,s*20,0),bevel=.01); cyl((s*.47,0,.8),.045,.004,.15,gold(),b,rot=(0,s*30,0))
    h=empty('head',b,(.02,-.02,1.09),(0,6,0)); r['head']=h                          # heaume qui flotte
    lathe([(.17,-.2),(.215,-.17),(.23,.05),(.19,.2),(.0005,.27)],m,h,wob=.01,bevel=.01); C=(0,0,0,.233,.233,9.); win=[(.185*math.copysign(abs(math.cos(a))**.6,math.cos(a)),-.03+.105*math.copysign(abs(math.sin(a))**.6,math.sin(a))) for a in [2*math.pi*i/28 for i in range(28)]]; disc(C,win,void(),h,off=.003,bulge=0); faces(r,h,C,glow=gl,dx=.08,z=.005,rx=.042,rz=.045,mz=-.09,mw=.075,mcol=gl,bcol=gold(),bz=.085,bl=.07,bt=.022,neutral='determine')
    for s in(-1,1): tube([(s*.2,0,.1),(s*.36,0,.16),(s*.4,0,.34)],[.045,.035,.006],bone(),h)
    plight((0,-.1,.93),'#4fd8ff',5,.08,b)
    hands(r,m,(-.55,-.16,.42),(.57,-.16,.42),.11)
    w=empty('weapon',r.handR,(0,0,0),(10,16,0)); r['weapon']=w
    cyl((0,0,-.4),.028,.028,1.25,wood(),w); poly([(.0,-.2),(.34,-.3),(.42,-.02),(.34,.26),(0,.14)],.05,m,w,loc=(.02,0,.66),bevel=.02); poly([(0,-.08),(-.2,0),(0,.08)],.05,m,w,loc=(-.02,0,.66),bevel=.015)
    return r
def follet(loc=(0,0,0),yaw=0,scale=1.):
    r=rig('follet',loc,yaw,scale); b=r.body; b.location.z=.35
    f=mat('#ff5608',emit=1.7); f2=mat('#ffa21a',emit=2.2)
    tube([(0,0,-.2),(0,0,.02),(.02,0,.26),(-.08,0,.48),(.05,0,.68)],[.1,.27,.2,.09,.005],f,b,res=8)
    for s in(-1,1): tube([(s*.16,.03,.05),(s*.27,.03,.25),(s*.22,.03,.42)],[.1,.06,.004],f,b)
    sph((0,-.06,-.01),(.19,.23,.17),f2,b)
    faces(r,b,(0,-.06,-.01,.19,.23,.17),glow=void(),dx=.08,z=.03,rx=.036,rz=.052,mz=-.07,mw=.065,mcol=void(),bcol=mat('#7a1a00',.9),bz=.075,bl=.045,bt=.015)
    for i in range(3): sph((.3*math.cos(i*2.1),.2*math.sin(i*2.1),-.25-.05*i),(.03,.03,.03),mat('#2a1a14',.9),b,seg=12)
    plight((0,-.45,.1),'#ff7a20',16,.2,b); r['head']=b
    return r
def mutant(loc=(0,0,0),yaw=0,scale=1.15):
    r=rig('mutant',loc,yaw,scale); b=r.body; m=mat('#5d6a52',.35); gl=mat('#7de01a',emit=1.3); g2=mat('#42503f',.4)
    feet(r,g2,.2,(.15,.2,.09))
    lathe([(.0005,.04),(.33,.05),(.43,.22),(.42,.42),(.34,.65),(.24,.82),(.0005,.92)],m,b,wob=.05)
    sph((0,-.17,.3),(.27,.28,.2),mat('#8c9670',.4),b)
    for x,y,z,s in((.27,-.08,.72,.1),(.34,.05,.56,.065),(-.3,.05,.65,.085),(.12,.12,.88,.06),(-.36,-.1,.35,.055)): sph((x,y,z),(s,s,s),gl,b)
    faces(r,b,(0,0,.4,.42,.42,.62),ball=mat('#f1ecc0',.3),dx=.135,z=.665,rx=.125,rz=.13,ey=-.245,mz=.44,mw=.21,mcol=DARK(),teeth=bone(),tongue=mat('#7de01a',emit=1.3),bcol=mat('#2f3a2c',.6),bz=.155,bl=.1,bt=.036,Sb=(0,-.03,.5,.42,.36,.6),asym=.6,lid=g2)
    r['head']=b; hands(r,g2,(-.55,-.12,.3),(.55,-.14,.3),.12)
    for s,k in((-1,'handL'),(1,'handR')): shoulder(r,k,(s*.33,0,.55),[tube([(s*.33,0,.55),(s*.5,.02,.5),(s*.55,-.1,.34)],[.075,.065,.07],m,b)])
    # grille d'égout portée comme chapeau
    p=empty('hat',b,(-.03,0,.9),(-8,-10,0)); torus((0,0,.02),.22,.026,diron(),p)
    for i in(-1,0,1): box((i*.1,0,.02),(.03,.4,.03),diron(),p,bevel=.006)
    return r
def ogre(loc=(0,0,0),yaw=0,scale=1.7):
    r=rig('ogre',loc,yaw,scale); b=r.body; m=mat('#a08074',.7); m2=mat('#75564e',.75); 
    feet(r,m2,.24,(.17,.22,.15))
    lathe([(.0005,.13),(.3,.14),(.46,.3),(.5,.52),(.42,.78),(.26,.96),(.0005,1.02)],m,b,wob=.03)
    sph((0,-.2,.46),(.35,.33,.29),mat('#c9a48c',.7),b); sph((0,-.53,.43),(.025,.02,.03),m2,b)
    shell([(.4,.02),(.44,.16),(.462,.29)],mat('#4a3324',.95),b,th=.025,jag=.26,wob=.03); torus((0,0,.3),.468,.03,wood(),b)
    for i in range(5):
        a=math.radians(-90+(i-2)*24); skull(b,bone(),(.36*math.cos(a),.36*math.sin(a)-.02,.79-.05*(2-abs(i-2))),(0,0,math.degrees(a)+90),.17)
    h=empty('head',b,(0,-.14,1.06)); r['head']=h
    sph((0,0,0),(.215,.2,.19),m,h,wob=.01); sph((0,-.08,-.1),(.2,.16,.1),m,h)
    for s in(-1,1):
        lathe([(.5,0),(.42,.5),(.0005,1)],bone(),h,loc=(s*.1,-.215,-.075),scale=(.05,.045,.12),seg=12)
        sph((s*.23,.02,.02),(.05,.03,.07),m,h)
    faces(r,h,(0,0,0,.215,.2,.19),glow=mat('#ff9a1a',emit=2.5),dx=.082,z=.04,rx=.036,rz=.042,mz=-.115,mw=.105,mcol=DARK(),teeth=bone(),tongue=TONG(),bcol=mat('#3f2a26',.85),bz=.068,bl=.07,bt=.027,Sm=(0,-.08,-.1,.2,.17,.12),neutral='determine'); sph((0,-.215,.0),(.04,.04,.035),m2,h)
    for i in range(3): tube([(0,0,.17),(.03*(i-1),0,.25),(.09*(i-1),0,.3)],[.012,.01,.004],void(),h)
    hands(r,m,(-.67,-.17,.36),(.68,-.17,.36),.15)
    for s,k in((-1,'handL'),(1,'handR')): shoulder(r,k,(s*.4,0,.8),[sph((s*.4,0,.8),(.19,.19,.17),m,b),tube([(s*.36,0,.82),(s*.6,.0,.72),(s*.66,-.14,.45)],[.13,.11,.12],m,b,wob=.02)])
    w=empty('weapon',r.main_handR,(0,0,0),(28,16,0)); r['weapon']=w
    lathe([(.06,-.25),(.075,.2),(.15,.7),(.19,1.),(.15,1.14),(.0005,1.17)],wood(),w,wob=.05)
    for i in range(6): a=i*1.05; cyl((.15*math.cos(a),.15*math.sin(a),.75+.07*(i%3)),.03,.004,.13,iron(),w,rot=(0,90,math.degrees(a)),bevel=0)
    return r
def anguille(loc=(0,0,0),yaw=0,scale=1.1):
    r=rig('anguille',loc,yaw,scale); b=r.body; m=mat('#2f5a63',.25); y=mat('#fff07a',emit=6)
    tube([(.5,.45,.05),(.2,.4,.06),(-.12,.2,.1),(0,.05,.35),(.0,.02,.65),(0,-.03,.9)],[.01,.09,.15,.18,.19,.2],m,b,res=8)
    tube([(0,.24,.2),(0,.26,.5),(0,.24,.8),(0,.15,1.08)],[.01,.045,.04,.01],y,b)
    h=empty('head',b,(0,-.1,1.)); r['head']=h
    sph((0,0,0),(.245,.3,.19),m,h); sph((0,-.06,-.12),(.23,.26,.08),mat('#9db8a0',.3),h,rot=(12,0,0))
    faces(r,h,(0,0,0,.245,.3,.19),ball=mat('#f6f3b0',emit=.8),dx=.165,z=.125,rx=.095,rz=.1,ey=-.13,mz=-.07,mw=.17,mcol=DARK(),teeth=bone(),tongue=TONG(),bcol=mat('#16343c',.4),bz=.115,bl=.075,bt=.028,Sb=(0,0,0,.33,.3,.6),lid=m)
    for s in(-1,1): poly([(0,0),(.24,.13),(.2,0),(.26,-.09),(0,-.1)],.02,m,b,loc=(s*.17,0,.62),rot=(0,0,0 if s>0 else 180),bevel=.006)
    plight((0,.3,.8),'#ffe860',3,.1,b)
    return r
MONSTERS=[gobelin,squelette,armure,follet,mutant,anguille,ogre]

def pieuvre(loc=(0,0,0),yaw=0,scale=1.):
    r=rig('pieuvre',loc,yaw,scale); b=r.body; m=mat('#7a3f6e',.35); m2=mat('#5f2f5a',.4)
    lathe([(.0005,0),(1.05,.0),(1.12,.45),(1.3,1.0),(1.15,1.75),(.65,2.2),(.0005,2.32)],m,b,wob=.12)
    faces(r,b,(0,0,1.,1.27,1.25,1.4),ball=mat('#ffc233',emit=.7),dx=.5,z=1.05,rx=.36,rz=.4,ey=-1.0,mz=.6,mw=.36,mcol=DARK(),teeth=bone(),tongue=mat('#d99ab0',.5),bcol=m2,bz=.5,bl=.36,bt=.13,Sb=(0,0,1.,1.35,1.35,1.5),lid=m2)
    c=empty('crown',b,(0,0,2.08)); r['crown']=c; torus((0,0,0),.64,.09,gold(),c)
    for i in range(7): t=i*.9; lathe([(1,0),(.9,.12),(.0005,1)],gold(),c,loc=(.62*math.cos(t),.62*math.sin(t),0),scale=(.1,.1,.42),seg=12)
    for i in range(6):
        a=i*math.pi/3; tube([(1.*math.cos(a),1.*math.sin(a),.25),(1.6*math.cos(a),1.6*math.sin(a),.12),(2.1*math.cos(a+.25),2.1*math.sin(a+.25),.2)],[.3,.2,.03],m,b)
    return r
def tentacule(loc=(0,0,0),yaw=0,scale=1.):
    r=rig('tentacule',loc,yaw,scale); m=mat('#7a3f6e',.35); P=[(0,.1,0),(0,.16,.9),(0,-.02,1.8),(0,-.42,2.5),(0,-.95,2.62),(0,-1.05,2.2)]; W=[.4,.34,.27,.2,.13,.04]
    zs=[0,.8,1.6]; par=r.root; names=['body','mid','tip']; cuts=[(0,2),(1,4),(3,6)]
    for n,(a,b_) in zip(names,cuts):
        o=P[a]; e=empty(n,None,o) if n!='body' else r.body
        if n=='body': e.location=o
        else: e.parent=par; e.location=Vector(o)-prev
        r[n]=e; prev=Vector(o); par=e
        pts=[tuple(Vector(p)-prev) for p in P[a:b_]]; tube(pts,W[a:b_],m,e,res=6)
        for i in range(len(pts)-1):
            for u in(.25,.7):
                q=Vector(pts[i]).lerp(Vector(pts[i+1]),u); w=W[a+i]*(1-u)+W[a+i+1]*u; d=(Vector(pts[i+1])-Vector(pts[i])).normalized(); nrm=Vector((0,-d.z,d.y)); c=q+nrm*w*.92
                sph(tuple(c),(w*.34,w*.34,w*.3),mat('#d99ab0',.5),e,seg=14)
    return r
def dragon(loc=(0,0,0),yaw=0,scale=1.):
    """Vorgath : à l'échelle du jeu (mètres), nez vers -Y, queue vers +Y. Heaume d'un ancien héros coincé sur une corne."""
    r=rig('dragon',loc,yaw,scale); b=r.body; b.location=(0,0,2.); m=mat('#8c2a22',.6,scale=1.6); m2=mat('#5c1a1c',.65,scale=1.6); be=mat('#d98a4a',.7,scale=2.); w=mat('#a8472f',.75,scale=1.4); ho=mat(BONE,.7,scale=3.); ember=mat('#ff6a10',emit=1.1)
    sph((0,.1,0),(1.25,1.9,1.15),m,b,wob=.12)
    for i in range(5):                                   # plaques du ventre, braises entre elles
        y=-1.25+i*.55; k=math.sqrt(max(.1,1-((y-.1)/1.95)**2)); sph((0,y,-.42*k-.12),(.82*k,.36,.72*k),be,b,rot=(-14+7*i,0,0))
        if i<4: sph((0,y+.28,-.42*k-.1),(.8*k,.1,.71*k),ember,b)
    for i in range(6): y=-1.3+i*.52; k=math.sqrt(max(.05,1-((y-.1)/1.9)**2)); poly([(-.24,0),(.24,0),(.06,.52-.04*i)],.13,ho if i%2 else m2,b,loc=(0,y,1.1*k-.08),rot=(10,0,90),bevel=.03)
    box((.5,.5,1.05),(.62,.5,.07),mat('#cdbb94',.9),b,rot=(-16,26,30),bevel=.03); box((.5,.5,1.1),(.12,.42,.05),leath(),b,rot=(-16,26,74),bevel=.02)   # pansement
    # pattes courtes et potelées
    for n,x,y,k in(('jambe_avg',-.95,-.95,.9),('jambe_avd',.95,-.95,.9),('jambe_arg',-1.05,1.15,1.1),('jambe_ard',1.05,1.15,1.1)):
        e=empty(n,b,(x,y,-.55)); r[n]=e
        lathe([(.0005,-1.42),(.36,-1.42),(.42,-1.3),(.34,-1.),(.42,-.5),(.5,0),(.3,.35),(.0005,.42)],m,e,scale=(k,k,1),wob=.05)
        for j in(-1,0,1): lathe([(.5,0),(.42,.5),(.0005,1)],ho,e,loc=(j*.2*k,-.36*k,-1.3),rot=(100,0,0),scale=(.17,.17,.32),seg=12)
    # cou, tête
    c=empty('cou',b,(0,-1.45,.45)); r['cou']=c; tube([(0,.35,-.15),(0,-.2,.35),(0,-.55,.95),(0,-.7,1.45)],[.82,.66,.56,.56],m,c,res=7,wob=.06)
    for i in range(3): sph((0,-.52-.24*i,.02+.42*i),(.5,.3,.26),be,c,rot=(-30,0,0))
    for i in range(2): poly([(-.18,0),(.18,0),(.04,.36)],.11,ho if i else m2,c,loc=(0,.24-.3*i,.78+.45*i),rot=(35,0,90),bevel=.03)
    h=empty('tete',c,(0,-.78,1.55)); r['head']=h
    sph((0,.05,.15),(1.05,.98,.88),m,h,wob=.06); sph((0,-.85,-.22),(.82,.78,.5),m,h,wob=.04); sph((0,-.8,-.5),(.74,.7,.28),be,h)
    for s in(-1,1):
        torus((s*.3,-1.4,.1),.11,.06,m2,h,rot=(50,0,s*14)); sph((s*.3,-1.4,.1),(.09,.08,.09),ember,h,seg=14)
        lathe([(.5,0),(.42,.5),(.0005,1)],ho,h,loc=(s*.56,-1.28,-.36),rot=(0,0,0),scale=(.17,.15,.34),seg=12)       # crocs
        o=lathe([(.0005,-1),(.55,-.5),(.62,0),(.35,.5),(.0005,1)],m2,h,loc=(s*1.2,.2,.1),rot=(0,s*72,-s*18),scale=(.3,.12,.5),seg=18)
    tube([(-.55,.25,.85),(-.8,.55,1.35),(-.75,.8,1.85),(-.5,.85,2.2)],[.25,.2,.12,.015],ho,h,wob=.03)
    tube([(.55,.25,.85),(.82,.5,1.3),(.88,.62,1.62)],[.25,.2,.17],ho,h,wob=.03); sph((.89,.63,1.66),(.16,.16,.09),mat('#b3a27a',.8),h)       # corne cassée
    k=empty('heaume',h,(-.73,.82,1.78)); r['heaume']=k; k.rotation_euler=(math.radians(-12),math.radians(16),math.radians(-14))
    lathe([(.36,-.34),(.38,-.1),(.37,.12),(.24,.34),(.0005,.4)],iron(),k); torus((0,0,-.32),.365,.035,gold(),k); box((0,-.36,.0),(.46,.1,.09),void(),k,bevel=.02); box((0,-.385,-.12),(.07,.06,.36),gold(),k,bevel=.02)
    faces(r,h,(0,.05,.15,1.05,.98,.88),ball=mat('#ffd23a',emit=.95),dx=.46,z=.42,rx=.34,rz=.37,ey=-.66,mz=-.3,mw=.5,mcol=DARK(),teeth=bone(),tongue=TONG(),bcol=m2,bz=.47,bl=.32,bt=.12,
          Sm=(0,-.85,-.22,.82,.78,.5),Sb=(0,-.02,.2,1.15,1.12,1.15),lid=m)
    # queue en trois morceaux, massue d'os au bout
    p=b; P=[(0,1.55,-.15),(0,1.45,-.35),(0,1.35,-.1)]; W=[.85,.62,.42,.24]
    for i in range(3):
        e=empty(f'queue_{i+1}',p,P[i]); r[f'queue_{i+1}']=e; p=e; q=P[i+1] if i<2 else (0,1.3,.35)
        tube([(0,-.25,.03),(0,q[1]*.5,q[2]*.5-.03),(0,q[1]+.05,q[2])],[W[i],(W[i]+W[i+1])/2,W[i+1]],m,e,res=6,wob=.05)
        for u in(.25,.75): poly([(-.16,0),(.16,0),(.04,.36-.06*i)],.1,ho if u>.5 else m2,e,loc=(0,q[1]*u,q[2]*u+(W[i]*(1-u)+W[i+1]*u)-.06),rot=(0,0,90),bevel=.025)
    e=r['queue_3']; sph((0,1.5,.42),(.42,.46,.38),ho,e,wob=.05)
    for i in range(6): a=i*math.pi/3; lathe([(.5,0),(.4,.5),(.0005,1)],ho,e,loc=(.3*math.cos(a),1.5,.42+.28*math.sin(a)),rot=(0,90-math.degrees(a),0),scale=(.2,.2,.42),seg=10)
    # ailes en deux morceaux, rapiécées
    def membrane(pts,par,col):
        n=len(pts); cx=sum(p[0] for p in pts)/n; cy=sum(p[1] for p in pts)/n; v=[(cx,cy,-.1)]+[(x,y,z) for x,y,z in pts]; f=[(0,1+i,1+(i+1)%n) for i in range(n)]
        o=mesh(v,f); q=o.modifiers.new('s','SUBSURF'); q.subdivision_type='SIMPLE'; q.levels=q.render_levels=3; q=o.modifiers.new('t','SOLIDIFY'); q.thickness=.09; q.offset=0; return link(o,col,par,wob=.05)
    for s,g in((-1,'g'),(1,'d')):
        e=empty('aile_'+g,b,(s*.95,-.35,.75)); r['aile_'+g]=e; S=lambda *p:(p[0]*s,p[1],p[2])
        membrane([S(0,-.05,0),S(1.3,-.3,.32),S(2.6,-.55,.5),S(2.75,.5,.42),S(2.9,1.75,.3),S(2.1,1.45,.2),S(1.4,1.75,.1),S(.7,1.35,.02),S(0,1.5,0)],e,w)
        tube([S(-.2,0,-.1),S(1.3,-.33,.36),S(2.6,-.55,.52)],[.3,.21,.2],m,e,res=5); tube([S(1.0,-.2,.3),S(1.3,.8,.24),S(1.4,1.72,.12)],[.12,.09,.05],m2,e)
        z=empty(f'aile_{g}_bout',e,S(2.6,-.55,.5)); r[f'aile_{g}_bout']=z
        membrane([S(0,0,0),S(1.3,-.15,.1),S(2.7,.25,.05),S(3.3,1.,-.1),S(2.5,1.1,-.1),S(2.2,2.1,-.18),S(1.4,1.75,-.18),S(.9,2.6,-.2),S(.3,2.3,-.2),S(.15,1.1,-.1)],z,w)
        for q in([(0,0,0),(1.4,-.17,.13),(3.3,1.,-.08)],[(0,0,0),(1.2,.9,.0),(2.2,2.1,-.16)],[(0,0,0),(.55,1.3,-.06),(.9,2.6,-.18)]): tube([S(*p) for p in q],[.17,.11,.04],m2,z)
        lathe([(.5,0),(.42,.5),(.0005,1)],ho,z,loc=(0,-.1,.02),rot=(70,0,0),scale=(.24,.24,.5),seg=12)
    box((1.75,.75,.3),(.62,.55,.1),mat('#cdbb94',.9),r['aile_d'],rot=(-4,-12,18),bevel=.03)
    for i in range(3): box((1.55+.2*i,.42,.37),(.05,.2,.05),void(),r['aile_d'],rot=(0,-12,18),bevel=.01)
    return r
# ----- Micacaël, l'archange des égouts : à l'échelle du jeu (mètres) -----
CACA='#7d4a26'; CACA2='#5e361b'; TACHE_='#b99a5e'; SLIME='#8fe01a'
def tas(b,m,R0,R1,Z0,Z1,tours,t0,t1,a0=0.,pointe=True,wob=.06):
    """Le tas en tortillon, façon crème glacée : un boudin qui monte en spirale autour d'un cœur plein"""
    n=int(tours*8)+1; P=[];W=[]
    for i in range(n):
        u=i/(n-1); a=a0+u*tours*2*math.pi; rr=R0+(R1-R0)*u; t=t0+(t1-t0)*u; P.append((rr*math.cos(a),rr*math.sin(a),Z0+t0*.8+(Z1-Z0-t0*.8)*u)); W.append(t)
    if pointe: x,y,z=P[-1]; P+=[(x*.35,y*.35,z+t1*1.1),(x*-.5,y*-.5,z+t1*1.9)]; W+=[t1*.62,.012]
    tube(P,W,m,b,res=6,wob=wob)
    lathe([(.0005,Z0),(R0+t0*.35,Z0),(R0+t0*.2,Z0+t0),((R0+R1)/2,(Z0+Z1)/2),(max(.03,R1),Z1),(.0005,Z1+.01)],m,b,wob=wob*.5)
def lunette(p,s=1.):
    """Lunette de toilettes dorée, portée comme une auréole"""
    g=mat('#e8c25a',.35,.5); n=26; pts=[]
    for i in range(n): a=2*math.pi*i/n; pts.append((s*.46*math.cos(a),0,s*(.56*math.sin(a)+(.05 if math.sin(a)>0 else 0))))
    tube(pts,s*.098,g,p,res=5,cyc=True,scale=(1,.62,1))
    for q in(-1,1): cyl((q*s*.15,.0,-s*.66),s*.045,s*.045,s*.12,diron(),p)
def mouches(p,R_,n=5):
    for i in range(n):
        a=i*2*math.pi/n; e=empty('m',p,(R_*math.cos(a),R_*math.sin(a),.22*math.sin(i*2.4)),(0,0,math.degrees(a)+90))
        sph((0,0,0),(.075,.055,.055),mat('#1c2a22',.4),e,seg=10); sph((.07,0,.01),(.035,.045,.04),mat('#e0402a',emit=.7),e,seg=8)
        for q in(-1,1): sph((-.015,q*.06,.055),(.05,.065,.012),mat('#cfe4e8',.3),e,rot=(q*24,0,q*20),seg=8)
def poing(e,m,m2,s,side):
    """Gros poing de matière, quatre doigts serrés et un pouce"""
    sph((0,0,0),(s,s*1.02,s*.95),m,e,wob=.05)
    for i in range(4): sph(((i-1.5)*s*.46,-s*.8,s*.1-abs(i-1.5)*s*.05),(s*.27,s*.36,s*.46),m,e,seg=14,wob=.01)
    sph((-side*s*.5,-s*.86,-s*.38),(s*.5,s*.27,s*.24),m2,e,rot=(0,side*14,0),seg=14)
def micacael(loc=(0,0,0),yaw=0,scale=1.):
    """Phase 1 : homme en camisole jusqu'à la taille, tas de caca en dessous. Il glisse plutôt qu'il ne marche."""
    r=rig('micacael',loc,yaw,scale); b=r.body; m=mat(CACA,.42,scale=3.); m2=mat(CACA2,.45,scale=3.); sk=mat('#d99a72',.65); tk=mat('#d9d2b4',.9,scale=4.); ta=mat(TACHE_,.9)
    tas(b,m,.62,.4,0,1.12,2.3,.33,.2,a0=.6,pointe=False)
    for x,y,z,s in((-.92,-.42,.05,.15),(.98,-.3,.05,.12),(.7,-.86,.04,.13),(-.4,-.98,.04,.1)): sph((x,y,z),(s*1.3,s*1.1,s*.7),m2,b,wob=.03)
    for x,y,z,s in((.5,-.78,.42,.07),(-.62,-.58,.62,.055),(.18,-.72,.88,.05)): sph((x,y,z),(s,s,s),mat(SLIME,emit=.9),b,seg=12)
    # torse : un morceau à part, il plie à la taille sans soulever le tas
    w=empty('torse',b,(0,0,1.08)); r['milieu']=w; t=empty('t',w,(0,0,-1.08))
    # bedaine sous une camisole tachée trop courte
    lathe([(.0005,1.0),(.42,1.02),(.53,1.2),(.52,1.42),(.47,1.68),(.38,1.9),(.2,2.02),(.0005,2.04)],sk,t,scale=(1,.86,1),wob=.02)
    shell([(.545,1.3),(.55,1.42),(.5,1.68),(.41,1.88)],tk,t,th=.045,jag=.06,wob=.02,scale=(1,.88,1))
    for q in(-1,1): tube([(q*.25,-.3,1.8),(q*.24,-.2,1.99),(q*.24,.12,2.0),(q*.25,.27,1.82)],.055,tk,t,res=3)
    sph((0,-.45,1.2),(.045,.03,.05),mat('#8a4a36',.8),t,seg=10)
    S=(0,0,1.5,.55,.49,.6)
    disc(S,oval(-.17,1.56,.13,.1),ta,t,off=.03); disc(S,oval(.2,1.42,.08,.11),m,t,off=.035,bulge=.03); disc(S,oval(.08,1.7,.06,.045),ta,t,off=.03)
    # tête
    h=empty('head',t,(0,-.05,2.0)); r['head']=h
    sph((0,0,.4),(.46,.43,.44),sk,h,wob=.015); sph((0,-.05,.2),(.37,.35,.22),sk,h)
    for q in(-1,1): sph((q*.46,.03,.38),(.08,.07,.12),sk,h,seg=14)
    sph((0,-.46,.33),(.1,.1,.085),mat('#e07a5c',.6),h)
    tas(empty('cheveux',h,(0,.05,.62)),m,.24,.08,0,.36,1.9,.145,.08,a0=2.2)
    faces(r,h,(0,0,.4,.46,.43,.44),ball=mat('#fff3cf',.3),dx=.165,z=.47,rx=.125,rz=.135,ey=-.33,mz=.12,mw=.2,mcol=DARK(),teeth=mat('#e6cf72',.6),tongue=TONG(),bcol=mat(CACA2,.7),bz=.17,bl=.13,bt=.045,Sm=(0,-.05,.2,.37,.37,.25),Sb=(0,0,.45,.48,.46,.5),lid=mat('#b97a58',.7),neutral='determine',nang=10)
    # moustache
    for q in(-1,1): tube([(q*.02,-.435,.275),(q*.13,-.44,.285),(q*.25,-.385,.25),(q*.33,-.31,.33)],[.04,.05,.035,.01],mat(CACA2,.7),h,res=4)
    # bras d'homme, poings de caca
    for s,k in((-1,'handL'),(1,'handR')):
        e=empty('bras',t,(s*.46,0,1.8)); r[k]=e
        sph((0,0,0),(.19,.18,.18),sk,e); tube([(0,0,0),(s*.3,-.02,-.14),(s*.42,-.2,-.42)],[.15,.13,.135],sk,e,wob=.01)
        torus((s*.42,-.2,-.42),.13,.06,m2,e,rot=(28,s*-8,0)); poing(empty('p',e,(s*.44,-.32,-.62)),m,m2,.27,s)
    l=empty('lunette',t,(0,.36,2.5),(-14,0,0)); r['lunette']=l; lunette(l,1.12)
    f=empty('mouches',t,(0,0,2.35)); r['mouches']=f; mouches(f,.98)
    return r
def micacael_volant(loc=(0,0,0),yaw=0,scale=1.):
    """Phase 2 : il n'y a plus d'homme. Un tas entier, furieux, avec des ailes d'ange crasseuses."""
    r=rig('micacael_volant',loc,yaw,scale); b=r.body; m=mat(CACA,.38,scale=3.); m2=mat(CACA2,.42,scale=3.); gl=mat(SLIME,emit=1.2); pl=mat('#d8cda8',.85,scale=5.); pl2=mat('#a98d5c',.85,scale=5.)
    tas(b,m,.78,.16,.1,2.15,3.35,.42,.17,a0=.9)
    sph((0,0,.3),(.95,.95,.3),m,b,wob=.06)
    sph((0,-.55,1.05),(.8,.72,.68),m,b,wob=.02)
    for x,y,z,s in((-.98,-.42,.42,.1),(1.02,-.35,.55,.12),(.55,-.62,1.62,.08),(-.5,-.5,1.75,.07),(-.2,-1.12,.42,.09),(.45,-1.08,.38,.06)): sph((x,y,z),(s,s,s),gl,b,seg=12)
    # gouttes qui pendent dessous
    for i in range(6):
        a=i*1.05+.3; lathe([(.0005,-.42-.12*(i%3)),(.075,-.3-.1*(i%3)),(.05,-.12),(.13,.1),(.0005,.2)],gl if i==2 else m2,b,loc=(.62*math.cos(a),.62*math.sin(a),.14),seg=20)
    faces(r,b,(0,-.55,1.05,.8,.72,.68),ball=mat('#ffd22e',emit=.95),dx=.3,z=1.32,rx=.23,rz=.245,ey=-1.06,mz=.93,mw=.4,mcol=DARK(),teeth=mat('#e6cf72',.6),tongue=gl,bcol=mat('#2f1808',.7),bz=.27,bl=.25,bt=.09,Sb=(0,-.55,1.15,.88,.82,.78),lid=m2,nang=24)
    for s,k in((-1,'handL'),(1,'handR')):
        e=empty('bras',b,(s*1.12,-.42,.85)); r[k]=e; poing(e,m,m2,.34,s)
        for j in range(3): sph((-s*(.3+.1*j),.16+.12*j,.05+.03*j),(.1-.02*j,)*3,m2,e,seg=10)
    # ailes d'ange : trois rangs de plumes, le bout s'articule
    def plume(e,s,x,z,l,w,a,mt,y=0.):
        o=lathe([(.0005,-1.),(.5,-.86),(.92,-.5),(.8,-.1),(.4,.12),(.0005,.16)],mt,e,loc=(s*x,y,z),rot=(0,s*-a,0),scale=(w,.05,l),seg=14)
    for s,g in((-1,'g'),(1,'d')):
        e=empty('aile_'+g,b,(s*.42,.5,1.35),(0,0,s*-14)); r['aile_'+g]=e
        tube([(0,0,0),(s*.5,0,.42),(s*1.05,0,.5)],[.16,.14,.12],pl,e,wob=.02)
        for i in range(4): plume(e,s,.22+.26*i,.2+.09*i,.78+.12*i,.17,14+7*i,pl2 if i==1 else pl,.02)
        for i in range(4): plume(e,s,.2+.26*i,.26+.09*i,.42,.15,16+7*i,pl,-.06)
        z=empty(f'aile_{g}_bout',e,(s*1.05,0,.5)); r[f'aile_{g}_bout']=z
        tube([(0,0,0),(s*.4,0,.02),(s*.72,0,-.12)],[.12,.1,.05],pl,z,wob=.02)
        for i in range(5): plume(z,s,.02+.18*i,-.04-.02*i,1.12-.07*i,.165,34+13*i,pl2 if i in(0,3) else pl,.02)
        for i in range(4): plume(z,s,.04+.19*i,.02-.03*i,.5,.14,36+13*i,pl,-.06)
        for x,q,t in((.35,-.35,.12),(.75,-.1,.1)): sph((s*x,-.1,q),(t,.05,t*1.2),m,e,seg=12,wob=.02)
    l=empty('lunette',b,(0,.42,2.35),(-14,0,0)); r['lunette']=l; lunette(l,1.3)
    f=empty('mouches',b,(0,0,1.9)); r['mouches']=f; mouches(f,1.35,6)
    return r
