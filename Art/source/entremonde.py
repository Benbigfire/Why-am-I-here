"""Modèles de l'entremonde (passage entre la tour et le désert). python3 Art/source/entremonde.py [noms]   écrit Art/personnages/neutre.glb et Art/decor/entre_*.glb, puis le manifeste.
neutre : le héros « à nu », une ébauche de pâte sans vêtement ni arme, mêmes articulations que le guerrier pour reprendre ses gestes.
entre_vague : un rouleau de 12 m qui se répète bout à bout, blanc, teinté par le jeu. entre_ile : le plateau, dessus à la hauteur 0. entre_trou : ce qu'on devine du dispositif, vu d'en dessous.
entre_pot : le pot lui-même, déjà penché, 22 m de haut, aperçu dans les nuages à l'arrivée au désert. Forme, couleurs et nom inventés ; étiquette à moitié effacée (Benjamin, 30 décembre)."""
import os,sys,math,json; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from chars import *
import bmesh
from faces import faces,disc
CREME='#e8d2b0'; VAGUES=['#e8488a','#e8622a','#efbd2e','#4db86a','#22a9b8','#3f7fd0','#7a4fc0']
def base(n): return rig(n,(0,0,0),0)
def neutre():
    r=rig('neutre',(0,0,0),0); b=r.body; C=mat(CREME,.9)
    for q,k in((-1,'footL'),(1,'footR')):
        f=empty(k,r.root,(q*.15,-.03,0)); r[k]=f; lathe([(.0005,0),(.8,.0),(1.,.18),(.92,.55),(.6,.95),(.0005,1.05)],C,f,seg=18,scale=(.13,.17,.17),loc=(0,-.02,0))
    lathe([(.0005,.1),(.17,.11),(.245,.2),(.265,.33),(.235,.47),(.165,.58),(.12,.66),(.0005,.68)],C,b,seg=26)   # un torse lisse, sans rien
    h=empty('head',b,(0,0,.98)); r['head']=h
    lathe([(.0005,-.36),(.2,-.345),(.31,-.24),(.36,-.05),(.35,.12),(.27,.27),(.14,.345),(.0005,.36)],C,h,seg=30)
    tube([(.0,.03,.33),(.02,.05,.42),(.08,.07,.47)],[.075,.05,.012],C,h,res=5)                                  # la pointe où l'on a pincé la pâte
    n=mat('#3a2a26',.9); faces(r,h,(0,0,0,.36,.36,.36),glow=n,dx=.115,z=.0,rx=.04,rz=.062,mz=-.145,mw=.075,mcol=n,bcol=n,bz=.115,bl=.05,bt=.014)
    hands(r,C,(-.44,-.16,.42),(.46,-.14,.42),.105)
    return r
def vague():
    r=base('v'); n,k=20,7; v,f=[],[]
    for i in range(n+1):
        u=i/n; y=1.05*math.sin(2*math.pi*u)+.3*math.sin(4*math.pi*u+1); R=2.1+.24*math.sin(2*math.pi*u+2)
        for j in range(k+1): a=math.radians(-28+236*j/k); v.append((12*u-6,y+R*math.cos(a),R*math.sin(a)*.92))
    for i in range(n):
        for j in range(k): p=i*(k+1)+j; f.append((p,p+k+1,p+k+2,p+1))
    link(mesh(v,f),mat('#ffffff',.9),r.body); return r
def ile():
    r=base('i'); C=mat('#5b4aa8',.9); D2=mat('#7a67c8',.9); n=48; v,f=[],[]; P=[(0,0),(3.5,0),(6.1,0),(6.7,-.12),(7.2,-.55),(7.4,-1.2),(7.,-2.),(6.,-2.8),(4.,-3.4)]
    for q,z in P[1:]:
        for i in range(n): a=2*math.pi*i/n; w=1+(.045*math.sin(3*a+1)+.03*math.sin(5*a))*(q>6); v.append((q*w*math.cos(a),q*w*math.sin(a),z))
    v.append((0,0,0)); m=len(P)-1
    for i in range(n): f.append((len(v)-1,i,(i+1)%n)); 
    for j in range(m-1):
        for i in range(n): f.append((j*n+i,(j+1)*n+i,(j+1)*n+(i+1)%n,j*n+(i+1)%n))
    link(mesh(v,f),C,r.body)
    pts=[]; T=4.1; q=140                                                                                         # un long colombin enroulé, presque plat : on marche dessus
    for i in range(q+1): a=2*math.pi*T*i/q; d=.3+1.3*a/(2*math.pi); pts.append((d*math.cos(a),d*math.sin(a)))
    v,f=[],[]; L=[(-.3,-.03),(-.2,.045),(0,.07),(.2,.045),(.3,-.03)]
    for i,(x,y) in enumerate(pts):
        a=math.atan2(y,x); e=min(1,(i+1)/14,(q-i+1)/14)
        for w,z in L: v.append((x+w*e*math.cos(a),y+w*e*math.sin(a),z*max(e,.2) if z>0 else z))
    for i in range(q):
        for j in range(4): p=i*5+j; f.append((p,p+1,p+6,p+5))
    link(mesh(v,f),D2,r.body); return r
def trou():
    r=base('t'); b=r.body
    torus((0,0,.0),9.7,1.15,mat('#f3e3c3',.9),b)                                                                 # le bord
    for i,c in enumerate((4,2,0,5,3,1,6)): torus((0,0,1.5+2.1*i),9.6-.62*i,1.25,mat(VAGUES[c],.9),b)             # les mêmes couleurs que les vagues : c'est de là qu'elles viennent
    g=mat('#fff3d0',emit=.8); v=[(0,0,15.6)]+[(6.4*math.cos(2*math.pi*i/24),6.4*math.sin(2*math.pi*i/24),15.6) for i in range(24)]
    link(mesh(v,[(0,1+(i+1)%24,1+i) for i in range(24)]),g,b); return r
maille=mesh
NOM,GARDE='JOE PATO',(1,2,4,5,6)   # le nom sur l'étiquette, à confirmer par Benjamin ; GARDE : les lettres encore bien lisibles
def pot():
    # construit en miroir (X inversé, faces retournées) : l'export remet à l'endroit, et l'étiquette se lit
    mesh=lambda v,f: maille([(-p[0],p[1],p[2]) for p in v],[tuple(reversed(q)) for q in f])
    r=base('p'); b=r.body; R=Matrix.Rotation(math.radians(4),3,'Z')@Matrix.Rotation(math.radians(-13),3,'Y')@Matrix.Rotation(math.radians(24),3,'X'); E=11.
    V=mat('#2f8f8a',.6); O=mat('#e07a3f',.6); P=mat('#f3e4c4',.9); Q=mat('#6a4fb0',.8); N=mat('#23304f',.9)
    def rev(L,m,cotes,dz=0,n=60):
        v=[]; f=[]
        for q,z,k in L:
            for j in range(n): a=2*math.pi*j/n; w=q*(1+cotes*k*abs(math.cos(5*a))); v.append(R@Vector((w*math.cos(a),w*math.sin(a),z+dz))*E)
        for i in range(len(L)-1):
            for j in range(n): f.append((i*n+j,i*n+(j+1)%n,(i+1)*n+(j+1)%n,(i+1)*n+j))
        link(mesh(v,f),m,b)
    rev([(.01,.02,0),(.78,0,1),(.92,.08,1),(1.04,.3,1),(1.12,.42,.15),(1.16,.7,0),(1.16,1.0,0),(1.12,1.26,.15),(1.02,1.42,1),(.9,1.56,1),(.9,1.7,0)],V,.07)
    rev([(1.0,-.2,0),(1.04,-.16,1),(1.02,0,1),(.9,.06,1),(.34,.1,0),(.24,.14,0),(.26,.24,0),(.2,.3,0),(.01,.3,0)],O,.09,1.78)
    H=lambda x,z,d=1.185: tuple(R@Vector((d*math.sin(x),-d*math.cos(x),z))*E)   # sur l'étiquette : x en radians, z en hauteur
    def plaque(x0,x1,z0,z1,m,d,n=36):
        v=[H(x0+(x1-x0)*i/n,z,d) for z in (z0,z1) for i in range(n+1)]; link(mesh(v,[(i,i+1,n+2+i,n+1+i) for i in range(n)]),m,b)
    A=math.radians(54); plaque(-A,A,.5,1.22,P,1.178)
    for z,m in((.52,O),(.57,Q),(1.12,Q),(1.17,O)): plaque(-A,A,z,z+.026,m,1.184)
    c=bpy.data.curves.new('nom','FONT'); c.font=bpy.data.fonts.load('/usr/share/fonts/truetype/dejavu/DejaVuSerif-Bold.ttf'); c.resolution_u=3; pos=[]; x=0.
    lettres=[]
    for i,l in enumerate(NOM):
        if l==' ': x+=.28; continue
        c.body=l; o=bpy.data.objects.new('l',c); bpy.context.collection.objects.link(o); bpy.context.view_layer.update(); me=bpy.data.meshes.new_from_object(o.evaluated_get(bpy.context.evaluated_depsgraph_get())); bpy.data.objects.remove(o)
        w=max(v.co.x for v in me.vertices); lettres.append((i,x,me)); x+=w+.07
    k=2*A*.86/x
    import random; g=random.Random(5)
    for i,x0,me in lettres:
        bm=bmesh.new(); bm.from_mesh(me); bmesh.ops.triangulate(bm,faces=bm.faces)
        bmesh.ops.subdivide_edges(bm,edges=[e for e in bm.edges if e.calc_length()>.2],cuts=2); bmesh.ops.triangulate(bm,faces=bm.faces)
        v=[((x0+q.co.x)*k-A*.86,.86+(q.co.y-.36)*k*1.16) for q in bm.verts]; bm.verts.index_update(); F=[tuple(q.index for q in f.verts) for f in bm.faces]
        if i not in GARDE:   # usée : il n'en reste que des éclats
            F=[f for f in F if math.sin(9*sum(v[j][0] for j in f)+7*sum(v[j][1] for j in f)+i)>.45]
        if F: link(mesh([H(a,z,1.19) for a,z in v],F),N,b)
        bm.free()
    for j in range(16):   # l'usure : des taches de papier nu
        x,z,q=g.uniform(-A,A),g.choice((.53,.58,1.13,1.18,.7,1.02)),g.uniform(.02,.055); n=12
        link(mesh([H(x,z,1.194)]+[H(x+q*math.cos(2*math.pi*t/n)*(1+.3*math.sin(3*t)),z+q*.6*math.sin(2*math.pi*t/n),1.194) for t in range(n)],[(0,1+t,1+(t+1)%n) for t in range(n)]),mat('#e2d2b0',.9),b)
    return r
TOUT={'neutre':(neutre,1.85,6500,'personnages'),'entre_vague':(vague,None,300,'decor'),'entre_ile':(ile,None,3200,'decor'),'entre_trou':(trou,None,5200,'decor'),'entre_pot':(pot,None,9000,'decor')}
if __name__=='__main__':
    os.environ.setdefault('ARC_ART',os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)),'..'))+'/')
    import export_ue as X
    X.HEAD['neutre']=1.37; X.MARBRURE=0.; neuf={}
    for n in sys.argv[1].split(',') if len(sys.argv)>1 else TOUT:
        fn,h,t,d=TOUT[n]; e=X.export(n,fn,h,t,d); neuf[e['fichier']]=e; print('OK',n,e['triangles_affiches'],e['hauteur_totale_m'])
    p=X.OUT+'manifest.json'; m=json.load(open(p,encoding='utf-8')); m['fichiers']=[neuf.pop(x['fichier'],x) for x in m['fichiers']]+list(neuf.values()); json.dump(m,open(p,'w',encoding='utf-8'),ensure_ascii=False,indent=1)
