"""Le sage caché (quête secondaire) : le plant demandé par Benjamin, et les trois personnages qu'il a refusés, le visage de pierre, les socles et leurs trois objets.
Style « BD avec empreintes » : une couleur unie par morceau, bords ronds. PROPOSITIONS : seul le personnage choisi restera.
   python sages.py [nom,nom]      exporte (ARC_ART : dossier de sortie)"""
import sys,os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from village import *
import ouest as O
from ouest import uni,palette,barbe,moustache,calot
from chars import rig,surf
from faces import faces
from bandits import surface
VERT='#5d8a58'; VERT2='#446b48'; PIERRE='#b5663f'; PIERRE2='#94502f'; PIERRE3='#c98253'; ROCHE='#8d8378'; ROCHE2='#6e665f'; LAINE='#f0e8d6'
import bpy
from mathutils import Vector
def cotele(prof,n,amp,m,p,seg=6,**k):
    """une colonne à côtes de cactus ; prof [(rayon, z)] de bas en haut, adoucie"""
    from tenues import courbe
    A,B=courbe([(0,0,z) for _,z in prof],[r for r,_ in prof],26); N=n*seg; v=[];f=[]
    for a,r in zip(A,B):
        for j in range(N): t=2*pi*j/N; q=r*(1+amp*cos(n*t+pi)); v.append((q*cos(t),q*sin(t),a.z))   # un creux de face : le visage se pose à plat
    for i in range(25):
        for j in range(N): a=i*N+j; c=i*N+(j+1)%N; f.append((a,c,c+N,a+N))
    f+=[tuple(reversed(range(N))),tuple(range(25*N,26*N))]; return link(mesh(v,f),m,p,**k)
def epines(p,pts,m,l=.05):
    for (x,y,z),(dx,dy,dz) in pts:
        for a in(-1,0,1): tube([(x,y,z),(x+(dx+a*.45*-dy)*l,y+(dy+a*.45*dx)*l,z+(dz+.35*abs(a))*l)],[.010,.003],m,p,res=1)
def fleur(p,loc,s,c,coeur='#f3c546',rot_=(0,0,0),n=7):
    e=empty('fl',p,loc,rot_,s)
    for i in range(n): a=2*pi*i/n; sph((.62*cos(a),.62*sin(a),.12),(.42,.26,.13),uni(c),e,rot=(0,-24,math.degrees(a)),seg=12)
    sph((0,0,.16),(.34,.34,.24),uni(coeur),e,seg=12); return e
def sage_cactus(**k):
    """un cactus parmi les cactus ; il n'a pas bougé depuis si longtemps qu'un oiseau s'est installé"""
    r=rig('cactus',(0,0,0),0); r.root.scale=(.84,.84,1.); b=r.body; m=uni(VERT); ep=uni(LAINE)
    cotele([(.30,0),(.335,.12),(.33,.40),(.31,.66),(.24,.74)],12,.075,m,b)
    for a in range(10): t=a*.628+.2; epines(b,[((.36*cos(t),.36*sin(t),.12+.07*(a%3)),(cos(t),sin(t),.2))],ep)
    # le poncho : trois bandes, un bord à franges
    def ponc(R0,R1,z0,z1,c,fr=0):
        def f(u,v): a=2*pi*u; R_=R0+(R1-R0)*v**.8; return (R_*1.10*cos(a),R_*sin(a),z0+(z1-z0)*v-(fr*(.5+.5*cos(a*22))+.05*max(0,-sin(a)) if v==1 else 0)-.05*v*max(0,-sin(a)))
        return surface(f,88 if fr else 44,5,uni(c),b,th=.035,wob=.006)
    ponc(.27,.40,.735,.60,'#c98a3f'); ponc(.392,.452,.61,.49,'#efe2c2'); ponc(.445,.50,.50,.37,'#8a4a3a',.055)
    h=empty('head',b,(0,0,.70)); r['head']=h; S=(0,0,.30,.335,.335,.42)
    cotele([(.25,-.02),(.325,.10),(.345,.30),(.325,.50),(.24,.66),(.10,.735),(.02,.745)],12,.06,m,h)
    faces(r,h,S,ball=uni('#f6efe0',.35),dx=.118,z=.36,rx=.078,rz=.088,mz=.115,mw=.05,mcol=uni(O.ENCRE),bcol=uni(LAINE),bz=.15,bl=.10,bt=.038,lid=uni(VERT2),nang=-16)
    sph((0,-.375,.255),(.066,.07,.055),uni(VERT2),h,seg=18); moustache(h,-.37,.195,1.25,.75,uni(LAINE))
    fleur(h,(.03,-.02,.735),.17,'#e8a53a','#a4483a',(-10,8,0))
    for i in range(12): t=.45+i*.42; z=.12+.15*(i%3); (abs(cos(t))>.45 or sin(t)>0) and epines(h,[((.345*cos(t),.345*sin(t),z),(cos(t),sin(t),.15))],ep)
    # les bras : l'un en l'air avec son locataire, l'autre tient une tasse de thé
    for n_,s,P in(('handL',-1,[(0,0,0),(-.20,-.03,-.02),(-.32,-.05,.14),(-.33,-.05,.40)]),('handR',1,[(0,0,0),(.17,-.05,-.06),(.25,-.24,-.03),(.22,-.36,.06)])):
        e=empty(n_,b,(s*.33,-.02,.60)); r[n_]=e; tube(P,[.10,.118,.115,.085],m,e,res=5); [epines(e,[(P[i],(s*.9,-.5,.3))],ep,.14) for i in(1,2)]
        if s<0:
            o=empty('oiseau',e,(-.33,-.05,.52),(0,0,20)); j=uni('#6f8f9c'); sph((0,0,0),(.085,.11,.08),j,o); sph((0,-.06,.09),(.066,.066,.064),j,o); lathe([(1,0),(.0005,1)],uni('#d99a3e'),o,loc=(0,-.115,.085),rot=(95,0,0),scale=(.022,.022,.055),seg=8); tube([(0,.09,.01),(0,.19,.05)],[.04,.02],j,o)
            for q_ in(-1,1): sph((q_*.036,-.108,.11),(.013,.011,.015),uni(O.ENCRE),o,seg=8)
            torus((0,.0,-.07),.085,.032,uni('#b9924e'),o)
        else:
            w=empty('weapon',e,(.215,-.41,.115)); r['weapon']=w; lathe([(.0005,0),(.055,0),(.085,.05),(.092,.12),(.078,.12),(.07,.09),(.0005,.09)],uni(LAINE,.4),w,seg=18); torus((.10,0,.065),.036,.013,uni(LAINE,.4),w,rot=(90,0,0)); lathe([(.0005,0),(.075,0),(.0005,.012)],uni('#8a5a2c',.3),w,loc=(0,0,.088),seg=14); lathe([(.0005,0),(.12,.0),(.135,.02),(.0005,.012)],uni(LAINE,.4),w,loc=(0,0,-.015),seg=18)
    return r
def sage_tortue(**k):
    """on la prend pour un rocher ; sa maison est sur son dos, avec une porte, une fenêtre et une cheminée"""
    r=rig('tortue',(0,0,0),0); b=r.body; p_=uni('#a99a5e'); C=uni(ROCHE); C2=uni(ROCHE2)
    for n_,x,y in(('footL',-.42,-.34),('footR',.42,-.34),('patL',-.42,.40),('patR',.42,.40)):
        e=empty(n_,r.root,(x,y,.24)); r[n_]=e; lathe([(.0005,-.24),(.17,-.24),(.175,-.12),(.14,.06),(.0005,.12)],p_,e,seg=18); [sph((.075*i,-.15,-.20),(.036,.04,.036),uni(LAINE),e,seg=8) for i in(-1,0,1)]
    lathe([(.0005,.18),(.60,.19),(.70,.27),(.70,.33),(.0005,.36)],uni('#c9b98a'),b,scale=(1,1.12,1),seg=30)
    lathe([(.70,.28),(.755,.33),(.73,.46),(.62,.72),(.42,.92),(.20,1.01),(.0005,1.03)],C,b,scale=(1,1.12,1),seg=30,wob=.05)
    torus((0,0,.335),.735,.055,C2,b,scale=(1,1.12,1),wob=.02)
    q_=random.Random(4)   # des plaques de pierre bombées
    for ring,(z,R_,n,s) in enumerate(((.60,.66,8,.20),(.88,.40,5,.17))):
        for i in range(n):
            a=2*pi*(i+.5*(ring==0))/n+pi/2
            if sin(a)<-.86 and ring==0: continue
            sph((R_*cos(a),R_*1.12*sin(a),z),(s,s*.93,s*.52),C2 if (i+ring)%2 else uni('#9c9184'),b,rot=(math.degrees(-sin(a)*(-1))*0+(58 if ring==0 else 30)*-sin(a)*1,(58 if ring==0 else 30)*cos(a),0),seg=14,wob=.02)
    # la porte ronde au-dessus du cou, sa lampe, la cheminée tordue, la mousse
    e=empty('porte',b,(0,-.70,.66),(-28,0,0)); lathe([(.0005,0),(.17,0),(.17,.05),(.0005,.06)],uni('#7d5a3c'),e,rot=(90,0,0),seg=22); torus((0,-.045,0),.178,.034,uni('#d9b27a'),e,rot=(90,0,0)); sph((.085,-.085,0),(.022,.02,.022),laiton(),e,seg=8)
    lathe([(.0005,0),(.055,0),(.055,.02),(.0005,.02)],mat('#ffc45a',emit=.9),e,loc=(-.03,-.05,.07),rot=(90,0,0),seg=14)
    tube([(.24,.18,.90),(.25,.18,1.10),(.31,.17,1.20),(.30,.16,1.34)],[.075,.07,.068,.078],uni('#8a5a44'),b); torus((.30,.16,1.34),.075,.026,uni('#6d4334'),b); [sph((.30+dx,.16,1.48+dz),(s_,s_,s_*.85),uni('#e9e2d6'),b,seg=12) for dx,dz,s_ in((.03,0,.075),(.11,.11,.10),(.05,.25,.07))]
    for x,y,z,s in((-.22,-.10,1.0,.13),(-.34,.02,.94,.11),(-.12,.10,1.04,.10),(.50,-.42,.62,.10),(-.58,.25,.62,.12)): sph((x,y,z),(s,s,s*.5),uni('#7f8f4e'),b,seg=12)
    # le cou et la tête
    h=empty('head',b,(0,-.98,.52)); r['head']=h; tube([(0,.45,-.14),(0,.22,-.16),(0,.05,-.02)],[.17,.155,.15],p_,h); [torus((0,.30-.10*i,-.155+.02*i*i),.155,.022,uni('#8d804c'),h,rot=(80+8*i,0,0)) for i in(0,1,2)]
    S=(0,0,.06,.25,.265,.225); sph((0,0,.06),S[3:],p_,h); sph((0,-.17,-.02),(.17,.15,.115),p_,h)
    faces(r,h,S,ball=uni('#f6efe0',.35),dx=.12,z=.135,rx=.07,rz=.08,mz=-.05,mw=.075,mcol=uni(O.ENCRE),nang=-18,bcol=uni('#7f8f4e'),bz=.115,bl=.085,bt=.036,lid=uni('#8d804c'),Sm=(0,-.17,-.02,.17,.155,.115))
    for s in(-1,1): torus((s*.095,-.335,.045),.062,.013,laiton(),h,rot=(78,0,0)); sph((s*.045,-.315,.02),(.012,.01,.012),uni('#6d6238'),h,seg=6)
    tube([(-.035,-.345,.05),(0,-.36,.062),(.035,-.345,.05)],.012,laiton(),h,res=2)
    barbe_=uni('#7f8f4e'); [tube([(x,-.20,-.12),(x*1.1,-.23,-.22),(x*.6,-.22,-.33+abs(x)*.9)],[.045,.05,.012],barbe_,h) for x in(-.09,-.03,.03,.09)]
    return r
def sage_taupe(**k):
    """elle sort de terre où elle veut, un seau sur la tête, une chandelle dessus, et ne voit rien à deux mètres"""
    r=rig('taupe',(0,0,0),0); b=r.body; P=uni('#5a5266'); P2=uni('#463f52'); N_=uni('#d99a78'); T=uni('#8a4b2c')
    lathe([(.0005,-.05),(.78,-.04),(.66,.12),(.50,.27),(.40,.31),(.30,.24),(.0005,.2)],T,b,seg=26,wob=.07)
    q_=random.Random(9)
    for i in range(15): a=i*.42+.1; R_=.60+.16*q_.random(); s=.05+.05*q_.random(); sph((R_*cos(a),R_*sin(a),.10+.10*(1-abs(R_-.6)*4)),(s*1.2,s,s),uni('#6d3a24' if i%2 else '#a05c36'),b,seg=9,wob=.02)
    lathe([(.30,.15),(.335,.30),(.315,.48),(.24,.62),(.0005,.68)],P,b,seg=26,wob=.01)
    torus((0,0,.60),.225,.062,uni('#c98a3f'),b,wob=.012); tube([(.10,-.22,.59),(.15,-.30,.48),(.14,-.33,.34)],[.05,.062,.05],uni('#c98a3f'),b); box((.14,-.335,.31),(.12,.05,.04),uni('#efe2c2'),b,bevel=.01)
    h=empty('head',b,(0,-.02,.86)); r['head']=h; S=(0,0,0,.31,.29,.275); sph((0,0,0),S[3:],P,h); sph((0,-.20,-.075),(.175,.20,.125),uni('#7b7086'),h); sph((0,-.40,-.045),(.072,.06,.058),N_,h,seg=18)
    for s in(-1,1): [tube([(s*.10,-.33,-.08+.03*i),(s*.25,-.37,-.06+.055*i)],[.008,.003],uni(LAINE),h,res=1) for i in(-1,0,1)]
    faces(r,h,S,ball=uni('#f6efe0',.35),dx=.135,z=.055,rx=.085,rz=.092,mz=-.13,mw=.06,mcol=uni(O.ENCRE),bcol=uni('#c9c0d0'),bz=.125,bl=.085,bt=.028,lid=P2,Sm=(0,-.20,-.075,.175,.205,.125))
    for s in(-1,1): torus((s*.138,-.335,.05),.118,.022,laiton(),h,rot=(84,0,s*13)); tube([(s*.25,-.30,.06),(s*.31,-.12,.07),(s*.31,.02,.05)],.014,laiton(),h,res=2)
    tube([(-.03,-.375,.06),(0,-.385,.075),(.03,-.375,.06)],.018,laiton(),h,res=2)
    # le seau retourné, sa anse et la chandelle
    e=empty('seau',h,(.02,.04,.15),(-10,7,0)); r['chapeau']=e; M=uni('#8996a6',.45); lathe([(.335,0),(.345,.02),(.29,.27),(.27,.30),(.0005,.30)],M,e,seg=28,smooth=False); [torus((0,0,z),R_,.016,uni('#6b7788',.45),e) for z,R_ in((.015,.34),(.17,.312))]
    tube([(-.335,0,.05),(-.33,-.20,-.0),(-.18,-.34,.02),(0,-.385,.03),(.18,-.34,.02),(.33,-.20,-.0),(.335,0,.05)],.012,uni('#6b7788',.45),e,res=2,rot=(18,0,0)) if 0 else None
    lathe([(.0005,0),(.055,0),(.052,.13),(.03,.15),(.0005,.15)],uni(LAINE),e,loc=(-.04,0,.30),seg=14); [sph((-.04+.05*cos(a),.05*sin(a),.31+.03*i),(.022,.022,.035),uni(LAINE),e,seg=8) for i,a in enumerate((-1.2,.4,-2.4))]
    lathe([(.0005,0),(.9,.25),(.7,.5),(.0005,1.)],mat('#ffb83a',emit=1.2),e,loc=(-.04,0,.45),scale=(.036,.036,.13),seg=10)
    for n_,s in(('handL',-1),('handR',1)):   # de grosses mains de terrassier, posées sur le bord du trou
        e=empty(n_,b,(s*.27,-.02,.50)); r[n_]=e; tube([(0,0,0),(s*.13,-.12,-.05),(s*.17,-.30,-.13)],[.10,.10,.09],P,e); sph((s*.18,-.37,-.155),(.135,.12,.075),N_,e)
        for i in range(4): sph((s*.18+(i-1.5)*.068,-.47,-.175),(.034,.065,.034),uni(LAINE),e,seg=10)
    return r
FEUILLE='#4f8f4a'; FEUILLE2='#3a7040'; TETE='#7fae5a'; ROUX='#d9843a'
def feuille(p,L=.5,n=7,loc=(0,0,0),rot_=(0,0,0),c=FEUILLE,ouv=128):
    """une grande feuille en éventail, dressée vers +Z, face vers -Y : n doigts dentelés, celui du milieu le plus long, chacun sa nervure"""
    e=empty('feuille',p,loc,rot_)
    for i in range(n):
        k=i-(n-1)/2; q=abs(k)/((n-1)/2); l=L*(1-.52*q**1.5); w=l*.135; f=empty('doigt',e,(0,.012*abs(k),0),(6*abs(k),k*ouv/(n-1)*1.0,0)); D_=5
        bordd=[(w*.16,0)]
        for j in range(D_): z=(.16+.70*j/D_)*l; g=w*sin(pi*min(1,.22+.66*(j+.5)/D_))**.8; bordd+=[(g*1.16,z+l*.105),(g*.80,z+l*.115)]
        pts=bordd+[(0,l)]+[(-x,z) for x,z in reversed(bordd)]; poly(pts,.026,uni(c if i%2 else FEUILLE2 if c==FEUILLE else c),f,bevel=.008)
        tube([(0,-.016,0),(0,-.018,l*.55),(0,-.014,l*.86)],[.011,.009,.003],uni('#a9c982'),f,res=1)
    return e
LANGUE=((0,-.17,.050),(0,-.30,.062),(.004,-.372,.030),(.020,-.392,-.045),(.045,-.385,-.125),(.066,-.378,-.190))
def langue_(p,m,P=LANGUE,W=.098,E=.026):
    """une seule pièce qui sort de la bouche, passe la lèvre et pend de travers : bords parallèles, bout rond, à peine creusée au milieu, aucun trait"""
    from tenues import courbe
    n,N=26,28; A,_=courbe(P,[1]*len(P),n); v=[];f=[]
    for i in range(n):
        t=i/(n-1); d=(A[min(i+1,n-1)]-A[max(i-1,0)]).normalized(); nor=Vector((1,0,0)).cross(d).normalized(); nor=nor if nor.y<0 or nor.z>.3 else -nor; lat=d.cross(nor).normalized()
        k=math.sqrt(max(.0009,1-max(0,(t-.72)/.28)**2)); w=W*(.88+.16*sin(pi*min(1,t*1.15)))*k; e=E*(.35+.65*k)
        for j in range(N):
            b=2*pi*j/N; x,y=cos(b),sin(b); c=-.011*math.exp(-(x*2.6)**2)*(1-t)**.6*(y>0); v.append(tuple(A[i]+lat*(w*x)+nor*(e*y*(1-.25*abs(x)**3)+c*y)))
    for i in range(n-1):
        for j in range(N): a=i*N+j; c=i*N+(j+1)%N; f.append((a,c,c+N,a+N))
    f+=[tuple(reversed(range(N))),tuple(range((n-1)*N,n*N))]; return link(mesh(v,f),m,p)
def grimace(r,h,S,k,peau,poil,encre_,langue):
    """un sourire d'une oreille à l'autre, la langue sortie, les yeux plissés par les joues ; « content » : les yeux fermés"""
    from faces import disc,oval,line,brow
    p=empty('visage_'+k,h); r['visage_'+k]=p; q=lambda x,z,o=0.: (x,surf(S,x,z,o),z)
    W=.232; haut=lambda x:.135+.055*(x/W)**2; bas=lambda x:.19-.225*(1-(x/W)**2)**.62
    n=14; X=[W*(-1+2*i/n) for i in range(n+1)]; disc(S,[(x,haut(x)) for x in X]+[(x,bas(x)) for x in reversed(X[1:-1])],uni('#4a1f2a'),p,off=.004,bulge=.004)
    for i in range(6): x=(i-2.5)*.062; box(q(x,haut(x)-.017,.016),(.056,.02,.036),uni(LAINE,.4),p,bevel=.008)
    tube([q(x,haut(x),.012) for x in X],[.012]*len(X),peau,p,res=2); tube([q(x,bas(x),.012) for x in X],[.016]*len(X),peau,p,res=2)
    for s in(-1,1):
        sph(q(s*.225,.225,-.012),(.070,.052,.056),peau,p,seg=16)          # la joue remonte
        x=s*.128; z=.355
        if k=='neutre': disc(S,oval(x,z,.074,.050,cut=(.020,-s*.12),low=(-.024,s*.10)),uni('#f6efe0',.35),p,off=.010); disc(S,oval(x-s*.008,z-.002,.024,.022,14),encre_,p,off=.020,bulge=.004); line(S,[(x-.080,z+.004+s*.006),(x-.02,z+.027),(x+.03,z+.027),(x+.080,z+.004-s*.006)],.013,uni('#6f9f50'),p,.016)
        else: line(S,[(x-.075,z-.018),(x-.03,z+.022),(x+.03,z+.022),(x+.075,z-.018)],.014,encre_,p,.014)
        brow(S,s,.128,.427,.085,.024,poil,p,-12 if s<0 else 4,curve=.018)
def sage_plant(**k):
    """un vieux plant de cannabis qui a poussé dans une botte de cow-boy ; il se déplace en sautillant et ne se presse jamais"""
    r=rig('plant',(0,0,0),0); b=r.body; V_=uni(TETE); V2=uni('#6a9a4e'); T=uni('#5f8a48'); B=uni('#8a4f2e'); B2=uni('#5a3322'); P_=uni(ROUX)
    # la botte
    lathe([(.0005,.05),(.235,.06),(.25,.16),(.235,.30),(.27,.46),(.30,.53),(.255,.53),(.23,.45),(.0005,.43)],B,b,loc=(0,.08,0),seg=26); sph((0,-.19,.145),(.20,.29,.135),B,b); tube([(-.02,-.02,.30),(0,-.13,.25),(.02,-.27,.20)],[.13,.13,.09],B,b)
    lathe([(.0005,0),(.215,0),(.215,.05),(.0005,.05)],B2,b,loc=(0,-.17,0),scale=(1,1.42,1),seg=26); box((0,.20,.045),(.32,.18,.09),B2,b,bevel=.03); torus((0,.08,.525),.275,.034,B2,b)
    for s in(-1,1): tube([(s*.262,.06,.24),(s*.285,.02,.34),(s*.272,.08,.44),(s*.255,.14,.34),(s*.262,.06,.24)],.011,uni('#e0b065'),b,res=1); torus((s*.29,.08,.545),.05,.018,B2,b,rot=(0,90,0))
    O.etoile(b,.075,uni('#f0bd45',.35),(0,.345,.14),(0,0,0),.022); lathe([(.0005,0),(.24,0),(.0005,.05)],uni('#4a2c20'),b,loc=(0,.08,.47),seg=18)
    # la tige et une petite couverture nouée
    tube([(0,.08,.44),(.015,.06,.62),(0,.02,.86)],[.10,.088,.10],T,b)
    def couv(u,v): a=2*pi*u; R_=.115+.17*v**.8; return (R_*1.12*cos(a),.05+R_*sin(a),.80-.19*v-.045*v*max(0,-sin(a))-(.035*(.5+.5*cos(a*16)) if v==1 else 0))
    surface(couv,64,5,uni('#8a4a3a'),b,th=.032); surface(lambda u,v:tuple(c*m_ if i<2 else c+.012 for i,(c,m_) in enumerate(zip(couv(u,.42+.2*v),(1.07,1.07,1)))),48,2,uni('#efe2c2'),b,th=.02)
    # la tête : une grosse tête de fleur, des écailles rondes qui se chevauchent, plus fine en haut
    h=empty('head',b,(0,.02,.84)); r['head']=h; S=(0,0,.27,.285,.275,.29); lathe([(.0005,-.02),(.17,0),(.275,.14),(.29,.28),(.25,.43),(.17,.57),(.085,.68),(.0005,.75)],V_,h,seg=26); sph(S[:3],S[3:],V_,h)
    for j,(z,R_,n,s_) in enumerate(((.06,.235,9,.10),(.20,.275,9,.105),(.35,.262,9,.10),(.48,.205,8,.088),(.58,.145,6,.075),(.66,.08,5,.058),(.73,.02,3,.045))):
        for i in range(n):
            a=2*pi*(i+.5*(j%2))/n+pi/2
            if sin(a)<-.30 and .0<z<.5: continue                       # la place du visage
            sph((R_*cos(a),R_*sin(a),z),(s_,s_*.62,s_*1.25),V2 if (i+j)%3==0 else V_,h,rot=(-16*1,0,math.degrees(a)+90),seg=12)
    F_=uni('#8dbb66'); O_=uni(O.ENCRE); LG=uni('#d8504f',.5); S=(0,-.01,.25,.315,.30,.33); sph(S[:3],S[3:],F_,h)   # le visage, plus clair que les écailles
    faces(r,h,S,ball=uni('#f6efe0',.35),dx=.125,z=.36,rx=.066,rz=.066,mz=.08,mw=.12,mcol=O_,tongue=LG,teeth=uni(LAINE),bcol=P_,bz=.085,bl=.085,bt=.026,lid=uni('#6f9f50'),exprs=('attaque','touche','mort','peur'))
    for k_ in('neutre','content'): grimace(r,h,S,k_,F_,P_,O_,LG)
    # le gros nez, un clou d'un côté, un anneau de l'autre ; la petite moustache rousse
    N_=uni('#7dac58'); sph((0,-.325,.262),(.082,.075,.062),N_,h,seg=20); [sph((s*.078,-.30,.245),(.052,.052,.044),N_,h,seg=16) for s in(-1,1)]
    sph((.112,-.335,.258),(.014,.012,.014),uni('#e8e2d6',.3),h,seg=10); torus((-.118,-.325,.232),.032,.0085,uni('#f0bd45',.35),h,rot=(90,0,-38))
    for s in(-1,1): tube([(s*.014,surf(S,.014,.188,.012),.188),(s*.09,surf(S,.09,.196,.014),.196),(s*.165,surf(S,.165,.178,.008),.178)],[.010,.016,.005],P_,h,res=3)
    # la casquette ; le bout de la fleur dépasse par le trou
    e=empty('casquette',h,(0,.035,.50),(-20,0,5)); r['chapeau']=e; C_=uni('#3c3a4a'); lathe([(.292,-.03),(.298,.03),(.27,.12),(.20,.185),(.11,.21),(.0005,.21)],C_,e,seg=28); torus((0,0,-.02),.292,.018,uni('#2c2a38'),e)
    surface(lambda u,v:((.285+.0*v)*cos(-pi/2+(u-.5)*2.1)*(1+.05*v),-.10-(.19+.20*v)*cos((u-.5)*2.1),-.015+.075*v-.05*(2*u-1)**2),18,6,C_,e,th=.026,ferme=False)
    # les grandes feuilles : une collerette derrière la tête
    for n_,L_,P_l,R_l,o_ in(('feuille_haut',.86,(0,.21,.38),(-8,0,0),118),('feuille_g',.74,(-.15,.17,.20),(-10,-68,0),112),('feuille_d',.74,(.15,.17,.20),(-10,68,0),112)): e=empty(n_,h,P_l); r[n_]=e; feuille(e,L_,7,(0,0,0),R_l,ouv=o_)
    g_=empty('langue',h,(0,-.17,.050)); r['langue']=g_; langue_(g_,LG,[(x,y+.17,z-.05) for x,y,z in LANGUE])   # à part : le jeu la cache et dessine la sienne, molle (ArcSageCore.h)
    # ce qu'il a dans la bouche : un morceau à part (« joint »), facile à remplacer ; sa fumée aussi (« fumee »)
    j=empty('joint',h,(-.165,-.262,.112),(74,0,-34)); r['joint']=j; lathe([(.0005,-.05),(.017,-.05),(.021,.06),(.034,.24),(.036,.30),(.0005,.30)],uni(LAINE),j,seg=14); torus((0,0,.045),.021,.006,uni('#d9b27a'),j); lathe([(.0005,.0),(.035,.0),(.029,.028),(.0005,.036)],mat('#ff7a2a',emit=1.1),j,loc=(0,0,.298),seg=12)
    f=empty('fumee',j,(0,0,.34)); f.rotation_euler=(math.radians(-74),0,0); r['fumee']=f
    for x,z,s_ in((-.01,.045,.026),(-.045,.115,.036),(-.02,.205,.046),(-.075,.30,.058)): sph((x,0,z),(s_,s_*.8,s_*.9),uni('#e9e2d6'),f,seg=12)
    h.scale=(1.22,)*3; h.rotation_euler=(math.radians(-12),0,0)
    # les bras : deux tiges, une feuille pour main ; la droite tient un bâton
    for n_,s,P in(('handL',-1,[(0,0,0),(-.17,-.05,-.05),(-.27,-.13,.04)]),('handR',1,[(0,0,0),(.17,-.06,-.07),(.29,-.18,-.04)])):
        e=empty(n_,b,(s*.10,.02,.70)); r[n_]=e; tube(P,[.05,.045,.042],T,e,res=4); q_=P[-1]
        feuille(e,.27,5,q_,(-14,-28,0) if s<0 else (18,30,0),TETE,150)
        if s>0: w=empty('weapon',e,(.30,-.215,-.02),(0,4,0)); r['weapon']=w; tube([(0,0,-.66),(.012,0,-.2),(-.012,0,.25),(.0,0,.56),(.06,0,.66),(.13,0,.62)],[.026,.03,.028,.03,.028,.02],uni('#8a5a38'),w,res=3); tube([(.11,0,.62),(.115,0,.54)],.008,uni(LAINE),w,res=1); lathe([(.0005,-.05),(.045,-.045),(.055,.0),(.03,.045),(.0005,.05)],mat('#ffc45a',emit=.8),w,loc=(.115,0,.485),seg=12)
    return r
# ---------------------------------------------------------------- le visage de pierre, les socles et les trois objets
def oeil(p,s=1.):
    e=empty('oeil',p,scale=s); sph((0,0,0),(.42,.20,.27),uni(LAINE,.5),e); lathe([(.0005,0),(.17,.0),(.155,.05),(.0005,.075)],uni('#3f8f86',.4),e,loc=(0,-.165,0),rot=(90,0,0),seg=22); sph((0,-.235,0),(.075,.03,.085),uni(O.ENCRE),e,seg=14); sph((.05,-.262,.045),(.022,.012,.024),uni(LAINE),e,seg=8)
    tube([(-.44,-.02,-.02),(-.24,-.10,.21),(0,-.12,.285),(.24,-.10,.21),(.44,-.02,-.02)],[.045,.07,.08,.07,.045],uni(PIERRE2),e); tube([(-.44,-.02,-.02),(-.22,-.10,-.20),(0,-.12,-.265),(.22,-.10,-.20),(.44,-.02,-.02)],[.04,.05,.055,.05,.04],uni(PIERRE2),e); return e
def oreille(p,s=1.):
    e=empty('oreille',p,scale=s); c_=uni('#d99a62'); lathe([(.0005,-.08),(.24,-.07),(.27,0),(.22,.05),(.0005,.06)],c_,e,rot=(90,0,0),scale=(1,1.35,1),seg=24)
    tube([(-.02,-.05,-.33),(.17,-.09,-.20),(.24,-.10,.08),(.13,-.11,.32),(-.08,-.10,.33),(-.18,-.08,.18)],[.07,.06,.065,.07,.06,.035],c_,e); tube([(.08,-.09,-.10),(.11,-.10,.08),(.03,-.10,.19),(-.05,-.09,.10),(-.02,-.09,-.04)],[.03,.04,.04,.035,.02],uni(PIERRE2),e); sph((-.04,-.06,-.34),(.10,.08,.10),c_,e,seg=14); return e
def bouche(p,s=1.):
    e=empty('bouche',p,scale=s); c_=uni('#a4483a'); lathe([(.0005,0),(.38,0),(.36,.05),(.0005,.06)],uni('#2b1a20'),e,rot=(90,0,0),scale=(1,.5,1),seg=26)
    for i in range(4): box(((i-1.5)*.13,-.09,.085),(.115,.06,.11),uni(LAINE,.4),e,bevel=.02) if i!=2 else None
    tube([(-.44,0,.03),(-.22,-.07,.20),(0,-.09,.155),(.22,-.07,.20),(.44,0,.03)],[.035,.075,.07,.075,.035],c_,e); tube([(-.44,0,.03),(-.22,-.08,-.17),(0,-.10,-.215),(.22,-.08,-.17),(.44,0,.03)],[.035,.075,.09,.075,.035],c_,e); return e
OBJ={'oeil':oeil,'oreille':oreille,'bouche':bouche}
def objet(n):
    def g(): r=base(n); e=empty('t',r.body,(0,0,.42)); OBJ[n](e); return r
    return g
def moitie(n,k):
    """une des deux moitiés, k : -1 ou 1. Coupée un peu de travers, à la même place que l'objet entier : les deux se rejoignent exactement."""
    def g():
        import bmesh
        r=base(n); e=empty('t',r.body,(0,0,.42)); OBJ[n](e); bpy.context.view_layer.update(); dg=bpy.context.evaluated_depsgraph_get()
        for o in [o for o in e.children_recursive if o.type=='MESH']:
            ev=o.evaluated_get(dg); me=bpy.data.meshes.new_from_object(ev,preserve_all_data_layers=True,depsgraph=dg); M=o.matrix_world; I_=M.inverted()
            bm=bmesh.new(); bm.from_mesh(me); co=I_@Vector((.02,0,.42)); no=(M.to_3x3().transposed()@Vector((k,0,k*.30))).normalized()
            q=bmesh.ops.bisect_plane(bm,geom=bm.verts[:]+bm.edges[:]+bm.faces[:],plane_co=co,plane_no=no,clear_inner=True)
            bmesh.ops.holes_fill(bm,edges=[x for x in q['geom_cut'] if isinstance(x,bmesh.types.BMEdge)]); 
            if not bm.faces: bm.free(); bpy.data.objects.remove(o); continue
            bm.to_mesh(me); bm.free(); o.modifiers.clear(); o.data=me
        return r
    return g
def socle(n=None,plein=False):
    """1,1 m : une colonne trapue ; au-dessus, un creux qui a la forme de ce qu'il attend"""
    def g():
        r=base('socle'); b=r.body; lathe([(.0005,0),(.56,0),(.55,.10),(.44,.17),(.36,.30),(.35,.70),(.44,.84),(.52,.90),(.52,1.02),(.0005,1.02)],uni(PIERRE3),b,seg=20,wob=.03,smooth=False); torus((0,0,.17),.44,.05,uni(PIERRE2),b); torus((0,0,.80),.42,.045,uni(PIERRE2),b)
        lathe([(.0005,0),(.36,0),(.35,.02),(.0005,.02)],uni('#5a2f22'),b,loc=(0,0,1.012),scale=(1,.62,1),seg=22)
        if n: e=empty('g',b,(0,-.375,.50),(0,0,0),.42); OBJ[n](e); [colorie_(e) if not plein else None]
        if plein: e=empty('o',b,(0,0,1.36)); OBJ[n](e)
        return r
    def colorie_(e):
        for o in e.children_recursive:
            if o.type=='MESH': o.data.materials[0]=uni(PIERRE2)
    return g
def visage(complet=False):
    """la falaise a un visage, 7 m de haut. Fermé : deux orbites, une bouche murée. Complet : il ouvre la bouche, et c'est la porte."""
    def g():
        r=base('visage'); b=r.body; c1,c2,c3=uni(PIERRE),uni(PIERRE2),uni(PIERRE3); q_=random.Random(6)
        lathe([(4.1,-.3),(4.2,.4),(3.75,1.6),(3.8,2.6),(3.45,3.9),(3.5,4.9),(3.0,5.9),(3.15,6.5),(2.4,7.1),(.0005,7.2)],c1,b,loc=(0,2.6,0),scale=(1,.74,1),seg=34,wob=.35)
        for z,R_,t in((1.1,3.95,.22),(3.1,3.62,.17),(5.3,3.3,.2),(6.75,2.95,.3)): torus((0,2.6,z),R_,t,c3 if z in(3.1,6.75) else c2,b,scale=(1,.74,1),wob=.12)
        for x,y,s in((-3.9,.2,1.1),(3.8,.0,1.25),(-4.9,1.4,.8),(4.9,1.6,.9)): sph((x,y,s*.35),(s,s*.85,s*.8),c2 if x<0 else c1,b,wob=.25,seg=18)
        sph((0,-.55,3.35),(.58,.72,.72),c3,b,wob=.08); sph((0,-.40,4.1),(.34,.45,.75),c3,b,wob=.05)      # le nez
        tube([(-2.1,-.15,5.35),(-1.2,-.62,5.62),(-.25,-.55,5.25)],[.22,.34,.26],c2,b,wob=.05); tube([(2.1,-.15,5.45),(1.2,-.62,5.75),(.25,-.55,5.35)],[.22,.34,.26],c2,b,wob=.05)
        for s in(-1,1):
            if complet or s<0:                                                                          # un œil est encore là, fermé, l'autre manque
                if complet: e=empty('y',b,(s*1.22,-.25,4.62),(0,0,s*10),1.55); oeil(e)
                else: sph((s*1.22,-.05,4.6),(.62,.40,.42),c3,b,wob=.03); tube([(s*1.22-.6,-.36,4.62),(s*1.22,-.56,4.42),(s*1.22+.6,-.36,4.62)],[.05,.08,.05],c2,b)
            else: sph((s*1.22,.0,4.6),(.66,.30,.44),uni('#3a1d1a'),b); torus((s*1.22,-.22,4.6),.60,.13,c2,b,rot=(90,0,0),scale=(1.05,.72,1),wob=.04)
        for s in(-1,1):
            if complet or s>0: e=empty('o',b,(s*3.35,.75,3.9),(0,0,s*38),1.9); oreille(e); e.scale=(1.9*s,1.9,1.9)
            else: sph((s*3.2,.7,3.9),(.42,.42,.62),uni('#3a1d1a'),b,rot=(0,0,30))
        # la bouche : 2,3 m de haut
        n=20; box((0,-.18,1.05),(2.3,.5,2.2),uni('#1b1218'),b,bevel=.5)
        tube([(-1.45,-.35,-.05),(-1.42,-.52,1.2),(-.85,-.72,2.18),(0,-.78,2.05),(.85,-.72,2.18),(1.42,-.52,1.2),(1.45,-.35,-.05)],[.26,.27,.33,.29,.33,.27,.26],uni('#a4483a') if complet else c2,b,wob=.05)
        if complet:
            for i in range(4): box(((i-1.5)*.47,-.55,1.80-.03*abs(i-1.5)),(.42,.22,.42),uni(LAINE,.5),b,bevel=.07) if i!=2 else None
            lathe([(.0005,0),(.72,0),(.70,.06),(.0005,.08)],uni('#c9685a'),b,loc=(0,-1.45,-.02),scale=(1.15,1.7,1),seg=22); tube([(0,-.6,.06),(0,-1.5,.075),(0,-2.3,.05)],[.05,.05,.02],uni('#a4483a'),b,res=2)
        else:
            for x,z,s in((-.75,.38,.55),(.15,.42,.6),(.85,.33,.5),(-.45,1.1,.52),(.45,1.12,.55),(0,1.68,.42),(-.85,1.0,.3)): sph((x,-.52,z),(s,s*.6,s*.8),(c1,c2,c3)[int(s*100)%3],b,wob=.12,seg=14)
        return r
    return g
def antre():
    """dans la tête : 11 m sur 7 ; les yeux font deux fenêtres, le nez dépasse à l'intérieur, on entre par la bouche (devant, sans mur)"""
    r=base('antre'); b=r.body; c1,c2,c3=uni(PIERRE),uni(PIERRE2),uni(PIERRE3); W,P_,Hh=5.6,7.,3.5
    lathe([(.0005,-.2),(1.,-.2),(1.,.0),(.0005,.0)],uni('#8f5236'),b,loc=(0,P_*.45,0),scale=(W+.2,P_*.62,1),seg=40,smooth=False)
    def mur(u,v): a=pi*(-.10+1.2*u); q=1-.10*v**2; return (W*cos(a)*q,1.2+(P_-1.2)*max(-.15,sin(a))*q,Hh*v*(.55+.45*max(0,sin(a))**.6))
    surface(mur,48,9,c1,b,th=.35,ferme=False,wob=.16)
    for v in(.33,.99): pts=[mur(i/16,v) for i in range(17)]; tube([(x*.98,y*.985,z) for x,y,z in pts],.17 if v<.9 else .24,c2 if v<.9 else c3,b,res=3,wob=.08)
    for s in(-1,1):   # les yeux, vus de l'intérieur
        e=empty('f',b,(s*1.75,6.12,2.15),(0,0,-s*14)); lathe([(.0005,0),(.62,0),(.62,.05),(.0005,.06)],mat('#ffd08a',emit=.85),e,rot=(90,0,0),scale=(1.15,.72,1),seg=26); lathe([(.0005,0),(.24,0),(.0005,.03)],uni('#3f8f86'),e,loc=(0,-.08,0),rot=(90,0,0),seg=18); torus((0,-.05,0),.64,.12,c2,e,rot=(90,0,0),scale=(1.15,.74,1),wob=.03)
    sph((0,6.2,1.75),(.42,.5,.62),c3,b,wob=.06); sph((0,6.3,2.4),(.24,.4,.5),c3,b)
    # la langue sert de tapis
    lathe([(.0005,0),(1.,0),(.98,.05),(.0005,.06)],uni('#c9685a'),b,loc=(0,1.9,.0),scale=(1.15,2.3,1),seg=30); tube([(0,-.2,.07),(0,2.,.075),(0,3.7,.06)],[.06,.06,.02],uni('#a4483a'),b,res=2)
    return r
H_={'sage_plant':2.5,'sage_cactus':2.15,'sage_tortue':1.75,'sage_taupe':1.72}
TOUT={'sage_plant':(sage_plant,11000),'sage_cactus':(sage_cactus,7900),'sage_tortue':(sage_tortue,9000),'sage_taupe':(sage_taupe,7900),'sage_visage':(visage(),9000),'sage_visage_ouvert':(visage(True),12000),
 **{'sage_'+n:(objet(n),2200) for n in OBJ},**{'sage_%s_%d'%(n,i+1):(moitie(n,(-1,1)[i]),1300) for n in OBJ for i in(0,1)},**{'sage_socle_'+n:(socle(n),2600) for n in OBJ},**{'sage_socle_%s_plein'%n:(socle(n,True),4200) for n in OBJ},'sage_socle':(socle(),1500),'sage_antre':(antre,8000)}
def manifeste():
    """inscrit dans Art/manifest.json tous les modèles du sage déjà exportés (lus dans les .glb), puis il faut lancer Art/generer_pivots.py : sans cela, le jeu ne les voit pas"""
    import json,struct
    art=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..'); p=os.path.join(art,'manifest.json'); m=json.load(open(p,encoding='utf-8')); neuf={}
    for n in TOUT:
        d='personnages' if n in H_ else 'decor'; f=os.path.join(art,d,n+'.glb')
        if not os.path.exists(f): continue
        with open(f,'rb') as q: q.read(12); g=json.loads(q.read(struct.unpack('<II',q.read(8))[0]))
        N=g['nodes']; par={c:i for i,x in enumerate(N) for c in x.get('children',[])}; O_=[]; bas=[1e9]; haut=[-1e9]
        for i,x in enumerate(N):
            loc=lambda k:(lambda t:(t[0],-t[2],t[1]))(N[k].get('translation',(0,0,0))); w=[0,0,0]; k=i
            while k is not None: w=[a+b for a,b in zip(w,loc(k))]; k=par.get(k)
            a=g['meshes'][x['mesh']]['primitives'][0] if 'mesh' in x else None; vis=not x['name'].startswith('visage') or x['name']=='visage_neutre'
            if a: ac=g['accessors'][a['attributes']['POSITION']]; bas.append(w[2]+ac['min'][1]); haut.append(w[2]+ac['max'][1])
            r4=lambda v:[round(c,4)+0. for c in v]; O_.append({'nom':x['name'],'parent':N[par[i]]['name'] if i in par else None,'pivot_parent_m':r4(loc(i)),'pivot_monde_m':r4(w),'triangles':g['accessors'][a['indices']]['count']//3 if a else 0,'visible_au_depart':vis})
        neuf[f'{d}/{n}.glb']={'fichier':f'{d}/{n}.glb','triangles_affiches':sum(o['triangles'] for o in O_ if o['visible_au_depart']),'hauteur_totale_m':round(max(haut)-min(bas),2),'objets':O_}
    m['fichiers']=[neuf.pop(x['fichier'],x) for x in m['fichiers']]+list(neuf.values()); json.dump(m,open(p,'w',encoding='utf-8'),ensure_ascii=False,indent=1); print('manifeste',len(m['fichiers']))
if __name__=='__main__':
    import export_ue as X
    for n in sys.argv[1].split(',') if len(sys.argv)>1 else TOUT:
        f,t=TOUT[n]; X.TACHE=5.5; X.MARBRURE=0.; e=X.export(n,f,H_.get(n),t,'personnages' if n in H_ else 'decor'); print('OK',n,e['triangles_affiches'],e['hauteur_totale_m'],flush=True)
    manifeste()
