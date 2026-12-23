from chars import *
SC=['#4c5557','#424c50','#575a58','#3b464c']
def base(n): r=rig(n,(0,0,0),0); return r
def dalle(i=0):
    r=base('d'); R.seed(20+i); w=[1.,1.,.96][i]
    box((0,0,-.1),(w*.97,.97,.2),mat(SC[i],.9),r.body,bevel=.045,wob=.05,sub=1)
    if i==2: tube([(-.3,-.45,.01),(-.1,-.1,.015),(-.18,.12,.015),(.1,.42,.01)],.014,void(),r.body)
    if i==1: sph((.28,-.25,0),(.2,.15,.04),mat('#4a6a3a',.95),r.body,wob=.05)
    return r
def pilier():
    r=base('p'); R.seed(5); b=r.body; box((0,0,.17),(1.15,1.15,.34),mat(SC[2],.9),b,bevel=.07,wob=.05); z=.34
    for i in range(5): hh=R.uniform(.46,.62); cyl((R.uniform(-.03,.03),0,z),.43,.42,hh+.09,mat(SC[i%4],.9),b,wob=.05); z+=hh
    box((0,0,z+.13),(1.1,1.1,.28),mat(SC[2],.9),b,bevel=.07,wob=.05); return r
def pilier_casse():
    r=base('p'); b=r.body; box((0,0,.17),(1.15,1.15,.34),mat(SC[2],.9),b,bevel=.07,wob=.05); cyl((0,0,.34),.42,.41,.5,mat(SC[0],.9),b,wob=.05); lathe([(.41,0),(.4,.3),(.25,.42),(.0005,.3)],mat(SC[1],.9),b,loc=(0,0,.85),wob=.12)
    cyl((.75,-.35,.38),.38,.36,.7,mat(SC[1],.9),b,rot=(90,0,50),wob=.06); return r
def brasero():
    r=base('b'); b=r.body
    for a in(90,210,330): t=math.radians(a); tube([(.42*math.cos(t),.42*math.sin(t),0),(.2*math.cos(t),.2*math.sin(t),.5),(.4*math.cos(t),.4*math.sin(t),.95)],[.05,.035,.05],diron(),b)
    lathe([(.0005,-.3),(.6,-.24),(.95,.05),(1.05,.3),(.95,.32),(.8,.15),(.0005,.1)],diron(),b,loc=(0,0,.8),scale=.46)
    for i in range(6): sph((.25*math.cos(i),.25*math.sin(i),.9),(.11,.11,.08),mat('#ff4a0a',emit=1.) if i%2 else mat('#2a1a14',.9),b,seg=12)
    for n,l,c in(('flamme_1',(0,0,.9),'#ff5c0a'),('flamme_2',(0,-.06,.9),'#ffb52e')):
        e=empty(n,b,l); r[n]=e; s=1. if n[-1]=='1' else .6
        tube([(0,0,0),(0,0,.12*s),(.03*s,0,.34*s),(-.05*s,0,.56*s),(.03*s,0,.75*s)],[.12*s,.24*s,.17*s,.07*s,.004],mat(c,emit=1.25),e)
    return r
def crane(): r=base('c'); skull(r.body,bone(),(0,0,.36),(0,0,0),1.,8); return r
def tas_de_cranes():
    r=base('t'); R.seed(8)
    for x,y,z,s,a in((-.4,0,.28,.8,-20),(.35,-.1,.28,.8,25),(-.02,.35,.3,.85,5),(0,-.02,.72,.75,-8)): skull(r.body,bone(),(x,y,z),(R.uniform(-15,10),R.uniform(-15,15),a),s,R.choice([0,12]))
    return r
def os_():
    r=base('o'); tube([(-.22,0,.05),(0,0,.055),(.22,0,.05)],[.04,.032,.04],bone(),r.body)
    for q in(-1,1):
        for y in(-1,1): sph((q*.24,y*.04,.055),(.06,.055,.055),bone(),r.body,seg=14)
    return r
def champignons():
    r=base('c')
    for i in range(3):
        a=i*2.2;x,y=.2*math.cos(a),.16*math.sin(a);h=.34-.08*i; cyl((x,y,0),.045,.035,h,mat('#b9c8b4',.7),r.body); lathe([(1,0),(1.02,.1),(.75,.6),(.0005,.95)],mat('#1fb7a0',emit=.8),r.body,loc=(x,y,h-.02),scale=(.17,.17,.14),seg=20)
    return r
def bougies():
    r=base('b'); R.seed(4)
    for i in range(4):
        a=i*2.3; x,y=.13*i**.5*math.cos(a),.13*i**.5*math.sin(a); h=R.uniform(.12,.34); cyl((x,y,0),.06,.045,h,mat('#e4d3a4',.5),r.body,wob=.015); sph((x,y,0),(.09,.09,.025),mat('#e4d3a4',.5),r.body)
        lathe([(.0005,-.5),(.6,-.2),(.5,.2),(.0005,1)],mat('#ff9a2a',emit=1.25),r.body,loc=(x,y,h+.05),scale=(.03,.03,.07),seg=12)
    return r
def caisse():
    r=base('c'); s=.8; box((0,0,s/2),(s*.94,)*3,mat(WOOD,.9),r.body,bevel=.03,wob=.02)
    for a in(-1,1):
        for b in(-1,1): box((a*s*.46,b*s*.46,s/2),(s*.13,s*.13,s),leath(),r.body,bevel=.02); box((0,a*s*.47,s/2+b*s*.44),(s,s*.09,s*.13),leath(),r.body,bevel=.02)
    return r
def pot(): r=base('p'); lathe([(.0005,0),(.5,.0),(.85,.4),(.8,.9),(.45,1.2),(.55,1.35),(.42,1.33),(.35,1.1),(.0005,1.)],mat('#8a5238',.8),r.body,scale=.36,wob=.03); return r
def mur():
    r=base('m'); R.seed(9)
    for k in range(4):
        x=-1.
        for w in ((.9,1.1) if k%2 else (1.2,.8)): box((x+w/2,R.uniform(-.04,.04),.3+k*.6),(w-.03,.8,.57),mat(R.choice(SC),.9),r.body,rot=(0,R.uniform(-1,1),0),bevel=.07,wob=.06); x+=w
    return r
def planche(): r=base('p'); box((0,0,-.04),(2.2,.42,.1),mat(WOOD,.85),r.body,bevel=.03,wob=.04); return r
def banniere():
    r=base('b'); n=8; v=[];f=[]; R.seed(2)
    for i in range(n+1):
        for j in range(5): v.append(((j/4-.5)*.85*(1-.04*(i%3)),-.05*math.sin(i*1.1+j*.5),1.6-1.5*i/n-(.2*R.random() if i==n else 0)))
    for i in range(n):
        for j in range(4): a=i*5+j; f.append((a,a+1,a+6,a+5))
    o=mesh(v,f); q=o.modifiers.new('t','SOLIDIFY'); q.thickness=.035; link(o,mat('#8a2a24',.95),r.body); tube([(-.52,0,1.61),(.52,0,1.61)],.04,wood(),r.body); skull(r.body,mat(GOLD,.6),(0,-.07,.98),(0,0,0),.55); return r
DECOR={'dalle_1':lambda:dalle(0),'dalle_2':lambda:dalle(1),'dalle_3':lambda:dalle(2),'pilier':pilier,'pilier_casse':pilier_casse,'brasero':brasero,'crane':crane,'tas_de_cranes':tas_de_cranes,'os':os_,'champignons':champignons,'bougies':bougies,'caisse':caisse,'pot':pot,'mur':mur,'planche':planche,'banniere':banniere}
BUDD={'dalle_1':300,'dalle_2':400,'dalle_3':400,'pilier':1500,'pilier_casse':1500,'brasero':1800,'crane':1200,'tas_de_cranes':3000,'os':250,'champignons':700,'bougies':900,'caisse':900,'pot':700,'mur':1500,'planche':200,'banniere':1400}
if __name__=='__main__':
    from export_ue import *
    for n,f in DECOR.items():
        e=export(n,f,None,BUDD[n],'decor'); json.dump(e,open(f'/home/user/art/man_z_{n}.json','w')); print('OK',n,e['triangles_affiches'],e['hauteur_totale_m'])
