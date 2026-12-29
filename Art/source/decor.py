from chars import *
SC=['#4c5557','#424c50','#575a58','#3b464c']
def base(n): r=rig(n,(0,0,0),0); return r
def dalle(i=0):
    r=base('d'); R.seed(20+i); w=[1.,1.,.96][i]
    box((0,0,-.1),(w*.97,.97,.2),mat(SC[i],.9),r.body,bevel=.045,wob=.05,sub=1)
    if i==2: tube([(-.3,-.45,.01),(-.1,-.1,.015),(-.18,.12,.015),(.1,.42,.01)],.014,void(),r.body)
    if i==1:  # de la mousse en petits coussins, serrés sur le bord qui touche l'eau, plus rares vers le milieu
        V=[mat(c,.95) for c in('#2f4a2c','#3d5a33','#4a683a')]
        for k in range(26):
            x=-.46+.92*(k+R.uniform(.1,.9))/26; e=R.random()**2.2*(.34 if x<.05 else .16); s=R.uniform(.035,.07)*(1.15-e)
            sph((x,-.46+e,-.005),(s*R.uniform(1.,1.5),s*R.uniform(.8,1.2),s*.55),V[k%3],r.body,wob=.02,seg=10)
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
    r=base('c'); R.seed(52); P=mat('#d8cdb4',.75); T=mat('#17786c',.55,emit=.16); S=mat('#8ff2dc',.5,emit=.75); U=mat('#3fd0b8',.5,emit=.6)
    for i,(x,y,h,w,a) in enumerate(((.05,.06,.42,.25,6),(-.23,-.06,.27,.18,-14),(.24,-.13,.2,.14,16),(-.03,-.25,.11,.085,0))):
        e=empty('c',r.body,(x,y,0),(0,a,0)); tube([(0,0,0),(.012,0,h*.5),(0,0,h)],[w*.34,w*.22,w*.26],P,e,res=4); lathe([(.2,.02),(.95,-.04),(1.,.06),(.86,.42),(.5,.72),(.0005,.84)],T,e,seg=20,loc=(0,0,h-.02),scale=w,wob=.01)
        torus((0,0,h-.012),w*.72,w*.13,U,e,scale=(1,1,.5))
        for k in range(6 if w>.1 else 3): t=k*2.4+i; q=(.3,.62,.8)[k%3]; sph((w*q*math.cos(t),w*q*math.sin(t),h-.02+w*.84*(1-q**2.4)),(w*.15,w*.15,w*.08),S,e,seg=8)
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
# ----- La tour : ce qui s'accroche aux murs, l'eau, et le décor propre à chaque étage. Les murs regardent -Y, le mur est derrière. -----
def eau_(k=1): return mat(('#1c6a72','#2f8f90','#62b8b0')[k],.35,emit=.05)
def filet_(p,w,k,b): return tube(p,w,eau_(k),b,res=3)
def ecume_(b,x,y,z,s):
    for i in range(4): a=i*1.7+x*5; sph((x+s*.8*math.cos(a),y+s*.5*math.sin(a),z),(s*(.75-.1*i),s*(.7-.1*i),s*.45),mat('#a8dcd4',.6,emit=.05),b,seg=10)
def mur_fenetre():
    r=base('m'); R.seed(3); b=r.body
    for k in range(4):
        z=.3+k*.6
        if k in(1,2): l=[(-1.,.47),(.53,.47)]
        else: l=[(-1.,.9),(-.1,1.1)]
        for x,w in l: box((x+w/2,R.uniform(-.03,.03),z),(w-.03,.8,.57),mat(R.choice(SC),.9),b,rot=(0,R.uniform(-1,1),0),bevel=.07,wob=.05)
    box((0,-.36,.62),(1.25,.3,.12),mat(SC[2],.9),b,bevel=.04,wob=.03); box((0,-.36,1.83),(1.3,.26,.14),mat(SC[2],.9),b,bevel=.04,wob=.03)
    box((0,.3,1.2),(1.1,.05,1.25),mat('#7fa8e0',emit=.55),b,bevel=0); sph((.2,.25,1.42),(.17,.03,.17),mat('#fff2c8',emit=1.),b,seg=16)
    for x in(-.33,-.11,.11,.33): tube([(x,-.3,.6),(x+R.uniform(-.03,.03),-.3,1.2),(x,-.3,1.85)],.032,diron(),b)
    for z in(.98,1.45): tube([(-.5,-.3,z),(.5,-.3,z)],.026,diron(),b)
    return r
def porte():
    r=base('p'); b=r.body; R.seed(6)
    for q in(-1,1):
        for k in range(4): box((q*.68,-.02,.24+k*.46),(.26,.32,.44),mat(SC[(k+q)%4],.9),b,bevel=.05,wob=.04)
    for i in range(7):
        a=math.radians(180-i*30); box((.68*math.cos(a),-.02,1.72+.5*math.sin(a)),(.3,.34,.26),mat(SC[i%4],.9),b,rot=(0,90-math.degrees(a),0),bevel=.05,wob=.04)
    for i in range(5):
        x=(i-2)*.22; h=1.72+.42*math.sqrt(max(0,1-(x/.6)**2)); box((x,.0,h/2),(.2,.12,h),mat(WOOD,.85),b,bevel=.02,wob=.03)
    for z in(.42,1.45): box((0,-.08,z),(1.05,.05,.11),diron(),b,bevel=.02)
    for z in(.42,1.45):
        for x in(-.4,-.13,.13,.4): sph((x,-.12,z),(.035,.03,.035),mat(GOLD,.5),b,seg=10)
    torus((.3,-.13,.95),.09,.022,mat(GOLD,.5),b,rot=(90,0,0)); return r
def _cadre(w,h,n):
    r=base('t'); b=r.body; box((0,.02,0),(w,.05,h),mat({1:'#4a6a86',2:'#4a3a78',3:'#6a3a30'}[n],.9),b,bevel=0)
    for z in(-1,1): box((0,-.02,z*h/2),(w+.16,.13,.13),mat(GOLD,.55),b,bevel=.035,wob=.03)
    for x in(-1,1): box((x*w/2,-.02,0),(.13,.13,h+.1),mat(GOLD,.55),b,bevel=.035,wob=.03)
    for x in(-1,1):
        for z in(-1,1): sph((x*w/2,-.05,z*h/2),(.09,.06,.09),mat(GOLD,.5),b,seg=12)
    return r
def tableau_1():
    r=_cadre(.85,1.05,1); b=r.body; skull(b,bone(),(0,-.04,-.05),(0,0,0),.62,0); cyl((0,-.06,.2),.17,.21,.13,mat(GOLD,.5),b); box((0,-.03,-.4),(.55,.07,.22),mat('#7a2a30',.95),b,bevel=.05); return r
def tableau_2():
    r=_cadre(1.3,.85,2); b=r.body; sph((.35,-.01,.2),(.13,.03,.13),mat('#ffe9a8',emit=.7),b,seg=16); poly([(-.6,-.38),(-.6,-.12),(-.35,.02),(-.1,-.16),(.2,-.05),(.6,-.2),(.6,-.38)],.05,mat('#5a86b0',.9),b)
    poly([(-.2,-.38),(-.17,.12),(-.23,.14),(-.23,.24),(-.14,.24),(-.14,.18),(-.06,.18),(-.06,.24),(.02,.24),(.02,.18),(.1,.18),(.1,.24),(.17,.24),(.17,.14),(.11,.12),(.14,-.38)],.09,mat('#d8d4c4',.9),b); box((-.03,-.05,.0),(.06,.03,.1),mat('#ffb52e',emit=.9),b,bevel=.01); return r
def tableau_3():
    r=_cadre(.95,.95,3); b=r.body; sph((0,-.03,.02),(.27,.09,.26),mat('#b5402a',.85),b); sph((0,-.1,-.1),(.18,.09,.12),mat('#d8643a',.85),b)
    for q in(-1,1):
        sph((q*.12,-.12,.08),(.075,.05,.09),mat('#ffd84a',emit=.8),b,seg=14); sph((q*.11,-.165,.08),(.02,.015,.06),void(),b,seg=10); tube([(q*.15,-.03,.2),(q*.26,-.03,.32),(q*.24,-.03,.42)],[.05,.035,.006],bone(),b); sph((q*.06,-.18,-.07),(.02,.015,.02),void(),b,seg=8)
    return r
def arche():
    """Passage de 3,4 m entre deux salles"""
    r=base('a'); b=r.body; R.seed(12)
    for q in(-1,1):
        for k in range(4): box((q*1.98,0,.29+k*.55),(.58+.08*(k==0),.98+.1*(k==0),.54),mat(SC[(k+q)%4],.9),b,rot=(0,R.uniform(-2,2),0),bevel=.07,wob=.05)
    n=7
    for i in range(n):
        u=(i-(n-1)/2)/((n-1)/2); box((u*1.98,0,2.36+.34*(1-u*u)),(.7,.72,.42),mat(SC[i%4],.9),b,rot=(0,u*19,0),bevel=.07,wob=.05)
    skull(b,bone(),(0,-.42,2.72),(-14,0,0),.62,0); return r
def bouche():
    """Sortie d'eau dans le mur"""
    r=base('b'); b=r.body
    for i in range(9):
        a=math.radians(i*22.5); box((.55*math.cos(a),0,.5+.5*math.sin(a)),(.24,.34,.25),mat(SC[i%4],.9),b,rot=(0,90-math.degrees(a),0),bevel=.04,wob=.03)
    for q in(-1,1): box((q*.56,0,.2),(.26,.36,.5),mat(SC[1],.9),b,bevel=.05,wob=.03)
    box((0,.06,.5),(.85,.05,.95),void(),b,bevel=0)
    for x in(-.24,0,.24): tube([(x,-.08,.1),(x,-.08,.95)],.03,diron(),b)
    for x,w,k,l in((-.3,.1,0,.02),(-.1,.115,1,-.03),(.11,.11,0,.03),(.3,.1,1,-.01),(-.2,.06,2,-.05),(.21,.055,2,-.04)):
        filet_([(x*.85,.02,.27),(x*.92,-.2,.27),(x,-.36+l,.12),(x*1.05,-.42+l,-.16)],[w,w,w*.95,w*1.1],k,b)
    for x in(-.33,-.05,.25): ecume_(b,x,-.46,-.12,.13)
    return r
def grille_eau():
    """Là où l'eau s'en va : la même arche que la bouche, fermée par une grille ; l'eau passe entre les barreaux et disparaît dans le noir"""
    r=base('g'); b=r.body
    for i in range(9):
        a=math.radians(i*22.5); box((.6*math.cos(a),0,.34+.5*math.sin(a)),(.26,.34,.25),mat(SC[i%4],.9),b,rot=(0,90-math.degrees(a),0),bevel=.04,wob=.03)
    for q in(-1,1): box((q*.61,0,.1),(.27,.36,.56),mat(SC[1],.9),b,bevel=.05,wob=.03)
    box((0,.06,.32),(.98,.05,1.),void(),b,bevel=0)
    # de gros barreaux de fer, plantés dans l'eau, et deux traverses
    for i in range(6):
        x=-.4+.16*i; h=.34+math.sqrt(max(0,.5**2-x*x))-.04; tube([(x,-.1,-.16),(x+.01,-.115,h*.5),(x,-.1,h)],.034,diron(),b)
    for z in(.12,.46): tube([(-.5,-.12,z),(0,-.135,z+.01),(.5,-.12,z)],.03,diron(),b)
    # l'eau file vers la grille : trois filets plats au ras de la surface, un peu d'écume contre les barreaux
    for x,k in((-.26,0),(.02,1),(.27,0)): filet_([(x*1.25,-.55,-.095),(x*1.1,-.3,-.08),(x,-.04,-.07)],[.03,.05,.07],k,b)
    for x in(-.34,-.02,.3): ecume_(b,x,-.17,-.07,.07)
    return r
def fontaine():
    r=base('f'); b=r.body; R.seed(15); n=14
    for i in range(n):
        a=2*math.pi*i/n; box((2.02*math.cos(a),2.02*math.sin(a),-.13),(.78,.86,.32),mat(SC[i%4],.9),b,rot=(0,0,math.degrees(a)),bevel=.06,wob=.04)
    cyl((0,0,-.3),.5,.42,.4,mat(SC[2],.9),b,wob=.04); cyl((0,0,.1),.24,.2,.75,mat(SC[0],.9),b,wob=.04)
    lathe([(.0005,0),(.35,.02),(.72,.2),(.78,.32),(.66,.33),(.55,.24),(.0005,.22)],mat(SC[2],.9),b,loc=(0,0,.8),wob=.03); lathe([(.62,-.03),(.55,.01),(.3,.045),(.0005,.03)],eau_(0),b,loc=(0,0,1.06),wob=.02)
    skull(b,bone(),(0,-.02,1.36),(-8,0,0),.95,14)
    for i in range(5):
        a=math.radians(-90+i*72); c,s=math.cos(a),math.sin(a); tube([(.7*c,.7*s,1.1),(.92*c,.92*s,.95),(1.02*c,1.02*s,.4),(1.05*c,1.05*s,-.14)],[.07,.06,.05,.075],eau_(1),b); ecume_(b,1.06*c,1.06*s,-.12,.1)
    return r
def palissade():
    r=base('p'); b=r.body; R.seed(18); n=6
    for i in range(n):
        x=(i-(n-1)/2)*.335; h=R.uniform(1.75,2.2); a=R.uniform(-3,3)
        lathe([(.165,0),(.175,h*.5),(.155,h-.36),(.0005,h)],mat(R.choice([WOOD,'#5a3d26','#4a3322']),.9),b,seg=12,loc=(x,R.uniform(-.04,.04),0),rot=(R.uniform(-3,3),a,0),wob=.03,smooth=False)
    for z in(.6,1.35): box((0,-.17,z),(2.06,.09,.16),mat('#4a3322',.9),b,rot=(0,R.uniform(-2,2),0),bevel=.025,wob=.03)
    for i in(1,4):
        for z in(.6,1.35): torus(((i-2.5)*.335,-.08,z),.2,.028,mat('#c8b48a',.95),b,rot=(0,0,0),scale=(1,1,1.6))
    return r
def tas_d_or():
    r=base('t'); b=r.body; R.seed(21); g=mat(GOLD,.4); lathe([(1.15,0),(.95,.14),(.55,.42),(.2,.6),(.0005,.64)],g,b,wob=.12)
    for i in range(34):
        a=R.uniform(0,6.28); d=R.uniform(.2,1.35); z=max(.03,.62*(1-(d/1.15)**1.4)+.02); cyl((d*math.cos(a),d*math.sin(a),z),.085,.085,.03,g,b,rot=(R.uniform(-40,40),R.uniform(-40,40),0),seg=10,bevel=0,smooth=False)
    cyl((.35,-.42,.42),.1,.16,.24,g,b,rot=(25,20,0)); skull(b,bone(),(-.45,-.4,.45),(-10,8,-20),.6,10); sph((.1,-.62,.36),(.1,.1,.12),mat('#d02a3c',.3,emit=.4),b,seg=8); sph((-.1,.1,.66),(.09,.09,.11),mat('#2ac0a0',.3,emit=.4),b,seg=8); return r
def tombe():
    r=base('t'); b=r.body; box((0,0,.3),(1.05,2.0,.6),mat(SC[1],.9),b,bevel=.06,wob=.04); box((0,0,.06),(1.25,2.2,.14),mat(SC[3],.9),b,bevel=.04,wob=.03); box((.1,.05,.68),(1.15,2.1,.18),mat(SC[2],.9),b,rot=(0,0,7),bevel=.06,wob=.04)
    skull(b,mat(SC[0],.9),(.12,.6,.86),(-70,0,7),.6); box((.12,-.2,.8),(.12,1.,.1),mat(SC[0],.9),b,rot=(0,0,7),bevel=.03); box((.14,.02,.8),(.5,.12,.1),mat(SC[0],.9),b,rot=(0,0,7),bevel=.03); return r
def enclume():
    r=base('e'); b=r.body; cyl((0,0,0),.42,.38,.5,wood(),b,wob=.04); box((0,0,.58),(.5,.34,.16),diron(),b,bevel=.04); box((0,0,.72),(.3,.24,.16),diron(),b,bevel=.04); box((.05,0,.88),(.85,.36,.2),diron(),b,bevel=.05); lathe([(.15,0),(.11,.2),(.0005,.42)],diron(),b,loc=(-.36,0,.88),rot=(0,-90,0),seg=14)
    box((.16,-.02,1.0),(.42,.1,.05),mat('#ff5a14',emit=1.1),b,rot=(0,0,20),bevel=.01); tube([(.25,.12,1.02),(.55,.3,1.05)],.03,wood(),b); box((.24,.11,1.05),(.14,.22,.13),diron(),b,rot=(0,0,30),bevel=.02); return r
def pave(i):
    """Le sol du menu principal : dalle de 0,96 x 0,66 m, bords ronds, assez de sommets dessus pour porter les taches"""
    import bmesh
    r=base('p'); o=box((0,0,-.1),(.96,.66,.2),mat(SC[i],.9),r.body,bevel=.045,wob=.03); m=bmesh.new(); m.from_mesh(o.data)
    m.faces.ensure_lookup_table(); bmesh.ops.delete(m,geom=[f for f in m.faces if f.normal.z<-.5],context='FACES')
    top=[f for f in m.faces if f.normal.z>.5][0]; bmesh.ops.inset_region(m,faces=[top],thickness=.075)
    for ax,n in((0,8),(1,5)):
        w=(.96,.66)[ax]-.106
        for k in range(1,n):
            c=Vector((0,0,.1)); c[ax]=-w/2+w*k/n; q=Vector((0,0,0)); q[ax]=1
            g=[f for f in m.faces if all(v.co.z>.09 and abs(v.co.x)<.435 and abs(v.co.y)<.285 for v in f.verts)]
            bmesh.ops.bisect_plane(m,geom=g+list({e for f in g for e in f.edges})+list({v for f in g for v in f.verts}),plane_co=c,plane_no=q)
    m.to_mesh(o.data); m.free()
    for p in o.data.polygons: p.use_smooth=True
    return r
def tapis():
    r=base('t'); b=r.body; R.seed(25); box((0,0,.005),(2.0,3.2,.05),mat('#6e1f28',.95),b,bevel=.015,wob=.03,sub=1); box((0,0,.014),(1.7,2.9,.05),mat('#b8883a',.95),b,bevel=.01,wob=.03,sub=1); box((0,0,.022),(1.55,2.75,.05),mat('#7c2630',.95),b,bevel=.01,wob=.03,sub=1)
    for k in(-1,0,1): box((0,k*.85,.03),(.5,.5,.05),mat('#b8883a',.95),b,rot=(0,0,45),bevel=.01)
    for q in(-1,1):
        for i in range(9): tube([((i-4)*.23,q*1.58,.02),((i-4)*.23+R.uniform(-.04,.04),q*1.74,.015)],.022,mat('#c8b48a',.95),b)
    return r
def bombe_puante():
    """Projectile de Micacaël : petit tas en boule, mèche de vapeur toxique"""
    r=base('b'); b=r.body; tas(b,mat(CACA,.4),.16,.05,-.2,.24,2.2,.13,.07,wob=.02)
    for x,y,z,s in((.2,-.12,-.02,.055),(-.2,-.1,.02,.045),(.02,-.25,-.08,.05),(-.05,.24,-.02,.05),(.1,-.12,.18,.035)): sph((x,y,z),(s,s,s),mat(SLIME,emit=1.2),b,seg=12)
    return r
def pot_chocolat():
    """Projectile de Micacaël, le bon : pot de pâte à tartiner qui déborde (étiquette inventée, une noisette)"""
    r=base('p'); b=r.body; ch=mat('#4a2310',.25); lathe([(.0005,-.25),(.19,-.25),(.23,-.2),(.23,.1),(.2,.17),(.0005,.17)],ch,b,wob=.01)
    lathe([(.0005,.16),(.21,.16),(.22,.2),(.0005,.24)],ch,b,wob=.03); shell([(.237,-.15),(.237,.06)],mat('#f2e6c4',.8),b,th=.02)
    sph((0,-.25,-.04),(.075,.03,.08),mat('#c98a3c',.5),b,seg=14); sph((0,-.265,.025),(.05,.025,.025),mat('#7a4a1e',.6),b,seg=12)
    for a,l in((.6,.16),(2.4,.22),(4.4,.18)): tube([(.19*math.cos(a),.19*math.sin(a),.2),(.25*math.cos(a),.25*math.sin(a),.12),(.255*math.cos(a),.255*math.sin(a),.15-l)],[.045,.035,.045],ch,b)
    tube([(.05,.02,.2),(.12,.06,.36),(.16,.08,.46)],[.02,.018,.035],mat('#e8c25a',.3,.6),b); return r
def marche():
    """Une pierre de marche : 1 m de large, 0,8 m de profondeur, le dessus à z = 0. ArcMapCore l'étire jusqu'au sol"""
    r=base('m'); R.seed(31); box((0,0,-.15),(.97,.78,.3),mat(SC[2],.9),r.body,bevel=.045,wob=.035,sub=1); return r
def herse():
    """Grille entre deux salles : des pieux de fer qui s'enfoncent dans le sol, et un cadenas qui n'a pas l'air rassuré"""
    r=base('h'); b=r.body; R.seed(33); i_=diron()
    for k in range(9):
        x=(k-4)*.47; h=1.42+(.1 if k%2 else 0)+R.uniform(-.03,.03); tube([(x,0,-.1),(x+R.uniform(-.015,.015),0,h*.5),(x,0,h-.2)],.045,i_,b); lathe([(.075,0),(.085,.05),(.0005,.3)],i_,b,seg=8,loc=(x,0,h-.24),smooth=False)
    for z in(.35,.98): box((0,0,z),(4.15,.09,.11),i_,b,bevel=.02,wob=.015)
    g=mat(GOLD,.45); box((0,-.13,.68),(.42,.16,.36),g,b,bevel=.05); tube([(-.12,-.1,.84),(-.12,-.1,1.),(0,-.1,1.08),(.12,-.1,1.),(.12,-.1,.84)],.03,i_,b)
    _y=mat('#f4efe0',.5)
    for q in(-1,1): sph((q*.09,-.22,.73),(.055,.03,.06),_y,b,seg=12); sph((q*.09+.015,-.25,.72),(.022,.015,.026),void(),b,seg=8)
    tube([(-.06,-.22,.6),(0,-.225,.625),(.06,-.22,.6)],.012,void(),b); return r
DECOR={'dalle_1':lambda:dalle(0),'dalle_2':lambda:dalle(1),'dalle_3':lambda:dalle(2),'pilier':pilier,'pilier_casse':pilier_casse,'brasero':brasero,'crane':crane,'tas_de_cranes':tas_de_cranes,'os':os_,'champignons':champignons,'bougies':bougies,'caisse':caisse,'pot':pot,'mur':mur,'planche':planche,'banniere':banniere,
 'mur_fenetre':mur_fenetre,'porte':porte,'tableau_1':tableau_1,'tableau_2':tableau_2,'tableau_3':tableau_3,'arche':arche,'bouche':bouche,'grille_eau':grille_eau,'fontaine':fontaine,'palissade':palissade,'tas_d_or':tas_d_or,'tombe':tombe,'enclume':enclume,'tapis':tapis,
 'pave_1':lambda:pave(0),'pave_2':lambda:pave(1),'pave_3':lambda:pave(2),'pave_4':lambda:pave(3),'bombe_puante':bombe_puante,'pot_chocolat':pot_chocolat,'marche':marche,'herse':herse}
BUDD={'dalle_1':300,'dalle_2':1100,'dalle_3':400,'pilier':1500,'pilier_casse':1500,'brasero':1800,'crane':1200,'tas_de_cranes':3000,'os':250,'champignons':1500,'bougies':900,'caisse':900,'pot':700,'mur':1500,'planche':200,'banniere':1400,
 'mur_fenetre':1900,'porte':1800,'tableau_1':1300,'tableau_2':1000,'tableau_3':1500,'arche':2200,'bouche':1700,'grille_eau':2000,'fontaine':3800,'palissade':1300,'tas_d_or':2200,'tombe':1300,'enclume':1200,'tapis':900,'pave_1':420,'pave_2':420,'pave_3':420,'pave_4':420,'bombe_puante':1200,'pot_chocolat':1500,'marche':300,'herse':1800}
from meubles import MEUBLES,BUDGETS
DECOR.update(MEUBLES); BUDD.update(BUDGETS)
if __name__=='__main__':
    from export_ue import *
    import export_ue as X
    for n,f in DECOR.items():
        if len(sys.argv)>1 and n not in sys.argv[1].split(','): continue  # noms choisis seulement
        X.TACHE,X.GRAINE=(2.6,7.*int(n[-1])) if n.startswith('pave') else (5.5,0.)
        e=export(n,f,None,BUDD[n],'decor'); json.dump(e,open(f'/home/user/art/man_z_{n}.json','w')); print('OK',n,e['triangles_affiches'],e['hauteur_totale_m'])
