"""Les intérieurs du village western : ce qui donne à chaque bâtiment son métier. Mêmes conventions que village.py (façade vers -Y, dos d'un meuble mural à y=0).
Style « BD avec empreintes » : une couleur unie par morceau, des formes rondes et épaisses, pas de détail gravé.
Export : python3 interieurs.py [nom1,nom2]"""
from village import *
import village
def bo(p,loc,s,c,b=.03,rot=(0,0,0),r=.8): return box(loc,s,mat(c,r),p,bevel=min(b,min(s)*.45),rot=rot)
def tu(p,P,r,c,res=1): return tube(P,r,mat(c,.7),p,res=res)
def bou(p,loc,s,c,seg=12): return sph(loc,s if hasattr(s,'__len__') else (s,)*3,mat(c,.8),p,seg=seg)
def cy(p,loc,r0,r1,h,c,seg=14,**k): return cyl(loc,r0,r1,h,mat(c,.75),p,seg=seg,**k)
def etoile_(p,loc,r,c,rot=(0,0,0),ep=.06):
    P=[((r if i%2==0 else r*.45)*cos(pi/2+i*pi/5),(r if i%2==0 else r*.45)*sin(pi/2+i*pi/5)) for i in range(10)]; poly(P,ep,mat(c,.45),p,loc=loc,rot=rot,bevel=.015)
    for i in range(5): a=pi/2+i*2*pi/5; bou(p,(loc[0]+r*cos(a),loc[1],loc[2]+r*sin(a)),(r*.13,ep*.8,r*.13),c,8) if rot==(0,0,0) else None
def noeud(r,n,p,loc=(0,0,0)): e=empty(n,p,loc); r[n]=e; return e
BOIS='#7a4f35'; BOIS2='#5c3a29'; BOIS3='#96683f'; ENCRE_='#33262c'; OR_='#d0a044'; FER='#4c5058'; PAPIER='#d9c9a0'; ROUGE='#94403a'; VERT='#4f6a55'; VIOLET='#54426a'; BLEU='#48667a'; OCRE='#b98a3e'; CREME_='#c9b48a'
# ---------------------------------------------------------------- MURS : chaque bâtiment a le sien
MURS={'saloon':('#8a3b36','#9b4a40',BOIS2),'sherif':('#6f8078','#7d8e84',BOIS),'pompes':('#4a3d5e','#57486c','#34283c'),'banque':('#4f6e5c','#5c7c68','#c2a878'),'magasin':('#c19a55','#cda866','#6d4a38')}
def mur_(k,kind=''):
    """3 m de cloison : un soubassement de bois, une tenture à larges raies"""
    r=base('mur'); b=r.body; c1,c2,s=MURS[k]; H_=3.3; ouv={'':None,'fenetre':(.62,1.25,2.55),'porte':(.88,0,2.45)}[kind]
    for i in range(6):
        x=-1.25+.5*i; c=(c1,c2)[i%2]; w=.5
        if ouv and abs(x)<ouv[0]+.2:
            a=max(-ouv[0],x-.25) if x>0 else x-.25; a=x-.25; d=x+.25; morceaux=[(a,min(d,-ouv[0])),(max(a,ouv[0]),d)]
            for u,v in morceaux:
                if v-u>.02: bo(b,((u+v)/2,.12,2.2),(v-u,.08,2.2),c,0)
            u,v=max(a,-ouv[0]),min(d,ouv[0])
            if v-u>.02: bo(b,((u+v)/2,.12,(ouv[2]+H_)/2),(v-u,.08,H_-ouv[2]),c,0); (bo(b,((u+v)/2,.12,1.18),(v-u,.08,.16),c,0) if kind=='fenetre' else None)
        else: bo(b,(x,.12,2.2),(w,.08,2.2),c,0)
    for x0,x1 in(((-1.5,-.9),(.9,1.5)) if kind=='porte' else ((-1.5,0),(0,1.5))):
        m=(x0+x1)/2; l=x1-x0; bo(b,(m,.1,.55),(l,.1,1.1),s,0); bo(b,(m,.04,.56),(l*.8,.06,.62),teinte(s,1.22),.03); bo(b,(m,.0,1.13),(l,.18,.13),teinte(s,1.35),.03); bo(b,(m,.02,.1),(l,.15,.2),teinte(s,.75),.02)
    bo(b,(0,.04,H_),(3.,.24,.18),teinte(s,1.35),.03)
    if kind=='fenetre':
        box((0,.2,1.9),(1.24,.03,1.3),lueur('#ffc47a',.95),b,bevel=0)
        for t in(-1,1): bo(b,(t*.64,0,1.9),(.13,.2,1.5),CREME_); poly([(t*.62,2.56),(t*.62,1.25),(t*.42,1.7),(t*.1,2.56)],.05,mat(teinte(c1,.8),.95),b,loc=(0,-.06,0),bevel=0)
        for z in(1.2,2.6): bo(b,(0,0,z),(1.5,.24,.13),CREME_)
        bo(b,(0,.08,1.9),(.07,.07,1.3),CREME_); bo(b,(0,.08,1.95),(1.2,.07,.07),CREME_); tu(b,[(-.8,-.1,2.72),(.8,-.1,2.72)],.03,OR_)
    if kind=='porte':
        for t in(-1,1): bo(b,(t*.92,.0,1.25),(.18,.28,2.5),CREME_)
        bo(b,(0,.0,2.56),(2.05,.28,.2),CREME_); box((0,.35,1.22),(1.75,.04,2.45),lueur('#ffcf8a',.9),b,bevel=0)
    return r
def carrelage():
    """un carreau sur deux, 4 m sur 3,8"""
    r=base('carrelage'); b=r.body
    for i in range(4):
        for j in range(4): bo(b,(-1.5+i,-1.425+.95*j,-.025),(.985,.935,.05),('#a89778','#54685e')[(i+j)%2],0)
    return r
def tapis_(c,c2,rond=False):
    r=base('tapis'); b=r.body
    if rond: [lathe([(.0005,z),(R_,z),(R_,z+.012),(.0005,z+.012)],mat(cc,.95),b,seg=32) for R_,z,cc in((1.9,.0,c2),(1.7,.012,c),(1.15,.024,c2),(1.0,.036,c))]; etoile_(b,(0,0,.055),.62,c2,(-90,0,0),.012); return r
    for l,w,z,cc in((4.2,2.8,.006,c2),(3.9,2.5,.016,c),(3.3,1.9,.026,c2),(3.12,1.72,.036,c)): bo(b,(0,0,z),(l,w,.012),cc,0)
    for x in(-.95,0,.95): bo(b,(x,0,.046),(.55,.55,.012),c2,0,(0,0,45)); bo(b,(x,0,.054),(.3,.3,.012),c,0,(0,0,45))
    for s in(-1,1): [bo(b,(s*2.17,-1.25+.28*i,.006),(.14,.1,.012),CREME_,0) for i in range(10)]
    return r
# ---------------------------------------------------------------- LE SHÉRIF
def cellule_():
    """6,3 m de cellule, 2,5 m de profondeur ; un passage de 1,3 m au milieu attend sa grille (western_grille)"""
    r=base('cellule'); b=r.body; y=-2.5; bar=lambda x,yy: cy(b,(x,yy,.05),.045,.045,2.75,FER,8)
    bo(b,(0,-1.25,.012),(6.2,2.45,.024),'#5d5f66',0)
    for z in(.07,2.82): [bo(b,(s*1.9,y,z),(2.5,.13,.14),FER) for s in(-1,1)]; bo(b,(0,y,z),(1.4,.13,.14),FER) if z>1 else None
    [bo(b,(s*1.9,y,1.5),(2.5,.09,.1),FER) for s in(-1,1)]; [bar(s*(.98+.31*i),y) for s in(-1,1) for i in range(7)]
    [bo(b,(s*.68,y,1.45),(.14,.16,2.9),'#3a3d45') for s in(-1,1)]; [bo(b,(s*3.1,y,1.45),(.16,.18,2.9),'#3a3d45') for s in(-1,1)]
    [bar(s*3.1,y+.36*i) for s in(-1,1) for i in range(1,7)]; [bo(b,(s*3.1,-1.25,z),(.13,2.4,h),FER) for s in(-1,1) for z,h in((2.82,.14),(1.5,.1),(.07,.14))]  # les deux côtés : selon la salle, l'un ou l'autre donne sur la pièce
    # une couchette et sa couverture, un seau, un tabouret ; les jours comptés au mur
    bo(b,(-1.95,-.5,.45),(2.05,.9,.12),BOIS2); [tu(b,[(-1.95+s*.9,-.9,.45),(-1.95+s*.9,-.05,1.15)],.03,FER) for s in(-1,1)]; bo(b,(-1.95,-.5,.58),(1.95,.82,.17),'#a3967e',.07); bo(b,(-1.65,-.52,.66),(1.3,.88,.08),BLEU,.035); bo(b,(-2.7,-.5,.72),(.42,.62,.16),'#d5cbb0',.07)
    cy(b,(2.65,-.55,0),.2,.27,.42,'#7d8790'); torus((2.65,-.55,.46),.22,.018,mat(FER),b,rot=(70,0,0)); cy(b,(1.55,-.6,.4),.26,.26,.09,BOIS3); [tu(b,[(1.55+.14*cos(a),-.6+.14*sin(a),.4),(1.55+.22*cos(a),-.6+.22*sin(a),0)],.03,BOIS2) for a in(.5,2.6,4.7)]
    for g in range(3): [bo(b,(1.1+.62*g+.1*i,-.03,1.75),(.035,.03,.34),PAPIER,0) for i in range(4)]; bo(b,(1.25+.62*g,-.05,1.75),(.5,.03,.035),PAPIER,0,(0,28,0)) if g<2 else None
    return r
def grille():
    """la porte de la cellule : charnière à l'origine, elle part vers -X"""
    r=base('grille'); b=r.body
    for z in(.12,1.35,2.6): bo(b,(-.62,0,z),(1.24,.1,.12),'#5f656f')
    for x in(-.05,-1.19): bo(b,(x,0,1.36),(.1,.11,2.6),'#5f656f')
    [cy(b,(-.29-.22*i,0,.12),.04,.04,2.5,'#5f656f',8) for i in range(4)]; bo(b,(-1.0,-.03,1.35),(.36,.2,.42),OR_,.05); cy(b,(-1.0,-.12,1.38),.055,.055,.03,ENCRE_,10,rot=(90,0,0)); bo(b,(-1.0,-.14,1.27),(.04,.03,.14),ENCRE_,0); return r
def armoire_fusils():
    r=base('fusils'); b=r.body; bo(b,(0,-.22,1.15),(1.9,.4,2.3),BOIS2,.04); bo(b,(0,-.42,1.3),(1.66,.05,1.7),'#3b2a24',0); bo(b,(0,-.24,2.36),(2.1,.52,.16),BOIS,.05); bo(b,(0,-.44,.24),(1.66,.08,.34),BOIS,.03); [bou(b,(s*.4,-.5,.24),.045,OR_,8) for s in(-1,1)]
    for i in range(5): x=-.64+.32*i; bo(b,(x,-.5,.76),(.13,.1,.46),BOIS3,.045,(0,4,0)); tu(b,[(x,-.5,.95),(x-.03,-.5,1.9)],.032,FER); bo(b,(x,-.52,1.02),(.09,.06,.2),'#6d747c',.02)
    bo(b,(0,-.5,1.72),(1.7,.05,.09),BOIS); etoile_(b,(0,-.54,2.36),.17,OR_); return r
def classeur():
    r=base('classeur'); b=r.body; bo(b,(0,-.3,.66),(.72,.58,1.32),BOIS,.04)
    for i in range(3): bo(b,(0,-.61,.26+.41*i),(.6,.05,.34),BOIS3,.03); bo(b,(0,-.65,.32+.41*i),(.24,.04,.09),PAPIER,0); bou(b,(0,-.67,.18+.41*i),.035,OR_,8)
    for i,c in enumerate((ROUGE,VERT,PAPIER)): bo(b,(-.02+.03*i,-.3,1.36+.08*i),(.42,.34,.075),c,.02,(0,0,-9+11*i))
    return r
def banc():
    r=base('banc'); b=r.body; bo(b,(0,-.28,.46),(2.,.48,.09),BOIS3,.035); bo(b,(0,-.04,.86),(2.,.08,.24),BOIS3,.035); [bo(b,(s*.82,-.27,.23),(.12,.42,.44),BOIS2,.03) for s in(-1,1)]; [bo(b,(s*.82,-.04,.66),(.1,.09,.6),BOIS2,.03) for s in(-1,1)]; return r
def carte():
    """le comté : la voie, la rivière, une croix rouge sur la gare"""
    r=base('carte'); b=r.body; bo(b,(0,-.05,.7),(2.3,.08,1.4),BOIS2,.03); bo(b,(0,-.1,.7),(2.1,.04,1.2),PAPIER,0); P=lambda *k:[(x,-.13,z) for x,z in k]
    tu(b,P((-1.,.4),(-.5,.62),(-.1,.5),(.35,.8),(1.,.72)),.03,BLEU,3); tu(b,P((-.9,1.1),(-.2,.95),(.3,1.05),(.95,.3)),.018,ENCRE_,3); [poly([(-.13,0),(.13,0),(.07,.2),(-.06,.23)],.03,mat('#b8683c'),b,loc=(x,-.13,z),bevel=0) for x,z in((-.75,.7),(-.45,.2),(.05,.22),(.62,.98))]; [bo(b,(.62,-.14,.45),(.24,.03,.05),ROUGE,0,(0,a,0)) for a in(45,-45)]; return r
def cles():
    """le tableau des clés : il en manque une"""
    r=base('cles'); b=r.body; bo(b,(0,-.04,.35),(.8,.07,.6),BOIS2,.03); bo(b,(0,-.08,.35),(.68,.03,.48),BOIS3,0)
    for i,x in enumerate((-.22,0,.22)):
        cy(b,(x,-.08,.5),.025,.025,.09,OR_,8,rot=(90,0,0))
        if i!=1: torus((x,-.14,.4),.07,.018,mat(OR_,.4),b,rot=(90,0,0)); bo(b,(x,-.14,.22),(.035,.03,.24),OR_,0); bo(b,(x+.04,-.14,.13),(.07,.03,.04),OR_,0)
    return r
def portemanteau():
    r=base('portemanteau'); b=r.body; tu(b,[(0,0,.1),(0,0,1.95)],.05,BOIS2); [tu(b,[(0,0,.2),(.32*cos(a),.32*sin(a),.03)],.045,BOIS2) for a in(.6,2.7,4.8)]; [tu(b,[(0,0,1.75),(.2*cos(a),.2*sin(a),1.72),(.27*cos(a),.27*sin(a),1.88)],.028,BOIS2) for a in(.3,1.9,3.5,5.1)]
    lathe([(.0005,.24),(.15,.22),(.19,.02),(.4,.05),(.41,.02),(.0005,-.02)],mat('#8d6238',.9),b,loc=(0,0,1.95),seg=18,rot=(4,6,0)); lathe([(.05,1.),(.2,.86),(.3,.1),(.0005,.1)],mat('#6b4a34',.95),b,loc=(.2,-.12,.78),seg=12); return r
def balustrade():
    r=base('balustrade'); b=r.body; bo(b,(0,0,.86),(2.,.16,.09),BOIS3,.035); bo(b,(0,0,.1),(2.,.12,.09),BOIS2,.03); [lathe([(.035,.12),(.07,.3),(.04,.45),(.07,.62),(.035,.82)],mat(CREME_),b,loc=(-.8+.32*i,0,0),seg=10) for i in range(6)]; [bo(b,(s*.98,0,.5),(.14,.18,1.),BOIS2,.03) for s in(-1,1)]; return r
def papiers():
    r=base('papiers'); b=r.body
    for i in range(9): bo(b,(q.uniform(-.8,.8),q.uniform(-.6,.6),.012+.006*i),(.3,.4,.008),(PAPIER,'#cbb98c')[i%2],0,(0,0,q.uniform(0,180)))
    return r
def chien():
    """il dort devant les cellules, et la clé qui manque est sous sa patte"""
    r=base('chien'); b=r.body; c='#b07a45'; bou(b,(.1,0,.24),(.5,.3,.25),c,18); bou(b,(.48,.05,.24),(.24,.26,.24),c,14); e=empty('t',b,(-.5,-.12,.2),(0,0,20)); bou(e,(0,0,.02),(.24,.22,.2),c,16); bou(e,(-.2,-.04,-.05),(.15,.13,.11),'#d9b98a',12); bou(e,(-.33,-.05,0),(.05,.05,.04),ENCRE_,8)
    for s in(-1,1): bou(e,(.04,s*.21,-.02),(.11,.05,.19),'#7a4e2c',12); bo(e,(-.16,s*.1,.09),(.09,.03,.025),ENCRE_,.01)
    [bou(b,(x,y,.07),(.19,.08,.075),'#d9b98a',10) for x,y in((-.35,-.36),(.35,-.36))]; tu(b,[(.62,.1,.2),(.8,.3,.12),(.62,.48,.08)],.05,c,3)
    torus((-.62,-.5,.03),.09,.02,mat(OR_,.4),b); bo(b,(-.46,-.44,.03),(.24,.04,.03),OR_,0,(0,0,20)); return r
def etoile(): r=base('etoile'); b=r.body; bo(b,(0,-.05,.55),(1.3,.08,1.1),BOIS2,.04); etoile_(b,(0,-.13,.52),.48,OR_); return r
def cafetiere():
    r=base('cafetiere'); b=r.body; bo(b,(0,-.3,.42),(1.,.56,.84),BOIS,.04); bo(b,(0,-.3,.87),(1.1,.64,.07),BOIS3,.03); lathe([(.0005,.0),(.15,0),(.11,.26),(.12,.3),(.0005,.36)],mat(BLEU,.5),b,loc=(-.22,-.3,.9),seg=14); torus((-.06,-.3,1.06),.08,.02,mat(BLEU),b,rot=(90,0,0)); [cy(b,(x,y,.9),.055,.06,.11,CREME_,10) for x,y in((.12,-.36),(.3,-.22),(.32,-.42))]; return r
# ---------------------------------------------------------------- LA BANQUE
def box_():
    """un guichet : comptoir, cloisons de part et d'autre, barreaux dorés et une ardoise au-dessus ; 3,12 m"""
    r=base('box'); b=r.body; L=3.12; bo(b,(0,.05,.52),(L,.62,1.02),BOIS2,.02); [bo(b,(-1.04+1.04*i,-.28,.54),(.86,.06,.7),BOIS,.04) for i in range(3)]; bo(b,(0,-.04,1.07),(L,.92,.1),CREME_,.04)
    for s in(-1,1): bo(b,(s*(L/2-.05),-.16,1.55),(.1,.95,1.),VERT,.04); bo(b,(s*(L/2-.05),-.16,2.1),(.16,1.02,.12),OR_,.04)
    bo(b,(0,.1,2.32),(L,.2,.38),BOIS2,.04); bo(b,(0,-.03,2.32),(1.5,.06,.26),ENCRE_,.02); [cy(b,(-1.32+.24*i,.1,1.1),.025,.025,1.05,OR_,8) for i in range(12) if abs(-1.32+.24*i)>.42]; [bo(b,(s*.42,.1,1.6),(.06,.1,1.05),OR_,.02) for s in(-1,1)]
    cy(b,(.95,-.22,1.12),.1,.12,.05,OR_); bou(b,(.95,-.22,1.18),(.1,.1,.08),OR_); [cy(b,(-.9+.13*(i%2),-.25+.02*i,1.12),.055,.055,.04+.04*i,OR_,10) for i in range(4)]; bo(b,(0,-.25,1.14),(.36,.26,.05),PAPIER,.01,(0,0,10)); return r
def casiers():
    """des coffrets numérotés du sol au plafond ; un seul est resté ouvert, sur un sandwich"""
    r=base('casiers'); b=r.body; bo(b,(0,-.14,1.35),(1.6,.26,2.7),'#3a3d45',.03)
    for i in range(4):
        for j in range(6):
            x=-.57+.38*i; z=.3+.42*j
            if (i,j)==(2,2): bo(b,(x,-.27,z),(.32,.04,.36),ENCRE_,0); bo(b,(x+.2,-.42,z),(.03,.32,.35),'#8b8f80',.01); bo(b,(x,-.32,z-.1),(.2,.12,.09),'#c79a55',.04); bo(b,(x,-.32,z-.05),(.23,.14,.03),VERT,.01); continue
            bo(b,(x,-.28,z),(.34,.06,.37),('#8b8f80','#7c8274')[(i+j)%2],.03); bou(b,(x+.1,-.33,z),(.032,.03,.032),OR_,6)
    return r
def chambre_forte():
    """la salle des coffres : 9,4 m de large, 5,3 m de profond. L'origine est au pied de la grande porte ronde, la salle est derrière (+Y).
    La porte tourne autour de sa charnière et se rabat contre le mur ; le volant est sur elle."""
    r=base('forte'); b=r.body; A1,A2,A3='#76808b','#59626d','#9aa3ab'; L=4.7; H=3.3; P=5.3; R=1.42; Z=1.27
    arc=[(R*cos(a),Z+R*sin(a)) for a in [-pi/2+pi*i/16 for i in range(17)]]; arc=[(x,z) for x,z in arc if z>.02]; x0=(R*R-Z*Z)**.5
    for s in(-1,1):   # la façade, en deux moitiés autour du trou rond
        c=[(s*x0,0)]+[(s*x,z) for x,z in arc]+[(0,H),(s*L,H),(s*L,0)]; poly(c if s<0 else c[::-1],.42,mat(A1),b,bevel=.02)
        bo(b,(s*(L-.12),P/2,H/2),(.24,P,H),A2,.03); bo(b,(s*(L-.1),-.02,H/2),(.34,.56,H+.06),A3,.05)
        [bou(b,(s*(L-.1),-.32,.35+.52*i),(.07,.05,.07),OR_,8) for i in range(6)]
    bo(b,(0,-.02,H),(2*L+.2,.56,.2),A3,.05); torus((0,-.2,Z),R+.1,.13,mat(A3,.45),b,rot=(90,0,0)); torus((0,-.3,Z),R+.12,.045,mat(OR_,.4),b,rot=(90,0,0))
    bo(b,(0,0,.02),(2.2,.6,.05),A3,.015)
    p=noeud(r,'porte',b,(-R-.06,-.3,Z)); c=R+.06
    lathe([(.0005,-.12),(R-.08,-.12),(R-.03,-.06),(R-.03,.1),(R-.14,.17),(.0005,.17)],mat(A3,.45),p,loc=(c,0,0),rot=(90,0,0),seg=32); torus((c,-.17,0),1.04,.06,mat(OR_,.4),p,rot=(90,0,0)); lathe([(.0005,.16),(.98,.16),(.92,.21),(.0005,.21)],mat(A1),p,loc=(c,0,0),rot=(90,0,0),seg=28)
    [bou(p,(c+1.2*cos(a),-.17,1.2*sin(a)),(.075,.05,.075),FER,8) for a in [i*pi/6 for i in range(12)]]
    for z in(-.55,.55): bo(p,(.16,-.04,z),(.62,.24,.24),FER,.05); cy(p,(0,-.02,z-.17),.1,.1,.34,OR_,12)
    [cy(p,(c+.62*cos(a),.13,.62*sin(a)),.075,.075,.2,OR_,10,rot=(90,0,0)) for a in [i*pi/3 for i in range(6)]]   # derrière, les verrous
    v=noeud(r,'volant',p,(c,-.2,0)); cy(v,(0,.04,0),.1,.1,.3,FER,10,rot=(90,0,0)); torus((0,-.3,0),.46,.055,mat(OR_,.4),v,rot=(90,0,0)); [tu(v,[(.62*cos(a),-.3,.62*sin(a)),(-.62*cos(a),-.3,-.62*sin(a))],.042,OR_) for a in(.3,1.35,2.4)]; bou(v,(0,-.32,0),(.14,.12,.14),OR_); return r
def petit_coffre():
    """un des coffres rangés au fond de la chambre forte ; la porte et son bouton tournent"""
    r=base('petitcoffre'); b=r.body; A1,A2='#4b5a63','#3b464e'
    for x in(-1,1): bo(b,(x*.61,0,.72),(.14,.9,1.3),A1,.04); [bou(b,(x*.52,y,.06),(.1,.1,.07),OR_,8) for y in(-.32,.32)]
    for z in(.14,1.3): bo(b,(0,0,z),(1.34,.92,.16),A1,.05)
    bo(b,(0,.4,.72),(1.2,.1,1.1),A2,.02); bo(b,(0,.02,.7),(1.12,.7,.05),A2,.01)
    [bo(b,(-.3+.3*i,-.05,.28+.11*j),(.26,.4,.1),OR_,.025) for j in range(3) for i in range(3-j)]; [cy(b,(-.32+.21*i,-.1,.73),.085,.085,.06+.05*((i*2)%4),OR_,12) for i in range(4)]; bo(b,(.3,.12,.8),(.3,.2,.12),VERT,.02)
    p=noeud(r,'porte',b,(-.6,-.47,.72)); bo(p,(.6,0,0),(1.2,.14,1.1),A2,.05); bo(p,(.6,-.07,0),(.98,.05,.88),A1,.03); [cy(p,(0,0,z-.1),.06,.06,.2,OR_,10) for z in(-.35,.35)]
    v=noeud(r,'volant',p,(.68,-.11,.05)); cy(v,(0,0,0),.17,.15,.1,OR_,18,rot=(90,0,0)); bo(v,(0,-.08,0),(.05,.05,.24),ENCRE_,.01); bo(p,(.22,-.12,.05),(.06,.1,.34),OR_,.025); return r
def cloison():
    """2 m de cloison vitrée, à hauteur de chapeau"""
    r=base('cloison'); b=r.body; bo(b,(0,0,.5),(2.,.1,1.),BOIS2,.02); [bo(b,(s*.48,t*.06,.52),(.78,.04,.66),BOIS,.03) for s in(-1,1) for t in(-1,1)]; bo(b,(0,0,1.72),(2.,.14,.12),BOIS,.04); bo(b,(0,0,1.03),(2.,.16,.09),BOIS,.03); [bo(b,(x,0,1.36),(.1,.12,.7),BOIS,.03) for x in(-.95,0,.95)]; [bo(b,(s*.475,0,1.36),(.84,.02,.6),'#a9c0bb',0) for s in(-1,1)]; return r
def cordon():
    r=base('cordon'); b=r.body
    for x in(-1.5,0,1.5): lathe([(.0005,0),(.2,0),(.19,.05),(.04,.09),(.035,.88),(.07,.92),(.06,1.),(.0005,1.03)],mat(OR_,.4),b,loc=(x,0,0),seg=14)
    for x in(-.75,.75): tu(b,[(x-.73,0,.88),(x-.4,0,.68),(x,0,.6),(x+.4,0,.68),(x+.73,0,.88)],.05,ROUGE,3)
    return r
def pupitre():
    """on y remplit ses papiers debout ; la plume est attachée par une chaîne de bagnard"""
    r=base('pupitre'); b=r.body; lathe([(.0005,0),(.42,0),(.4,.1),(.14,.18),(.12,.8),(.3,.96),(.0005,.96)],mat(BOIS2),b,seg=16); lathe([(.0005,.96),(.74,.96),(.78,1.02),(.74,1.08),(.0005,1.08)],mat(BOIS3),b,seg=24); [bo(b,(.4*cos(a),.4*sin(a),1.1),(.3,.38,.03),PAPIER,0,(0,0,math.degrees(a)+90)) for a in(.4,2.5,4.6)]; cy(b,(0,0,1.08),.07,.09,.12,BLEU,10); tu(b,[(0,0,1.18),(.1,.05,1.6)],.02,CREME_); bou(b,(.13,.07,1.62),(.05,.03,.16),CREME_,8); bou(b,(-.55,-.35,.12),.13,FER,12); tu(b,[(-.55,-.35,.2),(-.5,-.3,.7),(-.35,-.2,1.06)],.02,FER,3); return r
def cactus_pot():
    r=base('cactus'); b=r.body; lathe([(.0005,0),(.24,0),(.34,.46),(.38,.46),(.38,.56),(.3,.56),(.0005,.5)],mat('#a8583a'),b,seg=16); lathe([(.0005,.45),(.17,.5),(.2,1.),(.17,1.4),(.0005,1.52)],mat('#5f8a55'),b,seg=14); tu(b,[(.12,0,.85),(.38,0,.9),(.4,0,1.25)],.1,'#5f8a55',3); bou(b,(.4,0,1.27),.1,'#5f8a55',8); tu(b,[(-.12,0,1.05),(-.33,0,1.1),(-.34,0,1.36)],.085,'#5f8a55',3); bou(b,(-.34,0,1.38),.085,'#5f8a55',8); bou(b,(0,0,1.55),(.11,.11,.08),'#c9657a',10); return r
def horloge():
    r=base('horloge'); b=r.body; bo(b,(0,-.24,1.2),(.8,.44,2.4),BOIS2,.06); bo(b,(0,-.26,2.45),(.98,.56,.16),BOIS,.06); poly([(-.45,0),(.45,0),(0,.34)],.44,mat(BOIS),b,loc=(0,-.26,2.5),bevel=.03); cadran(b,(0,-.42,1.95),.26); bo(b,(0,-.47,1.0),(.46,.04,1.0),ENCRE_,.02); tu(b,[(0,-.51,1.4),(.07,-.51,.82)],.02,OR_); bou(b,(.08,-.52,.76),(.11,.04,.11),OR_); return r
# ---------------------------------------------------------------- LE SALOON
def scene():
    """5 m sur 2 : trois planches, un rideau, des lampes de rampe ; 32 cm de haut"""
    r=base('scene'); b=r.body; bo(b,(0,-1.,.16),(5.,2.,.32),BOIS2,.03); [bo(b,(-2+1.*i,-1.,.325),(.96,1.98,.03),(BOIS3,'#8a5d3a')[i%2],0) for i in range(5)]
    for s in(-1,1): bo(b,(s*2.42,-.3,1.7),(.2,.24,2.8),OR_,.05); [tu(b,[(s*(1.15+.24*i),-.2-.07*(i%2),3.),(s*(1.4+.2*i),-.24,1.7),(s*(1.6+.15*i),-.2,.35)],.15,(ROUGE,'#a54d43')[i%2],3) for i in range(5)]
    bo(b,(0,-.3,3.05),(5.1,.3,.24),OR_,.06); [poly([(-.5,0),(.5,0),(.32,-.3),(0,-.4),(-.32,-.3)],.1,mat((ROUGE,'#a54d43')[i%2]),b,loc=(-2+1.*i,-.42,2.95),bevel=0) for i in range(5)]
    for i in range(5): lathe([(.0005,0),(.13,.02),(.1,.16),(.0005,.16)],mat(OR_,.4),b,loc=(-2+1.*i,-1.93,.33),seg=10); bou(b,(-2+1.*i,-1.86,.45),.06,'#ffd890',8)
    return r
def roulette():
    r=base('roulette'); b=r.body; bo(b,(0,0,.78),(2.5,1.25,.16),BOIS2,.07); bo(b,(0,0,.87),(2.3,1.05,.03),VERT,0); [lathe([(.05,0),(.11,.1),(.06,.3),(.12,.7)],mat(BOIS2),b,loc=(sx*.95,sy*.4,0),seg=10) for sx in(-1,1) for sy in(-1,1)]
    lathe([(.0005,.0),(.46,0),(.5,.12),(.42,.14),(.3,.05),(.0005,.08)],mat(BOIS3,.4),b,loc=(-.65,0,.88),seg=24); [bo(b,(-.65+.34*cos(a),.34*sin(a),.965),(.13,.1,.03),(ROUGE,ENCRE_)[i%2],0,(0,0,math.degrees(a))) for i,a in enumerate([k*pi/6 for k in range(12)])]; bou(b,(-.65,0,1.02),(.07,.07,.12),OR_); bou(b,(-.4,.2,1.03),.035,'#f0e6cc',8)
    for i in range(3):
        for j in range(3): bo(b,(.22+.32*i,-.3+.3*j,.89),(.28,.26,.02),(ROUGE,ENCRE_)[(i+j)%2],0)
    [cy(b,(x,y,.9),.055,.055,h,c,10) for x,y,h,c in((.25,-.3,.16,CREME_),(.55,.02,.1,OR_),(.9,.3,.2,ROUGE),(.95,-.35,.08,CREME_))]; return r
def trophee():
    """un lièvre à cornes, très fier"""
    r=base('trophee'); b=r.body; poly([(-.42,.1),(.42,.1),(.5,.6),(0,1.05),(-.5,.6)],.1,mat(BOIS2),b,loc=(0,-.05,0),bevel=.03); c='#a98560'; bou(b,(0,-.25,.45),(.2,.22,.24),c); bou(b,(0,-.42,.62),(.21,.22,.2),c,16); bou(b,(0,-.58,.55),(.12,.09,.09),'#e0cba6'); bou(b,(0,-.67,.59),(.04,.03,.03),'#a05a55',8); bo(b,(0,-.64,.47),(.07,.03,.08),'#f0e6cc',.01)
    for s in(-1,1): bou(b,(s*.1,-.59,.68),(.035,.025,.05),ENCRE_,8); tu(b,[(s*.1,-.4,.78),(s*.16,-.36,1.1)],.06,c,2); tu(b,[(s*.06,-.44,.8),(s*.25,-.46,.98),(s*.42,-.44,1.25)],.03,CREME_,3); tu(b,[(s*.27,-.46,1.),(s*.5,-.46,1.02)],.025,CREME_)
    return r
def crachoir(): r=base('crachoir'); lathe([(.0005,.02),(.18,0),(.24,.12),(.12,.24),(.24,.36),(.2,.36),(.08,.24),(.0005,.2)],mat(OR_,.4),r.body,seg=16); return r
def tonneaux_bar():
    """trois tonneaux couchés, un robinet, une chope qui déborde"""
    r=base('tonneaux'); b=r.body; bo(b,(0,-.45,.12),(2.1,.8,.24),BOIS2,.03)
    for x,z in((-.5,.64),(.5,.64),(0,1.38)): lathe([(.0005,0),(.36,0),(.44,.42),(.36,.84),(.0005,.84)],mat(BOIS3),b,loc=(x,-.02,z),rot=(90,0,0),seg=16); [torus((x,-.02-y,z),.405,.03,mat(FER),b,rot=(90,0,0)) for y in(.16,.68)]; cy(b,(x,-.86,z-.16),.03,.03,.14,OR_,8,rot=(90,0,0)); bo(b,(x,-.98,z-.12),(.05,.05,.14),OR_,.01)
    cy(b,(.5,-.98,.24),.09,.1,.2,'#c99a4a',12); bou(b,(.5,-.98,.45),(.12,.12,.07),'#efe6cf'); return r
# ---------------------------------------------------------------- LES POMPES FUNÈBRES
def orgue():
    r=base('orgue'); b=r.body; bo(b,(0,-.4,.6),(3.,.76,1.2),'#4a3438',.05); bo(b,(0,-.9,.82),(1.7,.42,.12),'#5f444a',.04); bo(b,(0,-.95,.9),(1.5,.28,.05),'#efe6cf',0); [bo(b,(-.62+.155*i,-.9,.94),(.07,.16,.05),ENCRE_,0) for i in range(9) if i%7 not in(2,6)]; bo(b,(0,-.79,1.28),(.9,.05,.4),PAPIER,.01,(-14,0,0))
    H_=[1.0,1.2,1.45,1.75,2.0,1.75,1.45,1.2,1.0]
    for i,h in enumerate(H_): x=-1.2+.3*i; cy(b,(x,-.35,1.2),.12,.12,h,'#a7a18f' if i%2 else OR_,12); lathe([(.0005,.2),(.05,.12),(.12,0)],mat('#a7a18f' if i%2 else OR_),b,loc=(x,-.35,1.2+h),seg=10); bo(b,(x,-.47,1.42),(.12,.04,.09),ENCRE_,.02)
    [lathe([(.0005,1.3),(.14,1.2),(.2,.9),(.14,0),(.0005,0)],mat('#4a3438'),b,loc=(s*1.44,-.35,1.2),seg=10) for s in(-1,1)]; bo(b,(0,-1.45,.44),(1.1,.36,.1),VIOLET,.05); [bo(b,(s*.42,-1.45,.2),(.1,.3,.4),'#4a3438',.02) for s in(-1,1)]; return r
def candelabre():
    r=base('candelabre'); b=r.body; lathe([(.0005,0),(.24,0),(.22,.07),(.05,.14),(.04,.6),(.08,.68),(.04,.76),(.035,1.3),(.0005,1.3)],mat(OR_,.4),b,seg=14)
    for x,z in((-.34,1.3),(0,1.5),(.34,1.3)): tu(b,[(0,0,1.05),(x*.7,0,1.08),(x,0,z)],.03,OR_,3); cy(b,(x,0,z),.09,.1,.05,OR_,10); cy(b,(x,0,z+.05),.05,.045,.24,'#efe6cf',10); lathe([(.0005,0),(.045,.06),(.0005,.19)],lueur('#ffc060',1.25),b,loc=(x,0,z+.29),seg=8)
    return r
def stele(k):
    r=base('stele'); b=r.body; c='#8f8f98'; bo(b,(0,0,.08),(.86,.42,.16),'#74747e',.04); poly([(-.34,.1),(.34,.1),(.34,.72)]+[(.34*cos(a),.72+.34*sin(a)) for a in(.5,1.05,pi/2,2.09,2.64)]+[(-.34,.72)],.2,mat(c),b,bevel=.04)
    t=['ICI','BIENTÔT','SOLDÉ'][k]; texte(b,t,(0,-.11,.72),.13,ENCRE_,larg=.5,ep=.015); bo(b,(0,-.11,.5),(.36,.02,.035),ENCRE_,0); bo(b,(0,-.11,.4),(.26,.02,.035),ENCRE_,0); return r
def etabli():
    """l'établi du menuisier : un couvercle en cours, une scie, des copeaux"""
    r=base('etabli'); b=r.body; bo(b,(0,-.42,.84),(2.1,.8,.12),BOIS3,.04); [bo(b,(sx*.88,-.42+sy*.28,.4),(.13,.13,.8),BOIS2,.03) for sx in(-1,1) for sy in(-1,1)]; bo(b,(0,-.42,.25),(1.8,.6,.07),BOIS2,.02); bo(b,(-.1,-.42,.95),(1.5,.46,.08),'#b98a56',.03,(0,0,4)); bo(b,(.78,-.5,1.),(.3,.14,.16),BOIS2,.04); bo(b,(.78,-.5,1.12),(.07,.05,.14),BOIS,.02)
    [torus((q.uniform(-.9,.9),q.uniform(-1.1,-.75),.05),.07,.02,mat('#d9b37c'),b,rot=(q.uniform(50,90),0,q.uniform(0,180))) for _ in range(6)]; bo(b,(0,-.04,1.75),(1.9,.06,.9),BOIS2,.03); poly([(-.5,-.09),(.32,-.02),(.32,.14),(-.5,0)],.03,mat('#9aa4ab',.4),b,loc=(-.25,-.1,1.8),bevel=0); torus((.2,-.1,1.86),.1,.035,mat(BOIS3),b,rot=(90,0,0)); tu(b,[(.62,-.1,1.5),(.62,-.1,1.95)],.03,BOIS3); bo(b,(.62,-.12,1.98),(.26,.09,.1),FER,.02); [bo(b,(-.6+.4*i,-.42,.33),(.36,.4,.1),'#b98a56',.02) for i in range(4)]; return r
def catafalque():
    r=base('catafalque'); b=r.body; bo(b,(0,0,.16),(2.7,1.3,.32),'#4a3438',.04); bo(b,(0,0,.5),(2.3,.95,.4),VIOLET,.05); [tu(b,[(-1.15+.33*i,s*.49,.68),(-1.0+.33*i,s*.51,.5),(-.82+.33*i,s*.49,.68)],.035,OR_,3) for i in range(7) for s in(-1,1)]
    e=empty('k',b,(-1.0,0,.72)); f=empty('k2',e,(0,0,0),(90,0,90)); cercueil_forme(f,BOIS); [bou(b,(-.45+.17*i,.05*(-1)**i,1.2),(.12,.12,.09),(ROUGE,'#d5cbb0','#c9657a')[i%3],10) for i in range(6)]; return r
# ---------------------------------------------------------------- LE MAGASIN
def presentoir():
    """un étal à deux étages : boîtes, bottes, bocaux, un seul de chaque couleur"""
    r=base('presentoir'); b=r.body; bo(b,(0,0,.42),(1.9,1.1,.84),BOIS,.04); [bo(b,(s*.48,t*.56,.42),(.78,.05,.56),BOIS3,.03) for s in(-1,1) for t in(-1,1)]; bo(b,(0,0,.88),(2.05,1.24,.1),BOIS3,.04); bo(b,(0,0,1.1),(1.2,.56,.34),BOIS,.03)
    for i,c in enumerate((ROUGE,OCRE,BLEU,VERT)): bocal(b,(-.45+.3*i,0,1.27),c)
    for i in range(3):
        for s in(-1,1): e=empty('bo',b,(-.75+.32*i,s*.44,.93),(0,0,90)); [bo(e,(0,t*.07,.13),(.12,.11,.26),('#6b4632','#8d5a34',ENCRE_)[i],.04) for t in(-1,1)]; [bo(e,(-.08*s,t*.07,.05),(.25,.11,.1),('#6b4632','#8d5a34',ENCRE_)[i],.04) for t in(-1,1)]
    [bo(b,(.35+.3*i,s*.44,1.02),(.24,.2,.19),c,.03,(0,0,8*i)) for i,c in enumerate((VERT,OCRE)) for s in(-1,1)]; return r
def bocal(p,loc,c): x,y,z=loc; cy(p,loc,.1,.1,.22,c,12); cy(p,(x,y,z+.22),.085,.085,.05,'#cfd8d2',12); bou(p,(x,y,z+.29),(.07,.07,.045),OR_,8)
def caisse_tiroir():
    """la caisse du marchand, sur son comptoir de 2,6 m, et ses grands bocaux"""
    r=base('caissec'); b=r.body; bo(b,(0,0,.5),(2.6,.62,1.),BOIS2,.03); [bo(b,(-.86+.86*i,-.33,.52),(.72,.05,.66),VERT,.04) for i in range(3)]; bo(b,(0,0,1.05),(2.76,.8,.1),BOIS3,.04); bo(b,(.6,0,1.25),(.6,.5,.3),OR_,.06); bo(b,(.6,.08,1.52),(.5,.3,.3),OR_,.08); bo(b,(.6,-.08,1.56),(.36,.04,.14),PAPIER,.01); [bou(b,(.42+.12*i,-.27,1.34-.06*j),(.04,.03,.04),ENCRE_,6) for i in range(4) for j in range(2)]; tu(b,[(.92,0,1.3),(1.05,-.05,1.55)],.025,FER); bou(b,(1.05,-.05,1.57),.05,ROUGE,8)
    for i,c in enumerate((ROUGE,OCRE,VERT)): cy(b,(-1.05+.38*i,0,1.1),.15,.16,.32,c,14); lathe([(.17,0),(.15,.06),(.0005,.12)],mat(CREME_),b,loc=(-1.05+.38*i,0,1.42),seg=14)
    return r
def mannequin():
    """un cactus de bois porte la collection d'hiver"""
    r=base('mannequin'); b=r.body; lathe([(.0005,0),(.34,0),(.3,.08),(.05,.12),(.05,.7)],mat(BOIS2),b,seg=16); lathe([(.0005,.6),(.2,.62),(.26,.95),(.24,1.35),(.14,1.55),(.0005,1.58)],mat('#8aa06a'),b,seg=14); lathe([(.12,1.5),(.5,.95),(.56,.78),(.0005,.8)],mat(ROUGE),b,seg=14); [torus((0,0,z),R_,.03,mat(c),b) for z,R_,c in((1.05,.45,OCRE),(.9,.51,CREME_))]; bou(b,(0,0,1.72),(.2,.19,.22),'#8aa06a',14); lathe([(.0005,.26),(.14,.24),(.2,.05),(.46,.07),(.47,.03),(.0005,0)],mat(OCRE),b,loc=(0,0,1.84),seg=18,rot=(-4,5,0)); bo(b,(.34,-.38,1.15),(.2,.02,.26),PAPIER,0,(0,10,0)); return r
def suspension():
    """une barre pendue au plafond : casseroles, jambon, lanternes et une paire de bottes"""
    r=base('suspension'); b=r.body; tu(b,[(-1.4,0,0),(1.4,0,0)],.05,BOIS2); [tu(b,[(s*1.1,0,0),(s*1.1,0,1.)],.02,FER) for s in(-1,1)]
    for x,k in((-1.15,'p'),(-.7,'j'),(-.2,'l'),(.3,'p'),(.75,'s'),(1.2,'p')):
        tu(b,[(x,0,0),(x,0,-.22)],.015,FER)
        if k=='p': lathe([(.0005,0),(.18,0),(.21,.12),(.19,.12),(.0005,.04)],mat('#b0683f',.45),b,loc=(x,0,-.5),rot=(90,0,0),seg=16); bo(b,(x,-.02,-.26),(.05,.04,.18),FER,.01)
        elif k=='j': lathe([(.0005,0),(.16,.08),(.2,.28),(.08,.5),(.04,.62),(.0005,.62)],mat('#a8574a'),b,loc=(x,0,-.8),seg=12); bou(b,(x,0,-.2),.05,CREME_,8)
        elif k=='l': lanterne(b,(x,0,-.52),1.2,0)
        else: lathe([(.0005,0),(.12,.03),(.16,.25),(.05,.42),(.0005,.42)],mat(CREME_),b,loc=(x,0,-.62),seg=10); [torus((x,0,-.5+.1*i),.14,.014,mat('#8c6a42'),b) for i in range(2)]
    return r
def sacs_grain():
    r=base('sacsg'); b=r.body
    for x,y,s,c in((-.42,.05,1.,'#b99a68'),(.4,.1,.9,'#a5875a'),(0,-.38,.8,'#c5a878')): lathe([(.0005,0),(.3,.02),(.36,.3),(.3,.6),(.33,.7),(.24,.7),(.0005,.62)],mat(c),b,loc=(x,y,0),scale=s,seg=14); bou(b,(x,y,.62*s),(.22*s,.22*s,.1*s),(OCRE,'#7a4a34','#d9cba0')[int(x*2)%3],10)
    return r
def echelle_(): r=base('echellem'); b=r.body; [tu(b,[(s*.3,-.7,0),(s*.24,-.05,2.8)],.045,BOIS3) for s in(-1,1)]; [tu(b,[(-.29+.007*i,-.64+.075*i,.25+.32*i),(.29-.007*i,-.64+.075*i,.25+.32*i)],.035,BOIS2) for i in range(8)]; return r
def tissus():
    r=base('tissus'); b=r.body; bo(b,(0,-.3,.4),(1.9,.6,.8),BOIS2,.04); bo(b,(0,-.3,.82),(2.,.7,.07),BOIS,.03); [cy(b,(-.8,-.5+.22*(i%3)+.11*(i//3),.95+.18*(i//3)),.1,.1,1.6,c,12,rot=(0,90,0)) for i,c in enumerate((ROUGE,BLEU,OCRE,VERT,VIOLET))]; return r
# ---------------------------------------------------------------- LA BAGARRE (ArcBagarre) : la table de billard et ce qu'on attrape
def billard():
    """2,6 m sur 1,5 m, longue le long de X ; tapis à 0,8 m, six poches. Les boules sont à part (ArcBagarreCore)."""
    r=base('billard'); b=r.body; bo(b,(0,0,.62),(2.36,1.26,.26),BOIS2,.06); bo(b,(0,0,.77),(2.4,1.3,.06),'#7fb86c',0)
    for s in(-1,1): bo(b,(0,s*.69,.8),(2.6,.13,.14),BOIS3,.05); bo(b,(s*1.235,0,.8),(.13,1.4,.14),BOIS3,.05)
    for sx in(-1,0,1):
        for sy in(-1,1): cy(b,(sx*1.17,sy*(.65 if not sx else .625),.79),.1,.1,.09,ENCRE_,14); torus((sx*1.17,sy*(.65 if not sx else .625),.88),.105,.025,mat(OR_,.4),b)
    [lathe([(.0005,0),(.09,0),(.13,.08),(.07,.16),(.12,.36),(.13,.52),(.0005,.54)],mat(BOIS3),b,loc=(sx*.98,sy*.46,0),seg=12) for sx in(-1,1) for sy in(-1,1)]; return r
def bouteille(): r=base('bouteille'); b=r.body; lathe([(.0005,0),(.095,0),(.11,.03),(.11,.25),(.045,.35),(.042,.46),(.0005,.46)],mat('#4f8f62',.35),b,seg=18); lathe([(.114,.08),(.114,.21)],mat('#efe0b8'),b,seg=18); torus((0,0,.43),.046,.016,mat('#3b6f4c'),b); cy(b,(0,0,.46),.032,.036,.06,'#c99a62',10); return r
def verre(): r=base('verre'); b=r.body; lathe([(.0005,0),(.085,0),(.1,.03),(.115,.24),(.1,.24),(.095,.2),(.0005,.2)],mat('#e0a63c',.35),b,seg=18); bou(b,(0,0,.225),(.115,.115,.055),'#fbf0d4',16); [bou(b,(x,y,.25),(.05,.05,.04),'#fbf0d4',10) for x,y in((.05,.03),(-.05,-.02),(.01,-.06))]; tu(b,[(.1,0,.2),(.19,0,.18),(.19,0,.08),(.1,0,.06)],.022,'#e0a63c',3); return r
def baguette():
    """debout, le gros bout en bas : la main la tient à 0,35 m"""
    r=base('baguette'); b=r.body; lathe([(.0005,0),(.045,0),(.05,.03),(.042,.55),(.0005,.55)],mat('#6b3a2c'),b,seg=12); lathe([(.0425,.55),(.026,1.62),(.0005,1.62)],mat('#d9a968'),b,seg=12); torus((0,0,.55),.042,.014,mat(OR_,.4),b); cy(b,(0,0,1.62),.027,.025,.05,CREME_,10); cy(b,(0,0,1.67),.024,.02,.025,BLEU,10); return r
def boule(): r=base('boule'); bou(r.body,(0,0,.075),.075,'#f4ecdc',18); return r
def chope():
    """tenue dans la main gauche : le milieu de la chope à l'origine"""
    r=base('chope'); b=r.body; cy(b,(0,0,-.1),.1,.11,.22,OCRE); [torus((0,0,z),.108,.014,mat(FER),b) for z in(-.06,.08)]; torus((.13,0,.01),.06,.02,mat(BOIS2),b,rot=(90,0,0)); bou(b,(0,0,.13),(.115,.115,.06),PAPIER); bou(b,(.05,-.04,.17),(.055,.055,.045),PAPIER,8); return r
def cartes():
    """cinq cartes en éventail, le dos vers l'avant"""
    r=base('cartes'); b=r.body
    for i in range(5): a=-32+16*i; e=empty('c',b,(0,-.004*i,-.06),(0,a,0)); bo(e,(0,0,.15),(.13,.008,.2),PAPIER,.004); bo(e,(0,-.006,.15),(.09,.006,.15),ROUGE,.003)
    return r
def sac_butin():
    """un sac de toile qui bâille, plein de billets et de pièces ; l'ouverture à l'origine"""
    r=base('sacb'); b=r.body; lathe([(.0005,-.5),(.22,-.5),(.3,-.36),(.28,-.16),(.2,-.03),(.24,.03),(.2,.02),(.0005,-.05)],mat(CREME_),b,seg=18); torus((0,0,-.04),.2,.022,mat(BOIS2),b)
    for x,y,z,a in((-.08,-.05,.05,20),(.09,.02,.07,-25),(.0,.09,.06,5)): bo(b,(x,y,z),(.15,.03,.12),VERT,.008,(12,a,a))
    [bou(b,(.12*cos(k*2.1),.12*sin(k*2.1),.02),(.045,.045,.02),OR_,8) for k in range(4)]; etoile_(b,(0,-.3,-.28),.11,OR_,ep=.03); return r
uni=lambda h,rough=.85: mat(h,rough,0.,wear=0.,bump=0.)
def bouquet():
    """tenu dans la main gauche, puis posé sur la tombe : trois fleurs dans un cornet de papier ; le milieu du cornet à l'origine"""
    r=base('bouquet'); b=r.body; tige=uni('#6f8a45')
    lathe([(.0005,-.17),(.035,-.17),(.075,-.02),(.125,.13),(.108,.13),(.055,-.02),(.0005,-.05)],uni('#efe6d2'),b,wob=.008); torus((0,0,-.06),.066,.018,uni('#a4483a'),b)
    for x,y,z,c_ in((-.085,-.02,.24,'#e8b23a'),(.09,-.03,.22,'#c4566a'),(.0,.05,.31,'#f6efe0')):
        tube([(x*.2,y*.2,.0),(x*.8,y*.8,.14),(x,y,z)],.014,tige,b); g=empty('fleur',b,(x,y-.02,z),(-28,0,x*160))
        [sph((.052*math.cos(i*1.2566),0,.052*math.sin(i*1.2566)),(.04,.022,.04),uni(c_),g,seg=10) for i in range(5)]; sph((0,-.022,0),(.032,.024,.032),uni('#7a4a34' if c_!='#f6efe0' else '#e8b23a'),g,seg=10)
    for s in(-1,1): e=empty('feuille',b,(s*.10,.03,.15),(0,s*50,0)); sph((0,0,.04),(.03,.014,.07),tige,e,seg=10)
    return r
def larme():
    """une goutte : celle des gens qui pleurent au cimetière"""
    r=base('larme'); lathe([(.0005,-.04),(.03,-.028),(.036,-.004),(.022,.03),(.0005,.075)],uni('#8fd0ea',.3),r.body,seg=14); return r
O={'bouquet':(bouquet,900),'larme':(larme,120),'chope':(chope,700),'cartes':(cartes,300),'sac_butin':(sac_butin,900),
 'carrelage':(carrelage,420),'tapis_rouge':(lambda:tapis_('#9a443c','#d2b277'),600),'tapis_vert':(lambda:tapis_('#56725c','#cfae72'),600),'tapis_violet':(lambda:tapis_('#5d4a76','#b49a6a'),600),'tapis_rond':(lambda:tapis_('#48667a','#d2b277',True),700),
 'cellule':(cellule_,3000),'grille':(grille,700),'armoire_fusils':(armoire_fusils,1600),'classeur':(classeur,700),'banc':(banc,500),'carte':(carte,900),'cles':(cles,600),'portemanteau':(portemanteau,1100),'balustrade':(balustrade,900),'papiers':(papiers,150),'chien':(chien,1800),'etoile':(etoile,400),'cafetiere':(cafetiere,900),
 'box':(box_,1900),'casiers':(casiers,2200),'chambre_forte':(chambre_forte,4200),'petit_coffre':(petit_coffre,1500),'cloison':(cloison,500),'cordon':(cordon,1300),'pupitre':(pupitre,1300),'cactus_pot':(cactus_pot,1100),'horloge':(horloge,1300),
 'scene':(scene,2800),'roulette':(roulette,2000),'trophee':(trophee,1500),'crachoir':(crachoir,300),'tonneaux_bar':(tonneaux_bar,1700),
 'orgue':(orgue,2300),'candelabre':(candelabre,1300),'etabli':(etabli,1500),'catafalque':(catafalque,2200),
 'presentoir':(presentoir,2400),'caisse_tiroir':(caisse_tiroir,1800),'mannequin':(mannequin,1300),'suspension':(suspension,2000),'sacs_grain':(sacs_grain,900),'echelle':(echelle_,500),'tissus':(tissus,700),
 'billard':(billard,2200),'bouteille':(bouteille,420),'verre':(verre,420),'baguette':(baguette,260),'boule':(boule,200)}
O.update({f'stele_{k+1}':((lambda k:lambda:stele(k))(k),800) for k in range(3)})
O.update({f'mur_{m}'+('_'+k if k else ''):((lambda m,k:lambda:mur_(m,k))(m,k),{'':300,'fenetre':700,'porte':420}[k]) for m in MURS for k in('','fenetre','porte')})
if __name__=='__main__':
    import sys,json,export_ue as X
    X.TACHE=0.; X.MARBRURE=0.; choix=sys.argv[1].split(',') if len(sys.argv)>1 else list(O)
    for n in choix:
        reset(); f,bud=O[n]; q.seed(sum(map(ord,n))*7); e=X.export('western_'+n,droit(f),None,bud,'decor'); json.dump(e,open(f'/home/user/art/man_z_western_{n}.json','w')); print('OK',n,e['triangles_affiches'],e['hauteur_totale_m'],len(e['objets']),flush=True)
