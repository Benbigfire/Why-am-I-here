"""Toutes les icônes. Usage : python icones.py [--brouillon] [id ...]   (sans id : tout)"""
from argile import *
RACINE=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..')
ICO={}
def ico(dossier,nom,tint='#7a5cff',outline=.013,size=512,cam=1.):
    def d(f): ICO[nom]=(dossier,f,tint,outline,size,cam); return f
    return d
def grp(rot=0.,loc=(0,0,0),tilt=0.,s=1.,yaw=0.): return empty('g',None,loc,(tilt,rot,yaw),s)
def par(o,g): o.parent=g; return o
# --- matières
steel=lambda:clay('#aab2c0','#8a93a6','#c9d0da',rough=.42,metal=.25,scale=1.8)
dsteel=lambda:clay('#6d7486','#565d70',rough=.45,metal=.25)
gold=lambda:clay('#e5a52c','#f4c552','#c97f1a',rough=.4,metal=.2)
wood=lambda:clay('#8a5a33','#6b4124','#a8743f',rough=.65,scale=4)
leath=lambda:clay('#6b3f27','#54301f',rough=.65)
cream=lambda:clay('#efe2c4','#dcc99f',rough=.55)
boneM=lambda:clay('#eadcb8','#cfbb8c',rough=.55)
dark=lambda:clay('#1a1420','#2a2032',rough=.6,prints=.4)
red=lambda:clay('#c8281f','#e0452b','#97181a')
fire=lambda:clay('#e0360c','#f7780f','#ffc62e',emit=.10)
fireD=lambda:clay('#9c1c0a','#d23a0c',emit=.05)
fireY=lambda:clay('#ffbe1c','#ff930f','#ffe98a',emit=.38)
zap=lambda:clay('#ffd81f','#ffb80f','#fff3a0',emit=.30)
zapW=lambda:clay('#fff2a8','#ffe04a',emit=.5)
water=lambda:clay('#1f78e0','#3fa3f5','#8fd6ff',rough=.35,emit=.04)
waterD=lambda:clay('#1450b0','#1f78e0',rough=.35)
foam=lambda:clay('#e9f7ff','#b9e2fa',rough=.5)
ice=lambda:clay('#7fdcf7','#b6f0ff','#3fb2e6',rough=.28,emit=.07)
iceW=lambda:clay('#dff8ff','#a9e6fa',rough=.35,emit=.08)
arc_=lambda:clay('#8d55f0','#b98aff','#6a34cc',emit=.10)
arcW=lambda:clay('#d9bdff','#b98aff','#ffffff',emit=.35)
oil=lambda:clay('#4a2d14','#7a4d1c','#2a180c',rough=.22,bump=.6)
# --- formes
def arrow(g,head,fea,shaft=None,L=.92,t=.062,hs=1.,y=0.,tip=True):
    par(bow([(0,y,-L*.92),(.012,y,-.2),(-.01,y,.3),(0,y,L*.62)],[t,t*1.08,t,t],shaft or wood()),g)
    if tip: par(puff([(0,.42),(.25,-.1),(.08,-.03),(0,-.06),(-.08,-.03),(-.25,-.1)],.17,head,loc=(0,y,L-.42*hs),scale=hs,bevel=.07),g)
    for s in(-1,1):
        for i in range(2):
            z=-L+.02+i*.17; par(puff([(0,0),(s*.21,-.13),(s*.23,.04),(s*.03,.22)],.09,fea[i%len(fea)],loc=(s*.035,y,z),bevel=.04),g)
    return g
def trail(pts,w,m,y=.35): return bow([(x,y,z) for x,z in pts],[.006]+[w*(i+1)/(len(pts)-1) for i in range(len(pts)-1)],m,wob=.03)
def arcband(r,a0,a1,w,m,y=0,c=(0,0),n=9,flat=.6,rz=None):
    """croissant : traînée effilée aux deux bouts"""
    pts=[];rad=[]
    for i in range(n):
        u=i/(n-1); a=math.radians(a0+(a1-a0)*u); pts.append((c[0]+r*math.cos(a),y,c[1]+(rz or r)*math.sin(a))); rad.append(max(.005,w*math.sin(math.pi*min(1,u*.97+.02))**.7))
    return bow(pts,rad,m,wob=.02)
def spark(x,z,r,m,y=-.4): return star(x,z,r,m,y=y,n=4,k=.34,th=r*.5,bevel=r*.16)
def heart(m,s=1.,loc=(0,0,0),rot=0,th=.42):
    pts=[]
    for i in range(48):
        t=2*math.pi*i/48; pts.append((16*math.sin(t)**3/17,(13*math.cos(t)-5*math.cos(2*t)-2*math.cos(3*t)-math.cos(4*t)+2)/17))
    return puff(pts,th,m,loc=loc,rot=(0,rot,0),scale=s,bevel=.2,wob=.03)
def shield_pts(w=.74,h=.9): return [(-w,h*.72),(-w*.5,h*.8),(0,h),(w*.5,h*.8),(w,h*.72),(w*.95,0),(w*.62,-h*.55),(0,-h),(-w*.62,-h*.55),(-w*.95,0)]
def cloud(x,z,s,m,m2,y=0):
    for dx,dz,r,k in((-.5,-.05,.34,0),(-.18,.2,.42,1),(.25,.14,.38,0),(.56,-.06,.29,1),(.05,-.12,.4,0),(-.3,-.15,.3,1),(.35,-.17,.28,0)): sph((x+dx*s,y-.1*(k),z+dz*s),(r*s,r*s*.8,r*s),[m,m2][k],wob=.06)
def crystal(x,z,h,w,m,rot=0,y=0,seg=6):
    o=lathe([(.0005,0),(.75,.04),(1.,.55),(.72,.74),(.0005,1.)],m,None,seg=seg,loc=(x,y,z),rot=(0,rot,0),scale=(w,w,h),smooth=False,bevel=.02); o.data.polygons.foreach_set('use_smooth',[False]*len(o.data.polygons)); return o
def flake(m,r=.9,w=.1,y=0):
    for i in range(6):
        g=grp(i*60); par(bow([(0,y,0),(0,y,r)],[w,w*.8],m),g)
        for s in(-1,1): par(bow([(0,y,r*.52),(s*r*.27,y,r*.8)],[w*.75,w*.6],m),g)
def hammer(g,hm,band,handle,hs=1.):
    par(bow([(0,0,-.92),(.01,0,-.3),(0,0,.4)],[.085,.075,.085],handle),g)
    par(sph((0,0,-.93),(.12,.12,.09),band),g)
    for z in(-.7,-.55,-.4): par(torus((0,0,z),.082,.028,leath()),g)
    par(box((0,0,.5),(1.12*hs,.52*hs,.56*hs),hm,bevel=.09,wob=.05,sub=1),g)
    for s in(-1,1): par(box((s*.5*hs,0,.5),(.15,.62*hs,.66*hs),band,bevel=.05,wob=.03),g)
    par(box((0,0,.5),(.2,.6*hs,.62*hs),band,bevel=.04,wob=.03),g)
def eye(x,z,r,y,m,pup=None,px=0,pz=0):
    sph((x,y,z),(r,r*.6,r),m,wob=.01)
    if pup: sph((x+px*r,y-r*.55,z+pz*r),(r*.42,r*.2,r*.46),pup)
# ================================================================ ATTAQUES DE BASE
@ico('sorts','T_Sort_taille','#ff8a50')
def _():
    arcband(.86,-75,118,.17,clay('#ffcf8a','#ff9a4a','#fff0cc',emit=.28),y=.3,n=13); arcband(.66,-62,92,.075,clay('#e8582a','#ff8a3a',emit=.12),y=.2,n=13)
    g=grp(38,(.0,0,-.03)); par(puff([(-.2,-.38),(-.22,.2),(-.13,.27),(-.22,.35),(-.21,.66),(0,1.06),(.21,.66),(.21,.05),(.13,-.02),(.21,-.1),(.2,-.38)],.15,steel(),bevel=.06,wob=.015),g)
    par(bow([(0,-.09,-.34),(0,-.1,.1),(0,-.09,.66)],[.04,.04,.008],dsteel()),g)
    par(bow([(-.38,0,-.36),(0,0,-.43),(.38,0,-.36)],[.11,.1,.11],gold()),g); par(bow([(0,0,-.46),(0,0,-.82)],[.095,.085],leath()),g); par(sph((0,0,-.92),(.14,.13,.14),gold(),wob=.02),g)
@ico('sorts','T_Sort_trait','#b070ff')
def _():
    A,W=arc_(),arcW(); D_=clay('#4a22a0','#7a3fe0',emit=.05)
    for q,l,w,m in((0,1.35,.24,A),(.27,1.05,.13,D_),(-.27,1.05,.13,D_),(.12,.95,.09,W),(-.14,.8,.08,W)):
        n=(-.707,.707); b=(.3+n[0]*q,.3+n[1]*q); P=lambda u,k:(b[0]-.707*u*l+n[0]*k,-.12 if m is W else .1,b[1]-.707*u*l+n[1]*k); bow([P(0,0),P(.35,.05),P(.7,-.06),P(1,.03)],[w,w,w*.55,.005],m,wob=.03)
    g=grp(45,(.3,-.3,.3)); o=lathe([(.0005,-1),(.62,-.35),(.7,.1),(.0005,1.1)],W,None,seg=6,scale=(.42,.42,.52),smooth=False); par(o,g)
    a=torus((.24,-.3,.24),.44,.045,D_,rot=(62,0,0)); a.rotation_euler=(math.radians(35),math.radians(45),0)
    for x,z,r in((.72,-.3,.14),(-.32,.62,.17),(-.62,.12,.1)): spark(x,z,r,W)
@ico('sorts','T_Sort_masse','#ffc040')
def _():
    arcband(.84,20,150,.13,clay('#ffe08a','#ffc23a','#fff6d0',emit=.3),y=.35)
    g=grp(35,(-.05,0,-.05)); par(bow([(0,0,-.95),(.012,0,-.4),(0,0,.3)],[.085,.075,.085],wood()),g); par(torus((0,0,.08),.12,.05,gold()),g); par(sph((0,0,-.95),(.12,.11,.1),gold()),g)
    par(sph((0,0,.45),(.4,.4,.4),steel(),wob=.06),g)
    for a in range(0,360,45):
        t=math.radians(a); par(lathe([(1,0),(.62,.5),(.0005,1)],gold(),None,seg=16,loc=(.34*math.cos(t),0,.45+.34*math.sin(t)),rot=(0,90-a,0),scale=(.12,.12,.27)),g)
    for x,z in((-.17,.55),(.16,.33),(0,.47)): par(lathe([(1,0),(.6,.5),(.0005,1)],gold(),None,seg=16,loc=(x,-.34,z),rot=(90,0,0),scale=(.11,.11,.2)),g)
    heart(clay('#ff8aa0','#ff5f7f',emit=.12),.2,(-.62,-.3,.42),-12,.7); spark(.68,-.3,.17,zapW()); spark(-.3,.84,.12,zapW())
@ico('sorts','T_Sort_tir','#80ff90')
def _():
    f=clay('#e8dcc0','#cdb98c'); r=clay('#b3402c','#d65a3a'); arrow(grp(45,(.03,0,.03)),steel(),[r,f],L=1.08,t=.085,hs=1.4)
    M=clay('#a9d86a','#d2f59a',emit=.15)
    for q,a,b in((.3,-.55,.35),(-.3,-.55,.35),(.52,-.2,.2),(-.52,-.2,.2)):
        P=lambda u:(.707*u-.707*q,.707*u+.707*q); bow([(P(a)[0],.3,P(a)[1]),(P((a+b)/2)[0],.3,P((a+b)/2)[1]),(P(b)[0],.3,P(b)[1])],[.006,.06,.006],M)
# ================================================================ GUERRIER
@ico('sorts','T_Sort_charge','#ff7040')
def _():
    F_=clay('#ff9a4a','#e2521f','#ffd08a',emit=.12)
    for q,l,w in((.55,1.,.13),(.2,1.25,.17),(-.18,1.25,.17),(-.55,1.,.13)): trail([(.25-l,q-.35),(-.4,q*1.02-.2),(.2,q*.9)],w,[F_,red()][int(abs(q)<.3)],y=.35)
    g=grp(8,(.22,0,.06),yaw=-26)
    for i in range(5):
        x=(i-2)*.225; h=1.3*math.sqrt(max(.2,1-(x/.68)**2)); par(box((x,0,0),(.215,.15,h),[red(),wood()][i%2],bevel=.04,wob=.03,sub=1),g)
    o=torus((0,0,0),.65,.085,steel(),rot=(90,0,0),wob=.02); par(o,g)
    for a in range(0,360,60): par(sph((.65*math.cos(math.radians(a)),-.09,.65*math.sin(math.radians(a))),(.06,.05,.06),gold()),g)
    par(sph((0,-.12,0),(.27,.22,.27),steel(),wob=.02),g)
    for s in(-1,1): par(bow([(s*.2,-.2,.06),(s*.42,-.34,.1),(s*.46,-.5,.36)],[.1,.08,.008],boneM()),g)
    star(.72,-.62,.24,fireY(),y=-.6,n=7,k=.5,th=.1)
@ico('sorts','T_Sort_tourbillon','#ff4040')
def _():
    S=clay('#e2362a','#ff7a55','#ffb08a',emit=.12)
    for i in range(3):
        arcband(.86,i*120-20,i*120+88,.13,S,y=.15); arcband(.56,i*120+5,i*120+92,.07,clay('#8f1420','#c8281f'),y=.2)
        g=grp(-i*120+18); par(puff([(-.13,.12),(-.16,.55),(-.1,.62),(-.15,.7),(0,.99),(.15,.68),(.14,.12)],.13,steel(),bevel=.055,wob=.015),g); par(bow([(0,-.08,.2),(0,-.08,.72)],[.03,.008],dsteel()),g); par(bow([(-.22,-.04,.13),(.22,-.04,.13)],[.07,.07],gold()),g)
    sph((0,-.15,0),(.2,.18,.2),leath(),wob=.03); sph((0,-.32,0),(.09,.06,.09),gold())
@ico('sorts','T_Sort_marteau','#8fa8ff')
def _():
    for q,w in((.4,.09),(.02,.13),(-.36,.09)): trail([(-.95+abs(q)*.4,-.25+q*.7),(-.45,.0+q*.8),(.05,.3+q)],w,clay('#7f8fc0','#a9b8e0',emit=.05),y=.5)
    hammer(grp(32,(.08,0,-.02),yaw=-16),steel(),dsteel(),wood(),.92); 
    for x,z,r in((-.55,.62,.2),(.82,-.25,.16),(-.2,.88,.1)): star(x,z,r,zap(),y=-.55,rot=12,th=.1)
@ico('sorts','T_Sort_cri','#ff5030')
def _():
    W_=clay('#ff8a2a','#ffbf4a',emit=.2)
    for s in(-1,1):
        for r,w in((.76,.065),(.94,.075)): arcband(r,(-34 if s>0 else 146),(34 if s>0 else 214),w,[red(),W_][r>.8],y=.2)
    S=clay('#d23a26','#ee6240','#a81f1a'); sph((0,0,.02),(.6,.5,.7),S,wob=.05)
    M=clay('#3a0a12','#22060c',prints=0); sph((0,-.4,-.26),(.36,.18,.32),M); sph((0,-.5,-.42),(.22,.12,.13),clay('#ff8a90','#e2606c'))
    for i in range(4): par(box(((i-1.5)*.15,-.55,-.02-.035*abs(i-1.5)),(.13,.08,.15),cream(),bevel=.03,sub=1),grp())
    for i in(-1,1): box((i*.13,-.55,-.52),(.12,.08,.12),cream(),bevel=.03,sub=1)
    for s in(-1,1):
        eye(s*.24,.27,.14,-.42,zapW(),dark(),-s*.15,-.1); bow([(s*.05,-.56,.31),(s*.26,-.56,.44),(s*.47,-.42,.56)],[.06,.085,.045],dark())
    tube([(0,0,.62),(-.05,.05,.82),(.12,.05,.98)],[.16,.13,.005],clay('#ffb02a','#ff7a1a',emit=.15),wob=.04)
# ================================================================ MAGE
@ico('sorts','T_Sort_chaine','#ffe040')
def _():
    P=[(-.66,.6),(.62,.3),(-.36,-.62)]; Z,W=zap(),zapW()
    def link_(a,b,s,w,m,y):
        n=5; dx,dz=b[0]-a[0],b[1]-a[1]; pts=[]
        for i in range(n+1):
            u=i/n; k=0 if i in(0,n) else s*(.17 if i%2 else -.17); pts.append((a[0]+dx*u-dz*k,a[1]+dz*u+dx*k))
        up=[];dn=[];L=math.hypot(dx,dz); nx,nz=-dz/L,dx/L
        for i,(x,z) in enumerate(pts): up.append((x+nx*w,z+nz*w)); dn.append((x-nx*w,z-nz*w))
        puff(up+dn[::-1],w*1.6,m,loc=(0,y,0),bevel=w*.6)
    for i in range(2): link_(P[i],P[i+1],1 if i else -1,.12,Z,0); link_(P[i],P[i+1],1 if i else -1,.045,W,-.12)
    B=clay('#4b4470','#6a5fa0','#373058')
    for i,(x,z) in enumerate(P):
        r=[.3,.33,.3][i]; sph((x,-.1,z),(r,r,r),B,wob=.05)
        for s in(-1,1): eye(x+s*r*.38,z+.03,r*.3,-.1-r*.85,cream(),dark(),0,0)
        for a in(20,140,250): t=math.radians(a+i*30); bow([(x+r*math.cos(t),-.2,z+r*math.sin(t)),(x+r*1.25*math.cos(t+.2),-.2,z+r*1.25*math.sin(t+.2)),(x+r*1.45*math.cos(t),-.2,z+r*1.45*math.sin(t))],[.045,.035,.005],Z)
@ico('sorts','T_Sort_orage','#6080ff')
def _():
    cloud(0,.34,1.02,clay('#4d5688','#6c78b0','#39406a'),clay('#6f7cb8','#8f9cd4','#4d5688'))
    bolt(zap(),th=.2,loc=(.05,-.32,-.42),scale=.56)
    for x,z,s in((-.52,-.42,.12),(-.34,-.8,.1),(.55,-.36,.12),(.46,-.76,.1)): drop(x,z,s,water(),rot=10,y=-.1)
@ico('sorts','T_Sort_boule_feu','#ff5a20')
def _():
    A,B,Y,O=fire(),fireD(),fireY(),clay('#ff8212','#ffab1f','#e8480c',emit=.22); c=(-.3,-.3)
    for a,l,w,m,y in((45,1.62,.3,B,.2),(62,1.38,.24,B,.15),(28,1.38,.24,B,.15),(80,1.02,.2,A,.1),(10,1.02,.2,A,.1),(50,1.4,.2,A,-.02),(38,1.12,.18,O,-.14),(62,1.0,.16,O,-.14),(26,.98,.14,O,-.14),(47,1.08,.13,Y,-.3),(100,.78,.14,B,.1),(-10,.78,.14,B,.1)):
        t=math.radians(a); d=(math.cos(t),math.sin(t)); n=(-d[1],d[0]); q=1 if a>45 else -1; P=lambda u,k:(c[0]+d[0]*(.15+u*(l-.15))+n[0]*k*l,y,c[1]+d[1]*(.15+u*(l-.15))+n[1]*k*l)
        bow([P(0,0),P(.3,.05*q),P(.6,-.03*q),P(.86,.03*q),P(1,.1*q)],[w,w*1.08,w*.72,w*.3,.004],m,wob=.05)
    sph((c[0],0,c[1]),(.52,.5,.52),A,wob=.1)
    for i in range(12):
        a=math.radians(75+i*30); r=.43; s=.12+.035*((i*7)%3); sph((c[0]+r*math.cos(a),-.3-.06*(i%2),c[1]+r*math.sin(a)),(s*1.2,s*.7,s),[B,A,O,B,A][i%5],rot=(0,-math.degrees(a),0),wob=.05)
    sph((c[0]-.02,-.40,c[1]),(.36,.2,.35),O,wob=.06); sph((c[0]-.05,-.55,c[1]-.02),(.24,.14,.23),Y,wob=.05); sph((c[0]-.08,-.67,c[1]),(.12,.06,.115),clay('#fff6c8','#ffe98a',emit=.7),wob=.02)
    for x,z,s in((.78,-.02,.06),(-.02,.8,.055),(.9,.4,.04)): sph((x,-.2,z),(s,s,s),Y,wob=.02)
@ico('sorts','T_Sort_pas_foudre','#ffe040')
def _():
    bolt(zap(),th=.18,loc=(-.42,.3,.12),rot=(0,14,0),scale=.82); bolt(clay('#a37bff','#c9a8ff',emit=.2),th=.16,loc=(.58,.35,.3),rot=(0,24,0),scale=.56)
    V=clay('#5b3fb8','#7a5ce0','#452c94'); g=grp(-16,(.04,0,.02))
    par(bow([(-.12,0,.62),(-.12,0,.1),(-.08,0,-.32)],[.3,.25,.27],V,wob=.04),g); par(sph((.06,0,-.42),(.42,.3,.24),V,wob=.04),g); par(sph((.38,0,-.42),(.27,.27,.21),V,wob=.04),g); par(bow([(.55,0,-.36),(.72,0,-.24),(.7,0,-.06)],[.16,.09,.01],V),g)
    par(torus((-.12,0,.64),.27,.1,clay('#e8a52c','#ffc95a'),wob=.03),g); par(torus((-.09,0,-.1),.255,.055,gold(),rot=(0,6,0)),g)
    par(box((.13,0,-.67),(.98,.5,.12),leath(),bevel=.05,wob=.03,sub=1),g)
    par(bolt(zapW(),th=.12,loc=(-.1,-.32,.26),scale=.24),g)
    for x,z,r in((-.72,-.55,.13),(.78,-.1,.13)): spark(x,z,r,zapW())
# ================================================================ CLERC
@ico('sorts','T_Sort_vague','#40a0ff')
def _():
    W1,W2,F_=water(),waterD(),foam()
    body=[(-.92,-.6),(-.78,-.05),(-.45,.48),(0,.78),(.42,.72),(.68,.42),(.66,.12),(.48,-.02),(.42,.16),(.28,.3),(.08,.26),(-.06,.02),(.02,-.3),(.3,-.52),(.92,-.6),(.8,-.82),(-.75,-.82)]
    def sm(p,k=5):
        n=len(p); o=[]
        for i in range(n):
            a,b,c,d=[p[(i+j-1)%n] for j in range(4)]
            for t in range(k): u=t/k; o.append(tuple(.5*(2*b[q]+(c[q]-a[q])*u+(2*a[q]-5*b[q]+4*c[q]-d[q])*u*u+(3*b[q]-a[q]-3*c[q]+d[q])*u**3) for q in(0,1)))
        return o
    puff(sm(body),.5,W1,bevel=.18,wob=.05)
    for k,(o,m) in enumerate((((-.0),W2),((.15),clay('#6fc4ff','#a9e2ff',rough=.35,emit=.06)))): bow([(-.72+o*.8,-.3,-.62),(-.56+o*.8,-.33,-.05),(-.24+o*.7,-.33,.36-o*.3),(.12+o*.3,-.3,.54-o*.5)],[.05,.06,.055,.01],m)
    for x,z,s in((-.38,.6,.13),(-.12,.79,.16),(.16,.85,.17),(.44,.76,.17),(.66,.56,.15),(.74,.32,.13),(.66,.12,.11),(.5,.0,.09)): sph((x,-.1,z),(s,s*1.3,s),F_,wob=.05)
    for x,z,s in((-.8,-.72,.15),(-.5,-.8,.17),(-.15,-.76,.16),(.2,-.8,.17),(.55,-.74,.16),(.84,-.72,.12)): sph((x,-.28,z),(s*1.2,s,s*.8),F_,wob=.05)
    drop(.9,.02,.07,W1,rot=30); drop(-.66,.62,.08,W1,rot=-30)
@ico('sorts','T_Sort_priere','#ffd060')
def _():
    G=clay('#ffd257','#ffb52e','#fff0b0',emit=.25)
    for a in range(0,360,30): t=math.radians(a+15); l=.95 if a%60 else .82; bow([(.5*math.cos(t),.35,-.08+.5*math.sin(t)),(l*math.cos(t),.35,-.08*0+l*math.sin(t)*.96)],[.085,.012],G)
    heart(clay('#ff6f86','#ff9aa8','#e84a68',emit=.08),.66,(0,0,-.12),0,.6)
    X=cream(); bow([(0,-.42,-.36),(0,-.44,.16)],[.1,.1],X,wob=.02); bow([(-.25,-.43,-.1),(.25,-.43,-.1)],[.1,.1],X,wob=.02)
    torus((0,-.1,.68),.32,.07,clay('#ffe27a','#ffc23a',emit=.4),rot=(20,-8,0),wob=.02)
@ico('sorts','T_Sort_marteau_sacre','#ffc040')
def _():
    G=clay('#fff0b8','#ffd860',emit=.35); c=(.3,.3)
    for i,a in enumerate(range(0,360,30)): t=math.radians(a); l=.66 if i%2 else .82; bow([(c[0]+.2*math.cos(t),.6,c[1]+.2*math.sin(t)),(c[0]+l*math.cos(t),.6,c[1]+l*math.sin(t))],[.13,.01],G)
    torus((c[0],.55,c[1]),.56,.05,clay('#ffc23a','#ffe27a',emit=.3),rot=(90,0,0))
    g=grp(32,(.02,0,-.08),yaw=-16); hammer(g,clay('#f0b23a','#ffd266','#d08c1c',rough=.38,metal=.15),cream(),clay('#3f5f8a','#2f4a70'),.88)
    par(bow([(0,-.32,.36),(0,-.32,.66)],[.05,.05],clay('#3f5f8a','#2f4a70')),g); par(bow([(-.09,-.33,.56),(.09,-.33,.56)],[.05,.05],clay('#3f5f8a','#2f4a70')),g)
@ico('sorts','T_Sort_sanctuaire','#ffc860')
def _():
    g=empty('d',None,(0,0,-.5),(30,0,0)); st=clay('#8d8798','#a8a2b4','#6e687a'); S=clay('#ffc62e','#ff9f1a','#fff0a0',emit=.35); L_=clay('#fff0b0','#ffdc70','#ffffff',emit=.5)
    par(cyl((0,0,-.14),.94,.9,.18,st,wob=.04),g); par(torus((0,0,.06),.7,.06,S,wob=.02),g)
    for a in range(0,360,45): t=math.radians(a+22); par(bow([(.3*math.cos(t),.3*math.sin(t),.06),(.6*math.cos(t),.6*math.sin(t),.05)],[.07,.012],S),g)
    # pierres levées
    for x,h,w,y,r in((-.74,.72,.17,.2,-5),(.74,.72,.17,.2,6),(-.42,1.06,.17,.5,-2),(.42,1.0,.17,.5,3)):
        box((x,y,-.42+h/2),(w*1.7,.24,h),st,rot=(0,r,0),bevel=.08,wob=.07,taper=.72,sub=1); bow([(x-.05,y-.17,-.42+h*.42),(x+.03,y-.17,-.42+h*.55),(x-.03,y-.17,-.42+h*.68)],[.028,.03,.028],S)
    # flamme sacrée et auréole
    flame(0,-.5,1.02,.25,S,lean=.02,y=-.1); flame(.01,-.47,.66,.15,L_,lean=-.03,y=-.3,curl=-.25); sph((0,-.1,-.42),(.3,.24,.16),S,wob=.03)
    torus((0,0,.74),.3,.055,L_,rot=(22,-6,0)); 
    for x,z,r in((-.36,.02,.1),(.34,-.12,.12),(-.2,-.62,.08)): spark(x,z,r,L_,y=-.6)
# ================================================================ ARCHER
@ico('sorts','T_Sort_givre','#60d8ff')
def _():
    g=grp(45,(0,0,0)); arrow(g,ice(),[ice(),iceW()],L=1.06,t=.075,tip=False)
    for x,h,w,r in((0,.66,.2,0),(-.13,.42,.13,-30),(.13,.42,.13,30)): par(crystal(x,.36,h,w,iceW() if r==0 else ice(),rot=r,y=-.05),g)
    f=grp(0,(-.44,-.05,.46),s=.44); before=set(D.objects); flake(iceW(),.9,.13)
    for o in set(D.objects)-before:
        if o.type=='EMPTY': o.parent=f
    for x,z,s in((.62,-.12,.1),(.3,-.46,.08),(.72,-.45,.06)): crystal(x,z-s,s*2.6,s,ice(),rot=20)
    for z in(-.3,-.12,.08): par(torus((0,0,z),.085,.04,iceW()),g)
@ico('sorts','T_Sort_explosive','#ff7020')
def _():
    c=(.2,.2); star(*c,.8,fireD(),y=.42,n=9,k=.62,th=.14,rot=5); star(*c,.64,fire(),y=.28,n=9,k=.62,th=.16,rot=22); star(*c,.5,fireY(),y=.14,n=9,k=.62,th=.16)
    g=grp(45,(0,0,0)); arrow(g,steel(),[red(),fireY()],L=1.06,t=.085,tip=False)
    K=clay('#2c2838','#45405a','#1c1826',rough=.35); par(sph((0,-.12,.3),(.33,.31,.33),K,wob=.03),g); par(torus((0,-.12,.02),.13,.05,gold()),g)
    par(puff([(0,.3),(.2,-.06),(-.2,-.06)],.18,steel(),loc=(0,-.12,.68),bevel=.06),g)
    sph((.08,-.42,.33),(.07,.03,.045),foam(),rot=(0,-40,0))
    bow([(-.02,-.3,.4),(-.14,-.36,.56),(-.3,-.36,.54),(-.36,-.36,.66)],[.04,.04,.035,.035],cream()); star(-.38,.74,.2,zapW(),y=-.5,n=7,k=.45,th=.1)
@ico('sorts','T_Sort_huile','#c08040')
def _():
    O=clay('#6b4119','#94602a','#4a2a10',rough=.2,bump=.6); O2=clay('#d9a04a','#f0c478',rough=.2,bump=.5)
    for x,z,sx,sz in((0,-.68,.62,.2),(-.42,-.7,.3,.14),(.44,-.72,.34,.13),(.1,-.76,.7,.13)): sph((x,-.05,z),(sx,.34,sz),O,wob=.05)
    for x,z,s in((-.3,-.62,.09),(.16,-.6,.12),(.48,-.68,.06)): sph((x,-.36,z),(s*1.6,.05,s*.55),O2)
    g=grp(135,(-.04,0,.16)); arrow(g,O,[clay('#c98a3a','#e0a850'),cream()],L=.98,t=.075,tip=False)
    par(sph((0,-.04,.62),(.27,.26,.36),O,wob=.06),g); par(sph((-.05,-.24,.62),(.07,.05,.16),O2),g)
    for x,z,l,w in((.12,-.1,.44,.07),(.34,-.28,.3,.09),(.5,-.36,.26,.07),(-.08,.12,.26,.05)): bow([(x,-.12,z),(x+.01,-.14,z-l*.6),(x,-.14,z-l)],[w*.7,w*.55,w],O)
    drop(-.42,-.3,.09,O); drop(.76,-.3,.07,O)
@ico('sorts','T_Sort_pluie','#ffd080')
def _():
    r=clay('#b3402c','#d65a3a'); f=cream(); gn=clay('#5f9a4a','#7fbf5f'); T_=clay('#ffdf9a','#ffbe60',emit=.2)
    for i,(x,z,s,y) in enumerate(((-.5,.3,.52,.3),(.38,.42,.52,.3),(-.12,-.02,.72,-.1),(.6,-.18,.6,-.3),(-.62,-.38,.46,-.2))):
        g=grp(200,(x,y,z),s=s); arrow(g,steel(),[[r,f],[gn,f]][i%2],L=.86,t=.105,hs=1.5)
        for q in(-.2,.2): par(bow([(q,.0,-.98),(q,0,-1.2),(q,0,-1.45)],[.05,.045,.006],T_),g)
    for a in(200,250,290,340): t=math.radians(a); sph((-.02+.62*math.cos(t),.3,-.62+.28*math.sin(t)),(.1,.1,.07),clay('#7a6a58','#94826c'),wob=.05)
# ================================================================ RELIQUES
@ico('sorts','T_Sort_tentacules','#40e0d0')
def _():
    V=clay('#8a3f86','#a85aa0','#642c66',rough=.4); Pk=clay('#f0a8bc','#e08aa4',rough=.45)
    T=[((0,-.72),(.1,-.2),(-.12,.3),(.12,.72),(.42,.7),(.4,.44)),((-.46,-.7),(-.62,-.25),(-.52,.2),(-.72,.5),(-.9,.36)),((.48,-.7),(.6,-.35),(.5,0),(.68,.3),(.86,.14))]
    for k,p in enumerate(T):
        W=[.27,.24,.2,.15,.1,.03] if k==0 else [.2,.17,.14,.09,.02]; y=-.1 if k==0 else .1; bow([(x,y,z) for x,z in p],W,V,wob=.03)
        for i in range(len(p)-2):
            for u in(.15,.6):
                x=p[i][0]*(1-u)+p[i+1][0]*u; z=p[i][1]*(1-u)+p[i+1][1]*u; w=W[i]*(1-u)+W[i+1]*u; s=[1,-1,1][k]; torus((x+s*w*.35,y-w*.86,z),w*.3,w*.15,Pk,rot=(90,0,s*18))
    w1=clay('#1fa8a8','#48d8cc','#0f7a88',rough=.3,emit=.05)
    for x,z,s in((-.62,-.76,.24),(-.25,-.82,.28),(.18,-.82,.28),(.6,-.76,.24)): sph((x,-.3,z),(s*1.15,.22,s*.62),w1,wob=.06)
    for x,z,s in((-.4,-.58,.09),(.3,-.56,.1),(.78,-.56,.06),(-.8,-.54,.07)): sph((x,-.42,z),(s,s,s),foam(),wob=.02)
@ico('sorts','T_Sort_souffle','#ff5a20')
def _():
    S=clay('#a8261e','#c8402a','#7a1418'); B=clay('#f0a050','#d98038'); Hn=boneM()
    A,Y,K=fire(),fireY(),fireD()
    for dz,l,w,m,y in((.0,1.,.2,A,.0),(-.2,.92,.15,K,.1),(.16,.92,.14,K,.1),(-.06,.8,.12,Y,-.2),(-.32,.66,.1,A,-.05),(.28,.66,.1,A,0)):
        bow([(-.02,y,-.26+dz*.25),(.3*l,y,-.3+dz*.8),(.62*l,y,-.26+dz*1.3),(.95*l,y,-.3+dz*2.0)],[w*.6,w,w*.9,.005],m,wob=.05)
    sph((-.46,0,.16),(.42,.36,.38),S,wob=.04)                                   # crâne
    bow([(-.3,-.02,.1),(0,-.02,.06),(.24,-.02,.02)],[.3,.24,.17],S,wob=.03)       # museau
    bow([(-.42,.0,-.24),(-.16,0,-.42),(.06,0,-.44)],[.2,.15,.1],S,wob=.03)        # mâchoire
    bow([(-.62,.05,-.1),(-.72,.08,-.5),(-.62,.1,-.85)],[.32,.3,.24],S,wob=.04)     # cou
    for i in range(4): sph((-.5+.02*i,-.2,-.36-.15*i),(.17,.12,.07),B)
    sph((.27,-.17,.1),(.06,.04,.045),dark()); eye(-.24,.27,.15,-.3,zapW(),dark(),.25,-.1); bow([(-.44,-.42,.42),(-.24,-.46,.42),(-.04,-.4,.28)],[.06,.075,.04],K)
    for x,z,h in((.24,-.1,.15),(.08,-.12,.18),(-.08,-.14,.13)): lathe([(1,0),(.6,.5),(.0005,1)],cream(),None,seg=14,loc=(x,-.17,z),rot=(180,0,0),scale=(.055,.055,h))
    bow([(-.5,-.15,.46),(-.68,-.15,.74),(-.52,-.15,.95)],[.12,.09,.01],Hn); bow([(-.74,.05,.36),(-.96,.05,.52),(-.93,.05,.72)],[.1,.07,.01],Hn)
@ico('sorts','T_Sort_glas','#60d8ff',cam=1.1)
def _():
    I,W=ice(),iceW()
    for s in(-1,1):
        for r,w in((.78,.05),(.94,.06)): arcband(r,(-30 if s>0 else 150),(30 if s>0 else 210),w,W,y=.2)
    lathe([(.0005,.92),(.2,.9),(.38,.72),(.44,.3),(.54,-.12),(.72,-.36),(.74,-.46),(.6,-.48),(.0005,-.44)],I,None,seg=36,scale=(.9,.8,.9),loc=(0,0,.02),wob=.04)
    torus((0,0,-.36),.63,.07,W,wob=.02); torus((0,0,.28),.4,.05,clay('#2f7fc0','#4fa8e0'),wob=.01); torus((0,0,.9),.15,.06,dsteel(),rot=(90,0,0)); sph((0,-.05,-.55),(.17,.17,.17),dsteel(),wob=.02)
    for i,x in enumerate((-.55,-.36,-.18,.2,.38,.56)): lathe([(1,0),(.6,.5),(.0005,1)],W,None,seg=10,loc=(x,-.42+.35*abs(x),-.38),rot=(180,0,0),scale=(.075,.075,[.3,.42,.26,.3,.44,.28][i]))
    g=grp(0,(0,-.5,-.02),s=.24); b=set(D.objects); flake(foam(),.9,.15)
    for o in set(D.objects)-b:
        if o.type=='EMPTY': o.parent=g
@ico('sorts','T_Sort_tonnerre','#ffe040')
def _():
    sph((0,0,.12),(.6,.58,.6),clay('#3a3f86','#5a62b8','#272a5e',rough=.3),wob=.02)
    bolt(zap(),th=.16,loc=(0,-.62,.12),scale=.46)
    for a in(20,75,130,185,-25):
        t=math.radians(a); P=lambda r,k:((r)*math.cos(t+k),-.15,.12+r*math.sin(t+k)); bow([P(.55,0),P(.68,.12),P(.74,-.06),P(.88,.05)],[.075,.06,.05,.005],zap())
    for x in(-.42,.42,0): bow([(x*.6,-.1,-.72),(x*1.15,-.36 if x==0 else -.2,-.52),(x*1.2,-.62 if x==0 else -.28,-.24)],[.11,.1,.03],gold())
    cyl((0,0,-.92),.46,.3,.26,gold(),wob=.02); torus((0,0,-.7),.33,.06,dsteel()); 
# ================================================================ BONUS
@ico('bonus','T_Bonus_vigueur','#ff6070')
def _():
    heart(clay('#d8242c','#f0484a','#a8141f',rough=.4),.84,(0,0,-.08),0,.62); g=grp(-28,(.0,-.38,-.02))
    par(box((0,0,0),(.86,.1,.24),clay('#f0c890','#e0b070'),bevel=.05,sub=1,wob=.02),g); par(box((0,-.05,0),(.27,.08,.25),cream(),bevel=.03,sub=1),g)
    X=clay('#7fe05a','#a8f07a',emit=.15); g=grp(0,(.62,-.4,.58)); par(bow([(0,0,-.24),(0,0,.24)],[.1,.1],X),g); par(bow([(-.24,0,0),(.24,0,0)],[.1,.1],X),g)
@ico('bonus','T_Bonus_vivacite','#60e0ff')
def _():
    arcband(.92,115,245,.07,clay('#6fd8ff','#b0f0ff',emit=.2),y=.3); arcband(.92,-65,65,.07,clay('#6fd8ff','#b0f0ff',emit=.2),y=.3)
    g=grp(14); 
    for z in(-.78,.62): par(cyl((0,0,z),.46,.46,.16,wood(),wob=.03),g); par(torus((0,0,z+.08),.46,.04,gold()),g)
    Gz=clay('#a8dcea','#cdeef5',rough=.25,emit=.03); Sd=clay('#ffc23a','#ffdf7a',emit=.2)
    par(lathe([(.38,-.64),(.4,-.42),(.1,-.02),(.1,.02),(.4,.42),(.38,.64)],Gz,None,seg=30,wob=.02),g)
    par(sph((0,-.24,-.42),(.27,.18,.17),Sd,wob=.03),g); par(sph((0,-.24,.3),(.23,.18,.12),Sd,wob=.03),g); par(bow([(0,-.2,.25),(0,-.14,0),(0,-.2,-.35)],[.1,.05,.06],Sd),g)
    for s in(-1,1): par(bow([(s*.4,-.12,-.68),(s*.4,-.12,.64)],[.055,.055],wood()),g)
@ico('bonus','T_Bonus_puissance','#ff7040')
def _():
    star(0,.12,.95,fireD(),y=.5,n=10,k=.68,th=.12); star(0,.12,.76,fireY(),y=.38,n=10,k=.68,th=.12,rot=18)
    S=clay('#c98a5e','#e0a878','#a86a44'); sph((0,.05,.12),(.42,.34,.38),S,wob=.03)
    for i in range(4): bow([((i-1.5)*.215,-.1,.42),((i-1.5)*.215,-.36,.34),((i-1.5)*.21,-.36,.08)],[.12,.125,.115],S,wob=.02)
    bow([(-.42,-.2,-.06),(-.18,-.46,-.1),(.14,-.47,.0)],[.13,.125,.11],S,wob=.02)
    bow([(0,.05,-.2),(0,.05,-.5)],[.28,.27],leath(),wob=.02); cyl((0,.05,-.86),.36,.33,.4,red(),wob=.04); torus((0,.05,-.46),.33,.075,gold(),wob=.02)
@ico('bonus','T_Bonus_celerite','#80ffb0')
def _():
    C,D_,T_=clay('#fff6e2','#e2ecd2'),clay('#a9ecc4','#7fd8a8',emit=.06),clay('#5fd896','#a8f5c8',emit=.18)
    def feather(a,l,w,m,y,b=(.5,-.38)):
        t=math.radians(a); P=lambda u,k:(b[0]+l*(u*math.cos(t)-k*math.sin(t)),y,b[1]+l*(u*math.sin(t)+k*math.cos(t))); bow([P(0,0),P(.35,-.09),P(.75,-.07),P(1,.06)],[w*.7,w,w*.95,.02],m,wob=.03)
    for i,(a,l) in enumerate(((98,1.12),(117,1.3),(136,1.36),(155,1.26),(174,1.0))): feather(a,l,.17,C,.15-.05*i)
    for i,(a,l) in enumerate(((102,.72),(124,.8),(146,.78),(168,.64))): feather(a,l,.14,D_,-.2-.05*i)
    sph((.5,-.4,-.36),(.24,.2,.24),gold(),wob=.03); sph((.5,-.58,-.36),(.11,.07,.11),T_)
    for z,a,b in((-.62,-.75,.1),(-.8,-.4,.35)): bow([(a,0,z),((a+b)/2,0,z),(b,0,z)],[.006,.065,.006],T_)
# ================================================================ EFFETS : une idée, une couleur, très lisible en petit
E_=lambda n,t:ico('effets','T_Effet_'+n,t,outline=.035,size=256,cam=.98)
@E_('Wet','#60b0ff')
def _():
    W=clay('#2f93f5','#5cb4ff','#a8dcff',rough=.3,emit=.05); drop(-.14,-.3,.56,W,rot=-6); drop(.62,-.6,.27,W,rot=8,y=-.2); sph((-.36,-.42,-.2),(.09,.05,.17),foam(),rot=(0,18,0))
@E_('Burning','#ff8030')
def _():
    flame(0,-.42,1.4,.5,clay('#f04a0c','#ff7a14',emit=.1),lean=.04); flame(-.36,-.42,.85,.27,clay('#d8300a','#f04a0c',emit=.08),lean=-.22,y=-.02,curl=-.25); flame(.38,-.42,.95,.27,clay('#d8300a','#f04a0c',emit=.08),lean=.16,y=-.02)
    sph((0,0,-.48),(.6,.42,.42),clay('#f04a0c','#ff7a14',emit=.1),wob=.04); flame(.0,-.46,.8,.27,clay('#ffc81f','#ffe574',emit=.45),lean=-.05,y=-.4,curl=-.3); sph((0,-.4,-.5),(.3,.2,.25),clay('#ffc81f','#ffe574',emit=.45))
@E_('Chilled','#80e8ff')
def _(): flake(clay('#6fdcf8','#a8f0ff','#d8fbff',rough=.35,emit=.12),.93,.125); sph((0,-.1,0),(.2,.16,.2),iceW())
@E_('Frozen','#c0f4ff')
def _():
    M=clay('#c4f1ff','#8fdcf5','#ffffff',rough=.22,emit=.12); g=empty('c',None,(0,0,-.06),(24,0,38)); par(box((0,0,0),(1.02,1.02,1.02),M,bevel=.14,wob=.05),g)
    sph((0,-.2,.6),(.66,.5,.2),foam(),wob=.08); sph((.16,-.2,.72),(.36,.36,.16),foam(),wob=.05)
    for x,z,l in((-.52,.52,.3),(-.3,.42,.22),(.36,.42,.26),(.56,.5,.34)): lathe([(1,0),(.7,.5),(.0005,1)],foam(),None,seg=14,loc=(x,-.62+abs(x)*.35,z),rot=(180,0,0),scale=(.1,.09,l))
    dk=clay('#1f5f8a','#2f7fb0',prints=0)
    for s in(-1,1): bow([(s*.36,-.92,.02),(s*.24,-.96,-.1),(s*.12,-.92,.02)],[.05,.055,.05],dk)
    bow([(-.1,-.95,-.34),(0,-.97,-.3),(.1,-.95,-.34)],[.04,.045,.04],dk)
@E_('Shocked','#ffe040')
def _(): bolt(clay('#ffd91a','#ffc010','#fff3a0',emit=.3),th=.34,loc=(0,0,0),scale=.96)
@E_('Stunned','#ffffff')
def _():
    M=clay('#c79bff','#e0c4ff','#a878f0',emit=.12); pts=[];rad=[]
    for i in range(22): u=i/21; a=math.radians(-60+720*u); r=.74*(1-u)+.02; pts.append((r*math.cos(a),0,r*math.sin(a)*.95)); rad.append(.135*(.35+.65*math.sin(math.pi*min(1,.12+u*.8))))
    bow(pts,rad,M,wob=.02); S=clay('#fff0a8','#ffe05a',emit=.35)
    for x,z,r in((-.62,.62,.32),(.72,.5,.26),(.5,-.72,.28)): star(x,z,r,S,y=-.35,rot=12,th=.16,bevel=.06)
@E_('Oiled','#d09040')
def _():
    O=clay('#a8692a','#c98a3f','#7a4818',rough=.18,bump=.7,emit=.05)
    drop(0,-.06,.44,O,y=-.15); H=clay('#ffd890','#f0b860',rough=.2); sph((-.2,-.52,.04),(.07,.04,.15),H,rot=(0,18,0))
    for x,z,a,b in((0,-.68,.74,.15),(-.5,-.62,.4,.11),(.5,-.74,.42,.12),(-.2,-.79,.45,.1)): sph((x,.1,z),(a,.36,b),clay('#7a4818','#a8692a',rough=.18,emit=.03),wob=.05)
    sph((-.46,-.27,-.6),(.18,.05,.05),H); sph((.42,-.28,-.72),(.12,.05,.04),H)
@E_('Poisoned','#a0ff40')
def _():
    G=clay('#7ccc1c','#a8e62e','#d6ff6a',emit=.10); B=clay('#17240c','#22330f',prints=0)
    sph((0,0,.14),(.74,.55,.66),G,wob=.04); box((0,-.06,-.52),(.78,.6,.44),G,bevel=.12,wob=.04,sub=1)
    for s in(-1,1): sph((s*.3,-.5,.06),(.23,.12,.25),B,rot=(0,s*16,0))
    puff([(0,.13),(.1,-.09),(-.1,-.09)],.12,B,loc=(0,-.56,-.27),bevel=.03)
    for i in(-1,0,1): box((i*.2,-.38,-.62),(.07,.14,.26),B,bevel=.03)
    for x,z,s in((.74,.72,.15),(.92,.42,.08),(-.76,.7,.1)): sph((x,-.1,z),(s,s,s),G)
@E_('Bleeding','#ff5060')
def _():
    M=clay('#d81f3a','#f0485a','#a00f28',rough=.3,emit=.06)
    for i,x in enumerate((-.52,0,.52)): 
        k=[.86,1.,.86][i]; bow([(x+.3*k,0,.86*k),(x+.12,0,.3),(x-.12,0,-.3),(x-.3*k,0,-.78*k)],[.006,.17,.18,.02],M,wob=.02)
    drop(-.2,-.74,.15,M,y=-.2); drop(.56,-.62,.13,M,y=-.2)
@E_('Marked','#ffd060')
def _():
    M=clay('#ffa81f','#ffc24a','#f08a10',emit=.12); torus((0,0,0),.62,.12,M,rot=(90,0,0),wob=.02); sph((0,-.1,0),(.2,.16,.2),M,wob=.02)
    for a in range(0,360,90): t=math.radians(a); bow([(.95*math.cos(t),-.06,.95*math.sin(t)),(.38*math.cos(t),-.06,.38*math.sin(t))],[.13,.05],M)
@E_('Slowed','#c0c8e0')
def _():
    M=clay('#9aa3c4','#b8c0dc','#7d86a8'); B=clay('#d3d8ea','#b8c0dc'); bow([(-.88,0,-.62),(-.4,0,-.66),(.3,0,-.66),(.64,-.02,-.4),(.68,-.02,-.02)],[.05,.17,.2,.2,.2],B,wob=.02)
    sph((-.16,0,.02),(.6,.34,.58),M,wob=.03); pts=[];rad=[]
    for i in range(18): u=i/17; a=math.radians(-100+600*u); r=.46*(1-u)+.02; pts.append((-.16+r*math.cos(a),-.33,.02+r*math.sin(a))); rad.append(.055)
    bow(pts,rad,clay('#5a628a','#6d769c'))
    for x in(.58,.86): bow([(x-.02,0,.08),(x+.03,0,.42)],[.055,.045],B); sph((x+.03,-.03,.48),(.1,.09,.1),dark())
@E_('Drowning','#7090ff')
def _():
    M=clay('#4f6cf0','#7a92ff','#3a50c8',emit=.08); torus((0,0,.7),.18,.075,M,rot=(90,0,0)); bow([(0,0,.52),(0,0,-.72)],[.12,.13],M); bow([(-.42,0,.32),(.42,0,.32)],[.11,.11],M); arcband(.72,-168,-12,.17,M,c=(0,-.06))
    for s in(-1,1): puff([(0,.24),(.2,-.12),(-.2,-.12)],.2,M,loc=(s*.72,0,-.12),rot=(0,s*-14,0),bevel=.07)
@E_('Shielded','#80ffe8')
def _():
    puff(shield_pts(.8,.95),.3,clay('#1fae9a','#35d0b8','#158a80',emit=.06),bevel=.13,wob=.02); puff([(x*.68,z*.68) for x,z in shield_pts(.8,.95)],.2,clay('#7ff0dc','#4fe0c8','#c8fff4',emit=.14),loc=(0,-.14,0),bevel=.08)
@E_('Frenzy','#ff60a0')
def _():
    M=clay('#f0307a','#ff5f9a','#c01a5a',emit=.08); sph((0,0,-.06),(.76,.55,.7),M,wob=.03); W=clay('#fff0d0','#ffe0b0',emit=.25); B=clay('#3a0a20','#2a0616',prints=0)
    for s in(-1,1): sph((s*.3,-.46,.06),(.2,.13,.17),W); bow([(s*.06,-.62,.08),(s*.3,-.64,.24),(s*.58,-.5,.42)],[.08,.11,.06],B); bow([(s*.42,0,.46),(s*.66,0,.72),(s*.6,0,.98)],[.18,.13,.01],M)
    sph((0,-.46,-.38),(.36,.14,.17),B)
    for i in range(4): box(((i-1.5)*.15,-.6,-.31-.02*(i%3==0)),(.12,.07,.14),W,bevel=.025)
@E_('Heal','#80ffb0')
def _():
    M=clay('#2fbf68','#5fe08a','#a8f5bf',emit=.10); a,b=.3,.88; puff([(-a,b),(a,b),(a,a),(b,a),(b,-a),(a,-a),(a,-b),(-a,-b),(-a,-a),(-b,-a),(-b,a),(-a,a)],.42,M,bevel=.13,wob=.03)
@E_('Push','#ffd0a0')
def _():
    M=clay('#f2e4cc','#dcc49c','#fff6e4',emit=.08)
    for x,s in((-.42,.8),(.34,1.)): puff([(x-.38*s,.86*s),(x+.02*s,.86*s),(x+.52*s,0),(x+.02*s,-.86*s),(x-.38*s,-.86*s),(x+.08*s,0)],.34,M,bevel=.12,wob=.02)
# ================================================================ MUSICIEN
def croche(m,x,z,s,rot=0,y=0.,double=False,t=1.):
    """note de musique, simple ou double"""
    g=grp(rot,(x,y,z),s=s)
    def tete(u,v): h=sph((u,0,v),(.3,.2,.22),m,wob=.02); h.rotation_euler=(0,math.radians(-22),0); par(h,g)
    if double:
        for u,v in((-.5,-.62),(.36,-.46)): tete(u,v); par(bow([(u+.22,0,v+.02),(u+.22,0,v+1.16)],[.085*t,.085*t],m),g)
        par(bow([(-.3,0,.5),(.14,0,.6),(.6,0,.68)],[.16,.16,.16],m),g)
    else: tete(-.16,-.62); par(bow([(.06,0,-.6),(.06,0,.8)],[.09*t,.1*t],m),g); par(bow([(.06,0,.78),(.34,0,.46),(.56,0,.18),(.46,0,-.14)],[.14,.15,.1,.02],m),g)
    return g
def tige(m,x,z,s,rot,ruban):
    """maraca"""
    g=grp(rot,(x,0,z),s=s); par(bow([(0,0,-.95),(0,0,-.1)],[.09,.075],wood()),g); par(sph((0,0,-.97),(.13,.12,.1),ruban,wob=.02),g); par(sph((0,0,.35),(.44,.42,.54),m,wob=.03),g)
    for z_,r in((.12,.4),(.55,.41)): par(torus((0,0,z_),r,.055,ruban),g)
    for i in range(5): par(sph((-.3+.15*i,-.4+.05*abs(i-2),.34+.06*(i%2)),(.06,.04,.08),cream()),g)
@ico('sorts','T_Sort_accord','#ffd060')
def _():
    from chars import guitare
    for r,w in((.7,.05),(.92,.065)):
        for a in(-28,152): arcband(r,a-26,a+26,w,clay('#ffd257','#ffb52e','#fff0b0',emit=.25),y=.4)
    guitare(grp(-38,(.17,-.1,.13)),1.12)
@ico('sorts','T_Sort_notes','#ff6060')
def _():
    M=clay('#e8302a','#ff6a3a','#b81a24',emit=.08); croche(M,.22,.06,1.,8,double=True,t=1.2)
    for q in(.42,.02,-.4): trail([(-1.02,q-.34),(-.7,q-.2),(-.36,q-.05)],.09,clay('#ff9a4a','#ffd08a',emit=.2),y=.35)
    star(.84,.66,.24,fireY(),y=-.5,n=6,k=.45,th=.1)
@ico('sorts','T_Sort_danse','#ff80c0')
def _():
    tige(clay('#e8347a','#ff6aa8','#c01a5a'),.2,.02,.92,34,gold()); tige(clay('#1fae9a','#4fd8c0','#158a80'),-.2,.02,.92,-34,gold())
    for s in(-1,1): arcband(.95,(-20 if s>0 else 160),(20 if s>0 else 200),.06,clay('#ffd257','#fff0b0',emit=.25),y=.2,c=(0,.2))
@ico('sorts','T_Sort_pinata','#ffb060')
def _():
    sys.path.insert(0,os.path.join(RACINE,'..','source')); import kit_effets as K
    e=empty('p',None,(-.16,0,-.2),(6,-8,-24),1.42); K.PIECES['pinata'][0](e)
    for x,z,c in((-.86,-.72,'#ffb02a'),(.8,-.72,'#7cc23a'),(-.9,.62,'#f06ab8')): sph((x,-.3,z),(.09,.09,.09),clay(c),wob=.03)
@ico('sorts','T_Sort_grito','#ffc040')
def _():
    P_=clay('#c98a4a','#e0a868','#a86a30'); N=clay('#3a0a12','#22060c',prints=0)
    sph((0,.1,-.28),(.5,.3,.52),clay('#1f8f8a','#38b8ae','#156a68'),wob=.03); sph((0,-.12,-.32),(.37,.2,.4),N); sph((0,-.27,-.52),(.22,.1,.13),clay('#ff8a90','#e2606c'))
    for i in(-1,0,1): par(box((i*.15,-.3,-.04),(.14,.08,.12),cream(),bevel=.03,sub=1),grp())
    for s in(-1,1):
        bow([(s*.02,-.42,.12),(s*.26,-.48,.22),(s*.56,-.4,.08),(s*.74,-.34,-.2),(s*.82,-.3,-.52)],[.13,.17,.13,.08,.012],P_,wob=.02)
        for a,l in((62,.36),(35,.4),(8,.34)): t=math.radians(a); bow([(s*.78*math.cos(t),.1,.12+.62*math.sin(t)),(s*(.78+l)*math.cos(t),.1,.12+(.62+l)*math.sin(t))],[.03,.085],clay('#ffc02a','#ff930f','#ffe98a',emit=.3))
@ico('sorts','T_Sort_fiesta','#ffb040')
def _():
    from chars import sombrero
    g=empty('s',None,(0,0,-.34),(24,10,0),1.55); sombrero(g,.55,.13,.42)
    croche(clay('#ff5f9a','#e8347a',emit=.08),-.66,.56,.36,-12,y=-.3); croche(clay('#35d0b8','#1fae9a',emit=.08),.66,.62,.36,12,y=-.3,double=True)
    for i,c in enumerate(('#ffd257','#ff5f3a','#7cc23a','#4f9af0','#ffd257')): par(box((-.3+.16*i,-.3,.72+.13*(i%2)),(.1,.04,.1),clay(c),bevel=.02),grp(0))
@E_('Haste','#ffd890')
def _():
    M=clay('#f6d880','#ffe9a8','#e0b850',emit=.12); croche(M,.3,.02,1.05,12,t=1.25)
    for z,l in((.42,.5),(.0,.66),(-.42,.5)): bow([(-.24-.1*abs(z),0,z),(-.36-l,0,z)],[.12,.02],M)
@E_('Dancing','#ff90e0')
def _():
    M=clay('#f070c8','#ff9ae0','#d048a8',emit=.10); croche(M,0,-.02,.82,-8,double=True,t=1.3)
    for s in(-1,1): arcband(.9,(-24 if s>0 else 156),(24 if s>0 else 204),.08,M)
# ================================================================
def principal():
    """dessine les icônes demandées en argument, ou toutes"""
    a=sys.argv[1:]; br='--brouillon' in a; a=[x for x in a if x[0]!='-']
    for n,(d,f,t,o,s,c) in ICO.items():
        if a and not any(n==x or n.split('_',2)[2]==x or d==x for x in a): continue
        reset_(); lights(t); f(); p=os.path.join('/home/user/out/br' if br else RACINE,d,n+'.png'); os.makedirs(os.path.dirname(p),exist_ok=True)
        shoot(p,256 if br else s,20 if br else (64 if s>=512 else 96),cam=c,outline=o); print('OK',n,flush=True)
if __name__=='__main__': principal()
