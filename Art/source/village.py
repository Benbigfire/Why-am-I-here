"""Le village western avant le train : façades, enseignes, gare, mobilier des intérieurs et objets de la rue.
Mètres. Une façade regarde vers -Y, sa face est à y=0 et le bâtiment est derrière (+Y) ; la porte est à x=0. Un meuble mural a son dos à y=0.
Règle de couleur du jeu : des bois ternes et des peintures passées, une couleur vive = un joueur. Un seul détail ridicule par objet.
Export : python3 village.py [nom1,nom2]"""
from train import *
q=random.Random(1)
SOMBRE='#1b1620'; CHAUD='#ffb65a'; PEINT={'rouge':'#7a3d34','bleu':'#45565e','vert':'#5a664a','ocre':'#94743f','creme':'#a3906c','violet':'#3f3546','brique':'#8a5a44','blanc':'#a59f92'}
def teinte(c,k):
    r,g,b=[int(c[i:i+2],16) for i in(1,3,5)]; return '#%02x%02x%02x'%tuple(max(0,min(255,int(v*k))) for v in(r,g,b))
def pl(p,loc,s,c,n=0,wob=.012,rot=(0,0,0),var=.12):
    """une planche légère : quelques anneaux sur sa longueur, un peu tordue ; sa couleur varie à peine"""
    k=max(range(3),key=lambda i:s[i]); n=n or max(1,min(5,int(s[k]/.7))); a,b=[i for i in range(3) if i!=k]; v=[];f=[]
    for i in range(n+1):
        o=[q.uniform(-wob,wob) for _ in range(2)]
        for u,w in((-1,-1),(1,-1),(1,1),(-1,1)):
            t=[0,0,0]; t[k]=s[k]*(i/n-.5); t[a]=u*s[a]/2+o[0]; t[b]=w*s[b]/2+o[1]; v.append(t)
    for i in range(n):
        for j in range(4): z=(j+1)%4; f.append((i*4+j,i*4+z,i*4+4+z,i*4+4+j))
    f+=[(3,2,1,0),tuple(n*4+j for j in range(4))]
    o=mesh(v,f); bpy.context.view_layer.update(); import bmesh; m=bmesh.new(); m.from_mesh(o.data); bmesh.ops.recalc_face_normals(m,faces=m.faces); m.to_mesh(o.data); m.free()
    return link(o,mat(teinte(c,1+q.uniform(-var,var)),.88,scale=3),p,loc=loc,rot=rot)
def texte(p,t,loc,h,c,larg=None,rot=(90,0,0),ep=.03,emit=0.):
    """des lettres épaisses, posées à plat contre un panneau qui regarde vers -Y"""
    cu=D.curves.new('t','FONT'); cu.body=t; cu.size=1; cu.extrude=ep; cu.offset=.022; cu.resolution_u=2; cu.align_x='CENTER'; cu.align_y='CENTER'
    o=D.objects.new('t',cu); bpy.context.scene.collection.objects.link(o); bpy.context.view_layer.update(); me=D.meshes.new_from_object(o.evaluated_get(bpy.context.evaluated_depsgraph_get())); D.objects.remove(o); me.materials.clear()
    w=max(v.co.x for v in me.vertices)-min(v.co.x for v in me.vertices); g=max(v.co.y for v in me.vertices)-min(v.co.y for v in me.vertices); k=h/g; kx=min(k*1.15,larg/w) if larg else k
    return link(D.objects.new('t',me),mat(c,emit=emit) if emit else mat(c,.7,scale=4),p,loc=loc,rot=rot,scale=(kx,k,1))
def bardage(p,x0,x1,z0,z1,y,c,h=.3,trous=(),ep=.06,cote=None):
    """mur de planches couchées, avec des trous (x0,x1,z0,z1) ; cote : x du mur s'il est de côté (alors x0..x1 est en y)"""
    n=max(1,round((z1-z0)/h)); H_=(z1-z0)/n
    for i in range(n):
        za=z0+H_*i; zb=za+H_; bouts=[(x0,x1)]
        for a,b,c0,d in trous:
            if zb>c0+.02 and za<d-.02: bouts=[s for u,w in bouts for s in((u,min(w,a)),(max(u,b),w)) if s[1]-s[0]>.03]
        for u,w in bouts:
            l=(w-u); m=(u+w)/2
            if cote is None: pl(p,(m,y,(za+zb)/2),(l,ep,H_*.96),c)
            else: pl(p,(cote,m,(za+zb)/2),(ep,l,H_*.96),c)
def fenetre(p,x,z,w=.95,h=1.35,y=0.,cadre=CREME,lum=True,rideau=None,casse=False,volet=None):
    pl(p,(x,y-.05,z),(w,.03,h),SOMBRE,n=1,wob=0) if not lum else box((x,y-.05,z),(w,.03,h),lueur('#c9782f',.55),p,bevel=0)
    for s in(-1,1): pl(p,(x+s*w/2,y-.06,z),(.11,.12,h+.2),cadre,n=1); pl(p,(x,y-.06,z+s*h/2),(w+.24,.13,.11),cadre,n=1)
    pl(p,(x,y-.03,z),(.05,.05,h),cadre,n=1); pl(p,(x,y-.03,z+.1),(w,.05,.05),cadre,n=1); pl(p,(x,y-.13,z-h/2-.04),(w+.34,.24,.07),cadre,n=1)
    if rideau: poly([(x-w/2,z+h/2),(x-w/2,z-h*.1),(x-w*.12,z+h/2)],.02,mat(rideau,.9),p,loc=(0,y-.08,0),bevel=0); poly([(x+w/2,z+h/2),(x+w*.12,z+h/2),(x+w/2,z-h*.25)],.02,mat(rideau,.9),p,loc=(0,y-.08,0),bevel=0)
    if casse: [pl(p,(x,y-.12,z-.2+.34*i),(w+.35,.05,.2),GRIS[i],rot=(0,q.uniform(-14,14),0)) for i in range(2)]
    if volet:
        for s in(-1,1): pl(p,(x+s*(w/2+.33),y-.07,z+(-.05 if s>0 else 0)),(.46,.05,h),volet,n=1,rot=(0,(5 if s>0 else 0),0)); [pl(p,(x+s*(w/2+.33),y-.105,z+dz),(.4,.03,.06),teinte(volet,.7),n=1) for dz in(-.4,0,.4)]
def porte(p,x=0,w=1.3,h=2.25,y=0.,c='#5a3a28',vitre=True,cadre=CREME):
    y-=.07; pl(p,(x,y+.03,h/2),(w,.06,h),c,n=2)
    for s in(-1,1): pl(p,(x+s*(w/2+.06),y-.05,h/2+.05),(.14,.16,h+.1),cadre,n=2)
    pl(p,(x,y-.05,h+.1),(w+.4,.18,.16),cadre,n=1)
    if vitre: box((x,y+.01,h*.68),(w*.62,.04,h*.36),lueur('#c9782f',.5),p,bevel=0); pl(p,(x,y-.02,h*.68),(.05,.05,h*.36),cadre,n=1)
    pl(p,(x,y,h*.26),(w*.66,.05,h*.32),teinte(c,1.25),n=1); sph((x+w*.38,y-.05,h*.46),(.05,.05,.05),laiton(),p,seg=8)
def corniche(p,W,z,c,y=0.,mod=True):
    pl(p,(0,y-.1,z),(W+.3,.36,.16),c); pl(p,(0,y-.06,z-.16),(W+.14,.22,.12),teinte(c,.8))
    if mod:
        n=int(W/.85)
        for i in range(n): pl(p,(-W/2+W/n*(i+.5),y-.09,z-.3),(.12,.2,.2),c,n=1)
def auvent(p,W,z,c,prof=.85,x=0.):
    """petit toit de planches au-dessus du trottoir, court : il ne cache personne"""
    n=int(W/.45)
    for i in range(n): pl(p,(x-W/2+W/n*(i+.5),-prof/2,z-.02),(W/n*.97,prof+.1,.05),c,n=2,rot=(14,0,0),wob=.02)
    pl(p,(x,-prof,z-.16),(W+.1,.1,.14),teinte(c,.7))
    for s in(-1,1): tube([(x+s*(W/2-.15),0,z-.75),(x+s*(W/2-.15),-prof+.12,z-.2)],.05,mat(teinte(c,.75),.88),p,res=1)
def corps(p,W,H,prof,c,toit='#4a3a38',haut=0.):
    """les côtés et le toit derrière la façade ; haut : ce dont la façade dépasse"""
    h=H-haut
    for s in(-1,1): bardage(p,.05,prof,0,h,0,teinte(c,.86),h=.42,cote=s*(W/2-.04)); pl(p,(s*(W/2),.02,H/2-.02),(.17,.17,H),teinte(c,.7))
    for i in range(int(W/.6)): pl(p,(-W/2+.3+.6*i+.0,prof/2,h+.05),(.58,prof+.3,.06),toit,n=2,rot=(-5,0,0),wob=.02)
    pl(p,(0,prof,h/2),(W,.05,h),teinte(c,.6),n=2)
def panneau_nom(p,t,W,z,h,fond,encre,y=-.1):
    n=max(2,round(h/.32))
    for i in range(n): pl(p,(0,y,z-h/2+h/n*(i+.5)),(W+q.uniform(-.05,.05),.07,h/n*.97),fond,var=.06)
    for s in(-1,1): pl(p,(0,y-.03,z+s*h/2),(W+.12,.12,.09),teinte(fond,.62)); pl(p,(s*W/2,y-.03,z),(.1,.12,h),teinte(fond,.62),n=1)
    texte(p,t,(0,y-.05,z),h*.56,encre,larg=W*.84)
def droit(f):
    """annule le miroir de l'export : les mots se lisent dans le bon sens"""
    def g(): r=f(); r.root.scale=(-1,1,1); return r
    return g
# ---------------------------------------------------------------- FAÇADES
def saloon():
    r=base('saloon'); b=r.body; W=11.8; c=PEINT['rouge']; trous=[(-.85,.85,0,2.45)]
    bardage(b,-W/2,W/2,0,7.2,0,c,h=.36,trous=trous)
    corps(b,W,7.2,5.2,c,haut=1.3); corniche(b,W,7.3,CREME)
    poly([(-2.6,7.35),(2.6,7.35),(2.1,8.2),(.9,8.45),(0,8.9),(-.9,8.45),(-2.1,8.2)],.16,mat(teinte(c,.9),.85,scale=2),b,bevel=.02); torus((0,-.12,8.05),.3,.07,laiton(),b,rot=(90,0,0))
    panneau_nom(b,'SALOON',7.4,6.05,1.25,'#4a2622','#e2c48a')
    for x in(-4.6,-2.6,2.6,4.6): fenetre(b,x,4.25,rideau='#8c6a6a' if abs(x)>3 else None,volet=None)
    for x in(-3.9,3.9): fenetre(b,x,1.55,1.9,1.5)
    # l'entrée est noire et chaude ; les battants sont un modèle à part, ils bougent
    box((0,.5,1.25),(1.7,.05,2.5),lueur('#a85a22',.4),b,bevel=0)
    for s in(-1,1): pl(b,(s*.95,-.05,1.3),(.18,.2,2.6),CREME)
    pl(b,(0,-.05,2.6),(2.3,.22,.2),CREME); auvent(b,W-.4,3.15,'#6d4a34')
    # détail ridicule : quelqu'un est déjà passé par la fenêtre
    for k,(x,z,a) in enumerate(((3.5,1.75,20),(4.15,1.3,-35),(3.8,2.05,70))): pl(b,(x,-.05,z),(.05,.05,.7),'#c9b98f',n=1,rot=(0,a,0))
    for s in(-1,1): e=empty('b',b,(4.35+.13*s,-.45,1.35),(70,0,s*8)); cyl((0,0,0),.09,.1,.55,mat('#4a3040',.85),e,seg=10); box((0,-.05,.62),(.17,.34,.15),leath(),e,bevel=.04)
    for x in(-1.6,1.6): lanterne(b,(x,-.35,2.55),1.1,0)
    return r
def battant():
    """un battant de saloon : son gond est à x=0, il s'étend vers +X"""
    r=base('battant'); b=r.body; c='#7d5a3a'; W=.8
    for z in(.62,1.95): pl(b,(W/2,0,z),(W,.07,.16),c,n=2)
    for x in(.06,W-.06): pl(b,(x,0,1.28),(.12,.075,1.45),c,n=2)
    for i in range(8): pl(b,(W/2,0,.78+.15*i),(W-.22,.05,.1),teinte(c,.82),n=1,rot=(28,0,0))
    poly([(0,2.03),(W,2.03),(W,2.32),(W*.55,2.12),(.1,2.1)],.07,mat(teinte(c,.9),.85),b,bevel=.01); return r
def sherif():
    r=base('sherif'); b=r.body; W=8.4; c=PEINT['bleu']
    bardage(b,-W/2,W/2,0,5.0,0,c,trous=[(-.65,.65,0,2.25)],h=.34); corps(b,W,5.0,4.6,c,haut=.9); corniche(b,W,5.1,GRIS[2])
    porte(b,cadre=GRIS[2],vitre=False,c='#3f3230'); panneau_nom(b,'SHÉRIF',5.2,4.05,1.,'#2b323a','#dcc79a')
    for x in(-2.6,2.6):
        fenetre(b,x,1.6,1.3,1.2,cadre=GRIS[2]); [cyl((x-.5+.25*i,-.05,1.),.03,.03,1.2,fonte(),b,seg=8) for i in range(5)]
    auvent(b,W-.6,3.05,GRIS[1])
    e=empty('etoile',b,(0,-.12,5.75)); P=[]
    for i in range(10): a=pi/2+i*pi/5; R_=.62 if i%2==0 else .27; P.append((R_*cos(a),R_*sin(a)))
    poly(P,.12,laiton(),e,bevel=.03); [sph((.62*cos(pi/2+i*2*pi/5),0,.62*sin(pi/2+i*2*pi/5)),(.08,.08,.08),laiton(),e,seg=8) for i in range(5)]
    e.rotation_euler[1]=.3  # l'étoile a perdu un clou
    # le fauteuil à bascule, avec son trou de balle au bon endroit
    e=empty('f',b,(2.2,-.62,0),(0,0,-20)); [pl(e,(x,.0,.5),(.07,.5,.06),PLANCHES[1]) for x in(-.28,0,.28)]; [pl(e,(x,.27,.95),(.13,.05,.95),PLANCHES[2],n=2,rot=(-12,0,0)) for x in(-.24,0,.24)]
    for s in(-1,1): tube([(s*.3,-.45,.12),(s*.3,0,.03),(s*.3,.5,.14)],.035,wood(),e,res=1); pl(e,(s*.3,-.2,.27),(.06,.06,.5),PLANCHES[0],n=1); pl(e,(s*.3,.2,.27),(.06,.06,.5),PLANCHES[0],n=1)
    return r
def pompes():
    r=base('pompes'); b=r.body; W=8.; c=PEINT['violet']
    bardage(b,-W/2,W/2,0,5.2,0,c,trous=[(-.7,.7,0,2.35)],h=.34); corps(b,W,5.2,4.6,c,toit='#2f2a34',haut=.9)
    porte(b,w=1.4,h=2.35,c='#2c2430',cadre=GRIS[0]); panneau_nom(b,'POMPES FUNÈBRES',6.6,4.2,.95,'#2a2430','#b9ad98')
    poly([(-W/2-.1,5.2),(W/2+.1,5.2),(0,7.)],.2,mat('#4a3f52',.88,scale=2),b,bevel=.03); corniche(b,W,5.25,'#5d5265',mod=False)
    # un crâne tient le fronton
    e=empty('c',b,(0,-.18,5.85),(0,0,0),.42); skull(e,bone())
    for x in(-2.5,2.5): fenetre(b,x,1.6,1.4,1.3,cadre=GRIS[0],lum=x<0,rideau='#241d2a')
    auvent(b,W-.4,3.05,'#3b3340')
    # la réclame : un cercueil à essayer, avec une petite fenêtre et un oreiller
    e=empty('k',b,(2.9,-.35,0),(-8,0,6)); cercueil_forme(e,'#6b4a35',ouvert=True); box((0,.02,1.72),(.42,.14,.3),mat('#b8b0a4',.95),e,bevel=.05); return r
def cercueil_forme(p,c,ouvert=False):
    P=[(-.27,.02),(.27,.02),(.42,1.45),(.27,2.05),(-.27,2.05),(-.42,1.45)]
    if not ouvert: poly(P,.42,mat(c,.85,scale=3),p,loc=(0,.21,0),bevel=.03); poly([(x*.86,.09+z*.94) for x,z in P],.05,mat(teinte(c,1.15),.85,scale=3),p,loc=(0,-.02,0),bevel=.015); box((0,-.06,1.42),(.34,.04,.07),laiton(),p,bevel=.01); box((0,-.06,1.35),(.07,.04,.5),laiton(),p,bevel=.01); return
    poly(P,.05,mat(teinte(c,.55),.9),p,loc=(0,.4,0),bevel=0)
    for i in range(6): (xa,za),(xb,zb)=P[i],P[(i+1)%6]; l=math.hypot(xb-xa,zb-za); pl(p,((xa+xb)/2,.2,(za+zb)/2),(l+.03,.42,.06),c,n=1,rot=(0,-math.degrees(math.atan2(zb-za,xb-xa)),0),wob=0)
def banque():
    r=base('banque'); b=r.body; W=8.8; c=PEINT['brique']
    bardage(b,-W/2,W/2,.5,5.6,0,c,trous=[(-.75,.75,0,2.45)],h=.3); pl(b,(-W/4-.35,-.04,.25),(W/2-.7,.2,.5),'#8f8270'); pl(b,(W/4+.35,-.04,.25),(W/2-.7,.2,.5),'#8f8270'); corps(b,W,5.6,4.8,c,haut=.8)
    for x in(-3.9,-1.55,1.55,3.9): box((x,-.2,.2),(.62,.42,.4),mat('#a39782',.85),b,bevel=.03); cyl((x,-.2,.4),.23,.19,3.25,mat('#a39782',.85,scale=3),b,seg=14); box((x,-.2,3.75),(.6,.44,.22),mat('#a39782',.85),b,bevel=.03)
    pl(b,(0,-.15,4.),(W+.1,.5,.3),'#a39782'); panneau_nom(b,'BANQUE',4.6,4.72,.95,'#3d4a40','#d8b75c',y=-.14); corniche(b,W,5.6,'#a39782')
    poly([(-3.,5.65),(3.,5.65),(0,6.75)],.2,mat('#9b8f7c',.85,scale=2),b,bevel=.03); lathe([(.0005,-.05),(.36,-.05),(.4,0),(.36,.05),(.0005,.05)],laiton(),b,rot=(90,0,0),loc=(0,-.14,6.05),seg=20); texte(b,'$',(0,-.2,6.05),.5,'#5e4420')
    porte(b,w=1.5,h=2.45,c='#33413a',cadre='#a39782')
    for x in(-2.72,2.72): fenetre(b,x,1.95,1.1,1.6,cadre='#a39782'); [cyl((x-.4+.2*i,-.08,1.15),.025,.025,1.6,laiton(),b,seg=8) for i in range(5)]
    # rayée au goudron : la date de la dernière attaque
    box((3.4,-.12,.95),(.0,.0,.0),wood(),b); e=empty('a',b,(-3.2,-.5,0),(-10,0,10)); pl(e,(0,0,.55),(.95,.05,.75),'#8a7350',n=1); texte(e,'0 JOUR\nSANS VOL',(0,-.04,.58),.44,'#231d1a',larg=.8); [pl(e,(s*.4,.12,.3),(.05,.05,.65),GRIS[1],n=1,rot=(18,0,0)) for s in(-1,1)]
    return r
def magasin():
    r=base('magasin'); b=r.body; W=8.8; c=PEINT['vert']
    bardage(b,-W/2,W/2,0,5.4,0,c,trous=[(-.65,.65,0,2.25)],h=.34); corps(b,W,5.4,4.8,c,haut=1.); corniche(b,W,5.5,CREME); porte(b,cadre=CREME,c='#6a4a30')
    panneau_nom(b,'MAGASIN GÉNÉRAL',7.2,4.45,1.,'#4a3a2a','#dcc08a')
    for x in(-2.7,2.7):
        fenetre(b,x,1.55,2.1,1.5,cadre=CREME)
        for i in range(4): xx=x-.72+.48*i; [cyl((xx,-.14,.86),.11,.13,.26,mat(['#8a5a3c','#6d7a6a','#a08a5c','#7a5560'][i],.8),b,seg=10)]
    # une toile rayée, et ce qui pend dessous
    n=16; L=W-.5
    for i in range(n): pl(b,(-L/2+L/n*(i+.5),-.42,3.1),(L/n,.95,.04),['#a89a7c','#7a4a40'][i%2],n=2,rot=(16,0,0),var=.04,wob=.004)
    for x,m in((-3.6,'#8c6b3c'),(-1.5,'#666c78'),(1.4,'#8c6b3c')): cyl((x,-.5,2.3),.2,.24,.28,mat(m,.6,.2),b,seg=12); tube([(x,-.5,2.55),(x,-.5,2.95)],.015,fonte(),b,res=1)
    # le balai à vendre est usé jusqu'au bois
    for i in range(3): tube([(3.6+.16*i,-.2,0),(3.75+.12*i,-.06,1.5)],.025,wood(),b,res=1); cyl((3.6+.16*i,-.2,0),.11,.04,[.34,.3,.05][i],mat(PAILLE,.95),b,seg=8)
    return r
def hotel():
    r=base('hotel'); b=r.body; W=9.8; c=PEINT['ocre']
    bardage(b,-W/2,W/2,0,8.3,0,c,h=.38); corps(b,W,8.3,5.4,c,haut=1.); corniche(b,W,8.4,CREME); porte(b,w=1.6,cadre=CREME,c='#4c3426')
    panneau_nom(b,'HÔTEL',4.4,7.35,1.05,'#5a3c2c','#dcc79a')
    for x in(-3.8,-1.9,0,1.9,3.8): fenetre(b,x,5.55,.9,1.35,lum=x in(-1.9,3.8),rideau='#8d7f6c',casse=x==0)
    for x in(-3.2,3.2): fenetre(b,x,1.6,1.3,1.4,volet='#5b5a48')
    # le balcon : une rambarde, un drap et une chaussette qui sèchent
    pl(b,(0,-.42,3.55),(W-.3,.95,.12),PLANCHES[1]); [pl(b,(-W/2+.4+i*(W-.8)/16,-.84,4.05),(.07,.07,.9),CREME,n=1) for i in range(17)]; pl(b,(0,-.84,4.52),(W-.3,.13,.1),CREME)
    for s in(-1,1): tube([(s*(W/2-.4),0,2.7),(s*(W/2-.4),-.75,3.45)],.07,wood(),b,res=1)
    poly([(1.7,4.6),(3.1,4.6),(3.05,3.6),(2.6,3.7),(2.2,3.58),(1.75,3.72)],.04,mat('#b7ae9e',.95,scale=2),b,loc=(0,-.95,0),bevel=0); tube([(3.6,-.95,4.55),(3.6,-.96,4.1),(3.78,-.97,3.98)],[.08,.075,.05],mat('#8d5a50',.95),b,res=2); return r
def barbier():
    r=base('barbier'); b=r.body; W=6.; c=PEINT['creme']
    bardage(b,-W/2,W/2,0,4.6,0,c,h=.32); corps(b,W,4.6,4.4,c,haut=.8); corniche(b,W,4.7,PEINT['bleu']); porte(b,x=-1.4,cadre=PEINT['bleu']); fenetre(b,1.2,1.6,2.2,1.5,cadre=PEINT['bleu'])
    panneau_nom(b,'BARBIER',4.6,3.75,.85,PEINT['bleu'],'#d9cba6'); auvent(b,W-.4,2.95,PEINT['blanc'])
    # l'enseigne à spirale, et l'affiche des dents arrachées
    cyl((-2.6,-.3,1.),.14,.14,1.3,mat('#b8ae9c',.7),b,seg=14); [torus((-2.6,-.3,1.15+.22*i),.142,.03,mat('#7a3d34',.7),b,rot=(22,0,0)) for i in range(5)]; [sph((-2.6,-.3,z),(.17,.17,.1),laiton(),b,seg=12) for z in(1.,2.32)]
    e=empty('d',b,(1.2,-.16,2.55)); poly([(-.24,.2),(0,.13),(.24,.2),(.26,-.02),(.17,-.32),(.06,-.08),(-.06,-.08),(-.17,-.32),(-.26,-.02)],.12,mat('#cfc4a8',.6),e,bevel=.04); return r
def maison():
    r=base('maison'); b=r.body; W=6.8; c=GRIS[2]
    bardage(b,-W/2,W/2,0,3.3,0,c,h=.34); corps(b,W,3.3,5.,c,haut=.05); porte(b,x=.8,c='#54463a',cadre=GRIS[0],vitre=False); fenetre(b,-1.7,1.6,1.2,1.2,cadre=GRIS[0],volet='#5a5648'); 
    poly([(-W/2-.35,3.25),(W/2+.35,3.25),(0,5.6)],.12,mat(teinte(c,.85),.88,scale=2),b,bevel=.02); fenetre(b,0,4.15,.6,.7,cadre=GRIS[0],lum=False)
    for s in(-1,1):
        for i in range(8): u=(i+.5)/8; pl(b,(s*(W/2+.35)*(1-u),2.3,3.32+2.35*u),((W/2+.35)/8*1.28,5.3,.07),['#4a3a38','#54423c'][i%2],n=2,rot=(0,s*34.5,0),wob=.03)
    cyl((-1.9,2.4,4.),.26,.24,2.,mat('#6d5a50',.9,scale=3),b,seg=10); auvent(b,W-.6,2.95,GRIS[1])
    # une lettre au linge : le chat dort sur l'appui
    sph((-1.7,-.22,1.04),(.26,.13,.12),mat('#4a3c38',.95),b,seg=14); sph((-1.98,-.24,1.1),(.1,.09,.09),mat('#4a3c38',.95),b,seg=12); [cyl((-1.98+.05*s,-.24,1.16),.035,.003,.08,mat('#4a3c38',.95),b,seg=6) for s in(-1,1)]; tube([(-1.46,-.24,1.02),(-1.36,-.3,.85),(-1.42,-.3,.7)],.03,mat('#4a3c38',.95),b,res=2); return r
def ecurie():
    r=base('ecurie'); b=r.body; W=9.4; c=PEINT['rouge']; c='#6e4436'
    bardage(b,-W/2,W/2,0,4.,0,c,trous=[(-1.6,1.6,0,3.2)],h=.4); corps(b,W,4.,6.,c,haut=.05)
    P=[(-W/2-.4,3.9),(W/2+.4,3.9),(W/2-1.2,5.9),(0,7.1),(-W/2+1.2,5.9)]; poly(P,.14,mat(teinte(c,.92),.88,scale=2),b,bevel=.02)
    for (xa,za),(xb,zb) in((P[1],P[2]),(P[2],P[3]),(P[3],P[4]),(P[4],P[0])):
        l=math.hypot(xb-xa,zb-za); a=-math.degrees(math.atan2(zb-za,xb-xa))
        for j in range(5): pl(b,((xa+xb)/2,-.35+1.4*j+.6,(za+zb)/2+.08),(l+.12,1.36,.09),['#4d3c38','#574440'][j%2],n=2,rot=(0,a,0),wob=.02)
    box((0,1.6,1.6),(3.2,.05,3.2),mat('#181318',.95),b,bevel=0); [pl(b,(s*1.7,-.08,1.65),(.2,.2,3.3),CREME) for s in(-1,1)]; pl(b,(0,-.08,3.3),(3.6,.2,.2),CREME)
    for s in(-1,1): # vantaux ouverts, en croix
        e=empty('v',b,(s*1.75,-.12,0),(0,0,s*8)); [pl(e,(s*(.18+.31*i),0,1.55),(.3,.06,3.),teinte(c,1.12),n=2) for i in range(5)]; tube([(s*.1,-.06,.2),(s*1.5,-.06,2.9)],.07,mat(CREME,.85),e,res=1); tube([(s*.1,-.06,2.9),(s*1.5,-.06,.2)],.07,mat(CREME,.85),e,res=1)
    fenetre(b,0,5.2,1.1,1.,lum=False); tube([(0,-.1,6.4),(0,-1.1,6.35)],.08,wood(),b,res=1); tube([(0,-1.,6.35),(0,-1.,5.1)],.025,mat(PAILLE,.95),b,res=1); panneau_nom(b,'CHEVAUX',3.,4.2,.55,'#5a4030','#d6bf92')
    # un arrière-train de cheval, à la porte : il boude
    m=mat('#54382c',.9,scale=2); sph((.3,.75,1.55),(.42,.7,.46),m,b,seg=18); [tube([(.3+s*.22,.55,1.35),(.3+s*.24,.6,.7),(.3+s*.24,.5,.05)],[.17,.1,.11],m,b,res=3) for s in(-1,1)]; tube([(.3,.08,1.8),(.32,-.1,1.4),(.24,-.05,.7)],[.09,.12,.03],mat('#241a18',.95),b,res=3); return r
def eglise():
    r=base('eglise'); b=r.body; W=7.; c=PEINT['blanc']
    bardage(b,-W/2,W/2,0,4.4,0,c,h=.36); corps(b,W,4.4,6.,c,haut=.05); porte(b,w=1.6,h=2.6,c='#54382e',cadre=GRIS[2],vitre=False)
    poly([(-W/2-.35,4.3),(W/2+.35,4.3),(0,7.2)],.14,mat(teinte(c,.92),.88,scale=2),b,bevel=.02)
    for s in(-1,1):
        for i in range(8): u=(i+.5)/8; pl(b,(s*(W/2+.35)*(1-u),2.9,4.4+2.85*u),((W/2+.35)/8*1.36,6.3,.07),['#4c4048','#564a50'][i%2],n=2,rot=(0,s*37,0),wob=.03)
        fenetre(b,s*2.2,2.1,.75,1.9,cadre=GRIS[2])
    # le clocher, de travers depuis la dernière tempête, et sa cloche
    e=empty('t',b,(0,1.1,6.),(0,3.5,0)); [pl(e,(sx*.95,sy*.95,1.3),(.2,.2,3.2),GRIS[2]) for sx in(-1,1) for sy in(-1,1)]; bardage(e,-1.05,1.05,-.6,1.1,-1.05,c,h=.34); [bardage(e,-1.05,1.05,-.6,1.1,0,c,h=.34,cote=s*1.05) for s in(-1,1)]
    lathe([(.0005,.55),(.12,.5),(.2,.3),(.26,.05),(.42,-.08),(.4,-.12),(.0005,-.1)],laiton(),e,loc=(0,0,1.95),seg=20); pl(e,(0,0,2.6),(2.,.12,.12),GRIS[1],n=1)
    lathe([(1.55,0),(1.,.6),(.45,2.2),(.0005,4.)],mat('#4c4048',.88,scale=3),e,loc=(0,0,2.85),seg=4,rot=(0,0,45),smooth=False); pl(e,(0,0,7.2),(.09,.09,1.),fonteC(),n=1); pl(e,(0,0,7.35),(.55,.09,.09),fonteC(),n=1); return r
def fonteC(): return '#3a3c46'
def gare():
    r=base('gare'); b=r.body; W=11.4; c=PEINT['creme']
    bardage(b,-W/2,W/2,.0,4.2,0,c,h=.36); corps(b,W,4.2,5.,c,haut=.05); porte(b,w=1.5,h=2.4,cadre=PEINT['rouge'],c='#5a3a2c')
    pl(b,(0,-.02,1.05),(W+.05,.1,.12),PEINT['rouge']); [fenetre(b,x,2.05,1.2,1.5,cadre=PEINT['rouge']) for x in(-4.2,-2.2,2.2,4.2)]
    for i in range(int(W/.6)+1): pl(b,(-W/2+.6*i,2.3,4.75),(.58,6.6,.07),['#5a3a36','#64423c'][i%2],n=3,rot=(5,0,0),wob=.02)
    pl(b,(0,-1.,4.45),(W+.6,.12,.2),PEINT['rouge']); [tube([(x,0,3.2),(x,-.9,4.3)],.07,mat(PEINT['rouge'],.85),b,res=1) for x in(-5.4,-3.2,-1.2,1.2,3.2,5.4)]
    panneau_nom(b,'BILLETS',4.2,5.6,1.15,PEINT['rouge'],'#e2cf9e',y=-.75); [pl(b,(s*1.6,-.6,4.9),(.12,.12,.9),GRIS[1],n=1) for s in(-1,1)]
    # l'horloge n'a qu'une aiguille
    lathe([(.0005,-.14),(.62,-.14),(.7,-.05),(.7,.1),(.0005,.1)],mat(PEINT['rouge'],.7),b,rot=(90,0,0),loc=(3.6,-.75,5.6),seg=24); sph((3.6,-.86,5.6),(.56,.05,.56),mat('#d8caa2',.7),b,seg=20)
    for i in range(12): a=i*pi/6; box((3.6+.45*sin(a),-.93,5.6+.45*cos(a)),(.05,.04,.1),mat('#2a2228',.8),b,rot=(0,math.degrees(a),0),bevel=0)
    box((3.72,-.95,5.72),(.06,.04,.42),mat('#2a2228',.8),b,rot=(0,45,0),bevel=.01)
    e=empty('banc',b,(-3.2,-.45,0)); [pl(e,(0,-.12+.16*i,.48),(2.2,.14,.06),PLANCHES[i]) for i in range(3)]; [pl(e,(0,.24,.72+.17*i),(2.2,.05,.14),PLANCHES[i]) for i in range(2)]; [pl(e,(s*.95,0,.24),(.1,.5,.48),fonteC(),n=1) for s in(-1,1)]; return r
def arche(p,x,z,r,bas,y=0.,cadre=CREME,n=9,force=.8):
    """une grande baie cintrée, éclairée de l'intérieur : z = naissance de l'arc, bas = appui"""
    P=[(-r,bas-z),(r,bas-z)]+[(r*cos(pi*i/n),r*sin(pi*i/n)) for i in range(n+1)]
    poly(P,.05,lueur('#d98a3a',force),p,loc=(x,y-.06,z),bevel=0); e=max(.09,r*.075)
    for i in range(n):
        a=pi*(i+.5)/n; pl(p,(x+(r+e*.4)*cos(a),y-.12,z+(r+e*.4)*sin(a)),(2*(r+e)*sin(pi/n/2)*1.04,.2,e*1.7),cadre,n=1,rot=(0,90-math.degrees(a),0),wob=0)
    for t in(-1,1): pl(p,(x+t*(r+e*.4),y-.12,(z+bas)/2),(e*1.7,.2,z-bas),cadre,n=1,wob=0)
    pl(p,(x,y-.16,bas-.06),(2*r+.5,.34,.15),cadre,n=1,wob=0); pl(p,(x,y-.11,z),(2*r,.1,e*.8),cadre,n=1,wob=0)
    k=5 if r>2 else 2
    for i in range(1,k): a=pi*i/k; pl(p,(x+r/2*cos(a),y-.11,z+r/2*sin(a)),(r,.08,e*.6),cadre,n=1,rot=(0,-math.degrees(a),0),wob=0)
    for i in range(1,k): u=-r+2*r*i/k; pl(p,(x+u,y-.11,(z+bas)/2),(e*.6,.08,z-bas),cadre,n=1,wob=0)
def cadran(p,loc,r):
    """l'horloge éclairée, qui n'a qu'une aiguille"""
    x,y,z=loc; lathe([(.0005,-.16),(r*.98,-.16),(r*1.16,-.08),(r*1.16,.1),(.0005,.1)],laiton(),p,rot=(90,0,0),loc=loc,seg=24); lathe([(.0005,.0),(r*.94,.0),(r*.94,.05),(.0005,.05)],lueur('#f2cf8a',.75),p,rot=(90,0,0),loc=(x,y-.14,z),seg=24)
    for i in range(12): a=i*pi/6; box((x+.76*r*sin(a),y-.22,z+.76*r*cos(a)),(.09*r,.04,.2*r),mat('#2a2228',.8),p,rot=(0,math.degrees(a),0),bevel=0)
    box((x+.2*r,y-.25,z+.2*r),(.12*r,.04,.78*r),mat('#2a2228',.8),p,rot=(0,45,0),bevel=0); sph((x,y-.25,z),(.1*r,.05,.1*r),mat('#2a2228',.8),p,seg=8)
def grande_gare():
    """26 m : le pavillon et sa verrière, le nom, la tour de l'horloge, deux ailes. Ce qui le fait reconnaître est au-dessus de 5 m : un train passe devant."""
    r=base('grande_gare'); b=r.body; c=PEINT['creme']; R_=PEINT['rouge']; T1='#3f4f55'; C=10.4; H_=10.6
    # le pavillon
    bardage(b,-C/2,C/2,0,H_,0,c,h=.46); pl(b,(0,3.,H_/2),(C,6.,H_-.1),teinte(c,.7),n=1,wob=0)
    for s in(-1,1): pl(b,(s*C/2,-.08,H_/2),(.5,.4,H_),R_,n=3); pl(b,(s*C/2,-.12,H_+.12),(.8,.66,.3),teinte(R_,1.2),n=1); lathe([(.0005,.9),(.1,.6),(.22,.4),(.22,.2),(.12,0)],laiton(),b,loc=(s*C/2,-.1,H_+.27),seg=10)
    arche(b,0,5.1,2.95,3.75,cadre=R_,n=11); corniche(b,C,H_,R_); panneau_nom(b,'GARE',8.4,9.2,1.75,'#33262c','#ffd58a',y=-.22)
    texte(b,'GARE',(0,-.31,9.2),1.12,'#ffc56a',larg=6.6,emit=1.6,ep=.05)
    for i in range(15):
        for z in(8.42,9.98): sph((-4.05+8.1*i/14,-.34,z),(.075,.075,.075),lueur('#ffd890',1.5),b,seg=6)
    for x in(-3.1,0,3.1): porte(b,x,1.7,2.4,cadre=R_,c='#5a3a2c')
    # la tour et son horloge
    t=empty('tour',b,(0,1.9,H_)); w=3.7; bardage(t,-w/2,w/2,0,3.7,-1.7,c,h=.46); pl(t,(0,.1,1.85),(w-.1,3.5,3.7),teinte(c,.75),n=1,wob=0)
    for s in(-1,1): pl(t,(s*w/2,-1.76,1.85),(.32,.32,3.7),R_,n=2); pl(t,(s*w/2,1.8,1.85),(.3,.3,3.7),R_,n=1)
    cadran(t,(0,-1.86,1.85),1.18); pl(t,(0,-.0,3.8),(w+.8,w+.8,.24),R_,n=1); lathe([(3.25,0),(2.2,.75),(1.,2.5),(.0005,4.1)],mat(T1,.85,scale=3),t,loc=(0,0,3.9),seg=4,rot=(0,0,45),smooth=False)
    pl(t,(0,0,8.4),(.09,.09,1.4),fonteC(),n=1); poly([(0,0),(1.25,-.1),(1.0,.22),(1.3,.5),(0,.6)],.04,mat('#94503c',.9),t,loc=(0,0,8.4),bevel=0)
    # le toit du pavillon, de part et d'autre de la tour
    for s in(-1,1):
        for i in range(5): pl(b,(s*(1.95+.68*(i+.5)),2.9,H_+.62-.12*i),(.7,6.2,.1),[T1,'#4a5a5e'][i%2],n=1,rot=(0,s*10,0),wob=.01)
    # les ailes
    for s in(-1,1):
        x0,x1=sorted((s*C/2,s*13.)); m=(x0+x1)/2; L=x1-x0; h=6.7
        bardage(b,x0,x1,0,h,0,teinte(c,.95),h=.46); pl(b,(m,2.6,h/2),(L-.06,5.,h-.1),teinte(c,.65),n=1,wob=0); pl(b,(s*13.,-.06,h/2),(.4,.34,h),R_,n=2)
        for u in(-1.95,1.95): arche(b,m+u,4.75,.98,1.5,cadre=R_,n=7)
        pl(b,(m,-.12,h),(L+.3,.42,.2),R_); [pl(b,(x0+L/9*(i+.5),-.1,h-.28),(.14,.22,.26),teinte(R_,.8),n=1) for i in range(9)]
        for i in range(12): pl(b,(x0+L/12*(i+.5),1.55,h+1.05),(L/12*.98,3.7,.09),[T1,'#4a5a5e','#384850'][i%3],n=1,rot=(33,0,0),wob=.015)
        pl(b,(m,3.12,h+2.05),(L+.2,.22,.2),R_); lanterne(b,(s*13.,-.45,h-.75),1.7,0); pl(b,(s*13.,-.25,h-.3),(.08,.6,.08),fonteC(),n=1)
        for i in range(8): # des fanions, un peu fanés, entre la tour et le bout des ailes
            u=(i+.5)/8; X_=s*(5.4+7.4*u); Z=9.9-2.9*u-1.5*u*(1-u); poly([(-.24,0),(.24,0),(0,-.6)],.03,mat([PEINT['ocre'],PEINT['bleu'],'#a3906c'][i%3],.95),b,loc=(X_,-.32,Z),bevel=0)
        tube([(s*(5.4+7.4*u),-.3,9.92-2.9*u-1.5*u*(1-u)) for u in(0,.25,.5,.75,1)],.025,fonte(),b,res=1)
    # la marquise du quai : haute et courte
    for i in range(26): pl(b,(-12.5+i,-1.05,3.3),(.97,2.3,.07),[T1,'#4a5a5e'][i%2],n=1,rot=(9,0,0),wob=.01)
    pl(b,(0,-2.2,3.12),(26.1,.12,.24),R_); [tube([(x,0,2.3),(x,-1.7,3.1)],.07,mat(R_,.85),b,res=1) for x in(-12.6,-8.9,-5.2,-1.6,1.6,5.2,8.9,12.6)]
    return r
def voiture_express():
    """La voiture où l'on monte : 10,9 m sur 6. La porte ouverte est au milieu, éclairée ; le plancher est à 1,55 m du rail."""
    r=base('voiture_express'); b=r.body; L=10.9; W=6.; S=1.55; H_=3.3; A_=BORD; or_=PEINT['ocre']
    pl(b,(0,W/2,S-.2),(L,W,.42),teinte(A_,.7),n=1,wob=0); pl(b,(0,-.05,S-.05),(L+.1,.14,.12),or_,n=1,wob=0)
    for x in(-3.5,3.5): # les bogies : de vraies grandes roues, bien visibles depuis le quai
        box((x,.35,.62),(3.,.22,.34),fonte(),b,bevel=.04)
        for dx in(-.95,.95):
            e=empty('ro',b,(x+dx,.12,.6)); torus((0,0,0),.52,.1,acier(),e,rot=(90,0,0)); [box((0,0,0),(.96,.08,.1),mat(A_,.8),e,rot=(0,45*k,0),bevel=0) for k in range(4)]; sph((0,-.06,0),(.16,.1,.16),laiton(),e,seg=8)
    for x in(-L/2-.2,L/2+.2): cyl((x,W/2,S-.3),.14,.14,.5,fonte(),b,rot=(0,90,0))
    pl(b,(0,W-.05,S+H_/2),(L,.1,H_),teinte(A_,.7),n=1,wob=0); [pl(b,(s*(L/2-.05),W/2,S+H_/2),(.1,W,H_),teinte(A_,.8),n=1,wob=0) for s in(-1,1)]
    # le flanc : panneaux, filets, fenêtres à rideaux, et la porte au milieu
    for s in(-1,1):
        x0,x1=.85,L/2; m=s*(x0+x1)/2; l=x1-x0
        pl(b,(m,.0,S+.62),(l,.12,1.24),A_,n=1,wob=0); pl(b,(m,-.05,S+1.27),(l,.14,.1),or_,n=1,wob=0); pl(b,(m,.02,S+2.02),(l,.06,1.5),teinte(A_,.8),n=1,wob=0); pl(b,(m,.0,S+2.98),(l,.14,.64),'#33262c',n=1,wob=0)
        for i in range(3):
            x=s*(1.62+1.5*i); arche(b,x,S+2.2,.5,S+1.42,cadre=CREME,n=5,force=1.); pl(b,(x,-.08,S+.64),(1.1,.06,.72),teinte(A_,1.25),n=1,wob=0)
            for t in(-1,1): poly([(t*.48,.5),(t*.48,-.75),(t*.3,-.4),(t*.06,.5)],.03,mat('#6a3a34',.95),b,loc=(x,-.13,S+2.2),bevel=0)
        pl(b,(s*.95,-.08,S+1.45),(.2,.26,2.9),or_,n=1,wob=0); lanterne(b,(s*1.0,-.42,S+2.35),1.5,0); tube([(s*.8,-.3,S+.1),(s*.8,-.3,S+1.3)],.045,laiton(),b,res=1)
        pl(b,(s*(L/2),-.02,S+H_/2),(.2,.2,H_),or_,n=1,wob=0)
    box((0,.9,S+1.4),(1.7,.05,2.8),lueur('#ffcf8a',1.1),b,bevel=0); pl(b,(0,.45,S+.02),(1.7,1.,.06),'#8a3d34',n=1,wob=0); pl(b,(0,-.05,S+2.95),(2.1,.2,.7),or_,n=1,wob=0)
    texte(b,'EXPRESS',(-3.15,-.09,S+2.96),.42,'#ffc56a',larg=3.6,emit=1.2); texte(b,'DU DÉSERT',(3.15,-.09,S+2.96),.42,'#ffc56a',larg=3.6,emit=1.2); texte(b,'1',(0,-.17,S+2.95),.46,'#4a2a26')
    # le toit bombé et son lanterneau éclairé
    N=10
    for i in range(N): a=(i+.5)/N; y=-.35+(W+.7)*a; z=S+H_+.75*(1-(2*a-1)**2); pl(b,(0,y,z),(L+.7,(W+.7)/N*1.1,.12),['#3f4f55','#4a5a5e'][i%2],n=1,rot=(math.degrees(math.atan(-4*.75*(2*a-1)/(W+.7))),0,0),wob=0)
    pl(b,(0,-.36,S+H_+.02),(L+.8,.14,.2),or_,n=1,wob=0); box((0,W/2,S+H_+.98),(L-1.2,1.7,.55),lueur('#d98a3a',.7),b,bevel=0); pl(b,(0,W/2,S+H_+1.3),(L-.7,2.2,.12),'#3f4f55',n=1,wob=0); [pl(b,(-L/2+.6+(L-1.2)/9*i,W/2,S+H_+.98),(.14,1.8,.56),A_,n=1,wob=0) for i in range(10)]
    return r
def marchepied():
    """l'escalier du quai à la porte de la voiture, et son tapis ; on monte vers +Y"""
    r=base('marchepied'); b=r.body
    for i in range(5): pl(b,(0,-1.1+.48*i,.14+.28*i),(2.5,.5,.1),PLANCHES[i%3],n=1); pl(b,(0,-1.32+.48*i,.02+.28*i),(2.4,.06,.26),teinte(PLANCHES[1],.7),n=1); pl(b,(0,-1.1+.48*i,.2+.28*i),(1.3,.5,.03),'#8a3d34',n=1); pl(b,(0,-1.36+.48*i,.05+.28*i),(1.3,.03,.3),'#7a342c',n=1)
    pl(b,(0,-2.6,.05),(1.3,2.6,.03),'#8a3d34',n=4)
    for s in(-1,1):
        poly([(-1.35,0),(1.1,0),(1.1,1.3)],.1,mat(teinte(PLANCHES[0],.8),.9),b,loc=(s*1.25,0,0),rot=(0,0,90),bevel=0)
        for y,z in((-1.3,0),(1.05,1.3)): tube([(s*1.25,y,z),(s*1.25,y,z+1.)],.06,laiton(),b,res=1); sph((s*1.25,y,z+1.06),(.11,.11,.11),laiton(),b,seg=8)
        tube([(s*1.25,-1.3,.95),(s*1.25,-.1,1.35),(s*1.25,1.05,2.25)],.05,mat('#8a3d34',.9),b,res=3)
    return r
def semaphore():
    r=base('semaphore'); b=r.body; tube([(0,0,0),(0,0,6.2)],[.13,.08],mat(CREME,.85),b,res=2); pl(b,(0,0,.3),(.5,.5,.6),fonteC(),n=1)
    for z,a,c in((5.6,-38,'#94503c'),(4.4,0,PEINT['ocre'])): e=empty('bras',b,(0,-.14,z),(0,a,0)); pl(e,(.95,0,0),(1.9,.06,.34),c,n=1); pl(e,(1.5,-.04,0),(.16,.04,.36),CREME,n=1); sph((-.22,-.02,0),(.15,.08,.15),lueur('#7fd08a' if a else '#ffb24a',1.6),e,seg=10)
    [pl(b,(0,.16,.5+.42*i),(.42,.05,.05),fonteC(),n=1) for i in range(11)]; sph((0,0,6.3),(.14,.14,.2),laiton(),b,seg=8); return r
def enseigne(kind):
    """pendue à une potence, perpendiculaire à la rue : la seule chose qu'on lit de loin. Le mur est à y=0."""
    r=base('ens'); b=r.body; F=fonte(); tube([(0,.05,.75),(0,-1.45,.75)],.05,F,b,res=2); tube([(0,.05,.2),(0,-.5,.5),(0,-.95,.72)],.03,F,b,res=2); sph((0,-1.5,.75),(.07,.07,.07),laiton(),b,seg=8)
    [tube([(0,y,.75),(0,y,.5)],.02,F,b,res=1) for y in(-.5,-1.3)]; e=empty('plaque',b,(0,-.9,.0),(0,0,90)); c={'saloon':PEINT['rouge'],'sherif':PEINT['bleu'],'pompes':PEINT['violet'],'banque':'#3d4a40','magasin':PEINT['vert']}[kind]
    poly([(-.62,-.45),(.62,-.45),(.72,-.2),(.72,.3),(.5,.5),(-.5,.5),(-.72,.3),(-.72,-.2)],.09,mat(c,.8,scale=3),e,bevel=.02); m=mat('#d9c08a',.55,scale=4)
    for s in(-1,1):
        f=empty('f',e,(0,-s*.07,.02),(0,0,0 if s>0 else 180))
        if kind=='saloon': cyl((-.05,0,-.28),.2,.22,.5,m,f,seg=14); torus((.24,0,-.03),.14,.04,m,f,rot=(90,0,0)); [sph((-.05+x,-.02,.26+z),(.12,.09,.1),mat('#efe6cf',.8),f,seg=10) for x,z in((-.13,0),(.02,.06),(.15,0))]
        elif kind=='sherif': P=[((.4 if i%2==0 else .17)*cos(pi/2+i*pi/5),(.4 if i%2==0 else .17)*sin(pi/2+i*pi/5)) for i in range(10)]; poly(P,.07,m,f,bevel=.015)
        elif kind=='pompes': poly([(-.13,-.4),(.13,-.4),(.22,.18),(.13,.42),(-.13,.42),(-.22,.18)],.07,m,f,bevel=.015); box((0,-.05,.1),(.05,.05,.34),mat(c,.8),f,bevel=0); box((0,-.05,.16),(.2,.05,.05),mat(c,.8),f,bevel=0)
        elif kind=='banque': texte(f,'$',(0,-.03,0),.72,'#d9c08a')
        else: lathe([(.0005,-.32),(.2,-.32),(.3,-.1),(.24,.14),(.1,.22),(.15,.32),(.0005,.3)],m,f,seg=16)
    return r
# ---------------------------------------------------------------- LA RUE
def rue():
    """Toute la largeur de la rue (22 m) sur 11 m de long : une seule pièce, sinon une couture court au milieu de l'image"""
    r=base('rue'); L=11.; n=26; W=22.; m=2*n; v=[];f=[]; Q=random.Random(4)
    from mathutils import noise as Z_
    for i in range(n+1):
        for j in range(m+1):
            x=-L/2+L*i/n; y=-W/2+W*j/m; e=min(1,min(L/2-abs(x),W/2-abs(y))/1.); o=-.045*sum(math.exp(-((y-c)/.2)**2) for c in(-4.,-2.4,2.4,4.)); v.append((x,y,-.02+o+e*.03*Z_.noise(Vector((x*.9,y*.9,3)))))
    for i in range(n):
        for j in range(m): a=i*(m+1)+j; f.append((a,a+m+1,a+m+2,a+1))
    link(mesh(v,f),mat('#8d5a3e',.95,scale=1.5),r.body)
    for k in range(32): s=Q.uniform(.03,.1); sph((Q.uniform(-5.2,5.2),Q.uniform(-10.5,10.5),-.01),(s,s*.8,s*.5),mat(TERRE[k%5],.95),r.body,seg=6)
    for k in range(9): x=-4.8+1.1*k; y=.6+.25*(k%2); torus((x,y,-.012),.07,.02,mat('#6d4230',.95),r.body)
    return r
def place():
    r=base('place'); L=11.; n=20; v=[];f=[]; Q=random.Random(9)
    from mathutils import noise as Z_
    for i in range(n+1):
        for j in range(n+1): x=-L/2+L*i/n; y=-L/2+L*j/n; e=min(1,min(L/2-abs(x),L/2-abs(y))/1.); v.append((x,y,-.02+e*.035*Z_.noise(Vector((x*.8,y*.8,9)))))
    for i in range(n):
        for j in range(n): a=i*(n+1)+j; f.append((a,a+n+1,a+n+2,a+1))
    link(mesh(v,f),mat('#94603f',.95,scale=1.5),r.body); [sph((Q.uniform(-5,5),Q.uniform(-5,5),-.01),(.08,.07,.04),mat(TERRE[k%5],.95),r.body,seg=6) for k in range(14)]; return r
def desert():
    """300 m de sable autour du village : plat sous les maisons, des dunes au loin"""
    from mathutils import noise as Z_
    r=base('desert'); v=[];f=[]; X=[-150,-110,-80,-62,-50,-40,-28,-16,-4,8,20,32,36.6,37.4,46,48,56,66,80,96,115,135,160,200]; Y=[-190,-150,-120,-95,-75,-60,-48,-36,-24,-12,0,12,24,36,48,60,75,95,120,150,190]
    for x in X:
        for y in Y:
            d=max(0,max(abs(y)-46,x-50,-x-46)); z=-.32+min(1,d/45)*(1.6*Z_.noise(Vector((x*.03,y*.03,2)))+.5*Z_.noise(Vector((x*.09,y*.09,5))))+.02*max(0,x-90)
            if 36<x<60 and abs(y)<62: z=-.32
            v.append((x,y,z))
    n=len(Y)
    for i in range(len(X)-1):
        for j in range(n-1): a=i*n+j; f.append((a,a+n,a+n+1,a+1))
    link(mesh(v,f),mat('#9c6344',.95,scale=.2),r.body); return r
def trottoir():
    """3 m de planches le long d'une façade ; le mur est du côté +Y"""
    r=base('trottoir'); b=r.body; [pl(b,(-1.5+.3*(i+.5),0,.045),(.285,1.96,.05),GRIS[i%4],n=2,wob=.012) for i in range(10)]; pl(b,(0,-.98,.02),(3.,.1,.1),GRIS[1]); return r
def palissade():
    r=base('palissade'); b=r.body
    for i in range(9): h=1.75+q.uniform(-.25,.25); pl(b,(-1.5+3/9*(i+.5),0,h/2),(.3,.05,h),GRIS[i%4],n=2,rot=(0,q.uniform(-2.5,2.5),0),wob=.02)
    [pl(b,(0,.06,z),(3.,.07,.14),GRIS[1]) for z in(.5,1.3)]; return r
def quai():
    """4 m de quai : des planches et une bande peinte au bord (+Y, vers la voie)"""
    r=base('quai'); b=r.body; [pl(b,(-2+.4*(i+.5),0,.02),(.38,3.8,.05),GRIS[(i*3)%4],n=3,wob=.012) for i in range(10)]; pl(b,(0,-1.78,.055),(4.,.26,.03),CREME,var=.04); pl(b,(0,-1.92,-.3),(4.,.12,.7),PLANCHES[1]); return r
def abreuvoir():
    r=base('abreuvoir'); b=r.body; [pl(b,(0,s*.34,.38),(2.1,.08,.55),PLANCHES[(s+1)//2]) for s in(-1,1)]; [pl(b,(s*1.02,0,.38),(.08,.7,.55),PLANCHES[2],n=1) for s in(-1,1)]; [pl(b,(x,0,.08),(.14,.85,.16),GRIS[0],n=1) for x in(-.7,.7)]
    box((0,0,.52),(1.95,.6,.04),mat('#46606a',.15),b,bevel=0); [torus((s*.55,0,.38),.5,.0,fonte(),b) for s in()]; tube([(.8,.42,0),(.8,.42,1.15),(.8,.1,1.2),(.8,.02,.95)],.05,fonte(),b,res=2); tube([(.8,.42,1.1),(1.,.7,1.35)],.03,fonte(),b,res=1)
    # un canard en bois y nage
    sph((-.35,0,.6),(.17,.1,.09),mat('#b08d4a',.7),b,seg=14); sph((-.5,0,.72),(.075,.07,.075),mat('#4d6a52',.7),b,seg=12); cyl((-.56,0,.71),.03,.012,.08,mat('#b5713a',.7),b,rot=(0,-90,0),seg=8); return r
def attache():
    r=base('attache'); b=r.body; [tube([(s*.85,0,0),(s*.85+.02,0,1.05)],.08,wood(),b,res=2) for s in(-1,1)]; tube([(-1.1,0,.85),(0,0,.82),(1.1,0,.86)],.06,mat(GRIS[2],.88),b,res=2); torus((-.3,-.07,.8),.09,.02,fonte(),b,rot=(90,0,0)); tube([(.35,-.07,.86),(.38,-.12,.5),(.5,-.25,.12),(.75,-.3,.03)],.025,mat(PAILLE,.95),b,res=2); return r
def tonneau():
    r=base('tonneau'); b=r.body; lathe([(.0005,0),(.3,0),(.38,.25),(.4,.45),(.38,.66),(.3,.9),(.27,.9),(.27,.85),(.0005,.85)],mat(PLANCHES[1],.85,scale=5),b,seg=18); [torus((0,0,z),R_,.022,fonte(),b) for z,R_ in((.16,.355),(.32,.4),(.6,.4),(.76,.35))]
    for i in range(12): a=i*pi/6; pl(b,(.392*cos(a),.392*sin(a),.45),(.02,.03,.5),teinte(PLANCHES[1],.6),n=1)
    return r
def caisse_bois(p,loc,s,rz,c=PLANCHES[3]):
    e=empty('c',p,loc,(0,0,rz)); box((0,0,s/2),(s*.95,s*.95,s*.95),mat(teinte(c,.75),.9),e,bevel=0)
    for sx in(-1,1):
        for i in range(3): z=s*(i+.5)/3; pl(e,(0,sx*s/2,z),(s,.045,s/3*.94),c,n=1); pl(e,(sx*s/2,0,z),(.045,s,s/3*.94),c,n=1)
        for sy in(-1,1): pl(e,(sx*s/2,sy*s/2,s/2),(.1,.1,s*1.02),teinte(c,1.2),n=1)
    for i in range(3): pl(e,(0,-s/2+s*(i+.5)/3,s),(s,s/3*.94,.045),c,n=1)
    return e
def caisses():
    r=base('caisses'); b=r.body; caisse_bois(b,(-.3,.15,0),.8,8); caisse_bois(b,(.48,-.05,0),.6,-14,PLANCHES[0]); caisse_bois(b,(-.25,.12,.82),.5,30,PLANCHES[2]); return r
def foin():
    r=base('foin'); b=r.body; P=mat('#ad8747',.98,scale=5)
    for loc,rz in(((-.45,.2,.27),6),((.5,.05,.27),-8),((0,.1,.8),24)): box(loc,(1.,.62,.52),P,b,rot=(0,0,rz),bevel=.06,wob=.05); [box(loc,(.05,.65,.55),mat('#6d4f2c',.9),b,rot=(0,0,rz),bevel=0,wob=0) for _ in range(1)]
    for k in range(18): a=q.uniform(0,2*pi); R_=q.uniform(.8,1.2); pl(b,(R_*cos(a),R_*sin(a)*.7,.02),(.35,.02,.015),'#c39c55',n=1,rot=(0,0,q.uniform(0,180)))
    return r
def roue_bois(p,loc,R_,rot=(0,0,0)):
    e=empty('r',p,loc,rot); torus((0,0,0),R_,.055,mat(PLANCHES[0],.85),e,rot=(90,0,0)); torus((0,0,0),R_*1.06,.022,fonte(),e,rot=(90,0,0)); cyl((0,.1,0),.1,.1,.2,wood(),e,rot=(90,0,0),seg=10)
    for i in range(8): a=i*pi/4; tube([(.08*cos(a),0,.08*sin(a)),(R_*cos(a),0,R_*sin(a))],.03,mat(PLANCHES[2],.85),e,res=1)
def chariot():
    """une charrette bâchée, penchée : il lui manque une roue"""
    r=base('chariot'); b=r.body; e=empty('k',b,(0,0,0),(5,3,0)); c=PLANCHES[1]
    [pl(e,(0,-.6+.3*i,.72),(2.7,.28,.07),c) for i in range(5)]; [pl(e,(0,s*.76,.72+.14+.25*j),(2.8,.06,.23),PLANCHES[j]) for s in(-1,1) for j in range(2)]; [pl(e,(s*1.38,0,.98),(.06,1.5,.48),PLANCHES[2]) for s in(-1,1)]
    A=[(1.15*0+.78*cos(a),1.1+.62*sin(a)) for a in[pi*i/8 for i in range(9)]]; n=6; v=[];f=[]
    for i in range(n+1):
        x=-1.3+2.6*i/n; s=.07*(1 if i%2 else 0)
        for y,z in A: v.append((x,y*(1-s*.6),z-s))
    for i in range(n):
        for j in range(8): a=i*9+j; f.append((a,a+1,a+10,a+9))
    o=mesh(v,f); s=o.modifiers.new('t','SOLIDIFY'); s.thickness=.035; link(o,mat('#a89c84',.95,scale=2),e); roue_bois(b,(-.85,-.95,.55),.55,(0,0,3)); roue_bois(b,(-.85,.95,.55),.55); roue_bois(b,(.9,.95,.45),.45); roue_bois(b,(1.35,-1.25,.07),.45,(84,0,20))
    pl(b,(.9,-.7,.22),(.34,.34,.44),GRIS[1],n=1); tube([(1.4,0,.6),(2.4,.1,.12)],.05,wood(),b,res=1); return r
def bagages():
    r=base('bagages'); b=r.body
    def malle(loc,s,c,rz): e=empty('m',b,loc,(0,0,rz)); box((0,0,s[2]/2),s,mat(c,.8,scale=3),e,bevel=.05); [box((x*s[0]*.32,0,s[2]/2),(.07,s[1]+.03,s[2]+.03),leath(),e,bevel=.01) for x in(-1,1)]; box((0,-s[1]/2-.02,s[2]*.7),(.12,.05,.1),laiton(),e,bevel=.01); torus((0,0,s[2]+.02),.09,.02,leath(),e,rot=(90,0,0))
    malle((-.3,.1,0),(1.1,.62,.6),'#5a4636',8); malle((.5,-.1,0),(.62,.45,.42),'#6b5a48',-20); malle((-.25,.1,.62),(.72,.48,.36),'#4c5450',-12)
    cyl((.52,-.1,.44),.17,.17,.22,mat('#5d4a52',.8),b,seg=16); cyl((.52,-.1,.64),.18,.18,.04,mat('#7a636c',.8),b,seg=16)
    # une étiquette : « fragile », et la malle a pris un boulet
    torus((-.55,-.215,.32),.1,.025,mat('#2a1d18',.9),b,rot=(90,0,0)); sph((-.55,-.2,.32),(.09,.02,.09),void(),b,seg=12); return r
def chateau_eau():
    r=base('chateau'); b=r.body; H_=4.2
    for sx in(-1,1):
        for sy in(-1,1): tube([(sx*1.35,sy*1.35,0),(sx*1.0,sy*1.0,H_)],.12,mat(PLANCHES[0],.88),b,res=2)
    for i in range(2):
        z0=.3+1.95*i; w=1.32-.17*i
        for s in(-1,1): tube([(-w,s*w,z0),(w-.1,s*(w-.1),z0+1.8)],.06,wood(),b,res=1); tube([(s*w,-w,z0),(s*(w-.1),w-.1,z0+1.8)],.06,wood(),b,res=1)
    pl(b,(0,0,H_+.06),(3.1,3.1,.14),PLANCHES[1]); lathe([(1.35,0),(1.42,.9),(1.38,1.9),(.0005,1.9)],mat(PLANCHES[2],.88,scale=2),b,loc=(0,0,H_+.12),seg=22,smooth=False); [torus((0,0,H_+.12+z),1.43,.035,fonte(),b) for z in(.3,.95,1.6)]
    for i in range(22): a=i*2*pi/22; pl(b,(1.4*cos(a),1.4*sin(a),H_+1.07),(.03,.05,1.8),teinte(PLANCHES[2],.6),n=1)
    lathe([(1.6,0),(.0005,.95)],mat('#4d3c38',.88,scale=2),b,loc=(0,0,H_+2.),seg=14,smooth=False); tube([(0,-1.3,H_+.4),(0,-2.,H_+.3),(0,-2.35,H_-.5)],.12,fonte(),b,res=3); lathe([(.0005,-.02),(.42,-.02),(.42,.02),(.0005,.02)],mat('#7f95a0',.2),b,loc=(0,-2.35,.0),seg=16); return r
def fanal():
    r=base('fanal'); b=r.body; tube([(0,0,0),(0,0,2.6)],.07,fonte(),b,res=2); cyl((0,0,0),.2,.12,.25,fonte(),b,seg=12); tube([(0,0,2.55),(.0,-.25,2.75),(0,-.4,2.6)],.035,fonte(),b,res=2); lanterne(b,(0,-.4,2.25),1.3,0); return r
# ---------------------------------------------------------------- LES INTÉRIEURS
def mur(kind=''):
    """3 m de cloison ; la salle est du côté -Y, le dos est à y=0"""
    r=base('mur'); b=r.body; H_=3.3; c='#6d5140'; trou=[]
    if kind=='fenetre': trou=[(-.6,.6,1.25,2.55)]
    if kind=='porte': trou=[(-.85,.85,0,2.45)]
    def lambris(i): x=-1.5+3/11*(i+.5); return x,any(a<x<b_ for a,b_,_,_ in trou)
    for i in range(11):
        x,t=lambris(i); w=3/11*.97
        if not t: pl(b,(x,.1,.55),(w,.1,1.1),teinte(c,.72),n=2); pl(b,(x,.12,2.2),(w,.08,2.2),c,n=3); continue
        a,b_,z0,z1=trou[0]
        if z0>1: pl(b,(x,.1,.6),(w,.1,1.2),teinte(c,.72),n=2)
        pl(b,(x,.12,(z1+H_)/2),(w,.08,H_-z1),c,n=1)
    if kind!='porte': pl(b,(0,.0,1.13),(3.,.16,.12),teinte(c,.55)); pl(b,(0,.02,.1),(3.,.14,.2),teinte(c,.5))
    else:
        for s in(-1,1): pl(b,(s*1.2,.0,1.13),(.6,.16,.12),teinte(c,.55)); pl(b,(s*1.2,.02,.1),(.6,.14,.2),teinte(c,.5)); pl(b,(s*.9,.0,1.25),(.16,.26,2.5),CREME)
        pl(b,(0,.0,2.55),(2.,.26,.18),CREME); box((0,.35,1.22),(1.75,.04,2.45),lueur('#ffcf8a',.9),b,bevel=0)
    pl(b,(0,.04,H_),(3.,.24,.16),teinte(c,.5))
    if kind=='fenetre': box((0,.2,1.9),(1.2,.03,1.3),lueur('#ffc47a',.95),b,bevel=0); [pl(b,(s*.62,0,1.9),(.12,.18,1.5),CREME,n=1) for s in(-1,1)]; [pl(b,(0,0,z),(1.45,.2,.12),CREME,n=1) for z in(1.2,2.6)]; pl(b,(0,.08,1.9),(.06,.06,1.3),CREME,n=1); pl(b,(0,.08,2.),(1.2,.06,.06),CREME,n=1); [poly([(s*.6,2.55),(s*.6,1.3),(s*.42,1.75),(s*.12,2.55)],.04,mat('#7a5048',.95),b,loc=(0,-.04,0),bevel=0) for s in(-1,1)]
    return r
def parquet():
    """4 m sur 3,8 m, lattes le long de X"""
    r=base('parquet'); b=r.body; n=13
    for j in range(n):
        w=3.8/n; y=-1.9+w*(j+.5); k=q.uniform(-1.2,1.2); g=PLANCHES[j%5]
        for a,c in((-2,k),(k,2)): pl(b,((a+c)/2,y,-.025),(c-a-.015,w*.97,.05),teinte(g,.78),n=3,wob=.006)
    return r
def applique(): r=base('applique'); b=r.body; box((0,0,0),(.16,.06,.34),fonte(),b,bevel=.02); tube([(0,0,.05),(0,-.22,.2),(0,-.32,.12)],.025,fonte(),b,res=2); lanterne(b,(0,-.32,-.18),1.1,0); return r
def comptoir():
    r=base('comptoir'); b=r.body; L=2.62
    for i in range(5): pl(b,(-L/2+L/5*(i+.5),-.12,.52),(L/5*.96,.06,.95),'#5e3b2b',n=2); pl(b,(-L/2+L/5*(i+.5),-.16,.55),(L/5*.62,.04,.6),'#74493a',n=1)
    pl(b,(0,.1,.5),(L,.5,.96),'#4a2f24',n=2); box((0,.05,1.05),(L,.78,.09),mat('#7a4d34',.35,scale=3),b,bevel=.025); tube([(-L/2,-.36,.2),(L/2,-.36,.2)],.035,laiton(),b,res=2); [tube([(s*.9,-.36,.2),(s*.9,-.12,.25)],.025,laiton(),b,res=1) for s in(-1,1)]
    for x in(-.7,.35): cyl((x,-.1,1.1),.085,.095,.22,mat('#9c7a44',.5),b,seg=12); torus((x+.12,-.1,1.2),.055,.016,mat('#9c7a44',.5),b,rot=(90,0,0)); sph((x,-.1,1.33),(.1,.1,.05),mat('#d9cfb8',.8),b,seg=10)
    return r
def bouteille(p,loc,c,s=1.): lathe([(.0005,0),(.07,0),(.075,.18),(.03,.27),(.028,.36),(.036,.37),(.0005,.37)],mat(c,.25),p,loc=loc,scale=s,seg=10)
def etagere():
    r=base('etagere'); b=r.body; [pl(b,(s*1.55,-.2,1.5),(.1,.4,3.),'#5e3b2b') for s in(-1,1)]; [pl(b,(0,-.2,z),(3.,.4,.07),'#74493a') for z in(.95,1.6,2.25,2.95)]; box((0,-.02,1.9),(3.,.03,2.),mat('#3d4a50',.2,.3),b,bevel=0)
    for z in(.99,1.64,2.29):
        for i in range(11):
            if q.random()<.82: bouteille(b,(-1.35+.27*i,-.22+q.uniform(-.05,.05),z),q.choice(['#3f5a44','#6d4a2a','#5a3a34','#7a6a4a','#455664']),q.uniform(.9,1.25))
    return r
def tabouret(): r=base('tabouret'); b=r.body; lathe([(.0005,.68),(.22,.68),(.25,.73),(.22,.78),(.0005,.79)],mat('#6b4038',.7),b,seg=16); [tube([(.12*cos(a),.12*sin(a),.68),(.24*cos(a),.24*sin(a),0)],.03,wood(),b,res=1) for a in(.5,2.07,3.64,5.2)]; torus((0,0,.28),.19,.016,laiton(),b); return r
def chaise(p,loc,rz,rx=0.):
    e=empty('ch',p,loc,(rx,0,rz)); pl(e,(0,0,.46),(.44,.44,.06),PLANCHES[2],n=1); [pl(e,(sx*.18,sy*.18,.22),(.055,.055,.46),PLANCHES[0],n=1) for sx in(-1,1) for sy in(-1,1)]; [pl(e,(sx*.18,.2,.78),(.05,.05,.6),PLANCHES[0],n=1) for sx in(-1,1)]; [pl(e,(0,.2,.72+.18*i),(.42,.035,.1),PLANCHES[2],n=1) for i in range(2)]
def table(k):
    r=base('table'); b=r.body; lathe([(.0005,.72),(.6,.72),(.63,.76),(.6,.8),(.0005,.8)],mat('#6e4a33' if k==2 else '#7a5238',.75,scale=4),b,seg=22); cyl((0,0,.05),.09,.07,.68,wood(),b,seg=10); [tube([(0,0,.2),(.34*cos(a),.34*sin(a),.03)],.04,wood(),b,res=1) for a in(0,1.57,3.14,4.71)]
    if k==1: # une partie interrompue : cinq as
        for i in range(5): box((-.18+.09*i,-.3,.81),(.08,.12,.006),mat('#d8cfb8',.8),b,rot=(0,0,20-10*i),bevel=0); box((-.18+.09*i,-.3,.815),(.03,.03,.006),mat('#7a2e2a',.8),b,rot=(0,0,45),bevel=0)
        [cyl((.2+.09*(i%2),.12+.09*(i//2),.8),.045,.045,.03+.025*i,mat(LAITON,.4,.6),b,seg=10) for i in range(4)]; bouteille(b,(-.25,.25,.8),'#3f5a44'); [chaise(b,(.85*cos(a),.85*sin(a),0),math.degrees(a)-90) for a in(.4,2.5,4.4)]
    else: bouteille(b,(.1,.05,.8),'#6d4a2a'); e=empty('v',b,(-.3,-.1,.86),(90,0,40)); cyl((0,0,-.08),.05,.06,.14,mat('#8d9aa0',.2),e,seg=10); chaise(b,(.85,.1,0),-85); chaise(b,(-.8,.35,.2),70,-80); chaise(b,(-.1,-.9,0),190)
    return r
def piano():
    r=base('piano'); b=r.body; c=mat('#4a2e28',.4,scale=3); box((0,-.22,.75),(1.55,.42,1.5),c,b,bevel=.04); box((0,-.22,1.53),(1.68,.54,.07),c,b,bevel=.02); box((0,-.56,.78),(1.5,.34,.1),c,b,bevel=.02); box((0,-.6,.84),(1.36,.22,.04),mat('#d9cdb0',.5),b,bevel=0); [box((-.6+.095*i,-.56,.87),(.045,.13,.03),mat('#1a1518',.4),b,bevel=0) for i in range(13) if i%7 not in(2,6)]
    [pl(b,(s*.68,-.62,.38),(.1,.1,.76),'#4a2e28',n=1) for s in(-1,1)]; box((0,-.44,1.2),(.8,.03,.34),mat('#6d4538',.5),b,bevel=.02); box((0,-.5,1.18),(.36,.02,.26),mat('#cfc3a2',.9),b,rot=(-12,0,0),bevel=0); [lanterne(b,(s*.62,-.5,1.42),.7,0) for s in(-1,1)]
    # deux touches manquent, une dent en or les remplace
    box((.31,-.68,.855),(.09,.08,.05),laiton(),b,bevel=.01); lathe([(.0005,.5),(.2,.5),(.22,.55),(.0005,.58)],mat('#6b4038',.7),b,loc=(0,-1.05,0),seg=14); cyl((0,-1.05,0),.12,.04,.5,wood(),b,seg=8); return r
def ratelier():
    """« Armes ici » : un râtelier mural de 2 m, encore vide au milieu"""
    r=base('ratelier'); b=r.body; [pl(b,(0,-.05,z),(2.1,.08,.16),'#5e3b2b') for z in(.55,1.35)]; [pl(b,(s*1.05,-.06,1.15),(.12,.12,2.1),'#5e3b2b') for s in(-1,1)]; panneau_nom(b,'ARMES ICI',1.75,2.05,.42,'#b39a6c','#4a2a22',y=-.08); [box((-.8+.32*i,-.14,z),(.05,.16,.05),fonte(),b,bevel=0) for i in range(6) for z in(.6,1.4)]
    e=empty('f',b,(-.8,-.2,.35),(0,4,0)); tube([(0,0,.3),(0,0,1.3)],.03,fonte(),e,res=2); pl(e,(0,0,.18),(.09,.05,.4),PLANCHES[0],n=1); tube([(.8,-.2,.3),(.8,-.2,1.55)],.025,wood(),b,res=1); poly([(.62,1.42),(.98,1.42),(1.02,1.62),(.8,1.7),(.58,1.62)],.05,acier(),b,loc=(0,-.2,0),bevel=.01)
    # une cuillère : quelqu'un a pris la règle au sérieux
    tube([(.16,-.16,1.0),(.16,-.16,1.38)],.014,acier(),b,res=1); sph((.16,-.17,.94),(.05,.02,.08),acier(),b,seg=10); return r
def lustre():
    r=base('lustre'); b=r.body; torus((0,0,.0),.85,.07,wood(),b); [tube([(-.85*cos(a),-.85*sin(a),0),(.85*cos(a),.85*sin(a),0)],.045,wood(),b,res=1) for a in(0,1.05,2.1)]; torus((0,0,0),.92,.02,fonte(),b)
    for i in range(6): a=i*pi/3; cyl((.85*cos(a),.85*sin(a),.06),.05,.045,.2,mat('#d6c7a0',.7),b,seg=8); lathe([(.0005,0),(.035,.05),(.0005,.14)],lueur('#ffc060',1.25),b,loc=(.85*cos(a),.85*sin(a),.26),seg=8)
    return r
def cellule(ouverte=False):
    """2,1 m de barreaux jusqu'au mur ; la grille est à y=-1.55, le dos à y=0"""
    r=base('cellule'); b=r.body; F=mat('#4c5058',.45,.4); L=6.3/3; y=-1.5
    for z in(.06,1.5,2.75): pl(b,(0,y,z),(L*3.03,.09,.1),'#4c5058',n=4)
    for i in range(21):
        x=-3.15+.3*i+.15
        if ouverte and abs(x)<.62: continue
        cyl((x,y,.05),.032,.032,2.7,F,b,seg=8)
    [pl(b,(s*3.13,y,1.42),(.12,.12,2.85),'#3f434b') for s in(-1,1)]; [cyl((-3.13,y+.3*(i+1),.05),.032,.032,2.7,F,b,seg=8) for i in range(4)]
    pl(b,(-1.4,-.4,.42),(2.1,.7,.1),PLANCHES[0]); box((-1.4,-.4,.52),(2.,.66,.12),mat('#8a7a64',.95),b,bevel=.04); box((-2.1,-.4,.62),(.42,.5,.12),mat('#a3967e',.95),b,bevel=.05); cyl((2.4,-.4,0),.18,.22,.34,mat('#59606c',.5,.4),b,seg=12)
    if ouverte: # la porte a été sciée proprement, avec une lime à ongles
        e=empty('p',b,(.62,y,0),(0,0,-62)); [cyl((-.28*i-.05,0,.05),.032,.032,2.35,F,e,seg=8) for i in range(5)]; [pl(e,(-.6,0,z),(1.25,.08,.1),'#4c5058',n=1) for z in(.1,1.3,2.4)]
    else: box((.0,y-.07,1.35),(.22,.12,.3),laiton(),b,bevel=.02); e=empty('os',b,(1.2,-.55,.02)); sph((0,0,.16),(.17,.18,.16),bone(),e,seg=14); [sph((s*.07,-.16,.18),(.045,.03,.05),void(),e,seg=8) for s in(-1,1)]; tube([(.3,0,.05),(.75,-.1,.05)],.04,bone(),e,res=1)
    for k in range(9): pl(b,(1.6+.08*k,-.02,1.7),(.02,.02,.3),'#cfc3a2',n=1,rot=(0,q.uniform(-4,4) if k%5<4 else 60,0))
    return r
def bureau():
    r=base('bureau'); b=r.body; box((0,0,.78),(1.9,1.,.08),mat('#6b4630',.55,scale=3),b,bevel=.025); [pl(b,(s*.7,0,.38),(.44,.85,.74),'#553726',n=2) for s in(-1,1)]; [box((s*.7,-.45,z),(.36,.04,.18),mat('#74503a',.7),b,bevel=.01) for s in(-1,1) for z in(.2,.42,.64)]; pl(b,(0,.38,.5),(1.,.05,.5),'#553726',n=1)
    box((.1,-.1,.83),(.5,.36,.02),mat('#cfc3a2',.9),b,rot=(0,0,8),bevel=0); bouteille(b,(-.6,.2,.82),'#6d4a2a',.9); lanterne(b,(.7,.2,1.08),1.,0); P=[((.17 if i%2==0 else .075)*cos(pi/2+i*pi/5),(.17 if i%2==0 else .075)*sin(pi/2+i*pi/5)) for i in range(10)]; poly(P,.03,laiton(),b,loc=(-.2,-.25,.84),rot=(-90,0,20),bevel=.005)
    # un beignet à demi mangé
    torus((-.55,-.25,.87),.09,.045,mat('#a5713f',.8),b,scale=(1,1,.8)); chaise(b,(.05,.75,0),0); return r
def avis():
    """trois avis de recherche : des têtes de pâte qui rappellent quelqu'un"""
    r=base('avis'); b=r.body; pl(b,(0,.0,.6),(2.3,.06,1.45),'#5e4a38',n=3)
    for i,(x,z,a,c) in enumerate(((-.74,.62,4,'#6b4038'),(0,.56,-3,'#4a4458'),(.74,.64,6,'#6d6a5a'))):
        e=empty('a',b,(x,-.05,z),(0,a,0)); box((0,0,0),(.62,.02,.92),mat('#c9b88e',.92,scale=3),e,bevel=0); texte(e,'WANTED',(0,-.015,.34),.12,'#3a2620',larg=.5,ep=.01); sph((0,-.03,.03),(.15,.04,.17),mat('#a07a5c',.85),e,seg=12)
        if i==0: poly([(-.2,.1),(.2,.1),(.14,.26),(0,.3),(-.14,.26)],.04,mat(c,.8),e,loc=(0,-.05,0),bevel=.01)
        elif i==1: poly([(-.24,.1),(.24,.1),(.02,.32)],.04,mat(c,.8),e,loc=(0,-.05,0),bevel=.01)
        else: poly([(-.28,.12),(.28,.12),(.13,.16),(.1,.28),(-.1,.28),(-.13,.16)],.04,mat(c,.8),e,loc=(0,-.05,0),bevel=.01)
        [sph((s*.05,-.075,.05),(.02,.015,.026),void(),e,seg=6) for s in(-1,1)]; texte(e,['100 $','200 $','2 $'][i],(0,-.015,-.32),.13,'#3a2620',larg=.36,ep=.01)
    return r
def poele():
    r=base('poele'); b=r.body; F=mat('#33343e',.5,.35,scale=3); lathe([(.0005,.15),(.3,.15),(.34,.2),(.42,.5),(.36,.85),(.24,.98),(.0005,1.)],F,b,seg=20); [tube([(.25*cos(a),.25*sin(a),.2),(.36*cos(a),.36*sin(a),0)],.04,F,b,res=1) for a in(.8,2.4,3.9,5.5)]; tube([(0,0,.95),(0,0,3.3)],.1,F,b,res=3); torus((0,0,1.9),.11,.025,laiton(),b); box((0,-.39,.5),(.3,.07,.24),lueur('#ff8a3a',1.),b,bevel=.02); [box((0,-.43,.42+.08*i),(.32,.03,.025),F,b,bevel=0) for i in range(3)]; cyl((.12,-.1,1.),.1,.12,.2,mat('#4a5a68',.5),b,seg=12); return r
def cercueil(ouvert=False):
    r=base('cercueil'); b=r.body; e=empty('k',b,(0,-.55,0),(-7,0,0)); cercueil_forme(e,'#5f4333' if not ouvert else '#6b4a3a',ouvert)
    if ouvert: # le précédent locataire a laissé ses pantoufles
        for s in(-1,1): sph((s*.11,-.05,.1),(.075,.15,.06),mat('#7a4a52',.95),b,seg=12)
        f=empty('co',b,(.72,-.25,0),(-6,6,0)); cercueil_forme(f,'#5a3e30'); f.scale=(.9,.35,1)
    return r
def treteaux():
    r=base('treteaux'); b=r.body
    for s in(-1,1): pl(b,(s*.7,0,.55),(.12,.9,.12),PLANCHES[0],n=1); [tube([(s*.7,t*.35,.55),(s*.7+.1,t*.42,0)],.04,wood(),b,res=1) for t in(-1,1)]
    e=empty('k',b,(-1.03,0,.84),(0,0,0)); f=empty('k2',e,(0,0,0),(90,0,90)); cercueil_forme(f,'#6a4a38'); cyl((.3,0,.86),.04,.035,.18,mat('#d6c7a0',.7),b,seg=8); lathe([(.0005,0),(.03,.05),(.0005,.12)],lueur('#ffc060',1.25),b,loc=(.3,0,1.05),seg=8); return r
def couronne():
    r=base('couronne'); b=r.body; torus((0,-.08,.6),.5,.13,mat('#4d5a42',.95,scale=5),b,rot=(90,0,0)); [sph((.5*cos(a),-.2,.6+.5*sin(a)),(.09,.06,.09),mat(['#8a7078','#a3906c','#6d5a68'][i%3],.9),b,seg=8) for i,a in enumerate([2*pi*k/11 for k in range(11)])]; pl(b,(0,-.2,.45),(1.15,.03,.22),'#b9ad98',n=3); texte(b,'À BIENTÔT',(0,-.22,.45),.12,'#3a2f3c',larg=.95,ep=.01); return r
def guichet():
    r=base('guichet'); b=r.body; L=3.12; pl(b,(0,.05,.52),(L,.6,1.02),'#4f3a2c',n=4); [pl(b,(-L/2+L/4*(i+.5),-.27,.52),(L/4*.7,.05,.7),'#6d5240',n=1) for i in range(4)]; box((0,0,1.06),(L,.78,.08),mat('#8f8270',.4,scale=3),b,bevel=.02)
    for s in(-1,1): pl(b,(s*(L/2-.06),.05,1.65),(.12,.14,1.1),'#4f3a2c',n=1)
    pl(b,(0,.05,2.2),(L,.16,.14),'#4f3a2c'); [cyl((-L/2+.2+.15*i,.05,1.1),.014,.014,1.06,laiton(),b,seg=6) for i in range(19) if abs(-L/2+.2+.15*i)>.36]; torus((0,.05,1.5),.37,.02,laiton(),b,rot=(90,0,0)); sph((.7,-.2,1.14),(.09,.09,.07),laiton(),b,seg=12); box((-.8,-.15,1.12),(.3,.2,.05),mat('#7a8468',.9),b,rot=(0,0,14),bevel=.01); return r
def sacs():
    r=base('or'); b=r.body
    for x,y,s in((-.25,0,1.),(.28,.08,.85),(.02,-.3,.7)): sph((x,y,.22*s),(.24*s,.22*s,.24*s),mat('#8c7650',.95,scale=4),b,seg=14,wob=.02); cyl((x,y,.42*s),.05*s,.1*s,.1*s,mat('#8c7650',.95),b,seg=10); torus((x,y,.43*s),.06*s,.015,mat('#5a3a26',.9),b)
    [cyl((.4+.1*(i%3),-.35+.08*(i//3),.0),.055,.055,.03+.02*(i%4),mat(LAITON,.35,.7),b,seg=10) for i in range(8)]; texte(b,'$',(-.25,-.225,.24),.2,'#3a2a1c',ep=.01); return r
def rayon():
    """5,8 m de rayons au mur, pleins à craquer"""
    r=base('rayon'); b=r.body; L=5.7; [pl(b,(-L/2+L/3*i,-.3,1.15),(.1,.55,2.3),'#5e4634') for i in range(4)]; [pl(b,(0,-.3,z),(L,.55,.07),'#74573e') for z in(.12,.75,1.35,1.95,2.32)]; pl(b,(0,-.02,1.15),(L,.03,2.3),'#4a382c')
    for z in(.16,.79,1.39):
        x=-L/2+.25
        while x<L/2-.2:
            k=q.randrange(5); c=q.choice(['#7a5a44','#6b6f5c','#8c7650','#705058','#56646a']); w=q.uniform(.2,.42)
            if k==0: cyl((x+w/2,-.3,z),.13,.13,.34,mat(c,.7),b,seg=10)
            elif k==1: box((x+w/2,-.3,z+.17),(w,.36,.34),mat(c,.9),b,rot=(0,0,q.uniform(-6,6)),bevel=.01)
            elif k==2: sph((x+w/2,-.3,z+.17),(.17,.16,.18),mat('#8c7650',.95),b,seg=10)
            elif k==3: bouteille(b,(x+w/2,-.3,z),c,1.1)
            else: [cyl((x+w/2,-.45,z+.07+.12*i),.055,.055,.34,mat(teinte(c,1+.1*i),.9),b,rot=(-90,0,0),seg=8) for i in range(3)]
            x+=w+q.uniform(.03,.12)
    # tout en haut : le dernier chapeau du chef, bien trop grand
    lathe([(.0005,.38),(.2,.36),(.24,.1),(.27,.03),(.52,.0),(.52,-.02),(.0005,-.02)],mat('#5a4436',.9),b,loc=(1.2,-.3,2.4),seg=20); return r
OBJ={'saloon':(saloon,9000),'battant':(battant,500),'sherif':(sherif,8000),'pompes':(pompes,8000),'banque':(banque,8500),'magasin':(magasin,8500),'hotel':(hotel,8500),'barbier':(barbier,6500),'maison':(maison,6000),'ecurie':(ecurie,7500),'eglise':(eglise,7500),'gare':(gare,9000),'grande_gare':(grande_gare,9000),'voiture_express':(voiture_express,5000),'marchepied':(marchepied,900),'semaphore':(semaphore,900),
 'rue':(rue,5500),'place':(place,2000),'desert':(desert,1000),'trottoir':(trottoir,350),'palissade':(palissade,300),'quai':(quai,420),'abreuvoir':(abreuvoir,1500),'attache':(attache,700),'tonneau':(tonneau,900),'caisses':(caisses,900),'foin':(foin,1200),'chariot':(chariot,3500),'bagages':(bagages,1800),'chateau_eau':(chateau_eau,3500),'fanal':(fanal,1200),
 'mur':(mur,420),'mur_fenetre':(lambda:mur('fenetre'),560),'mur_porte':(lambda:mur('porte'),420),'parquet':(parquet,560),'applique':(applique,700),'comptoir':(comptoir,1100),'etagere':(etagere,3000),'tabouret':(tabouret,600),'table_1':(lambda:table(1),2600),'table_2':(lambda:table(2),2400),'piano':(piano,2600),'ratelier':(ratelier,2200),'lustre':(lustre,1500),
 'cellule':(cellule,2200),'cellule_ouverte':(lambda:cellule(True),2000),'bureau':(bureau,2600),'avis':(avis,3200),'poele':(poele,1500),'cercueil':(cercueil,700),'cercueil_ouvert':(lambda:cercueil(True),1100),'treteaux':(treteaux,1100),'couronne':(couronne,2200),'guichet':(guichet,1800),'or':(sacs,1500),'rayon':(rayon,3500)}
OBJ.update({f'enseigne_{k}':((lambda k:lambda:enseigne(k))(k),1300) for k in('saloon','sherif','pompes','banque','magasin')})
if __name__=='__main__':
    import sys,json,export_ue as X
    X.TACHE=3.; choix=sys.argv[1].split(',') if len(sys.argv)>1 else list(OBJ)
    for n in choix:
        f,bud=OBJ[n]; q.seed(sum(map(ord,n))*7); X.MARBRURE=.35 if n in('rue','place','desert') else 1.; X.TACHE=.06 if n=='desert' else .9 if n in('rue','place') else 3.
        e=X.export('western_'+n,droit(f),None,bud,'decor'); json.dump(e,open(f'/home/user/art/man_z_western_{n}.json','w')); print('OK',n,e['triangles_affiches'],e['hauteur_totale_m'],len(e['objets']),flush=True)
