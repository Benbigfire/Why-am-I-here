"""Barres de vie des boss en pâte à modeler. Usage : python barres.py [--brouillon] [boss ...]   (sans nom : toutes)
Unité : 100 pixels d'un écran de 1080 = 1 mètre Blender. L'origine est le centre de la barre.
Chaque image est recadrée ; sa place est écrite dans places_<boss>.json, puis dans Source/Arcanes/ArcBossBarData.inl (places.py)."""
import sys,os,json,math
ICI=os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0,os.path.join(ICI,'..','..','icones','source'))
from argile import *
import argile
_mat=lib.mat
def mat2(h,rough=.75,metal=0.,emit=0.,wear=1.,bump=.25,scale=6.,alpha=1.): return _mat(h,rough,metal,min(emit,2.),wear,bump*2.2 if bump else 0,scale,alpha)
lib.mat=mat2
import chars,faces as FC
chars.mat=mat2; FC.mat=mat2
from icones import arrow,spark,crystal,steel,dsteel,gold,wood,leath,cream,boneM,dark,red,fire,fireY,zapW,foam,grp,par
BR='--brouillon' in sys.argv
SORTIE='/home/user/out/barres' if BR else os.path.join(ICI,'..'); PX=1. if BR else 2.; SPP=20 if BR else 56
G0,G1,H2=-2.95,3.35,.15        # fenêtre de la barre : gauche, droite, demi-hauteur
EXPR=['neutre','attaque','touche','mort','peur']
def soleil(d,col,e,ang=12):
    l=D.lights.new('s','SUN'); l.color=lin(col); l.energy=e; l.angle=math.radians(ang); o=D.objects.new('s',l); bpy.context.scene.collection.objects.link(o)
    o.rotation_euler=(-Vector(d)).to_track_quat('-Z','Y').to_euler()
def photo(boss,nom,boite,tint='#8a7cff',trait=2.2,pivot=(0,0),boucle=False):
    """boite = (x0,z0,x1,z1) ; pivot : point de l'image qui sert d'origine et de centre de rotation"""
    x0,z0,x1,z1=boite; w,h=round((x1-x0)*100*PX),round((z1-z0)*100*PX)
    soleil((-2.2,-4,4),'#fff0dc',3.1); soleil((3,-2.4,.6),tint,.9,30); soleil((2,2.5,2.6),'#ffd9a8',2.6); soleil((-3,2.2,-1),tint,1.8)
    s=bpy.context.scene; s.render.film_transparent=True; s.render.image_settings.color_mode='RGBA'
    c=camera(((x0+x1)/2,-12,(z0+z1)/2),((x0+x1)/2,0,(z0+z1)/2)); c.data.type='ORTHO'; c.data.ortho_scale=max(x1-x0,z1-z0)
    bpy.context.view_layer.update(); f=f'T_Boss_{boss}_{nom}.png'; p=os.path.join(SORTIE,f); os.makedirs(SORTIE,exist_ok=True)
    render(p,w,h,SPP,amb='#4a4260',ambs=.6,glare=False)
    if trait: finish(p,trait*PX/w)
    from PIL import Image
    im=Image.open(p).convert('RGBA')
    if boucle:            # l'image défile dans la barre : ses deux bouts se fondent l'un dans l'autre
        n=round(.5*100*PX); W=im.width-n; a=im.crop((0,0,W,h)); b=im.crop((W,0,W+n,h)); m=Image.linear_gradient('L').rotate(90).resize((n,h)); a.paste(Image.composite(a.crop((0,0,n,h)),b,m),(0,0)); a.putalpha(255); im=a; bb=(0,0,W,h)
    else:
        bb=im.getchannel('A').point(lambda v:255 if v>6 else 0).getbbox(); bb=(max(0,bb[0]-2),max(0,bb[1]-2),min(im.width,bb[2]+2),min(im.height,bb[3]+2)); im=im.crop(bb)
    im.save(p)
    PL=os.path.join(SORTIE,f'places_{boss}.json'); J=json.load(open(PL)) if os.path.exists(PL) else {}
    J[f[:-4]]=[round(x0*100+bb[0]/PX-pivot[0]*100,1),round(-z1*100+bb[1]/PX+pivot[1]*100,1),round(im.width/PX,1),round(im.height/PX,1)]
    json.dump(J,open(PL,'w'),indent=0,sort_keys=True); print('OK',f,im.size,flush=True)
# ------------------------------------------------------------------ outils
def bord(m,r=.06,hw=None,hh=H2+.045,y=-.12,wob=.02,x0=G0-.06,x1=G1+.06,**k):
    """boudin qui fait le tour de la fenêtre"""
    P=[]; e=.09
    for i in range(13): P.append((x0+e+(x1-x0-2*e)*i/12,y,hh))
    P+=[(x1,y,0)]
    for i in range(13): P.append((x1-e-(x1-x0-2*e)*i/12,y,-hh))
    P+=[(x0,y,0)]
    return tube(P,r,m,res=6,cyc=True,wob=wob,**k)
def montre(r,gardes,cache=()):
    """ne garde que les objets sous « gardes », moins ceux sous « cache »"""
    tous=lambda L:{x for g in L for x in [g,*g.children_recursive]}; ok,non=tous(gardes),tous(cache)
    for o in D.objects:
        if o.type=='MESH' and (o not in ok or o in non): o.hide_render=True
        if o.type=='LIGHT': o.hide_render=True
def tetes(boss,fait,boite,tint,pivot=(0,0),nom='tete'):
    for e in EXPR:
        reset_(); FC.SHOW=e; fait(e); photo(boss,f'{nom}_{e}',boite,tint,pivot=pivot)
    FC.SHOW='neutre'
def rouleau(m,m2=None,r=H2+.05):
    """matière de la vie : un boudin qui remplit la fenêtre, défile en boucle"""
    n=26; tube([(-3.4+7.2*i/n,0,.012*math.sin(i*1.7)) for i in range(n+1)],[r*(1+.05*math.sin(i*2.3)) for i in range(n+1)],m,res=8,wob=.05)
def masque_fond():
    """cache ce qui passe derrière la barre : la vie sera dessinée là"""
    o=box(((G0+G1)/2,.31,0),(G1-G0+.1,.6,2*H2+.1),dark(),bevel=0); o.is_holdout=True
def coule(P,W,m,**k):
    """coulure au bout bien rond"""
    a,b=Vector(P[-2]),Vector(P[-1]); d=(b-a).normalized(); w=W[-1]; return tube(list(P)+[tuple(b+d*w*.7),tuple(b+d*w)],list(W)+[w*.72,.006],m,res=7,**k)
BANDE=(-3.15,-H2-.02,3.65,H2+.02)
LARGE=(-4.1,-.95,4.3,.95)
def ventouse(p,s,m,d=(0,-1,0)): 
    o=torus(p,s*.62,s*.34,m); o.rotation_euler=Vector(d).to_track_quat('Z','Y').to_euler(); o2=sph(p,(s*.5,s*.5,s*.3),m); o2.rotation_euler=o.rotation_euler
def tentacule(P,W,m,ms,cote=(0,-1,0),pas=.13,n0=1):
    tube(P,W,m,res=7,wob=.03)
    # ventouses le long du bras, du côté demandé (fonction du point ou vecteur)
    d=0; last=None
    for i in range(len(P)-1):
        for k in range(10):
            u=k/10; q=Vector(P[i]).lerp(Vector(P[i+1]),u); w=W[i]*(1-u)+W[i+1]*u
            if last is not None: d+=(q-last).length
            last=q
            if d>pas*(.55+w*5) and w>.022: 
                d=0; c=Vector(cote(q) if callable(cote) else cote).normalized(); ventouse(tuple(q+c*w*.9),w*.5,ms,c)
# ------------------------------------------------------------------ commun
def commun():
    reset_(); box(((G0+G1)/2,.1,0),(G1-G0+.16,.2,2*H2+.12),clay('#231a2c','#2e2338',rough=.7,scale=3),bevel=.05,wob=.02); photo('commun','fond',LARGE,trait=1.5)
# ------------------------------------------------------------------ LA MATRIARCHE
VIO=lambda:clay('#8a3f7c','#a85596','#6b2c66',rough=.36,scale=3.4); VIOS=lambda:clay('#e6a9bf','#f4c9d2',rough=.45,scale=4); BRZ=lambda:clay('#8b7a3e','#3f8a78','#b39a4c',rough=.45,metal=.2,scale=3)
def matriarche():
    T='#4fd0ff'; B='matriarche'
    def tete(e):
        r=chars.pieuvre((0,0,0),12,.44); montre(r,[r['body']]); r['root'].rotation_euler.x=math.radians(-4)
        for o in r['body'].children:
            if o.type=='MESH' and max(math.hypot(v.co.x,v.co.y) for v in o.data.vertices)>1.7: o.hide_render=True
    tetes(B,tete,(-1.,-.25,1.,1.35),T)
    reset_(); m,s,z=VIO(),VIOS(),BRZ(); bord(z,.062)
    masque_fond()
    for x in(-1.1,-.95,.45,.6,1.75):
        for q in(-1,1): torus((x,-.12,q*(H2+.045)),.072,.034,z,rot=(0,90,0))
    # deux bras enroulés autour de la barre, et la pointe qui se tortille au bout
    def tour(xa,xb,n,w0,w1,ph=0.):
        P=[];W=[];N=int(n*10)+1
        for i in range(N):
            u=i/(N-1); a=ph+u*n*2*math.pi; P.append((xa+(xb-xa)*u,-.08-.24*math.cos(a),.27*math.sin(a))); W.append(w0+(w1-w0)*u)
        return P,W
    P,W=tour(-2.95,-1.75,1.75,.125,.07,-math.pi); P+=[(-1.6,-.2,.42),(-1.42,-.22,.5),(-1.34,-.24,.36),(-1.46,-.25,.31)]; W+=[.055,.045,.034,.015]
    tentacule(P,W,m,s,lambda q:(1.,-.55,.1))
    P,W=tour(3.3,2.35,1.5,.13,.08,math.pi); P+=[(2.2,-.24,.3),(2.05,-.24,.43),(1.9,-.24,.36),(1.97,-.26,.26)]; W+=[.062,.05,.036,.014]
    tentacule(P,W,m,s,lambda q:(-1.,-.55,.1))
    P=[(3.3,.0,.1),(3.48,-.05,-.08),(3.72,-.1,-.2),(4.0,-.1,-.12),(4.08,-.1,.22),(3.86,-.12,.42),(3.66,-.14,.28),(3.75,-.16,.12),(3.86,-.18,.2)]; tentacule(P,[.13,.15,.145,.13,.11,.088,.066,.045,.015],m,s,lambda q:(3.84-q.x,-.75,.16-q.z))
    photo(B,'cadre',LARGE,T)
    # bras dressés derrière la barre : trois formes
    for i,P in enumerate(([(0,0,-.1),(.05,0,.2),(-.06,0,.45),(.06,0,.68),(.25,0,.72),(.3,0,.57),(.2,0,.53)],[(0,0,-.1),(-.06,0,.2),(.04,0,.4),(-.02,0,.58),(-.17,0,.62),(-.21,0,.5),(-.13,0,.46)],[(0,0,-.1),(.08,0,.14),(.0,0,.32),(.1,0,.5),(.02,0,.66),(-.05,0,.78)])):
        reset_(); k=-1 if i==1 else 1; tentacule(P,[.15,.125,.1,.076,.056,.036,.012] if i<2 else [.14,.115,.09,.066,.04,.012],VIO(),VIOS(),lambda q:(k*.8,-.8,0),pas=.1); photo(B,f'bras{i+1}',(-.5,-.05,.6,.95),T)
    reset_(); rouleau(clay('#e8337f','#ff62a0','#ff9ac4',rough=.3,emit=.22,scale=2.2)); photo(B,'vie',BANDE,'#ff80c0',0,boucle=True)
    reset_(); M=clay('#ff7db4','#ffb3d4','#ffe0ee',rough=.3,emit=.3,scale=5)
    for x,z,r in((0,.0,.1),(-.02,.1,.075),(-.01,-.1,.08),(.075,.05,.05),(.07,-.06,.055),(.12,.0,.03)): sph((x,-.02,z),(r,r,r),M,wob=.02)
    photo(B,'bout',(-.4,-.4,.4,.4),T,1.5)
    reset_(); sph((0,0,0),(.09,.09,.09),clay('#bfeeff','#7fd4f4','#ffffff',rough=.2,emit=.2)); sph((-.035,-.08,.035),(.025,.015,.025),clay('#ffffff',emit=.6)); photo(B,'grain',(-.2,-.2,.2,.2),T,1.4)
# ------------------------------------------------------------------ MICACAËL
CA=lambda:clay('#8a5228','#6b3a1a','#a8703c',rough=.38,scale=3.6); PAP=lambda:clay('#f0e8d8','#ddd2bd',rough=.8,scale=4)
def micacael():
    T='#a8e04a'; B='micacael'
    def tete(e):
        r=chars.micacael((0,0,-2.35),10,1.); montre(r,[r['head'],r['lunette']]); r['root'].scale=(.98,)*3
        r['lunette'].location=(0,.3,2.62); r['lunette'].rotation_euler=(0,0,0)
    tetes(B,tete,(-1.,-.75,1.,1.35),T,pivot=(0,.1))
    def furie(e):
        r=chars.micacael_volant((0,0,-.62),10,.55); L=[r['aile_g'],r['aile_d'],r['mouches'],r['handL'],r['handR']]; montre(r,[r['body']],L)
        for o in r['body'].children:
            if o.type=='MESH' and abs(o.location.x)>.97: o.hide_render=True
    tetes(B,furie,(-1.2,-.9,1.2,1.4),T,pivot=(0,.1),nom='furie')
    reset_(); r=chars.micacael_volant((0,0,0),0,.42); montre(r,[r['aile_d']]); r['aile_d'].location=(0,.2,0); r['aile_d'].rotation_euler=(0,0,0); r['root'].location=(0,0,0); photo(B,'aile',(-.3,-1.,1.4,.9),T)
    reset_(); m,m2=CA(),clay('#6b3a1a','#53290f',rough=.42,scale=4); g=clay('#a4ea2c','#d3ff6a',rough=.25,emit=.2)
    # le cadre : un long boudin bosselé, avec des plis et des coulures
    n=34; P=[(G0-.12+(G1-G0+.24)*i/n,-.12,H2+.075+.02*math.sin(i*2.1)) for i in range(n+1)]; tube(P,[.082+.022*math.sin(i*1.9+1) for i in range(n+1)],m,res=7,wob=.05)
    P=[(G0-.12+(G1-G0+.24)*i/n,-.12,-H2-.075+.02*math.sin(i*1.7)) for i in range(n+1)]; tube(P,[.092+.025*math.sin(i*2.3) for i in range(n+1)],m,res=7,wob=.05)
    for i,(x,l,w) in enumerate(((-2.35,.3,.06),(-2.12,.17,.05),(-1.25,.2,.055),(1.3,.18,.05),(1.95,.34,.065),(2.2,.2,.05),(2.9,.26,.06))): coule([(x,-.15,-.2),(x+.01,-.18,-.24-l*.5),(x,-.17,-.24-l)],[w*1.3,w*.62,w],g if i in(1,4) else m,wob=.02)
    for x,z,s in((-1.9,.27,.055),(.4,.26,.045),(1.0,-.27,.05),(2.55,.28,.06),(-.6,-.28,.045)): sph((x,-.2,z),(s,s*.7,s),g)
    for x,s in((-.9,.16),(1.6,.19)):            # deux petits tas posés dessus
        for k in range(3): torus((x,-.1,.27+s*.62*k),s*(1-.3*k),s*.42*(1-.14*k),m2)
        lathe([(1,0),(.55,.5),(.0005,1)],m2,loc=(x,-.1,.27+s*1.3),scale=(s*.45,s*.45,s*.7),wob=.02)
    # au bout : un rouleau de papier, bien entamé
    p=PAP(); q=grp(0,(3.74,-.1,.02),yaw=24); K=dict(rot=(0,90,0))
    par(cyl((-.3,0,0),.3,.3,.6,p,bevel=.03,wob=.02,**K),q); par(cyl((-.32,0,0),.13,.13,.64,clay('#a98458','#8d6a42',rough=.8),bevel=.01,**K),q); par(cyl((-.325,0,0),.09,.09,.65,dark(),bevel=.005,**K),q)
    par(box((0,-.3,-.28),(.57,.03,.62),p,rot=(3,0,0),bevel=.012,wob=.05,sub=2),q)
    for k in range(7): par(box((-.24+.08*k,-.33,-.24),(.035,.012,.012),clay('#b5a88e'),bevel=0),q)
    par(sph((.1,-.335,-.42),(.1,.02,.055),m,rot=(0,20,0),wob=.03),q)
    photo(B,'cadre',(-4.1,-.95,4.4,.95),T)
    reset_(); rouleau(clay('#7fd01a','#a8ee3a','#dcff8a',rough=.22,emit=.22,scale=2.2)); photo(B,'vie',BANDE,'#d0ff60',0,boucle=True)
    reset_(); M=clay('#a8ee3a','#d8ff7a',rough=.22,emit=.3,scale=5); sph((0,0,0),(.13,.12,.2),M,wob=.05); sph((.13,-.04,.05),(.05,.05,.05),M); coule([(.07,-.06,-.02),(.1,-.08,-.17)],[.05,.055],M); photo(B,'bout',(-.4,-.4,.4,.4),T,1.5)
    reset_(); q=lib.empty('m'); e=lib.empty('f',q,(0,0,0),(8,0,0)); sph((0,0,0),(.09,.06,.065),mat2('#26352c',.4),e); sph((.085,-.01,.012),(.045,.05,.05),mat2('#e0402a',emit=.7),e)
    for s in(0,1): sph((-.03-.03*s,-.02,.075),(.05,.02,.075),mat2('#dff0f2',.3),e,rot=(0,-30-22*s,0))
    photo(B,'grain',(-.25,-.25,.25,.25),T,1.3)
    reset_(); drop(0,-.05,.075,clay('#a4ea2c','#d3ff6a',rough=.22,emit=.25)); photo(B,'goutte',(-.2,-.2,.2,.2),T,1.3)
# ------------------------------------------------------------------ LE MAÎTRE DE FORGE
FER=lambda:clay('#59606e','#464c59','#767e8d',rough=.42,metal=.35,scale=3); NOIR=lambda:clay('#3a3d47','#2b2d35',rough=.5,metal=.3,scale=3)
def ogre(z=0.,yaw=12,s=2.55):
    r=chars.ogre((0,0,0),yaw,s); r['root'].location=(0,0,-1.06*s+z); montre(r,[r['head']])
    for o in r['head'].children:                                       # vues de face, les défenses cacheraient les yeux
        if o.type=='MESH' and abs(abs(o.location.x)-.1)<.001: o.location.z=-.115; o.location.x*=1.25; o.scale=(.045,.04,.085)
    return r
def forge():
    T='#ff8a3a'; B='forge'
    import forge as FO                       # la vraie tête du boss, puis la même couverte de lave (dernière phase)
    def tete(feu):
        def f(e):
            r=FO._maitre(feu); montre(r,[r['head']]); r['root'].scale=(.86,)*3; r['root'].location=(0,0,-2.02); r['head'].rotation_euler=(math.radians(-8),0,math.radians(9))
        return f
    tetes(B,tete(False),(-1.,-1.,1.,1.),T,pivot=(0,-.05)); tetes(B,tete(True),(-1.1,-1.1,1.1,1.25),T,pivot=(0,-.05),nom='furie')
    reset_(); f,n=FER(),NOIR(); N=9
    for q in(-1,1): 
        for i in range(N): w=(G1-G0+.3)/N; box((G0-.15+w*(i+.5),-.1,q*(H2+.07)),(w*.985,.2,.14),[n,f][i%2],bevel=.025,wob=.02); sph((G0-.15+w*(i+.5),-.21,q*(H2+.07)),(.032,.025,.032),f)
    for x in(G0-.1,G1+.12): box((x,-.14,0),(.24,.26,.66),n,bevel=.05,wob=.03,sub=1); [sph((x,-.28,z),(.042,.03,.042),gold()) for z in(-.2,.2)]
    for x in(-.9,1.25): box((x,-.14,0),(.1,.24,.58),f,bevel=.03,wob=.02); [sph((x,-.27,z),(.034,.025,.034),gold()) for z in(-.22,.22)]
    # l'enclume, au bout
    P=[(-.42,.26),(-.2,.27),(.3,.27),(.3,.08),(.1,.02),(.08,-.16),(.24,-.3),(.24,-.4),(-.24,-.4),(-.24,-.3),(-.08,-.16),(-.1,.02),(-.2,.08)]; puff([(-x,z) for x,z in P],.34,f,loc=(3.72,-.12,.02),bevel=.05,wob=.02)
    photo(B,'cadre',LARGE,T)
    reset_(); g=grp(0); par(bow([(0,0,0),(.01,0,.3),(0,0,.66)],[.05,.045,.05],wood()),g); par(torus((0,0,.06),.055,.02,leath()),g); par(box((0,0,.7),(.5,.26,.28),FER(),bevel=.05,wob=.03,sub=1),g)
    for q in(-1,1): par(box((q*.22,0,.7),(.09,.31,.33),NOIR(),bevel=.03,wob=.02),g)
    par(box((0,0,.7),(.1,.3,.31),gold(),bevel=.02,wob=.02),g); photo(B,'marteau',(-.5,-.2,.5,1.1),T)
    reset_(); rouleau(clay('#ff9a0c','#ffc21c','#fff08a',rough=.35,emit=.25,scale=2.4)); photo(B,'vie',BANDE,'#ffc060',0,boucle=True)
    reset_(); M=clay('#ffd64a','#fff2a8','#ffab22',rough=.3,emit=.7,scale=5); sph((0,0,0),(.12,.12,.2),M,wob=.05); sph((.12,-.03,.04),(.045,)*3,M); photo(B,'bout',(-.4,-.4,.4,.4),T,1.5)
    reset_(); spark(0,0,.13,clay('#ffd64a','#fff2a8',emit=.8),y=0); photo(B,'grain',(-.2,-.2,.2,.2),T,1.)
# ------------------------------------------------------------------ LE CONSERVATEUR
OR=lambda:clay('#d99b28','#f1c24d','#b77716',rough=.34,metal=.3,scale=3.4)
def volute(x,z,s,sx,sz,m,y=-.16):
    P=[];W=[]
    for i in range(16): u=i/15; a=u*3.4*math.pi; r=s*(1-u*.86); P.append((x+sx*(s-r*math.cos(a))*1.,y-.05*u,z+sz*r*math.sin(a))); W.append(s*(.3-.17*u))
    tube(P,W,m,res=6); sph((x+sx*s,y-.06,z),(s*.2,)*3,m)
def conservateur():
    T='#7ab0ff'; B='conservateur'
    def tete(e):
        # son propre portrait, dans un cadre pendu à un clou
        r=ogre(-.02,12,2.05); h=r['head']; h.location.y+=.25
        q=1; torus((q*.082,-.225,.04),.062,.011,OR(),h,rot=(80,0,14)); tube([(.14,-.2,.02),(.17,-.18,-.1),(.13,-.17,-.2)],.006,OR(),h,res=2)
        g=lib.empty('beret',h,(-.03,0,.13),(-10,-14,0)); b=clay('#7a1f3a','#96304c',rough=.8,scale=5); sph((0,0,.03),(.235,.225,.075),b,g,wob=.02); sph((0,0,.105),(.022,.022,.03),b,g)
        n=clay('#2a4a8a','#4168ae',rough=.7,scale=4)
        for s in(-1,1): puff([(0,0),(s*.24,.13),(s*.26,-.13)],.12,n,loc=(0,-.42,-.5),bevel=.04)
        sph((0,-.48,-.5),(.065,.06,.07),n)
        box((0,.55,0),(1.12,.05,1.12),clay('#2f4a44','#3d5f55','#24382f',rough=.8,scale=1.6),bevel=.01)
        m=OR(); P=[(-.56,-.56),(.56,-.56),(.56,.56),(-.56,.56)]
        for i in range(4): a,b_=P[i],P[(i+1)%4]; tube([(a[0],.0,a[1]),((a[0]+b_[0])/2,.0,(a[1]+b_[1])/2),(b_[0],.0,b_[1])],[.085,.072,.085],m,wob=.02); sph((a[0],-.03,a[1]),(.125,.1,.125),m,wob=.03); sph((a[0],-.12,a[1]),(.05,.04,.05),clay('#c8281f','#e85a4a',rough=.25))
        tube([(-.42,.05,.58),(0,.05,.8),(.42,.05,.58)],.014,leath(),res=3); sph((0,-.02,.8),(.05,.05,.05),steel())
    tetes(B,tete,(-1.,-.85,1.,1.05),T,pivot=(0,.8))
    reset_(); m=OR(); bord(m,.075,hh=H2+.06); bord(clay('#8a5a14','#a8701c',rough=.4,metal=.2),.03,hh=H2+.015,y=-.16)
    for i in range(24):
        x=G0+.15+i*(G1-G0-.3)/23
        for q in(-1,1): sph((x,-.17,q*(H2+.075)),(.045,.04,.034),m,seg=14)
    for x,sx in((G1+.02,1),(G0-.02,-1)):
        for sz in(-1,1): volute(x-sx*.1,sz*(H2+.1),.13,sx,sz,m)
    x=.2                                                                  # coquille au milieu
    for i in range(7): a=math.radians(-66+22*i); o=tube([(x,-.16,.2),(x+.2*math.sin(a),-.2,.2+.27*math.cos(a))],[.02,.05],m,res=5)
    sph((x,-.22,.21),(.065,.05,.05),clay('#2a6ad0','#5a9af0',rough=.2,emit=.1))
    for sx in(-1,1): volute(x+sx*.16,.27,.085,sx,1,m)
    # palette du peintre, au bout
    pal=[(.42*math.cos(a)*(1+.12*math.cos(2*a+.6)),.33*math.sin(a)) for a in [2*math.pi*i/30 for i in range(30)]]; puff(pal,.09,wood(),loc=(3.78,-.1,.0),rot=(0,-16,0),bevel=.03); sph((3.9,-.17,-.15),(.07,.03,.06),dark())
    for i,c in enumerate(('#e23a3a','#ffc62e','#3a8af0','#4fc06a','#f0f0f0')): a=math.radians(40+i*44); sph((3.76+.26*math.cos(a),-.18,.02+.2*math.sin(a)),(.075,.05,.065),clay(c,rough=.3),wob=.03)
    photo(B,'cadre',LARGE,T)
    reset_(); rouleau(clay('#d81f56','#f0508a','#ffd23a',rough=.3,emit=.1,scale=1.5,cut=(.46,.54))); photo(B,'vie',BANDE,'#ffb090',0,boucle=True)
    # le pinceau suit la peinture : il est planté à la fin de la barre
    reset_(); g=grp(38); par(bow([(0,0,.3),(.012,0,.8),(0,0,1.25)],[.052,.045,.02],clay('#2a4a8a','#3a62ae',rough=.35)),g); par(cyl((0,0,.12),.075,.055,.22,OR(),bevel=.015),g); par(lathe([(.0005,-.26),(.35,-.2),(.95,-.05),(1.,.06),(.75,.14),(.0005,.15)],clay('#e02a62','#f86a9a',rough=.3,emit=.08),scale=(.1,.085,1.),wob=.03),g); photo(B,'bout',(-.4,-.4,1.1,1.25),T,1.8)
    reset_(); drop(0,-.05,.075,clay('#e02a62','#f86a9a',rough=.22,emit=.12)); photo(B,'grain',(-.2,-.2,.2,.2),T,1.3)
# ------------------------------------------------------------------ VORGATH
def vorgath():
    T='#ff7a30'; B='vorgath'
    def tete(e):
        r=chars.dragon((0,0,0),18,.5); c=r['head']; montre(r,[c]); r['root'].location=(0,0,0); bpy.context.view_layer.update(); p=c.matrix_world.translation; r['root'].location=(-p.x,-p.y,-p.z)
    tetes(B,tete,(-1.1,-.75,1.1,1.4),T)
    m=lambda:clay('#a8301f','#c44a28','#7d1c1a',rough=.45,scale=3.4); m2=lambda:clay('#6b1a1c','#84262a',rough=.5,scale=4)
    reset_(); M,M2,o=m(),m2(),boneM(); n=30
    for q in(-1,1): tube([(G0-.14+(G1-G0+.28)*i/n,-.12,q*(H2+.07)) for i in range(n+1)],[.088+(.012 if i%2 else -.008) for i in range(n+1)],M,res=7,wob=.03)
    for i in range(15):                                                    # crête
        x=-2.35+i*.4; h=.24-.007*i; puff([(-.12,0),(.12,0),(.07,h*.6),(.1,h*1.05),(-.06,h*.55)],.1,o if i%2 else M2,loc=(x,-.06,H2+.11),bevel=.025,wob=.01)
    for i in range(22): x=-2.7+i*.285; sph((x,-.2,H2+.05),(.1,.03,.055),M2 if i%3 else M,seg=12); sph((x+.14,-.2,-H2-.07),(.1,.03,.05),clay('#d98a4a','#eaa765',rough=.5),seg=12)
    for x in(-1.55,2.35):                                                  # pattes agrippées à la barre
        sph((x,-.2,H2+.09),(.2,.13,.12),M,wob=.03)
        for j in(-1,0,1): tube([(x+j*.12,-.24,H2+.1),(x+j*.135,-.33,.08),(x+j*.13,-.3,-.03)],[.062,.055,.045],M,res=6); lathe([(.5,0),(.42,.5),(.0005,1)],o,loc=(x+j*.13,-.31,-.02),rot=(172,0,0),scale=(.075,.075,.15),seg=12)
    sph((G1+.16,-.08,0),(.17,.2,.27),M,wob=.03)
    photo(B,'cadre',LARGE,T)
    reset_(); M,o=m(),boneM(); tube([(-.15,0,0),(.12,0,-.05),(.36,0,.04),(.46,0,.28),(.34,0,.5)],[.2,.17,.13,.095,.07],M,res=8,wob=.03); sph((.32,0,.58),(.17,.17,.16),o,wob=.03)
    for a in range(0,360,45): t=math.radians(a); lathe([(.5,0),(.4,.5),(.0005,1)],o,loc=(.32+.14*math.cos(t),0,.58+.13*math.sin(t)),rot=(0,90-a,0),scale=(.085,.085,.16),seg=10)
    photo(B,'queue',(-.6,-.5,1.,1.1),T)
    # aile vue de face, à gauche ; le jeu la retourne pour l'autre côté
    reset_(); w=clay('#c4512c','#a83d26','#d9713c',rough=.6,scale=2.4); puff([(0,0),(.35,.42),(.72,.62),(1.02,.5),(1.12,.12),(.9,.2),(.78,-.08),(.58,.1),(.42,-.16),(.24,.02),(.05,-.2)],.05,w,loc=(0,.04,0),bevel=.015,wob=.02)
    for P in([(0,0,0),(.35,0,.42),(.72,0,.62),(1.04,0,.5),(1.13,0,.1)],[(.72,0,.6),(.8,0,.25),(.78,0,-.06)],[(.72,0,.6),(.52,0,.2),(.42,0,-.14)]): tube(P,[.075,.06,.05,.035,.01][:len(P)] if len(P)>3 else [.04,.032,.01],m2(),res=6)
    lathe([(.5,0),(.42,.5),(.0005,1)],boneM(),loc=(.72,0,.64),scale=(.09,.09,.18),seg=12); photo(B,'aile',(-.3,-.5,1.4,1.),T)
    reset_(); rouleau(clay('#d81e08','#f4500c','#ffa21a',rough=.4,emit=.22,scale=2.2)); photo(B,'vie',BANDE,'#ffc060',0,boucle=True)
    reset_(); flame(0,-.2,.5,.13,fire(),.1); flame(.05,-.2,.34,.09,fireY(),.15,-.1); flame(-.06,-.17,.3,.07,fire(),-.3,-.03); photo(B,'bout',(-.4,-.4,.4,.5),T,1.5)
    reset_(); drop(0,-.05,.055,fireY(),12); photo(B,'grain',(-.2,-.2,.2,.2),T,1.2)
BOSS={'commun':commun,'matriarche':matriarche,'micacael':micacael,'forge':forge,'conservateur':conservateur,'vorgath':vorgath}
if __name__=='__main__':
    a=[x for x in sys.argv[1:] if x[0]!='-']
    for k in a or BOSS: BOSS[k]()
