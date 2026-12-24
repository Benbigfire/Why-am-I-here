"""Le Maître de forge et son arène : le troll, le même en feu (dernière phase), l'enclume, le fourneau, les bassins et la lave.
Tout est à l'échelle du jeu (mètres), nez vers -Y. Usage : python forge.py [nom1,nom2] (écrit les .glb et man_*.json comme export_ue.py)"""
from chars import *
import chars
import sys,random
from math import sin,cos,pi,radians as rad
LAVE='#ff6206'; VIF='#ffa01c'; BLANC='#ffd870'
lave=lambda e=.5:mat(LAVE,.6,emit=e); vif=lambda e=.75:mat(VIF,.6,emit=e); blanc=lambda e=1.1:mat(BLANC,.6,emit=e)
FONTE=lambda:mat('#3b3a42',.55,.4,scale=3); FONTE2=lambda:mat('#26252c',.6,.35,scale=3); LAITON=lambda:mat('#b8792e',.4,.7,scale=3); ACIER=lambda:mat('#9aa0aa',.42,.5,scale=3)
CUIR=lambda:mat('#6e3d22',.8,scale=3); CUIR2=lambda:mat('#4a2817',.85,scale=3); PIERRE=lambda:mat('#4a4048',.9,scale=2.5); PIERRE2=lambda:mat('#352d35',.9,scale=2.5)
def oct_(r,k=.42):
    """carré aux coins coupés, comme la table d'un vrai marteau"""
    a=r; c=r*(1-k); return [(-c,-a),(c,-a),(a,-c),(a,c),(c,a),(-c,a),(-a,c),(-a,-c)]
def barre(secs,m,p,**k):
    """solide tendu entre des sections octogonales (x, demi-largeur y, demi-hauteur z) le long de X"""
    v=[];f=[]
    for x,ry,rz in secs: v+=[(x,u*ry,w*rz) for u,w in oct_(1.)]
    n=8
    for j in range(len(secs)-1):
        for i in range(n): a=j*n+i;b=j*n+(i+1)%n; f.append((a,b,b+n,a+n))
    f.append(tuple(reversed(range(n)))); f.append(tuple(range((len(secs)-1)*n,len(secs)*n)))
    return link(mesh(v,f),m,p,**{'bevel':.02,**k})
def marteau(h,k=1.,chaud=False):
    """masse à deux tables octogonales, joues rondes et cols pincés ; manche vers +Z"""
    w=empty('weapon',h,(0,0,0),(24,10,0)); L=1.42*(.92+.12*k); m=mat('#5e1d12',.6,.2,scale=3) if chaud else ACIER(); t=vif(.7) if chaud else mat('#c4c9d0',.3,.6,scale=3)
    lathe([(.055,-.52),(.07,-.45),(.055,-.1),(.062,.5),(.055,1.),(.07,L+.16)],mat('#3a231a',.7,scale=4),w,seg=18,wob=.01)
    for z in(-.12,.0,.12): torus((0,0,z),.066,.018,CUIR(),w)
    torus((0,0,-.5),.06,.03,FONTE(),w)
    H=empty('t',w,(0,0,L),(0,0,0),k)
    # le corps : deux joues rondes bien pleines, un col de chaque côté, deux tables larges
    lathe([(.0005,-.21),(.17,-.21),(.27,-.17),(.3,-.06),(.3,.06),(.27,.17),(.17,.21),(.0005,.21)],m,H,rot=(90,0,0),seg=28)
    for s in(-1,1):
        barre([(s*.16,.17,.2),(s*.3,.125,.145),(s*.38,.14,.16),(s*.46,.215,.235),(s*.5,.235,.255),(s*.66,.235,.255),(s*.69,.2,.22)][::s],m if not chaud else lave(.5) if s>0 else lave(.5),H)
        sph((s*.675,0,0),(.045,.195,.215),t,H,seg=20)
    torus((0,-.215,0),.15,.016,vif(1.) if chaud else LAITON(),H,rot=(90,0,0)); torus((0,.215,0),.15,.016,vif(1.) if chaud else LAITON(),H,rot=(90,0,0))
    if chaud:
        for s in(-1,1):   # deux cercles blanchis par la chaleur : on lit tout de suite les deux tables
            tube([(s*.55,.245*u,.265*v) for u,v in oct_(1.)],.03,blanc(1.2),H,res=1,cyc=True)
            for a0,l in((.3,.9),(2.4,.8),(4.3,1.)): tube([(s*(.2+.0*q),(.24-.02*q)*cos(a0+q*.3),(.25-.02*q)*sin(a0+q*.3)) for q in range(3)],[.012,.026,.01],vif(1.),H,res=2)
        for x,z in((-.5,-.26),(.52,-.27),(.1,-.3)): lathe([(.0005,-1),(.45,-.75),(.5,-.4),(.2,.3),(.0005,1)],vif(),H,loc=(x,0,z-.05),scale=(.09,.09,.13),seg=12)
    return w
def braise(p,pts,r,col=None): return tube(pts,r,col or lave(.7),p,res=3)
def flamme(p,loc,s,m=None,rot=(0,0,0)):
    lathe([(.0005,-.12),(.55,-.02),(.8,.2),(.74,.45),(.46,.72),(.2,.95),(.0005,1.12)],m or vif(.8),p,loc=loc,rot=rot,scale=(.22*s,.2*s,.5*s),seg=14,wob=.05)
def _maitre(feu):
    """Un vieux troll trapu : bras énormes, petites jambes, barbe de braise, et la manique de cuisine à carreaux de sa mère."""
    r=rig('maitre',(0,0,0),0,1.28); b=r.body
    peau=mat('#85787c' if not feu else '#5c3833',.75,scale=2.2); peau2=mat('#5c5259' if not feu else '#33201f',.8,scale=2.2); ventre=mat('#a08c86' if not feu else '#6a3a30',.75,scale=2.2)
    F=lave(.75) if not feu else vif(.95)
    feet(r,CUIR2(),.46,(.33,.44,.3),-.08)
    for s,n in((-1,'footL'),(1,'footR')):
        e=r[n]; box((0,-.36,.12),(.44,.2,.2),FONTE(),e,bevel=.06,taper=.8); cyl((0,.02,.26),.2,.24,.3,peau2,e,seg=20)
    # corps : une montagne penchée en avant
    lathe([(.0005,.3),(.5,.32),(.78,.55),(.9,.95),(.98,1.45),(.94,1.95),(.68,2.3),(.3,2.46),(.0005,2.48)],peau,b,scale=(1,.86,1),wob=.05)
    sph((0,-.34,1.),(.7,.56,.56),ventre,b,wob=.02)
    # la bosse, des écailles de pierre et des braises entre elles
    sph((0,.36,2.02),(.74,.55,.5),peau2,b,wob=.05)
    q=random.Random(3)
    for i in range(13):
        a=rad(20+i*140/12); z=(1.35,1.75,2.15)[i%3]; R_=(.93,.98,.86)[i%3]
        poly([(-.17,-.13),(.15,-.16),(.19,.08),(.02,.19),(-.18,.1)],.16,PIERRE2(),b,loc=(R_*cos(a),.12+R_*.9*sin(a),z),rot=(q.uniform(-14,6),q.uniform(-12,12),math.degrees(a)+90),bevel=.04)
    for pts in([(-.6,.68,1.5),(-.3,.86,1.72),(-.1,.9,1.6),(.22,.87,1.92)],[(.62,.62,1.35),(.4,.82,1.55),(.45,.8,1.85)],[(-.76,-.32,1.7),(-.6,-.5,1.86),(-.72,-.3,2.05)],[(.78,-.28,1.62),(.62,-.52,1.8),(.6,-.42,2.05)]): braise(b,pts,[.02,.045,.045,.015][:len(pts)],F)
    # le tablier de cuir, brûlé en bas, avec sa poche à outils
    shell([(.93,.42),(.95,.7),(.96,1.1),(.95,1.45),(.86,1.78)],CUIR(),b,th=.055,arc=(-148,-32),seg=26,jag=.16,scale=(1.02,.98,1),loc=(0,-.05,0),wob=.03)
    tube([(-.62,-.62,1.78),(-.42,-.62,2.16),(-.16,-.1,2.5)],.05,CUIR2(),b,res=3); tube([(.62,-.62,1.78),(.42,-.62,2.16),(.16,-.1,2.5)],.05,CUIR2(),b,res=3)
    tube([(.96*1.0*cos(rad(t)),-.05+.94*sin(rad(t)),.86) for t in range(-150,-20,16)]+[(.93,.1,.86),(.6,.66,.86),(0,.86,.86),(-.6,.66,.86),(-.93,.1,.86),(.96*cos(rad(-150)),-.05+.94*sin(rad(-150)),.86)],.065,CUIR2(),b,res=3)
    box((0,-1.01,.86),(.34,.09,.27),LAITON(),b,bevel=.04); box((0,-1.05,.86),(.18,.06,.12),FONTE2(),b,bevel=.02)
    box((.38,-.95,1.28),(.44,.1,.34),CUIR2(),b,rot=(0,0,20),bevel=.04)                # la poche
    e=empty('pince',b,(.38,-1.02,1.42),(-8,10,20)); tube([(-.05,0,-.1),(-.09,0,.22),(.05,0,.38),(.06,0,.52)],.022,ACIER(),e,res=2); tube([(.06,0,-.1),(.09,0,.22),(-.05,0,.38),(-.05,0,.52)],.022,ACIER(),e,res=2)
    if not feu:   # une saucisse sur une pique : il la fait griller entre deux clients
        e=empty('pique',b,(.52,-.95,1.42),(-10,24,20)); cyl((0,0,-.1),.012,.012,.62,ACIER(),e,seg=8,bevel=0); tube([(-.02,-.03,.24),(.03,-.04,.36),(-.01,-.03,.52)],[.06,.07,.055],mat('#a8442a',.4),e,res=4)
    for i,(x,z,t) in enumerate(((-.5,1.3,.09),(-.28,1.52,.06),(-.6,.75,.07),(.15,.68,.08))): sph((x,-.05-.97*math.sqrt(max(.05,1-(x/.98)**2)),z),(t,.03,t*.8),FONTE2() if not feu else lave(.7),b,seg=12)
    # la tête : basse, devant la bosse ; grand nez, mâchoire en tiroir
    h=empty('head',b,(0,-.62,2.3)); r['head']=h
    lathe([(.0005,-.92),(.55,-.9),(.92,-.55),(1.,-.1),(.9,.35),(.62,.75),(.0005,.95)],peau,h,scale=(.5,.46,.47),wob=.02); sph((0,-.12,-.24),(.47,.42,.25),peau,h,wob=.01)
    for s in(-1,1):   # oreilles en feuille, une mordue
        lathe([(.0005,-1),(.5,-.55),(.62,0),(.38,.55),(.0005,1)],peau,h,loc=(s*.66,.06,.04),rot=(0,s*72,s*14),scale=(.22,.08,.36),seg=20); lathe([(.0005,-1),(.5,-.55),(.62,0),(.38,.55),(.0005,1)],mat('#a8584a' if not feu else '#e8602a',.8),h,loc=(s*.65,.0,.04),rot=(0,s*72,s*14),scale=(.14,.06,.25),seg=16)
        lathe([(.5,0),(.44,.5),(.0005,1)],bone(),h,loc=(s*.27,-.5,-.26),rot=(8,s*9,0),scale=(.13,.12,.32),seg=12)
    torus((-.8,.03,-.09),.07,.018,LAITON(),h,rot=(90,20,0))
    S=(0,0,0,.5,.46,.47); SM=(0,-.12,-.24,.47,.42,.25)
    if feu: faces(r,h,S,glow=blanc(1.25),dx=.2,z=.07,rx=.1,rz=.095,mz=-.27,mw=.25,mcol=vif(1.),teeth=bone(),tongue=blanc(),bcol=vif(.9),bz=.13,bl=.14,bt=.05,Sm=SM,neutral='determine')
    else: faces(r,h,S,ball=mat('#ffcf4a',emit=.8),dx=.2,z=.075,rx=.12,rz=.12,ey=-.36,mz=-.27,mw=.25,mcol=DARK(),teeth=bone(),tongue=TONG(),bcol=lave(.7),bz=.14,bl=.15,bt=.055,Sm=SM,Sb=(0,-.04,0,.54,.5,.55),lid=peau2,asym=.86,nang=14)
    tube([(0,-.42,.1),(0,-.62,-.02),(0,-.52,-.12)],[.09,.155,.1],mat('#8a5a58' if not feu else '#7a2f22',.65,scale=3),h,res=7,wob=.01); sph((.07,-.7,.03),(.03,.03,.03),peau2,h,seg=10)
    # barbe de braise en grosses mèches, de part et d'autre de la bouche
    for i in range(9):
        u=(i-4)/4; a=rad(-90+u*78); x,y=.44*cos(a),-.1+.42*sin(a); l=.62-.24*abs(u)
        P_=[(x,y,-.36+.1*abs(u)),(x*1.12,y-.06,-.36-l*.5),(x*1.06+.05*(-1)**i,y-.0,-.36-l)]
        tube(P_,[.1,.095,.012],mat('#a02a0c',.8,emit=.22) if not feu and i%2 else lave(.6) if not feu else (vif(.9) if i%2 else lave(.8)),h,res=4,wob=.03)
    # lunettes de forgeron remontées sur le front
    g=empty('lunette',h,(0,-.05,.3),(-20,0,0)); r['lunette']=g; torus((0,0,0),.46,.035,CUIR2(),g,scale=(1,.95,1.4))
    for s in(-1,1): torus((s*.17,-.46,.03),.12,.035,LAITON(),g,rot=(78,0,s*12)); sph((s*.17,-.45,.03),(.105,.045,.105),mat('#2f6a58',.15,emit=.2) if not feu else blanc(.8),g,rot=(0,0,s*12),seg=18)
    box((0,-.5,.03),(.1,.05,.05),LAITON(),g,bevel=.015)
    if feu:   # la lave lui a coulé dessus : une calotte fondue et des flammes dans le dos
        sph((0,.02,.36),(.4,.38,.17),lave(.75),h,wob=.05)
        for x,y,l in((-.36,-.2,.34),(-.12,-.36,.16),(.3,-.28,.26),(.4,.05,.42),(-.4,.1,.3)): tube([(x*.8,y*.8,.4),(x*1.12,y*1.14,.26),(x*1.14,y*1.14,.36-l)],[.09,.075,.06],lave(.75),h,res=4)
        for i,(x,y,z,s) in enumerate(((0,.12,.42,1.25),(-.2,.2,.38,.85),(.22,.16,.4,.95))): flamme(h,(x,y,z),s,blanc(.85) if i==0 else vif(.85),(-12,x*40,0))
        for i in range(9):
            a=rad(18+i*18); z=1.5+.42*(i%3); flamme(b,(.8*cos(a),.2+.74*sin(a),z),1.1+.35*(i%2),(lave(.7),vif(.85))[i%2],(-24*sin(a),24*cos(a),0))
        for x,y,z,l in((-.62,-.6,2.05,.7),(.7,-.5,2.1,.95),(-.86,.1,2.0,.8),(.3,-.72,2.12,.35)): tube([(x*.8,y*.8,z+.14),(x*1.12,y*1.16,z-.14),(x*1.2,y*1.24,z-l)],[.16,.11,.085],lave(.75),b,res=4,wob=.03)
        sph((0,.3,2.28),(.7,.5,.24),lave(.7),b,wob=.07)
    # les bras : plus gros que les jambes
    hands(r,peau,(-1.4,-.5,.98),(1.4,-.5,.98),.25)
    for s,k in((-1,'handL'),(1,'handR')):
        L_=[sph((s*.94,.02,1.98),(.46,.44,.42),peau,b,wob=.03),tube([(s*.96,.02,1.98),(s*1.3,.06,1.6),(s*1.42,-.18,1.24),(s*1.4,-.44,1.)],[.3,.27,.31,.22],peau,b,res=7,wob=.03),
            poly([(-.26,-.16),(.22,-.2),(.28,.1),(.0,.24),(-.26,.12)],.18,PIERRE2(),b,loc=(s*1.08,.04,2.32),rot=(-90,s*24,0),bevel=.05)]
        L_.append(braise(b,[(s*1.27,-.24,1.7),(s*1.5,-.32,1.46),(s*1.66,-.18,1.28)],[.015,.045,.015],F))
        if s>0:
            L_+=[lathe([(.24,-.2),(.31,-.1),(.3,.12),(.26,.2)],CUIR2(),b,loc=(s*1.42,-.3,1.14),rot=(34,0,0),scale=1.05)]+[torus((s*1.42,-.3+.11*q_,1.14-.16*q_),.32,.03,FONTE(),b,rot=(34,0,0)) for q_ in(-.7,.7)]
        shoulder(r,k,(s*.86,.0,2.),L_)
    # main droite : gros gant ; main gauche : la manique
    H=r.main_handR
    for i in range(4): sph(((i-1.5)*.115,-.2,-.03),(.075,.11,.13),peau,H,seg=14)
    H=r.main_handL; rouge,creme=mat('#c93a28',.95),mat('#ecdcc0',.95)   # une vraie moufle fermée, doigts vers le bas, pouce vers le corps
    e=empty('manique',H,(0,-.02,-.02),(-18,0,-6))
    lathe([(.0005,-1),(.5,-.95),(.86,-.72),(1.,-.35),(.98,.05),(.8,.45),(.72,.8),(.0005,.82)],rouge,e,scale=(.36,.25,.5),seg=32); tube([(.24,-.06,.14),(.44,-.12,.0),(.45,-.14,-.2)],[.13,.13,.1],rouge,e,res=6)
    for z in(-.3,-.14,.02,.18):   # les carreaux : des bandes claires cousues à plat
        R0=1.012*(1. if z<.0 else .93 if z<.1 else .85) if z>-.25 else .96; tube([(.36*R0*cos(2*pi*t/20),.25*R0*sin(2*pi*t/20),z) for t in range(21)],.02,creme,e,res=1)
    for t in range(10):
        a=2*pi*t/10+.3; tube([(.36*k_*cos(a),.25*k_*sin(a),z_) for k_,z_ in((.82,-.38),(1.012,-.17),(.99,.03),(.83,.21),(.74,.38))],.017,creme,e,res=2)
    torus((0,0,.4),.27,.075,creme,e,scale=(1.05,.8,.9)); tube([(-.27,.02,.42),(-.42,.06,.5),(-.4,.1,.34),(-.27,.06,.38)],.024,rouge,e,res=2)
    r['weapon']=marteau(r.main_handR,1.75 if feu else 1.15,feu)
    return r
def maitre_forge(): return _maitre(False)
def maitre_forge_feu(): return _maitre(True)
# ------------------------------------------------------------------ l'arène
def rivets(p,R_,z,n,s=.05,m=None,a0=0):
    for i in range(n): a=2*pi*i/n+a0; sph((R_*cos(a),R_*sin(a),z),(s,s,s*.7),m or LAITON(),p,seg=10)
def anneau(p,r0,r1,z0,z1,m,n=48,**k):
    """couronne plate"""
    v=[];f=[]
    for r_,z in((r0,z0),(r1,z0),(r1,z1),(r0,z1)):
        for i in range(n): a=2*pi*i/n; v.append((r_*cos(a),r_*sin(a),z))
    for j in range(4):
        for i in range(n): a=j*n+i;b=j*n+(i+1)%n;c=((j+1)%4)*n; f.append((a,b,c+(i+1)%n,c+i))
    return link(mesh(v,f),m,p,bevel=.015,**k)
def secteurs(p,r0,r1,n,z0,z1,ms,jeu=.05,a0=0.,graine=1):
    """pierres taillées en couronne, une couleur sur deux, posées un peu de travers"""
    q=random.Random(graine)
    for i in range(n):
        A,B_=2*pi*i/n+a0,2*pi*(i+1)/n+a0; g0,g1=jeu/r0/2,jeu/r1/2; K=4; pts=[(r0*cos(A+g0+(B_-A-2*g0)*t/K),r0*sin(A+g0+(B_-A-2*g0)*t/K)) for t in range(K+1)]+[(r1*cos(B_-g1-(B_-A-2*g1)*t/K),r1*sin(B_-g1-(B_-A-2*g1)*t/K)) for t in range(K+1)]
        N=len(pts); d=q.uniform(-.008,.012); v=[(x,y,z0) for x,y in pts]+[(x,y,z1+d) for x,y in pts]; f=[tuple(reversed(range(N))),tuple(range(N,2*N))]+[(k,(k+1)%N,N+(k+1)%N,N+k) for k in range(N)]
        link(mesh(v,f),ms[i%len(ms)],p,bevel=.025)
def medaillon():
    """le sol autour de l'enclume : grande roue de pierre et de laiton, des grilles où rougeoie la fournaise d'en dessous. Dessus à 4 cm."""
    r=rig('medaillon',(0,0,0),0); b=r.body; P1,P2=mat('#75636a',.9,scale=1.5),mat('#5c4e56',.9,scale=1.5)
    cyl((0,0,-.12),4.28,4.28,.125,mat('#b84a0a',.8,emit=.2),b,seg=48,bevel=0,sub=0)
    secteurs(b,3.55,4.35,22,-.1,.035,(P1,P2)); anneau(b,3.44,3.54,-.1,.045,LAITON(),56); anneau(b,2.5,2.6,-.1,.045,LAITON(),48)
    for k in range(8):   # huit grilles entre huit dalles
        a=2*pi*k/8
        secteurs_=[(a-.24,a+.24)]
        for A,B_ in secteurs_:
            K=5; pts=[(2.62*cos(A+(B_-A)*t/K),2.62*sin(A+(B_-A)*t/K)) for t in range(K+1)]+[(3.42*cos(B_-(B_-A)*t/K),3.42*sin(B_-(B_-A)*t/K)) for t in range(K+1)]; N=len(pts); v=[(x,y,-.1) for x,y in pts]+[(x,y,.03) for x,y in pts]
            link(mesh(v,[tuple(reversed(range(N))),tuple(range(N,2*N))]+[(i,(i+1)%N,N+(i+1)%N,N+i) for i in range(N)]),(P1,P2)[k%2],b,bevel=.025)
        for t in range(4): g=a+.24+.0725*(t+.5)+.0; box((3.02*cos(g),3.02*sin(g),.0),(.82,.075,.055),FONTE(),b,rot=(0,0,math.degrees(g)),bevel=.012)
    secteurs(b,1.5,2.48,14,-.1,.03,(P2,P1),a0=.2,graine=4); cyl((0,0,-.1),1.48,1.48,.15,P1,b,seg=40,sub=0)
    return r
def enclume_maitre():
    """l'enclume du maître, sur sa souche cerclée de fer ; la corne vers -X"""
    r=rig('enclume_maitre',(0,0,0),0); b=r.body; bois=mat('#5a3a26',.9,scale=4); f=FONTE()
    lathe([(.0005,0),(.98,0),(.92,.12),(.86,.35),(.88,.62),(.0005,.64)],bois,b,wob=.05,seg=30); cyl((0,0,.6),.84,.82,.05,mat('#8a6440',.9,scale=3),b,wob=.02,sub=0); 
    for z in(.18,.5): torus((0,0,z),.93 if z<.3 else .88,.045,FONTE2(),b)
    for i in range(5): torus((0,0,.655),.13+.14*i,.012,mat('#5f4028',.9),b)
    rivets(b,.95,.18,9,.05)
    for x in(-1,1): barre([(x*.2,.3,.1),(x*.62,.36,.1),(x*.7,.3,.08)][::x],f,b,loc=(0,0,.75))
    barre([(-.5,.2,.09),(.5,.2,.09)],f,b,loc=(0,0,.86)); lathe([(.36,0),(.26,.12),(.22,.25),(.27,.38),(.4,.46)],f,b,loc=(0,0,.83),scale=(1.35,.72,1),seg=24)
    barre([(-.62,.28,.17),(.95,.3,.17),(1.2,.2,.13)],f,b,loc=(.02,0,1.42),bevel=.03); box((.18,0,1.6),(1.5,.5,.05),ACIER(),b,bevel=.02)     # la table polie
    lathe([(.0005,-.02),(1.,0),(.96,.3),(.7,.68),(.32,.94),(.0005,1.)],f,b,loc=(-.56,0,1.43),rot=(0,-94,0),scale=(.19,.27,.95),seg=22)            # la corne
    box((.72,0,1.625),(.14,.14,.02),void(),b,bevel=.005); sph((.42,-.2,1.63),(.0,.0,.0),f,b) if False else None
    tube([(.05,-.08,1.655),(.42,.03,1.66),(.7,.02,1.655)],[.05,.07,.05],vif(.75),b,res=3); tube([(.7,.02,1.655),(1.2,.06,1.64),(1.75,.1,1.55)],[.05,.04,.035],mat('#8a2008',.7,emit=.2),b,res=3)
    return r
def bassin_lave():
    """bassin rond de 2 m de rayon ; vide, il ne garde qu'un fond de braise. La lave (lave_bassin) est posée dedans par le jeu."""
    r=rig('bassin_lave',(0,0,0),0); b=r.body; P1,P2=mat('#75636a',.9,scale=1.5),mat('#5c4e56',.9,scale=1.5)
    cyl((0,0,-.05),1.6,1.6,.1,mat('#2a1a1a',.95,scale=2),b,seg=36,sub=0)
    secteurs(b,1.52,2.02,16,-.05,.42,(P1,P2)); anneau(b,1.45,1.62,.36,.47,FONTE(),40); anneau(b,1.92,2.09,.0,.12,FONTE2(),40); torus((0,0,.44),1.95,.045,LAITON(),b); rivets(b,1.53,.48,14,.05)
    for i in range(4): a=pi/4+i*pi/2; box((2.0*cos(a),2.0*sin(a),.27),(.34,.5,.58),FONTE(),b,rot=(0,0,math.degrees(a)),bevel=.06); sph((2.14*cos(a),2.14*sin(a),.33),(.12,.14,.14),LAITON(),b,seg=14)
    q=random.Random(6)
    for i in range(9): a=q.uniform(0,6.28); d=q.uniform(.1,1.2); sph((d*cos(a),d*sin(a),.06),(q.uniform(.12,.26),q.uniform(.12,.22),.05),lave(.35) if i%3==0 else FONTE2(),b,wob=.05,seg=12)
    return r
def bec_lave():
    """le trou d'où tombe la lave : une gueule de fonte au bout d'un gros tuyau ; origine au milieu du bassin, tuyau derrière (+Y)"""
    r=rig('bec_lave',(0,0,0),0); b=r.body; f=FONTE(); f2=FONTE2()
    tube([(0,2.15,-.1),(0,2.15,1.3),(0,2.1,2.3),(0,1.75,2.85),(0,1.1,2.95)],[.33,.33,.33,.34,.36],f,b,res=8,wob=.02)
    for z in(.12,1.05,1.95): torus((0,2.15,z),.36,.075,LAITON() if z==1.05 else f2,b); 
    cyl((0,2.15,-.02),.56,.5,.16,f2,b,seg=24); torus((0,1.5,2.93),.37,.075,f2,b,rot=(80,0,0))
    h=empty('gueule',b,(0,.75,2.9),(16,0,0))   # tête de crapaud boudeur, la bouche ouverte vers le bas
    sph((0,.12,.06),(.5,.55,.42),f,h,wob=.02); lathe([(.36,-.5),(.44,-.42),(.44,-.1),(.3,.1)],f,h,loc=(0,-.12,-.05),scale=(1,.9,1)); torus((0,-.12,-.52),.38,.07,LAITON(),h); cyl((0,-.12,-.5),.32,.32,.06,mat('#e05008',.8,emit=.45),h,seg=20,sub=0)
    for s in(-1,1): sph((s*.27,-.2,.36),(.16,.16,.16),f,h,seg=18); sph((s*.28,-.32,.38),(.09,.06,.09),vif(.7),h,seg=14); tube([(s*.12,-.36,.42),(s*.28,-.4,.52),(s*.44,-.28,.48)],[.04,.055,.035],f2,h,res=3)
    for s in(-1,1): sph((s*.09,-.62,.02),(.05,.05,.04),f2,h,seg=10)
    return r
def fourneau():
    """le grand fourneau contre le mur du fond : une grosse chaudière qui fait la tête, deux cornues et leurs tuyaux. 6 m de large, dos à y = 0."""
    r=rig('fourneau',(0,0,0),0); b=r.body; f=FONTE(); f2=FONTE2(); l=LAITON(); br=mat('#6a3a30',.9,scale=2.5); br2=mat('#54302b',.9,scale=2.5)
    q=random.Random(2)
    for j in range(3):   # socle de briques
        for i in range(8): x=-2.85+i*.82+(j%2)*.38-.2; abs(x)<3.1 and box((x,-.75,.17+.3*j),(.78,1.5-.1*j,.28),(br,br2)[(i+j*3)%2],b,bevel=.05,rot=(0,0,q.uniform(-1.5,1.5)))
    # la chaudière
    lathe([(.0005,.7),(1.1,.7),(1.42,1.),(1.55,1.7),(1.5,2.4),(1.2,3.05),(.72,3.4),(.62,3.6),(.0005,3.62)],f,b,loc=(0,-.85,0),scale=(1,.78,1),wob=.03,seg=40)
    for z,R_ in((1.02,1.45),(2.62,1.44)): torus((0,-.85,z),R_,.075,l,b,scale=(1,.78,1))
    for i in range(14): a=rad(-165+i*150/13); sph((1.5*cos(a),-.85+1.17*sin(a),1.16),(.055,.055,.055),l,b,seg=10)
    # bouche : le foyer, des dents de fonte ; yeux : deux hublots sous de lourds sourcils
    S=(0,-.85,1.8,1.55,1.21,1.6); bo=[(1.0*math.copysign(abs(cos(a))**.7,cos(a)),1.38+.42*math.copysign(abs(sin(a))**.8,sin(a))-.1*(abs(cos(a))**3)) for a in [2*pi*i/32 for i in range(32)]]
    disc(S,bo,lave(.6),b,off=.02,bulge=.03); disc(S,[(x*.72,1.3+(z-1.38)*.62) for x,z in bo],vif(.85),b,off=.045,bulge=.02); tube([(x,surf(S,x,z,.05),z) for x,z in bo],.085,f2,b,res=4,cyc=True)
    for i in range(5): x=(i-2)*.36; box((x,surf(S,x,1.62,.09),1.63-.04*abs(i-2)),(.26,.13,.3),f2,b,bevel=.04,taper=1.2)
    for i in range(4): x=(i-1.5)*.4; box((x,surf(S,x,1.12,.09),1.09+.03*abs(i-1.5)),(.27,.13,.24),f2,b,bevel=.04,taper=.8)
    for s in(-1,1):
        y=surf(S,s*.55,2.2,.03); torus((s*.55,y,2.2),.28,.08,l,b,rot=(80,0,s*22)); sph((s*.55,y+.02,2.2),(.25,.1,.25),vif(.8),b,rot=(-10,0,s*22),seg=20); disc((s*.55,y+.02,2.2,.25,.12,.25),oval(s*.55-s*.05,2.17,.08,.1),f2,b,off=.01)
        tube([(s*.14,surf(S,.14,2.42,.1),2.36),(s*.52,surf(S,.52,2.6,.1),2.56),(s*.95,surf(S,.95,2.5,.1),2.62)],[.08,.12,.07],f2,b,res=4)
        # moustache de tuyaux
        tube([(s*.1,surf(S,.1,1.95,.12),1.95),(s*.6,surf(S,.6,1.9,.14),1.88),(s*1.12,surf(S,1.12,1.9,.12),1.82),(s*1.5,-1.2,2.02)],[.1,.11,.085,.05],l,b,res=5)
        # cornues
        x=s*2.35; lathe([(.0005,.9),(.5,.92),(.68,1.2),(.66,1.6),(.4,2.05),(.24,2.4),(.24,2.75),(.0005,2.77)],mat('#7a5230',.42,.6,scale=3),b,loc=(x,-.75,0),seg=28,wob=.015); torus((x,-.75,1.02),.6,.06,f2,b); torus((x,-.75,2.4),.27,.05,l,b); torus((x,-1.36,1.42),.17,.05,l,b,rot=(86,0,0)); sph((x,-1.35,1.42),(.15,.06,.15),vif(.75),b,seg=16)
        tube([(x,-.75,2.7),(x,-.75,3.1),(x-s*.35,-.75,3.35),(x-s*1.1,-.75,3.2),(x-s*1.4,-.8,3.0)],.14,l,b,res=5); tube([(x+s*.45,-.7,1.2),(x+s*.72,-.6,1.5),(x+s*.72,-.5,2.6),(x+s*.72,-.2,3.0)],.12,f,b,res=5)
    # chapeau : cheminées de travers
    for x,h_,t,R_ in((-.42,1.15,-7,.3),(.4,1.6,6,.36)): e=empty('c',b,(x,-.8,3.3),(0,t,0)); cyl((0,0,0),R_,R_*.86,h_,f2,e,seg=22); torus((0,0,h_),R_*.92,.07,l,e); torus((0,0,h_*.45),R_*.98,.05,f,e); cyl((0,0,h_-.05),R_*.7,R_*.7,.06,lave(.6),e,seg=18,sub=0)
    e=empty('manometre',b,(1.02,-1.78,2.98),(-18,0,24)); torus((0,0,0),.2,.05,l,e,rot=(90,0,0)); cyl((0,.03,0),.19,.19,.05,mat('#f0e2c8',.6),e,rot=(90,0,0),seg=20,sub=0); box((.05,-.05,.05),(.03,.02,.17),mat('#c0281a',.6),e,rot=(0,48,0),bevel=0)
    return r
# ------------------------------------------------------------------ la lave
def nappe(p,R_,m,z,n=30,bord=.1,h=.1,graine=1,ondes=.16):
    """goutte aplatie au bord rond et irrégulier"""
    q=random.Random(graine); ph=[q.uniform(0,6.28) for _ in range(3)]; K=lambda a:1+ondes*(.5*sin(2*a+ph[0])+.35*sin(3*a+ph[1])+.3*sin(5*a+ph[2])); v=[(0,0,z+h)];f=[]; P_=[(.35,h),(.7,h*.96),(.9,h*.72),(1.,0.)]
    for k,(d,u) in enumerate(P_):
        for i in range(n): a=2*pi*i/n; v.append((R_*d*K(a)*cos(a),R_*d*K(a)*sin(a),z+u))
    for i in range(n): f.append((0,1+i,1+(i+1)%n))
    for k in range(len(P_)-1):
        for i in range(n): a=1+k*n+i;c=1+k*n+(i+1)%n; f.append((a,a+n,c+n,c))
    return link(mesh(v,f),m,p,sub=1),K
def croutes(p,R_,z,n,m,K,graine=2,k=1.,bord=.68):
    """plaques refroidies, surtout au bord"""
    q=random.Random(graine); L=[]
    for i in range(n*40):
        a=q.uniform(0,6.28); d=R_*(q.uniform(bord,1.) if i%4 else q.uniform(.1,.6)); x,y=d*K(a)*cos(a),d*K(a)*sin(a); s=q.uniform(.1,.2)*R_*k*(1 if d>.6*R_ else .55)
        if len(L)>=n or any(math.hypot(x-X,y-Y)<(s+t)*.95 for X,Y,t in L): continue
        L.append((x,y,s)); w=[q.uniform(.8,1.1) for _ in range(6)]; g=a+pi/2
        pts=[(s*w[j]*(1.7*cos(2*pi*j/6)*cos(g)-.75*sin(2*pi*j/6)*sin(g)),s*w[j]*(1.7*cos(2*pi*j/6)*sin(g)+.75*sin(2*pi*j/6)*cos(g))) for j in range(6)]
        N=6; v=[(x+u,y+t,z-.03*R_) for u,t in pts]+[(x+u*.86,y+t*.86,z+.028*R_) for u,t in pts]; link(mesh(v,[tuple(reversed(range(N))),tuple(range(N,2*N))]+[(c,(c+1)%N,N+(c+1)%N,N+c) for c in range(N)]),m,p,bevel=.012*R_)
def filets(p,R_,z,n,m,graine=3):
    """courants clairs qui tournent"""
    q=random.Random(graine)
    for i in range(n):
        a=2*pi*i/n+q.uniform(-.4,.4); d=R_*q.uniform(.22,.62); l=q.uniform(.5,1.); tube([(d*(1-.12*u)*cos(a+u*l),d*(1-.12*u)*sin(a+u*l),z) for u in(-1,-.4,.3,1)],[.008*R_,.035*R_,.03*R_,.006*R_],m,p,res=2,scale=(1,1,1))
def flaque_lave():
    """flaque de 1 m de rayon, étirée par le jeu"""
    r=rig('flaque_lave',(0,0,0),0); b=r.body; _,K=nappe(b,1.,mat('#ea6204',.6,emit=.42),0); nappe(b,.78,mat('#ff9612',.6,emit=.55),.025,graine=1); croutes(b,.86,.07,11,mat('#3a2224',.95,scale=3),K); filets(b,1.,.1,5,vif(.8)); return r
def flaque_froide():
    """la même, figée en croûte noire"""
    r=rig('flaque_froide',(0,0,0),0); b=r.body; _,K=nappe(b,1.,mat('#33262a',.95,scale=3),0,h=.075); croutes(b,.95,.07,11,mat('#241a1e',.95,scale=3),K); filets(b,.8,.09,3,mat('#8a2408',.8,emit=.25)); return r
def lave_bassin():
    r=rig('lave_bassin',(0,0,0),0); b=r.body; _,K=nappe(b,1.5,mat('#f06c04',.6,emit=.45),0,bord=0,h=.05,ondes=.0,n=36); nappe(b,1.1,mat('#ff9c14',.6,emit=.55),.02,h=.05,graine=5); croutes(b,1.38,.05,13,mat('#3a2224',.95,scale=3),K,k=.7,bord=.8); filets(b,1.5,.075,7,vif(.85)); return r
def jet_lave():
    """coulée d'un mètre de haut, étirée par le jeu ; origine en bas"""
    r=rig('jet_lave',(0,0,0),0); b=r.body; tube([(0,0,0),(.03,0,.3),(-.03,.01,.65),(0,0,1.)],[.3,.21,.2,.24],lave(.55),b,res=5,wob=.04); 
    for i in range(3): a=i*2.1; tube([(.16*cos(a),.16*sin(a),.02),(.17*cos(a+.5),.17*sin(a+.5),.5),(.15*cos(a+.9),.15*sin(a+.9),.98)],[.09,.06,.07],vif(.85),b,res=3)
    return r
def goutte_lave():
    """paquet de lave en vol"""
    r=rig('goutte_lave',(0,0,0),0); b=r.body; lathe([(.0005,-1),(.6,-.8),(.85,-.35),(.7,.2),(.3,.75),(.0005,1.15)],lave(.6),b,scale=.42,seg=16,wob=.05); sph((0,-.06,-.12),(.24,.3,.22),vif(.95),b,seg=14)
    for i in range(3): a=i*2.1; sph((.34*cos(a),.34*sin(a),.3+.12*i),(.1,.1,.13),lave(.7),b,seg=10)
    return r
def rigole():
    """2 m de conduite dans le sol, d'un bassin vers l'enclume : deux bords de pierre, une grille, la braise dessous. Dessus à 4 cm : on marche dessus."""
    r=rig('rigole',(0,0,0),0); b=r.body; P1,P2=mat('#75636a',.9,scale=1.5),mat('#5c4e56',.9,scale=1.5); q=random.Random(8)
    box((0,0,-.05),(.44,2.02,.1),mat('#c4560a',.8,emit=.28),b,bevel=0)
    for s in(-1,1):
        for i in range(3): box((s*.31,-.667+i*.667,-.02+q.uniform(-.004,.006)),(.2,.64,.1),(P1,P2)[(i+(s>0))%2],b,bevel=.025,rot=(0,0,q.uniform(-1,1)))
    for i in range(6): box((0,-.835+i*.334,.005),(.46,.07,.05),FONTE(),b,bevel=.012)
    return r
PERSOS={'maitre_forge':(maitre_forge,14500),'maitre_forge_feu':(maitre_forge_feu,14900)}
SALLE={'medaillon':(medaillon,6000),'rigole':(rigole,700),'enclume_maitre':(enclume_maitre,4500),'bassin_lave':(bassin_lave,4200),'bec_lave':(bec_lave,3200),'fourneau':(fourneau,10000),
       'flaque_lave':(flaque_lave,1100),'flaque_froide':(flaque_froide,900),'lave_bassin':(lave_bassin,1500),'jet_lave':(jet_lave,500),'goutte_lave':(goutte_lave,500)}
if __name__=='__main__':
    import export_ue as X,json
    for n,(f,bud) in {**PERSOS,**SALLE}.items():
        if len(sys.argv)>1 and n not in sys.argv[1].split(','): continue
        X.TACHE=4.5 if n in PERSOS else 2.5
        e=X.export(n,f,None,bud,'personnages' if n in PERSOS else 'decor'); json.dump(e,open(f'/home/user/art/man_{"" if n in PERSOS else "z_"}{n}.json','w')); print('OK',n,e['triangles_affiches'],e['hauteur_totale_m'],[(o['nom'],o['parent'],o['triangles']) for o in e['objets'] if o['nom'][:6]!='visage' or o['visible_au_depart']],flush=True)
