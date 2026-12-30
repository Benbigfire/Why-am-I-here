"""Modèles de l'entremonde (passage entre la tour et le désert). python3 Art/source/entremonde.py [noms]   écrit Art/personnages/neutre.glb et Art/decor/entre_*.glb, puis le manifeste.
neutre : le héros « à nu », une ébauche de pâte sans vêtement ni arme, mêmes articulations que le guerrier pour reprendre ses gestes.
entre_vague : un rouleau de 12 m qui se répète bout à bout, blanc, teinté par le jeu. entre_ile : le plateau, dessus à la hauteur 0. entre_trou : ce qu'on devine du dispositif, vu d'en dessous."""
import os,sys,math,json; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from chars import *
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
TOUT={'neutre':(neutre,1.85,6500,'personnages'),'entre_vague':(vague,None,300,'decor'),'entre_ile':(ile,None,3200,'decor'),'entre_trou':(trou,None,5200,'decor')}
if __name__=='__main__':
    os.environ.setdefault('ARC_ART',os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)),'..'))+'/')
    import export_ue as X
    X.HEAD['neutre']=1.37; X.MARBRURE=0.; neuf={}
    for n in sys.argv[1].split(',') if len(sys.argv)>1 else TOUT:
        fn,h,t,d=TOUT[n]; e=X.export(n,fn,h,t,d); neuf[e['fichier']]=e; print('OK',n,e['triangles_affiches'],e['hauteur_totale_m'])
    p=X.OUT+'manifest.json'; m=json.load(open(p,encoding='utf-8')); m['fichiers']=[neuf.pop(x['fichier'],x) for x in m['fichiers']]+list(neuf.values()); json.dump(m,open(p,'w',encoding='utf-8'),ensure_ascii=False,indent=1)
