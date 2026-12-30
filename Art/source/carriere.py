"""La carrière et sa grotte (entrée, murs, sol, parois, blocs, éboulis, filon d'or), et trois façades de plus pour la ville.
Mètres, comme village.py : une façade regarde vers -Y, sa face est à y=0 ; un mur a son dos à y=0. Une pièce de mur fait 3 m, une paroi 4,8 m.
Export : python3 carriere.py [nom1,nom2]"""
from village import *
import village as V
ROCHE=['#9a5a3c','#86492f','#ab6a45','#74412f','#b5764f']; OR='#ffc23a'; TOURBE='#5b4a3a'
def strate(p,x0,x1,z0,z1,y,prof,graine,cs=ROCHE,n=14,h=.62,creux=.28):
    """une paroi de roche en couches de pâte empilées : sa face, tournée vers -Y, avance et recule ; le dos est droit, à y+prof"""
    r=random.Random(graine); z=z0; k=0
    while z<z1-.05:
        dz=min(z1-z,h*r.uniform(.65,1.45)); av=r.uniform(-creux,creux*.6); vs=[]; fs=[]
        for t,s in((0,.09),(.15,.01),(.5,-.03),(.85,.01),(1,.1)):
            for i in range(n+1):
                x=x0+(x1-x0)*i/n; b=bruit((x*.55+graine*3.1,z*.4,graine)); c=bruit((x*1.7,z*1.1+t*.3,graine+5.),2)
                vs.append((x,y+av+s+.34*b*(creux/.28)+.09*c,z+dz*t))
        m=n+1
        for j in range(4):
            for i in range(n): a=j*m+i; fs.append((a,a+1,a+1+m,a+m))
        o=len(vs); vs+=[(x0,y+prof,z),(x1,y+prof,z),(x0,y+prof,z+dz),(x1,y+prof,z+dz)]
        fs+=[tuple([4*m+i for i in range(m)]+[o+3,o+2]),tuple([i for i in reversed(range(m))]+[o,o+1]),tuple([j*m for j in range(5)]+[o+2,o]),tuple([j*m+n for j in reversed(range(5))]+[o+1,o+3])]
        link(mesh(vs,fs),mat(cs[(k+graine)%len(cs)],.95,scale=.8,bump=.5),p); z+=dz; k+=1
def caillou(p,loc,s,r,c=None): return box(loc,(s*1.6,s*1.35,s*1.2),mat(c or r.choice(ROCHE),.95,scale=1.5,bump=.4),p,rot=(r.uniform(-18,18),r.uniform(-18,18),r.uniform(0,90)),bevel=s*.24,wob=s*.09,taper=r.uniform(.66,.9),smooth=True)
def pepite(p,loc,s,r): return box(loc,(s*1.3,s,s),mat(OR,.35,.5,emit=.35),p,rot=(r.uniform(0,90),r.uniform(0,90),r.uniform(0,90)),bevel=s*.25,wob=s*.1,smooth=True)
def entree():
    r=base('entree'); b=r.body; g=random.Random(5)
    # la colline : des couches qui rentrent en montant, percées d'une porte étayée
    for x0,x1,z0,z1,y,n in((-4.7,-1.45,-.3,1.5,-.1,1),(-4.5,-1.45,1.5,2.9,.0,7),(1.45,4.7,-.3,1.5,-.1,2),(1.45,4.4,1.5,2.9,.05,8)): strate(b,x0,x1,z0,z1,y,5.4-y,n)
    z=2.9; i=0
    while z<6.2: # la colline s'arrondit
        w=4.35*math.sqrt(max(.05,1-((z-2.2)/4.3)**2)); d=g.uniform(-.25,.25); strate(b,d-w,d+w,z,z+.55,.1+(z-2.9)**2*.16,4.9-(z-2.9)*.7-(z-2.9)**2*.16,20+i,n=12); [caillou(b,(d+s*(w+.05),.5+(z-2.9)*.6+g.uniform(0,1.5),z+.1),g.uniform(.3,.5),g) for s in(-1,1)]; z+=.5; i+=1
    box((0,1.2,1.4),(2.95,.1,2.95),mat('#140f12',.95),b,bevel=0)
    for s in(-1,1): tube([(s*1.42,-.32,-.1),(s*1.36,-.34,2.75)],.17,wood(),b,res=2); caillou(b,(s*2.1,-.55,.18),.5,g); caillou(b,(s*3.3,-.6,.22),.62,g); caillou(b,(s*4.5,-.1,.3),.8,g)
    tube([(-1.95,-.36,2.8),(1.95,-.34,2.9)],.2,wood(),b,res=2); [tube([(s*1.36,-.36,2.1),(s*.8,-.36,2.75)],.1,wood(),b,res=2) for s in(-1,1)]
    e=empty('p',b,(0,-.56,3.2),(0,2.5,0)); pl(e,(0,0,0),(2.3,.09,.6),PLANCHES[2],n=2); texte(e,'MINE',(0,-.07,0),.36,'#f0dcae',1.5); lanterne(b,(1.75,-.6,2.35),1.2,0)
    # deux rails sortent, une pépite oubliée sur le linteau
    for s in(-1,1): tube([(s*.42,1.,.08),(s*.42,-1.5,.06)],.045,acier(),b,res=1)
    [pl(b,(0,.6-.55*i,.03),(1.3,.18,.07),PLANCHES[i%5],n=1) for i in range(4)]; pepite(b,(-.9,-.4,3.08),.16,g); return r
def mur(g=11,filon=False):
    r=base('mur'); b=r.body; k=random.Random(g); strate(b,-1.52,1.52,0,3.3,-.06,.2,g,cs=[teinte(c,.82) for c in ROCHE],n=8,h=.75,creux=.12)
    if filon:
        P=[(-1.1,2.5),(-.6,2.05),(-.2,1.9),(.3,1.35),(.75,1.2),(1.15,.7)]
        for (x,z) in P: [pepite(b,(x+k.uniform(-.16,.16),-.22,z+k.uniform(-.12,.12)),k.uniform(.1,.2),k) for _ in range(2)]
    return r
def sol():
    r=base('sol'); b=r.body; k=random.Random(3); n=8; vs=[];fs=[]
    for i in range(n+1):
        for j in range(n+1): x=-1.99+3.98*i/n; y=-1.9+3.8*j/n; vs.append((x,y,.05+(.02*bruit((x*1.3,y*1.3,2)) if 0<i<n and 0<j<n else 0)))
    for i in range(n):
        for j in range(n): a=i*(n+1)+j; fs.append((a,a+n+1,a+n+2,a+1))
    link(mesh(vs,fs),mat('#7c5140',.95,scale=1.,bump=.5),b)
    [caillou(b,(k.uniform(-1.8,1.8),k.uniform(-1.7,1.7),.05),k.uniform(.05,.1),k) for _ in range(7)]; return r
def paroi():
    r=base('paroi'); b=r.body; g=random.Random(8); strate(b,-2.42,2.42,-.4,3.9,0.,1.5,9,n=16,h=.72); [caillou(b,(g.uniform(-2.2,2.2),-.35,.1),g.uniform(.2,.42),g) for _ in range(4)]
    for x,z in((-1.2,2.3),(.9,1.2)): tube([(x,-.5,z),(x+.5,-.5,z+.12)],.03,fonte(),b,res=1)
    return r
def bloc():
    r=base('bloc'); b=r.body; g=random.Random(4); m=lambda i:mat(teinte(ROCHE[i],1.08),.92,scale=1.2,bump=.4)
    for i,(x,y,z,s,a) in enumerate(((-.5,.05,.4,(1.15,1.2,.8),4),(.62,-.08,.36,(.95,1.1,.72),-7),(-.12,.05,1.02,(1.1,.95,.5),12))): box((x,y,z),s,m(i),b,rot=(0,0,a),bevel=.07,wob=.03,smooth=True)
    [caillou(b,(g.uniform(-1.1,1.1),g.choice((-.75,.75)),.08),g.uniform(.1,.2),g) for _ in range(5)]; return r
def eboulis():
    r=base('eboulis'); b=r.body; g=random.Random(12)
    for i in range(22): u=g.uniform(-1,1); h=g.uniform(0,1.25*(1-.35*abs(u))); caillou(b,(u*1.2,g.uniform(-.34,.34)*(1-h*.4),h+.12),g.uniform(.24,.42)*(1.1-h*.25),g)
    for a,x in((24,-.5),(-31,.55)): pl(b,(x,-.42,.75),(1.9,.1,.2),PLANCHES[1],n=2,rot=(0,a,0))
    [pepite(b,(x,-.5,z),s,g) for x,z,s in((-.12,1.05,.15),(.3,.62,.11),(-.75,.5,.1))]; return r
def filon():
    r=base('filon'); b=r.body; g=random.Random(17); caillou(b,(0,.02,.42),.72,g,ROCHE[1]); caillou(b,(-.14,.06,.86),.44,g,ROCHE[3])
    for i in range(15): a=-pi/2+g.uniform(-1.5,1.5); z=g.uniform(.2,1.05); d=.56-.2*z; pepite(b,(d*cos(a),d*sin(a),z),g.uniform(.1,.19),g)
    return r
# ----- Trois façades : à l'encombrement et à la porte de celles qu'elles remplacent (maison : 6,8 x 5 m, porte à x=0,8 ; magasin : 8,8 x 4,8 m) -----
def maison_terre():
    """adobe : des murs ronds couleur de sable, des poutres qui dépassent, une échelle vers le toit plat"""
    r=base('maison'); b=r.body; m=mat('#c08a5c',.95,scale=1.1,bump=.5); m2=mat('#ad7448',.95,scale=1.1,bump=.5)
    box((0,2.5,1.7),(6.8,5.,3.5),m,b,bevel=.34,wob=.05,taper=.97,smooth=True); box((-1.25,2.9,4.25),(3.9,3.7,2.),m2,b,bevel=.3,wob=.05,taper=.96,smooth=True)
    for x0,x1,y,z in((-3.3,3.3,-.05,3.42),(-3.1,.6,1.,5.2)): tube([(x0,y+.12,z),((x0+x1)/2,y+.08,z+.05),(x1,y+.12,z-.02)],.17,m2,b,res=3)
    [cyl((-2.7+.9*i,.35,2.95),.11,.1,.8,wood(),b,rot=(90,0,0),seg=10) for i in range(7)]; [cyl((-2.6+.9*i,1.35,4.85),.1,.09,.6,wood(),b,rot=(90,0,0),seg=10) for i in range(4)]
    porte(b,x=.8,c='#3f6a68',cadre='#7a4e34',vitre=False,h=2.15); fenetre(b,-1.6,1.55,1.,1.,cadre='#7a4e34'); fenetre(b,-1.2,4.25,.8,.8,y=1.02,cadre='#7a4e34')
    for s in(0,.55): tube([(2.25+s,-.75,0),(2.25+s,.1,4.1)],.055,wood(),b,res=1)
    [tube([(2.2,-.69+.17*i,.35+.8*i),(2.85,-.69+.17*i,.36+.8*i)],.045,wood(),b,res=1) for i in range(5)]
    # des piments à sécher, et un chapeau de paille oublié sur le toit
    for x in(-.35,2.0): [sph((x+.05*(i%2),-.17,2.5-.12*i),(.06,.06,.11),mat('#9c3a28',.6),b,seg=8) for i in range(6)]
    lathe([(.0005,.24),(.16,.22),(.2,.02),(.44,0),(.42,-.04),(.0005,-.02)],mat(V.PAILLE if hasattr(V,'PAILLE') else '#c9a35a',.95),b,loc=(2.3,1.2,3.5),rot=(0,8,0),seg=20); return r
def maison_rondins():
    """rondins : des troncs couchés, une cheminée de pierre, un toit bas de bardeaux dépareillés où pousse une fleur.
    Il est bas exprès (faîte à 4,1 m) : derrière lui, la caméra solo passe au-dessus. Voir Outils/ApercuOuest/toits.py."""
    r=base('maison'); b=r.body; W=6.8; g=random.Random(2); cs=['#7c5a40','#6d4d37','#8a6648']; A=15.; ta=math.tan(rad(A)); F=4.02
    for i in range(8):
        z=.18+.36*i; xs=[(-W/2-.25,.05),(1.55,W/2+.25)] if i<6 else [(-W/2-.25,W/2+.25)]
        for u,w in xs: cyl(((u+w)/2-(w-u)/2,.05,z),.2,.19,w-u,mat(g.choice(cs),.9,scale=2.5),b,rot=(0,90,0),seg=10)
        [cyl((s*W/2,5.1,z+.02),.2,.19,5.4,mat(g.choice(cs),.9,scale=2.5),b,rot=(90,0,0),seg=10) for s in(-1,1)]
    box((0,2.7,1.45),(W-.2,4.6,2.9),mat('#4a382c',.95),b,bevel=0); porte(b,x=.8,c='#6b4a30',cadre='#a07a52',vitre=False); fenetre(b,-1.75,1.6,1.1,1.,y=-.12,cadre='#a07a52',volet='#4f6a5a')
    poly([(-W/2-.1,2.95),(W/2+.1,2.95),(0,F-.12)],.16,mat('#6d4d37',.9,scale=2),b,bevel=.02)
    # les bardeaux : quatre rangs par pente, chacun par-dessus celui d'en dessous, jamais deux voisins de la même teinte
    T=['#8a5f3f','#6b4a36','#9c7350','#7a5844','#5d463c','#a98258']; der=None
    for s in(-1,1):
        box((s*1.95,2.35,F-.16-1.95*ta),(4.06,6.2,.12),mat('#4a382c',.95),b,rot=(0,s*A,0),bevel=0)
        for k in range(4):
            y=-.78; 
            while y<5.4:
                l=min(g.uniform(.75,1.35),5.48-y); l=l if 5.48-y-l>.4 else 5.48-y; c=g.choice([t for t in T if t!=der]); der=c; x=.5+k*1.
                box((s*x,y+l/2,F-.02-x*ta+g.uniform(0,.03)),(1.14,l-.05,.09),mat(c,.93,scale=2.2,bump=.4),b,rot=(g.uniform(-1.5,1.5),s*(A-3.),g.uniform(-2,2)),bevel=.02,wob=.015); y+=l
        tube([(s*3.95,-.82,F-.02-3.95*ta),(s*.05,-.84,F+.06)],.09,wood(),b,res=1)
    tube([(0,-.85,F+.06),(.03,2.3,F+.09),(0,5.45,F+.05)],.12,wood(),b,res=2)
    # une pièce de tôle clouée, de la mousse par plaques, une roue oubliée
    box((-2.2,1.5,F+.09-2.2*ta),(1.25,1.0,.05),mat('#6f8a88',.6,.3),b,rot=(0,-A+3,9),bevel=.02,wob=.02)
    for x,y,k in((-.8,4.1,.62),(-1.5,4.6,.42),(1.2,.3,.5),(1.75,.8,.34),(-3.1,.1,.4)): sph((x,y,F+.05-abs(x)*ta),(k,k*.8,.1),mat(g.choice(['#7d7f45','#8f8a4a','#6a7440']),.98,scale=1.2,bump=.6),b,seg=10); [cone_herbe(b,(x+g.uniform(-.25,.25),y+g.uniform(-.25,.25)),g,F+.08-abs(x)*ta) for _ in range(3)]
    torus((1.9,4.,F+.14-1.9*ta),.5,.07,wood(),b,rot=(0,A,0)); [tube([(1.9-.48*cos(a),4.-.48*sin(a),F+.14-(1.9-.48*cos(a))*ta),(1.9+.48*cos(a),4.+.48*sin(a),F+.14-(1.9+.48*cos(a))*ta)],.035,wood(),b,res=1) for a in(0,1.05,2.1)]
    tube([(2.75,2.5,2.9),(2.75,2.5,4.75)],[.46,.4],mat('#857d75',.95,scale=1.,bump=.6),b,res=3); torus((2.75,2.5,4.75),.4,.12,mat('#6d665f',.95),b)
    [caillou(b,(2.75+.42*cos(a),2.5+.42*sin(a),z),.13,g,g.choice(['#8d857c','#79726b','#9b9287'])) for z in(3.7,4.25) for a in(0.4,1.9,3.5,5.1)]
    f=(-1.3,-.6,F-.3); tube([f,(f[0],f[1]-.02,f[2]+.42)],.02,mat('#5d7a40',.9),b,res=1); [sph((f[0]+.09*cos(k*1.257),f[1]-.05,f[2]+.44+.09*sin(k*1.257)),(.06,.03,.06),mat('#d9a0a8',.8),b,seg=8) for k in range(5)]; sph((f[0],f[1]-.08,f[2]+.44),(.045,.03,.045),mat('#e2b84a',.8),b,seg=8); return r
def cone_herbe(b,at,g,z):
    x,y=at; tube([(x,y,z),(x+g.uniform(-.08,.08),y,z+g.uniform(.14,.28))],[.05,.01],mat(g.choice(['#8f8a4a','#6f7a3e','#a3954f']),.95),b,res=1)
def magasin_tour():
    """une échoppe à tourelle ronde, au coin, avec son store rayé : elle se croit en ville"""
    r=base('magasin'); b=r.body; W=8.8; c='#5f6f62'
    bardage(b,-W/2,W/2-1.6,0,4.1,0,c,h=.36); corps(b,W-1.6,4.1,4.8,c,haut=.3); [setattr(o,'location',(o.location.x-.8,o.location.y,o.location.z)) for o in b.children if o.type=='MESH' and o.location.y>.9]
    corniche(b,W-.2,4.25,CREME); porte(b,c='#7a3f34',w=1.5); fenetre(b,-2.6,1.65,2.1,1.6); fenetre(b,-2.6,3.35,1.2,.7,lum=False); fenetre(b,0,3.35,1.,.7,lum=False)
    t=empty('t',b,(3.1,1.05,0)); lathe([(1.42,0),(1.42,5.5)],mat(teinte(c,1.12),.88,scale=2),t,seg=20); lathe([(1.5,2.6),(1.56,2.7),(1.56,2.85),(1.5,2.95)],mat(CREME,.85),t,seg=20); lathe([(1.5,5.3),(1.7,5.45),(1.7,5.6),(1.45,5.7)],mat(CREME,.85),t,seg=20)
    lathe([(1.72,5.6),(1.2,6.05),(.55,7.),(.12,7.9),(.0005,8.2)],mat('#5c3f46',.88,scale=2),t,seg=20); sph((0,0,8.3),(.15,.15,.15),laiton(),t,seg=12)
    for z,h in((1.55,1.3),(4.15,1.2)):
        for a in(-35,0,35): e=empty('f',t,(1.42*sin(rad(a)),-1.42*cos(rad(a)),z),(0,0,a)); fenetre(e,0,0,.5,h)
    for i in range(12): x=-3.95+.47*i; pl(b,(x,-.62,2.72),(.45,1.3,.06),['#a34f3e','#d8c79c'][i%2],n=1,rot=(20,0,0)) if not -1.<x<1. else None
    panneau_nom(b,'BAZAR',3.2,4.75,.8,'#4a3038','#e6d3a0',y=-.2); tube([(-3.9,-.2,.6),(-3.3,-.3,.62)],.12,mat('#8a4a34',.9),b,res=2); return r
OBJ={'mine_entree':(entree,6500),'mine_mur':(mur,420),'mine_mur_or':(lambda:mur(14,True),700),'mine_sol':(sol,420),'mine_paroi':(paroi,1100),'mine_bloc':(bloc,700),'mine_eboulis':(eboulis,1500),'mine_filon':(filon,1000),
 'western_maison_terre':(maison_terre,6000),'western_maison_rondins':(maison_rondins,6500),'western_magasin_tour':(magasin_tour,7500)}
if __name__=='__main__':
    import sys,json,export_ue as X
    X.TACHE=3.; choix=sys.argv[1].split(',') if len(sys.argv)>1 else list(OBJ)
    for n in choix:
        f,bud=OBJ[n]; q.seed(sum(map(ord,n))*7); X.MARBRURE=1.
        e=X.export(n,droit(f),None,bud,'decor'); json.dump(e,open(f'/home/user/art/man_z_{n}.json','w')); print('OK',n,e['triangles_affiches'],e['hauteur_totale_m'],len(e['objets']),flush=True)
