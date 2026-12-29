"""Une icône par amélioration ou variante de sort (T_Amel_<id>, ids d'ArcUpgrades.cpp).
Usage : python ameliorations.py [--brouillon] [id ...]   (sans id : tout)
Amélioration : les couleurs du sort, avec plus de choses dedans. Variante : une autre couleur ou une autre forme."""
import colorsys
import icones as I
from icones import *
SORTS=dict(ICO); ICO.clear()
def amel(nom,tint,cam=1.): return ico('ameliorations','T_Amel_'+nom,tint,cam=cam)
# --- outils
def bloc(f,loc=(0,0,0),s=1.,rot=0.,sx=1.):
    """dessine f dans un groupe déplacé, tourné et réduit (sx=-1 : en miroir)"""
    avant=set(D.objects); f(); neufs=[o for o in D.objects if o not in avant and o.parent is None]
    g=empty('bloc',None,loc,(0,rot,0),s); g.scale=(s*sx,s,s)
    for o in neufs: o.parent=g
    return g
def sort(nom,**k): return bloc(SORTS['T_Sort_'+nom][1],**k)
def teint(f,h,sat=1.,val=1.):
    """dessine f avec toutes ses pâtes à la teinte h (0 à 1)"""
    vrai=I.clay
    def T(x):
        if not x: return x
        r,g,b=(int(x[i:i+2],16)/255 for i in(1,3,5)); _,s,v=colorsys.rgb_to_hsv(r,g,b)
        return '#%02x%02x%02x'%tuple(round(255*q) for q in colorsys.hsv_to_rgb(h,min(1,s*sat),min(1,v*val)))
    I.clay=lambda a,b=None,c=None,**k: vrai(T(a),T(b),T(c),**k)
    try: return f()
    finally: I.clay=vrai
def pol(r,a,c=(0,0)): t=math.radians(a); return c[0]+r*math.cos(t),c[1]+r*math.sin(t)
def pointe(x,z,a,s,m,y=0.): return puff([(0,.6),(.62,-.4),(-.62,-.4)],.3,m,loc=(x,y,z),rot=(0,90-a,0),scale=s,bevel=.09)
def ronde(r,a0,a1,w,m,y=0.,c=(0,0),t=2.3):
    """flèche courbe de l'angle a0 à a1"""
    n=14; P=[pol(r,a0+(a1-a0)*i/(n-1),c) for i in range(n)]
    bow([(x,y,z) for x,z in P],[max(.012,w*min(1,.15+i/(n*.5))) for i in range(n)],m,wob=.02)
    x,z=pol(r,a1+(4 if a1>a0 else -4),c); pointe(x,z,a1+(90 if a1>a0 else -90),w*t*1.25,m,y=y-.02)
def pointilles(p,q,h,m,n=5,s=.055,y=-.4):
    """petites billes en cloche de p vers q"""
    for i in range(n): u=(i+.5)/n; sph((p[0]+(q[0]-p[0])*u,y,p[1]+(q[1]-p[1])*u+h*4*u*(1-u)),(s,s,s),m,wob=.01)
def zig(pts,w,m,y=0.):
    """trait de foudre à angles vifs"""
    up=[];dn=[]
    for i,(x,z) in enumerate(pts):
        a=pts[max(0,i-1)]; b=pts[min(len(pts)-1,i+1)]; dx,dz=b[0]-a[0],b[1]-a[1]; L=math.hypot(dx,dz); k=w*(1-.8*i/(len(pts)-1)); up.append((x-dz/L*k,z+dx/L*k)); dn.append((x+dz/L*k,z-dx/L*k))
    return puff(up+dn[::-1],max(.1,w*1.4),m,loc=(0,y,0),bevel=.04)
def boom(x,z,r,y=.4,m=None):
    for k,(q,mm) in enumerate(zip((1.,.78,.58),m or (fireD(),fire(),fireY()))): star(x,z,r*q,mm,y=y-.12*k,n=9,k=.62,th=.14,rot=5+17*k)
def flaque(x,z,w,m,h=.24,y=0.): 
    for dx,dz,a,b in((0,0,1.,1.),(-.55,-.1,.5,.8),(.55,-.12,.52,.75)): sph((x+dx*w,y-.05*abs(dx),z+dz*h),(w*a,.34,h*b*.8),m,wob=.04)
def flammes(x0,x1,z,h,n,y=-.1,m=None):
    A,Y=m or (fire(),fireY())
    for i in range(n):
        u=i/(n-1) if n>1 else .5; x=x0+(x1-x0)*u; k=h*(.72+.34*((i*5+2)%3)/2); flame(x,z,k,.17*h/.7,A,lean=.12*(-1)**i,y=y+.08*(i%2)); flame(x,z,k*.55,.09*h/.7,Y,lean=-.05,y=y-.2)
def yeux(x,z,d,r,y,fache=0.,m=None):
    for s in(-1,1):
        eye(x+s*d,z,r,y,m or cream(),dark(),0,0)
        if fache: bow([(x+s*d*.25,y-r*.75,z+r*(1.25-fache)),(x+s*(d+r),y-r*.6,z+r*(1.25+fache*.5))],[r*.36,r*.28],dark())
def etincelles(L,m,y=-.45):
    for x,z,r in L: spark(x,z,r,m,y=y)
# --- objets
def bouclier(g,a=None,b=None):
    a=a or red(); b=b or wood()
    for i in range(5):
        x=(i-2)*.225; h=1.3*math.sqrt(max(.2,1-(x/.68)**2)); par(box((x,0,0),(.215,.15,h),[a,b][i%2],bevel=.04,wob=.03,sub=1),g)
    par(torus((0,0,0),.65,.085,steel(),rot=(90,0,0),wob=.02),g)
    for q in range(0,360,60): x,z=pol(.65,q); par(sph((x,-.09,z),(.06,.05,.06),gold()),g)
    par(sph((0,-.12,0),(.27,.22,.27),steel(),wob=.02),g)
    for s in(-1,1): par(bow([(s*.2,-.2,.06),(s*.42,-.34,.1),(s*.46,-.5,.36)],[.1,.08,.008],boneM()),g)
def epee(g,m=None):
    par(puff([(-.17,-.3),(-.19,.62),(0,1.02),(.19,.62),(.17,-.3)],.14,m or steel(),bevel=.06,wob=.015),g); par(bow([(0,-.08,-.25),(0,-.08,.6)],[.04,.008],dsteel()),g)
    par(bow([(-.36,0,-.34),(0,0,-.4),(.36,0,-.34)],[.1,.09,.1],gold()),g); par(bow([(0,0,-.42),(0,0,-.76)],[.09,.08],leath()),g); par(sph((0,0,-.84),(.13,.12,.13),gold()),g)
OR=lambda:clay('#f0b23a','#ffd266','#d08c1c',rough=.38,metal=.15)
BLEU=lambda:clay('#3f5f8a','#2f4a70')
def marteau(g,hs=1.): hammer(g,steel(),dsteel(),wood(),hs)
def marteau_or(g,hs=1.): hammer(g,OR(),cream(),BLEU(),hs)
def botte(V=None,B=None):
    V=V or clay('#5b3fb8','#7a5ce0','#452c94'); g=grp(-10)
    par(bow([(-.12,0,.62),(-.12,0,.1),(-.08,0,-.32)],[.3,.25,.27],V,wob=.04),g); par(sph((.06,0,-.42),(.42,.3,.24),V,wob=.04),g); par(sph((.38,0,-.42),(.27,.27,.21),V,wob=.04),g); par(bow([(.55,0,-.36),(.72,0,-.24),(.7,0,-.06)],[.16,.09,.01],V),g)
    par(torus((-.12,0,.64),.27,.1,clay('#e8a52c','#ffc95a'),wob=.03),g); par(torus((-.09,0,-.1),.255,.055,gold(),rot=(0,6,0)),g); par(box((.13,0,-.67),(.98,.5,.12),leath(),bevel=.05,wob=.03,sub=1),g)
    par(B() if B else bolt(zapW(),th=.12,loc=(-.1,-.32,.26),scale=.24),g)
def fl_givre(g,L=1.02,t=.08):
    arrow(g,ice(),[ice(),iceW()],L=L,t=t,tip=False)
    for x,h,w,r in((0,.62,.2,0),(-.13,.38,.13,-30),(.13,.38,.13,30)): par(crystal(x,.34,h,w,iceW() if r==0 else ice(),rot=r,y=-.05),g)
def bombe(g):
    K=clay('#2c2838','#45405a','#1c1826',rough=.35); arrow(g,steel(),[red(),fireY()],L=1.06,t=.085,tip=False); par(sph((0,-.12,.3),(.33,.31,.33),K,wob=.03),g); par(torus((0,-.12,.02),.13,.05,gold()),g); par(puff([(0,.3),(.2,-.06),(-.2,-.06)],.18,steel(),loc=(0,-.12,.68),bevel=.06),g)
HUILE=lambda:clay('#6b4119','#94602a','#4a2a10',rough=.2,bump=.6)
NUAGE=lambda:(clay('#4d5688','#6c78b0','#39406a'),clay('#6f7cb8','#8f9cd4','#4d5688'))
OMBRE=lambda:clay('#3a1a66','#5a2f9a','#241044',emit=.05)
def aile(sx,c,s=1.,m=None):
    A=m or cream(); B=clay('#ffe9a8','#ffd566',emit=.1)
    for i,a in enumerate((20,42,64,86)):
        l=(.72-.07*i)*s; x,z=pol(l,a); x2,z2=pol(l*.5,a-8); bow([(c[0],.1-.04*i,c[1]),(c[0]+sx*x2,.1-.04*i,c[1]+z2),(c[0]+sx*x,.1-.04*i,c[1]+z)],[.09*s,.13*s,.02],[A,B][i%2],wob=.02)
def gobelin(x,z,s,y=-.1,ko=False):
    G=clay('#869bbb','#a6b8d4','#62769a')  # l'argile gris-bleu des petits ennemis (Art/source/sobre.py)
    sph((x,y,z),(.5*s,.42*s,.44*s),G,wob=.03)
    for q in(-1,1): bow([(x+q*.4*s,y,z+.05*s),(x+q*.68*s,y,z+.2*s),(x+q*.92*s,y,z+.34*s)],[.15*s,.11*s,.01],G)
    if ko:
        for q in(-1,1):
            for r in(-1,1): bow([(x+q*.2*s-.09*s,y-.42*s,z+.08*s-r*.09*s),(x+q*.2*s+.09*s,y-.42*s,z+.08*s+r*.09*s)],[.035*s,.035*s],dark())
    else: yeux(x,z+.07*s,.2*s,.13*s,y-.36*s)
    sph((x,y-.4*s,z-.2*s),(.15*s,.06*s,.08*s),dark()); sph((x,y-.45*s,z-.04*s),(.08*s,.09*s,.07*s),G)
# ================================================================ GUERRIER
@amel('belier','#ff9040')
def _():
    W=clay('#ff9a4a','#ffbf6a','#ffe0a0',emit=.2); E=clay('#8a6a4a','#a88660','#6b4f35')
    torus((0,.45,0),.92,.075,W,rot=(90,0,0),wob=.05); star(0,0,.86,fireD(),y=.35,n=12,k=.74,th=.1)
    for i in range(8): x,z=pol(.93,i*45+20); box((x,.1,z),(.2,.18,.16),E,rot=(0,i*37,0),bevel=.05,wob=.05,sub=1)
    bloc(lambda:bouclier(grp()),s=.84)
@amel('elan','#ffb040')
def _():
    G=clay('#ffc62e','#ffe07a',emit=.25); bloc(lambda:bouclier(grp(0,yaw=-12)),s=.76)
    for a in(100,280): ronde(.86,a,a+125,.09,G,y=.05)
@amel('charge_ardente','#ff5a20')
def _():
    for q,l,w,m,y in((.5,1.15,.2,fireD(),.4),(.1,1.5,.26,fire(),.35),(-.3,1.45,.24,fireD(),.4),(.34,1.25,.15,fire(),.2),(-.12,1.3,.15,fireY(),.15),(-.52,1.05,.15,fire(),.2)):
        bow([(.5-l*u,y,q*(.9+.2*u)+.13*math.sin(u*5+q*4)+.2*u) for u in(0,.3,.6,.85,1)],[w,w,w*.75,w*.4,.004],m,wob=.04)
    bloc(lambda:bouclier(grp(8,yaw=-26),fire(),fireD()),loc=(.3,-.1,-.02),s=.84); flammes(.0,.62,.52,.42,3,y=-.1)
@amel('tempete_lames','#ff4040')
def _():
    S=clay('#e2362a','#ff7a55','#ffb08a',emit=.12)
    for r,w in((.93,.11),(.72,.08),(.53,.06)): arcband(r,30,200,w,S,y=.3); arcband(r,215,375,w,S,y=.3)
    for a in(-38,0,38): bloc(lambda:epee(grp()),loc=(.012*a,-.05-.002*a,.02),s=.82,rot=a)
@amel('lames_folles','#ff5040')
def _():
    sort('tourbillon',loc=(-.27,0,-.27),s=.72); sort('tourbillon',loc=(.6,-.1,.56),s=.38,rot=40); sort('tourbillon',loc=(.74,-.1,-.62),s=.24,rot=20)
    pointilles((-.25,.42),(.3,.8),.08,cream(),4)
@amel('cyclone','#80c0e0',cam=1.08)
def _():
    A=clay('#8fb4c8','#b8d6e4','#6a90a8',emit=.05); B=clay('#d6ecf4','#a9cbdc',emit=.1)
    for i in range(7): r=.12+.105*i; torus((.10*math.sin(i*1.1),0,-.84+i*.255),r,.105+.012*i,[A,B][i%2],rot=(14,8*math.sin(i*1.7),0),wob=.06)
    for x,z,s in((-.98,-.3,1),(.98,-.3,-1),(-.94,-.72,1),(.94,-.72,-1)): bow([(x,-.2,z),(x+s*.3,-.2,z)],[.05,.075],red()); pointe(x+s*.4,z,0 if s>0 else 180,.19,red(),y=-.2)
    bloc(lambda:epee(grp()),loc=(.28,-1.1,.36),s=.42,rot=62); bloc(lambda:epee(grp()),loc=(-.3,-.95,-.02),s=.36,rot=-55)
@amel('ricochet','#8fa8ff')
def _():
    T_=clay('#7f8fc0','#c0ccf0',emit=.12); P=[(-.88,.55),(-.45,-.72),(.0,.1),(.42,-.72),(.52,-.2)]
    for a,b in zip(P,P[1:]): bow([(a[0],.3,a[1]),(b[0],.3,b[1])],[.045,.075],T_)
    for x,z in(P[1],P[3]): star(x,z-.05,.27,zap(),y=.1,n=8,k=.55,th=.1)
    star(P[0][0]+.06,P[0][1],.2,zap(),y=.1,n=8,k=.55,th=.1); bloc(lambda:marteau(grp(yaw=-16)),loc=(.38,-.2,.26),s=.66,rot=28)
@amel('retour','#8fa8ff')
def _():
    ronde(.82,15,282,.1,clay('#ff8a3a','#ffb45a',emit=.2),y=.35); bloc(lambda:marteau(grp(yaw=-16)),loc=(.04,-.1,.02),s=.76,rot=32)
    for x,z,a in((.62,-.62,.2),(.82,-.34,.14)): star(x,z,a,zap(),y=-.2,rot=12,th=.1)
@amel('marteau_foudre','#ffe040')
def _():
    V=clay('#5a4ab0','#7a68d8','#403088',rough=.4,metal=.15)
    for x,z,r,s in((-.68,.34,-12,.62),(.72,-.38,12,.58)): bolt(zap(),th=.22,loc=(x,.45,z),rot=(0,r,0),scale=s)
    bloc(lambda:hammer(grp(yaw=-16),V,zap(),leath(),1.),loc=(0,-.1,-.02),s=.86,rot=30)
    etincelles(((-.62,-.62,.17),(.84,.62,.14),(-.12,.92,.13)),zapW(),y=-.7)
@amel('ralliement','#ff5030',cam=1.06)
def _():
    bow([(-.62,0,-.95),(-.6,0,0),(-.62,0,.9)],[.075,.07,.07],wood()); sph((-.62,0,.95),(.13,.12,.13),gold()); 
    puff([(-.6,.82),(-.2,.72),(.25,.86),(.86,.74),(.66,.36),(.86,-.06),(.25,.04),(-.2,-.1),(-.6,.0)],.16,red(),bevel=.06,wob=.05)
    bloc(SORTS['T_Sort_cri'][1],loc=(.02,-.22,.38),s=.42)
    T1,T2=clay('#1fae9a','#35d0b8','#158a80',emit=.06),clay('#7ff0dc','#4fe0c8','#c8fff4',emit=.14)
    for x,z,s in((-.2,-.58,.34),(.62,-.5,.4)): puff([(a*s,b*s) for a,b in shield_pts(.8,.95)],.16,T1,loc=(x,-.35,z),bevel=.05); puff([(a*s*.62,b*s*.62) for a,b in shield_pts(.8,.95)],.12,T2,loc=(x,-.45,z),bevel=.04)
@amel('soif_sang','#ff3050')
def _():
    B=clay('#c8142c','#ee3a4c','#8f0c20',rough=.28,emit=.06); drop(0,-.24,.62,B,sq=1.05)
    yeux(0,-.12,.24,.16,-.42,.5,zapW()); sph((0,-.5,-.52),(.32,.12,.15),dark())
    for x in(-.17,.17): lathe([(1,0),(.7,.5),(.0005,1)],cream(),None,seg=14,loc=(x,-.62,-.42),rot=(180,0,0),scale=(.07,.06,.2))
    for x,z,s in((-.76,.0,.13),(.76,.08,.15),(-.55,.55,.1),(.55,.62,.11)): drop(x,z,s,B)
@amel('cri_givre','#60d8ff')
def _():
    teint(lambda:sort('cri',loc=(0,0,.04),s=.92),.54,.85,1.12); W=iceW()
    for x,l in((-.42,.3),(-.2,.4),(.05,.3),(.27,.42),(.46,.26)): lathe([(1,0),(.6,.5),(.0005,1)],W,None,seg=10,loc=(x,-.25,-.42-.1*(1-abs(x))),rot=(180,0,0),scale=(.08,.08,l))
    for x,h,r in((-.26,.4,-20),(0,.55,0),(.26,.42,22)): crystal(x,.5,h,.14,W,rot=r,y=-.1)
# ================================================================ MAGE
@amel('arc_fourchu','#ffe040')
def _():
    Z,W=zap(),zapW()
    for m,w,y in((Z,.15,0),(W,.055,-.14)):
        zig([(-.72,.0),(-.4,.2),(-.28,-.1),(.02,.06)],w,m,y); zig([(-.02,.02),(.2,.42),(.3,.24),(.62,.68)],w,m,y); zig([(-.02,.08),(.24,-.3),(.3,-.1),(.62,-.6)],w,m,y)
    B=clay('#4b4470','#6a5fa0','#373058')
    for x,z in((.68,.62),(.68,-.6)): sph((x,-.1,z),(.27,.27,.27),B,wob=.05); yeux(x,z+.02,.1,.085,-.32)
    sph((-.74,-.05,0),(.2,.2,.2),arcW()); torus((-.74,-.05,0),.28,.04,arc_(),rot=(60,20,0))
@amel('surcharge','#ffe040')
def _():
    boom(0,0,.95,m=(clay('#5b3fb8','#7a5ce0',emit=.1),zap(),zapW())); sph((0,-.1,0),(.4,.38,.4),clay('#4b4470','#6a5fa0','#373058'),wob=.05)
    for q in(-1,1):
        for r in(-1,1): bow([(q*.15-.07,-.5,.06-r*.07),(q*.15+.07,-.5,.06+r*.07)],[.03,.03],cream())
    sph((0,-.48,-.16),(.09,.05,.07),dark())
    for a in(35,145,-35,215): x,z=pol(.74,a); bolt(zap(),th=.2,loc=(x,-.3,z),rot=(0,90-a,0),scale=.32)
@amel('arc_givre','#60d8ff')
def _():
    teint(lambda:sort('chaine',s=.94),.54,.8,1.1)
    bloc(lambda:flake(iceW(),.9,.15),loc=(-.38,-.5,.02),s=.36); bloc(lambda:flake(iceW(),.9,.15),loc=(.6,-.5,-.5),s=.32)
@amel('deluge','#5090ff')
def _():
    A,B=NUAGE(); cloud(0,.5,.8,A,B); bolt(zap(),th=.2,loc=(0,-.3,-.18),scale=.46)
    flaque(0,-.68,.86,waterD(),.26); flaque(0,-.66,.62,water(),.17,y=-.2)
    for x,z,s in((-.5,0,.11),(-.3,-.32,.09),(.5,.02,.11),(.34,-.3,.09)): drop(x,z,s,water(),y=-.1)
    for q in(-1,1): zig([(q*.1,-.62),(q*.34,-.52),(q*.4,-.68),(q*.72,-.6)],.06,zap(),y=-.6)
@amel('nuage_chasseur','#6080ff')
def _():
    A,B=NUAGE(); 
    for z,l in((.42,.5),(.12,.66),(-.18,.5)): bow([(-.98,.3,z),(-.98+l*.6,.3,z+.04),(-.98+l,.3,z)],[.006,.06,.08],B)
    cloud(.16,.16,.98,A,B); yeux(.3,.16,.22,.17,-.42,.5,zapW()); sph((.32,-.45,-.2),(.27,.12,.12),dark())
    for i in range(4): lathe([(1,0),(.6,.5),(.0005,1)],cream(),None,seg=12,loc=(.14+i*.12,-.58,-.13),rot=(180,0,0),scale=(.055,.05,.13))
    for x,r in((-.12,10),(.62,-10)): bolt(zap(),th=.2,loc=(x,-.1,-.62),rot=(0,r,0),scale=.34)
@amel('nuage_fidele','#9070ff')
def _():
    A,B=clay('#7f8cc8','#a5b1e4','#5f6aa4'),clay('#b4bfec','#d4dcff'); cloud(.02,.55,.72,A,B); yeux(.02,.58,.16,.1,-.36); bow([(-.08,-.44,.42),(.02,-.46,.36),(.12,-.44,.42)],[.028,.032,.028],dark())
    for q in(-1,1): sph((.02+q*.3,-.36,.46),(.08,.03,.05),clay('#ff9ab0',emit=.1))
    V=clay('#5b3fb8','#7a5ce0','#452c94'); lathe([(.82,-.88),(.84,-.8),(.42,-.72),(.34,-.5)],V,None,seg=36,scale=(1,.6,1),wob=.04); tube([(0,0,-.72),(.0,0,-.42),(.08,0,-.14),(.3,-.05,-.06)],[.4,.28,.15,.03],V,wob=.04)
    torus((0,0,-.64),.41,.06,gold(),wob=.02); star(0,-.6,.13,zapW(),y=-.45,th=.08)
    for x,z in((-.52,.1),(-.3,-.02),(.56,.1)): drop(x,z,.075,water())
@amel('sol_ardent','#ff5a20')
def _():
    E=clay('#4a2f2a','#6b4238','#30201e'); cyl((0,0,-.92),.94,.9,.22,E,wob=.05); flaque(0,-.68,.72,fireY(),.12,y=-.15); flammes(-.72,.72,-.66,.62,6,y=-.25)
    sort('boule_feu',loc=(.14,.1,.36),s=.62)
@amel('eclats_feu','#ff6020')
def _():
    for i in range(5):
        a=90+i*72; c=pol(.7,a); d=pol(1,a); n=(-d[1],d[0])
        for k,l,w,m,y in((0,.52,.17,fireD(),.15),(.13,.4,.09,fire(),.1),(-.13,.4,.09,fire(),.1),(0,.4,.1,fireY(),-.12)):
            bow([(c[0]+n[0]*k*.5,y,c[1]+n[1]*k*.5),(c[0]-d[0]*l*.5+n[0]*k,y,c[1]-d[1]*l*.5+n[1]*k),(c[0]-d[0]*l+n[0]*k*1.5,y,c[1]-d[1]*l+n[1]*k*1.5)],[w,w*.7,.004],m,wob=.03)
        sph((c[0],-.08,c[1]),(.21,.2,.21),fire(),wob=.07); sph((c[0]+d[0]*.03,-.25,c[1]+d[1]*.03),(.12,.08,.12),fireY(),wob=.04)
        x,z=pol(.8,a+36); sph((x,-.1,z),(.05,.05,.05),fireY())
    boom(0,0,.34,y=-.05)
@amel('soleil_lent','#ffb030')
def _():
    for i in range(12): a=i*30; x,z=pol(.95 if i%2 else .84,a); x0,z0=pol(.5,a); bow([(x0,.2,z0),((x0+x)/2+.03*z,.2,(z0+z)/2-.03*x),(x,.2,z)],[.17,.12,.01],[fire(),fireY()][i%2],wob=.03)
    sph((0,0,0),(.6,.5,.6),clay('#ff9a1a','#ffc23a','#f2700f',emit=.22),wob=.05); K=clay('#7a2408')
    for q in(-1,1): bow([(q*.12,-.52,.08),(q*.24,-.52,.02),(q*.36,-.48,.09)],[.04,.05,.04],K); sph((q*.36,-.42,-.1),(.1,.05,.07),clay('#ff6a3a',emit=.15))
    bow([(-.13,-.53,-.17),(0,-.55,-.23),(.13,-.53,-.17)],[.035,.042,.035],K)
@amel('sillage','#ffe040')
def _():
    for z,w,k in((.36,.1,0),(-.0,.15,1),(-.42,.11,0)): zig([(.35,z),(.05,z+.14),(-.05,z-.12),(-.4,z+.12),(-.48,z-.12),(-.98,z+.04)],w,[zap(),clay('#a37bff','#c9a8ff',emit=.2)][1-k],y=.3)
    bloc(botte,loc=(.32,-.1,.04),s=.72); star(-.56,.02,.24,zapW(),y=-.1,n=8,k=.5,th=.1); star(-.82,-.42,.15,zapW(),y=-.1,n=8,k=.5,th=.1)
@amel('double_pas','#ffe040')
def _():
    G=clay('#b9a0f5','#d9c8ff','#9a7ce8',emit=.18); bloc(lambda:botte(G),loc=(-.4,.35,.3),s=.62); bloc(botte,loc=(.28,-.2,-.22),s=.74); ronde(.62,150,58,.065,zap(),y=-.5,c=(.24,.28)); etincelles(((-.72,-.42,.17),(-.46,-.72,.12)),zapW())
@amel('pas_braise','#ff5a20')
def _():
    def F():
        g=grp(0,(-.1,-.34,.2)); 
        for a,w,m,y in((.46,.13,fireY(),0),(.26,.07,zapW(),-.08)): par(flame(0,-.14,a,w,m,y=y),g)
        return g
    flaque(.04,-.76,.8,fire(),.16); flammes(-.82,-.42,-.72,.6,3,y=.1); flammes(.5,.86,-.72,.5,2,y=.1)
    bloc(lambda:botte(clay('#a82818','#d0402a','#7c1812'),F),loc=(.04,-.15,.12),s=.92); flammes(-.6,.1,-.78,.26,4,y=-.6)
# ================================================================ CLERC
@amel('raz_maree','#40a0ff',cam=1.06)
def _():
    sort('vague',loc=(.44,0,-.06),s=.62); sort('vague',loc=(-.44,0,-.06),s=.62,sx=-1); W=water()
    for a,l,w in((90,.98,.13),(68,.82,.1),(112,.82,.1)): x,z=pol(l,a,(0,-.12)); bow([(0,.3,-.4),(x*.5,.3,z*.45),(x,.3,z)],[.16,w,.02],W); sph((x,.2,z),(.1,.1,.1),foam())
    for x in(-.66,-.33,0,.33,.66): sph((x,-.4,-.68),(.22,.14,.13),foam(),wob=.05)
@amel('ressac','#40a0ff')
def _():
    sort('vague',loc=(.16,.1,.14),s=.78,sx=-1); O=clay('#ffc23a','#ffe27a',emit=.25)
    bow([(.9,-.6,-.62),(.3,-.6,-.76),(-.45,-.6,-.64)],[.03,.09,.1],O); pointe(-.62,-.6,170,.3,O,y=-.6)
@amel('vague_lumiere','#ffd060')
def _():
    teint(lambda:sort('vague',s=.95),.125,.85,1.25); heart(clay('#ff6f86','#ff9aa8','#e84a68',emit=.08),.27,(.12,-.55,-.28),8,.6); etincelles(((-.72,.62,.2),(.86,-.3,.14),(-.35,.92,.12)),zapW())
@amel('purification','#80ffe0')
def _():
    A=clay('#7fe8e0','#b6fff4','#4fc8c8',rough=.25,emit=.1); drop(0,-.24,.6,A); X=cream(); bow([(0,-.5,-.5),(0,-.52,.06)],[.1,.1],X); bow([(-.25,-.52,-.2),(.25,-.52,-.2)],[.1,.1],X)
    torus((0,0,-.3),.84,.045,zapW(),rot=(18,-10,0)); G=clay('#7ccc1c','#a8e62e',emit=.1)
    for x,z,s,m in((-.78,.42,.15,G),(-.6,.72,.09,G),(-.92,.7,.07,G)): sph((x,-.05,z),(s,s,s),m)
    flame(.74,.3,.5,.15,fire(),lean=.15); flame(.74,.32,.28,.08,fireY(),y=-.16); etincelles(((.42,.62,.13),(-.4,.26,.1),(.62,-.72,.15)),zapW())
@amel('armure_foi','#ffd060')
def _():
    puff(shield_pts(.84,.98),.28,gold(),bevel=.12,wob=.02); puff([(x*.8,z*.8) for x,z in shield_pts(.84,.98)],.2,clay('#4f82c0','#74a8e0','#3a6298'),loc=(0,-.13,0),bevel=.08)
    heart(clay('#ff6f86','#ff9aa8','#e84a68',emit=.08),.44,(0,-.3,.02),0,.5); X=cream(); bow([(0,-.5,-.17),(0,-.52,.22)],[.07,.07],X); bow([(-.17,-.52,.06),(.17,-.52,.06)],[.07,.07],X)
@amel('resurrection','#ffe080',cam=1.06)
def _():
    G=clay('#fff0b0','#ffe27a',emit=.3)
    for a in range(20,170,26): x,z=pol(1.02,a,(0,-.25)); x0,z0=pol(.5,a,(0,-.25)); bow([(x0,.6,z0),(x,.6,z)],[.09,.01],G)
    S=clay('#8d8798','#a8a2b4','#6e687a'); box((0,.25,-.46),(1.05,.3,.86),S,bevel=.12,wob=.05,sub=1); sph((0,.25,-.04),(.5,.16,.3),S,wob=.04); flaque(0,-.86,.8,clay('#5f8a42','#7aa858'),.13,y=-.1)
    F=clay('#eaf6ff','#cfe6fa','#ffffff',rough=.4,emit=.18); tube([(.3,-.35,-.68),(.12,-.35,-.42),(0,-.35,-.05),(0,-.35,.3),(0,-.35,.5)],[.02,.16,.32,.36,.34],F,wob=.03); sph((0,-.35,.46),(.35,.34,.3),F,wob=.02)
    for q in(-1,1): bow([(q*.28,-.4,.12),(q*.52,-.45,.28),(q*.6,-.45,.46)],[.12,.1,.05],F); sph((q*.13,-.7,.34),(.055,.04,.08),dark()); sph((q*.23,-.66,.2),(.06,.03,.04),clay('#ff9ab0',emit=.1))
    bow([(-.07,-.71,.19),(0,-.72,.15),(.07,-.71,.19)],[.022,.026,.022],dark()); torus((0,-.35,.92),.25,.055,G,rot=(22,-8,0))
@amel('priere_vengeresse','#ff5040')
def _():
    for a in range(0,360,30): x,z=pol(.98 if a%60 else .82,a+15); x0,z0=pol(.45,a+15); bow([(x0,.4,z0),(x,.4,z)],[.11,.008],[red(),fire()][a//30%2])
    for r in(-1,1): bloc(lambda:epee(grp()),loc=(0,.12,.0),s=1.,rot=r*42)
    heart(clay('#c8283a','#ee4a55','#8f1424',emit=.05),.6,(0,-.2,-.06),0,.6); yeux(0,.04,.2,.14,-.52,.5,zapW()); bow([(-.16,-.6,-.28),(0,-.62,-.2),(.16,-.6,-.28)],[.035,.045,.035],dark())
    torus((0,-.25,.66),.27,.055,clay('#ffe27a','#ffc23a',emit=.4),rot=(20,-8,0))
@amel('trio_sacre','#ffc040')
def _():
    G=clay('#fff0b8','#ffd860',emit=.35); torus((0,.6,.22),.6,.05,G,rot=(90,0,0))
    for a in range(-20,220,24): x,z=pol(.84,a,(0,.22)); x0,z0=pol(.55,a,(0,.22)); bow([(x0,.6,z0),(x,.6,z)],[.07,.01],G)
    for i,a in enumerate((-58,58,0)): x,z=pol(.34,90-a,(0,-.22)); bloc(lambda:marteau_or(grp(yaw=-10),.72),loc=(x,-.35*(i==2),z),s=.72,rot=a)
@amel('jugement','#ffd060')
def _():
    G=clay('#fff0b8','#ffd860',emit=.35)
    for a in range(0,360,30): x,z=pol(.98 if a%60 else .8,a,(0,.05)); bow([(0,.6,.05),(x,.6,z)],[.14,.01],G)
    M=OR(); bow([(0,0,-.78),(0,0,.62)],[.085,.07],M); sph((0,0,.72),(.13,.12,.13),M); cyl((0,0,-.95),.42,.26,.2,M,wob=.03); bow([(-.68,0,.42),(0,0,.52),(.68,0,.42)],[.05,.075,.05],M)
    for q in(-1,1):
        z=-.22-.08*q
        for d in(-.24,.24): bow([(q*.66,-.02,.4),(q*.66+d,-.02,z)],[.02,.02],dsteel())
        lathe([(.0005,-.17),(.2,-.14),(.32,0),(.28,.02),(.0005,-.05)],M,None,seg=28,loc=(q*.66,-.02,z))
    heart(clay('#ff6f86','#ff9aa8','#e84a68',emit=.08),.2,(.66,-.2,-.14),0,.7); bloc(crane,loc=(-.66,-.1,.05),s=.25)
@amel('orbite','#ffc040')
def _():
    G=clay('#fff0b8','#ffd860',emit=.3)
    for a in(60,240): ronde(.74,a,a-112,.07,G,y=.3)
    sort('priere',loc=(0,-.1,0),s=.46)
    for x,z,r in((-.62,.56,-42),(.62,-.56,138)): bloc(lambda:marteau_or(grp(yaw=-10),1.),loc=(x,-.4,z),s=.4,rot=r)
@amel('sanctuaire_errant','#ffc860',cam=1.06)
def _():
    for s in(-1,1): aile(s,(s*.42,-.02),.95)
    sort('sanctuaire',loc=(0,-.1,.1),s=.66)
    for x,w in((-.46,.05),(0,.075),(.46,.05)): bow([(x-.2,0,-.8+.05*abs(x)),(x,0,-.84),(x+.2,0,-.8+.05*abs(x))],[.006,w,.006],zapW())
@amel('dernier_jugement','#ffd060',cam=1.07)
def _():
    G,L_=clay('#ffc62e','#ff9f1a','#fff0a0',emit=.35),clay('#fff6d0','#ffe98a',emit=.6); boom(0,.12,.96,m=(clay('#d06a10','#f09020',emit=.1),G,L_)); S=clay('#8d8798','#a8a2b4','#6e687a')
    for a,h in((160,.5),(125,.42),(55,.42),(20,.5),(-20,.3),(200,.3)): x,z=pol(.76,a,(0,.06)); box((x,-.15,z),(.24,.22,h),S,rot=(0,90-a,0),bevel=.07,wob=.06,taper=.7,sub=1)
    flame(0,-.7,1.66,.36,G,y=-.3); flame(0,-.68,1.2,.22,L_,y=-.62); g=empty('d',None,(0,-.1,-.68),(30,0,0)); par(cyl((0,0,-.14),.7,.66,.18,S,wob=.04),g); par(torus((0,0,.06),.5,.06,G),g)
@amel('bastion','#80b0ff')
def _():
    S=clay('#a39db0','#bdb7c8','#7f788e'); K=clay('#57516a')
    for x,h,w in((-.62,.95,.38),(.62,.95,.38),(0,1.25,.62)):
        y=.0 if x else .2; box((x,y,-.82+h/2),(w,.4,h),S,bevel=.05,wob=.05,sub=1)
        for i in(-1,0,1): box((x+i*w*.42,y,-.82+h+.08),(w*.27,.4,.2),S,bevel=.04,wob=.03,sub=1)
        if x: box((x,-.2,-.08),(.09,.06,.24),K,bevel=.03)
    bow([(0,.2,.5),(0,.2,.98)],[.035,.03],wood()); puff([(0,.97),(.4,.84),(0,.7)],.08,gold(),loc=(0,.2,0),bevel=.03)
    puff([(x*.56,z*.56) for x,z in shield_pts(.84,.98)],.2,gold(),loc=(0,-.35,-.32),bevel=.07); puff([(x*.43,z*.43) for x,z in shield_pts(.84,.98)],.16,clay('#4f82c0','#74a8e0','#3a6298'),loc=(0,-.45,-.32),bevel=.05)
    X=zapW(); bow([(0,-.58,-.55),(0,-.58,-.12)],[.055,.055],X); bow([(-.17,-.58,-.28),(.17,-.58,-.28)],[.055,.055],X); flaque(0,-.88,.84,clay('#ffc62e','#ffe27a',emit=.3),.1)
# ================================================================ ARCHER
@amel('salve_givre','#60d8ff')
def _():
    for i,a in enumerate((-36,36,0)): x,z=pol(.62,90-a,(0,-.62)); bloc(lambda:fl_givre(grp()),loc=(x,-.3*(i==2),z),s=.8,rot=a)
@amel('echo_givre','#60d8ff',cam=1.06)
def _():
    def V():
        for i,a in enumerate((-36,36,0)): x,z=pol(.62,90-a,(0,-.62)); bloc(lambda:fl_givre(grp(),t=.1),loc=(x,-.3*(i==2),z),s=.8,rot=a)
    bloc(V,loc=(-.36,0,-.3),s=.7,rot=12); teint(lambda:bloc(V,loc=(.6,.1,.5),s=.44,rot=12),.55,.6,1.15); torus((.6,.4,.5),.44,.04,iceW(),rot=(90,0,0)); pointilles((-.4,.42),(.14,.74),.08,iceW(),4)
    bloc(lambda:flake(iceW(),.9,.16),loc=(.56,-.1,-.56),s=.24)
@amel('trait_orage','#ffe040')
def _():
    Z,W=zap(),zapW(); g=grp(45); zigp=[(0,-.72),(.13,-.42),(-.1,-.34),(.08,.02),(-.07,.1),(0,.46)]
    par(puff([(x-.085,z) for x,z in zigp]+[(x+.085,z) for x,z in zigp[::-1]],.2,Z,bevel=.05),g); par(puff([(0,.5),(.3,-.14),(.09,-.05),(-.09,-.05),(-.3,-.14)],.2,W,loc=(0,-.02,.54),bevel=.07),g)
    for s in(-1,1): par(puff([(0,0),(s*.24,-.16),(s*.27,.06),(s*.04,.26)],.1,clay('#5b3fb8','#7a5ce0'),loc=(s*.04,0,-.86),bevel=.04),g)
    for p in([(.66,.6),(.86,.34),(.7,.26),(.84,-.02)],[(.6,.66),(.34,.86),(.26,.7),(-.02,.84)]): zig(p,.09,Z,y=.1)
    for x,z in((.84,-.14),(-.14,.84)): star(x,z,.2,W,y=-.1,n=8,k=.5,th=.1)
    etincelles(((-.3,.28,.13),(.3,-.34,.13)),W)
@amel('grappe','#ff7020')
def _():
    r=clay('#b3402c','#d65a3a'); boom(-.22,.22,.6)
    for i in range(5): a=(-140,-95,-45,5,50)[i]; x,z=pol(.72,a,(-.22,.22)); bloc(lambda:arrow(grp(),steel(),[r,fireY()],L=.86,t=.12,hs=1.5),loc=(x,-.25,z),s=.42,rot=90-a)
    bloc(lambda:bombe(grp()),loc=(-.4,-.4,.4),s=.56,rot=135)
@amel('napalm','#ff6020')
def _():
    flaque(0,-.76,.86,clay('#7a1c0a','#b8330c'),.18); flammes(-.78,.78,-.74,.82,7,y=.1); bloc(lambda:bombe(grp()),loc=(-.02,-.3,.12),s=.7,rot=165); flammes(-.55,.6,-.8,.42,5,y=-.65)
@amel('aspirante','#a060ff')
def _():
    N,M,L_=OMBRE(),clay('#8d55f0','#b98aff','#6a34cc',emit=.12),arcW()
    for k in range(3): 
        for m,w,o in((M,.12,0),(L_,.05,24)): bow([(x,.15,z) for x,z in(pol(.96-.08*i,k*120+o+25.5*i) for i in range(10))],[max(.006,w*math.sin(math.pi*min(1,.06+.8*i/9))) for i in range(10)],m)
    sph((0,.1,0),(.36,.2,.36),N,wob=.02); torus((0,0,0),.36,.05,L_,rot=(90,0,0)); bloc(lambda:bombe(grp()),loc=(.24,-.4,.24),s=.6,rot=225)
    for x,z,s in((-.72,.5,.09),(-.5,-.66,.08),(.66,-.56,.1)): box((x,-.2,z),(s*2,s*2,s*1.6),clay('#8a6a4a','#a88660'),rot=(0,30,0),bevel=.04,sub=1)
@amel('trois_nappes','#c08040')
def _():
    O=HUILE(); H=clay('#d9a04a','#f0c478',rough=.2)
    for x,z,s,q,y in((0,-.12,.9,180,.3),(-.54,-.66,.84,164,-.1),(.54,-.66,.84,196,-.1)):
        flaque(x,z,.44*s,O,.19*s,y=y); sph((x-.16*s,y-.34,z+.02),(.12*s,.04,.03*s),H); a=math.radians(q); d=(math.sin(a),math.cos(a))
        bloc(lambda:arrow(grp(),O,[clay('#c98a3a','#e0a850'),cream()],L=.8,t=.1,tip=False),loc=(x-d[0]*.44*s,y-.1,z+.02-d[1]*.44*s),s=s*.86,rot=q); sph((x,y-.2,z+.05),(.13*s,.12,.09*s),O,wob=.03)
@amel('incendiaire','#ff7020')
def _():
    O=HUILE(); flaque(.06,-.76,.8,O,.18); flammes(-.6,.72,-.74,.66,5,y=.15); g=grp(150,(-.05,-.2,.06),s=.9); arrow(g,O,[clay('#c98a3a','#e0a850'),cream()],L=.98,t=.08,tip=False); par(sph((0,-.04,.6),(.26,.25,.34),O,wob=.06),g)
    for a,w,m,y in((.98,.3,fire(),-.2),(.62,.19,clay('#ff8212','#ffab1f',emit=.22),-.4),(.36,.1,fireY(),-.55)): flame(.24,-.52,a,w,m,y=y,lean=.1)
@amel('venin','#90ff40')
def _():
    G,D_=clay('#7ccc1c','#a8e62e','#d6ff6a',rough=.3,emit=.10),clay('#3f7a14','#5fa020','#2c5a10',rough=.3); flaque(0,-.72,.84,D_,.2); flaque(.05,-.7,.6,G,.12,y=-.2)
    g=grp(135,(-.08,-.1,.12),s=.92); arrow(g,G,[clay('#5b3fa0','#7a5cc8'),G],L=.98,t=.08,tip=False); par(sph((0,-.04,.6),(.27,.26,.34),G,wob=.06),g)
    bloc(crane,loc=(.5,-.35,.46),s=.42)
    for x,z,s in((-.5,-.5,.1),(-.3,-.42,.06),(.66,-.46,.09),(.5,-.3,.05)): sph((x,-.3,z),(s,s,s),G)
    drop(-.02,-.44,.08,G,y=-.3)
def crane():
    G=clay('#d9f0a8','#b8dc70','#f2ffd0',emit=.08); sph((0,0,.14),(.74,.55,.66),G,wob=.04); box((0,-.06,-.52),(.78,.6,.44),G,bevel=.12,wob=.04,sub=1)
    for s in(-1,1): sph((s*.3,-.5,.06),(.23,.12,.25),dark(),rot=(0,s*16,0))
    for i in(-1,0,1): box((i*.2,-.38,-.62),(.07,.14,.26),dark(),bevel=.03)
def fl_pluie(x,z,s,y,m=None,rot=200,traits=True):
    r=clay('#b3402c','#d65a3a'); g=grp(rot,(x,y,z),s=s); arrow(g,m or steel(),[r,cream()],L=.86,t=.115,hs=1.5)
    if traits:
        for q in(-.2,.2): par(bow([(q,.0,-.98),(q,0,-1.2),(q,0,-1.42)],[.05,.045,.006],clay('#ffdf9a','#ffbe60',emit=.2)),g)
@amel('averse_errante','#ffd080')
def _():
    A,B=clay('#a89a86','#c8bca6','#8a7c6a'),clay('#d8ccb6','#efe6d4'); cloud(-.3,.52,.72,A,B)
    for x,z,s in((-.72,-.2,.44),(-.32,-.36,.5),(.06,-.16,.44)): fl_pluie(x,z,s,-.1,rot=190,traits=False)
    cloud(.62,.2,.38,A,B)
    for x,z in((.44,-.24),(.68,-.34),(.86,-.18)): fl_pluie(x,z,.27,-.1,rot=190,traits=False)
    pointilles((.2,.82),(.66,.52),.09,zapW(),4); flaque(-.32,-.9,.44,clay('#7a6a58','#94826c'),.07); flaque(.66,-.68,.26,clay('#7a6a58','#94826c'),.05)
@amel('pluie_chasse','#ffb040',cam=1.06)
def _():
    M=clay('#ff4a3a','#ff7a55',emit=.15); torus((0,.3,-.26),.62,.07,M,rot=(90,0,0))
    for a in range(0,360,90): x,z=pol(.8,a,(0,-.26)); x0,z0=pol(.5,a,(0,-.26)); bow([(x,.25,z),(x0,.25,z0)],[.07,.05],M)
    gobelin(0,-.34,.8); 
    for x,z,r,y in((-.58,.4,152,-.3),(0,.5,180,-.45),(.58,.4,208,-.3)): fl_pluie(x,z,.5,y,rot=r,traits=False)
@amel('pluie_feu','#ff6020')
def _():
    for x,z,s,y in((-.5,.24,.54,.3),(.36,.34,.54,.3),(-.1,-.16,.72,-.1),(.6,-.3,.58,-.3)):
        t=math.radians(200); d=(math.sin(t),math.cos(t)); n=(-d[1],d[0]); P=lambda u,k:(x+d[0]*u*s+n[0]*k*s,z+d[1]*u*s+n[1]*k*s)
        for k,l,w,m,q in((0,1.5,.27,fireD(),.16),(.2,1.1,.15,fire(),.1),(-.2,1.1,.15,fire(),.1),(0,1.1,.17,fireY(),.04)):
            L=[P(.86,k*.2),P(.55,k*.7),P(.86-l*.6,k*1.3),P(.86-l,k*1.7)]; bow([(a,y+q,b) for a,b in L],[.05*s,w*s,w*.7*s,.004],m,wob=.03)
        fl_pluie(x,z,s,y-.12,traits=False)
    flammes(-.6,.3,-.92,.3,4,y=.2)
# ================================================================ MUSICIEN
F_=['#e8345a','#ffb02a','#1fb09a','#f4722a','#f06ab8','#7cc23a']
def piment(x,z,s,rot,y=0.):
    g=grp(rot,(x,y,z),s=s); par(bow([(0,0,.42),(.1,0,.1),(.06,0,-.4),(-.22,0,-.86)],[.24,.28,.18,.015],clay('#e0201a','#ff4a2a','#a81018',rough=.35)),g); par(sph((0,0,.5),(.22,.2,.12),clay('#4a8a2a','#6cb03a'),wob=.04),g); par(bow([(0,0,.55),(.06,0,.74),(.16,0,.84)],[.07,.05,.04],clay('#4a8a2a')),g)
def friandise(x,z,s,rot,c,y=0.):
    M=clay(c); g=grp(rot,(x,y,z),s=s); par(sph((0,0,0),(.42,.38,.38),M,wob=.03),g)
    for q in(-1,1): par(puff([(q*.34,0),(q*.8,.3),(q*.72,.02),(q*.8,-.3)][::q],.16,M,bevel=.05,wob=.03),g)
    for k in(-.16,.1): par(bow([(k-.08,-.33,.26),(k,-.4,0),(k+.08,-.33,-.26)],[.03,.055,.03],cream()),g)
@amel('bis','#ff80c0')
def _():
    sort('danse',loc=(0,0,0),s=.72); M=clay('#ffd257','#ffb52e','#fff0b0',emit=.25)
    for a in(20,200): ronde(.9,a,a+125,.1,M,y=.2)
@amel('danse_errante','#ff80c0')
def _():
    sort('danse',loc=(-.42,0,-.34),s=.62,rot=-8); sort('danse',loc=(.56,.1,.48),s=.42,rot=10); pointilles((-.45,.3),(.3,.8),.12,clay('#ffd257','#fff0b0',emit=.3),n=4,s=.065)
@amel('chenille','#a0e040',cam=1.03)
def _():
    P=[(-.86,-.5),(-.62,-.12),(-.3,.12),(.02,-.02),(.24,-.3)]
    for i,(x,z) in enumerate(P): sph((x,.1-.08*i,z),(.24+.02*i,)*3,clay(*(('#5fa82e','#7cc23a') if i%2 else ('#8fd04a','#b0e870'))),wob=.03); sph((x,-.05-.08*i,z-.26),(.08,.08,.09),clay('#f4722a'))
    sph((.58,-.4,-.02),(.42,.38,.4),clay('#a8e03a','#c4f060','#7cb82a'),wob=.03)
    for q in(-1,1): eye(.58+q*.15,.06,.12,-.74,cream(),dark(),.1,0); bow([(.58+q*.14,-.35,.34),(.58+q*.2,-.35,.56),(.58+q*.3,-.35,.7)],[.05,.04,.035],dark()); sph((.58+q*.3,-.35,.74),(.09,.09,.09),fireY())
    bow([(.44,-.76,-.14),(.58,-.8,-.2),(.72,-.76,-.14)],[.02,.04,.02],dark()); I.croche(clay('#ff5f9a','#e8347a'),-.42,.68,.3,-10,y=-.2)
@amel('bonbons','#ff90c0')
def _():
    for x,z,s,r,c,y in((-.42,.38,.5,30,F_[4],.2),(.44,.42,.5,-28,F_[2],.2),(0,.02,.66,-10,F_[0],-.2),(-.46,-.46,.52,-32,F_[1],-.1),(.46,-.46,.52,26,F_[5],-.1)): friandise(x,z,s,r,c,y)
@amel('deux_pinatas','#ffb060')
def _(): sort('pinata',loc=(.4,.4,.26),s=.62,sx=-1); sort('pinata',loc=(-.26,-.3,-.18),s=.74)
@amel('pinata_piment','#ff5020')
def _(): flammes(-.7,.7,-.86,.7,5,y=.5); sort('pinata',loc=(-.2,.1,.16),s=.7); piment(.52,-.28,.72,24,-.6)
@amel('courage','#ffd060')
def _():
    puff(shield_pts(.84,.98),.3,gold(),bevel=.13,wob=.02); puff([(x*.78,z*.78) for x,z in shield_pts(.84,.98)],.2,clay('#c22e24','#e0452b','#97181a'),loc=(0,-.14,0),bevel=.08); sort('grito',loc=(0,-.45,.02),s=.56)
@amel('echo_montagne','#a0c8ff')
def _():
    R_=clay('#6d7684','#8a94a4','#525a68'); N=clay('#f4f8ff','#d0e0f4',emit=.05)
    for x,z,s,y in((-.5,-.62,.86,.3),(.5,-.62,.96,.25),(0,-.72,1.3,-.1)):
        puff([(-.52*s,0),(-.2*s,.62*s),(0,.98*s),(.24*s,.56*s),(.54*s,0)],.3,R_,loc=(x,y,z),bevel=.07,wob=.04); puff([(-.21*s,.6*s),(0,1.*s),(.24*s,.57*s),(.12*s,.5*s),(.03*s,.62*s),(-.08*s,.48*s)],.34,N,loc=(x,y-.05,z),bevel=.06,wob=.03)
    for r,w in((.3,.05),(.48,.065),(.66,.08)): arcband(r,28,152,w,clay('#ffc02a','#ffe98a',emit=.3),y=-.2,c=(0,.24))
@amel('a_tue_tete','#ff5030')
def _():
    sort('grito',loc=(0,-.2,-.04),s=.7)
    for i in range(4): arcband(.94,i*90+12,i*90+78,.1,clay('#ff4a2a','#ff8a2a',emit=.25),y=.3)
@amel('buffet','#80ff90')
def _():
    lathe([(.0005,-.1),(.6,-.06),(.98,.08),(.96,.14),(.0005,.04)],clay('#e6d6b4','#cbb78c'),None,loc=(0,0,-.62),seg=32)
    sph((-.26,.1,-.02),(.32,.3,.46),clay('#e0982a','#f4b83a','#b06a18'),wob=.05)
    for a in(-46,-22,0,22,46): t=math.radians(a); bow([(-.26,.1,.36),(-.26+.3*math.sin(t),.05,.36+.34*math.cos(t)),(-.26+.62*math.sin(t),0,.36+.46*math.cos(t))],[.08,.08,.008],clay('#4a9a3a','#6cc050'))
    sph((.3,-.05,-.2),(.3,.3,.3),clay('#f4722a','#ff9a3a'),wob=.02); sph((.62,-.1,-.36),(.2,.2,.2),red()); bow([(-.66,-.35,-.2),(-.36,-.48,-.46),(.1,-.5,-.46),(.36,-.4,-.3)],[.03,.13,.13,.02],clay('#ffd23a','#ffe470')); heart(clay('#2fbf68','#5fe08a',emit=.12),.27,(.56,-.4,.42),10,.7)
@amel('fanfare','#ff6050')
def _():
    g=grp(-12,(0,0,-.1),tilt=24); M=red()
    par(lathe([(.0005,-.36),(.7,-.36),(.72,0),(.7,.36),(.0005,.36)],M,None,seg=36),g)
    for z in(-.36,.36): par(torus((0,0,z),.7,.09,gold(),wob=.02),g)
    par(lathe([(.0005,.37),(.63,.37),(.6,.42),(.0005,.43)],cream(),None,seg=32),g)
    for i in range(9): a=math.radians(180+22.5*i); b=math.radians(180+22.5*(i+.5)); par(bow([(.72*math.cos(a),.72*math.sin(a),-.3),(.72*math.cos(b),.72*math.sin(b),.3)],[.028,.028],cream()),g)
    for q in(-1,1): bow([(q*.95,-.1,.92),(q*.2,-.35,.42)],[.05,.05],wood()); sph((q*.2,-.35,.42),(.12,.12,.12),cream())
@amel('piste_folle','#c080ff')
def _():
    for i in range(12):
        a=math.radians(30*i); g=grp(0,(.74*math.cos(a),.3*math.sin(a),-.55+.3*math.sin(a))); par(sph((0,0,0),(.19,.12,.1),clay(F_[i%6],emit=.12),wob=.02),g)
    gobelin(0,-.12,.92); I.croche(clay('#ff5f9a','#e8347a',emit=.08),-.72,.6,.34,-12,y=-.3); I.croche(clay('#35d0b8','#1fae9a',emit=.08),.72,.6,.34,12,y=-.3,double=True)
# ================================================================ RELIQUES
@amel('double_glas','#60d8ff',cam=1.05)
def _():
    sort('glas',loc=(-.36,.35,.28),s=.62,rot=-14); teint(lambda:sort('glas',loc=(.3,-.3,-.2),s=.74,rot=12),.57,.75,1.1)
@amel('double_tonnerre','#ffe040')
def _():
    sph((0,0,-.1),(.46,.44,.46),clay('#3a3f86','#5a62b8','#272a5e',rough=.3),wob=.02); cyl((0,0,-.92),.4,.26,.22,gold(),wob=.02)
    for x in(-.42,.42,0): bow([(x*.5,-.1,-.72),(x*1.,-.32 if x==0 else -.2,-.6),(x*1.05,-.5 if x==0 else -.26,-.36)],[.1,.09,.03],gold())
    for q in(-1,1): bolt(zap(),th=.24,loc=(q*.56,-.2,.46),rot=(0,q*-135,0),scale=.56); star(q*.9,.84,.16,zapW(),y=-.5,n=8,k=.5,th=.08)
    bolt(zap(),th=.14,loc=(0,-.48,-.12),scale=.28)
if __name__=='__main__': principal()
