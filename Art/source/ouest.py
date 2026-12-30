"""Les gens de l'Ouest : bandits en manteau de cuir, citoyens, shérif et son adjoint.
Bandits : le corps et les gestes de bandits.py, une palette brune et du cuir en plus ; le visage reste dans le noir, yeux jaunes.
Citoyens et shérifs : un vrai visage en pâte, avec des yeux blancs. De loin, visage clair = pas un bandit.
Style « BD avec empreintes » : une couleur unie par morceau, bords ronds, ni taches ni usure ; bosses et empreintes sont ajoutées par le script commun.
Un seul détail ridicule par personnage. Mêmes morceaux que chars.py : bras, jambes, tête et arme à part."""
import os
from contextlib import contextmanager
import bandits as W
from bandits import *
from chars import moustache,surf
V=int(os.environ.get('VERSION','4'))   # essais comparés en images ; 4 = la version gardée
uni=lambda h,rough=.85,metal=0.,**k:mat(h,rough,metal,wear=0.,bump=0.,**k)
@contextmanager
def palette(**k):
    a=dict(W.P); W.P.update(k)
    try: yield
    finally: W.P.clear(); W.P.update(a)
# ---------------------------------------------------------------- bandits en cuir
CUIRS={'chatain':dict(manteau='#8a5330',ombre='#4f2f22',chapeau='#5a3a28',clair='#e0cda6',chemise='#b39a78',cuir='#3b2a26',boucle='#c9a24e',acier='#7f8a9c',crosse='#6d4630'),
 'noir':dict(manteau='#4d3229',ombre='#2f2120',chapeau='#33272a',clair='#c9b48c',chemise='#8f7a62',cuir='#2a2022',boucle='#c9a24e',acier='#7f8a9c',crosse='#7a5034'),
 'daim':dict(manteau='#b07a45',ombre='#6b452c',chapeau='#744a2e',clair='#ead9b4',chemise='#9a8468',cuir='#4a3128',boucle='#c9a24e',acier='#7f8a9c',crosse='#6d4630')}
def tronc(r): return next(o for o in r.body.children if o.name.startswith('tronc'))
def collet(t,m,z0=.655,z1=.44,R0=.15,R1=.335,ouv=52,frange=0.,th=.036):
    """pèlerine de cuir sur les épaules, ouverte devant, bord droit ou frangé"""
    def f(u,v):
        a=math.radians(-90+ouv+(360-2*ouv)*u); R=R0+(R1-R0)*v**.75; z=z0+(z1-z0)*v**1.25
        if v==1: z-=frange*(.5+.5*math.cos(u*math.pi*2*13))
        return (R*1.06*math.cos(a),R*.96*math.sin(a),z)
    return surface(f,52 if frange else 32,5,m,t,th=th,ferme=False,wob=.012)
def col_releve(t,m,h=.13,ouv=48,R=.2):
    """grand col de cuir remonté derrière la tête"""
    def f(u,v):
        a=math.radians(-90+ouv+(360-2*ouv)*u); d=math.sin(math.pi*u); q=R+.10*v; return (q*1.05*math.cos(a),q*math.sin(a),.60+v*(h*(.55+.45*d)))
    return surface(f,28,3,m,t,th=.045,ferme=False,wob=.01)
def fourrure(t,m,R=.205,z=.625):
    """col de mouton : un boudin de grosses boules"""
    for i in range(13):
        a=math.radians(-90+36+(288)*i/12); s=.066+.012*(i%2); sph((R*1.05*math.cos(a),R*math.sin(a),z+.012*(i%3)),(s,s,s*.95),m,t,seg=12)
def couture(t,m,n=5):
    for s in(-1,1):
        for i in range(n): sph((s*(.215+.02*i),-.275+.012*i,.40-.045*i),(.017,.014,.017),m,t,seg=8)
FOULARD={'revolver':'#a4483a','fusil':'#c9b48c','dynamite':'#5f7068'}
def colorie(r,de,vers):
    """change la couleur des morceaux qui portent cette matière"""
    for o in D.objects:
        if o.type=='MESH' and o.data.materials and o.data.materials[0]==de: o.data.materials[0]=vers
def bandit_cuir(variante,pose='repos',**k):
    ton={1:'chatain',2:'noir'}.get(V) or {'revolver':'chatain','fusil':'noir','dynamite':'daim'}[variante]
    pal=dict(CUIRS[ton]); coupe=dict(W.COUPE)
    if V>=4: W.COUPE.update(long=.53,evase=.27,dechire=.22,ouvert=38)
    try:
        with palette(**pal):
            r=bandit(variante=variante,pose=pose,**k); t=tronc(r); fou=c('clair',.95,scale=9.)
            if V>=4: colorie(r,fou,uni(FOULARD[variante],.9))
            if 2<=V<4: collet(t,c('manteau',.6),frange=.07 if variante=='dynamite' or V==2 else 0,z1=.43)
            if V>=4:   # la pèlerine tranche sur le manteau
                q=uni(pal['ombre'] if V==4 or variante!='revolver' else '#a86a3c',.6)
                if variante=='fusil': fourrure(t,uni('#e0cda6',.95),R=.235,z=.60)
                else: collet(t,q,z1=.40 if variante=='revolver' else .37,R0=.17,R1=.375,frange=.085 if variante=='dynamite' else 0.,ouv=46); 
                col_releve(t,q,h=.17,R=.215) if variante=='revolver' else None
                for s in(-1,1):   # rabats de poche, gros boutons
                    a=math.radians(-90+s*62); e=empty('poche',t,(.345*math.cos(a),.335*math.sin(a),.255),(-13,0,s*62)); box((0,0,0),(.13,.035,.075),uni(pal['ombre'],.6),e,bevel=.018); sph((0,-.024,-.012),(.018,.014,.018),uni(pal['boucle'],.4),e,seg=10)
            elif V>=3:
                if variante=='fusil': fourrure(t,c('clair',.95))
                else: col_releve(t,c('ombre',.6))
    finally: W.COUPE.update(coupe)
    return r
def _b(v,p): return lambda **k: bandit_cuir(v,pose=p,**k)
bandit_revolver,bandit_fusil,bandit_dynamite=(_b(v,'repos') for v in('revolver','fusil','dynamite'))
bandit_revolver_selle,bandit_fusil_selle,bandit_dynamite_selle=(_b(v,'selle_repos') for v in('revolver','fusil','dynamite'))
# ---------------------------------------------------------------- gens à visage découvert
S=(0,0,0,.285,.268,.26); ENCRE='#241a1c'; PEAU={'rose':'#d99a78','brun':'#96603f','mat':'#b9805a','rouge':'#cf8066'}
def corps(nom,pal,peau,poil,jambes='pantalon',mains=((-.40,-.10,.38),(.42,-.12,.38)),gros=1.,yeux=dict(),tete=(-14,0,0),sourcil=(.115,.08,.03),manches=None,nez=(.05,.06,.045)):
    """rend r, tronc, tête, main droite ; les vêtements viennent par-dessus"""
    r=rig(nom,(0,0,0),0,1.); b=r.body; q=uni(PEAU[peau])
    with palette(**pal):
        for s,n in((-1,'footL'),(1,'footR')): e=empty(n,r.root,(s*.155,0,0),(0,0,s*12)); r[n]=e; botte(e)
        if jambes=='pantalon':
            for s in(-1,1): tube([(s*.1,0,.36),(s*.14,0,.27),(s*.155,.02,.2)],[.12,.11,.092],c('ombre'),b)
    t=empty('tronc',b); t.scale=(gros,gros,1); h=empty('head',b,(0,-.01,.88)); r['head']=h; sph((0,0,0),S[3:],q,h)
    bz,bl,bt=sourcil
    d=dict(ball=uni('#f6efe0',.35),dx=.098,z=.03,rx=.068,rz=.088,mz=-.135,mw=.06,mcol=uni(ENCRE),bcol=uni(poil),bz=bz,bl=bl,bt=bt,lid=q); d.update(yeux); faces(r,h,S,**d)
    if nez: y=surf(S,0,-.045); sph((0,y-nez[1]*.55,-.045),nez,uni(PEAU['rouge'] if peau=='rose' else PEAU[peau]),h,seg=20)
    for s in(-1,1): sph((s*.278,.01,-.01),(.035,.05,.062),q,h,seg=14)
    with palette(**dict(pal,cuir=PEAU[peau],**({'manteau':manches} if manches else {}))):
        tube([(-.20,0,.555),(-.10,0,.585),(.10,0,.585),(.20,0,.555)],[.095,.10,.10,.095],c('manteau',.9),t)   # les épaules, sous les bras
        bras_(r,'handL',(-.215*gros,0,.565),mains[0]); m=bras_(r,'handR',(.215*gros,0,.565),mains[1])
    rot(h,*tete); r['base']=(0,0,0); r['chap']=[0,0,0]; return r,t,h,m
def calot(h,m,R=1.045,bas=.05,recul=.03,inc=-14,**k):
    """cheveux : une calotte de pâte posée en arrière du crâne"""
    e=empty('cheveux',h,(0,recul,0),(inc,0,0)); p=[(math.cos(a),math.sin(a)) for a in [math.asin(bas)+(math.pi/2-math.asin(bas))*i/7 for i in range(8)]]; p=[(.90,bas-.04)]+p; p[-1]=(.0005,1); lathe(p,m,e,scale=(S[3]*R,S[4]*R,S[5]*R),wob=.012,**k); return e
def barbe(h,m,L=.42,larg=1.,dents=5,haut=-.07):
    def f(u,v):
        a=math.pi*u-math.pi; av=math.sin(-a); z=haut+.09*(1-av)+(-L*(.35+.65*av)-.03*math.cos(u*math.pi*2*dents)*(v==1))*v; q=max(0,1-(min(abs(z),.25)/.262)**2)**.5
        R=max(.15*larg*(1-.45*v),q*.285)+.045*math.sin(math.pi*min(1,v+.25)); return (R*math.cos(a)*larg,R*.97*math.sin(a),z)
    return surface(f,30,9,m,h,th=.05,ferme=False,wob=.018)
def buste(t,m,taille=.235): lathe([(.0005,.2),(.19,.2),(taille-.01,.3),(taille,.42),(.205,.55),(.12,.65),(.0005,.67)],m,t,wob=.008)
def gilet(t,m,ouv=20,bas=.27,R=.262,haut=.615):
    def f(u,v):
        a=math.radians(-90+ouv+(360-2*ouv)*u); z=haut+(bas-haut)*v; q=.17+(R-.17)*min(1,(1-abs(1-v*1.7))*.35+v*.75+.12); return (q*math.cos(a),q*math.sin(a),z-.035*(v==1)*max(0,-math.sin(a)))
    return surface(f,40,8,m,t,th=.03,ferme=False,wob=.008)
def boutons(t,m,n=3,R=.262,z0=.52,pas=.08):
    for i in range(n): sph((0,-R+.015*(i==0)*1.6,z0-pas*i),(.022,.014,.022),m,t,seg=10)
def etoile(p,R,m,loc,rot_=(0,0,0),ep=.03):
    e=empty('etoile',p,loc,rot_); poly([((R if i%2==0 else R*.48)*math.sin(i*math.pi/5),(R if i%2==0 else R*.48)*math.cos(i*math.pi/5)) for i in range(10)],ep,m,e,bevel=.01)
    for i in range(5): a=i*2*math.pi/5; sph((R*math.sin(a),0,R*math.cos(a)),(R*.17,ep*.7,R*.17),m,e,seg=10)
    return e
def foulard_cou(t,m,z=.63):
    torus((0,0,z),.165,.045,m,t,scale=(1,1,1.1)); 
    for s in(-1,1): tube([(0,-.19,z-.01),(s*.05,-.235,z-.06),(s*.075,-.245,z-.13)],[.03,.04,.012],m,t)
def poser(h,rx=-13,ry=3,dz=.12,dy=.04):
    e=empty('chapeau',h,(0,dy,dz),(rx,ry,0)); return e
LAITON='#f0bd45'
def sherif(**k):
    """le shérif : grand chapeau clair, gilet gris-bleu, étoile, énorme moustache"""
    pal=dict(manteau='#d8c9a6',ombre='#3f4558',chapeau='#d9c49a',clair='#6d4a34',cuir='#5a3a2a',boucle=LAITON,acier='#8a95a6',crosse='#7a5034',chemise='#d8c9a6')
    r,t,h,m=corps('sherif',pal,'rose','#e6e0d4',gros=1.12,mains=((-.44,-.08,.36),(.45,-.24,.42)),sourcil=(.12,.095,.04),yeux=dict(rx=.06,rz=.072,mz=-.2,mw=.045))
    with palette(**pal):
        buste(t,uni('#d8c9a6'),.245); gilet(t,uni('#4b5674'),ouv=17); boutons(t,uni(LAITON,.4)); foulard_cou(t,uni('#a4483a'))
        torus((0,0,.30),.246,.034,c('cuir'),t); box((0,-.262,.30),(.14,.045,.11),uni(LAITON,.4),t,bevel=.02)
        etoile(t,.115,uni(LAITON,.35),(.135,-.30,.45),(-24,0,20),.034)
        moustache(h,-.29,-.115,1.12,.75,uni('#e6e0d4')); calot(h,uni('#e6e0d4'),bas=.0)
        e=poser(h); r['chapeau']=e; q=c('chapeau'); bord(e,.25,.60,q,.24,.13,-.05); calotte(e,.285,.44,q,pince=.12); torus((0,0,.045),.293,.036,c('clair'),e,scale=(1,1.08,.95)); etoile(e,.06,uni(LAITON,.35),(0,-.325,.10),(-6,0,0),.022)
        w=empty('weapon',m,(0,-.02,0),(8,0,0)); r['weapon']=w; revolver(w,1.35); tenir(w,'revolver')
    return r
def sherif_adjoint(**k):
    """l'adjoint : tout jeune, le chapeau lui tombe sur les yeux et l'étoile est plus grosse que lui"""
    pal=dict(manteau='#c9b27e',ombre='#4a4f63',chapeau='#a98a5c',clair='#4a4f63',cuir='#6a4630',boucle=LAITON,acier='#8a95a6',crosse='#7a5034')
    r,t,h,m=corps('adjoint',pal,'rouge','#b5532c',gros=.9,mains=((-.38,-.12,.40),(.40,-.26,.44)),yeux=dict(rx=.075,rz=.09,z=-.005,mw=.075,mz=-.155),sourcil=(.105,.06,.024),nez=(.038,.045,.035))
    with palette(**pal):
        buste(t,uni('#c9b27e'),.225); gilet(t,uni('#4b5674'),ouv=30,R=.25); foulard_cou(t,uni('#d9c49a')); torus((0,0,.30),.228,.03,c('cuir'),t); box((0,-.24,.30),(.12,.04,.095),uni(LAITON,.4),t,bevel=.018)
        etoile(t,.175,uni(LAITON,.35),(.03,-.31,.44),(-24,0,6),.036); calot(h,uni('#b5532c'),bas=-.12,R=1.05)
        for s in(-1,1): tube([(s*.25,-.05,.02),(s*.30,-.05,-.03),(s*.33,-.07,.01)],[.045,.035,.008],uni('#b5532c'),h)
        e=poser(h,-7,-9,.115,.02); r['chapeau']=e; q=c('chapeau'); bord(e,.27,.62,q,.05,.03,-.08); calotte(e,.31,.40,q,pince=.05); torus((0,0,.045),.318,.034,c('clair'),e,scale=(1,1.08,.95))
        w=empty('weapon',m,(0,-.02,0),(8,0,0)); r['weapon']=w; revolver(w,1.05); tenir(w,'revolver',.8)
    return r
def citoyen_dandy(**k):
    """le voyageur : redingote prune, haut-de-forme où un oiseau a fait son nid"""
    pal=dict(manteau='#6d4a5c',ombre='#40323f',chapeau='#40323f',clair='#c9a24e',cuir='#33272a',boucle='#c9a24e')
    r,t,h,m=corps('dandy',pal,'mat','#33272a',mains=((-.40,-.10,.38),(.44,-.20,.42)),yeux=dict(rz=.08,mz=-.185,mw=.05))
    with palette(**pal):
        buste(t,uni('#e6dcc4')); gilet(t,uni('#b08a4a'),ouv=8,bas=.30,R=.25); boutons(t,uni('#40323f'),3,.268)
        def pan(u,v):
            a=math.radians(-90+34+(360-68)*u); R=.165+.20*(1-v)**.8+.05*(1-v)*max(0,math.sin(a)); return (R*math.cos(a),R*.96*math.sin(a),.645-.44*(1-v)*(.72+.28*max(0,math.sin(a)*.5+.5)))
        surface(pan,36,8,c('manteau'),t,th=.036,ferme=False,wob=.012); torus((0,0,.60),.165,.045,c('ombre'),t)
        for s in(-1,1): e=empty('noeud',t,(0,-.225,.60),(0,s*90,0)); lathe([(.0005,0),(.3,.1),(1,.8),(.9,1),(.0005,1)],uni('#a4483a'),e,scale=(.055,.03,.11),seg=16)
        moustache(h,-.285,-.12,.8,-.55,uni('#33272a')); calot(h,uni('#33272a'),bas=-.02)
        e=poser(h,-13,-5); r['chapeau']=e; q=c('chapeau'); bord(e,.24,.43,q,.08,.03,.0); lathe([(.255,0),(.245,.12),(.25,.28),(.285,.44),(.29,.47),(.25,.475),(.235,.40),(.0005,.40)],q,e,wob=.01); torus((0,0,.055),.262,.036,uni('#a4483a'),e)
        n=uni('#b9924e'); [torus((0,0,.47+.035*i),.215-.02*i%.03,.04,n,e,rot=(6*(-1)**i,5*i,0)) for i in range(2)]
        for i in range(7): a=i*.9+.3; tube([(.2*math.cos(a),.2*math.sin(a),.48),(.30*math.cos(a+.3),.30*math.sin(a+.3),.50+.03*(i%3))],[.017,.006],n,e)
        o=empty('oiseau',e,(0,-.03,.55),(0,0,14)); j=uni('#d9c46a'); sph((0,0,0),(.115,.13,.10),j,o); sph((0,-.075,.11),(.08,.08,.078),j,o); lathe([(1,0),(.0005,1)],uni('#d0702e'),o,loc=(0,-.145,.105),rot=(95,0,0),scale=(.026,.026,.06),seg=10)
        for s in(-1,1): sph((s*.045,-.135,.135),(.014,.012,.017),uni(ENCRE),o,seg=8)
        w=empty('weapon',m,(0,-.02,0),(0,0,0)); r['weapon']=w; tube([(0,0,-.40),(0,0,.02),(0,0,.10)],.024,uni('#5a3a2a'),w); sph((0,0,.12),(.05,.05,.05),uni(LAITON,.4),w)
    return r
def citoyenne_poule(**k):
    """la dame à la poule : capeline, robe en cloche, et sa poule sous le bras"""
    pal=dict(manteau='#7b8a6a',ombre='#e2d6bc',chapeau='#d6b98a',clair='#a4583f',cuir='#5a3a2a',boucle='#c9a24e')
    r,t,h,m=corps('dame',pal,'rose','#8a4a2c',jambes=None,mains=((-.42,-.10,.42),(.36,-.30,.44)),yeux=dict(rx=.066,rz=.092,mw=.055,mz=-.15,mcol=uni('#8e3a34')),sourcil=(.13,.06,.017),nez=(.034,.04,.032))
    with palette(**pal):
        lathe([(.0005,.09),(.36,.085),(.405,.11),(.385,.18),(.32,.27),(.235,.35),(.20,.41),(.215,.50),(.17,.59),(.11,.65),(.0005,.67)],c('manteau'),t,wob=.012); torus((0,0,.105),.385,.03,uni('#e2d6bc'),t,wob=.012)
        def tab(u,v): a=math.radians(-90-44+88*u); z=.40-.25*v; R=.222+.165*v**.9+.028; return (R*math.cos(a),R*math.sin(a),z)
        surface(tab,16,6,uni('#e2d6bc'),t,th=.025,ferme=False); torus((0,0,.405),.21,.03,uni('#e2d6bc'),t); torus((0,0,.615),.15,.045,uni('#e2d6bc'),t)
        q=uni('#8a4a2c'); calot(h,q,R=1.08,bas=-.12,inc=-24); sph((0,.27,-.06),(.15,.12,.14),q,h,wob=.01)
        for s in(-1,1): tube([(s*.05,-.235,.14),(s*.19,-.19,.10),(s*.275,-.08,-.03),(s*.27,-.04,-.13)],[.03,.05,.05,.02],q,h)
        e=poser(h,-22,0,.13,.06); r['chapeau']=e; g=c('chapeau'); bord(e,.24,.50,g,.02,.10,-.05); lathe([(.255,0),(.25,.10),(.20,.18),(.0005,.21)],g,e,wob=.01); torus((0,0,.045),.262,.034,c('clair'),e)
        for i,(x,co) in enumerate(((.14,'#c9685a'),(.20,'#e0c070'),(.06,'#e0c070'))): sph((x,-.245+.03*i,.075+.03*(i==1)),(.052,.042,.052),uni(co),e,seg=12)
        w=empty('weapon',m,(0,-.02,0),(0,0,18)); r['weapon']=w; p=empty('poule',w,(-.03,-.03,.03)); b_=uni('#ece4d2'); sph((0,.02,0),(.115,.17,.115),b_,p); sph((0,-.13,.13),(.068,.07,.085),b_,p); tube([(0,-.07,.02),(0,-.11,.08),(0,-.13,.13)],[.10,.075,.06],b_,p)
        for i in(-1,0,1): tube([(0,.13,.03),(i*.05,.21,.09),(i*.07,.24,.16)],[.05,.045,.015],b_,p); sph((0,-.13+.035*i,.215-.008*abs(i)),(.018,.026,.032),uni('#a4483a'),p,seg=8)
        lathe([(1,0),(.0005,1)],uni('#d99a3e'),p,loc=(0,-.19,.13),rot=(95,0,0),scale=(.025,.025,.06),seg=8); sph((0,-.195,.09),(.018,.018,.03),uni('#a4483a'),p,seg=8)
        for s in(-1,1): sph((s*.055,-.165,.15),(.02,.015,.022),uni('#f6efe0'),p,seg=8); sph((s*.062,-.178,.15),(.009,.008,.011),uni(ENCRE),p,seg=6)
    return r
def citoyen_mineur(**k):
    """le vieux chercheur d'or : barbe jusqu'au ventre, une cuillère coincée dedans"""
    pal=dict(manteau='#a4604a',ombre='#5d6472',chapeau='#8a7350',clair='#5a3a2a',cuir='#4a3128',boucle='#c9a24e',acier='#8a95a6')
    r,t,h,m=corps('mineur',pal,'rouge','#e8e2d6',mains=((-.42,-.10,.36),(.42,-.14,.40)),yeux=dict(dx=.095,rx=.066,rz=.08),sourcil=(.12,.09,.042),nez=(.065,.07,.055))
    with palette(**pal):
        buste(t,c('manteau'),.24); lathe([(.2,.19),(.25,.26),(.262,.36),(.255,.40),(.235,.40),(.0005,.39)],c('ombre'),t,wob=.01)
        for s in(-1,1): tube([(s*.12,-.235,.37),(s*.125,-.225,.50),(s*.12,-.13,.62),(s*.11,.05,.65),(s*.09,.21,.52),(s*.06,.24,.38)],.026,uni('#c9a24e'),t,scale=(1,1,1)); sph((s*.12,-.255,.385),(.028,.018,.028),uni(LAITON,.4),t,seg=10)
        w_=uni('#e8e2d6'); barbe(h,w_,.50); moustache(h,-.30,-.085,.85,.45,w_); calot(h,w_,bas=-.15,R=1.06)
        k_=empty('cuillere',h,(.12,-.27,-.33),(-24,38,0)); tube([(0,0,-.10),(0,0,.13)],.014,c('acier',.4,.5),k_); sph((0,0,.17),(.042,.018,.058),c('acier',.4,.5),k_,seg=12)
        e=poser(h,-15,8); r['chapeau']=e; q=c('chapeau'); bord(e,.25,.50,q,-.06,.16,-.06,wob=.035); calotte(e,.275,.30,q,pince=.02,haut=.7); torus((0,0,.04),.283,.03,c('clair'),e,scale=(1,1.08,.95))
        box((.17,-.235,.18),(.13,.035,.11),uni('#a4604a'),e,rot=(6,8,34),bevel=.015)
        w=empty('weapon',m,(0,-.02,0),(14,0,0)); r['weapon']=w; tube([(0,0,-.36),(0,0,.0),(0,.0,.42)],[.03,.028,.034],uni('#8a5a38'),w); tube([(0,-.30,.30),(0,-.15,.385),(0,0,.41),(0,.15,.385),(0,.28,.32)],[.008,.036,.048,.036,.012],c('acier',.4,.5),w)
    return r
def citoyen_barman(**k):
    """le patron du saloon : tablier, trois cheveux plaqués, un verre qu'il essuie depuis 1862"""
    pal=dict(manteau='#e2d6bc',ombre='#54404a',chapeau='#33272a',clair='#a4483a',cuir='#33272a',boucle='#c9a24e')
    r,t,h,m=corps('barman',pal,'brun','#2b2022',gros=1.2,mains=((-.40,-.24,.46),(.36,-.34,.50)),yeux=dict(rx=.06,rz=.076,mz=-.2,mw=.05),sourcil=(.10,.07,.03),nez=(.058,.06,.048))
    with palette(**pal):
        buste(t,uni('#e2d6bc'),.25); gilet(t,uni('#8a3f38'),ouv=24,bas=.34,R=.262)
        def tab(u,v): a=math.radians(-90-70+140*u); z=.40-.24*v; R=.268+.03*v; return (R*math.cos(a),R*math.sin(a),z)
        surface(tab,24,6,uni('#efe6d2'),t,th=.028,ferme=False); torus((0,0,.40),.262,.028,uni('#efe6d2'),t)
        for s in(-1,1): e=empty('noeud',t,(0,-.225,.61),(0,s*90,0)); lathe([(.0005,0),(.3,.1),(1,.8),(.9,1),(.0005,1)],uni('#33272a'),e,scale=(.05,.028,.10),seg=16)
        n=uni('#2b2022'); moustache(h,-.29,-.115,1.05,-.45,n)
        for i in(-1,0,1): tube([(-.24,.02+.07*i,.13),(-.12,.0+.075*i,.245),(.05,.0+.08*i,.268),(.20,.02+.085*i,.19)],[.03,.028,.026,.008],n,h)
        for s in(-1,1): tube([(s*.265,.03,.06),(s*.285,-.03,-.02),(s*.27,-.09,-.10)],[.05,.045,.015],n,h)
        w=empty('weapon',m,(0,-.02,0),(0,0,0)); r['weapon']=w; g=uni('#a9c4c4',.25); lathe([(.0005,0),(.075,0),(.085,.02),(.095,.19),(.082,.19),(.072,.04),(.0005,.04)],g,w,loc=(0,-.05,.03)); lathe([(.0005,0),(.075,0),(.08,.09),(.0005,.09)],uni('#c98a3a'),w,loc=(0,-.05,.055)); sph((.02,-.05,.16),(.085,.085,.04),uni('#efe6d2'),w)
        k_=r['main_handL']; surface(lambda u,v:((u-.5)*.20+.02*math.sin(v*6),-.09-.02*math.sin(v*5),.03-.34*v),5,8,uni('#b9c4cc'),k_,th=.028,ferme=False,wob=.012)
    return r
# ---------------------------------------------------------------- les passants de la ville
def tablier(t,m,R=.262,z0=.40,z1=.16,ouv=70):
    def f(u,v): a=math.radians(-90-ouv+2*ouv*u); return ((R+.03*v)*math.cos(a),(R+.03*v)*math.sin(a),z0+(z1-z0)*v)
    surface(f,24,6,m,t,th=.028,ferme=False); torus((0,0,z0),R-.006,.028,m,t)
def jupe(t,m,bas=.09,R=.39): lathe([(.0005,bas),(R-.04,bas-.005),(R,bas+.025),(R-.02,.18),(.32,.27),(.235,.35),(.205,.41),(.22,.50),(.18,.59),(.12,.65),(.0005,.67)],m,t,wob=.012)
def noeud_cou(t,m,z=.60,y=-.225):
    for s in(-1,1): e=empty('noeud',t,(0,y,z),(0,s*90,0)); lathe([(.0005,0),(.3,.1),(1,.8),(.9,1),(.0005,1)],m,e,scale=(.05,.028,.10),seg=16)
def lunettes(h,m,dx=.1,z=.03,R=.085):
    for s in(-1,1): torus((s*dx,surf(S,s*dx,z)-.055,z),R,.016,m,h,rot=(82,0,s*14))
    tube([(-.03,-.315,.05),(0,-.325,.06),(.03,-.315,.05)],.014,m,h)
def outil(m,rot_=(0,0,0)): return empty('weapon',m,(0,-.02,0),rot_)
def citoyen_fermier(**k):
    """le fermier : salopette, chapeau de paille où une carotte a pris racine, et sa fourche"""
    pal=dict(manteau='#c97b4a',ombre='#56708c',chapeau='#e0bf6c',clair='#a4483a',cuir='#5a3a2a',boucle=LAITON,acier='#8a95a6')
    r,t,h,m=corps('fermier',pal,'rouge','#b98a3e',gros=1.08,mains=((-.42,-.10,.36),(.44,-.18,.42)),yeux=dict(rx=.066,rz=.08,mw=.09,mz=-.17,mcol=uni('#8e3a34')),nez=(.06,.065,.052))
    with palette(**pal):
        q=uni('#56708c'); buste(t,uni('#c97b4a'),.24); lathe([(.2,.19),(.255,.26),(.268,.36),(.26,.41),(.24,.41),(.0005,.40)],q,t,wob=.01)
        box((0,-.245,.475),(.24,.045,.19),q,t,rot=(-8,0,0),bevel=.03)
        for s in(-1,1): tube([(s*.10,-.25,.54),(s*.12,-.14,.635),(s*.11,.05,.65),(s*.09,.21,.52),(s*.06,.245,.40)],.028,q,t); sph((s*.10,-.272,.535),(.026,.018,.026),uni(LAITON,.4),t,seg=10)
        calot(h,uni('#b98a3e'),bas=-.10,R=1.05); tube([(.05,-.28,-.165),(.13,-.37,-.18),(.22,-.42,-.12)],[.012,.012,.02],uni('#d9b24e'),h)
        e=poser(h,-14,6); r['chapeau']=e; q=c('chapeau'); bord(e,.25,.56,q,.04,.10,-.07,wob=.03); calotte(e,.275,.30,q,pince=0.); torus((0,0,.045),.283,.032,c('clair'),e,scale=(1,1.08,.95))
        g=empty('carotte',e,(.02,.02,.30),(0,10,0)); lathe([(.0005,-.04),(.06,-.02),(.065,.06),(.0005,.09)],uni('#d9702e'),g,seg=14)
        for i in(-1,0,1): tube([(0,0,.07),(i*.05,0,.16),(i*.10,.01,.22)],[.018,.028,.01],uni('#6f8a45'),g)
        w=outil(m,(6,0,0)); r['weapon']=w; f=c('acier',.4); tube([(0,0,-.42),(0,0,.42)],.026,uni('#8a5a38'),w); tube([(-.12,0,.50),(-.10,0,.43),(.10,0,.43),(.12,0,.50)],.022,f,w); [tube([(x,0,.44),(x,-.02,.58),(x,-.05,.70)],[.02,.018,.006],f,w) for x in(-.12,0,.12)]
    return r
def citoyenne_vachere(**k):
    """la vachère : gilet de cuir à franges, deux tresses rousses, son lasso ; elle dompte surtout les chaises"""
    pal=dict(manteau='#4f7f86',ombre='#7a4a34',chapeau='#a4583f',clair='#e2d6bc',cuir='#6a4030',boucle=LAITON)
    r,t,h,m=corps('vachere',pal,'brun','#7a3420',gros=.95,mains=((-.40,-.10,.40),(.42,-.22,.44)),yeux=dict(rx=.07,rz=.09,mw=.08,mz=-.155,mcol=uni('#8e3a34')),sourcil=(.12,.065,.02),nez=(.036,.042,.034))
    with palette(**pal):
        q=uni('#7a3420'); buste(t,c('manteau'),.225); collet(t,uni('#a86a3c',.7),z1=.36,R0=.16,R1=.31,frange=.08,ouv=36); foulard_cou(t,uni('#d9a93e')); torus((0,0,.30),.232,.034,c('cuir'),t); box((0,-.245,.30),(.13,.04,.10),uni(LAITON,.4),t,bevel=.02)
        calot(h,q,R=1.07,bas=-.12,inc=-22)
        for s in(-1,1):
            [sph((s*(.275+.012*i),-.06-.03*i,-.12-.085*i),(.062-.004*i,.06-.004*i,.06),q,h,wob=.01,seg=16) for i in range(4)]; sph((s*.32,-.18,-.43),(.05,.045,.035),uni('#d9a93e'),h,seg=12); sph((s*.325,-.20,-.49),(.045,.04,.05),q,h,seg=12)
        e=poser(h,-15,-5); r['chapeau']=e; q=c('chapeau'); bord(e,.25,.56,q,.20,.10,-.05); calotte(e,.28,.40,q,pince=.10); torus((0,0,.045),.288,.034,c('clair'),e,scale=(1,1.08,.95))
        w=outil(m); r['weapon']=w; n=uni('#d9b57a'); [torus((0,-.02,-.13+.012*i),.155-.008*i,.024,n,w,rot=(80+7*i,8*i,0)) for i in range(3)]
    return r
def citoyen_croquemort(**k):
    """le croque-mort : tout en noir, une marguerite au chapeau ; il prend vos mesures, au cas où"""
    pal=dict(manteau='#4a4552',ombre='#33303c',chapeau='#33303c',clair='#e6e0d4',cuir='#2a2630',boucle='#c9a24e')
    r,t,h,m=corps('croquemort',pal,'mat','#33303c',gros=.88,mains=((-.36,-.24,.44),(.36,-.26,.44)),yeux=dict(rx=.064,rz=.07,mw=.05,mz=-.19),sourcil=(.13,.075,.022),nez=(.036,.075,.046))
    with palette(**pal):
        buste(t,uni('#e6e0d4'),.22)
        def pan(u,v):
            a=math.radians(-90+20+(360-40)*u); R=.165+.17*(1-v)**.8; return (R*math.cos(a),R*.96*math.sin(a),.645-.50*(1-v))
        surface(pan,36,8,c('manteau'),t,th=.036,ferme=False,wob=.01); torus((0,0,.60),.165,.045,c('ombre'),t); noeud_cou(t,uni('#33303c')); boutons(t,uni('#c9a24e'),2,.25)
        q=uni('#33303c'); calot(h,q,bas=-.02); [tube([(s*.265,.0,.06),(s*.29,-.04,-.06),(s*.27,-.10,-.17)],[.045,.055,.02],q,h) for s in(-1,1)]
        e=poser(h,-12,4); r['chapeau']=e; q=c('chapeau'); bord(e,.24,.42,q,.05,.03,.0); lathe([(.255,0),(.24,.14),(.235,.34),(.25,.52),(.24,.56),(.0005,.55)],q,e,wob=.01); torus((0,0,.055),.262,.036,uni('#7a6a86'),e)
        g=empty('fleur',e,(.13,-.255,.16),(-10,0,24)); [sph((.055*math.cos(i*1.2566),0,.055*math.sin(i*1.2566)),(.042,.02,.042),uni('#f6efe0'),g,seg=12) for i in range(5)]; sph((0,-.02,0),(.035,.024,.035),uni('#e8b23a'),g,seg=12)
        w=outil(m); r['weapon']=w; y=uni('#e8c65a'); lathe([(.0005,-.035),(.075,-.035),(.08,0),(.075,.035),(.0005,.035)],uni('#a4583f'),w,loc=(0,-.03,.02),rot=(90,0,0)); surface(lambda u,v:((u-.5)*.055+.03*math.sin(v*5),-.09-.03*math.sin(v*3),.0-.40*v),3,10,y,w,th=.016,ferme=False)
    return r
def citoyenne_mamie(**k):
    """la grand-mère : chignon, lunettes, châle, et un rouleau à pâtisserie dont tout le village a peur"""
    pal=dict(manteau='#8a5f7c',ombre='#e2d6bc',chapeau='#e6e0d4',clair='#e2d6bc',cuir='#5a3a2a',boucle='#c9a24e')
    r,t,h,m=corps('mamie',pal,'rose','#d8d2c8',jambes=None,mains=((-.38,-.16,.40),(.40,-.22,.46)),yeux=dict(rx=.055,rz=.066,mw=.07,mz=-.165,mcol=uni('#8e3a34')),sourcil=(.13,.06,.02),nez=(.04,.05,.036))
    with palette(**pal):
        jupe(t,c('manteau')); torus((0,0,.105),.385,.03,uni('#6d4a62'),t,wob=.012); tablier(t,uni('#efe6d2'),.25,.40,.14,48); collet(t,uni('#6f8a86'),z1=.40,R0=.15,R1=.30,frange=.06,ouv=20); sph((0,-.24,.56),(.04,.025,.04),uni(LAITON,.4),t,seg=12)
        q=uni('#d8d2c8'); calot(h,q,R=1.08,bas=-.02,inc=-20); e=empty('chapeau',h,(0,.05,.28),(-6,0,0)); r['chapeau']=e; sph((0,.02,.06),(.155,.15,.13),q,e,wob=.015); torus((0,.02,-.02),.12,.03,uni('#a4483a'),e); tube([(-.24,.03,.10),(.24,.0,.04)],.014,uni('#c9a24e'),e); [sph((s*.24,.015-.015*-s,.07-.03*s),(.028,.028,.028),uni('#a4483a'),e,seg=10) for s in(-1,1)]
        lunettes(h,uni(LAITON,.4),z=.03,R=.08); w=outil(m,(12,0,0)); r['weapon']=w; b_=uni('#d9b57a'); lathe([(.0005,-.05),(.065,-.045),(.072,0),(.072,.30),(.065,.345),(.0005,.35)],b_,w,loc=(0,0,.10)); [lathe([(.0005,0),(.028,.0),(.033,.05),(.024,.11),(.0005,.12)],uni('#a4583f'),w,loc=(0,0,z)) for z in(-.05,.44)]
    return r
def citoyen_cuisinier(**k):
    """le cuisinier du saloon : une toque trop haute, une louche, et une souris qui goûte tout avant lui"""
    pal=dict(manteau='#efe6d2',ombre='#6a7486',chapeau='#f6efe0',clair='#a4483a',cuir='#4a3128',boucle='#c9a24e',acier='#8a95a6')
    r,t,h,m=corps('cuisinier',pal,'rouge','#33272a',gros=1.24,mains=((-.42,-.14,.40),(.40,-.28,.46)),yeux=dict(rx=.058,rz=.072,mz=-.2,mw=.05),sourcil=(.115,.07,.03),nez=(.058,.06,.05))
    with palette(**pal):
        buste(t,uni('#efe6d2'),.255); tablier(t,uni('#b9c4cc'),.272,.42,.14); foulard_cou(t,uni('#a4483a'))
        for s in(-1,1): [sph((s*.075,-.25+.02*(i==0),.555-.065*i),(.022,.014,.022),uni('#6a7486'),t,seg=10) for i in range(2)]
        n=uni('#33272a'); moustache(h,-.29,-.115,.85,-.75,n); calot(h,n,bas=-.02)
        e=poser(h,-10,-7); r['chapeau']=e; q=c('chapeau'); lathe([(.27,-.02),(.275,.0),(.265,.17),(.25,.18),(.0005,.17)],q,e); [sph((.17*math.cos(i*1.0472),.17*math.sin(i*1.0472),.30),(.15,.15,.16),q,e,wob=.012,seg=18) for i in range(6)]; sph((0,0,.38),(.20,.20,.13),q,e,wob=.012)
        g=empty('souris',e,(.12,-.16,.47),(0,0,20)); u=uni('#9a8f98'); sph((0,.02,0),(.07,.09,.065),u,g,seg=16); sph((0,-.07,.045),(.05,.055,.048),u,g,seg=14); [sph((s*.045,-.055,.095),(.035,.014,.035),uni('#d9a0a0'),g,seg=12) for s in(-1,1)]; [sph((s*.022,-.115,.06),(.01,.008,.013),uni(ENCRE),g,seg=8) for s in(-1,1)]; tube([(0,.10,.0),(.05,.17,.03),(.02,.22,.09)],[.014,.012,.006],uni('#d9a0a0'),g)
        w=outil(m,(10,0,0)); r['weapon']=w; f=c('acier',.4); tube([(0,0,-.10),(0,0,.40)],.022,f,w); lathe([(.0005,-.07),(.07,-.05),(.10,.02),(.085,.02),(.06,-.03),(.0005,-.045)],f,w,loc=(0,-.09,.42),rot=(-20,0,0)); sph((0,-.09,.425),(.08,.08,.025),uni('#c98a3a'),w)
    return r
def citoyen_gamin(**k):
    """le gamin : une étoile de shérif en bois, un lance-pierre, une dent en moins"""
    pal=dict(manteau='#d9a93e',ombre='#5f7068',chapeau='#8a5330',clair='#a4483a',cuir='#6a4630',boucle='#c9a24e')
    r,t,h,m=corps('gamin',pal,'rose','#8a4a2c',gros=.86,mains=((-.38,-.10,.40),(.40,-.22,.46)),yeux=dict(rx=.082,rz=.10,z=.02,mw=.10,mz=-.165,mcol=uni('#8e3a34')),sourcil=(.12,.055,.022),nez=(.032,.036,.03))
    with palette(**pal):
        buste(t,c('manteau'),.22); [tube([(s*.11,-.215,.34),(s*.115,-.205,.50),(s*.11,-.11,.625),(s*.10,.05,.645),(s*.05,.225,.38)],.024,c('clair'),t) for s in(-1,1)]; lathe([(.2,.19),(.235,.26),(.24,.33),(.225,.35),(.0005,.34)],c('ombre'),t)
        etoile(t,.13,uni('#b98a54'),(.10,-.265,.45),(-20,0,14),.034); q=uni('#8a4a2c'); calot(h,q,R=1.08,bas=-.08,inc=-20)
        for i,x in enumerate((-.12,-.03,.07,.15)): tube([(x,-.16,.20),(x*1.15,-.255,.155),(x*1.2+.02,-.285,.10)],[.04,.045,.012],q,h)
        e=poser(h,-20,12,.17,.05); r['chapeau']=e; q=c('chapeau'); lathe([(.265,-.01),(.285,.03),(.27,.13),(.17,.20),(.0005,.21)],q,e,wob=.012); sph((0,-.24,.025),(.19,.14,.025),q,e); sph((0,0,.215),(.035,.035,.025),c('clair'),e,seg=12)
        sph((.045,-.282,-.135),(.022,.012,.028),uni('#f6efe0'),h,seg=10); w=outil(m,(8,0,0)); r['weapon']=w; b_=uni('#8a5a38'); tube([(0,0,-.10),(0,0,.12)],.028,b_,w); [tube([(0,0,.11),(s*.07,0,.17),(s*.085,0,.27)],[.028,.026,.022],b_,w) for s in(-1,1)]; tube([(-.085,0,.255),(0,.09,.22),(.085,0,.255)],.012,uni('#a4483a'),w)
    return r
def citoyen_pianiste(**k):
    """le pianiste du saloon : gilet rayé, brassards, et un chapeau melon qui a rétréci au lavage"""
    pal=dict(manteau='#efe6d2',ombre='#4a4552',chapeau='#33303c',clair='#a4483a',cuir='#2a2630',boucle='#c9a24e')
    r,t,h,m=corps('pianiste',pal,'rose','#33272a',gros=.94,mains=((-.30,-.36,.44),(.30,-.36,.44)),yeux=dict(rx=.062,rz=.074,mw=.075,mz=-.185),sourcil=(.135,.075,.026),nez=(.05,.085,.046))
    with palette(**pal):
        q=uni('#a4483a'); d=uni('#e8c65a'); buste(t,c('manteau'),.225); gilet(t,q,ouv=18,R=.252)
        for a in(-128,-52,52,128,-100+280,-62,-118): x=math.radians(a); tube([(.262*math.cos(x),.262*math.sin(x),.33),(.285*math.cos(x),.285*math.sin(x),.42),(.25*math.cos(x),.25*math.sin(x),.53)],[.013,.016,.012],d,t)
        boutons(t,uni(LAITON,.4),3,.258); noeud_cou(t,uni('#33303c'))
        n=uni('#33272a'); moustache(h,-.29,-.115,.8,.95,n); calot(h,n,bas=-.05)
        for n_,s in(('main_handL',-1),('main_handR',1)): torus((s*-.05,.13,.055),.098,.022,uni('#33303c'),r[n_],rot=(62,0,s*18)) if n_ in r else None
        e=poser(h,-10,14,.23,.02); r['chapeau']=e; q=c('chapeau'); bord(e,.15,.27,q,.05,.02,.0); lathe([(.175,0),(.18,.06),(.155,.15),(.09,.205),(.0005,.22)],q,e,wob=.008); torus((0,0,.035),.18,.024,c('clair'),e)
        g=empty('fleur',t,(-.125,-.275,.52),(-20,0,-14)); [sph((.034*math.cos(i*1.2566),0,.034*math.sin(i*1.2566)),(.028,.016,.028),uni('#f6efe0'),g,seg=10) for i in range(5)]; sph((0,-.014,0),(.02,.016,.02),uni('#e8b23a'),g,seg=10)
    return r
def citoyen_pretre(**k):
    """le prêtre de la Grande Étoile : une robe à rayures de bonbon, une étoile sur un ressort, une sucette géante en guise de crosse"""
    pal=dict(manteau='#f1dcd2',ombre='#c4566a',chapeau='#e8c65a',clair='#f6efe0',cuir='#6a4630',boucle=LAITON)
    r,t,h,m=corps('pretre',pal,'mat','#e6e0d4',jambes=None,gros=1.08,mains=((-.38,-.24,.46),(.44,-.20,.44)),yeux=dict(rx=.058,rz=.066,mw=.085,mz=-.17,mcol=uni('#8e3a34')),sourcil=(.12,.085,.034),nez=(.05,.056,.046))
    with palette(**pal):
        ro=uni('#c4566a'); bl=c('manteau'); jupe(t,bl,R=.40); torus((0,0,.105),.395,.034,ro,t,wob=.01)
        for i in range(9): a=2*math.pi*i/9+.18; tube([(.408*math.cos(a),.408*math.sin(a),.13),(.375*math.cos(a+.13),.375*math.sin(a+.13),.20),(.312*math.cos(a+.26),.312*math.sin(a+.26),.285),(.238*math.cos(a+.39),.238*math.sin(a+.39),.365)],[.032,.03,.024,.012],ro,t)
        collet(t,ro,z1=.42,R0=.15,R1=.315,ouv=14); torus((0,0,.625),.155,.045,c('clair'),t); etoile(t,.095,uni(LAITON,.35),(0,-.325,.47),(-20,0,0),.03)
        n=uni('#e6e0d4'); torus((0,.065,.065),.252,.066,n,h,rot=(-38,0,0),wob=.02); barbe(h,n,L=.34,larg=.92,dents=3,haut=-.12)
        e=poser(h,-6,5,.25,.02); r['chapeau']=e; tube([(0,0,0),(.03,0,.04),(-.03,0,.08),(.03,0,.12),(-.02,0,.16),(0,0,.20)],.012,uni('#8a95a6',.4),e); etoile(e,.15,uni(LAITON,.35),(0,0,.33),(0,8,0),.045)
        w=outil(m,(4,0,0)); r['weapon']=w; tube([(0,0,-.42),(0,0,.42)],.024,c('clair'),w); lathe([(.0005,-.05),(.15,-.045),(.19,0),(.15,.045),(.0005,.05)],bl,w,loc=(0,0,.60),rot=(90,0,0))
        sp=[(.0142*i**.9*math.cos(i*.62),0,.60+.0142*i**.9*math.sin(i*.62)) for i in range(1,17)]
        for y in(-.05,.05): tube([(x,y*(1-.25*(j/15)**3),z) for j,(x,_,z) in enumerate(sp)],.018,ro,w)
    return r
