"""Le pistolero : héros à deux armes, revolver en main et tromblon dans le dos. Manteau jaune moutarde, visage dans l'ombre d'un chapeau trop grand.
Son détail ridicule : l'étui gauche est vide, alors il y range une banane (l'amélioration Akimbo la remplace par un second revolver).
Morceaux que le jeu montre ou cache (ArcPistolero.cpp) :
  arme          le revolver, main droite            revolver_g     le second revolver, main gauche (Akimbo)
  tromblon_main le tromblon, main droite            tromblon_dos   le tromblon rangé dans le dos
  revolver_etui le revolver rangé à droite          banane         l'étui de gauche
« bouclier » = le chapeau, comme pour le musicien. Mêmes règles que chars.py et ouest.py."""
import bandits as W
from bandits import *
from ouest import palette,uni,collet,foulard_cou,poser,tronc
JAUNE='#ea9417'; PRUNE='#3d2b45'; CREME='#f3e6c4'; ROUGE='#c8402f'
PAL=dict(manteau=JAUNE,ombre='#5a4a6b',chapeau=PRUNE,clair=CREME,chemise=CREME,cuir='#6b3f2c',boucle='#f7d56a',acier='#8fa0b8',crosse='#8a4a2c')
def banane(p):
    m=uni('#fff04a',.6); tube([(0,.02,-.12),(0,-.01,.0),(0,.0,.12),(0,.06,.21)],[.034,.05,.046,.02],m,p); tube([(0,.055,.20),(0,.09,.25)],[.018,.016],uni('#6b4a24'),p)
def etui(p,m):
    lathe([(.0005,-.17),(.045,-.165),(.062,-.10),(.075,.03),(.08,.06),(.0005,.055)],m,p,scale=(.85,1.15,1)); torus((0,0,.045),.072,.016,uni(PAL['boucle'],.4),p,scale=(.85,1.15,1))
def pistolero(**k):
    r=rig('pistolero',(0,0,0),0,1.); b=r.body
    with palette(**PAL):
        # bottes à éperons et pantalon
        for s,n in((-1,'footL'),(1,'footR')): e=empty(n,r.root,(s*.155,0,0),(0,0,s*14)); r[n]=e; botte(e)
        for s in(-1,1): tube([(s*.1,0,.36),(s*.14,0,.27),(s*.155,.02,.2)],[.12,.11,.092],uni(PRUNE),b)
        t=empty('tronc',b); lathe([(.0005,.2),(.19,.2),(.225,.3),(.235,.42),(.2,.55),(.12,.65),(.0005,.67)],uni(CREME),t,wob=.008)
        # manteau long, ouvert devant, bas évasé et bien rond
        def pan(u,v):
            a=math.radians(-90+36+288*u); q=.165+.27*(1-v)**.85; return (q*math.cos(a),q*.95*math.sin(a)+.05*(1-v)**2*max(0,math.sin(a)),.645-.50*(1-v)-.025*math.cos(u*math.pi*8)*(v==0))
        surface(pan,44,9,uni(JAUNE),t,th=.04,ferme=False,wob=.012)
        collet(t,uni('#b5690f'),z1=.43,R0=.165,R1=.345,ouv=44); foulard_cou(t,uni(ROUGE),z=.645)
        # ceinturon à grosse boucle, deux étuis
        torus((0,0,.315),.262,.036,cuir(),t); box((0,-.275,.315),(.15,.05,.12),uni(PAL['boucle'],.4),t,bevel=.022)
        for s in(-1,1): e=empty('etui',t,(s*(.425 if s>0 else .37),-.13 if s>0 else -.25,.25),(-10,s*-10,0)); etui(e,uni(PAL['cuir'],.7))
        # ce que portent les étuis (à gauche la banane), et le tromblon dans le dos
        B=empty('banane',t,(-.365,-.26,.41),(-16,-14,-60)); r['banane']=B; banane(B); B.scale=(1.25,)*3
        E=empty('revolver_etui',t,(.425,-.14,.325),(0,0,0)); r['revolver_etui']=E; q=empty('q',E,(0,-.03,.02),(-88,0,0)); revolver(q,.92)
        D_=empty('tromblon_dos',t,(0,.40,.44),(0,-50,0)); r['tromblon_dos']=D_; q=empty('q',D_,(0,0,-.22),(-90,0,0)); tromblon(q,.95)
        # tête : tout dans l'ombre, deux yeux et les gros sourcils
        h=empty('head',b,(0,-.01,.89)); r['head']=h; sph((0,0,0),(.285,.268,.26),void(),h)
        S=(0,0,0,.285,.268,.26); G=mat('#ffe27a',emit=2.6); faces(r,h,S,glow=G,dx=.10,z=.01,rx=.054,rz=.072,mz=-.13,mw=.062,mcol=G,bcol=uni(CREME),bz=.092,bl=.065,bt=.022)
        def foul(u,v):   # le foulard rouge, baissé sous le menton
            a=2*math.pi*u; top=-.155; z=top-.13*v; q=.245+.03*math.sin(math.pi*v); return (q*math.cos(a),q*.95*math.sin(a),z)
        surface(foul,40,5,uni(ROUGE),h,th=.05,wob=.01)
        # le chapeau, trop grand, une plume rouge dans le ruban
        e=poser(h,-17,4,.115,.05); r['shield']=e; q=uni(PRUNE); bord(e,.26,.62,q,.25,.10,-.06,th=.045); calotte(e,.295,.46,q,pince=.12); torus((0,0,.05),.303,.042,uni(JAUNE),e,scale=(1,1.08,.95))
        tube([(.29,.02,.07),(.36,.08,.26),(.38,.20,.46),(.33,.32,.56)],[.022,.05,.052,.008],uni(ROUGE),e,scale=(.45,1,1))
        # bras et armes
        g=bras_(r,'handL',(-.215,0,.565),(-.43,-.16,.42)); d=bras_(r,'handR',(.215,0,.565),(.44,-.24,.44))
        w=empty('weapon',d,(0,-.02,0),(6,0,0)); r['weapon']=w; revolver(w,1.42); tenir(w,'revolver',1.05)
        w=empty('revolver_g',g,(0,-.02,0),(6,0,0)); r['revolver_g']=w; revolver(w,1.42); tenir(w,'revolver',1.05)
        w=empty('tromblon_main',d,(0,-.02,0),(4,0,0)); r['tromblon_main']=w; tromblon(w,1.12); tenir(w,'fusil',1.1)
    r['base']=(0,0,0); r['chap']=[0,0,0]; return r
