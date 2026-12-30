"""Ce qui manque à la ville de la grande carte : le puits, l'herbe sèche, le linge, les potagers, les tentes, la porte barrée.
Mètres, comme village.py : l'avant vers -Y. Style « BD avec empreintes » : une couleur unie par morceau, formes rondes, pas de grain.
Export : python3 ville.py [nom1,nom2], puis python3 styliser.py avec les noms écrits dans Art/decor."""
from village import *
q=random.Random(4)
PIERRE=['#7d7068','#8a7b70','#70655f']
def puits():
    r=base('puits'); b=r.body
    # la margelle : trois rangs de grosses pierres rondes, puis un bord épais
    for k in range(3):
        n=11
        for i in range(n):
            a=2*pi*(i+.5*(k%2))/n; sph((1.02*cos(a),1.02*sin(a),.17+.27*k),(.33,.33,.2),mat(PIERRE[(i+k)%3],.9),b,seg=12)
    torus((0,0,.92),1.04,.14,mat('#9a8a7c',.9),b); cyl((0,0,.62),.92,.92,.06,mat('#1f3a4a',.4),b,seg=22)
    for s in(-1,1): pl(b,(s*1.12,0,1.55),(.17,.17,2.3),PLANCHES[1],n=3); tube([(s*1.12,0,1.9),(s*.7,0,2.55)],.06,mat(PLANCHES[2],.88),b,res=1)
    # le treuil, sa corde, le seau
    cyl((0,0,2.05),.13,.13,2.5,mat('#6b4a35',.88),b,rot=(0,90,0),seg=14); torus((0,0,2.05),.15,.05,mat(PAILLE,.95),b,rot=(0,90,0)); torus((.12,0,2.05),.15,.05,mat(PAILLE,.95),b,rot=(0,90,0))
    tube([(1.25,0,2.05),(1.42,0,2.05),(1.42,-.02,1.72),(1.6,-.02,1.72)],.045,fonte(),b,res=1); tube([(.05,-.14,2.05),(.05,-.16,1.42)],.03,mat(PAILLE,.95),b,res=1)
    lathe([(.0005,0),(.18,0),(.24,.34),(.2,.34),(.16,.05),(.0005,.05)],mat('#8a5f3f',.85),b,loc=(.05,-.16,1.02),seg=16); torus((.05,-.16,1.24),.225,.022,fonte(),b)
    # un petit toit de travers
    e=empty('toit',b,(0,0,2.72),(0,4,0))
    for s in(-1,1):
        for i in range(7): pl(e,(-1.45+.483*i,s*.52,.27),(.46,1.35,.07),['#7a3d34','#6b352d'][i%2],n=2,rot=(s*-31,0,0),wob=.02)
    pl(e,(0,0,.62),(3.5,.2,.14),'#54301f'); return r
def herbe():
    r=base('herbe'); b=r.body
    for i in range(9):
        a=2*pi*i/9+q.uniform(-.3,.3); d=q.uniform(.02,.12); h=q.uniform(.28,.52); o=q.uniform(.14,.3)
        tube([(d*cos(a),d*sin(a),-.05),((d+o*.4)*cos(a),(d+o*.4)*sin(a),h*.7),((d+o)*cos(a),(d+o)*sin(a),h)],[.035,.028,.006],mat(['#b59a4e','#9c8a45','#c4aa60'][i%3],.9),b,res=2)
    return r
def linge():
    r=base('linge'); b=r.body
    for s in(-1,1): pl(b,(s*1.4,0,1.),(.12,.12,2.05),GRIS[1],n=2); pl(b,(s*1.4,0,1.95),(.1,.7,.1),GRIS[0],n=1)
    tube([(-1.4,0,1.95),(0,0,1.8),(1.4,0,1.95)],.018,mat(PAILLE,.95),b,res=3)
    for x,w,h,c in((-.95,.6,.85,'#c9bda2'),(-.2,.55,.6,'#7a3d34'),(.42,.42,.95,'#6f8290'),(1.,.5,.7,'#d3c7ab')):
        z=1.84+.05*abs(x); poly([(x-w/2,z),(x+w/2,z),(x+w/2+.03,z-h),(x,z-h*.94),(x-w/2-.02,z-h*1.03)],.05,mat(c,.95),b,bevel=.015)
    return r
def potager():
    r=base('potager'); b=r.body
    for i in range(4): sph((-1.35+.9*i,0,-.03),(.36,1.9,.2),mat('#5b3c2a',.95),b,seg=16)
    for i in range(4):
        for j in range(5):
            x,y=-1.35+.9*i,-1.45+.72*j
            if (i*5+j)%7==3: continue
            if i%2: sph((x,y,.3),(.2,.2,.19),mat('#b5622f',.7),b,seg=12); tube([(x,y,.44),(x+.03,y,.56)],.03,mat('#5a664a',.9),b,res=1)
            else: sph((x,y,.27),(.24,.24,.16),mat('#6f7f4b',.9),b,seg=12); sph((x,y,.36),(.14,.14,.12),mat('#8c9a5c',.9),b,seg=10)
    return r
def tente():
    r=base('tente'); b=r.body; L=1.7
    for s,c in((-1,'#b3a27e'),(1,'#a39270')): o=mesh([(s*1.55,-L,0),(s*1.55,L,0),(0,L,2.15),(0,-L,2.15),(s*1.45,-L,0),(s*1.45,L,0),(0,L,2.05),(0,-L,2.05)],[(0,1,2,3),(7,6,5,4),(0,3,7,4),(1,5,6,2),(0,4,5,1),(2,6,7,3)]); link(o,mat(c,.95),b)
    poly([(-1.45,0),(1.45,0),(0,2.05)],.04,mat('#93835f',.95),b,loc=(0,L-.05,0),bevel=0); poly([(-1.45,0),(-.45,0),(0,2.05)],.04,mat('#8a7a58',.95),b,loc=(0,-L+.05,0),bevel=0)
    for y in(-L,L): pl(b,(0,y,1.12),(.1,.1,2.35),PLANCHES[1],n=1)
    for s in(-1,1):
        for y in(-1.2,1.2): tube([(s*1.0,y,.85),(s*2.1,y,.02)],.02,mat(PAILLE,.95),b,res=1); cyl((s*2.1,y,.1),.05,.03,.3,wood(),b,seg=8)
    sph((.35,-1.,.12),(.45,.75,.14),mat('#6d4a48',.95),b,seg=14); return r
def panneau():
    r=base('panneau'); b=r.body; pl(b,(0,0,1.),(.15,.15,2.1),PLANCHES[1],n=2)
    for z,s,c in((1.8,1,'#a3906c'),(1.4,-1,'#8f7a57')): poly([(-.62*s,-.15),(.5*s,-.15),(.8*s,0),(.5*s,.15),(-.62*s,.15)],.07,mat(c,.88),b,loc=(0,-.1,z),bevel=.02)
    return r
def arbre_mort():
    r=base('arbre_mort'); b=r.body; m=mat('#6a5346',.9); n=mat('#5b463b',.9)
    tube([(0,0,-.2),(.08,.03,.9),(-.1,0,1.8),(.12,.02,2.7)],[.34,.24,.19,.12],m,b,res=4); [tube([(0,0,.15),(.42*cos(a),.42*sin(a),-.08)],[.16,.06],m,b,res=2) for a in(.4,2.1,3.7,5.3)]
    for p in([(.02,0,1.4),(.7,-.05,2.),(1.,0,2.8)],[(-.08,0,1.8),(-.75,.1,2.3),(-1.05,.05,3.1)],[(.1,0,2.6),(-.12,.1,3.3),(.1,.1,3.9)],[(.1,0,2.6),(.55,.1,3.1),(.62,.1,3.6)],[(.7,-.05,2.),(1.25,-.1,2.2)]): tube(p,[.12,.075,.02][:len(p)],n,b,res=3)
    return r
def porte_barree():
    """2,60 m de large : le trou d'une porte de la grande carte ; la face est à y=0"""
    r=base('porte_barree'); b=r.body
    for s in(-1,1): pl(b,(s*.62,.0,1.14),(1.2,.09,2.28),['#6a4a34','#5e412e'][(s+1)//2],n=2); pl(b,(s*1.27,0,1.2),(.16,.2,2.4),CREME,n=2)
    pl(b,(0,0,2.42),(2.75,.22,.18),CREME,n=1)
    for z,a in((.62,9),(1.22,-7),(1.78,5)):
        pl(b,(0,-.12,z),(2.45,.09,.27),'#b08a55',n=2,rot=(0,a,0)); [sph((x,-.18,z-x*math.tan(math.radians(a))),(.05,.05,.03),acier(),b,seg=8) for x in(-1.05,1.05)]
    # un cadenas bien trop gros
    box((0,-.24,1.02),(.36,.16,.32),laiton(),b,bevel=.05); torus((0,-.24,1.22),.13,.04,acier(),b,rot=(90,0,0)); return r
VILLE={'western_puits':(puits,3800),'western_herbe':(herbe,260),'western_linge':(linge,700),'western_potager':(potager,1500),'western_tente':(tente,900),'western_panneau':(panneau,300),'arbre_mort':(arbre_mort,900),'western_porte_barree':(porte_barree,900)}
if __name__=='__main__':
    import sys,export_ue as X
    X.TACHE=3.; choix=sys.argv[1].split(',') if len(sys.argv)>1 else list(VILLE)
    for n in choix:
        f,bud=VILLE[n]; q.seed(sum(map(ord,n))); X.MARBRURE=0.
        e=X.export(n,droit(f),None,bud,'decor'); print('OK',n,e['triangles_affiches'],e['hauteur_totale_m'],flush=True)
