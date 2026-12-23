"""Images promotionnelles Steam : python promo.py capsule|large|hero sortie.png echelle samples
Les heros font les malins autour du feu ; Vorgath passe la tete dans l'arche derriere eux."""
import sys; sys.path.insert(0,'/home/user/art')
from chars import *
from decor import *
import decor
fmt,out,k_,spp=sys.argv[1],sys.argv[2],float(sys.argv[3]),int(sys.argv[4])
W0,H0={'capsule':(600,900),'large':(920,430),'hero':(1920,620)}[fmt]
reset(); R.seed(5)
S=[mat(c,.9,scale=2.,bump=.35) for c in decor.SC]; ST=mat('#5d5a62',.9,scale=2)
AR,AZ=2.25,2.75                       # rayon et hauteur de l'arche
for i in range(-13,14):
    for j in range(-9,8):
        box((i*.92+(j%2)*.45,j*.7,-.1+R.uniform(-.03,.02)),(.88,.66,.2),R.choice(S),rot=(R.uniform(-1.2,1.2),R.uniform(-1.2,1.2),R.uniform(-1.5,1.5)),bevel=.045,wob=.03)
for k in range(15):
    x=-12-(k%2)*.4; z=.3+k*.6
    while x<12:
        ww=R.uniform(.85,1.3); cx=x+ww/2
        inside=(abs(cx)<AR+.05 and z<AZ) or (cx**2+(z-AZ)**2<(AR+.1)**2 and z>=AZ)
        if not inside: box((cx,3.6+R.uniform(-.07,.07),z),(ww-.04,.8,.57),R.choice(S),rot=(0,R.uniform(-1,1),0),bevel=.07,wob=.05)
        x+=ww
r1=AR+.12
for i in range(13):
    a=math.pi*i/12; box((r1*math.cos(a),3.3,AZ+r1*math.sin(a)),(.6,.95,.6),ST,rot=(0,90-math.degrees(a),0),bevel=.08,wob=.05)
for s in(-1,1):
    for k in range(4): box((s*r1,3.3,.32+k*.64),(.62,.95,.62),ST,bevel=.08,wob=.05)
box((0,13,2),(20,.2,16),mat('#081012',1,wear=0,bump=0))
def face(r,k):
    for q in FC.EXPR:
        for o in r['visage_'+q].children_recursive: o.hide_render=q!=k
def put(f,x,y,yaw=0,s=1.,z=0.): r=f(); r.root.location=(x,y,z); r.root.rotation_euler=(0,0,math.radians(yaw)); r.root.scale=(s,)*3; return r
# Vorgath
d=dragon((0,6.15,-1.35 if fmt=='capsule' else -1.6),0,1.05); face(d,'attaque')
d.head.rotation_euler=[math.radians(v) for v in(12,-7,0)]
plight((0,2.1,1.9),'#ff5a1c',85,.5)                                   # braise qui l'eclaire par dessous
area((-1.6,1.6,5.2),(0,3.6,3.),'#ffb070',55,.8)
area((2.6,8,6),(0,4,3.6),'#3ad0c0',260,2.)
# heros
if fmt=='capsule': P=[(-.72,-.75,10,0),(-1.5,.55,14,.5),(.78,-.75,-10,0),(1.6,.5,-14,.5)]
else: P=[(-1.12,-.5,14,0),(-2.45,.15,18,0),(.98,-.5,-12,0),(2.55 if fmt=='large' else 2.78,-.1,-18,0)]
COL={'guerrier':'#ff5a3a','mage':'#9a6aff','clerc':'#ffd060','archer':'#8fe04a'}
EX={'guerrier':'content','mage':'content','clerc':'neutre','archer':'peur'}
for f,(x,y,a,z) in zip((guerrier,mage,clerc,archer),P):
    if z: put(caisse,x,y,a*2,.5/.8)
    n=f.__name__; r=f((x,y,z),a,1.12); face(r,EX[n]); sg=1 if x>0 else -1
    r.head.rotation_euler=[math.radians(v) for v in(-7,-sg*7,0)]
    if n=='clerc' and fmt!='capsule': r.weapon.rotation_euler=(math.radians(10),math.radians(3),0)   # la masse ne cache pas l'archer
    area((x*1.1,y-2.6,2.6),(x,y,.9+z),'#ffe2c0',50,.8)
fy=.35 if fmt!='capsule' else -.05
if fmt!='capsule': put(brasero,0,fy,0,.82)
plight((0,fy-.15,1.35),'#ff8430',120,.22); plight((0,fy-.7,.35),'#ff7a2a',18,.2)
for x,y,s,a in((-3.5,1.9,1.25,20),(3.9,1.8,1.3,-25),(-3.1,-.9,.8,30),(4.9,.4,1.1,-40),(-5.6,.5,1.3,40),(-7.6,1.6,1.4,30),(7.2,1.5,1.3,-30)):
    if fmt!='large' or x!=-3.1: put(tas_de_cranes,x,y,a,s)
for x,y,a in((-2.6,-1.5,20),(.5,-1.6,60),(2.7,-1.3,-30),(-.6,-1.3,-20),(3.4,-2.0,10)): put(os_,x,y,a,1.1)
put(crane,3.75,-.95,-28,.62)
for x,y,s in((-2.75,.45,1.2),(2.85,.7,1.3),(-4.3,-.5,1.1),(4.0,-1.,1.),(-6.6,-.3,1.2),(6.2,-.6,1.2)): put(bougies,x,y,0,s); plight((x,y-.15,.75),'#ff9a40',9,.06)
for x,y,s in((-4.4,2.6,1.6),(4.7,2.5,1.8),(-6.5,2.2,2.),(-3.6,-2.,1.),(6.3,1.9,1.7),(-8.8,1.,1.8),(8.6,1.2,1.8)): put(champignons,x,y,20,s); plight((x,y-.35,.6*s),'#2fe0c0',14*s,.1)
for s in(-1,1):
    if fmt!='large' or s>0: put(banniere,s*3.6,3.12,0,1.3,2.2)      # rien derriere le titre
    put(pilier,s*5.4,2.5,0,1.25)
area((-5,-3,7),(0,1,1),'#6a9bd0',170,4); area((4,-5,6),(0,0,1),'#8fb2d0',90,4)
# cadrages : lens = angle du plus grand cote
c,t,fov={'capsule':((0,-10.6,2.5),(0,.6,2.95),38),
         'large':((-1.8,-9.8,2.3),(-1.8,.6,2.08),55),
         'hero':((-1.5,-9.6,2.1),(-1.5,.6,2.0),71)}[fmt]
camera(c,t,fov=fov)
render(out,round(W0*k_),round(H0*k_),spp,amb='#22384a',ambs=.35,expo=.15)
