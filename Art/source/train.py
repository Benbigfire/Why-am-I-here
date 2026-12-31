"""Le train du Far West : locomotive, tender, wagon plat, voiture, voie, chargement et désert.
Mètres. Construit le long de X, le train roule vers +X ; dessus du rail à z=0, terre à z=-.15, plancher des wagons à z=1.3.
Règle de couleur du jeu : le train reste terne et sombre, une couleur vive = un joueur. Un seul détail ridicule par objet.
Export : python3 train.py [nom1,nom2]  (le nez du .glb regarde vers -Y, comme tous les modèles)"""
from chars import *
import random
from math import sin,cos,pi,radians as rad
SOL=1.3; TOLE='#33505a'; BORD='#6e2f2a'; BORD2='#532320'; CREME='#b99a68'; PLANCHES=['#8a5c36','#7d5230','#96683f','#744a2c','#8f6440']; GRIS=['#7b6550','#6d5946','#87705a','#61503f']
FONTE='#2b2d38'; ACIER='#59606c'; LAITON='#b58236'; TERRE=['#a35a36','#8e4a30','#b86c40','#7a3d30','#c07c4c']; CACTUS='#4f6b4a'
fonte=lambda:mat(FONTE,.55,.35,scale=3); acier=lambda:mat(ACIER,.45,.5,scale=3); laiton=lambda:mat(LAITON,.4,.7,scale=3); lueur=lambda c='#ffb347',e=1.1:mat(c,emit=e)
def base(n): return rig(n,(0,0,0),0)
def noeud(r,n,p,loc=(0,0,0),rot=(0,0,0)): e=empty(n,p,loc,rot); r[n]=e; return e
def planche(p,loc,s,c,q,rot=(0,0,0),b=.022): return box(loc,s,mat(c,.88,scale=3.5),p,rot=tuple(a+q.uniform(-.5,.5) for a in rot),bevel=b,wob=.02)
def clou(p,loc,s=.035,m=None): return sph(loc,(s,s,s*.6),m or acier(),p,seg=8)
def roue(r,n,x,y,R_,rais,m=None):
    """essieu selon Y ; le boudin est du côté de la voie. L'empty tourne autour de Y."""
    e=noeud(r,n,r.root,(x,y,R_)); s=1 if y>0 else -1; m=m or mat(BORD,.7,scale=3)
    shell([(R_*.97,-.1),(R_*.97,.1)],acier(),e,th=R_*.16,seg=36,rot=(90,0,0),bevel=.015)
    torus((0,-s*.1,0),R_*1.03,.035,acier(),e,rot=(90,0,0)); torus((0,s*.02,0),R_*.8,R_*.06,m,e,rot=(90,0,0))
    for i in range(rais):
        a=2*pi*i/rais; box((R_*.45*cos(a),s*.02,R_*.45*sin(a)),(R_*.78,.07,R_*.13),m,e,rot=(0,-math.degrees(a),0),bevel=.015)
    cyl((0,s*.16+.0,0),R_*.2,R_*.24,.3,m,e,rot=(90*(1 if s>0 else -1),0,0)); sph((0,s*.17,0),(R_*.12,.05,R_*.12),laiton(),e,seg=12)
    return e
def arc_toit(L,W,z,f,ep,m,p,x=0,y=0,n=14,**k):
    """plaque cintrée de longueur L (X) et de largeur W (Y), flèche f"""
    P=[(-W/2+W*i/n,z+f*(1-(2*i/n-1)**2)) for i in range(n+1)]; P+=[(a,b-ep) for a,b in reversed(P)]
    v=[(sx*L/2,a,b) for sx in(-1,1) for a,b in P]; N=len(P); F=[]
    for i in range(N): j=(i+1)%N; F.append((i,j,j+N,i+N))
    for i in range(n): a,b,c,d=i,i+1,N-2-i,N-1-i; F+=[(a,d,c,b),(a+N,b+N,c+N,d+N)]
    return link(mesh(v,F),m,p,loc=(x,y,0),bevel=.03,**k)
def lanterne(p,loc,s=1.,lum=18):
    e=empty('l',p,loc,(0,0,0),s); i_=fonte(); lathe([(.0005,.22),(.13,.17),(.15,.14),(.0005,.14)],i_,e,seg=14); lathe([(.09,-.16),(.12,-.05),(.1,.12)],lueur('#ffb84e',1.25),e,seg=14); lathe([(.0005,-.23),(.13,-.23),(.13,-.17),(.0005,-.15)],i_,e,seg=14)
    for k in range(4): a=k*pi/2+.4; tube([(.13*cos(a),.13*sin(a),-.18),(.145*cos(a),.145*sin(a),0),(.13*cos(a),.13*sin(a),.15)],.012,i_,e,res=2)
    torus((0,0,.27),.055,.014,i_,e,rot=(90,0,0))
    if lum: plight((0,-.02,0),'#ffa040',lum,.12,e)
    return e
LARGE=8.; ESSIEU=3.  # largeur des wagons ; leurs roues sont sur les rails du dehors, la locomotive roule sur ceux du dedans
GRANDE=1.4          # la locomotive et le tender, agrandis pour rester plus imposants que les wagons
FINI=set()          # ce qui a déjà sa largeur définitive : elargir n'y touche pas
def fini(f):
    def g(*a,**k):
        avant=set(bpy.data.objects); x=f(*a,**k); FINI.update(o.name for o in set(bpy.data.objects)-avant); return x
    return g
def elargir(r,de=1.5,seuil=1.6):
    """écarte les flancs d'un modèle de 5 m de large sans déformer leurs détails : le milieu s'étire, les bords se déplacent d'un bloc"""
    bpy.context.view_layer.update(); vus=set()
    def tout(e):
        for o in e.children: yield o; yield from tout(o)
    for o in list(tout(r.root)):
        if o.type!='MESH' or o.name in FINI: continue
        if o.data.users>1: o.data=o.data.copy()
        M=o.matrix_world.copy(); I=M.inverted()
        for v in o.data.vertices:
            w=M@v.co; a=abs(w.y); w.y=(a*(seuil+de)/seuil if a<seuil else a+de)*(1 if w.y>0 else -1); v.co=I@w
    return r
def grandir(r,k):
    def tout(e):
        for o in e.children: yield o; yield from tout(o)
    faits=set()
    for o in list(tout(r.root)):
        o.location*=k
        if o.type=='MESH' and o.data.name not in faits: o.data.transform(Matrix.Scale(k,4)); faits.add(o.data.name)
        for m in o.modifiers:
            if m.type=='BEVEL': m.width*=k
    return r
@fini
def chassis(r,L,q,W=LARGE,c=BORD):
    """longerons, traverses, bogies, marchepieds et tampons, communs aux wagons"""
    b=r.body
    for y in(-1,1): box((0,y*(W/2-.06),SOL-.24),(L+.06,.2,.42),mat(c,.75,scale=2),b,bevel=.05,wob=.025); box((0,y*(W/2+.03),SOL-.05),(L+.1,.1,.09),laiton(),b,bevel=.025,wob=.015)
    for x in(-1,1): box((x*(L/2-.06),0,SOL-.24),(.2,W-.1,.42),mat(c,.75,scale=2),b,bevel=.05,wob=.025)
    box((0,0,SOL-.42),(L*.96,1.5,.34),fonte(),b,bevel=.05)
    n=int(L/.62)
    for i in range(n+1):
        for y in(-1,1): clou(b,(-L/2+.2+(L-.4)*i/n,y*(W/2+.05),SOL-.27),.05,laiton()).rotation_euler[0]=pi/2
    k=0
    for bx in(-L*.31,L*.31):
        box((bx,0,.62),(1.75,2*ESSIEU-.5,.2),fonte(),b,bevel=.05)
        for x in(-.52,.52):
            for y in(-ESSIEU,ESSIEU): k+=1; roue(r,f'roue_{k}',bx+x,y,.44,6)
        for y in(-1,1): box((bx,y*(ESSIEU+.24),.55),(1.7,.1,.2),fonte(),b,bevel=.04); [box((bx+x,y*(ESSIEU+.28),.46),(.26,.14,.28),acier(),b,bevel=.04) for x in(-.52,.52)]; box((bx,y*(ESSIEU+.28),.72),(.5,.12,.12),mat('#7a4a2c',.7),b,bevel=.03)
    for x in(-1,1):
        cyl((x*(L/2),0,SOL-.42),.1,.13,.36,acier(),b,rot=(0,x*90,0)); torus((x*(L/2+.4),0,SOL-.42),.1,.035,acier(),b,rot=(90,0,0))
        for y in(-.75,.75): cyl((x*L/2,y,SOL-.3),.08,.08,.18,fonte(),b,rot=(0,x*90,0)); sph((x*(L/2+.2),y,SOL-.3),(.05,.17,.17),acier(),b,seg=14)
# ---------------------------------------------------------------- LOCOMOTIVE
def locomotive():
    """Une grosse tête sur de petites roues, le regard dans le noir sous des sourcils de fonte, et un mécanicien mort depuis longtemps."""
    r=base('loco'); b=r.body; q=random.Random(3); F_=fonte(); T=mat(TOLE,.55,.25,scale=2.2); R1=mat(BORD,.75,scale=2)
    box((-.1,0,1.02),(6.,1.62,.34),R1,b,bevel=.05,wob=.02); box((2.75,0,1.02),(.26,2.9,.46),R1,b,bevel=.06,wob=.03); [clou(b,(2.89,y,1.02),.055,laiton()) for y in(-1.25,-.9,.9,1.25)]
    # chaudière ventrue, cerclée
    Z=2.55; lathe([(.0005,0),(1.05,0),(1.16,.25),(1.22,1.),(1.22,2.),(1.17,2.75),(.0005,2.8)],T,b,rot=(0,90,0),loc=(-1.1,0,Z),wob=.03,seg=40)
    for x in(-.75,.1,.95): torus((x,0,Z),1.215,.055,laiton(),b,rot=(0,90,0))
    for x in(-.55,.3,1.15):
        for i in range(12): a=2*pi*i/12+.2; clou(b,(x,1.235*cos(a),Z+1.235*sin(a)),.035)
    # la tête : boîte à fumée plus grosse que la chaudière
    lathe([(1.2,0),(1.34,.05),(1.38,.3),(1.38,.75),(1.3,.95),(1.12,.98),(1.06,.8),(.0005,.78)],F_,b,rot=(0,90,0),loc=(1.62,0,Z),wob=.03,seg=44)
    torus((2.53,0,Z),1.2,.075,laiton(),b,rot=(0,90,0))
    for i in range(14): a=2*pi*i/14; clou(b,(2.64,1.2*cos(a),Z+1.2*sin(a)),.045,acier())
    h=noeud(r,'head',b,(2.42,0,Z),(0,0,90)); S=(0,.2,0,1.13,.46,1.13); sph((0,.2,0),(1.13,.45,1.13),void(),h)
    G=mat('#ffc65c',emit=2.4); FC.faces(r,h,S,glow=G,dx=.38,z=.14,rx=.2,rz=.27,mz=-.42,mw=.34,mcol=G,bcol=acier(),bz=.44,bl=.3,bt=.1,neutral='determine')
    for s in(-1,1): sph((s*.98,-.13,-.3),(.05,.05,.05),laiton(),h,seg=8)
    # chasse-buffle : de grosses dents
    e=empty('dents',b,(2.85,0,.95)); os=mat('#a8987c',.7,scale=3); n=9
    for i in range(n):
        u=(i-(n-1)/2)/((n-1)/2); tube([(0,u*1.0,.0),(.52-.3*abs(u),u*1.2,-.36),(1.12-.72*abs(u)**1.2,u*1.42,-.84)],[.1,.12,.075],os if i!=6 else laiton(),e,res=4)
    tube([(.42,-1.5,-.82),(.8,-.7,-.86),(1.16,0,-.86),(.8,.7,-.86),(.42,1.5,-.82)],.075,R1,e); box((.06,0,.02),(.22,2.3,.2),R1,e,bevel=.05)
    # cheminée en chapeau, un peu de travers, rafistolée
    c=empty('cheminee',b,(1.98,0,Z+1.28),(0,-5,0),(.8)); r['cheminee']=c
    lathe([(.46,-.1),(.34,.06),(.29,.3),(.3,.72),(.42,.92),(.78,1.28),(.8,1.4),(.52,1.72),(.5,1.86),(.42,1.86),(.4,1.6),(.0005,1.5)],F_,c,wob=.03,sub=1); torus((0,0,1.34),.79,.05,laiton(),c); torus((0,0,1.85),.47,.055,laiton(),c); torus((0,0,.08),.37,.06,laiton(),c)
    sph((0,0,1.62),(.38,.38,.1),lueur('#ff6a1a',1.),c)
    for k in range(3): torus((0,0,.42+k*.07),.305,.045,mat('#c9b894',.95),c,rot=(q.uniform(-9,9),q.uniform(-9,9),0))
    # phare de mineur, dôme, sablière, cloche, sifflet
    l=empty('phare',b,(2.42,0,Z+1.36)); box((0,0,.32),(.5,.52,.5),R1,l,bevel=.06); lathe([(.0005,0),(.2,.0),(.31,.16),(.33,.2)],laiton(),l,rot=(0,90,0),loc=(.2,0,.32),seg=22); sph((.38,0,.32),(.07,.27,.27),lueur('#ffe2a0',1.25),l,seg=20); box((0,0,.6),(.6,.6,.08),F_,l,bevel=.03); lathe([(.13,0),(.1,.12),(.0005,.14)],F_,l,loc=(0,0,.62),seg=12); box((0,0,.02),(.36,.36,.14),F_,l,bevel=.03)
    lathe([(.52,-.14),(.42,.04),(.4,.36),(.34,.55),(.18,.68),(.0005,.71)],laiton(),b,loc=(.55,0,Z+1.18),wob=.02); torus((.55,0,Z+1.24),.44,.05,F_,b)
    for y in(-.26,.26): tube([(1.2,y,Z+1.12),(1.2,y,Z+1.62)],.045,F_,b)
    tube([(1.2,-.28,Z+1.6),(1.2,.28,Z+1.6)],.04,F_,b); k=noeud(r,'cloche',b,(1.2,0,Z+1.6),(0,14,0)); lathe([(.24,-.36),(.2,-.28),(.14,-.1),(.0005,-.02)],laiton(),k,seg=18); sph((0,0,-.38),(.06,.06,.06),F_,k,seg=8)
    cyl((-.35,.2,Z+1.12),.07,.06,.4,laiton(),b); sph((-.35,.2,Z+1.55),(.09,.09,.1),laiton(),b,seg=12); lathe([(.36,-.12),(.3,.05),(.28,.25),(.0005,.4)],T,b,loc=(-.45,-.0,Z+1.18),wob=.02)
    # tuyaux, passerelle
    for s in(-1,1):
        tube([(-1.1,s*1.18,Z+.55),(.2,s*1.24,Z+.52),(1.5,s*1.22,Z+.6),(1.8,s*1.2,Z+.2),(1.9,s*1.3,1.5)],.055,laiton(),b); box((.45,s*1.33,1.52),(4.3,.62,.1),mat(PLANCHES[1],.85,scale=3),b,bevel=.03,wob=.02); box((.45,s*1.64,1.5),(4.35,.06,.16),laiton(),b,bevel=.02)
        tube([(-1.,s*1.45,Z+.05),(.4,s*1.47,Z+.02),(1.6,s*1.47,Z+.05)],.032,laiton(),b); [tube([(x,s*1.2,Z+.03),(x,s*1.47,Z+.03)],.03,laiton(),b,res=2) for x in(-.7,.5,1.5)]
        # cylindre, grandes roues, bielle
        cyl((1.55,s*1.42,.98),.34,.34,.85,F_,b,rot=(0,90,0)); [torus((x,s*1.42,.98),.34,.045,laiton(),b,rot=(0,90,0)) for x in(1.6,2.35)]; tube([(1.5,s*1.46,.98),(.75,s*1.46,.86)],.045,acier(),b)
        t='g' if s>0 else 'd'
        for i,x in enumerate((-1.75,.05)): roue(r,f'motrice_{t}{i+1}',x,s*1.1,.82,9,R1)
        k=noeud(r,'bielle_'+t,r.root,(-.85,s*1.36,.6)); box((0,0,0),(2.1,.09,.17),acier(),k,bevel=.035); [cyl((x,s*-.07+.0,0),.15,.15,.16,laiton(),k,rot=(-90*s,0,0)) for x in(-.9,.9)]; tube([(.9,s*.07,0),(1.65,s*.09,.28)],.06,acier(),k)
        roue(r,f'porteuse_{t}',2.12,s*1.1,.42,6,R1)
    # cabine ouverte
    w=mat(BORD,.8,scale=2); X0,X1=-3.,-1.25; box((-2.12,0,SOL+.0),(1.9,3.2,.16),mat(PLANCHES[0],.85,scale=3),b,bevel=.03)
    for s in(-1,1):
        box((-2.12,s*1.54,1.92),(1.8,.13,1.15),w,b,bevel=.04,wob=.025); box((-2.12,s*1.6,2.5),(1.92,.2,.1),laiton(),b,bevel=.03); box((-2.12,s*1.62,1.9),(1.2,.05,.62),mat(CREME,.8,scale=3),b,bevel=.04,wob=.015); box((-2.12,s*1.645,1.9),(1.06,.04,.48),w,b,bevel=.03)
        for x in(X0+.08,X1-.08): box((x,s*1.52,3.1),(.17,.17,1.3),w,b,bevel=.035,wob=.02)
    box((-1.28,0,3.1),(.12,3.05,.9),w,b,bevel=.04); box((-1.36,0,2.05),(.12,2.9,1.4),F_,b,bevel=.04); box((-1.44,0,2.),(.1,.86,.66),lueur('#ff7a22',1.1),b,bevel=.08); [box((-1.48,y,2.),(.09,.07,.7),F_,b,bevel=.02) for y in(-.22,0,.22)]
    arc_toit(2.5,3.9,3.72,.5,.13,T,b,x=-2.2,wob=.03); [arc_toit(.12,4.,3.72,.53,.2,laiton(),b,x=x,wob=.02) for x in(-3.42,-.98)]
    plight((-2.05,0,2.3),'#ff7a28',55,.2,b)
    # le mécanicien : toujours fidèle au poste
    m=noeud(r,'mecanicien',b,(-2.25,-.72,SOL+.1),(0,0,28)); tube([(0,0,.1),(0,.04,.95)],[.2,.24],mat('#3f4f63',.9),m); [tube([(sx*.12,0,.45),(sx*.14,-.02,.95)],.04,mat('#6b7b8c',.9),m) for sx in(-1,1)]
    skull(m,bone(),(0,-.06,1.36),(-10,0,6),1.05,14,glow=mat('#8fd8ff',emit=2.))
    lathe([(.37,0),(.4,.12),(.43,.24),(.3,.3),(.0005,.31)],mat('#4a5a6e',.95),m,loc=(0,-.02,1.56),rot=(-8,9,0),wob=.02); poly([(-.26,0),(.26,0),(.2,.2),(-.2,.2)],.045,mat('#3a4658',.95),m,loc=(-.01,-.34,1.6),rot=(98,0,0))
    tube([(.2,0,.9),(.42,-.2,.95),(.45,-.5,1.12)],.05,bone(),m); tube([(-.2,0,.9),(-.46,.02,1.2),(-.42,-.02,1.75)],.05,bone(),m); sph((-.42,-.02,1.8),(.08,.08,.08),bone(),m,seg=10); tube([(-.42,-.02,1.75),(-.42,0,2.55)],.015,mat('#c8b48a',.9),m)
    return grandir(r,GRANDE)
def tender():
    r=base('tender'); b=r.body; q=random.Random(5); T=mat(TOLE,.6,.25,scale=2.2); L=2.9
    box((0,0,1.02),(L,1.9,.3),mat(BORD,.75,scale=2),b,bevel=.05); k=0
    for x in(-.8,.8):
        for y in(-1.1,1.1): k+=1; roue(r,f'roue_{k}',x,y,.48,7)
    for s in(-1,1): box((0,s*1.5,1.85),(L,.16,1.35),T,b,bevel=.06,wob=.035); box((0,s*1.52,2.55),(L+.1,.24,.12),laiton(),b,bevel=.04,wob=.02); [clou(b,(-L/2+.2+i*.42,s*1.6,z),.04) for i in range(7) for z in(1.36,2.35)]
    box((-L/2+.08,0,1.85),(.16,3.,1.35),T,b,bevel=.06,wob=.03); box((-L/2+.05,0,2.55),(.24,3.1,.12),laiton(),b,bevel=.04); box((0,0,1.24),(L,3.1,.16),mat(PLANCHES[1],.85),b,bevel=.03)
    box((.3,-1.6,1.75),(.8,.05,.55),mat('#7a4a2c',.8),b,bevel=.02,rot=(0,6,0)); [clou(b,(.3+x*.33,-1.64,1.75+z*.2),.035) for x in(-1,1) for z in(-1,1)] # pièce rivetée
    for i in range(46): # charbon
        x=q.uniform(-1.25,1.1); y=q.uniform(-1.2,1.2); z=1.75+.75*(1-(x/1.7)**2)*(1-(y/1.7)**2)+q.uniform(-.05,.12); s=q.uniform(.17,.32); box((x,y,z),(s*1.5,s*1.3,s*1.2),mat(q.choice(['#23222c','#2d2b36','#1b1a22']),.5,.1),b,rot=(q.uniform(0,90),q.uniform(0,90),q.uniform(0,90)),bevel=.05,wob=.06)
    tube([(.9,-.7,2.1),(.35,-.75,2.75),(.1,-.78,3.05)],.035,wood(),b); box((1.02,-.69,1.95),(.36,.4,.05),acier(),b,rot=(0,62,0),bevel=.02) # pelle
    for x in(-1,1): cyl((x*L/2,0,.88),.1,.13,.3,acier(),b,rot=(0,x*90,0))
    return grandir(r,GRANDE)
# ---------------------------------------------------------------- WAGONS
@fini
def plancher(b,L,W,q,cs,sens='x',trou=None):
    if sens=='x':
        n=round(W/.46); w=W/n
        for i in range(n):
            y=-W/2+w*(i+.5); x=-L/2; c0=q.randrange(9)
            while x<L/2-.05:
                l=min(q.uniform(1.7,3.2),L/2-x); l=L/2-x if L/2-x-l<.7 else l
                planche(b,(x+l/2,y,SOL-.05+q.uniform(-.008,.012)),(l-.025,w-.03,.13),q.choice(cs),q); [clou(b,(x+dx,y+dy,SOL+.018),.026,fonte()) for dx in(.12,l-.12) for dy in(-.11,.11)]; x+=l
    else:
        n=round(L/.42); w=L/n
        for i in range(n):
            x=-L/2+w*(i+.5); planche(b,(x,q.uniform(-.03,.03),SOL-.05+q.uniform(-.01,.015)),(w-.035,W+q.uniform(-.04,.1),.13),q.choice(cs),q); [clou(b,(x+dx,y,SOL+.02),.026,fonte()) for y in(-W/2+.2,W/2-.2) for dx in(-.09,.09)]
def wagon_plat():
    """Plateau ouvert : c'est par lui qu'on descend sur le quai. Il ne reste des ridelles que deux poteaux, et une planche remplacée par une porte de placard"""
    r=base('plat'); b=r.body; q=random.Random(11); L=7.; chassis(r,L,q,c=BORD2); plancher(b,L,LARGE,q,GRIS,'y')
    for s in(-1,1):
        box((s*3.38,2.42,SOL+.45),(.17,.17,1.0+q.uniform(-.06,.1)),mat(BORD2,.85,scale=3),b,bevel=.04,wob=.02,rot=(0,q.uniform(-3,3),0)); sph((s*3.38,2.42,SOL+1.),(.12,.12,.1),laiton(),b,seg=12)
    return elargir(r)
def voiture():
    """Voiture ouverte côté caméra. Le toit est un morceau à part (toit) pour pouvoir s'effacer dans le jeu."""
    r=base('voiture'); b=r.body; q=random.Random(17); L=8.4; chassis(r,L,q,5.); plancher(b,L,5.,q,PLANCHES)
    W1=mat(BORD,.8,scale=2); W2=mat(BORD2,.85,scale=2); C=mat(CREME,.8,scale=3); y=2.4; H_=2.72
    # mur du fond : soubassement à panneaux, quatre fenêtres sur le désert
    n=4; w=L/n
    box((0,y,SOL+.48),(L,.14,.96),W2,b,bevel=.03,wob=.02); box((0,y-.04,SOL+1.0),(L+.04,.26,.1),C,b,bevel=.03,wob=.015); box((0,y-.05,SOL+.08),(L,.14,.18),C,b,bevel=.03); box((0,y,SOL+H_-.1),(L,.18,.34),W1,b,bevel=.04,wob=.02)
    for i in range(n+1):
        x=-L/2+.1+(L-.2)*i/n; box((x,y,SOL+H_/2),(.26,.24,H_),W1,b,bevel=.04,wob=.02); box((x,y-.1,SOL+H_-.34),(.34,.16,.12),laiton(),b,bevel=.03)
    for i in range(n):
        x=-L/2+w*(i+.5)
        for s in(-1,1):
            box((x+s*w*.23,y-.08,SOL+.52),(w*.36,.07,.62),W1,b,bevel=.05,wob=.02); clou(b,(x+s*w*.23,y-.14,SOL+.52),.05,laiton())
            # rideaux ouverts, un accroché de travers
            z=SOL+H_-.3; k=.62 if (i,s)==(2,1) else 1.; tube([(x+s*w*.3,y-.13,z),(x+s*w*.36,y-.17,z-.55),(x+s*(w*.4),y-.13,z-.95*k),(x+s*w*.36,y-.16,z-1.4*k)],[.26,.17,.075,.17],mat('#7c3a30',.95,scale=3),b,scale=(1,1,1),wob=.05)
        tube([(x-w*.42,y-.15,SOL+H_-.3),(x+w*.42,y-.15,SOL+H_-.3)],.03,laiton(),b)
    # bouts : cloison basse et montants d'angle, celui de devant est cassé
    for s in(-1,1):
        box((s*(L/2-.08),1.45,SOL+1.2),(.14,1.9,2.4),W2,b,bevel=.04,wob=.025); box((s*(L/2-.08),1.45,SOL+1.02),(.24,1.92,.1),C,b,bevel=.03)
        for z in(.55,1.75): box((s*(L/2-.0),1.45,SOL+z),(.1,1.3,.7),W1,b,bevel=.05,wob=.02)
        box((s*(L/2-.08),.45,SOL+H_/2),(.24,.24,H_),W1,b,bevel=.04,wob=.02)
        tube([(s*(L/2-.1),-1.05,SOL),(s*(L/2-.1),-1.05,SOL+.95),(s*(L/2-.1),-2.3,SOL+.95),(s*(L/2-.1),-2.3,SOL)],.055,laiton(),b); tube([(s*(L/2-.1),-1.05,SOL+.5),(s*(L/2-.1),-2.3,SOL+.5)],.035,laiton(),b)
    # deux poteaux de devant : l'un tient encore, l'autre a explosé
    box((-L/2+.12,-1.62,SOL+1.42),(.2,.2,2.85),W1,b,bevel=.04,wob=.03); box((L/2-.12,-1.62,SOL+1.42),(.2,.2,2.85),W1,b,bevel=.04,wob=.03)
    poly([(-.11,0),(.11,0),(.12,.5),(.05,.42),(.03,.72),(-.03,.5),(-.09,.62)],.2,W1,b,loc=(.6,-1.62,SOL),bevel=.02)
    # toit de planches cintrées ; trou de dynamite au milieu du bord avant
    t=noeud(r,'toit',b,(0,0,SOL+H_)); T='#3a565c'; ts=[T,'#33505a','#44616a','#2e4650','#3f5a58']; y0,y1=-1.95,2.85; m=11; pw=(y1-y0)/m; fl=.42; g=lambda y:.12+fl*(1-((y-.45)/2.4)**2)
    for i in range(m):
        yy=y0+pw*(i+.5); a=math.degrees(math.atan(-2*fl*(yy-.45)/2.4**2)); trou={0:(-.95,1.75),1:(-.7,1.5),2:(-.35,1.2),3:(.1,.75)}.get(i)
        seg=[(-L/2-.35,L/2+.35)] if not trou else [(-L/2-.35,trou[0]+q.uniform(-.1,.1)),(trou[1]+q.uniform(-.1,.1),L/2+.35)]
        for x0,x1 in seg:
            planche(t,((x0+x1)/2,yy,g(yy)+q.uniform(-.012,.012)),(x1-x0,pw-.02,.1),q.choice(ts),q,rot=(a,0,0),b=.03)
            if trou: # échardes au bord du trou
                for d in range(2): xb=x1 if x1<2 else x0; sg=1 if x1<2 else -1; poly([(0,-.05),(sg*q.uniform(.15,.38),q.uniform(-.02,.03)),(0,.05)],.07,mat(PLANCHES[d],.9),t,loc=(xb-sg*.04,yy-.08+d*.16,g(yy)),rot=(90+a,0,0),bevel=.01)
    for x in(-L/2-.2,-L/2+1.7,L/2-1.7,L/2+.2): # nervures
        P=[(x,y0+(y1-y0)*i/8,g(y0+(y1-y0)*i/8)+.075) for i in range(9)]; tube(P,.05,fonte(),t,res=3)
    for x0,x1 in((-L/2-.38,-1.),(1.8,L/2+.38)): tube([(x0,y0-.02,g(y0)-.02),((x0+x1)/2,y0-.02,g(y0)-.02),(x1,y0-.02,g(y0)-.02+(.0 if x0<0 else -.0))],.07,laiton(),t)
    tube([(-L/2-.38,y1,g(y1)),(0,y1,g(y1)),(L/2+.38,y1,g(y1))],.07,laiton(),t)
    for x in(-3.1,3.1): lathe([(.2,0),(.17,.2),(.3,.28),(.26,.36),(.0005,.42)],fonte(),t,loc=(x,1.3,g(1.3)+.02),seg=14) # aérateurs
    # lanternes pendues
    for i,x in enumerate((-2.9,-.1,2.9)): e=noeud(r,f'lanterne_{i+1}',b,(x,.7,SOL+2.65),(4,-9,0)); tube([(0,0,0),(0,0,-.4)],.012,fonte(),e); lanterne(e,(0,0,-.68),1.35,70)
    return r
def echelle():
    r=base('echelle'); b=r.body; q=random.Random(2); w=mat('#94703f',.85,scale=4)
    for s in(-1,1): tube([(s*.32,0,0),(s*.31,.02,1.6),(s*.3,0,3.3)],.05,w,b)
    for i in range(8): tube([(-.36,-.03,.35+i*.4),(.36,-.03,.35+i*.4+q.uniform(-.03,.03))],.04,w,b,rot=(0,24 if i==5 else 0,0) if i==5 else (0,0,0),loc=(-.9,0,.2) if i==5 else (0,0,0),res=3)
    return r
# ---------------------------------------------------------------- CHARGEMENT
def coffre_fort():
    """Il a vu venir les bandits. La porte tourne autour de sa charnière, à gauche vu de face ; le visage et le volant sont sur elle, l'or est derrière."""
    r=base('coffre'); b=r.body; m=mat('#3a3f4e',.5,.4,scale=2.5); m2=mat('#4a5062',.5,.4,scale=2.5); g=laiton(); noir=mat('#14151d',.9,scale=3); q=random.Random(12)
    # caisse ouverte devant
    for x in(-1,1): box((x*.66,.02,.86),(.18,1.24,1.5),m,b,bevel=.05,wob=.025)
    for z in(.18,1.54): box((0,.02,z),(1.5,1.24,.16),m,b,bevel=.05,wob=.025)
    box((0,.58,.86),(1.36,.12,1.4),m,b,bevel=.03); box((0,.51,.86),(1.16,.02,1.22),noir,b,bevel=0); [box((x*.6,-.02,.06),(.26,1.1,.16),fonte(),b,bevel=.04) for x in(-1,1)]
    for x in(-1,1):
        for z in(-1,1): box((x*.7,.56,.86+z*.7),(.2,.2,.2),g,b,bevel=.05)
    for z in(-1,1): cyl((-.7,-.66,.86+z*.36),.055,.055,.3,g,b)
    # dedans : une étagère, des lingots, des pièces, et la chaussette où il garde ses propres économies
    box((0,.02,.92),(1.16,.94,.06),m2,b,bevel=.015); or_=mat(GOLD,.35,.6); lu=lueur('#e0a030',.5)
    def lingot(x,y,z,a=0): e=empty('i',b,(x,y,z),(0,0,a)); o=box((0,0,.05),(.3,.15,.1),or_,e,bevel=.02)
    for z,N in((.27,3),(.38,2),(.49,1)): [lingot(-.27+(k-(N-1)/2)*.17,-.2,z,90+q.uniform(-5,5)) for k in range(N)]
    for z,N in((.95,3),(1.06,2)): [lingot(.05+(k-(N-1)/2)*.33,-.22,z,q.uniform(-7,7)) for k in range(N)]
    sph((.3,.0,.24),(.28,.32,.15),lu,b,seg=14)
    for i in range(20): a=i*2.4; d=.04+.24*(i%5)/4; cyl((.3+d*cos(a),-.04+d*sin(a),.41-d*d*1.6),.085,.085,.03,or_,b,rot=((i*37)%50-25,(i*53)%50-25,0),seg=10,bevel=0)
    tube([(-.42,-.3,1.33),(-.42,-.31,1.13),(-.36,-.36,1.0),(-.27,-.42,1.0)],[.06,.075,.085,.05],mat('#8a7f78',.95,scale=4),b)
    # la porte : pivot à la charnière
    p=noeud(r,'porte',b,(-.7,-.66,.86)); c=.7
    box((c,0,0),(1.32,.14,1.36),m,p,bevel=.06,wob=.02); box((c,-.06,0),(1.16,.1,1.18),m2,p,bevel=.05,wob=.015); box((c,.09,0),(1.02,.06,1.06),noir,p,bevel=.02)
    for z in(-.3,0,.3): cyl((1.33,.06,z),.04,.04,.14,acier(),p,rot=(0,90,0))
    for x in(0,1.4):
        for z in(-1,1): box((x if x else .08,-.02,z*.62),(.2,.2,.2),g,p,bevel=.05)
    e=empty('v',p,(c,-.13,0)); FC.faces(r,e,('plan',0),ball=mat('#f0e6cc',.5),dx=.25,z=.26,rx=.12,rz=.14,mz=-.2,mw=.2,mcol=void(),bcol=g,bz=.21,bl=.12,bt=.035,ey=-.01,exprs=['peur'],nm=False)
    for n in list(r):
        if n=='visage_peur':
            for o in D.objects:
                if o.parent is r[n]: o.hide_render=False
            del r[n]
    # le volant est sa bouche en O
    v=empty('volant',p,(c,-.17,-.2)); r['volant']=v; torus((0,0,0),.21,.045,g,v,rot=(90,0,0)); sph((0,.02,0),(.17,.05,.17),void(),v); [tube([(.2*cos(a),0,.2*sin(a)),(.33*cos(a),-.03,.33*sin(a))],.03,g,v,res=2) for a in(.5,1.55,2.6,3.7,4.7,5.8)]
    return r
def banquette():
    r=base('banc'); b=r.body; v=mat('#7a2c30',.95,scale=3); w=mat(PLANCHES[3],.85,scale=3); g=laiton()
    box((0,0,.44),(1.75,.72,.12),w,b,bevel=.03); box((0,-.02,.58),(1.6,.66,.22),v,b,bevel=.09,wob=.04); box((0,.36,1.),(1.75,.12,1.05),w,b,rot=(-9,0,0),bevel=.04); box((0,.27,1.02),(1.55,.16,.74),v,b,rot=(-9,0,0),bevel=.08,wob=.04)
    for x in(-1,1): tube([(x*.82,-.32,0),(x*.82,-.34,.5),(x*.84,-.3,.8),(x*.84,.3,.86)],.05,g,b); tube([(x*.82,.3,0),(x*.82,.32,.5)],.05,g,b)
    for i in range(4): sph((-.52+i*.35,.19,1.08),(.04,.03,.04),g,b,seg=8)
    tube([(.35,-.36,.6),(.42,-.38,.55),(.5,-.37,.44)],[.05,.06,.01],mat('#d8c9a0',.95),b) # rembourrage qui sort
    return r
def dynamite():
    """Caisse de dynamite, et un bâton qui a gardé sa bougie d'anniversaire"""
    r=base('dyn'); b=r.body; q=random.Random(4); s=.85
    box((0,0,.36),(1.,.8,.1),mat('#2a1c14',.9),b,bevel=0)
    for z in(.13,.38,.6): 
        for y in(-1,1): planche(b,(0,y*.4,z),(1.06,.07,.21),q.choice(GRIS),q)
        for x in(-1,1): planche(b,(x*.5,0,z),(.07,.8,.21),q.choice(GRIS),q)
    for x in(-1,1):
        for y in(-1,1): box((x*.48,y*.44,.36),(.13,.08,.74),mat(LEATH,.9),b,bevel=.02)
    for i in range(9): x=-.32+(i%3)*.32; y=-.22+(i//3)*.22; cyl((x+q.uniform(-.03,.03),y,.42),.095,.095,q.uniform(.4,.58),mat('#8c3430',.8,scale=4),b,rot=(q.uniform(-10,10),q.uniform(-10,10),0),seg=14); tube([(x,y,.95),(x+.05,y,1.08),(x+q.uniform(-.1,.12),y-.05,1.16)],.013,mat('#d8c49a',.9),b,res=2)
    sph((.33,-.27,1.18),(.05,.05,.08),lueur('#ffb52e',1.25),b,seg=8); return r
def sacs_or():
    r=base('sacs'); b=r.body; m=mat('#a08a62',.95,scale=3); g=mat(GOLD,.4,.5)
    for x,y,z,s,a in((-.42,.1,0,1.,0),(.4,.15,0,.95,30),(0,-.35,0,.85,60),(0,.12,.52,.8,10)):
        e=empty('s',b,(x,y,z),(0,0,a),s); lathe([(.0005,0),(.36,.0),(.44,.14),(.42,.36),(.26,.56),(.12,.63),(.19,.76),(.0005,.72)],m,e,seg=20,wob=.05); torus((0,0,.63),.125,.03,leath(),e)
    for i in range(16): a=i*2.4; d=.55+.35*(i%3)/2; cyl((d*cos(a),-.35+d*.7*sin(a),.02+.03*(i%2)),.1,.1,.03,g,b,rot=((i*37)%26-13,(i*53)%22-11,0),seg=12,bevel=0)
    return r
# ---------------------------------------------------------------- VOIE ET DÉSERT
def voie():
    """4 m de voie, se raccorde bout à bout le long de X"""
    r=base('voie'); b=r.body; q=random.Random(9)
    for i in range(6): x=-2+(i+.5)*4/6; box((x,q.uniform(-.08,.08),-.14),(.36+q.uniform(-.03,.05),8.2+q.uniform(-.2,.35),.2),mat(q.choice(['#4a3428','#553c2c','#3f2e28']),.9,scale=3),b,rot=(0,0,q.uniform(-3,3)),bevel=.045,wob=.04); [box((x,y,-.045),(.24,.34,.05),fonte(),b,bevel=.015) for y in(-ESSIEU,-1.1*GRANDE,1.1*GRANDE,ESSIEU)]
    for y in(-ESSIEU,-1.1*GRANDE,1.1*GRANDE,ESSIEU): box((0,y,-.0),(4.0,.14,.09),mat('#6a6570',.35,.6,scale=3),b,bevel=.02); box((0,y,-.06),(4.0,.07,.1),fonte(),b,bevel=0)
    for i in range(48): s=q.uniform(.09,.2); x=q.uniform(-1.9,1.9); y=q.choice([-1,1])*q.uniform(.0,4.6); sph((x,y,-.2),(s*1.2,s,s*.7),mat(q.choice(['#6a4a40','#7a5648','#5a4040']),.95,scale=3),b,seg=8,rot=(0,0,q.uniform(0,180)))
    return r
def voie_loin():
    """la même voie vue de plus de 60 m : des traverses et des rails sans détail"""
    r=base('voie'); b=r.body; q=random.Random(9)
    for i in range(6): x=-2+(i+.5)*4/6; box((x,q.uniform(-.08,.08),-.14),(.36+q.uniform(-.03,.05),8.2+q.uniform(-.2,.35),.2),mat(q.choice(['#4a3428','#553c2c','#3f2e28']),.9,scale=3),b,rot=(0,0,q.uniform(-3,3)),bevel=0)
    for y in(-ESSIEU,-1.1*GRANDE,1.1*GRANDE,ESSIEU): box((0,y,-.03),(4.0,.14,.15),mat('#6a6570',.35,.6,scale=3),b,bevel=0)
    return r
def cactus(v=0):
    """0 : mains en l'air, il a cru au hold-up ; 1 : colonne ; 2 : figuier rond en fleurs"""
    r=base('cactus'); b=r.body; q=random.Random(20+v); m=mat(CACTUS,.85,scale=2.5); m2=mat('#3f5a44',.85,scale=2.5); ep=mat('#d8c9a0',.7)
    def fut(P,W,mm=m,n=9):
        from tenues import courbe
        A,B=courbe(P,W,18); v_=[];f=[]; u=None; N=n*4
        for i in range(18):
            t=(A[min(i+1,17)]-A[max(i-1,0)]).normalized(); u=(u-t*u.dot(t)).normalized() if u else t.cross(Vector((0,1,0)) if abs(t.y)<.8 else Vector((1,0,0))).normalized(); w=t.cross(u)
            for j in range(N): a=2*pi*j/N; k=B[i]*(1+.13*cos(n*a)); v_.append(tuple(A[i]+(u*cos(a)+w*sin(a))*k))
        for i in range(17):
            for j in range(N): a=i*N+j; c=i*N+(j+1)%N; f.append((a,c,c+N,a+N))
        f.append(tuple(range(17*N,18*N))); o=link(mesh(v_,f),mm,b,wob=.03)
        for i in range(2,17,2):
            t=(A[min(i+1,17)]-A[i-1]).normalized(); u2=t.cross(Vector((0,1,0))); u2=u2.normalized() if u2.length>.1 else Vector((1,0,0)); w=t.cross(u2)
            for j in range(0,n,2): a=2*pi*(j+.5*(i%4)/2)/n; d=u2*cos(a)+w*sin(a); p=A[i]+d*B[i]*1.08; tube([tuple(p),tuple(p+d*.11)],[.014,.004],ep,b,res=1)
        return o
    if v==2:
        for x,y,z,s in((0,0,.45,.5),(.5,.1,.3,.33),(-.42,-.15,.28,.3)): fut([(x,y,z-s*.95),(x,y,z-s*.4),(x,y,z+s*.4),(x,y,z+s*.9)],[s*.65,s,s*.95,s*.2],m if s>.4 else m2,11); [sph((x+.12*s*cos(a),y+.12*s*sin(a),z+s*.98),(.1*s+.02,.1*s+.02,.12*s+.02),mat('#b8587a',.7),b,seg=8) for a in(0,2.1,4.2)]
        return r
    H_=3.3 if v==0 else 4.; fut([(0,0,-.2),(.03,0,H_*.35),(-.03,0,H_*.7),(0,0,H_-.12),(0,0,H_)],[.4,.46,.43,.32,.06])
    if v==0:
        for s in(-1,1): fut([(s*.3,0,1.35),(s*.85,0,1.4),(s*1.1,0,1.85),(s*1.08,0,2.75),(s*1.06,0,3.0)],[.24,.28,.28,.23,.05])
        for s in(-1,1): sph((s*.17,-.4,2.45),(.12,.08,.15),mat('#f0e6cc',.5),b,seg=16); sph((s*.16,-.475,2.45),(.04,.025,.05),void(),b,seg=8); tube([(s*.06,-.45,2.7),(s*.2,-.45,2.73),(s*.3,-.38,2.66)],.03,m2,b,res=2)
        sph((0,-.45,2.14),(.08,.05,.11),void(),b,seg=12)
    else: fut([(.3,0,1.7),(.85,0,1.75),(1.02,0,2.2),(1.,0,2.9),(1.,0,3.05)],[.22,.25,.25,.2,.05]); fut([(-.3,.05,2.2),(-.75,.05,2.3),(-.85,.05,2.7),(-.85,.05,3.1)],[.2,.22,.2,.05],m2)
    for i in range(3): a=i*2.1; sph((.1*cos(a),.1*sin(a)-.03,H_),(.09,.09,.1),mat('#b8587a',.7),b,seg=8)
    return r
def bruit(p,n=3): from mathutils import noise; return sum(noise.noise(Vector(p)*2**i)/2**i for i in range(n))
def butte(v=0,k=1.,teinte=None):
    """Roche en couches de pâte empilées, creusées par le vent. k=1 : 10 m de haut environ ; v de 3 à 5 : les grosses mesas du désert"""
    r=base('butte'); b=r.body; q=random.Random(40+v); H_=[10,7,13,17,13,21][v]; W=[(5.5,4.2),(7.5,5.),(3.2,3.),(21.,11.),(29.,13.),(12.,9.)][v]; G=1. if v<3 else 2.2; cs=teinte or TERRE; z=-.6; N=72; i=0
    while z<H_:
        u=max(0,z/H_); h=G*q.uniform(.55,1.5)*(1.25 if u<.2 else 1.); talus=1+.75*max(0,.32-u)/.32; dur=q.uniform(-.09,.07); rr=(talus*(1-.12*u)+dur)
        if z+h>=H_: rr*=1.07 if v!=2 else 1.5; h=G*q.uniform(.9,1.3) # chapeau de roche dure
        V=[];F=[]; prof=[(0,.93),(.12,.985),(.5,1.),(.86,.985),(1,.92)]; dx,dy=q.uniform(-.12,.12),q.uniform(-.12,.12)
        for t,s in prof:
            for j in range(N):
                a=2*pi*j/N; c,d=cos(a),sin(a); e=1+.34*bruit((c*1.1+v*7,d*1.1,u*.35))-.16*(1-abs(bruit((c*3.2,d*3.2+v*5,u*.5),2)))**4*(1-u*.4)+.05*bruit((c*5,d*5,z)); V.append((W[0]*rr*s*e*c+dx,W[1]*rr*s*e*d+dy,z+h*t*1.03))
        for m in range(len(prof)-1):
            for j in range(N): p=m*N+j; o=m*N+(j+1)%N; F.append((p,o,o+N,p+N))
        F.append(tuple(range(4*N,5*N))); link(mesh(V,F),mat(cs[(i*2+v)%len(cs)] if i%3 else cs[(i+1)%len(cs)],.95,scale=.55,bump=.5),b,wob=.06); z+=h; i+=1
    for j in range(16): a=2*pi*j/16+q.uniform(-.2,.2); s=G*q.uniform(.35,1.15); d=1.75*(1+.25*bruit((cos(a)*1.1+v*7,sin(a)*1.1,0))); sph((W[0]*d*cos(a),W[1]*d*sin(a),s*.1-.2),(s*1.2,s,s*.8),mat(cs[j%len(cs)],.95,scale=1.),b,seg=12,wob=.22,rot=(0,0,q.uniform(0,180)))
    r.root.scale=(k,)*3; return r
def colline(v=0):
    """Grosse dune ronde, de la couleur de desert_sol ; ses bords passent sous la terre"""
    r=base('colline'); R_=[(30.,20.,6.),(40.,24.,8.5),(22.,18.,4.5)][v]; N=40; M=9; V=[(0,0,(R_[2]+1.6)*(1+.4*bruit((v*5,0,1)))-1.6)]; F=[]
    for m in range(1,M+1):
        t=m/M
        for j in range(N):
            a=2*pi*j/N; c,d=cos(a),sin(a); e=1+.3*bruit((c*1.2+v*9,d*1.2,3)); V.append((R_[0]*t*e*c,R_[1]*t*e*d,(R_[2]+1.6)*(.5+.5*cos(pi*t**1.5))*(1+.4*bruit((c*t*1.3+v*5,d*t*1.3,1)))-1.6))
    for j in range(N): F.append((0,1+j,1+(j+1)%N))
    for m in range(M-1):
        for j in range(N): p=1+m*N+j; o=1+m*N+(j+1)%N; F.append((p,p+N,o+N,o))
    o=link(mesh(V,F),mat('#8a4a32',.95,scale=1.2),r.body); at=o.data.attributes.new('peint','FLOAT_COLOR','POINT'); A,B_,D_=[lin(c) for c in(*SABLE,'#96513a')]
    for i,(x,y,z) in enumerate(V): g=.5+.5*sin(z*.7+3*bruit((x*.06,y*.06,v))+x*.1); t=max(0.,sin(x*.33-y*.5+z))**3; at.data[i].color=(*[(A[k]*(1-g)+B_[k]*g)*(1-t*.5)+D_[k]*t*.5 for k in range(3)],0.)
    return r
def rocher(v=0):
    r=base('rocher'); b=r.body; q=random.Random(60+v)
    for i in range([1,3,4][v]): s=[.45,.7,1.1][v]*q.uniform(.6,1.); a=i*2.2; box((a and s*1.1*cos(a),a and s*1.*sin(a),s*.3),(s*1.7,s*1.4,s*1.25),mat(q.choice(TERRE[:4]),.95,scale=1.5,bump=.4),b,rot=(q.uniform(-14,14),q.uniform(-14,14),q.uniform(0,90)),bevel=s*.2,wob=.16,taper=.75,sub=1)
    return r
def virevoltant():
    r=base('vire'); q=random.Random(7); e=noeud(r,'boule',r.body,(0,0,.5))
    for i in range(26):
        n=Vector((q.gauss(0,1),q.gauss(0,1),q.gauss(0,1))).normalized(); u=n.orthogonal().normalized(); w=n.cross(u); R_=q.uniform(.34,.52); a0=q.uniform(0,6); P=[tuple((u*cos(a0+t*.8)+w*sin(a0+t*.8))*R_*q.uniform(.85,1.1)+n*q.uniform(-.2,.2)) for t in range(5)]; tube(P,[.022,.03,.03,.026,.008],mat(q.choice(['#a3804e','#8a6a40','#b8935c']),.9),e,res=2)
    return r
def poteau():
    """télégraphe : fils à tendre dans la scène ; un vautour y attend la suite"""
    r=base('poteau'); b=r.body; w=mat('#5a4234',.9,scale=3); tube([(0,0,-.3),(.06,0,2.6),(-.02,0,5.6)],[.15,.13,.11],w,b)
    for z in(5.2,4.6): box((0,0,z),(.13,1.9,.14),w,b,bevel=.03,rot=(3 if z>5 else -2,0,0)); [lathe([(.05,0),(.08,.06),(.06,.12),(.07,.18),(.0005,.2)],mat('#6fa39a',.3),b,loc=(0,y,z+.07),seg=10) for y in(-.8,-.4,.4,.8)]
    return r
def vautour():
    r=base('vautour'); b=r.body; p=mat('#3b3340',.9,scale=3); p2=mat('#29232e',.9); sph((0,.08,.42),(.27,.32,.38),p,b,rot=(-18,0,0),wob=.05); tube([(0,.25,.3),(0,.42,.05),(0,.5,-.15)],[.2,.14,.05],p2,b)
    for s in(-1,1): sph((s*.25,.1,.42),(.1,.28,.36),p2,b,rot=(-20,0,s*6),wob=.05); tube([(s*.1,-.02,.12),(s*.1,-.08,0)],.03,mat('#b98a4a',.7),b,res=2)
    torus((0,-.08,.72),.15,.08,mat('#cfc4ac',.95),b,rot=(-20,0,0),wob=.05); h=noeud(r,'head',b,(0,-.1,.72)); tube([(0,.05,-.05),(0,-.14,.1),(0,-.2,.26)],[.07,.06,.09],mat('#b8706a',.7),h); sph((0,-.24,.32),(.14,.15,.13),mat('#b8706a',.7),h); tube([(0,-.34,.32),(0,-.48,.3),(0,-.52,.2)],[.065,.055,.01],mat('#d8b060',.5),h)
    for s in(-1,1): sph((s*.085,-.33,.37),(.045,.04,.05),mat('#ffd84a',emit=1.),h,seg=10); sph((s*.085,-.365,.36),(.016,.012,.018),void(),h,seg=6)
    lathe([(.26,.0),(.27,.03),(.13,.05),(.125,.19),(.0005,.2)],mat('#2a2430',.8),h,loc=(0,-.22,.41),rot=(-6,12,0),seg=18); return r # petit melon de croque-mort
def _uni(h,rough=.85,**k): return mat(h,rough,0.,wear=0.,bump=0.,**k)
def vautour_vol():
    """Vautour qui vole : le corps à plat, le bec vers l'avant, chaque aile en deux morceaux (plus de 2 m d'envergure). Le jeu le redresse et replie ses ailes quand il se pose (ArcFaune). Origine : le milieu du corps."""
    r=base('vautour'); b=r.body; p=_uni('#4a3f52'); p2=_uni('#33293a'); peau=_uni('#cf8478'); lathe([(.0005,-.36),(.13,-.30),(.21,-.10),(.20,.12),(.11,.32),(.0005,.40)],p,b,rot=(-90,0,0),wob=.02)
    for i in(-1,0,1): tube([(i*.05,.28,.02),(i*.12,.46,.03),(i*.17,.62,.0)],[.07,.085,.03],p2,b)
    torus((0,-.30,.04),.12,.07,_uni('#e6dcc4'),b,rot=(75,0,0),wob=.02)
    for s in(-1,1): tube([(s*.09,.10,-.14),(s*.09,.20,-.24),(s*.09,.17,-.30)],[.04,.028,.03],_uni('#d9a050'),b)
    h=noeud(r,'head',b,(0,-.33,.08)); tube([(0,.03,-.02),(0,-.12,.0),(0,-.20,.08)],[.065,.055,.08],peau,h); sph((0,-.24,.12),(.115,.13,.11),peau,h); tube([(0,-.33,.12),(0,-.45,.10),(0,-.49,.01)],[.06,.05,.012],_uni('#e0b85a'),h)
    for s in(-1,1): sph((s*.07,-.315,.165),(.042,.036,.046),_uni('#f6efe0',.35),h,seg=12); sph((s*.072,-.347,.16),(.016,.012,.018),_uni('#241a1c'),h,seg=8)
    lathe([(.20,.0),(.205,.025),(.105,.04),(.10,.15),(.0005,.16)],_uni('#5a3a3a'),h,loc=(0,-.22,.20),rot=(-6,12,0),seg=18)
    for s,n in((-1,'aile_g'),(1,'aile_d')):
        a=noeud(r,n,b,(s*.15,-.08,.08)); tube([(0,0,0),(s*.28,-.06,.03),(s*.56,.0,.02)],[.075,.07,.055],p,a); [tube([(s*(.10+.14*i),.0,.0),(s*(.13+.15*i),.22,-.01),(s*(.15+.155*i),.40-.02*i,-.02)],[.075,.085,.04],p2,a) for i in range(4)]
        e=noeud(r,n+'_bout',a,(s*.56,.0,.02)); tube([(0,0,0),(s*.26,.03,.01),(s*.44,.10,.0)],[.055,.05,.03],p,e); [tube([(s*(.06+.10*i),.02,.0),(s*(.12+.15*i),.20-.03*i,.0),(s*(.17+.19*i),.36-.05*i,-.01)],[.06,.07,.028],p2,e) for i in range(4)]
    return r
def scarabee():
    """Bousier de 30 cm, tout content de sa boule. Un seul morceau ; il pousse vers -Y."""
    r=base('scarabee'); b=r.body; k=_uni('#5a6a9a',.4); n=_uni('#33303c'); sph((0,.06,.08),(.10,.13,.075),k,b); sph((0,-.06,.075),(.075,.06,.06),n,b); torus((0,.05,.085),.105,.012,n,b,rot=(0,90,0),scale=(.72,1.15,1))
    for s in(-1,1): [tube([(s*.07,y,.06),(s*.15,y+d,.085),(s*.18,y+1.6*d,.0)],[.018,.016,.01],n,b) for y,d in((-.05,-.04),(.05,.0),(.13,.04))]; sph((s*.035,-.105,.105),(.026,.024,.028),_uni('#f6efe0',.35),b,seg=10); sph((s*.037,-.125,.105),(.011,.008,.013),n,b,seg=8)
    sph((0,-.27,.125),(.13,.13,.125),_uni('#8a5a38'),b,wob=.012); return r
def lezard():
    """Lézard de 60 cm, la langue dehors. Un seul morceau ; il court vers -Y."""
    r=base('lezard'); b=r.body; v=_uni('#7f9a4e'); c=_uni('#d9b24e'); tube([(0,-.16,.075),(0,-.02,.08),(0,.12,.07),(.05,.27,.045),(-.02,.40,.03)],[.055,.075,.06,.032,.008],v,b); sph((0,-.24,.09),(.07,.095,.055),v,b)
    [sph((0,y,.145-.02*abs(y-.02)/.1),(.022,.03,.018),c,b,seg=10) for y in(-.12,-.04,.04,.12)]
    for s in(-1,1): [tube([(s*.05,y,.06),(s*.13,y+d,.075),(s*.15,y+1.7*d,.008)],[.028,.022,.022],v,b) for y,d in((-.11,-.04),(.08,.05))]; sph((s*.05,-.265,.135),(.03,.03,.032),_uni('#f6efe0',.35),b,seg=12); sph((s*.058,-.29,.138),(.012,.01,.014),_uni('#241a1c'),b,seg=8)
    tube([(0,-.32,.08),(0,-.39,.075),(.02,-.43,.085)],[.012,.011,.008],_uni('#c9485a'),b); return r
def crane_vache():
    r=base('vache'); b=r.body; m=mat('#cbb994',.8); e=empty('c',b,(0,0,.25),(-24,0,0)); lathe([(.0005,-.62),(.13,-.6),(.16,-.45),(.15,-.2),(.27,.1),(.26,.28),(.0005,.36)],m,e,rot=(-90,0,0),scale=(1,1,1),wob=.03,seg=20)
    for s in(-1,1): sph((s*.19,-.02,.12),(.08,.09,.08),void(),e,seg=12); sph((s*.055,-.0-.0,.0),(.01,.01,.01),void(),e,seg=6); tube([(s*.2,.2,.05),(s*.55,.25,.08),(s*.78,.12,.32),(s*.8,.05,.55)],[.09,.085,.05,.008],mat('#a08a68',.7),e)
    return r
def panneau(v=0):
    """Portique au-dessus de la voie. Bas de l'enseigne à z=5.45 : passe au-dessus de la locomotive, frappe ceux qui sont debout sur le toit.
    0 : planche rayée à tête de mort avec sa bosse ; 1 : enseigne de bottier, qui botte vraiment"""
    r=base('panneau'); b=r.body; q=random.Random(90+v); w=mat('#5f4433',.88,scale=3); w2=mat('#4a3429',.9,scale=3); C=mat('#cdb68a',.85,scale=3); N=mat('#2a2430',.85,scale=3)
    # potence : un seul poteau, derrière la voie, pour ne rien cacher à la caméra
    tube([(0,4.75,-.5),(q.uniform(-.05,.05),4.7,3.4),(0,4.6,7.7)],[.26,.21,.18],w,b); tube([(0,4.65,5.3),(0,4.,6.4),(0,2.7,7.1)],[.12,.11,.1],w2,b); [sph((q.uniform(-.3,.3),4.75+q.uniform(-.35,.35),-.2),(.36,.3,.24),mat(TERRE[k],.95,scale=2),b,seg=10,wob=.08) for k in range(4)]
    for z in(3.2,3.31,3.42): torus((0,4.7,z),.23,.05,mat('#a8946c',.95),b)
    box((0,.6,7.2),(.27,8.8,.3),w,b,bevel=.06,wob=.05,rot=(1.2,0,0)); tube([(0,4.6,7.6),(0,.4,7.42),(0,-3.6,7.3)],.035,mat('#a8946c',.95),b); e=noeud(r,'enseigne',b,(0,0,7.1))
    for s in(-1,1): [torus((0,s*1.35,-.12-k*.13),.07,.022,acier(),e,rot=(90,0,90*(k%2)),scale=(1,1.25,1)) for k in range(3)]
    if v==0:
        for k in range(3): planche(e,(q.uniform(-.02,.02),q.uniform(-.06,.06),-.66-k*.4),(.15,3.7+q.uniform(-.25,.2),.38),['#7a5a40','#6b4d37','#836248'][k],q,rot=(q.uniform(-1.5,1.5),0,0),b=.04)
        for sx in(-1,1):
            f=empty('f',e,(0,0,0),(0,0,90 if sx>0 else -90)); # les deux faces, dessin dans le plan XZ local tourné vers -Y
            for s in(-1,1):
                for k in range(3): x=s*(.78+k*.4); poly([(x-.13-s*.22,-1.62),(x+.13-s*.22,-1.62),(x+.13+s*.22,-.5),(x-.13+s*.22,-.5)],.05,C if k%2==0 else N,f,loc=(0,-.085,0),bevel=.015)
            skull(f,mat('#e0d2ac',.7),(0,-.13,-1.02),(0,0,0),1.12,18); sph((.2,-.2,-.62),(.13,.12,.15),mat('#b8606a',.7),f,seg=14); [box((.2,-.31,-.6),(.2,.02,.055),C,f,rot=(0,a,0),bevel=.008) for a in(45,-45)] # la bosse et son pansement
        [clou(e,(sx*.09,y,z),.045) for sx in(-1,1) for y in(-1.7,1.7) for z in(-.66,-1.06,-1.46)]
    else:
        B=[(-.55,-.3),(.42,-.3),(.46,-.78),(.52,-1.0),(.98,-1.12),(1.42,-1.22),(1.55,-1.42),(1.5,-1.62),(.2,-1.62),(.16,-1.5),(.02,-1.5),(-.02,-1.65),(-.5,-1.65),(-.52,-1.2)]
        o=poly([(x-.4,z) for x,z in B],.34,mat('#6b4a34',.75,scale=3),e,bevel=.09,wob=.03); o.rotation_euler[2]=0   # la pointe vers l'avant du train
        box((-.06,0,-1.64),(2.0,.4,.09),N,e,bevel=.03); box((-.72,0,-1.72),(.5,.4,.14),N,e,bevel=.03); torus((-.46,0,-.36),.4,.05,C,e,scale=(1.25,.6,1))
        for y in(-1,1): tube([(-.85,y*.2,-.55),(-.5,y*.22,-.85),(-.1,y*.2,-.55)],.03,C,e); sph((-.96,y*.05,-1.42),(.12,.03,.12),laiton(),e,seg=12)
        tube([(0,-1.35,-.45),(-.4,0,-.32),(0,1.35,-.45)],.045,mat('#a8946c',.95),e)
    return r
def volute(v=0,c='#8d8088'):
    """bouffée de vapeur en pâte"""
    r=base('volute'); b=r.body; q=random.Random(80+v); m=mat(c,1.,wear=.3,scale=1.6,bump=.35); sph((0,0,0),(.62,.6,.56),m,b,wob=.12)
    for i in range(9): n=Vector((q.gauss(0,1),q.gauss(0,1),q.gauss(.1,.8))).normalized()*.5; s=q.uniform(.24,.42); sph(tuple(n),(s,s,s*.95),m,b,wob=.09,seg=20)
    return r
# ---------------------------------------------------------------- PIÈCES DU NIVEAU JOUABLE (échelle 1,3 dans le jeu, plancher à z=0)
def voiture_fermee():
    """Voiture du niveau jouable : on se bat sur son toit presque plat (dessus à 2,92 m du plancher). Du côté de la caméra, quatre grandes fenêtres sans vitre : on voit le couloir éclairé, les rideaux d'où sortent les vrais bandits (ArcBandits) et la banquette sur laquelle ils grimpent. Un seul voyageur a gardé sa place : un cactus en bonnet de nuit, bien attaché."""
    r=base('voiture'); b=r.body; q=random.Random(23); L=8.4; H_=2.72; chassis(r,L,q); W1=mat(BORD,.8,scale=2); W2=mat(BORD2,.85,scale=2); C=mat(CREME,.8,scale=3); n=4; w=L/n; vitre=lueur('#e0953a',.42)
    for s in(-1,1):
        y=s*2.4; d=-s; h=.96 if s>0 else .62  # d : vers l'intérieur ; h : l'appui, plus bas du côté ouvert
        box((0,y,SOL+h/2),(L,.14,h),W2,b,bevel=.03,wob=.02); box((0,y-d*.04,SOL+h+.04),(L+.04,.26,.1),C,b,bevel=.03,wob=.015); box((0,y,SOL+H_-.22),(L,.18,.46),W1,b,bevel=.04,wob=.02); box((0,y-d*.03,SOL+.07),(L+.02,.18,.16),C,b,bevel=.03)
        for i in range(n+1): x=-L/2+.1+(L-.2)*i/n; box((x,y,SOL+H_/2),(.26,.24,H_),W1,b,bevel=.04,wob=.02); box((x,y-d*.1,SOL+H_-.34),(.34,.16,.12),laiton(),b,bevel=.03)
        for i in range(n):
            x=-L/2+w*(i+.5)
            for k in(-1,1): box((x+k*w*.23,y-d*.08,SOL+h*.54),(w*.36,.07,h*.62),W1 if (i+k)%3 else mat('#5c2a26',.8,scale=2),b,bevel=.05,wob=.02)
            if s>0:
                for k in(-1,1): box((x+k*w*.38,y,SOL+1.72),(w*.16,.14,1.4),W2,b,bevel=.03)
                box((x,y-d*.02,SOL+1.74),(w*.62,.06,1.4),vitre,b,bevel=0)
    # l'intérieur, en mesures finales : la cloison du couloir, une porte à rideau en face de chaque fenêtre, la banquette, le filet à bagages
    av=set(bpy.data.objects); P=-.5; pap=lueur('#c08038',.34); bas=lueur('#a8602e',.3); vel=mat('#96403e',.95,scale=3); ban=mat('#4a6258',.95,scale=3)
    box((0,-2.2,SOL-.02),(L-.2,3.4,.06),lueur('#7a4e2c',.12),b,bevel=0); box((0,P,SOL+1.36),(L-.2,.1,2.72),pap,b,bevel=0); box((0,P-.07,SOL+.4),(L-.2,.06,.8),bas,b,bevel=.02,wob=.01); box((0,P-.09,SOL+.84),(L-.2,.1,.08),C,b,bevel=.02)
    for i in range(n):
        x=-L/2+w*(i+.5); box((x,P-.08,SOL+1.1),(1.0,.08,2.2),lueur('#7a3a22',.2),b,bevel=0)
        for k in(-1,1): box((x+k*.54,P-.13,SOL+1.12),(.14,.14,2.24),C,b,bevel=.03,wob=.01); tube([(x+k*.4,P-.2,SOL+2.12),(x+k*.36,P-.24,SOL+1.5),(x+k*(.5 if (i,k)!=(1,1) else .2),P-.22,SOL+1.02),(x+k*.42,P-.24,SOL+.12)],[.15,.14,.07 if (i,k)!=(1,1) else .14,.13],vel,b,wob=.03)
        tube([(x-.6,P-.2,SOL+2.2),(x+.6,P-.2,SOL+2.2)],.035,laiton(),b)
        box((x,-3.28,SOL+.38),(1.62,.72,.16),ban,b,bevel=.06,wob=.02); box((x,-3.28,SOL+.16),(1.5,.6,.3),W2,b,bevel=.03)
    for i in range(n): # une lampe pend à côté de chaque porte
        x=-L/2+w*(i+.5)+(.8 if i%2 else -.8); tube([(x,-1.5,SOL+2.6),(x,-1.5,SOL+1.6)],.015,fonte(),b); lanterne(b,(x,-1.5,SOL+1.3),1.6,0)
    # les bagages, en haut ; l'un d'eux a mal digéré une chemise
    for i in range(1,n): x=-L/2+w*i; box((x,P-.32,SOL+2.38),(.84,.46,.05),laiton(),b,bevel=.015); box((x+.03,P-.32,SOL+2.52),(.6,.36,.24),mat(['#6a4630','#4d5a4a','#5b3a34'][i-1],.85,scale=3),b,bevel=.05,rot=(0,3*(i-2),0)); 
    e=empty('voyageur',b,(-L/2+w*2,-3.3,SOL+.46),(0,0,8)); V=mat('#5f7a4e',.85,scale=3,bump=.4)
    lathe([(.0005,0),(.15,0),(.2,.24),(.17,.25),(.0005,.22)],mat('#9a5a3c',.85,scale=3),e,seg=18); sph((0,0,.52),(.17,.16,.36),V,e,wob=.03,seg=18)
    for k in(-1,1): tube([(k*.13,0,.48),(k*.29,0,.5),(k*.3,0,.7 if k>0 else .62)],[.06,.07,.055],V,e)
    tube([(-.02,0,.78),(.06,-.02,1.0),(.25,-.05,.94)],[.18,.11,.035],mat('#6d7a86',.95,scale=3),e); sph((.28,-.05,.9),(.06,.06,.06),C,e,seg=10); tube([(-.24,-.02,.3),(0,-.18,.36),(.24,-.02,.44)],.03,mat('#3a2a22',.8),e)
    FINI.update(o.name for o in set(bpy.data.objects)-av)
    for s in(-1,1): # bouts pleins, une porte clouée de planches
        x=s*(L/2-.06); box((x,0,SOL+H_/2),(.14,4.7,H_),W2,b,bevel=.04,wob=.02); box((x+s*.05,-.95,SOL+1.05),(.1,1.05,2.1),W1,b,bevel=.04); sph((x+s*.13,-.6,SOL+1.),(.06,.06,.06),laiton(),b,seg=10)
        for z,a in((.8,9),(1.5,-7)): planche(b,(x+s*.13,-.95,SOL+z),(.05,1.5,.2),q.choice(GRIS),q,rot=(a,0,0))
    m=17; y1=4.12; pw=2*y1/m; avant=set(bpy.data.objects); g=lambda y:.05+.16*(1-(y/y1)**2); ts=['#3a565c','#33505a','#44616a','#2e4650','#3f5a58']
    for i in range(m): yy=-y1+pw*(i+.5); a=math.degrees(math.atan(-2*.16*yy/y1**2)); planche(b,(q.uniform(-.03,.03),yy,SOL+H_+g(yy)),(L+.56,pw-.02,.1),ts[(i*2+i//4)%5],q,rot=(a,0,0),b=.03)
    for x in(-L/2-.16,-1.45,1.45,L/2+.16): tube([(x,-y1+2*y1*i/8,SOL+H_+g(-y1+2*y1*i/8)+.045) for i in range(9)],.035,fonte(),b,res=2)
    for s in(-1,1): tube([(-L/2-.3,s*y1,SOL+H_+g(y1)),(0,s*y1,SOL+H_+g(y1)),(L/2+.3,s*y1,SOL+H_+g(y1))],.07,laiton(),b)
    FINI.update(o.name for o in set(bpy.data.objects)-avant); return elargir(r)
def rampe(L=3.692,H_=2.92,caisses=True):
    """D'un dessus de wagon à l'autre : elle monte vers +X, 2,15 m de large. On voyage aussi dans les caisses, en clandestin."""
    r=base('rampe'); b=r.body; q=random.Random(31); W=2.15; a=math.degrees(math.atan2(H_,L)); pente=math.hypot(L,H_); n=max(5,round(pente*17/4.707))
    for i in range(n):
        t=(i+.5)/n; planche(b,(-L/2+L*t+.03,q.uniform(-.03,.03),H_*t-.05),(pente/n-.02,W+q.uniform(-.1,.06),.07),q.choice(GRIS),q,rot=(0,-a,q.uniform(-1.2,1.2)))
        if i%2: box((-L/2+L*t-.01,0,H_*t+.005),(.06,W*.86,.05),mat(BORD2,.85,scale=3),b,rot=(0,-a,0),bevel=.015)
    for y in(-1,1): box((.03,y*(W/2-.07),H_/2-.17),(pente-.1,.12,.18),mat(BORD2,.8,scale=3),b,rot=(0,-a,0),bevel=.03,wob=.02)
    if not caisses:
        for t in(.55,.94):
            for y in(-1,1): box((-L/2+L*t,y*(W/2-.08),H_*t/2-.08),(.13,.13,H_*t-.16),mat(BORD2,.85,scale=3),b,bevel=.03)
        k=H_*.62; box((L/2-.55,0,k/2),(.9,1.5,k),mat(GRIS[1],.9,scale=3),b,bevel=.04,wob=.03); [box((L/2-.55,0,k*z),(.95,1.55,.08),mat(LEATH,.9),b,bevel=.02) for z in(.2,.8)]
        return r
    def caisse(x,y,z,s,c):
        box((x,y,z+s/2),(s-.1,s-.1,s-.1),mat('#2a1c14',.9),b,bevel=0)
        for k in range(3):
            for sy in(-1,1): planche(b,(x,y+sy*(s/2-.03),z+(k+.5)*s/3),(s,.06,s/3-.03),c[k%len(c)],q)
            planche(b,(x-s/2+.03,y,z+(k+.5)*s/3),(.06,s,s/3-.03),c[(k+1)%len(c)],q)
        for sx in(-1,1):
            for sy in(-1,1): box((x+sx*(s/2-.05),y+sy*(s/2-.03),z+s/2),(.12,.1,s+.02),mat(LEATH,.9),b,bevel=.02)
    caisse(-.42,-.42,0,.95,GRIS); caisse(.72,-.4,0,1.05,PLANCHES[:3]); caisse(1.3,-.42,1.06,.98,GRIS); caisse(.75,.6,0,.9,GRIS)
    for x,h in((1.72,2.7),(.15,1.4)):
        for y in(-1,1): box((x,y*(W/2-.08),h/2),(.13,.13,h),mat(BORD2,.85,scale=3),b,bevel=.03)
    for s in(-1,1): sph((.72+s*.13,-.955,.53),(.1,.05,.115),mat('#f0e6cc',.5),b,seg=14); sph((.72+s*.13+.02,-1.0,.53),(.035,.02,.045),void(),b,seg=8)
    return r
def citerne():
    """Wagon-citerne : on court sur son pont de planches, 1,65 m au-dessus du plancher. Eau potable, dit l'écriteau ; le poisson n'est pas au courant."""
    r=base('citerne'); b=r.body; q=random.Random(41); L=7.; chassis(r,L,q,c=BORD2); plancher(b,L,LARGE,q,GRIS,'y'); T=mat('#4d6b66',.55,.3,scale=1.8); T2=mat('#3d5753',.55,.3,scale=1.8); g=laiton(); z=SOL+.86
    def anneau(x0,x1,ry,rz,m,n=36):
        v=[(x,ry*cos(2*pi*i/n),z+rz*sin(2*pi*i/n)) for x in(x0,x1) for i in range(n)]; f=[(i,(i+1)%n,(i+1)%n+n,i+n) for i in range(n)]+[tuple(range(n))[::-1],tuple(range(n,2*n))]; link(mesh(v,f),m,b,bevel=.04,wob=.02)
    anneau(-3.05,3.05,2.42,.66,T); [anneau(x-.07,x+.07,2.47,.7,fonte()) for x in(-2.9,-1.45,0,1.45,2.9)]; [anneau(s*3.05-.09,s*3.05+.09,2.1,.6,T2) for s in(-1,1)]
    for x in(-2.2,0,2.2): box((x,0,SOL+.12),(.4,3.6,.26),mat(BORD2,.85,scale=3),b,bevel=.04)
    for i in range(22): x=-2.9+i*.276; clou(b,(x,-2.4,z+.17),.04).rotation_euler[0]=pi/2; clou(b,(x,-2.4,z-.2),.04).rotation_euler[0]=pi/2
    # hublot et poisson
    X=-.72; torus((X,-2.4,z),.4,.075,g,b,rot=(90,0,0)); cyl((X,-2.37,z),.38,.38,.08,lueur('#3f7378',.12),b,rot=(90,0,0),seg=24); o=mat('#b0683c',.7,scale=3)
    sph((X-.03,-2.45,z-.02),(.2,.06,.14),o,b,seg=16); poly([(0,0),(.17,.13),(.13,0),(.17,-.13)],.05,o,b,loc=(X+.12,-2.46,z-.02),bevel=.01); sph((X-.12,-2.51,z+.03),(.05,.03,.055),mat('#f0e6cc',.5),b,seg=10); sph((X-.13,-2.535,z+.03),(.02,.015,.025),void(),b,seg=8)
    # écriteau et robinet qui goutte dans une tasse
    planche(b,(1.05,-2.47,z+.02),(1.15,.06,.6),PLANCHES[2],q,rot=(0,3,0)); [box((1.05+(k-1.5)*.24,-2.52,z+.12-.05*(k%2)),(.16,.02,.1),mat(CREME,.8),b,bevel=.01) for k in range(4)]; [sph((1.05+dx,-2.52,z-.12+dz),(.05*s,.015,.07*s),mat('#7fa8a8',.6),b,seg=10) for dx,dz,s in((-.25,0,1.),(0,-.03,1.3),(.25,.0,1.))]
    tube([(2.3,-2.2,SOL+.52),(2.3,-2.62,SOL+.52),(2.3,-2.66,SOL+.36)],[.07,.07,.09],g,b); torus((2.3,-2.55,SOL+.68),.12,.03,mat(BORD,.7),b); lathe([(.0005,0),(.1,0),(.12,.16),(.09,.16),(.08,.03),(.0005,.03)],mat(CREME,.7),b,loc=(2.3,-2.62,SOL+.02),seg=12)
    # pont de planches, dessus à 1,65
    n=13; w=L/n
    for i in range(n): FINI.add(planche(b,(-L/2+w*(i+.5),q.uniform(-.04,.04),SOL+1.6),(w-.03,LARGE+q.uniform(-.12,.1),.1),q.choice(PLANCHES),q).name)
    for y in(-2.3,2.3): box((0,y,SOL+1.48),(L-.1,.16,.18),mat(BORD2,.8,scale=2),b,bevel=.03)
    for x in(-3.3,3.3):
        for y in(-2.3,2.3): box((x,y,SOL+.75),(.15,.15,1.5),mat(BORD2,.8,scale=2),b,bevel=.03)
    return elargir(r)
def wagon_foin():
    """Tombereau plein de foin, dessus à 1 m du plancher. Quelqu'un s'est caché dedans, ses bottes non."""
    r=base('foin'); b=r.body; q=random.Random(43); L=7.; chassis(r,L,q,c=BORD); F_=['#b08a48','#a17c3e','#bd9853','#94713a']
    avant=set(bpy.data.objects)
    for i in range(6):
        for j in range(6):
            x=-L/2+L*(i+.5)/6; y=-3.3+j*1.32; m=mat(q.choice(F_),.97,scale=5,bump=.6); box((x,y,SOL+.5),(L/6-.03,1.28,1.+q.uniform(-.05,.02)),m,b,bevel=.1,wob=.05,rot=(0,0,q.uniform(-2,2)))
            if j in(0,5) or i in(0,5): [box((x+k*.3,y,SOL+.5),(.035,1.31,1.01),mat('#6b4a2a',.9),b,bevel=.01) for k in(-1,1)]
    FINI.update(o.name for o in set(bpy.data.objects)-avant)
    for s in(-1,1):
        for i in range(7): x=-L/2+.1+(L-.2)*i/6; box((x,s*2.46,SOL+.42),(.15,.14,1.0),mat(BORD2,.85,scale=3),b,bevel=.035,wob=.02)
        for z in(.2,.62): planche(b,(0,s*2.54,SOL+z),(L,.07,.24),'#7a3a30',q,rot=(0,q.uniform(-.4,.4),0))
    for i in range(34): # brins qui dépassent
        x=q.uniform(-3.3,3.3); y=q.choice([-2.42,2.42]) if i%3 else q.uniform(-2.3,2.3); a=q.uniform(0,6.3); tube([(x,y,SOL+.97),(x+.14*cos(a),y+.14*sin(a),SOL+1.05),(x+.3*cos(a),y+.3*sin(a),SOL+.98)],.018,mat('#c9a45c',.95),b,res=1)
    for k,(x,a) in enumerate(((.95,8),(1.4,-14))): # les bottes
        e=empty('botte',b,(x,-2.5,SOL+.8),(0,a,0)); m=mat('#5a3826',.6,scale=3); tube([(0,.2,0),(0,-.12,0),(0,-.4,.03)],[.15,.16,.15],m,e); sph((0,-.48,.12),(.14,.12,.27),m,e,seg=14); box((0,-.6,.1),(.24,.05,.5),mat('#2a1c14',.9),e,bevel=.02); torus((0,-.22,.0),.165,.02,laiton(),e,rot=(90,0,0))
    return elargir(r)
def wagon_prison():
    """Fourgon blindé, même toit que la voiture fermée. Le prisonnier du milieu a déjà scié ses barreaux, mais le train roule trop vite."""
    r=base('prison'); b=r.body; q=random.Random(47); L=8.4; H_=2.72; chassis(r,L,q,c=FONTE); A=mat('#4a5262',.5,.45,scale=1.8); B_=mat('#3b4250',.5,.45,scale=1.8); F_=fonte(); g=laiton(); n=6; w=L/n
    box((-.6,0,SOL+1.3),(L-1.5,4.6,2.6),mat('#121018',.95),b,bevel=0) # devant : le sas de la petite porte
    for s in(-1,1):
        y=s*2.4
        for i in range(n):
            x=-L/2+w*(i+.5); fen=i in(1,3,4) if s<0 else i in(2,)
            if fen:
                box((x,y,SOL+.6),(w-.04,.16,1.2),A if i%2 else B_,b,bevel=.04,wob=.03); box((x,y,SOL+2.42),(w-.04,.16,.6),A if i%2 else B_,b,bevel=.04,wob=.03); [box((x+k*(w/2-.13),y,SOL+1.66),(.24,.15,.95),A,b,bevel=.03) for k in(-1,1)]
                box((x,y-s*.04,SOL+1.66),(w-.3,.05,.95),lueur('#c9863a',.3),b,bevel=0)
                for k in(-1,0,1):
                    if i==3 and s<0 and k==0: tube([(x,y+s*.05,SOL+1.2),(x+.03,y+s*.1,SOL+1.42)],.045,F_,b); tube([(x,y+s*.05,SOL+2.13),(x+.1,y+s*.18,SOL+1.98)],.045,F_,b); continue
                    cyl((x+k*.27,y+s*.05,SOL+1.66),.042,.042,.98,F_,b,seg=8)
            else: box((x,y,SOL+H_/2),(w-.04,.16,H_),A if i%2 else B_,b,bevel=.04,wob=.03)
            if s<0: [clou(b,(x+k*(w/2-.1),y-.1,SOL+z),.045).__setattr__('rotation_euler',(pi/2,0,0)) for k in(-1,1) for z in(.2,.85,2.5)]
        box((0,y+s*.04,SOL+1.12),(L,.14,.12),F_,b,bevel=.03); box((0,y+s*.04,SOL+.06),(L,.18,.16),F_,b,bevel=.03)
    # ceux qui regardent dehors
    for i,peau in((1,'#6a5548'),(3,'#57505f'),(4,'#4f5a52')):
        x=-L/2+w*(i+.5); z=SOL+1.55; sph((x,-2.36,z),(.3,.1,.36),mat(peau,.9,scale=3),b,seg=18,wob=.03); [(sph((x+k*.13,-2.45,z+.1),(.09,.05,.11),mat('#f0e6cc',.5),b,seg=12),sph((x+k*.13+.02,-2.495,z+.1),(.03,.015,.04),void(),b,seg=8)) for k in(-1,1)]
        for k in(-1,1): [box((x+k*.27+.0,-2.5,SOL+1.4+t*.07),(.1,.09,.055),mat(peau,.9),b,bevel=.02) for t in range(3)]
        if i==3: tube([(x-.12,-2.47,z-.13),(x,-2.49,z-.17),(x+.12,-2.47,z-.13)],.022,void(),b,res=2); poly([(-.22,0),(.22,0),(.22,.05),(-.22,.09)],.025,acier(),b,loc=(x+.42,-2.62,z-.18),rot=(0,0,0),bevel=.005)
        else: tube([(x-.09,-2.47,z-.17),(x,-2.49,z-.13),(x+.09,-2.47,z-.17)],.022,void(),b,res=2)
    x=-L/2+w*2.5; torus((x,-2.52,SOL+1.55),.22,.05,g,b,rot=(90,0,0)); box((x,-2.54,SOL+1.27),(.5,.14,.4),g,b,bevel=.06); sph((x,-2.62,SOL+1.3),(.05,.02,.05),void(),b,seg=8); box((x,-2.62,SOL+1.22),(.035,.02,.12),void(),b,bevel=0) # cadenas
    x=-L/2+.06; box((x,0,SOL+H_/2),(.16,4.7,H_),B_,b,bevel=.04,wob=.02); [box((x-.06,0,SOL+z),(.1,4.6,.14),F_,b,bevel=.03) for z in(.5,2.)]
    # le bout avant, en mesures finales : une petite porte de plain-pied, d'où sortent des bandits (ArcTrain::ExitX). Le battant s'ouvre vers le fond : la caméra le voit de face
    av=set(bpy.data.objects); x=L/2-.06; W=3.85; c=-.8; l=.6; h=2.06; y0,y1=c-l,c+l
    box((x,(y0-W)/2,SOL+H_/2),(.16,y0+W,H_),B_,b,bevel=.04,wob=.02); box((x,(y1+W)/2,SOL+H_/2),(.16,W-y1,H_),B_,b,bevel=.04,wob=.02); box((x,c,SOL+(h+H_)/2),(.16,2*l+.04,H_-h),B_,b,bevel=.03)
    for z in(.5,2.24):
        for u,v in(((-W+.05,y0-.12),(y1+.12,W-.05)) if z<h else ((-W+.05,W-.05),)): box((x+.06,(u+v)/2,SOL+z),(.1,v-u,.14),F_,b,bevel=.03)
    for y in(y0-.06,y1+.06): box((x+.07,y,SOL+h/2),(.14,.15,h+.1),g,b,bevel=.035,wob=.01)
    box((x+.07,c,SOL+h+.05),(.16,2*l+.34,.17),g,b,bevel=.04,wob=.01); box((x+.1,c,SOL+.02),(.3,2*l+.1,.07),F_,b,bevel=.02)
    box((L/2-1.28,c,SOL+1.2),(.06,2.4,2.4),lueur('#c9863a',.3),b,bevel=0); box((L/2-.7,c,SOL-.01),(1.2,2.4,.05),lueur('#7a4e2c',.14),b,bevel=0); [box((L/2-.7,c+k*1.2,SOL+1.2),(1.2,.06,2.4),lueur('#a8602e',.22),b,bevel=0) for k in(-1,1)]
    e=noeud(r,'porte',b,(x+.1,y1-.01,SOL+.05)); box((0,-l+.01,1.0),(.09,2*l-.04,1.96),mat(BORD,.8,scale=2),e,bevel=.04,wob=.015); [box((.05,-l+.01,z),(.05,2*l-.1,.13),F_,e,bevel=.02) for z in(.35,1.62)]
    for k in(-1,0,1): cyl((.045,-l+k*.16,1.18),.026,.026,.4,F_,e,seg=8)
    box((.04,-l,1.18),(.03,.52,.36),lueur('#c9863a',.3),e,bevel=0); sph((.1,-2*l+.16,.86),(.06,.06,.06),g,e,seg=10); box((-.05,-l+.01,1.0),(.03,2*l-.12,1.86),mat(BORD,.85,scale=2),e,bevel=.02)
    lanterne(b,(x+.3,c,SOL+h+.02),1.1,0)
    FINI.update(o.name for o in set(bpy.data.objects)-av)
    y1=4.12; m=7; pw=(L+.5)/m; avant=set(bpy.data.objects)
    for i in range(m): box((-(L+.5)/2+pw*(i+.5),0,SOL+2.86),(pw-.03,2*y1,.12),mat(['#3f4857','#4a5262','#38404e'][i%3],.5,.45,scale=1.6),b,bevel=.035,wob=.03); [clou(b,(-(L+.5)/2+pw*(i+.5)+k*(pw/2-.09),yy,SOL+2.92),.05) for k in(-1,1) for yy in(-3.9,-2.6,-1.3,0,1.3,2.6,3.9)]
    for s in(-1,1): box((0,s*y1,SOL+2.84),(L+.6,.12,.2),F_,b,bevel=.03)
    FINI.update(o.name for o in set(bpy.data.objects)-avant); return elargir(r)
# ---------------------------------------------------------------- briques à tenons (jouet d'enfant géant) : pas de 0,8 m
def brique(nx,ny,c):
    r=base('brique'); b=r.body; P=.8; H_=.96; m=mat(c,.42,scale=1.1,bump=.25)
    box((0,0,H_/2),(nx*P-.02,ny*P-.02,H_),m,b,bevel=.035,wob=.012)
    for i in range(nx):
        for j in range(ny): cyl(((i-(nx-1)/2)*P,(j-(ny-1)/2)*P,H_+.08),.24,.24,.2,m,b,seg=14 if nx*ny>8 else 24,bevel=.02 if nx*ny>8 else .03)
    return r
def passerelle():
    """Tôle et chaînes entre deux wagons : 1 m de long"""
    r=base('passerelle'); b=r.body; q=random.Random(33)
    for k in range(3): planche(b,((k-1)*.3,q.uniform(-.05,.05),-.05),(.27,7.2+q.uniform(-.3,.2),.08),GRIS[k],q,rot=(0,0,0),b=.03)
    for y in(-2.9,0,2.9): box((0,y,-.13),(1.05,.16,.1),fonte(),b,bevel=.03); [clou(b,((k-1)*.3,y,.0),.045) for k in range(3)]
    return r
def levier():
    """Le poste de conduite, vissé au bout du dernier toit : un secteur cranté, un grand levier. Le mécanicien a remplacé le pommeau perdu par son canard de bain en bois."""
    r=base('levier'); b=r.body; w=mat('#5f4433',.88,scale=3); F=fonte(); L=laiton(); N=mat('#c89a3c',.7,scale=3)
    box((0,0,.05),(.72,.62,.1),w,b,bevel=.03,wob=.02); [clou(b,(x,y,.11),.05) for x in(-.27,.27) for y in(-.23,.23)]
    for s in(-1,1):
        cyl((s*.13,0,.34),.06,.1,.5,F,b,seg=14)
        tube([(s*.13,.5*sin(a),.3+.5*cos(a)) for a in [math.radians(-52+104*k/12) for k in range(13)]],.045,L,b)
        for k in range(4): a=math.radians((-38,-22,0,30)[k]); sph((s*.13,.5*sin(a),.3+.5*cos(a)),(.05,.05,.05),F,b,seg=10)
    cyl((.27,-.14,.42),.07,.08,.62,L,b,seg=14); sph((.27,-.14,.76),(.085,.085,.07),L,b,seg=14); tube([(.27,-.14,.6),(.27,-.3,.62)],.025,L,b)
    m=noeud(r,'manche',b,(0,0,.3)); tube([(0,0,-.05),(0,.01,.45),(0,0,.86)],[.055,.045,.04],F,m); tube([(0,0,.62),(0,0,.9)],.06,w,m); tube([(-.17,0,0),(.17,0,0)],.05,L,m)
    sph((0,-.01,1.02),(.13,.19,.115),N,m,seg=18,wob=.03); sph((0,-.13,1.18),(.095,.1,.095),N,m,seg=16,wob=.02); sph((0,-.245,1.165),(.05,.06,.022),mat('#a85a30',.75),m,seg=12); sph((0,.17,1.07),(.05,.07,.05),N,m,seg=10)
    [sph((k*.075,-.18,1.21),(.02,.014,.026),void(),m,seg=8) for k in(-1,1)]
    return r
def desert_sol(L=28.,loin=False):
    """Terre du désert : 28 m le long de la voie, se raccorde bout à bout. La voie passe à y=0, le fond est vers +y."""
    r=base('sol'); b=r.body; q=random.Random(8); w=2*pi/L
    def z(x,y):
        d=max(0.,abs(y)-3.2); k=min(1.,d/9); return -.19+.05*sin(w*3*x+y*1.3)*min(1,d)+k*(.28*sin(w*2*x+y*.33)+.2*sin(w*x-y*.21+1)+.16*sin(w*4*x+y*.5))+.55*k*k*(1 if y>0 else .3)+_loin(x,y)
    nx=14 if loin else 28; Y=[-20,-16,-13,-10.5,-8.5,-7,-5.8,-4.8,-4,-3.2,-2.4,-1.2,0,1.2,2.4,3.2,4,4.8,5.8,7,8.2,9.5,11,12.5,14,16,18,20,22,23.5,25,26.5,28,30.5,33,35.5,38,40.5,43,46,49,52,55.5,59,63,67,71,76,81,87,93,100,107,115,124,134,144,154,165]
    TOUS=Y
    if loin: Y=[-20,-19,-16,-10.5,-5.8,-3.2,0,3.2,5.8,9.5,12.5,16,20,23.5,28,33,38,43,49,55.5,63,71,81,93,107,124,144,165]
    v=[(-L/2+L*i/nx,y,z(-L/2+L*i/nx,y)) for y in Y for i in range(nx+1)]; F=[]; N=nx+1; C=[]
    for j in range(len(Y)-1):
        for i in range(nx): F.append((j*N+i,j*N+i+1,j*N+N+i+1,j*N+N+i))
    if loin: # les deux bords gardent tous les rangs de la dalle détaillée : posées l'une contre l'autre, elles tombent pile, sans fente
        for c,X_ in((0,-L/2),(nx,L/2)):
            for j in range(len(Y)-1):
                k=[y for y in TOUS if Y[j]<y<Y[j+1]]; n0=len(v); v+=[(X_,y,z(X_,y)) for y in k]; e=list(range(n0,n0+len(k)))
                if c==0: F[j*nx]=(j*N,j*N+1,j*N+N+1,j*N+N,*e[::-1])
                else: F[j*nx+nx-1]=(j*N+nx-1,j*N+nx,*e,j*N+N+nx,j*N+N+nx-1)
    o=link(mesh(v,F),mat('#8a4a32',.95,scale=1.2),b)
    # taches et ornières de couleur, étirées le long de la marche : ce sont elles qui filent sous le train
    at=o.data.attributes.new('peint','FLOAT_COLOR','POINT'); A,B_,D_=[lin(c) for c in(*SABLE,'#96513a')]
    for i,(x,y,_) in enumerate(v):
        s=.5+.5*sin(w*2*x+1.7*sin(y*.8)+y*.6); t=max(0.,sin(w*3*x-y*1.1+2*sin(w*x+y*.4)))**3; c=[A[k]*(1-s)+B_[k]*s for k in range(3)]; c=[c[k]*(1-t*.7)+D_[k]*t*.7 for k in range(3)]
        if abs(y)<3: c=[m*.8 for m in c]
        f=min(.06,max(0,y-30)/220); pale=lin('#c08a84'); c=[c[k]*(1-f)+pale[k]*f for k in range(3)] # le lointain pâlit, comme au canyon
        at.data[i].color=(*c,0.)
    for i in range(0 if loin else 22): # cailloux et touffes
        x=q.uniform(-L/2+.4,L/2-.4); y=q.choice([-1,1,1])*q.uniform(3.4,16 if i%3 else 9); s=q.uniform(.12,.42)
        if i%4: sph((x,y,z(x,y)+s*.2),(s*1.2,s,s*.7),mat(q.choice(TERRE),.95,scale=2),b,seg=8,rot=(0,0,q.uniform(0,180)))
        else: [tube([(x,y,z(x,y)-.05),(x+.16*cos(a),y+.16*sin(a),z(x,y)+.22),(x+.34*cos(a),y+.34*sin(a),z(x,y)+.3)],[.035,.028,.006],mat(q.choice(['#8a7a4a','#6d6a44','#a08a58']),.95),b,res=1) for a in[k*1.05+x for k in range(6)]]
    return r
# ---------------------------------------------------------------- canyon : cinq dalles de 28 m d'affilée, puis le désert reprend
FOND=-26.
SABLE=('#b56b3c','#d28f4e') # sable doré du soir, comme dans la vallée peinte (fond.py)
ROCHES=('#c06c46','#a85640','#cc8255','#964a3e','#b86342','#d09468','#8a443c','#b05e44') # corail, sans trop de contraste entre les couches
def _loin(x,y): # plus de falaise : la plaine continue des deux côtés, avec de longues bosses au fond. La même formule que ArcTrain::Ground
    w=2*pi/28; g=max(0.,min(1.,(y-43)/40)); return g*(.4*sin(w*x+y*.09)*sin(y*.13)+.2*sin(2*w*x-y*.17))-.004*max(0.,-y-20)**1.3
def _desert(x,y):
    w=2*pi/28; d=max(0.,abs(y)-3.2); k=min(1.,d/9); return -.19+.05*sin(w*3*x+y*1.3)*min(1,d)+k*(.28*sin(w*2*x+y*.33)+.2*sin(w*x-y*.21+1)+.16*sin(w*4*x+y*.5))+.55*k*k*(1 if y>0 else .3)+_loin(x,y)
def _lit(y): return 70+7*sin(y*.045)+4*sin(y*.09+1)
def canyon_z(x,y):
    """x : 0 à 140, le long de la voie ; rend (hauteur, profondeur 0-1)"""
    u=abs(x-_lit(y))+1.6*sin(y*.31+x*.05)+1.1*sin(y*.73+2)+.012*max(0,y)*0; t=max(0.,min(1.,(47-u)/19)) # 0 en haut, 1 au fond
    n=4; e=t*n; i=math.floor(e); f=e-i; k=(i+max(0.,min(1.,(f-.42)/.34)))/n; k=min(1.,k) # terrasses de roche
    d=_desert(x-14,y); z=d*(1-k)+(FOND+.8*sin(x*.4+y*.3))*k; r=max(0.,1-abs(x-_lit(y))/7.5) # la rivière creuse encore un peu
    return z-1.6*min(1.,r*2.2),k
def canyon(i):
    r=base('sol'); b=r.body; nx=[34,28,16,28,34][i]; Y=[-112,-103,-95,-87,-80,-73,-67,-61,-56,-51,-47,-43,-39,-35,-32,-29,-26,-21,-17,-13.5,-10.5,-8,-6,-4.2,-2.4,0,2.4,4.2,6,8,10.5,13.5,17,20,22,24,26,28,31,35,39,43,47,52,57,62,68,74,81,88,96,105,115,126,138,151,165]; v=[];C=[]
    couches=[lin(c) for c in ROCHES]; haut=[lin(k) for k in SABLE]
    for y in Y:
        for m in range(nx+1):
            x=28*i+28*m/nx; z,k=canyon_z(x,y); v.append((x-28*i-14,y,z)); s=.5+.5*sin(2*pi/28*2*x+1.7*sin(y*.8)+y*.6)
            if k<.02: c=[haut[0][j]*(1-s)+haut[1][j]*s for j in range(3)]
            else: h=(z-FOND)/3.1+.5*sin(x*.13+y*.05); c=couches[int(h)%8]
            if k>.97: c=lin('#8a5a42')
            f=min(.06,max(0,y-30)/220); pale=lin('#c08a84'); c=[c[j]*(1-f)+pale[j]*f for j in range(3)] # le lointain pâlit
            C.append((*c,0.))
    N=nx+1; F=[(j*N+m,j*N+m+1,j*N+N+m+1,j*N+N+m) for j in range(len(Y)-1) for m in range(nx)]; o=link(mesh(v,F),mat('#8a4a32',.95),b); at=o.data.attributes.new('peint','FLOAT_COLOR','POINT')
    for q_,c in enumerate(C): at.data[q_].color=c
    if i==2: # l'eau, turquoise sombre, qui part vers le fond
        yy=[-112+4*j for j in range(70)]; bords_=[(-6.4,0),(-4.3,.9),(-1.8,1.3),(1.6,1.3),(4.4,.9),(6.4,0)] # le lit : clair et terreux aux bords, sombre au milieu, limites ondulées
        E=[(_lit(y)-70+x+a*sin(y*.23+x),y,FOND-.75) for y in yy for x,a in bords_]
        for k,c in enumerate(('#4a6660','#2c5559','#1d3f47','#254b51','#506a60')): link(mesh(E,[(6*j+k,6*j+k+1,6*j+k+7,6*j+k+6) for j in range(len(yy)-1)]),mat(c,.35),b)
        q=random.Random(3)
        for j in range(40): y=q.uniform(-60,90); x=_lit(y)-70+q.uniform(-5.4,5.4); box((x,y,FOND-.7),(q.uniform(.2,.35),q.uniform(1.5,4.5),.05),mat('#6d918c',.5),b,bevel=0)
    return r
def ciel():
    """Le bout du monde : un anneau de ciel du soir, à 178 m ; montagnes et mesas sont peintes devant (fond.py). Il tourne lentement quand la voie tourne. Couleurs peintes, qui luisent juste assez pour ne pas dépendre du soleil."""
    r=base('sol'); b=r.body; n=144
    def anneau(R,rangs,haut=None):
        v=[];C=[]
        for z,c in rangs:
            for i in range(n+1): a=2*pi*i/n; Z=z if z is not None else haut(a); v.append((R*cos(a),R*sin(a),Z)); C.append((*lin(c),.075))
        N=n+1; F=[(j*N+i,j*N+N+i,j*N+N+i+1,j*N+i+1) for j in range(len(rangs)-1) for i in range(n)]; o=link(mesh(v,F),mat('#8a4a32',.95),b); at=o.data.attributes.new('peint','FLOAT_COLOR','POINT')
        for k,c in enumerate(C): at.data[k].color=c
    def mesas(seed,h,creux):
        q=random.Random(seed); T=[]; a=0
        while a<2*pi-.12: d=q.uniform(.06,.24); T.append((a,a+d,q.uniform(.45,1.)*h)); a+=d+q.uniform(.03,creux)
        def f(a):
            z=.6+.5*sin(a*9)+.4*sin(a*17+1)
            for a0,a1,H in T:
                u=min(a-a0,a1-a)
                if u>-.03: z=max(z,H*min(1.,(u+.03)/.05)**.7 if u<.02 else H+.35*sin(a*60))
            return z
        return f
    anneau(178,[(-34,'#a8737a'),(0,'#c98a78'),(5,'#eba673'),(13,'#e9986f'),(26,'#c97a78'),(44,'#8d5f80'),(70,'#554473'),(120,'#33305a')])
    return r
def pont():
    """7 m de pont de bois : une palée de 26 m et le tablier sous les rails"""
    r=base('pont'); b=r.body; q=random.Random(51); w=mat('#6a4630',.88,scale=3); w2=mat('#563726',.9,scale=3); H_=25.6
    for y in(-1.2,1.2): box((0,y,-.5),(7.04,.36,.55),w2,b,bevel=.04,wob=.02)
    for i in range(7): box((-3.5+i+.5,0,-.2),(.4,4.9,.18),mat(['#6a4630','#7a5238','#5c3d2b'][i%3],.88,scale=3),b,bevel=.03,rot=(0,0,q.uniform(-2,2)))
    for s in(-1,1):
        box((0,s*2.4,.28),(7.04,.12,.14),w,b,bevel=.03)
        for x in(-2.3,0,2.3): box((x,s*2.4,.02),(.14,.14,.6),w,b,bevel=.02)
    for y0,y1 in((-1.5,-5.2),(-.5,-1.7),(.5,1.7),(1.5,5.2)): tube([(0,y0,-.75),(0,(y0+y1)/2,-.75-H_/2),(0,y1,-.75-H_)],.24,w,b,res=2)
    for k in range(6):
        t0=k/5; z=-.95-(H_-1)*t0; l=1.8+3.8*t0; box((0,0,z),(.3,2*l,.28),w2,b,bevel=.03)
        if k<5: t1=(k+1)/5; z1=-.95-(H_-1)*t1; l1=1.8+3.8*t1; tube([(.2,-l,z),(.2,l1,z1)],.12,w2,b,res=1); tube([(-.2,l,z),(-.2,-l1,z1)],.12,w2,b,res=1)
    for y in(-2.6,2.6): tube([(-3.5,y*.8,-8.8),(0,y,-8.6),(3.5,y*.8,-8.8)],.12,w2,b,res=1); tube([(0,y,-8.6),(3.5,y*.7,-1.)],.13,w2,b,res=1); tube([(0,y,-8.6),(-3.5,y*.7,-1.)],.13,w2,b,res=1)
    return elargir(r)
# ---------------------------------------------------------------- GALERIES : un plancher où l'on passe en dessous, un étage du côté du fond (dessus à 2,92 m du plancher)
ETAGE=2.92; BORD_ETAGE=-.46 # où commence l'étage, en travers
def galerie(v):
    """Deux étages, tout ouvert du côté de la caméra. 1 : le saloon, sous l'oeil d'un bison empaillé qui trouve son chapeau trop petit. 2 : les couchettes, où un géant dort avec les pieds dehors."""
    r=base('galerie'); b=r.body; q=random.Random(60+v); L=8.4; Y=LARGE/2; chassis(r,L,q,c=BORD if v==1 else '#4d5a3f'); plancher(b,L,LARGE,q,PLANCHES if v==1 else GRIS)
    W1=mat(BORD if v==1 else '#5a6648',.8,scale=2); W2=mat(BORD2 if v==1 else '#46513a',.85,scale=2); C=mat(CREME,.8,scale=3); F=fonte(); g=laiton(); Z=SOL+ETAGE; m0,m1=BORD_ETAGE,Y; cs=['#6a4a34','#5d4130','#775540'] if v==1 else ['#5b5a48','#4f5040','#68664f']
    n=round(L/.42); w=L/n
    for i in range(n): x=-L/2+w*(i+.5); planche(b,(x,(m0+m1)/2,Z-.05+q.uniform(-.01,.008)),(w-.03,m1-m0+q.uniform(-.03,.07),.12),q.choice(cs),q); [clou(b,(x,y,Z+.015),.026,F) for y in(m0+.2,m1-.25)]
    box((0,m0+.1,Z-.2),(L,.2,.2),W1,b,bevel=.04,wob=.02); box((0,m0-.02,Z-.06),(L+.06,.1,.12),g,b,bevel=.03)
    for i in range(14): x=-L/2+.3+(L-.6)*i/13; sph((x,m0+.06,Z-.33),(.25,.05,.17),C if i%2 else W2,b,seg=12) # lambrequin
    for x in(-L/2+.16,L/2-.16):
        box((x,m0+.12,SOL+ETAGE/2-.1),(.2,.2,ETAGE-.2),W1,b,bevel=.04,wob=.02); box((x,m0+.12,SOL+.12),(.3,.3,.24),g,b,bevel=.04)
        for s in(-1,1): tube([(x,m0+.12,Z-.95),(x-.75*(1 if x>0 else -1),m0+.12,Z-.25)],.055,W1,b,res=1)
    # le mur du fond : soubassement plein, planches jusqu'au plafond ; tout ce qui est accroché touche ce mur
    k=3; w=L/k; box((0,Y-.08,SOL+.45),(L,.14,.9),W2,b,bevel=.03,wob=.02); box((0,Y-.1,SOL+.94),(L+.04,.26,.1),C,b,bevel=.03,wob=.015); box((0,Y-.08,Z-.24),(L,.16,.26),W1,b,bevel=.04)
    for i in range(k+1): x=-L/2+.12+(L-.24)*i/k; box((x,Y-.1,SOL+ETAGE/2-.06),(.24,.24,ETAGE-.14),W1,b,bevel=.04,wob=.02); box((x,Y-.18,Z-.45),(.34,.16,.12),g,b,bevel=.03)
    for i in range(k): [box((-L/2+w*(i+.5)+s*w*.23,Y-.17,SOL+.5),(w*.38,.07,.6),W1,b,bevel=.05,wob=.02) for s in(-1,1)]
    m=22; pw=L/m; mur=[lueur(c,.2) for c in(('#9a6c3e','#8f6237','#a47646') if v==1 else ('#868258','#7b784f','#918c62'))] # éclairé par les lanternes : ceux qui sont dessous se détachent
    for i in range(m): box((-L/2+pw*(i+.5),Y-.1+q.uniform(-.008,.008),SOL+(.94+ETAGE-.3)/2),(pw-.012,.1,ETAGE-.3-.9),mur[(i*2+i//4)%3],b,bevel=.018,wob=.008)
    box((0,Y-.03,SOL+(.9+ETAGE-.2)/2),(L-.06,.05,ETAGE-1.1),W2,b,bevel=0) # dehors, du bois sombre ; pas un jour aux joints
    box((0,(m0+m1)/2,Z-.125),(L-.08,m1-m0-.1,.03),W2,b,bevel=0) # et sous l'étage
    # garde-corps du fond, à l'étage
    for i in range(7): x=-L/2+.15+(L-.3)*i/6; box((x,Y-.07,Z+.3),(.1,.1,.62),W1,b,bevel=.03)
    box((0,Y-.07,Z+.62),(L,.16,.09),g,b,bevel=.03); tube([(-L/2+.1,Y-.07,Z+.34),(0,Y-.07,Z+.3),(L/2-.1,Y-.07,Z+.34)],.028,F,b)
    for i,x in enumerate((-2.8,0,2.8)): tube([(x,1.5,Z-.1),(x,1.5,Z-.42)],.012,F,b); lanterne(b,(x,1.5,Z-.68),1.2,0)
    if v==1:
        # l'étagère à bouteilles, à gauche ; la bête, au milieu
        for z in(1.35,1.95): box((-2.8,Y-.26,SOL+z),(2.2,.24,.06),C,b,bevel=.015)
        for i in range(13): x=-3.75+i*.158*(1 if i<7 else 1)+(.0 if i<7 else .0); zz=1.38 if i%2 else 1.98; c=q.choice(['#5a6b4a','#7a5638','#45606a','#8a6a3a']); h=q.uniform(.24,.36); lathe([(.0005,0),(.062,0),(.066,h*.6),(.024,h*.8),(.026,h),(.0005,h)],mat(c,.35),b,loc=(x,Y-.27,SOL+zz),seg=10)
        e=empty('bison',b,(0,Y-.3,SOL+1.86)); P=mat('#5a4030',.95,scale=3,bump=.5); lathe([(.0005,0),(.55,0),(.52,.1),(.0005,.12)],mat(PLANCHES[1],.8),e,rot=(90,0,0),loc=(0,.12,0),seg=20)
        sph((0,-.12,.05),(.44,.3,.46),P,e,wob=.05,seg=20); sph((0,-.4,-.14),(.27,.22,.24),mat('#7a5c46',.9),e,seg=16); [sph((s*.1,-.61,-.12),(.035,.02,.05),void(),e,seg=8) for s in(-1,1)]
        for s in(-1,1): tube([(s*.36,-.14,.24),(s*.66,-.2,.3),(s*.7,-.24,.6)],[.1,.075,.02],mat('#c8b48a',.6),e); sph((s*.2,-.38,.13),(.095,.05,.11),mat('#f0e6cc',.5),e,seg=12); sph((s*.2-.03,-.425,.16),(.032,.02,.045),void(),e,seg=8)
        cyl((.06,-.16,.52),.24,.24,.04,mat('#2f2630',.9),e,seg=18); cyl((.06,-.16,.62),.14,.16,.2,mat('#2f2630',.9),e,seg=16)
        box((2.8,Y-.22,SOL+1.7),(1.5,.08,.95),mat('#3a2a22',.8),b,bevel=.05); box((2.8,Y-.27,SOL+1.7),(1.26,.05,.72),mat('#8fa0a0',.25,.3),b,bevel=.03) # le miroir
        for i in range(5): torus((2.8+(i-2)*.29,Y-.29,SOL+2.24),.07,.02,g,b,rot=(90,0,0))
    else:
        for i,x in enumerate((-2.8,0,2.8)):
            for j,z in enumerate((.62,1.68)):
                box((x,Y-.36,SOL+z),(2.3,.6,.1),W1,b,bevel=.03); box((x,Y-.36,SOL+z+.13),(2.2,.54,.17),mat('#b8a888',.95,scale=3),b,bevel=.07,wob=.03); sph((x-.86,Y-.36,SOL+z+.27),(.24,.22,.1),C,b,seg=12)
                if (i,j)!=(1,0): sph((x+.25,Y-.36,SOL+z+.27),(.78,.25,.2),mat(['#7c3a30','#4a5a6e','#6a6b45','#7a5638','#5b4a55','#6e5a3a'][i*2+j],.95,scale=3,bump=.5),b,wob=.06,seg=18)
                if (i,j) in((0,1),(2,0)): sph((x-.72,Y-.4,SOL+z+.36),(.17,.17,.18),mat('#8a6a55',.9),b,seg=14); tube([(x-.75,Y-.42,SOL+z+.5),(x-.95,Y-.44,SOL+z+.58)],[.15,.03],mat('#6d7a86',.95),b)
        # le géant : une montagne sous la couverture, et des pieds énormes qui dépassent
        sph((.1,Y-.42,SOL+1.0),(1.15,.36,.42),mat('#4a5a6e',.95,scale=3,bump=.5),b,wob=.07,seg=22); peau=mat('#a07860',.9)
        for s in(-1,1): e=empty('pied',b,(1.42,Y-.5+s*.17,SOL+.98),(0,0,0)); sph((0,0,0),(.13,.12,.24),peau,e,seg=14); [sph((.02+.0*t,(t-1.5)*.055,.25-.02*abs(t-1)),(.045,.034,.05),peau,e,seg=8) for t in range(4)]
        tube([(-3.9,Y-.75,Z-.5),(-2.4,Y-.75,Z-.72),(-1.4,Y-.72,Z-.5)],.012,mat('#c9b894',.9),b) # le linge
        for x,c in((-3.1,'#8a4038'),(-2.75,'#8a4038'),(-2.1,'#b8a888')): tube([(x,Y-.75,Z-.66),(x,Y-.76,Z-.95),(x+.13,Y-.78,Z-1.02)],[.07,.075,.07],mat(c,.95,scale=3),b)
    return r
def wagon_betail():
    """Longue plateforme à bestiaux. Il ne reste qu'un mouton : il a passé la tête entre les planches du fond pour voir le paysage, et elle ne ressort plus."""
    r=base('betail'); b=r.body; q=random.Random(71); L=8.4; Y=LARGE/2; chassis(r,L,q,c=BORD2); plancher(b,L,LARGE,q,GRIS,'y')
    for i in range(8):
        x=-L/2+.12+(L-.24)*i/7; box((x,Y-.1,SOL+.62),(.16,.16,1.28+q.uniform(-.06,.08)),mat(BORD2,.85,scale=3),b,bevel=.035,wob=.02); box((x,-Y+.08,SOL+.1),(.16,.14,.34),mat(BORD2,.85,scale=3),b,bevel=.03)
    for k,z in enumerate((.22,.6,.98)):
        for x0,x1 in((-L/2,-.1),(.05,L/2)):
            if k==1 and x0>0: x0=2.2; planche(b,(.62,Y-.16,SOL+z),(1.1,.08,.24),q.choice([BORD,'#7a3a30']),q)
            planche(b,((x0+x1)/2,Y-.16,SOL+z+q.uniform(-.02,.02)),(x1-x0,.08,.24),q.choice([BORD,BORD2,'#7a3a30']),q,rot=(0,q.uniform(-.8,.8),0))
    planche(b,(0,-Y+.06,SOL+.16),(L,.07,.2),BORD2,q)
    e=empty('mouton',b,(1.65,Y-.62,SOL+.0),(0,0,-8)); lai=mat('#cfc4ae',1.,scale=4,bump=.7); no=mat('#3a3036',.9)
    sph((0,0,.68),(.4,.52,.38),lai,e,wob=.1,seg=20)
    for i in range(16): a=q.uniform(0,2*pi); t=q.uniform(-.9,.9); rr=math.sqrt(1-t*t); sph((.36*rr*cos(a),.46*t,.68+.34*rr*sin(a)),(.16,.16,.15),lai,e,seg=10,wob=.05)
    sph((0,-.56,.78),(.11,.12,.13),lai,e,seg=10); [cyl((sx*.2,sy,.2),.055,.065,.42,no,e,seg=8) for sx in(-1,1) for sy in(-.26,.24)]; tube([(0,.4,.75),(0,.7,.82)],[.17,.15],no,e); sph((0,.86,.86),(.16,.24,.17),no,e,seg=14)
    for i in range(16): x=q.uniform(-3.8,3.8); y=q.uniform(-3.4,3.2); a=q.uniform(0,6.3); tube([(x,y,SOL+.03),(x+.18*cos(a),y+.18*sin(a),SOL+.06),(x+.36*cos(a+.3),y+.36*sin(a+.3),SOL+.03)],.02,mat('#b8954e',.95),b,res=1)
    lathe([(.0005,0),(.34,0),(.4,.3),(.36,.3),(.31,.06),(.0005,.06)],mat('#6b5a48',.85),b,loc=(3.3,Y-.7,SOL),seg=16); cyl((3.3,Y-.7,SOL+.2),.33,.33,.04,mat('#4f7480',.25),b,seg=16)
    return r
# ---------------------------------------------------------------- LA GARE : un quai à la hauteur des planchers, le bord des wagons à y=0, il s'étend vers +y
QUAI_L=4000/130; QUAI_P=1000/130
def quai():
    GARE_L=10.1; r=base('quai'); b=r.body; q=random.Random(77); L=QUAI_L; P=QUAI_P; n=round(L/.6); w=L/n
    for i in range(n): x=-L/2+w*(i+.5); planche(b,(x,P/2+.04,SOL-.05+q.uniform(-.01,.01)),(w-.03,P-.06+q.uniform(-.05,.08),.13),q.choice(PLANCHES),q)
    box((0,.1,SOL-.22),(L,.2,.22),mat(BORD2,.8,scale=3),b,bevel=.04); box((0,.02,SOL-.02),(L+.04,.12,.12),laiton(),b,bevel=.03)
    for i in range(9): x=-L/2+.4+(L-.8)*i/8; [box((x,y,.45),(.3,.3,1.5),mat('#4a3429',.9,scale=3),b,bevel=.04,wob=.03) for y in(.35,P-.3)]
    for s in(-1,1): # barrières aux deux bouts et au fond, sauf devant la gare
        for y in(.6,2.9,5.2,P-.15): box((s*(L/2-.12),y,SOL+.5),(.16,.16,1.02),mat(BORD2,.85,scale=3),b,bevel=.035)
        for z in(.45,.86): planche(b,(s*(L/2-.12),P/2+.2,SOL+z),(.07,P-.7,.18),BORD,q)
    for i in range(12):
        x=-L/2+.2+(L-.4)*i/11
        if abs(x)<GARE_L: continue
        box((x,P-.12,SOL+.5),(.16,.16,1.02),mat(BORD2,.85,scale=3),b,bevel=.035)
    for s in(-1,1): [planche(b,(s*(L/2+GARE_L)/2,P-.12,SOL+z),(L/2-GARE_L-.1,.07,.18),BORD,q) for z in(.45,.86)]
    for x in(-14.7,-10.7,10.7,14.7): tube([(x,P-.5,SOL),(x,P-.5,SOL+2.5),(x,P-.85,SOL+2.75)],.07,fonte(),b); lanterne(b,(x,P-.95,SOL+2.42),1.35,0) # lanternes
    # malles oubliées, dont une qui s'est assise pour attendre
    for x,y,s,c in((-12.8,P-.7,.8,LEATH),(-12.2,P-.75,.6,'#6a5a3a'),(-12.7,P-.7,.5,'#5a3030')): z=SOL+(0 if s!=.5 else .8*.62); box((x,y,z+s*.31),(s*1.3,s*.8,s*.6),mat(c,.8,scale=3),b,bevel=.06,wob=.03); [box((x+t*s*.4,y,z+s*.31),(.07,s*.84,s*.64),laiton(),b,bevel=.015) for t in(-1,1)]
    planche(b,(12.7,P-.6,SOL+.45),(2.4,.5,.09),PLANCHES[2],q); planche(b,(12.7,P-.32,SOL+.85),(2.4,.07,.3),PLANCHES[1],q,rot=(-8,0,0)); [box((12.7+x,P-.6,SOL+.22),(.1,.42,.44),fonte(),b,bevel=.03) for x in(-1,1)]
    m=empty('malle',b,(12.3,P-.6,SOL+.5)); box((0,0,.2),(.62,.36,.4),mat('#7a4a2c',.8,scale=3),m,bevel=.05); [sph((sx*.12,-.2,.27),(.06,.03,.075),mat('#f0e6cc',.5),m,seg=10) for sx in(-1,1)]; [sph((sx*.12+.01,-.225,.27),(.022,.014,.03),void(),m,seg=8) for sx in(-1,1)]; [tube([(sx*.16,-.15,.02),(sx*.16,-.34,.0),(sx*.16,-.36,-.3)],.035,mat('#5a3826',.7),m) for sx in(-1,1)]; lathe([(.2,0),(.13,.03),(.12,.16),(.0005,.17)],mat('#2f2630',.9),m,loc=(0,0,.4),seg=14)
    return r
def tapis():
    """Le tapis du marchand : du milieu du wagon plat jusqu'à ses socles. Des chevrons dorés montrent qu'on y va par la gauche et qu'on en revient par la droite. Origine au bord du quai, au plancher ; il court selon y."""
    r=base('tapis'); b=r.body; q=random.Random(91); Y0,Y1,W=-2.5,3.05,1.54; R_=mat('#7c2a2c',.95,scale=2.5); O=mat('#b58a3e',.8,scale=3); n=9
    for i in range(n): y=Y0+(Y1-Y0)*(i+.5)/n; box((0,y,.025+q.uniform(0,.012)),(2*W,(Y1-Y0)/n+.02,.05),R_,b,bevel=.02,wob=.012)
    for s in(-1,1): box((s*(W-.12),(Y0+Y1)/2,.06),(.1,Y1-Y0-.1,.03),O,b,bevel=.012,wob=.01)
    for s in(-1,1):
        for k in range(4):
            y=Y0+.75+k*1.3
            for t in(-1,1): box((s*.7+t*.2,y,.062),(.56,.15,.03),O,b,rot=(0,0,t*(38 if s>0 else -38)),bevel=.012)
        for k in range(12): tube([(s*(W-.1)*(k/11),e_,.03) if 0 else ((k-5.5)*.26+s*.03,(Y0 if s<0 else Y1),.03),((k-5.5)*.26+s*.05,(Y0-.17 if s<0 else Y1+.17),.015)],.03,O,b,res=1) # franges
    for s in(-1,1): # une lanterne de chaque côté du passage
        x=s*(W+.2); cyl((x,.12,.5),.09,.07,1.,fonte(),b,seg=12); cyl((x,.12,.06),.2,.14,.12,fonte(),b,seg=14); lanterne(b,(x,.12,1.26),1.5,0)
    # le même escargot qu'au magasin, en petit, dort en rond sur le bord du tapis
    e=empty('escargot',b,(W-.35,Y1-.4,.05),(0,0,30)); sph((0,0,.12),(.13,.07,.13),mat('#7a3f4c',.6,scale=2),e,seg=16); torus((0,-.06,.13),.07,.018,O,e,rot=(90,0,0)); tube([(-.14,0,.03),(.02,0,.03),(.2,0,.04)],[.04,.05,.045],mat('#8a7450',.6),e)
    return r
def gare():
    """La petite gare : un auvent, une porte, un guichet où le guichetier est un crâne qui n'a jamais vu passer un train à l'heure. Origine au sol du quai, au milieu de la façade ; elle regarde vers -y."""
    r=base('gare'); b=r.body; q=random.Random(79); A=mat('#8a6a48',.85,scale=2); T=['#3a565c','#33505a','#44616a','#2e4650']; W=mat(BORD2,.85,scale=3); C=mat(CREME,.8,scale=3); L=9.6; H_=3.3
    n=round(L/.4)
    for i in range(n): x=-L/2+L*(i+.5)/n; planche(b,(x,.08,H_/2),(L/n-.02,.14,H_+q.uniform(-.03,.05)),q.choice(['#8a6a48','#7d5f40','#947352','#846545']),q)
    box((0,1.9,H_/2-1.),(L-.1,3.4,H_+1.8),A,b,bevel=.04); box((0,-.02,.12),(L+.1,.16,.24),W,b,bevel=.03)
    # fronton
    P=[(-L/2-.1,H_-.1),(-L/2-.1,H_+.7),(-2.6,H_+.8),(-2.2,H_+1.75),(2.2,H_+1.75),(2.6,H_+.8),(L/2+.1,H_+.7),(L/2+.1,H_-.1)]; poly(P,.16,mat('#7d5f40',.85,scale=2),b,loc=(0,.1,0),bevel=.03)
    for x0,x1,z in((-L/2-.2,-2.5,H_+.78),(-2.4,2.4,H_+1.82),(2.5,L/2+.2,H_+.78)): box(((x0+x1)/2,.05,z),(x1-x0,.36,.14),C,b,bevel=.03)
    # au fronton, une petite locomotive et une horloge sans aiguilles
    box((-.75,-.04,H_+1.15),(1.3,.1,.42),mat('#33505a',.7),b,bevel=.06); box((-1.2,-.04,H_+1.45),(.42,.1,.36),mat('#33505a',.7),b,bevel=.05); cyl((-.3,-.04,H_+1.5),.1,.07,.34,mat('#33505a',.7),b,seg=10); [torus((x,-.1,H_+.92),.13,.035,C,b,rot=(90,0,0)) for x in(-1.2,-.75,-.3)]
    torus((1.1,-.06,H_+1.2),.42,.07,laiton(),b,rot=(90,0,0)); cyl((1.1,-.03,H_+1.2),.4,.4,.06,mat('#e0d2ac',.7),b,rot=(90,0,0),seg=24); [sph((1.1+.32*sin(k*pi/6),-.08,H_+1.2+.32*cos(k*pi/6)),(.025,.012,.025),void(),b,seg=6) for k in range(12)]
    # auvent
    for i in range(12): x=-L/2+L*(i+.5)/12; planche(b,(x,-.85,H_-.34),(L/12-.02,2.,.09),T[i%4],q,rot=(14,0,0))
    for x in(-L/2+.3,L/2-.3): box((x,-1.65,(H_-.6)/2),(.16,.16,H_-.55),W,b,bevel=.03,wob=.02); tube([(x,-1.6,H_-1.2),(x,-.9,H_-.55)],.05,W,b,res=1)
    # porte, fenêtre, guichet
    box((-3.1,-.02,1.1),(1.25,.12,2.2),W,b,bevel=.04); box((-3.1,-.06,1.55),(.8,.06,.8),lueur('#e0953a',.5),b,bevel=.03); sph((-2.66,-.12,1.05),(.05,.05,.05),laiton(),b,seg=8)
    box((3.2,-.02,1.65),(1.6,.12,1.2),C,b,bevel=.04); box((3.2,-.05,1.65),(1.36,.08,.96),lueur('#e0953a',.45),b,bevel=.02); [box((3.2+x,-.1,1.65),(.05,.05,.96),W,b,bevel=0) for x in(-.35,0,.35)]
    box((0,-.02,1.62),(2.2,.12,1.5),C,b,bevel=.05); box((0,-.045,1.65),(1.86,.08,1.2),mat('#1c1418',.95),b,bevel=.02); box((0,-.25,.98),(2.3,.5,.1),W,b,bevel=.03)
    e=empty('guichetier',b,(0,-.12,1.5)); skull(e,bone(),(0,.0,.1),(0,0,0),1.1,10,glow=mat('#8fd8ff',emit=1.6)); lathe([(.3,0),(.3,.05),(.2,.07),(.19,.2),(.0005,.21)],mat('#3a4658',.95),e,loc=(0,0,.36),seg=16)
    [cyl((x,-.1,1.65),.02,.02,1.2,laiton(),b,seg=6) for x in(-.75,-.5,.5,.75)]
    for x in(-1.7,1.7): lanterne(b,(x,-.4,2.5),1.1,0)
    return r
def annonce():
    """Ce qui annonce la gare : une grande main de bois qui montre l'avant du train, sur deux poteaux très hauts, avec une petite locomotive dessous. Derrière la voie."""
    r=base('annonce'); b=r.body; q=random.Random(83); w=mat('#5f4433',.88,scale=3); C=mat('#e0d2ac',.8,scale=3); M_=mat('#c9986a',.85,scale=3)
    for x in(-1.6,1.6): tube([(x,.2,-.5),(x+q.uniform(-.06,.06),.2,8.3)],[.2,.15],w,b)
    for k in range(4): planche(b,(q.uniform(-.05,.05),0,5.55+k*.62),(4.6+q.uniform(-.2,.2),.14,.58),['#33505a','#3a565c','#2e4650','#33505a'][k],q)
    for z in(5.2,7.78): box((0,-.06,z),(4.8,.12,.12),C,b,bevel=.03)
    box((-1.1,-.16,6.75),(1.3,.16,.85),M_,b,bevel=.14,wob=.03); tube([(-.6,-.18,6.98),(.6,-.18,7.0),(1.75,-.18,6.98)],[.2,.19,.15],M_,b); [tube([(-.55,-.2,6.72-k*.2),(.05,-.24,6.72-k*.2),(-.3,-.26,6.68-k*.2)],[.13,.13,.1],M_,b) for k in range(2)]; box((-1.85,-.16,6.72),(.4,.2,1.),C,b,bevel=.06)
    box((.75,-.12,5.75),(1.2,.1,.36),C,b,bevel=.06); box((.35,-.12,6.05),(.4,.1,.36),C,b,bevel=.05); cyl((1.15,-.12,6.05),.1,.07,.3,C,b,seg=10); [torus((x,-.16,5.52),.12,.035,C,b,rot=(90,0,0)) for x in(.3,.75,1.2)]
    return r
# ---------------------------------------------------------------- LE LOINTAIN : le canyon qui longe la voie, et trois choses qu'on ne croise qu'une fois
def avant():
    """La terre devant, de 20 à 110 m : on ne la voit que de loin, au départ"""
    r=base('sol'); b=r.body; nx=14; Y=[-112,-95,-80,-67,-56,-47,-39,-32,-26,-22,-20,-19]; w=2*pi/28 # le dernier rang passe sous la dalle : pas de jour entre les deux
    v=[(-14+28*i/nx,y,_desert(-14+28*i/nx,y)-(.12 if y>-20 else .03)) for y in Y for i in range(nx+1)]; N=nx+1; F=[(j*N+i,j*N+i+1,j*N+N+i+1,j*N+N+i) for j in range(len(Y)-1) for i in range(nx)]
    o=link(mesh(v,F),mat('#8a4a32',.95,scale=1.2),b); at=o.data.attributes.new('peint','FLOAT_COLOR','POINT'); A,B_=[lin(c) for c in SABLE]
    bout=mesh([(-.02,41,-9),(.02,41,-9),(0,41.03,-9)],[(0,1,2)]); link(bout,mat('#8a4a32',.95,scale=1.2),b) # un grain enterré très loin : ses bornes couvrent toute la dalle. Sinon Unreal la croit hors de l'image dans les virages, et on voit le ciel à travers le sol
    for i,(x,y,_) in enumerate(v): s=.5+.5*sin(w*2*x+1.7*sin(y*.8)+y*.6); at.data[i].color=(*[A[k]*(1-s)+B_[k]*s for k in range(3)],0.)
    return r
def arche():
    """Une arche de roche haute de 17 m : on voit le ciel à travers"""
    r=base('arche'); b=r.body; q=random.Random(86); cs=['#a35a36','#8e4a30','#b86c40','#7a3d30']
    P=[(-10,0),(-9.6,4),(-8.6,8.5),(-5.6,12),(-1.,13.6),(3.6,13),(7.2,10.2),(8.8,5.6),(9.6,0)]; e=[3.6,3.,2.6,2.3,2.,2.2,2.5,3.1,4.]
    for i in range(len(P)-1):
        for t in(0,.5): x=P[i][0]*(1-t)+P[i+1][0]*t; z=P[i][1]*(1-t)+P[i+1][1]*t; s=e[i]*(1-t)+e[i+1]*t; sph((x,q.uniform(-.4,.4),z),(s,s*.95,s*.92),mat(cs[(i*2+int(t*2))%4],.95,scale=1.4,bump=.4),b,seg=16,wob=.22)
    for i in range(7): a=q.uniform(-13,13); s=q.uniform(.6,1.6); sph((a,q.uniform(-3,3),.2),(s*1.2,s,s*.8),mat(q.choice(cs),.95,scale=2),b,seg=10,wob=.12)
    return r
def eolienne():
    """Une éolienne de ranch : il lui manque deux pales, elle tourne quand même dans sa tête"""
    r=base('eolienne'); b=r.body; q=random.Random(87); w=mat('#5f4433',.88,scale=3); a_=acier(); H_=7.6
    for sx in(-1,1):
        for sy in(-1,1): tube([(sx*1.1,sy*1.1,-.3),(sx*.2,sy*.2,H_)],[.11,.08],w,b,res=1)
    for z in(1.6,3.4,5.2):
        k=1.1-.9*(z+.3)/(H_+.3)
        for s in(-1,1): box((0,s*k,z),(2*k+.1,.09,.12),w,b,bevel=.02); box((s*k,0,z),(.09,2*k+.1,.12),w,b,bevel=.02); tube([(-s*k,-k,z),(s*k*.8,-k*.8,z+1.7)],.035,w,b,res=1)
    e=empty('tete',b,(0,-.35,H_+.15),(0,0,14)); cyl((0,.2,0),.13,.13,.9,a_,e,rot=(90,0,0),seg=12); poly([(0,-.1),(1.5,-.45),(1.7,0),(1.5,.45),(0,.1)],.05,mat('#7a3a30',.8),e,loc=(0,.55,0),rot=(0,0,70),bevel=.01)
    for k in range(12):
        if k in(3,8): continue
        t=2*pi*k/12+.1; box((1.0*cos(t),-.26,1.0*sin(t)),(1.25,.05,.34),mat(q.choice(['#a89a80','#8f8570','#b8a888']),.7,scale=3),e,rot=(18,-math.degrees(t),0),bevel=.015)
    torus((0,-.26,0),1.15,.035,a_,e,rot=(90,0,0)); sph((0,-.32,0),(.17,.12,.17),laiton(),e,seg=12)
    lathe([(.0005,0),(1.1,0),(1.15,.9),(1.05,.9),(1.,.12),(.0005,.12)],mat('#6b5a48',.85,scale=2),b,loc=(2.6,-.4,-.05),seg=22,wob=.03); cyl((2.6,-.4,.6),1.02,1.02,.05,mat('#4f7480',.25),b,seg=22)
    return r
def carcasse():
    """La cage thoracique d'une bête bien trop grande. Un vautour y a fait son nid, il trouve cela spacieux."""
    r=base('carcasse'); b=r.body; q=random.Random(88); O=mat('#c8b48a',.75,scale=2,bump=.3)
    tube([(-6.5,1.6,.2),(-3.5,2.4,1.6),(0,2.6,2.2),(3.5,2.3,1.6),(6.4,1.4,.1)],[.3,.55,.62,.5,.2],O,b,wob=.06)
    for i in range(7):
        x=-4.5+i*1.5; h=[3.2,4.6,5.6,6.,5.5,4.4,2.6][i]
        if i==4: h=2.6 # celle-ci est cassée
        tube([(x,2.4,1.7),(x+.2,1.2,h*.95),(x+.3,-1.,h),(x+.2,-2.5,h*.62 if i!=4 else h),(x,-2.7,-.4 if i!=4 else h-.3)],[.3,.3,.27,.22,.13],O,b)
    e=empty('nid',b,(-.4,1.9,2.9)); [torus((0,0,k*.12),.5+.07*k,.09,mat('#7a5c3a',.95),e,rot=(q.uniform(-6,6),q.uniform(-6,6),0)) for k in range(3)]; [sph((x,0,.24),(.14,.14,.19),mat('#e0d2ac',.6),e,seg=10) for x in(-.2,.14)]
    return r

OBJETS={'train_locomotive':(locomotive,14500),'train_tender':(tender,5000),'train_wagon_plat':(wagon_plat,8000),'train_voiture':(voiture,13000),'train_echelle':(echelle,700),'train_coffre_fort':(coffre_fort,3000),'train_banquette':(banquette,1600),'train_dynamite':(dynamite,1800),'train_sacs_or':(sacs_or,2000),'train_voie':(voie,1600),
 'desert_cactus_1':(lambda:cactus(0),2600),'desert_cactus_2':(lambda:cactus(1),2200),'desert_cactus_3':(lambda:cactus(2),1800),'desert_butte_1':(lambda:butte(0),3500),'desert_butte_2':(lambda:butte(1),3500),'desert_butte_3':(lambda:butte(2),3500),'desert_rocher_1':(lambda:rocher(0),300),'desert_rocher_2':(lambda:rocher(1),700),'desert_rocher_3':(lambda:rocher(2),900),
 'desert_mesa_1':(lambda:butte(3),4200),'desert_mesa_2':(lambda:butte(4),4200),'desert_mesa_3':(lambda:butte(5),3800),'desert_colline_1':(lambda:colline(0),700),'desert_colline_2':(lambda:colline(1),700),'desert_colline_3':(lambda:colline(2),700),
 'train_panneau_1':(lambda:panneau(0),3200),'train_panneau_2':(lambda:panneau(1),2200),
 'train_voiture_fermee':(voiture_fermee,9500),'train_rampe':(rampe,5200),'train_passerelle':(passerelle,300),'train_pont':(pont,2600),'desert_canyon_1':(lambda:canyon(0),7600),'desert_canyon_2':(lambda:canyon(1),7600),'desert_canyon_3':(lambda:canyon(2),7600),'desert_canyon_4':(lambda:canyon(3),7600),'desert_canyon_5':(lambda:canyon(4),7600),'train_rampe_2':(lambda:rampe(290/130,215/130,False),1900),'train_rampe_3':(lambda:rampe(215/130,165/130,False),1500),'train_rampe_4':(lambda:rampe(180/130,1.,False),1500),'train_rampe_5':(lambda:rampe(2.5,250/130,False),1900),
 'train_citerne':(citerne,12500),'train_wagon_foin':(wagon_foin,8500),'train_wagon_prison':(wagon_prison,9500),
 'brique_1x1':(lambda:brique(1,1,'#8f4a35'),500),'brique_2x2':(lambda:brique(2,2,'#9c7240'),900),'brique_4x4':(lambda:brique(4,4,'#5d5a63'),1900),'brique_4x8':(lambda:brique(4,8,'#8c4632'),3400),
 'desert_sol':(desert_sol,7200),'desert_ciel':(ciel,3200),'train_levier':(levier,2600),
 'train_galerie_1':(lambda:galerie(1),12500),'train_galerie_2':(lambda:galerie(2),12500),'train_wagon_betail':(wagon_betail,10500),'train_rampe_6':(lambda:rampe(120/130,85/130,False),1500),
 'gare_quai':(quai,9000),'gare_tapis':(tapis,5000),'gare_maison':(gare,9000),'gare_annonce':(annonce,2600),
 'desert_avant':(avant,400),'desert_arche':(arche,4200),'desert_eolienne':(eolienne,2600),'desert_carcasse':(carcasse,2600),
 # vus de loin (ArcTrain::Near) : la même silhouette, bien moins de triangles
 'desert_sol_loin':(lambda:desert_sol(loin=True),7200),'train_voie_loin':(voie_loin,400),'train_pont_loin':(pont,520),'desert_poteau_loin':(poteau,130),
 'desert_cactus_1_loin':(lambda:cactus(0),900),'desert_cactus_2_loin':(lambda:cactus(1),800),'desert_cactus_3_loin':(lambda:cactus(2),600),'desert_rocher_2_loin':(lambda:rocher(1),160),'desert_rocher_3_loin':(lambda:rocher(2),200),
 'desert_butte_1_loin':(lambda:butte(0),1500),'desert_butte_2_loin':(lambda:butte(1),1500),'desert_butte_3_loin':(lambda:butte(2),1400),'desert_mesa_1_loin':(lambda:butte(3),2600),'desert_mesa_2_loin':(lambda:butte(4),2600),'desert_mesa_3_loin':(lambda:butte(5),2600),
 'desert_arche_loin':(arche,2800),'desert_eolienne_loin':(eolienne,700),'desert_carcasse_loin':(carcasse,600),
 'desert_virevoltant':(virevoltant,1500),'desert_poteau':(poteau,900),'desert_vautour':(vautour,1800),'faune_vautour':(vautour_vol,2600),'faune_scarabee':(scarabee,700),'faune_lezard':(lezard,700),'desert_crane_vache':(crane_vache,900),'train_volute':(volute,900)}
def tourne(f):
    """le nez passe de +X à -Y, comme les autres modèles ; le miroir annule celui de l'export, pour que le côté ouvert reste à droite du sens de marche"""
    def g(): r=f(); r.root.rotation_euler[2]=-pi/2; r.root.scale=(1,-1,1); return r
    return g
if __name__=='__main__':
    import sys,json,export_ue as X,tenues
    fondre=X.gather
    for n,(f,bud) in OBJETS.items():
        if len(sys.argv)>1 and n not in sys.argv[1].split(','): continue
        FINI.clear() # les noms d'objets resservent d'un modèle à l'autre
        X.gather=(lambda o,dg,p,sc: (tenues.assemble(X,o,dg,p,sc),[])) if n.startswith(('desert_sol','desert_colline','desert_can','desert_cor','desert_avant','desert_ciel')) else fondre; X.MARBRURE=.12 if n.startswith(('desert_sol','desert_colline','desert_can','desert_cor','desert_avant','desert_ciel')) else 1.; X.TACHE=1.2 if 'butte' in n or n.startswith(('desert_sol','desert_colline','desert_can','desert_cor','desert_avant','desert_ciel')) else 3.
        e=X.export(n,tourne(f) if n.startswith(('train_rampe','train_galerie','train_wagon','gare_','desert_canyon','desert_corniche','desert_avant','train_pont')) or n in('train_citerne','train_wagon_foin','train_wagon_prison','train_locomotive','train_tender','train_wagon_plat','train_voiture','train_voie','train_voie_loin','train_panneau_1','train_panneau_2','train_rampe','train_passerelle','desert_sol','desert_sol_loin','train_voiture_fermee') else f,None,bud,'decor'); json.dump(e,open(f'/home/user/art/man_z_{n}.json','w')); print('OK',n,e['triangles_affiches'],e['hauteur_totale_m'],len(e['objets']),flush=True)
