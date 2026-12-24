"""Le boss du peintre : le cavalier et son étalon, le chevalier à pied, le Cri, le peintre, sa copie, les quatre toiles et le balcon.
Tout est à l'échelle du jeu (mètres), nez vers -Y. Usage : python peintre.py [nom1,nom2] (écrit les .glb et man_*.json comme export_ue.py)"""
from chars import *
import chars
import sys,random
from math import sin,cos,pi,radians as rad
OR_=lambda:mat('#d9a441',.4,.4); BLEU='#2f4f9a'
def bras(r,side,parent,pos,objs):
    """un bras entier qui pivote à l'épaule ; objs : morceaux posés dans le repère de parent"""
    e=empty('bras',parent,pos); o_=Vector(pos)
    for o in objs: o.parent=e; o.location=Vector(o.location)-o_
    r[side]=e; return e
def main(e,p,s,m):
    h=empty('main',e,p); sph((0,0,0),(s,s*1.05,s*.95),m,h,wob=.01); return h
def larmes(r,S,dx,z,noms=('neutre','attaque','peur','content','touche')):
    """deux ruisseaux et une grosse goutte sous chaque oeil"""
    eau=mat('#7fd0ff',.15,emit=.55)
    for k in noms:
        p=r['visage_'+k]
        for s in(-1,1):
            line(S,[(s*dx,z),(s*dx*1.12,z-.07),(s*dx*1.25,z-.15)],.026,eau,p,off=.012)
            sph((s*dx*1.27,surf(S,s*dx*1.27,z-.17,.03),z-.18),(.034,.03,.044),eau,p,seg=12)
# ------------------------------------------------------------------ le chevalier
def heaume_(h,plume='#2f6ad0'):
    """grand heaume ouvert : la nuit dedans, deux yeux qui brillent"""
    i=iron(); d=diron(); g=OR_()
    lathe([(.0005,-.86),(.62,-.84),(.96,-.5),(1.,0),(.93,.45),(.62,.84),(.0005,1.)],i,h,scale=(.36,.35,.36),wob=.012)
    sph((0,-.12,-.02),(.275,.25,.235),void(),h)
    torus((0,-.315,-.02),.215,.035,g,h,rot=(96,0,0),scale=(1.15,1,1))
    poly([(-.3,.02),(.3,.02),(.36,.17),(.2,.27),(-.2,.27),(-.36,.17)],.05,d,h,loc=(0,-.27,.17),rot=(-52,0,0),bevel=.015)   # visière relevée
    for s in(-1,1): sph((s*.345,-.03,.05),(.05,.06,.06),g,h,seg=14)
    tube([(0,-.05,.34),(0,.04,.55),(0,.24,.68),(0,.44,.6),(0,.52,.42)],[.045,.085,.1,.085,.02],mat(plume,.95),h,wob=.05); tube([(0,.0,.34),(.05,.1,.5),(.07,.28,.55),(.08,.42,.42)],[.03,.06,.07,.01],mat('#1d3f8a',.95),h,wob=.04)
def tete_chevalier(r,parent,loc,pleure):
    h=empty('head',parent,loc); r['head']=h; heaume_(h)
    G=mat('#8fdcff' if pleure else '#ffd27a',emit=2.4); S=(0,-.12,-.02,.275,.25,.235)
    faces(r,h,S,glow=G,dx=.1,z=.02,rx=.05,rz=.07,mz=-.125,mw=.075,mcol=G,bcol=mat('#c9a35a',.8),bz=.095,bl=.055,bt=.018,neutral=None if pleure else 'determine',nang=-26 if pleure else 14)
    if pleure: larmes(r,S,.1,-.03)
    return h
def lance(h,L=1.9):
    """lance de tournoi à rayures, avec un bouchon de liège au bout : sécurité avant tout"""
    w=empty('weapon',h,(0,0,0),(6,0,0)); A,B_=mat('#e8dcc0',.8),mat('#2450a8',.8)
    n=9; z0=-.55; dz=(L+.35)/n
    for i in range(n):
        a=z0+i*dz; k=lambda z:.052*(1-.55*max(0,(z-z0)/(L-z0)))
        cyl((0,0,a),k(a),k(a+dz),dz*1.02,B_ if i%2 else A,w,seg=14,bevel=0)
    lathe([(.045,.0),(.17,-.08),(.19,-.14),(.05,.2),(.045,.24)],iron(),w,loc=(0,0,.16),seg=20); torus((0,0,.04),.17,.018,OR_(),w)
    cyl((0,0,L-.2),.055,.065,.16,mat('#b98a52',.95),w,seg=14,wob=.01)
    poly([(0,0),(.34,.05),(.25,-.06),(.36,-.17),(0,-.2)],.02,OR_(),w,loc=(.03,0,L-.32),bevel=.004)
    return w
def buste(p,z,cape):
    """torse d'acier rond et tabard à la croix"""
    lathe([(.0005,-.02),(.27,-.02),(.33,.1),(.36,.3),(.29,.5),(.13,.6),(.0005,.62)],iron(),p,loc=(0,0,z),wob=.015)
    shell([(.36,.02),(.38,.16),(.385,.32),(.3,.5)],mat('#2450a8',.95),p,th=.025,arc=(-140,-40),seg=16,loc=(0,0,z),wob=.015)
    box((0,-.385,z+.27),(.055,.03,.26),OR_(),p,bevel=.01); box((0,-.388,z+.31),(.18,.03,.055),OR_(),p,bevel=.01)
    torus((0,0,z+.05),.33,.03,leath(),p); torus((0,0,z+.53),.17,.045,diron(),p)
    if cape: shell([(.52,-.12),(.44,.2),(.34,.42),(.17,.56)],mat('#1d3f8a',.95),p,th=.03,arc=(25,155),seg=18,jag=.1,loc=(0,.02,z),wob=.05)
def bras_acier(r,side,parent,sx,z,main_p):
    i=iron(); s=1 if sx>0 else -1; x,y,zz=main_p
    e=bras(r,side,parent,(sx,0,z),[sph((sx,0,z),(.17,.17,.155),i,parent,seg=22),torus((sx,0,z-.05),.14,.022,OR_(),parent),
        tube([(sx,0,z-.02),((sx+x)/2+s*.06,y*.3,(z+zz)/2-.03),(x,y,zz)],[.09,.085,.075],diron(),parent,wob=.01)])
    return main(e,(x-sx,y,zz-z),.105,leath())
def chevalier():
    """À pied, inconsolable. Il a gardé les rênes de son cheval, et sa peluche-cheval sous le bras."""
    r=rig('chevalier',(0,0,0),0); b=r.body; b.location=(0,0,.02)
    feet(r,diron(),.17,(.15,.22,.13))
    for s in(-1,1): cyl((s*.17,0,.1),.1,.12,.3,iron(),b)
    buste(b,.34,True); tete_chevalier(r,b,(0,-.03,1.22),True)
    hG=bras_acier(r,'handL',b,-.38,.78,(-.44,-.2,.42)); hD=bras_acier(r,'handR',b,.38,.78,(.46,-.16,.42)); r['weapon']=lance(hD,1.75)
    tube([(0,0,0),(-.05,-.1,-.18),(.05,-.05,-.34),(-.04,.02,-.46)],[.018,.018,.018,.014],leath(),hG,res=3); torus((-.04,.02,-.5),.05,.014,OR_(),hG,rot=(90,0,0))
    return r
def cavalier():
    r=rig('cavalier',(0,0,0),0); b=r.body; b.location=(0,0,1.32)
    robe=mat('#2b2a38',.55,scale=2.2); robe2=mat('#1d1c27',.6,scale=2.2); crin=mat('#e6dcc4',.95); drap=mat('#2450a8',.95,scale=3); g=OR_()
    # l'étalon : large poitrail, croupe ronde
    sph((0,-.42,.02),(.5,.58,.56),robe,b,wob=.04); sph((0,.5,.04),(.52,.62,.55),robe,b,wob=.04); sph((0,.05,-.04),(.47,.75,.48),robe,b,wob=.03)
    # caparaçon bordé d'or
    shell([(.72,-.62),(.68,-.3),(.67,.05),(.6,.36),(.42,.55),(.1,.66)],drap,b,th=.03,seg=40,jag=.05,loc=(0,.36,.02),scale=(.93,1.16,1),wob=.02)
    torus((0,.36,-.5),.70,.035,g,b,scale=(.95,1.17,1))
    for i in range(10):
        a=2*pi*i/10+.3; poly([(-.06,-.07),(.06,-.07),(0,.09)],.02,g,b,loc=(.68*cos(a),.36+.84*sin(a),-.22),rot=(0,0,math.degrees(a)+90),bevel=.006)
    torus((0,-.62,.05),.44,.05,leath(),b,rot=(72,0,0)); sph((0,-1.02,-.06),(.09,.05,.09),g,b)
    # la selle
    box((0,.06,.55),(.5,.62,.14),leath(),b,bevel=.06); box((0,.36,.7),(.46,.1,.3),leath(),b,bevel=.05); box((0,-.24,.66),(.3,.1,.22),leath(),b,bevel=.05)
    # les jambes, à gros sabots poilus
    for n,x,y in(('jambe_avg',-.27,-.55),('jambe_avd',.27,-.55),('jambe_arg',-.29,.68),('jambe_ard',.29,.68)):
        e=empty(n,b,(x,y,-.28)); r[n]=e
        lathe([(.0005,-.98),(.13,-.98),(.12,-.7),(.1,-.48),(.15,-.2),(.2,.1),(.0005,.24)],robe,e,wob=.02,seg=24)
        lathe([(.0005,-1.03),(.19,-1.03),(.16,-.9),(.13,-.86),(.0005,-.85)],mat('#4a3a2c',.7),e,seg=20); shell([(.2,-.95),(.17,-.86),(.12,-.72)],crin,e,th=.03,seg=20,jag=.05,wob=.04)
    # encolure et tête : naseaux énormes, dents, yeux qui louchent
    c=empty('cou',b,(0,-.78,.28)); r['cou']=c
    tube([(0,.22,-.18),(0,-.08,.22),(0,-.26,.62),(0,-.3,.86)],[.4,.34,.27,.24],robe,c,res=7,wob=.03)
    H_=empty('nez',c,(0,-.4,.93),(20,0,0))
    sph((0,.06,.02),(.24,.3,.25),robe,H_); tube([(0,0,0),(0,-.32,-.12),(0,-.56,-.22)],[.22,.19,.2],robe,H_,res=6); sph((0,-.6,-.23),(.215,.17,.18),mat('#6a5a62',.6),H_)
    for s in(-1,1):
        torus((s*.095,-.735,-.16),.045,.02,robe2,H_,rot=(75,0,s*24)); sph((s*.095,-.73,-.16),(.04,.03,.04),void(),H_,seg=12)
        sph((s*.17,-.13,.17),(.105,.1,.13),mat('#fbf6e4',.35),H_,seg=18); sph((s*.15,-.215,.175),(.036,.026,.045),void(),H_,seg=12)
        lathe([(.5,0),(.42,.4),(.0005,1)],robe,H_,loc=(s*.13,.12,.2),rot=(-14,s*17,0),scale=(.17,.12,.32),seg=16)
        torus((s*.2,-.42,-.17),.07,.016,g,H_,rot=(0,90,0)); tube([(s*.21,-.42,-.17),(s*.36,.1,-.1),(s*.3,.75,.05)],[.017]*3,leath(),H_,res=2)
    for i in range(4): box(((i-1.5)*.075,-.715,-.335),(.068,.045,.085),bone(),H_,bevel=.012)
    tube([(0,-.52,-.35),(0,-.7,-.4),(.04,-.78,-.5)],[.07,.075,.05],TONG(),H_,res=4)
    torus((0,-.38,-.14),.2,.022,leath(),H_,rot=(72,0,0)); torus((0,-.03,.02),.262,.024,leath(),H_,rot=(80,0,0))
    # chanfrein d'acier avec une corne qui se prend pour une licorne
    poly([(-.11,-.2),(.11,-.2),(.13,.12),(0,.2),(-.13,.12)],.05,iron(),H_,loc=(0,-.26,.13),rot=(-62,0,0),bevel=.02); lathe([(.5,0),(.4,.4),(.0005,1)],g,H_,loc=(0,-.2,.21),rot=(38,0,0),scale=(.12,.12,.36),seg=12,smooth=False)
    for i in range(7):   # crinière en mèches
        t=i/6; tube([(0,.1-.36*t+.2,.28+.72*t),(.1*(-1)**i,.3-.36*t+.12,.34+.72*t),(.17*(-1)**i,.4-.36*t+.1,.12+.72*t)],[.085,.09,.015],crin,c,wob=.03)
    tube([(0,-.02,.24),(0,-.24,.3),(.05,-.36,.18)],[.075,.075,.012],crin,H_,wob=.03)
    q=empty('queue_1',b,(0,1.08,.18)); r['queue_1']=q; tube([(0,-.05,0),(0,.22,.08),(.03,.4,-.25),(-.03,.42,-.72)],[.07,.13,.16,.02],crin,q,wob=.06)
    # le chevalier en selle
    u=empty('milieu',b,(0,.08,.6)); r['milieu']=u; buste(u,.0,True); tete_chevalier(r,u,(0,-.03,.88),False)
    for s in(-1,1): tube([(s*.17,.0,.08),(s*.5,-.14,.0),(s*.58,-.12,-.42)],[.15,.14,.11],iron(),u,res=6); sph((s*.55,-.17,-.0),(.13,.14,.13),OR_(),u,seg=18); sph((s*.6,-.2,-.5),(.12,.2,.1),diron(),u,seg=18)
    bras_acier(r,'handL',u,-.37,.43,(-.28,-.4,.1)); hD=bras_acier(r,'handR',u,.37,.43,(.56,-.24,.1)); r['weapon']=lance(hD,2.35)
    return r
# ------------------------------------------------------------------ le Cri
def coups(p,S,cols,n,graine,lo=-.7,hi=.7,a0=-150,a1=-30,l=.2,t=.017):
    """coups de pinceau posés sur une forme : c'est une peinture, on doit le voir"""
    q=random.Random(graine); cx,cy,cz,rx,ry,rz=S
    for i in range(n):
        u=q.uniform(lo,hi); a=rad(q.uniform(a0,a1)); m=mat(cols[i%len(cols)],.6); pts=[]
        for k in range(4):
            v=u+(k-1.5)/3*l/rz; w=a+.16*sin(k*1.5+i); c=math.sqrt(max(.02,1-min(.98,v*v))); pts.append((cx+rx*1.01*c*cos(w),cy+ry*1.01*c*sin(w),cz+rz*v))
        tube(pts,[t*.5,t,t,t*.3],m,p,res=3)
def cri():
    r=rig('cri',(0,0,0),0); b=r.body; nuit=mat('#1c2440',.85,scale=2.5); peau=mat('#d6bd7c',.7,scale=2.6); peau2=mat('#b99a58',.75)
    feet(r,mat('#141a30',.8),.13,(.11,.18,.09))
    # la robe se tord en montant, comme dans le tableau
    tube([(.0,.02,.06),(.05,.02,.34),(-.03,.02,.66),(.0,.0,.92)],[.37,.33,.26,.2],nuit,b,res=9,wob=.05); lathe([(.0005,.04),(.36,.04),(.4,.09),(.33,.24),(.0005,.3)],nuit,b,wob=.05)
    q=random.Random(5)
    for i in range(9):   # longues vagues qui montent, comme le fjord derrière lui
        a=rad(-168+i*19.5); pts=[]
        for k in range(6):
            z=.12+.145*k; w=a+.2*sin(k*1.25+i*.5); R_=.365-.21*max(0,(z-.2))**1.15; pts.append((R_*cos(w)+.045*sin(z*5.6)*(z<.8),.02+R_*sin(w),z))
        tube(pts,[.012,.024,.028,.028,.024,.01],mat(('#33539a','#e0752a','#27407a','#4f86a8')[i%4],.7),b,res=5)
    u=empty('milieu',b,(0,0,.86)); r['milieu']=u; lathe([(.0005,-.08),(.22,-.06),(.27,.1),(.23,.28),(.1,.4),(.0005,.42)],nuit,u,wob=.03); torus((0,-.02,.36),.12,.035,mat('#27407a',.8),u)
    tube([(0,0,.32),(0,-.01,.5)],[.085,.08],peau,u)
    h=empty('head',u,(0,-.02,.78)); r['head']=h; S=(0,0,0,.295,.28,.37)
    lathe([(.0005,-1.),(.3,-.97),(.55,-.72),(.72,-.35),(.95,.12),(1.,.42),(.82,.78),(.45,.97),(.0005,1.02)],peau,h,scale=(.295,.28,.37),wob=.015)
    SV=(0,.0,.06,.29,.275,.33); pass
    O=lambda a,c,z,p,o=.006:disc(SV,oval(0,z,a,c),DARK(),p,off=o)
    faces(r,h,SV,ball=mat('#f8f2dc',.35),dx=.115,z=.1,rx=.082,rz=.1,ey=-.2,bcol=peau2,bz=.135,bl=.06,bt=.02,lid=None,nang=-30)
    for k,(a,c) in {'neutre':(.055,.09),'attaque':(.105,.17),'touche':(.075,.05),'mort':(.05,.11),'content':(.05,.07),'peur':(.07,.12)}.items():
        p=r['visage_'+k]; before=set(D.objects); O(a+.02,c+.02,-.16,p,.002); disc(SV,oval(0,-.16-c*.45,a*.55,c*.3),TONG(),p,off=.014)
        for s in(-1,1): tube([(s*.05,surf(SV,.05,-.0,.004),-.0),(s*.035,surf(SV,.035,-.03,.006),-.03)],[.012,.008],DARK(),p,res=2)
        if k!='neutre':
            for o in set(D.objects)-before: o.hide_render=True
    for n,s in(('handL',-1),('handR',1)):
        e=bras(r,n,u,(s*.24,0,.24),[tube([(s*.22,0,.25),(s*.43,-.12,.3),(s*.31,-.2,.56)],[.1,.095,.065],nuit,u,wob=.02)])
        m=empty('main',e,(s*-.005,-.225,.4),(14,s*-8,s*-34)); sph((0,0,.0),(.08,.05,.11),peau,m)
        for i in range(4): tube([((i-1.5)*.036,-.01,.06),((i-1.5)*.042,-.02,.17+.015*(i in(1,2)))],[.024,.02],peau,m,res=4)
        tube([(-s*.05,-.02,-.02),(-s*.11,-.03,.05)],[.026,.02],peau,m,res=4)
    return r
# ------------------------------------------------------------------ le peintre et sa copie
TACHES=('#d8232a','#f2a01e','#2a6ad0','#3fa24a','#7a3aa8','#f0e6d0')
def pinceau(h,L,k=1.):
    w=empty('weapon',h,(0,0,0),(14,10,0))
    cyl((0,0,-.35*k),.024*k,.034*k,L+.35*k,mat('#8a4a22',.45),w,seg=16); cyl((0,0,L-.02),.045*k,.06*k,.17*k,OR_(),w,seg=20)
    lathe([(.0005,0),(.062,.02),(.105,.13),(.085,.27),(.03,.4),(.0005,.46)],mat('#f4ead2',.6,emit=0),w,loc=(.0,0,L+.13*k),scale=k,wob=.02,seg=22); return w
def palette(h,k=1.):
    e=empty('p',h,(-.03,-.12*k,.05*k),(-62,8,-10)); pts=[]
    for i in range(24): a=2*pi*i/24; q=1-.16*max(0,cos(a-.4))**8; pts.append((.3*k*q*cos(a),.225*k*q*sin(a)))
    poly(pts,.035*k,mat('#b9824a',.6,scale=3),e,bevel=.01)
    for i,c in enumerate(TACHES): a=rad(65+i*38); sph((.2*k*cos(a),-.032*k,-.145*k*sin(a)),(.052*k,.028*k,.045*k),mat(c,.3),e,seg=14,wob=.015)
def _peintre(copie):
    r=rig('peintre',(0,0,0),0,1.42 if copie else 1.); b=r.body
    blouse=mat('#3d6fae' if copie else '#d9cfb8',.85,scale=3); pli=mat('#274a80' if copie else '#b8ab8e',.9); peau=mat('#c9a77a' if copie else '#dd9f7c',.65,scale=2.5); poil=mat('#23315e' if copie else '#2a1c18',.7); echarpe=mat('#f0a024' if copie else BLEU,.95)
    feet(r,mat('#4a2c1c',.5),.13,(.12,.21,.1),-.05)
    for s in(-1,1): cyl((s*.13,0,.06),.075,.085,.24,mat('#34343f',.9),b)
    lathe([(.0005,.2),(.32,.2),(.37,.24),(.33,.42),(.27,.6),(.19,.76),(.1,.82),(.0005,.83)],blouse,b,wob=.03)
    shell([(.4,.17),(.36,.3),(.33,.42)],blouse,b,th=.03,jag=.05,seg=36,wob=.04)
    for i in range(3): sph((.0,-.345+.035*i,.36+.13*i),(.028,.02,.028),OR_(),b,seg=12)
    q=random.Random(4)
    for i in range(15):   # taches de peinture
        a=rad(q.uniform(-175,-5)); z=q.uniform(.25,.62); R_=.395-.28*(z-.2)**1.25; t=q.uniform(.028,.062); sph(((R_-.022)*cos(a),(R_-.022)*sin(a),z),(t,t*.42,t*q.uniform(.9,1.5)),mat(TACHES[i%6],.35),b,rot=(0,0,math.degrees(a)+90),seg=12)
    tube([(-.17,-.06,.79),(0,-.19,.75),(.17,-.06,.79),(0,.15,.82)],.065,echarpe,b,cyc=True,wob=.02); tube([(.09,-.17,.74),(.2,-.29,.6),(.17,-.33,.42)],[.045,.06,.05],echarpe,b,wob=.03)
    h=empty('head',b,(0,-.02,1.1)); r['head']=h; S=(0,0,0,.285,.27,.275)
    sph((0,0,0),(.285,.27,.275),peau,h,wob=.015)
    for s in(-1,1): sph((s*.285,.02,-.02),(.05,.045,.075),peau,h,seg=16); tube([(s*.2,.1,.1),(s*.29,.1,-.02),(s*.25,.14,-.14)],[.09,.08,.03],poil,h,wob=.03)
    sph((0,.12,.02),(.27,.2,.24),poil,h,wob=.03)
    tube([(0,-.25,.02),(0,-.38,-.045),(0,-.3,-.075)],[.035,.062,.045],mat('#c47a5c' if not copie else '#b0854c',.6),h,res=6)     # grand nez
    for s in(-1,1): tube([(s*.02,-.29,-.105),(s*.13,-.29,-.125),(s*.25,-.25,-.07),(s*.29,-.25,.03),(s*.235,-.27,.05)],[.036,.034,.02,.013,.008],poil,h,res=5)    # moustache en guidon
    tube([(0,-.235,-.225),(0,-.265,-.3),(.015,-.27,-.39)],[.045,.04,.006],poil,h)
    faces(r,h,S,ball=mat('#fbf6e6',.3),dx=.105,z=.075,rx=.078,rz=.092,ey=-.2,mz=-.17,mw=.062,mcol=DARK(),teeth=bone(),tongue=TONG(),bcol=poil,bz=.125,bl=.07,bt=.026,lid=peau,asym=1.12,nang=8)
    c=empty('pot',h,(0,.02,.2),(-10,14,0)); r['pot']=c; m=mat('#7a1f3a' if not copie else '#b3341f',.9); sph((.05,.0,.06),(.35,.33,.1),m,c,wob=.03); sph((.05,0,.155),(.03,.03,.05),m,c,seg=12); torus((0,0,.0),.24,.028,mat('#5a1428' if not copie else '#7d2412',.9),c)
    for n,s,p in(('handL',-1,(-.43,-.24,.5)),('handR',1,(.43,-.22,.5))):
        e=bras(r,n,b,(s*.24,0,.72),[tube([(s*.2,0,.72),(s*.4,-.05,.62),(p[0],p[1]+.05,p[2]+.02)],[.1,.105,.1],blouse,b,wob=.025),torus((p[0],p[1]+.04,p[2]+.01),.08,.03,pli,b,rot=(60,0,0))])
        k=main(e,(p[0]-s*.24,p[1]-.03,p[2]-.72),.085,peau)
        if s<0: palette(k)
        else: r['weapon']=pinceau(k,.55,.85 if not copie else 1.15)
    if copie:
        # il est sorti si vite qu'il a emporté son cadre
        coups(b,(0,0,.45,.36,.36,.42),('#5a92d0','#f0c040','#1d3a70','#8fc0e8'),22,9,-.5,.7,l=.2,t=.018); coups(h,(0,0,0,.287,.272,.277),('#e8c890','#a87f4c','#7f9a6a'),12,6,-.35,.5,-175,-5,l=.1,t=.011)
        f=empty('cadre',b,(0,.02,.8),(8,-9,4)); g=OR_(); a=.43
        for i in range(4): t=i*90; x,y=a*cos(rad(t)),a*sin(rad(t)); box((x,y,0),(.12,a*2+.14,.1),g,f,rot=(0,0,t),bevel=.03,wob=.02)
        for sx in(-1,1):
            for sy in(-1,1): sph((sx*a,sy*a,.01),(.1,.1,.08),g,f,seg=14)
        for i in range(9): t=rad(i*40+10); poly([(-.07,0),(.07,0),(q.uniform(-.03,.03),.17)],.012,mat('#e8dcc0' if i%2 else '#3d6fae',.9),f,loc=(.4*cos(t),.4*sin(t),.0),rot=(-50,0,math.degrees(t)-90),bevel=.003)
    return r
def peintre(): return _peintre(False)
def peintre_copie(): return _peintre(True)
# ------------------------------------------------------------------ les toiles, contre le mur (y = 0), bas du cadre à 12 cm du sol
# dimensions intérieures ; le cadre ajoute 27 cm de chaque côté. Hauteurs reprises dans AArcPeintre::CanvasCenter (ArcPeintre.cpp).
TAILLES={'toile_cavalier':(3.66,2.62),'toile_cri':(3.06,2.3),'toile_foule':(3.66,2.62),'toile_portrait':(3.2,4.0)}
W_=H_T=CZ=0.
def toile(n,silhouette):
    global W_,H_T,CZ
    W_,H_T=TAILLES[n]; CZ=.12+.27+H_T/2
    r=rig(n,(0,0,0),0); b=r.body; g=mat('#d9a441',.42,.25,scale=3); g2=mat('#a8741e',.5,.25,scale=3)
    box((0,-.025,CZ),(W_+.1,.05,H_T+.1),mat('#e9dfc6',.95,scale=2),b,bevel=0)
    for z in(-1,1):
        box((0,-.12,CZ+z*(H_T/2+.13)),(W_+.52,.24,.27),g,b,bevel=.06,wob=.03); box((0,-.2,CZ+z*(H_T/2+.03)),(W_+.1,.1,.07),g2,b,bevel=.02)
    for x in(-1,1):
        box((x*(W_/2+.13),-.12,CZ),(.27,.24,H_T+.3),g,b,bevel=.06,wob=.03); box((x*(W_/2+.03),-.2,CZ),(.07,.1,H_T+.1),g2,b,bevel=.02)
        for z in(-1,1):
            c=(x*(W_/2+.13),-.2,CZ+z*(H_T/2+.13)); sph(c,(.21,.12,.21),g,b,wob=.03); tube([(c[0]-x*.12,-.26,c[2]),(c[0]-x*.32,-.27,c[2]+z*.07),(c[0]-x*.46,-.26,c[2]-z*.02)],[.06,.05,.02],g,b,res=4); tube([(c[0],-.26,c[2]-z*.12),(c[0]+x*.06,-.27,c[2]-z*.32),(c[0]-x*.02,-.26,c[2]-z*.46)],[.06,.05,.02],g,b,res=4)
    sph((0,-.24,CZ+H_T/2+.2),(.2,.1,.16),g,b); skull(b,bone(),(0,-.3,CZ+H_T/2+.18),(-6,0,0),.42,0)
    box((0,-.27,CZ-H_T/2-.13),(.62,.04,.15),mat('#8a5a14',.35,.5),b,bevel=.015)
    silhouette(b,mat('#b9ad93',.95))
    p=empty('milieu',b,(0,-.09,CZ)); r['milieu']=p; return r,p
def fond(p,cols,f,n=11,t=.17,y=-.02):
    """ciel ou décor en longs coups de pinceau ondulés, de bas en haut ; f(u,k) décale la bande k"""
    box((0,.0,0),(W_,.05,H_T),mat(cols[0],.9),p,bevel=0); dz=H_T/n
    for k in range(n):
        z=-H_T/2+dz*(k+.5); pts=[(-W_/2+.05+(W_-.1)*i/6,y,max(-H_T/2+.08,min(H_T/2-.08,z+f(i/6,k)))) for i in range(7)]; tube(pts,[t*.75]+[t]*5+[t*.75],mat(cols[k%len(cols)],.75),p,res=4,scale=(1,.35,1),wob=.02)
def t_cheval(p,m,m2,y,s=1.):
    """étalon cabré, de profil"""
    a=empty('chev',p,(0.,y,-.25),(0,0,0),s); K=(1,.45,1)
    tube([(.55,0,-.55),(.3,0,-.15),(-.12,0,.3),(-.3,0,.62)],[.3,.36,.33,.22],m,a,scale=K); tube([(-.28,0,.55),(-.45,0,.86),(-.72,0,.92),(-.92,0,.72)],[.21,.17,.14,.11],m,a,scale=K)
    tube([(.55,0,-.6),(.72,0,-.9),(.52,0,-1.25)],[.2,.11,.07],m,a,scale=K); tube([(.35,0,-.55),(.42,0,-.95),(.2,0,-1.27)],[.18,.1,.07],m2,a,scale=K)
    tube([(-.25,0,.35),(-.62,0,.28),(-.72,0,-.02)],[.14,.09,.06],m,a,scale=K); tube([(-.15,0,.2),(-.5,0,.02),(-.45,0,-.26)],[.13,.09,.06],m2,a,scale=K)
    tube([(.72,0,-.5),(1.02,0,-.35),(1.05,0,-.85)],[.07,.13,.02],mat('#e6dcc4',.9),a,scale=K)
    for i in range(4): tube([(-.22-.07*i,-.05,.68+.09*i),(-.02-.08*i,-.08,.8+.08*i),(.08-.08*i,-.05,.62+.08*i)],[.07,.07,.01],mat('#e6dcc4',.9),a,scale=K)
    sph((-.72,-.09,1.0),(.05,.04,.06),mat('#fbf6e4',.4),a,seg=12); sph((-.74,-.13,1.0),(.02,.02,.025),void(),a,seg=8); return a
def ombre(pts): return lambda b,m:poly([(x,z+CZ) for x,z in pts],.02,m,b,loc=(0,-.078,0),bevel=0)
def toile_cavalier():
    r,p=toile('toile_cavalier',ombre([(-1.0,.1),(-.85,.45),(-.55,.4),(-.4,.95),(.0,1.),(.15,.4),(1.0,-.35),(.6,-1.15),(.1,-1.15),(-.1,-.3),(-.7,-.1)]))
    fond(p,('#3d5a78','#5f86a0','#2c4460','#e0a050','#7fa0b0'),lambda u,k:.1*sin(u*5+k*1.3),t=.17)
    poly([(-1.8,-1.28),(-1.8,-.85),(-.7,-.7),(.6,-.95),(1.8,-.6),(1.8,-1.28)],.12,mat('#5b6b2c',.9),p,loc=(0,-.05,0),wob=.03)
    for x,z,k in((1.25,.75,.3),(1.32,.75,.19)): sph((x,-.03,z),(k,.05,k),mat('#e8b23a' if k>.2 else '#f6dc8a',.7),p,seg=20)
    for x,k in((-1.45,.3),(-1.2,.2),(1.45,.24)): tube([(x,-.08,-.85),(x,-.1,-.85+k*2)],[k*.55,.02],mat('#2f5a3a',.9),p,res=3,scale=(1,.5,1))
    a=t_cheval(p,mat('#2b2a38',.5),mat('#1d1c27',.6),-.12,.84); a.location.z=-.12; i=iron()
    tube([(.12,-.1,.42),(.02,-.12,.92)],[.23,.2],i,a,scale=(1,.5,1)); sph((.0,-.08,1.22),(.2,.12,.21),i,a); box((-.09,-.2,1.22),(.17,.04,.06),void(),a,bevel=.01); tube([(.05,-.08,1.42),(.25,-.08,1.55),(.42,-.08,1.35)],[.04,.08,.02],mat('#2f6ad0',.9),a)
    tube([(.75,-.2,.45),(-.3,-.2,1.05),(-1.02,-.18,1.45)],[.05,.04,.015],mat('#2450a8',.8),a); tube([(.1,-.12,.35),(-.12,-.2,.0),(-.2,-.2,-.25)],[.13,.1,.08],i,a,scale=(1,.7,1)); return r
def toile_cri():
    r,p=toile('toile_cri',ombre([(-.42,-1.12),(-.32,-.4),(-.4,.0),(-.3,.5),(0,.66),(.3,.5),(.4,.0),(.32,-.4),(.48,-1.12)]))
    c=('#d9481c','#f08a24','#e8b23a','#c9341a'); X=W_/2-.06; box((0,0,0),(W_,.05,H_T),mat('#1f3560',.9),p,bevel=0)
    for k in range(7): z=.16+.15*k; tube([(-X+2*X*i/8,-.02,min(H_T/2-.07,z+.1*sin(i*1.05+k*.55)+.012*i)) for i in range(9)],[.075]+[.095]*7+[.075],mat(c[k%4],.75),p,res=4,scale=(1,.4,1),wob=.02)
    for k in range(6): z=.02-.17*k; tube([(-X+2*X*i/7,-.02,max(-H_T/2+.08,z+.13*sin(i*.9-k*.4)-.02*i)) for i in range(8)],.09,mat(('#27457e','#3f6aa8','#1b2d55','#4f8a9a')[k%4],.75),p,res=4,scale=(1,.4,1),wob=.02)
    poly([(-X,-H_T/2+.02),(-X,-.12),(X,-.98),(X,-H_T/2+.02)],.1,mat('#7a4a28',.9),p,loc=(0,-.05,0))   # le pont
    for k in range(3): tube([(-X,-.12,-.36-.24*k),(X-.9*k,-.12,-1.06-.02*k)],.026,mat('#4a2a18',.9),p,res=3)
    for k in range(2): tube([(-X,-.15,.2-.19*k),(X,-.15,-.66-.13*k)],.045,mat('#a8662e',.85),p,res=4)
    for x,z in((-1.22,.12),(-.98,.03)): tube([(x,-.14,z-.42),(x,-.14,z)],[.07,.05],mat('#141a30',.9),p,res=4); sph((x,-.14,z+.06),(.045,.04,.055),mat('#141a30',.9),p,seg=10)
    q0=empty('perso',p,(.2,0,.3),(0,0,0),.82)
    n=mat('#1c2440',.85); s=mat('#d6bd7c',.7); tube([(0,-.16,-1.68),(-.1,-.18,-1.1),(.02,-.18,-.6)],[.36,.29,.23],n,q0,scale=(1,.5,1),wob=.03); S=(0,-.22,-.05,.25,.16,.34); sph(S[:3],S[3:],s,q0)
    disc(S,oval(0,-.19,.06,.1),DARK(),q0,off=.01)
    for q in(-1,1): sph((q*.1,-.36,.04),(.06,.03,.075),mat('#f8f2dc',.4),q0,seg=12); sph((q*.1,-.39,.04),(.02,.015,.025),void(),q0,seg=8); tube([(q*.2,-.2,-.68),(q*.43,-.24,-.5),(q*.27,-.28,-.12)],[.1,.08,.055],n,q0,res=4); tube([(q*.27,-.29,-.2),(q*.24,-.3,.06)],[.06,.035],s,q0,res=4)
    return r
def toile_foule():
    r,p=toile('toile_foule',lambda b,m:[sph((x,-.06,CZ+z),(.22,.02,.26),m,b,seg=16) for x,z in((-1.4,-.75),(-.8,-.6),(-.2,-.8),(.4,-.65),(1.0,-.75),(1.45,-.5),(-1.1,.1),(-.4,.15),(.3,.1),(.95,.2),(-.7,.75),(.1,.8),(.8,.75))])
    fond(p,('#5a2a4a','#7a3a3a','#40284a','#a8542e'),lambda u,k:.07*sin(u*7+k),t=.17); q=random.Random(12)
    yeux=mat('#ffe27a',emit=.8)
    for l,(z,n,s,y) in enumerate(((.8,7,.18,-.05),(.36,6,.23,-.1),(-.18,6,.28,-.16),(-.78,5,.36,-.24))):
        for i in range(n):
            x=(-W_/2+.24)+(W_-.48)*(i+(.0 if n>4 else .0))/(n-1)+q.uniform(-.05,.05); zz=z+q.uniform(-.09,.09); k=(i+l*2)%4; t=s
            if k==0:    # gobelin
                m=mat('#6f8f35',.75); sph((x,y,zz),(t,.16,t*.85),m,p,seg=20)
                for e in(-1,1): tube([(x+e*t*.8,y,zz+.02),(x+e*t*1.45,y-.02,zz+t*.45)],[t*.28,.01],m,p,res=4)
            elif k==1: skull(p,bone(),(x,y-.02,zz),(-4,0,0),t*3.2,0); continue
            elif k==2:  # armure
                m=iron(); sph((x,y,zz),(t*.9,.17,t),m,p,seg=20); box((x,y-.17,zz+.03),(t*1.2,.04,t*.24),void(),p,bevel=.01); tube([(x,y,zz+t),(x+.1,y,zz+t*1.45)],[.05,.02],mat('#2f6ab0',.9),p,res=3)
            else:       # mutant
                m=mat('#8fae3a',.5); sph((x,y,zz),(t*1.05,.18,t*.95),m,p,seg=20); sph((x+t*.5,y-.1,zz+t*.6),(t*.3,.09,t*.28),mat('#c8e04a',.35),p,seg=12)
            for e in(-1,1): sph((x+e*t*.38,y-.175,zz+t*.1),(t*.2,.035,t*.24 if k!=2 else t*.09),yeux if k in(2,) else mat('#fbf3d0',.4),p,seg=12); k!=2 and sph((x+e*t*.34,y-.205,zz+t*.08),(t*.08,.02,t*.1),void(),p,seg=8)
            if k!=2: S=(x,y,zz,t,.17,t); disc(S,oval(x,zz-t*.42,t*.4,t*.17),DARK(),p,off=.012); [box((x+e*t*.16,y-.175,zz-t*.36),(t*.13,.03,t*.14),bone(),p,bevel=.005) for e in(-1,1)]
    return r
def toile_portrait():
    r,p=toile('toile_portrait',ombre([(-1.1,-1.7),(-1.,-1.),(-.45,-.65),(-.62,.0),(-.6,.6),(-.9,.95),(-.3,1.3),(.5,1.25),(.9,.9),(.6,.55),(.62,.0),(.45,-.65),(1.,-1.),(1.1,-1.7)]))
    box((0,0,0),(W_,.05,H_T),mat('#2a4f8a',.9),p,bevel=0)
    for cx,cz,n,c in((-.95,1.35,4,('#f0c040','#8fc0e8','#3d6fae')),(1.05,1.0,3,('#8fc0e8','#f0c040','#5a92d0')),(-1.1,-.15,3,('#5a92d0','#8fc0e8','#1d3a70')),(1.12,-.4,3,('#f0c040','#5a92d0','#8fc0e8'))):   # tourbillons
        for k in range(n):
            R0=.13+.14*k; pts=[(max(-1.52,min(1.52,cx+R0*(1+.1*t/6)*cos(t*pi/3+k))),-.025,max(-1.92,min(1.92,cz+R0*(1+.1*t/6)*sin(t*pi/3+k)))) for t in range(6)]; tube(pts,.05,mat(c[k%3],.7),p,res=4,scale=(1,.45,1))
    grand=p; p=empty('buste',grand,(0,0,-.06),(0,0,0),1.17)
    bl=mat('#d9cfb8',.85); tube([(-.95,-.1,-1.62),(-.55,-.12,-1.02),(0,-.14,-.88),(.55,-.12,-1.02),(.95,-.1,-1.62)],[.2,.3,.32,.3,.2],bl,p,scale=(1,.45,1),wob=.03); sph((0,-.06,-1.45),(.9,.16,.42),bl,p); poly([(-1.1,-1.66),(-.9,-1.2),(-.5,-.85),(.5,-.85),(.9,-1.2),(1.1,-1.66)],.16,bl,p,loc=(0,-.07,0)); [sph((x,-.27,z),(.07,.03,.07),mat(k,.35),p,seg=12) for x,z,k in((-.45,-1.3,'#d8232a'),(-.3,-1.45,'#f2a01e'),(.4,-1.25,'#2a6ad0'),(.55,-1.45,'#3fa24a'))]
    tube([(-.4,-.18,-.72),(0,-.24,-.82),(.4,-.18,-.72)],.15,mat(BLEU,.95),p,scale=(1,.6,1),wob=.03)
    sk=mat('#dd9f7c',.65); po=mat('#2a1c18',.7); S=(0,-.12,.05,.6,.26,.66); sph((0,-.06,.1),(.7,.2,.66),po,p,wob=.04); sph(S[:3],S[3:],sk,p)
    m=mat('#7a1f3a',.9); sph((.12,-.16,.78),(.85,.28,.27),m,p,rot=(0,8,0),wob=.04); sph((.15,-.2,1.07),(.06,.06,.08),m,p,seg=12)
    for q in(-1,1):
        sph((q*.24,-.36,.2),(.15,.06,.17),mat('#fbf6e6',.35),p,seg=18); sph((q*.22,-.415,.18),(.05,.03,.06),void(),p,seg=12); line(S,[(q*.1,.36),(q*.25,.45),(q*.42,.4)],.045,po,p,off=.03)
        tube([(q*.03,-.44,-.17),(q*.3,-.4,-.24),(q*.62,-.28,-.12),(q*.7,-.28,.1),(q*.55,-.32,.12)],[.08,.075,.05,.03,.018],po,p,res=5)
    tube([(0,-.38,.12),(0,-.56,-.04),(0,-.44,-.1)],[.08,.14,.1],mat('#c47a5c',.6),p); tube([(0,-.32,-.45),(0,-.34,-.62),(.03,-.32,-.84)],[.1,.09,.012],po,p); disc(S,oval(0,-.33,.13,.035),DARK(),p,off=.02); return r
# ------------------------------------------------------------------ le balcon (croquis de Benjamin) : demi-rond de 5 m de large et 2 m d'avancée, plancher à z = 0
def balcon():
    r=rig('balcon',(0,0,0),0); b=r.body; p1=mat('#7a6a80',.9,scale=2); p2=mat('#5f5268',.9,scale=2); g=OR_(); dr=mat('#8e1a2c',.95,scale=3)
    A,P_=2.5,2.0; at=lambda t,k=1.,z=0.:(A*k*cos(t),-P_*k*sin(t),z)
    def dalle(k,z0,z1,m,n=30):
        v=[at(pi*i/n,k,z) for z in(z0,z1) for i in range(n+1)]; N=n+1
        f=[(i,i+1,N+i+1,N+i) for i in range(n)]+[tuple(range(n,-1,-1)),tuple(range(N,2*N)),(n,0,N,N+n)]; link(mesh(v,f),m,b,bevel=.03,smooth=False)
    dalle(1.,-.2,.0,p1); dalle(.93,-.34,-.2,p2); dalle(.84,-.46,-.34,p1)
    tube([at(pi*i/16,1.01,-.1) for i in range(17)],.055,g,b,res=3)
    for i in range(9):   # lames de plancher, coupées en rond
        x=(i-4)*.5; d=P_*.9*math.sqrt(max(0,1-(abs(x)/2.42)**2)); d>.25 and box((x,-d/2-.02,.012),(.47,d,.03),mat(('#8a6440','#7a5636')[i%2],.85),b,bevel=.012)
    for x in(-2.05,2.05):   # consoles sur les côtés seulement : le Cri est accroché dessous
        tube([(x,-.05,-1.15),(x,-.35,-1.),(x*.98,-.62,-.7),(x*.94,-.8,-.4)],[.17,.19,.18,.15],p1,b,scale=(.8,1,1),wob=.03); sph((x*.95,-.8,-.52),(.15,.17,.15),g,b)
    tube([at(pi*i/18,.96,.62) for i in range(19)],.075,g,b,res=3,wob=.01)
    for i in range(23):
        t=pi*(i+.5)/23; lathe([(.0005,0),(.09,0),(.09,.06),(.045,.12),(.085,.26),(.045,.4),(.08,.48),(.08,.56),(.0005,.57)],p1,b,loc=at(t,.96),seg=12)
    for t in(.06,pi/2-.55,pi/2+.55,pi-.06): box(at(t,.96,.34),(.24,.24,.68),p2,b,rot=(0,0,-math.degrees(t)),bevel=.04); sph(at(t,.96,.78),(.16,.16,.16),g,b)
    for t in(pi/2-1.02,pi/2,pi/2+1.02):   # tentures sur la rambarde
        v=[];f=[]; n=9; w=.3 if t!=pi/2 else .34
        for j,z in enumerate((.7,.25,-.12,-.4)):
            for i in range(n): u=i/(n-1)*2-1; v.append(at(t+u*w*(1-.04*j),1.045+.012*sin(i*2.6)*(j>0),z-(.24*(1-abs(u)) if j==3 else 0)))
        for j in range(3):
            for i in range(n-1): a=j*n+i; f.append((a,a+n,a+n+1,a+1))
        o=mesh(v,f); s=o.modifiers.new('t','SOLIDIFY'); s.thickness=.04; link(o,dr,b,sub=1,wob=.02)
        e=empty('ecu',b,at(t,1.075,.12),(0,0,90-math.degrees(t))); poly([(-.12,-.1),(.12,-.1),(.16,.05),(0,.17),(-.16,.05)],.04,g,e,bevel=.015)
    for i,(x,y) in enumerate(((-1.75,-.35),(-1.45,-.28),(1.75,-.38),(1.45,-.3),(-1.6,-.7))):   # pots de couleur
        cyl((x,y,.02),.12,.14,.22,iron(),b,seg=18); c=mat(TACHES[i],.3); sph((x,y,.24),(.125,.125,.04),c,b,seg=16); tube([(x+.1,y-.08,.24),(x+.11,y-.11,.12),(x+.11,y-.12,.05)],[.03,.03,.035],c,b,res=3)
    for i in range(8): q=random.Random(i); sph((q.uniform(-1.5,1.5),q.uniform(-1.4,-.4),.028),(q.uniform(.08,.18),q.uniform(.07,.15),.012),mat(TACHES[i%6],.3),b,seg=14)
    cyl((0,-1.1,.0),.62,.56,.3,mat('#7a5636',.85),b,seg=28,bevel=.03); torus((0,-1.1,.27),.57,.03,g,b)   # l'estrade du peintre
    return r
PERSOS={'cavalier':(cavalier,14500),'chevalier':(chevalier,8500),'cri':(cri,8500),'peintre':(peintre,9500),'peintre_copie':(peintre_copie,12500)}
SALLE={'toile_cavalier':(toile_cavalier,5200),'toile_cri':(toile_cri,5600),'toile_foule':(toile_foule,6500),'toile_portrait':(toile_portrait,6000),'balcon':(balcon,8000)}
if __name__=='__main__':
    import export_ue as X,json
    for n,(f,bud) in {**PERSOS,**SALLE}.items():
        if len(sys.argv)>1 and n not in sys.argv[1].split(','): continue
        X.TACHE=5.5 if n in PERSOS else 3.
        e=X.export(n,f,None,bud,'personnages' if n in PERSOS else 'decor'); json.dump(e,open(f'/home/user/art/man_{"" if n in PERSOS else "z_"}{n}.json','w')); print('OK',n,e['triangles_affiches'],e['hauteur_totale_m'],[(o['nom'],o['parent'],o['triangles']) for o in e['objets'] if o['nom'][:6]!='visage' or o['visible_au_depart']],flush=True)
