import sys; sys.path.insert(0,'/home/user/art')
from chars import *
from decor import *
import decor
fmt,which,out,w,spp=sys.argv[1],sys.argv[2],sys.argv[3],int(sys.argv[4]),int(sys.argv[5])
AWAKE={'solo':['guerrier'],'canape':['guerrier','mage'],'ligne':['guerrier','mage','clerc','archer'],'dodo':[],'trois':['guerrier','mage','clerc']}[which]
reset(); R.seed(5)
S=[mat(c,.9,scale=2.,bump=.35) for c in decor.SC]
for i in range(-11,12):
    for j in range(-8,6):
        box((i*.92+(j%2)*.45,j*.7,-.1+R.uniform(-.03,.02)),(.88,.66,.2),R.choice(S),rot=(R.uniform(-1.2,1.2),R.uniform(-1.2,1.2),R.uniform(-1.5,1.5)),bevel=.045,wob=.03)
# mur du fond avec une niche en arc
for k in range(13):
    x=-10-(k%2)*.4; z=.3+k*.6
    while x<10:
        ww=R.uniform(.85,1.3); cx=x+ww/2
        inside=abs(cx)<1.75 and z<2.6 or (cx**2+(z-2.6)**2<1.85**2 and z>=2.6)
        if not inside: box((cx,3.6+R.uniform(-.07,.07),z),(ww-.04,.8,.57),R.choice(S),rot=(0,R.uniform(-1,1),0),bevel=.07,wob=.05)
        x+=ww
for i in range(11):
    a=math.pi*i/10; box((1.95*math.cos(a),3.35,2.6+1.95*math.sin(a)),(.6,.95,.6),mat('#5d5a62',.9,scale=2),rot=(0,90-math.degrees(a),0),bevel=.08,wob=.05)
for s in(-1,1):
    for k in range(4): box((s*1.95,3.35,.32+k*.62),(.62,.95,.6),mat('#5d5a62',.9,scale=2),bevel=.08,wob=.05)
box((0,5.2,2),(6,.2,7),mat('#0c1518',1,wear=0,bump=0))
# des yeux dans la niche : on n'est pas seuls
for x,z,s in((-.75,1.5,1.),(.55,2.4,.8)):
    for q in(-1,1): sph((x+q*.13*s,4.6,z),(.06*s,.03,.085*s),mat('#ffc233',emit=1.1),seg=16)
def put(f,x,y,yaw=0,s=1.,z=0.): r=f(); r.root.location=(x,y,z); r.root.rotation_euler=(0,0,math.radians(yaw)); r.root.scale=(s,)*3; return r
P=[(-1.62,.0,20),(-.98,1.5,8),(1.02,1.5,-8),(1.66,.0,-20)]
for f,(x,y,a) in zip((guerrier,mage,clerc,archer),P):
    r=f((x,y,0),a,1.12); n=f.__name__; up=n in AWAKE
    face={'guerrier':'content','mage':'content','clerc':'content','archer':'content'}[n]
    for k in FC.EXPR:
        for o in r['visage_'+k].children_recursive: o.hide_render=not(up and k==face)
    if up:
        r.head.rotation_euler=[math.radians(v) for v in(-7,(-1)**(x>0)*7,0)]
        torus((x,y,.025),.56,.022,mat({'guerrier':'#ff5a3a','mage':'#9a6aff','clerc':'#ffd060','archer':'#8fe04a'}[n],emit=1.2))
        area((x*1.1,y-2.6,2.6),(x,y,.8),'#ffe2c0',55,.8)
    else:
        r.head.rotation_euler=[math.radians(v) for v in(27,(-1)**(x>0)*-16,0)]; r.head.location.z-=.05
        r.body.rotation_euler=[math.radians(v) for v in(9,(-1)**(x>0)*-7,0)]
# feu au milieu
b=put(brasero,0,.35,0,.82)
plight((0,.2,1.35),'#ff8430',150,.22); plight((0,-.35,.35),'#ff7a2a',18,.2)
for x,y,s,a in((-3.5,1.9,1.25,20),(3.7,1.8,1.3,-25),(-3.1,-.9,.8,30),(4.9,.4,1.1,-40),(-5.6,.5,1.3,40)): put(tas_de_cranes,x,y,a,s)
for x,y,a in((-2.6,-1.5,20),(.7,-1.5,60),(2.7,-1.3,-30),(-.6,-1.1,-20),(3.4,-2.0,10)): put(os_,x,y,a,1.1)
put(crane,2.75,-.75,-28,.62); put(crane,-2.45,1.2,20,.6)
for x,y,s in((-2.75,.45,1.2),(2.85,.7,1.3),(-1.25,3.0,1.),(1.3,2.95,1.1),(-4.3,-.5,1.1),(4.0,-1.,1.)): put(bougies,x,y,0,s); plight((x,y-.15,.75),'#ff9a40',9,.06)
for x,y,s in((-4.4,2.6,1.6),(4.7,2.5,1.8),(-6.3,1.9,2.),(-3.6,-2.,1.),(6.3,1.2,1.7)): put(champignons,x,y,20,s); plight((x,y-.35,.6*s),'#2fe0c0',14*s,.1)
put(banniere,-3.1,3.12,0,1.3,2.2); put(banniere,3.1,3.12,0,1.3,2.2)
put(pilier,-5.1,2.5,0,1.25); put(pilier,5.2,2.6,0,1.25)
area((-5,-3,7),(0,1,1),'#6a9bd0',170,4); area((4,-5,6),(0,0,1),'#8fb2d0',90,4); area((0,4.8,4.5),(0,0,1),'#3ad0c0',90,1.5)
if fmt=='large': camera((-1.55,-9.2,2.55),(-1.55,.6,1.62),fov=48); W,H=w,w*9//16
else: camera((0,-11.6,2.9),(0,.6,1.5),fov=50); W,H=w,w*19//10
render(out,W,H,spp,amb='#22384a',ambs=.35,expo=.15)
