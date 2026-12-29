"""Tenues : le héros change d'allure à chaque amélioration (styles choisis par Benjamin le 2026-12-24).
Style C, une tenue complète par palier : guerrier, archer, musicien. Style B, la magie passe dans les vêtements : mage, clerc, nécromancien.
Un maillage remplace le morceau du corps du même nom : <morceau>_<sort>_<palier>, morceau = tete, corps ou bouclier.
Règle de Benjamin (2026-12-25) : la tenue garde environ 80 % de la couleur de la classe (guerrier rouge, archer vert, mage violet, nécromancien noir) ;
le sort ne colore que l'ourlet, les pointes et les accessoires. Mesure : mesure_couleur.py.
Le palier est le nombre d'améliorations (1 à 5) ; le sort donne la couleur. Voir UArcParures (ArcParures.cpp).
Export : python3 tenues.py [guerrier,mage,...]"""
import lib, chars, necro
from lib import *
from chars import iron,diron,gold,leath,wood,GOLD,IRON,WOOD
from mathutils import Matrix
PALIERS=5; MORCEAUX={'guerrier':('tete','corps','bouclier'),'mage':('tete','corps')}
# couleurs d'un sort, de la plus claire à la plus sombre
BRAISE=('#ffd35a','#ff8a1e','#e8420e','#8a2016'); FOUDRE=('#ffea80','#ffbf1a','#8f5cd6','#3f2a72'); VENT=('#eafff2','#6cf0c4','#1a9c88','#12504e'); GIVRE=('#eefcff','#7fd8ff','#2a78d8','#1c2f70'); PLUIE=('#d8fbff','#4fd2ff','#1f6fe0','#20308c'); ARCANE=('#fbeaff','#dda0ff','#a04dff','#4c2496')
SORTS={'guerrier':{'charge':BRAISE,'tourbillon':VENT,'marteau':FOUDRE,'cri':GIVRE},'mage':{'boule_feu':BRAISE,'chaine':FOUDRE,'orage':PLUIE,'pas_foudre':ARCANE}}
ROUGE,ROBE='#a32a24','#3b2f7a'
# ---------------------------------------------------------------- peinture : couleur et lueur par sommet
def fondu(stops,t):
    """stops : [(t, couleur, lueur)]"""
    for (t0,c0,e0),(t1,c1,e1) in zip(stops,stops[1:]):
        if t<=t1:
            k=max(0,min(1,(t-t0)/(t1-t0))) if t1>t0 else 1; a,b=lin(c0),lin(c1); return (*(x+(y-x)*k for x,y in zip(a,b)),e0+(e1-e0)*k)
    return (*lin(stops[-1][1]),stops[-1][2])
def peindre(o,fn,sub=0,simple=False):
    """fn(point dans le repère de l'objet) -> (r,g,b,lueur)"""
    if sub: s=o.modifiers.new('p','SUBSURF'); s.subdivision_type='SIMPLE' if simple else 'CATMULL_CLARK'; s.levels=s.render_levels=sub
    bpy.context.view_layer.update(); me=D.meshes.new_from_object(o.evaluated_get(bpy.context.evaluated_depsgraph_get())); o.modifiers.clear(); m=o.data.materials[0]; o.data=me
    me.materials.clear(); me.materials.append(m); a=me.attributes.new('peint','FLOAT_COLOR','POINT')
    for i,v in enumerate(me.vertices): a.data[i].color=fn(v.co)
    return o
def dans(o,parent):
    """repère de l'objet -> repère d'une articulation"""
    bpy.context.view_layer.update(); return parent.matrix_world.inverted()@o.matrix_world
def sombre(c,k): return tuple(x*k for x in c[:3])+(c[3]*k,)
def lisere(S,l,*base):
    """la couleur du sort sur la largeur l à partir du bord, puis les teintes de la classe jusqu'au bout"""
    n=max(1,len(base)-1); return [(0,S[1],.7),(.4*l,S[1],.4),(.85*l,S[2],.25)]+[(l*1.15+(1-l*1.15)*i/n,c,0) for i,c in enumerate(base)]
# ---------------------------------------------------------------- formes légères
def tuyau(P,W,m,par,cotes=10,plat=1.):
    """un anneau par point, bouts fermés"""
    P=[Vector(p) for p in P]; n=len(P); v=[];f=[]; u=None
    for i in range(n):
        t=(P[min(i+1,n-1)]-P[max(i-1,0)]).normalized()
        u=(u-t*u.dot(t)).normalized() if u else t.cross(Vector((0,0,1)) if abs(t.z)<.9 else Vector((1,0,0))).normalized(); w=t.cross(u)
        for j in range(cotes): a=2*math.pi*j/cotes; v.append(tuple(P[i]+(u*math.cos(a)+w*math.sin(a)*plat)*W[i]))
    for i in range(n-1):
        for j in range(cotes): a=i*cotes+j; b=i*cotes+(j+1)%cotes; f.append((a,b,b+cotes,a+cotes))
    f+=[tuple(reversed(range(cotes))),tuple(range((n-1)*cotes,n*cotes))]; return link(mesh(v,f),m,par)
def courbe(P,W,n):
    """lisse une ligne brisée (Catmull-Rom)"""
    P=[Vector(p) for p in P]; k=len(P)-1; A=[];B=[]
    for i in range(n):
        x=k*i/(n-1); j=min(int(x),k-1); t=x-j; p0,p1,p2,p3=P[max(j-1,0)],P[j],P[j+1],P[min(j+2,k)]
        A.append(.5*((2*p1)+(p2-p0)*t+(2*p0-5*p1+4*p2-p3)*t*t+(3*p1-p0-3*p2+p3)*t**3)); B.append(W[j]+(W[j+1]-W[j])*t)
    return A,B
def meche(par,P,W,stops,n=8,cotes=7,plat=1.,m=None):
    """langue de feu ou de crin : ventre rond, pointe effilée"""
    a,b=Vector(P[0]),Vector(P[-1]); L=(b-a).length_squared; A,B=courbe(P,W,n); return peindre(tuyau(A,B,m or mat(ROUGE,.8),par,cotes,plat),lambda p:fondu(stops,(p-a).dot(b-a)/L))
def tissu(par,prof,arc,ourlet,fn,seg=40,rangs=8,ep=.036,plis=.022):
    """étoffe drapée ; prof [(rayon, z)] de bas en haut, ourlet(u) = hauteur ajoutée au bord, fn(k) = couleur (k : 0 au bord, 1 en haut)"""
    v=[];f=[];K=[]
    for j in range(rangs+1):
        k=(j/rangs)**1.25; x=k*(len(prof)-1); i0=min(int(x),len(prof)-2); t=x-i0; r0,z0=(prof[i0][q]+(prof[i0+1][q]-prof[i0][q])*t for q in(0,1)); w=(1-k)**1.5
        for i in range(seg+1):
            u=i/seg; a=math.radians(arc[0]+(arc[1]-arc[0])*u); r=r0+plis*w*math.sin(u*math.pi*(arc[1]-arc[0])/16); v.append((r*math.cos(a),r*math.sin(a),z0+ourlet(u)*w)); K.append(k)
    for j in range(rangs):
        for i in range(seg): a=j*(seg+1)+i; f.append((a,a+1,a+seg+2,a+seg+1))
    me=mesh(v,f); q=me.data.attributes.new('k','FLOAT','POINT'); q.data.foreach_set('value',K); s=me.modifiers.new('t','SOLIDIFY'); s.thickness=ep; s.offset=0; o=link(me,mat(ROUGE,.88),par)
    o=peindre(o,lambda p:(1,1,1,0)); a=o.data.attributes['peint']; k=o.data.attributes['k']
    for i in range(len(o.data.vertices)): a.data[i].color=fn(k.data[i].value)
    return o
def langues(n,h,ph=0.): return lambda u:-h*(abs(math.sin((u+ph)*math.pi*n))**.55)*(.7+.3*math.sin(u*23+ph*7))+h*.35
def etoile(par,p,n,r,c):
    pts=[(r*(1 if k%2==0 else .42)*math.sin(k*math.pi/5),r*(1 if k%2==0 else .42)*math.cos(k*math.pi/5)) for k in range(10)]
    e=poly(pts,.04,c,par,bevel=0,loc=tuple(p+n*.006)); e.rotation_euler=n.to_track_quat('-Y','Z').to_euler()
def coul(o): return '#'+o.data.materials[0].name[2:8]
def morceaux(e,c=None): return [o for o in e.children if o.type=='MESH' and o.data.materials and (c is None or coul(o)==c)]
def oter(*L):
    for o in L: D.objects.remove(o)
def milieu(o): bpy.context.view_layer.update(); return sum((Vector(p) for p in o.bound_box),Vector())/8
def orr(): return mat('#d9a13a',.36,.75)
# ---------------------------------------------------------------- GUERRIER : le Chevalier Bélier
HEAUME=[(.352,-.33),(.367,-.1),(.377,.1),(.352,.27),(.22,.36),(.02,.39)]
def dessus(y):
    """hauteur du heaume à la distance y de son axe"""
    for (r0,z0),(r1,z1) in zip(HEAUME[2:],HEAUME[3:]):
        if abs(y)>=r1: return z0+(z1-z0)*max(0,min(1,(r0-abs(y))/(r0-r1)))
    return .39
def corne(h,s,stops,t):
    """part de la tempe, s'enroule vers l'extérieur, la pointe revient vers l'avant"""
    n=45; P=[];W=[]
    for i in range(n):
        u=i/(n-1); a=math.radians(138-305*u); r=.185*t*(1-.36*u+.5*max(0,u-.7)); P.append((s*(.30+.13*t+.95*r*math.cos(a)),.05-.24*u-.16*max(0,u-.6)+.10*math.cos(a)*(1-u),.13+1.08*r*math.sin(a))); W.append(.115*t*(1-u)**.8*(.86+.17*abs(math.sin(u*math.pi*11))**.5)+.008)
    L=[Vector(p) for p in P]
    def fn(p): i=min(range(n),key=lambda i:(L[i]-p).length_squared); u=i/(n-1); q=.6+.4*min(1,1.2*abs(math.sin(u*math.pi*11))**.5); c=fondu(stops,u); return (*(x*q for x in c[:3]),c[3])
    peindre(tuyau(P,W,mat('#ecdcb4',.6),h,10),fn)
def cimier(h,S,feu,t=1.):
    ys=[-.2,-.1,0,.1,.2,.29]; Z=[dessus(y) for y in ys]
    A,B=courbe([(0,y,z-.012) for y,z in zip(ys,Z)],[.055*t]*6,12); tuyau(A,B,orr(),h,8)
    if not feu:
        P=[(0,y*1.12,z+.12*t+.10*t*math.sin(math.pi*(i+.6)/6)) for i,(y,z) in enumerate(zip(ys,Z))]+[(0,.44,.13),(0,.5,-.02)]; A,B=courbe(P,[x*t for x in(.07,.14,.175,.185,.17,.14,.09,.01)],22)
        C=('#5e1516',ROUGE,'#d8483a'); o=tuyau(A,B,mat(ROUGE,.9),h,12); o.scale=(.62,1,1); peindre(o,lambda p:fondu([(0,C[0],0),(.5,C[1],0),(1,C[2],.05)],(p.z-.25)/.42)); return
    fl=[(0,'#6e1816',0),(.4,'#c0352b',0),(.62,'#d8483a',.05),(.8,S[1],.55),(1,S[0],.9)]
    for i,(y,z) in enumerate(zip(ys,Z)):
        H=(.2,.32,.42,.4,.32,.24)[i]*t; q=.12+.05*i; x=.03*(-1)**i; w=.105*t; b=Vector((0,y,z+.01))
        meche(h,[b+Vector((0,0,-.05)),b+Vector((x*.2,-.1*q,H*.3)),b+Vector((x*.6,.25*q,H*.62)),b+Vector((x,q,H))],[w*.8,w,w*.55,.006],fl,10,9)
def laine(b,cols,lueur=None):
    for k in range(2):
        for i in range(12):
            a=2*math.pi*(i+.5*k)/12; rr=.37-.035*k; t=.1*R.uniform(.88,1.12); o=sph((rr*math.cos(a),rr*math.sin(a)*.92,.5+.075*k),(t,t,t*.9),mat(cols[(i*2+k)%len(cols)],.95),b,seg=8,sub=0)
            if lueur: c=lin(cols[(i*2+k)%len(cols)]); g=lin(lueur[0]); peindre(o,lambda p,c=c,g=g:(*(x+(y-x)*max(0,-p.z-.1)*lueur[1] for x,y in zip(c,g)),max(0,-p.z-.1)*lueur[1]*.6))
def guerrier(sort,k):
    """1 cornes et laine ; 2 laine blanche, cimier, or ; 3 acier laqué de rouge, pointes et ourlets allumés ; 4 et 5 plus grand, plus vif"""
    S=SORTS['guerrier'][sort]; r=chars.guerrier(); b,h,s_=r.body,r.head,r.shield; feu=k>=3; g=max(0,k-3)/2   # g : 0, .5, 1 aux paliers 3, 4, 5
    rouges=morceaux(b,ROUGE); vieille=max(rouges,key=lambda o:milieu(o).y); jupe=min(rouges,key=lambda o:milieu(o).y); plumet=morceaux(h,ROUGE)[0]; dome=max(morceaux(h,chars.LAQUE),key=lambda o:len(o.data.vertices)); fers=morceaux(b,IRON)
    cornes=[(0,'#6e1c18',0),(.42,'#a83a2a',0),(.60,'#b8472f',0),(.74,'#ecdcb4',0),(.82,'#fff3d2',0),(1,S[1],.15)] if not feu else [(0,'#6e1c18',0),(.42,'#a83a2a',0),(.62,'#b8472f',0),(.74-.02*g,'#f3e6c4',0),(.84-.03*g,S[2],.4),(.92-.03*g,S[1],.8),(1,S[0],1.)]   # laquées de rouge, pointe d'os allumée
    for s in(-1,1): corne(h,s,cornes,min(1.06,.84+.06*k))
    if k==1: laine(b,['#d8c9a8','#c9b792','#e6dabc'])
    elif k==2: laine(b,['#f1e8d2','#e2d5b6','#fbf4e2'])
    else: laine(b,['#8f2420','#74191a','#a92f28'])
    # frontal d'or, au-dessus du visage
    poly([(-.12,.02),(0,-.045),(.12,.02),(.075,.075),(0,.17),(-.075,.075)],.05,orr(),h,loc=(0,-.375,.15),rot=(12,0,0),bevel=.015); sph((0,-.405,.19),(.035,.03,.04),mat('#c23a2c' if S is BRAISE and not feu else S[1],.3,emit=1.2 if feu else 0.),h,seg=10,sub=0)
    lathe([(.0005,-1),(.7,-.92),(1,-.5),(1,.5),(.7,.92),(.0005,1)],orr(),b,loc=(0,-.285,.33),rot=(90,0,0),scale=(.105,.105,.05),seg=16,sub=0)
    oter(vieille); L=.86+.07*min(k,4); P=[(.62*L,.07),(.52,.2),(.4,.4),(.27,.61)]; l=.09+.04*g
    if k==1: tissu(b,P,(18,162),lambda u:.03*math.sin(u*19),lambda q:fondu([(0,S[2],0),(.07,S[2],0),(.1,'#7d1c1b',0),(.4,ROUGE,0),(1,ROUGE,0)],q))
    elif k==2: tissu(b,P,(18,162),lambda u:.03*math.sin(u*19),lambda q:(*lin('#d9a13a'),0) if q<.13 else fondu([(0,S[2],0),(.2,S[2],0),(.24,'#7d1c1b',0),(1,'#b5332b',0)],q))
    else: tissu(b,P,(18,162),langues(6,.2),lambda q:fondu(lisere(S,l,'#8a1f1c','#b02d26','#8a1f1c'),q))
    if k>=2:
        oter(plumet); cimier(h,S,feu,1.05+.1*g)
        for s in(-1,1):
            for j in range(3): lathe([(1.,-.4),(1.05,-.1),(.8,.45),(.0005,.75)],mat('#96261f',.4,.3) if feu and j<2 else orr(),b,scale=(.185-.03*j,.195-.03*j,.12),loc=(s*.33,0,.45+.065*j),rot=(0,s*30,0),seg=14,sub=0)
    if feu: peindre(jupe,lambda p:fondu(lisere(S,.12+.05*g,'#8a1f1c',ROUGE),(p.z-.03)/.4))
    for o in fers*feu+[dome]:   # acier laqué de rouge : le casque d'abord, toute l'armure ensuite
        M=dans(o,h if o is dome else b); peindre(o,lambda p,M=M:fondu([(0,'#7d1c1b',0),(.6,'#a32a24',0),(1,'#c23a2e',0)],((M@p).z+.33)/.72 if o is dome else (M@p).z/.7))
    if k>=2:     # bouclier
        torus((0,0,0),.345,.04,orr(),s_,rot=(90,0,0))
        torus((0,-.028,0),.30,.008+.002*k,mat(S[1],.4,emit=.5+.15*k),s_,rot=(90,0,0))   # filet à la couleur du sort
    return r
# ---------------------------------------------------------------- MAGE : la magie monte dans ses vêtements
def mage(sort,k):
    """robe violette ; l'ourlet et la pointe du chapeau s'allument, des étoiles s'y ajoutent, puis une petite cape"""
    S=SORTS['mage'][sort]; r=chars.mage(); b,h=r.body,r.head; t=(k-1)/(PALIERS-1)
    robe=max(morceaux(b,ROBE),key=lambda o:len(o.data.vertices)); bord,cone=sorted(morceaux(h,ROBE),key=lambda o:milieu(o).z); oter(morceaux(b,'#5a49a8')[0])
    MAUVE='#6a45b4'; VIO=('#5a3aa0','#46318c',ROBE)
    peindre(robe,lambda p:fondu([(0,MAUVE,0),(.6,'#46318c',0),(1,ROBE,0)],(p.z-.07)/.55),1)
    tissu(b,[(.385+.03*t,.05),(.36,.14),(.34,.21)],(0,360),langues(8,.07),lambda q:fondu(lisere(S,.15+.08*t,MAUVE,'#5a3aa0'),q),64,9,plis=.0)
    if k>=3: tissu(b,[(.43+.02*k,.36),(.36,.48),(.25,.60)],(0,360),langues(9,.05),lambda q:fondu([(0,'#a184e6',0),(.12,'#7d58cc',0),(1,'#4a3392',0)],q),64,10,plis=.012)   # petite cape mauve
    # bord du chapeau : du liseré à la braise entière
    M=dans(bord,h); Bo=lisere(S,.06+.04*t,*VIO)
    c0=milieu(bord); peindre(bord,lambda p:fondu(Bo,(.61-math.hypot(p.x,p.y))/.3),1)
    Po=lisere(S,.10+.04*t,MAUVE,*VIO)
    peindre(cone,lambda p:fondu(Po,1-((M@p).x+.25+(M@p).z)/1.35))
    if k>=2:
        n=(0,0,2,3,4,5)[k]; c=mat(S[0],emit=1.2)
        for o,par,L in((cone,h,[(-.16,.42),(.05,.52),(-.03,.30),(.13,.40),(-.20,.29),(.17,.25),(-.07,.56)]),(robe,b,[(-.13,.45),(.04,.24),(-.2,.27),(.2,.24),(.08,.46),(-.08,.17),(.24,.13)])):
            bpy.context.view_layer.update(); I=dans(o,par).inverted(); J=I.inverted()
            for dos in(1,-1):
                for i,(x,z) in enumerate(L[:n]):
                    ok,p,nn,_=o.ray_cast(I@Vector((x*dos,-2*dos,z)),(I.to_3x3()@Vector((0,dos,0))).normalized())
                    if ok: etoile(par,J@p,(J.to_3x3()@nn).normalized(),.036*(1.25 if i%2==0 else .85),c)
        for o in morceaux(b,'#c8772e'):
            q=.3+.7*t; peindre(o,lambda p:fondu([(0,S[1],.6*q),(.25*q,S[2],.1),(.25*q+.05,'#c8772e',0)],(p.z-.2)/.45))
    return r
LUMIERE=('#fff8d8','#ffd85e','#e8962a','#8a4a1c'); AURORE=('#fff0f2','#ffa6b8','#e4506e','#6e2244'); JADE=('#f0ffe8','#8df0a0','#2aa06a','#17503c')
VENIN=('#f4ffb8','#b8f23c','#5aa81e','#28501c'); SANG=('#ffd0b8','#ff5236','#c4121e','#4c0a1a'); SPECTRE=('#eafff4','#4dffaa','#12a878','#0e4a42'); OS=('#fffbea','#efdcae','#b08a54','#54402e'); FIESTA=('#fff0f8','#ff7ac8','#d8288e','#5e1650'); PIMENT=('#ffe08a','#ff7a2a','#d82a18','#6e1418')
SORTS.update(clerc={'priere':LUMIERE,'vague':PLUIE,'marteau_sacre':AURORE,'sanctuaire':JADE},archer={'givre':GIVRE,'explosive':BRAISE,'huile':VENIN,'pluie':LUMIERE},
 necromancien={'relever':SPECTRE,'lance_sang':SANG,'mare_sang':FIESTA,'sacrifice':OS,'morsure':VENIN,'vol_livre':ARCANE,'festin':BRAISE},musicien={'danse':FIESTA,'pinata':PIMENT,'grito':FOUDRE,'fiesta':VENT,'danse_macabre':SPECTRE,'berceuse':ARCANE,'bolero':SANG,'echo':GIVRE})
MORCEAUX.update(clerc=('tete','corps'),necromancien=('tete','corps'),archer=('tete','corps'),musicien=('tete','corps','bouclier'))
def tous(e): return [o for o in e.children_recursive if o.type=='MESH' and not any(p.name.startswith('visage') for p in anc(o))]
def anc(o):
    while o.parent: o=o.parent; yield o
def teint(o,art,fn,sub=0): M=dans(o,art); return peindre(o,lambda p:fn(M@p),sub)
# ---------------------------------------------------------------- CLERC (B) : la lumière monte dans l'aube, l'auréole grandit
def clerc(sort,k):
    S=SORTS['clerc'][sort]; r=chars.clerc(); b,h=r.body,r.head; t=(k-1)/4; BL='#39506b'; WH='#cfc4a8'; fl=mat(S[1],emit=1.4)
    tissu(b,[(.395+.03*t,.04),(.37,.14),(.345,.22)],(0,360),langues(9,.06),lambda q:fondu(lisere(S,.12+.05*t,'#e2d8bc',WH),q),64,9,plis=0)
    if k>=3: tissu(b,[(.41+.02*k,.34),(.36,.47),(.24,.60)],(0,360),langues(8,.05),lambda q:fondu([(0,'#e2d8bc',0),(.10,'#e2d8bc',0),(.16,'#4d6c92',0),(1,BL,0)],q),64,10,plis=.012)   # pèlerine bleue au bord crème
    halo=max((o for o in h.children if o.type=='MESH' and coul(o)=='#ffb52e'),key=lambda o:o.location.z); oter(halo)
    # l'auréole : plus épaisse, puis à rayons, puis double
    a=empty('au',h,(.03,0,.52),(14,-13,0)); R0=.205+.004*k; w=.024+.001*k
    torus((0,0,0),R0,w,mat('#ffb52e',emit=1.6),a)   # l'anneau reste doré, les rayons prennent la couleur du sort
    if k>=2:
        n=8 if k<4 else 12
        for i in range(n):
            q=2*math.pi*i/n; L=(.035+.008*k)*(1 if i%2==0 else .6); c=Vector((math.cos(q),math.sin(q),0)); meche(a,[c*(R0+w*.4),c*(R0+w+L*.5),c*(R0+w+L)],[.035,.026,.004],[(0,S[1],.9),(1,S[0],1.)],4,6)
    if k>=5: peindre(torus((0,0,.09),R0*.45,w*.7,fl,a),lambda p:(*lin(S[0]),1.))
    # cierges : de plus en plus nombreux, flammes de la couleur du sort
    for o in [o for o in b.children if o.type=='MESH' and coul(o)=='#ff9a2a']: o.scale=(.03+.004*k,.03+.004*k,.06+.01*k); peindre(o,lambda p:fondu([(0,S[1],1.),(1,S[0],1.1)],(p.z+.5)/1.5))
    for x,y,hh in((.17,.12,.16),(.31,.12,.09),(-.36,-.02,.13),(.36,-.02,.15))[:max(0,k-1)]:
        z=.55; cyl((x,y,z),.045,.035,hh,mat('#efe3c0',.5),b,seg=12,bevel=0); peindre(lathe([(.0005,-.5),(.6,-.2),(.5,.2),(.0005,1)],fl,b,loc=(x,y,z+hh+.04),scale=(.03+.004*k,.03+.004*k,.06+.01*k),seg=10),lambda p:fondu([(0,S[1],1.),(1,S[0],1.1)],(p.z+.5)/1.5))
    return r
# ---------------------------------------------------------------- NÉCROMANCIEN (B) : les âmes montent dans la robe, puis dans le crâne
def necromancien(sort,k):
    S=SORTS['necromancien'][sort]; r=necro.necromancien(); b,h=r.body,r.head; t=(k-1)/4; N,N2='#191a24','#2b2c3a'
    for o in [o for o in tous(b) if h not in anc(o) and not any(a in (r.handL,r.handR) for a in anc(o))]:
        c=coul(o)
        if c in(N,N2,'#a3182f'):
            haut=milieu(o).z>.7
            if haut: teint(o,b,lambda q,c=c:fondu(lisere(S,.05+.05*t,c),(1.09-q.z)/.5),1)
            else: teint(o,b,lambda q,c=c:fondu(lisere(S,.07+.07*t,c),(q.z-.02)/.65+.02*math.sin(8*math.atan2(q.y,q.x))),1)
        elif c=='#38ff9c': teint(o,b,lambda q:fondu([(0,S[2],.5),(.4,S[1],.9),(1,S[0],1.)],q.z/.6)); o.scale=tuple((1+.05*(k-1))*x for x in(.3,.3,1.6))
    cr=next(e for e in h.children if e.name.startswith('crane'))
    for o in [o for o in tous(cr)]:
        c=coul(o)
        if c=='#4a3d45': o_=milieu(o); teint(o,cr,lambda q:fondu([(0,c,0),(.62-.12*t,c,0),(.76-.12*t,S[2],.35),(.9-.1*t,S[1],.8),(1,S[0],1.)],(q.z-.18)/.44),1)
        elif c=='#38ff9c': peindre(o,lambda p:(*lin(S[0]),1.))
    if k>=3:     # flammes d'âme entre les cornes
        L=[(0,.0,.46,.075),(-.11,.04,.32,.06),(.11,.04,.36,.06),(-.05,.13,.40,.065),(.06,.14,.30,.06)][:2*k-4 if k<5 else 5]
        for x,y,H,w in L: H*=.62+.38*t; meche(cr,[(x,y,.24),(x*1.35,y-.02,.30+H*.3),(x*1.0,y+.03,.30+H*.62),(x*1.7+.03,y+.10,.30+H)],[w,w*1.1,w*.55,.005],[(0,S[3],.1),(.4,S[2],.4),(.8,S[1],.8),(1,S[0],1.)],9,8)
    return r
# ---------------------------------------------------------------- ARCHER (C) : le Cerf de la forêt
def feuille(par,a,z0,r0,l,pente,w,stops):
    c=Vector((math.cos(a),math.sin(a),0)); A=c*r0+Vector((0,0,z0)); B=c*(r0+l*math.cos(pente))+Vector((0,0,z0-l*math.sin(pente))); return meche(par,[A,A.lerp(B,.4)+Vector((0,0,.03)),A.lerp(B,.75)+Vector((0,0,.02)),B],[w*.6,w,w*.7,.005],stops,6,6,.5)
def bois(h,s,stops,t,n):
    """ramure : un merrain et n andouillers"""
    P=[(s*.17,.02,.20),(s*.31,.05,.36),(s*.46*t,.09,.50),(s*.50*t,.08,.70*t)]; W=[.062,.056,.045,.008]; z=lambda p:(p.z-.2)/(.5*t); A,B=courbe(P,W,14); peindre(tuyau(A,B,mat('#b89a6a',.7),h,8),lambda p:fondu(stops,z(p)))
    for (u,dx,dy,dz) in((5,.13,-.10,.13),(9,.17,-.05,.10),(3,-.02,-.16,.12),(11,-.08,-.06,.15))[:n]:
        a=A[u]; Q=[a,a+Vector((s*dx*.55,dy*.6,dz*.4)),a+Vector((s*dx,dy,dz))*t]; C,D_=courbe(Q,[.042,.036,.006],7); peindre(tuyau(C,D_,mat('#b89a6a',.7),h,7),lambda p:fondu(stops,z(p)+.12))
def archer(sort,k):
    S=SORTS['archer'][sort]; r=chars.archer(); b,h=r.body,r.head; g=max(0,k-3)/2; feu=k>=3; V,V2='#3f6135','#27402a'
    vieille=max(morceaux(b,V),key=lambda o:milieu(o).y); jupe=morceaux(b,V2)[0]; ech=morceaux(b,'#9c3b2c')[0]; L=.88+.06*min(k,4); oter(vieille)
    oreilles=[o for o in morceaux(h,V) if o.data.vertices and abs(milieu(o).x)>.12]; oter(*oreilles)
    bo=[(0,'#6e5236',0),(.5,'#a88a5c',0),(1,'#e6d4a6' if k==1 else S[1],.0 if k==1 else .25)]; ch=[(0,'#6e5236',0),(.45,'#b8996a',0),(.72-.08*g,'#d8c294',0),(.84-.08*g,S[2],.4),(.98-.05*g,S[1],.8),(1.2,S[0],1.)]
    for s in(-1,1):
        bois(h,s,ch if feu else bo,min(1.08,.84+.05*k),min(4,1+(k+1)//2)); a=1 if s<0 else -1
        meche(h,[(s*.27,.0,.06),(s*.40,.03,.09),(s*.50,.05,.03)],[.07,.075,.008],[(0,V,0),(1,'#6d9a50',0)],7,8,.6)   # vraies oreilles de cerf
    for o in morceaux(h,V): teint(o,h,lambda q:fondu([(0,'#2f4c2a',0),(1,'#5c8a46' if feu else '#547a42',0)],(q.z+.25)/.55),1)
    P=[(.62*L,.08),(.5,.24),(.38,.44),(.24,.62)]
    if k==1: tissu(b,P,(-30,210),langues(9,.10),lambda q:fondu([(0,'#7a9a4a',0),(.25,V,0),(1,'#35552e',0)],q),54)
    elif k==2: tissu(b,P,(-30,210),langues(9,.12),lambda q:(*lin('#d9a13a'),0) if q<.1 else fondu([(0,S[2],0),(.18,S[2],0),(.22,'#4f7a3e',0),(1,V,0)],q),54)
    else: tissu(b,P,(-30,210),langues(9,.16),lambda q:fondu(lisere(S,.045+.02*g,'#35582e','#558542','#3f6135'),q),54)
    # col de feuilles
    n=11; C1=[(0,'#4c7038',0),(1,'#a8c25a',0)] if k==1 else [(0,'#4c7038',0),(.75,'#a8c25a',0),(1,S[1],.15)] if k==2 else [(0,'#426a34',0),(.72,'#8fbf52',0),(.93,S[2],.3),(1,S[1],.7+.2*g)]
    oter(ech)
    for j in range(2 if k<3 else 3):
        for i in range(n): feuille(b,2*math.pi*(i+.5*j)/n,.60+.035*j,.13,.27-.045*j,math.radians(42-8*j),.062,C1)
    if k>=2: torus((0,-.235,.55),.06,.018,orr(),b,rot=(80,0,0)); sph((0,-.25,.55),(.05,.03,.05),mat(S[1],.3,emit=.5 if not feu else 1.3),b,seg=12,sub=0)
    if feu: teint(jupe,b,lambda q:fondu(lisere(S,.12+.05*g,V,V2),(q.z-.12)/.25),1)
    return r
# ---------------------------------------------------------------- MUSICIEN (C) : la grande tenue de fête
def musicien(sort,k):
    S=SORTS['musicien'][sort]; r=chars.musicien(); b,h,c=r.body,r.head,r.shield; g=max(0,k-3)/2; feu=k>=3
    # frange de pompons au bord du poncho
    n=16
    for i in range(n):
        a=2*math.pi*i/n; co=['#f2b632','#2aa79a','#1c9db0','#b8321f'][i//2%4 if i%2 else 1] if k==1 or i%4 else S[1]; e=.0 if k<2 else .25 if k==2 else .8; o=sph((.47*math.cos(a),.47*math.sin(a),.125),(.05,.05,.055),mat(co,.9),b,seg=8,sub=0); peindre(o,lambda p,co=co,e=e,i=i:(*lin(co),e if i%4==0 else 0))
    if k>=2:     # noeud de fête sur le foulard, épaulettes à franges d'or
        for s in(-1,1):
            lathe([(1.,-.3),(1.03,-.05),(.75,.5),(.0005,.8)],mat('#1a8a9a',.8),b,loc=(s*.27,.0,.55),rot=(0,s*30,0),scale=(.15,.16,.12),seg=14,sub=0)
            for i in range(5): a=math.radians((-90 if s>0 else 90)+(i-2)*34+(90 if s>0 else 90)); x=s*(.31+.10*abs(math.cos(a))); y=.15*math.sin(a); meche(b,[(x,y,.54),(x+s*.03,y*1.1,.47),(x+s*.03,y*1.1,.40)],[.028,.03,.02],[(0,'#d9a13a',0),(1,S[1] if feu else '#e8b040',.7 if feu else 0)],4,6)
    # le chapeau : pompons, ruban, puis braise sur le bord
    bord=[o for o in c.children if o.type=='MESH' and coul(o)==chars.FEUTRE]
    if k>=2:
        for o in bord:
            teint(o,c,lambda q:(*lin(chars.FEUTRE),0) if math.hypot(q.x,q.y)<.27 else fondu([(0,S[1],.6 if feu else .1),(.06+.02*g,S[2],.2 if feu else 0),(.10+.03*g,'#2cb3c2',0),(1,'#178699',0)],(.56-math.hypot(q.x,q.y))/.3),1)
        for o in c.children:
            if o.type=='MESH' and coul(o) in('#b8321f','#f2b632','#2f8f4e','#2aa79a') and o not in bord: j=round(o.location.x*50+o.location.y*31); peindre(o,lambda p,j=j:(*lin((S[1],'#e8b040','#b8321f')[j%3]),(.75 if feu else .1) if j%3==0 else 0))
    F=8 if k<4 else 11     # fleurs de papier autour de la calotte
    for i in range(F if k>1 else 5):
        a=2*math.pi*i/F-math.pi/2 if k>1 else math.radians(-90+(i-2)*36); R1=.30; fc=(S[1] if i%4==0 else ('#2aa79a','#f2b632','#2aa79a')[i%3]) ; p=Vector((R1*math.cos(a),R1*math.sin(a),.105)); w=.056+.003*k
        for j in range(5): q=2*math.pi*j/5; u=Vector((-math.sin(a),math.cos(a),0)); o=sph(tuple(p+u*w*.8*math.cos(q)+Vector((0,0,w*.8*math.sin(q)))),(w*.62,w*.62,w*.62),mat(fc,.8),c,seg=7,sub=0); peindre(o,lambda p,fc=fc:(*lin(fc),(.15 if not feu else .6)*(fc==S[1])))
        sph(tuple(p*1.13+Vector((0,0,-.012))),(w*.45,)*3,mat('#ffe08a',.6),c,seg=7,sub=0)
    if k>=2:     # éventail de plumes planté dans le ruban, à l'arrière
        n=(0,0,3,3,4,4)[k]
        for i in range(n):
            a=(i-(n-1)/2)*.27; H=.25+.028*k-.05*abs(i-(n-1)/2); d=Vector((math.sin(a),.28,math.cos(a))); p=Vector((.10*math.sin(a)*2,.20,.10)); st=[(0,'#14768a',0),(.5,'#1c9db0',0),(.62,'#2cb3c2',0),(.74,S[2],.05 if not feu else .4),(1,S[1],.15 if not feu else .8)]
            meche(c,[p,p+d*H*.45,p+d*H*.85,p+d*H*1.12],[.028,.058,.06,.012],st,9,8,.55)
    return r
HEROS={'guerrier':guerrier,'mage':mage,'clerc':clerc,'archer':archer,'necromancien':necromancien,'musicien':musicien}
# ---------------------------------------------------------------- export
TRIANGLES={'tete':2900,'corps':2700,'bouclier':1100}; TRIANGLES_DE={('musicien','bouclier'):3400,('musicien','tete'):1000,('musicien','corps'):2300}   # TRIANGLES_DE : exceptions, (héros, morceau)
def assemble(X,objs,dg,piv,sc):
    """comme export_ue.gather, en gardant la peinture des sommets"""
    V=[];F=[];C=[]
    for o in objs:
        ev=o.evaluated_get(dg); me=ev.to_mesh(); M=o.matrix_world; flip=M.determinant()<0; n=len(V); a=me.attributes.get('peint'); fixe=X.props(o.data.materials[0])
        for i,v in enumerate(me.vertices): p=(M@v.co-piv)*sc; V.append((-p.x,p.y,p.z)); C.append(X.peinture(a.data[i].color) if a else fixe)
        for f in me.polygons: t=[n+i for i in f.vertices]; F.append(t if flip else t[::-1])
        ev.to_mesh_clear()
    me=D.meshes.new('j'); me.from_pydata(V,[],F); a=me.attributes.new('peint','FLOAT_COLOR','POINT')
    for i,c in enumerate(C): a.data[i].color=c
    me.update(); return me
def exporter(nom,sorts=None,paliers=None):
    import export_ue as X; from mathutils.bvhtree import BVHTree
    noeuds=[];man=[]; NOMS={v:k for k,v in X.NOM.items() if k not in('handR','handL')}; sc=X.H[nom]/X.HEAD[nom]; mir=lambda p:Vector((-p.x,p.y,p.z))
    for sort in sorts or SORTS[nom]:
        for k in paliers or range(1,PALIERS+1):
            reset(); lib.R.seed(7); r=HEROS[nom](sort,k); bpy.context.view_layer.update(); dg=bpy.context.evaluated_depsgraph_get()
            art={e:n for n,e in r.items() if hasattr(e,'type') and e.type=='EMPTY' and n in X.NOM and n!='root'}
            def tenu(o):
                o=o.parent
                while o is not None and o not in art and not o.name.startswith('visage'): o=o.parent
                return art.get(o)
            for mo in MORCEAUX[nom]:
                e=r[NOMS[mo]]; objs=[o for o in D.objects if o.type=='MESH' and tenu(o)==NOMS[mo] and not any(n in o.name for n in('visage',))]; piv=e.matrix_world.translation.copy()
                me=assemble(X,objs,dg,piv,sc); bvh=BVHTree.FromPolygons([v.co+mir(piv*sc) for v in me.vertices],[p.vertices[:] for p in me.polygons]); n=X.tris(me)
                d=X.bake(me,None,min(1,TRIANGLES_DE.get((nom,mo),TRIANGLES[mo])/n),mir(piv*sc),bvh,False,len(nom)); w=mir(piv*sc); piece=f'{mo}_{sort}_{k}'
                noeuds.append((piece,None,tuple(w),d)); man.append({'nom':piece,'parent':mo,'pivot_parent_m':[0,0,0],'pivot_monde_m':[round(c,4) for c in w],'triangles':len(d[4])//3,'visible_au_depart':False})
    return noeuds,man
def ecrire(nom,noeuds,man):
    import export_ue as X,os
    os.makedirs(X.OUT+'parures',exist_ok=True); X.glb(f'{X.OUT}parures/tenues_{nom}.glb',[(a,b,Vector(t),d) for a,b,t,d in noeuds])
    return {'fichier':f'parures/tenues_{nom}.glb','triangles_affiches':max(m['triangles'] for m in man),'hauteur_totale_m':0,'objets':man}
if __name__=='__main__':
    import sys,json,os,pickle,subprocess,tempfile; from concurrent.futures import ThreadPoolExecutor
    if sys.argv[1:2]==['--un']: pickle.dump(exporter(sys.argv[2],[sys.argv[3]]),open(sys.argv[4],'wb')); sys.exit()
    f=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','manifest.json'); L=(sys.argv[1] if len(sys.argv)>1 else ','.join(HEROS)).split(',')
    M=json.load(open(f,encoding='utf-8'))
    with tempfile.TemporaryDirectory() as tmp:
        def un(a): p=os.path.join(tmp,'_'.join(a)); subprocess.run([sys.executable,os.path.abspath(__file__),'--un',*a,p],check=True); return pickle.load(open(p,'rb'))   # un sort par processus
        for n in L:
            with ThreadPoolExecutor(4) as pool: A=list(pool.map(un,[(n,s) for s in SORTS[n]]))
            e=ecrire(n,[x for a in A for x in a[0]],[x for a in A for x in a[1]]); M['fichiers']=[x for x in M['fichiers'] if x['fichier']!=e['fichier']]+[e]; print('OK',n,[(o['nom'],o['triangles']) for o in e['objets']])
    json.dump(M,open(f,'w',encoding='utf-8'),ensure_ascii=False,indent=1)
