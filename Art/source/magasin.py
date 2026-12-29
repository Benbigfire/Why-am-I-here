"""Le magasin entre les étages : le marchand escargot (sa maison est sa boutique) et l'étal qui porte une relique.
   python magasin.py            exporte marchand.glb et etal.glb, et les ajoute à manifest.json
   python magasin.py image.png  rend une image du magasin entier, vu comme dans le jeu"""
import sys,os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from chars import *
PEAU='#a08c62'
def lanterne(p,loc,s=1.,col='#ffb040'):
    e=empty('lanterne',p,loc,(0,0,0),s); torus((0,0,0),.05,.012,diron(),e,rot=(90,0,0)); cyl((0,0,-.1),.1,.04,.06,diron(),e); sph((0,0,-.2),(.08,.08,.1),mat(col,emit=1.25),e,seg=14); cyl((0,0,-.33),.09,.09,.04,diron(),e)
    for a in range(4): t=a*math.pi/2+.78; tube([(.085*math.cos(t),.085*math.sin(t),-.32),(.085*math.cos(t),.085*math.sin(t),-.08)],.011,diron(),e,res=2)
    plight((0,-.12,-.2),col,8,.05,e); return e
def piece(p,loc,rot=(0,0,0),s=.09): cyl(loc,s,s,s*.32,mat(GOLD,.35),p,rot=rot,seg=14,bevel=.006)
def coquille(b,loc,rot,R0,c1,c2):
    """spirale vue de face : chaque tour est plus petit et plus en avant, un ruban doré suit l'enroulement"""
    c=empty('coq',b,loc,rot); m=mat(c1,.55,scale=2.5); m2=mat(c2,.6); pts=[];rad=[]
    for i in range(52):
        a=i*.33; q=R0*math.exp(-.118*a); pts.append((q*.66*math.cos(a+2.2),-.62*(1-q/R0),-q*.66*math.sin(a+2.2))); rad.append(max(.03,q*.36))
    tube(pts,rad,m,c,res=6,wob=.025); cr=[]
    for (x,y,z),t in zip(pts,rad): d=math.hypot(x,z) or 1; cr.append((x*(1+.25*t/d),y-t*.96,z*(1+.25*t/d)))
    tube(cr,[max(.012,t*.17) for t in rad],m2,c,res=3); sph((0,.12,0),(R0*.93,.5,R0*.93),m,c); return c
def marchand(loc=(0,0,0),yaw=0,scale=1.):
    r=rig('marchand',loc,yaw,scale); b=r.body; pk=mat(PEAU,.5,scale=3.); pk2=mat('#75653f',.6); go=mat(GOLD,.5); G=mat('#ffd98a',emit=2.6)
    # pied, bord festonné, cou
    lathe([(.0005,0),(.8,0),(1.,.12),(.92,.35),(.6,.6),(.0005,.7)],pk,b,scale=(.66,1.12,.5),loc=(0,.02,0),wob=.03)
    for i in range(15): a=math.radians(178+i*13.2); sph((.64*math.cos(a),.02+1.08*math.sin(a),.05),(.115,.115,.07),pk2,b,seg=12)
    tube([(0,-.5,.3),(0,-.78,.55),(0,-.78,.95)],[.42,.35,.25],pk,b,wob=.02)
    # la maison : coquille, cheminée tordue, potences, sacoches et enseigne à la pièce
    coquille(b,(0,.55,1.3),(-38,0,0),1.08,'#8a4a55','#d8a868')
    fer=mat('#5c6468',.9); tube([(.42,.95,1.75),(.56,1.0,2.12),(.62,.98,2.42)],[.15,.12,.12],fer,b,wob=.02); torus((.62,.98,2.42),.125,.045,fer,b,rot=(0,8,0)); sph((.62,.98,2.42),(.1,.1,.03),void(),b,seg=12)
    for q in(-1,1): tube([(q*.72,.1,.9),(q*1.1,-.1,1.75),(q*1.12,-.42,1.85)],[.045,.04,.03],wood(),b)
    lanterne(b,(1.12,-.45,1.82),1.45)
    e=empty('ens',b,(-1.12,-.46,1.5),(-14,0,0)); box((0,0,0),(.52,.08,.42),mat(WOOD,.8),e,bevel=.04,wob=.02); piece(e,(0,-.05,0),(90,0,0),.15)
    for x in(-.18,.18): tube([(x,0,.2),(x*.5,.02,.33)],.013,diron(),e)
    for q,cc in((-1,'#7c2630'),(1,'#39506b')):
        lathe([(.0005,-1),(.8,-.9),(1.,-.4),(.9,.3),(.5,.75),(.6,1.),(.0005,.95)],mat(cc,.9),b,loc=(q*.98,.25,.62),scale=(.27,.33,.36),wob=.03); torus((q*.98,.25,.88),.16,.03,go,b)
    # tête dans la capuche, yeux au bout des cornes
    h=empty('head',b,(0,-.84,1.12)); r['head']=h
    lathe([(.0005,-.8),(.5,-.8),(.86,-.55),(1.,-.05),(.95,.4),(.68,.8),(.0005,1.02)],mat('#5a3b6e',.9),h,scale=(.43,.39,.38),wob=.025)
    sph((0,-.15,-.03),(.33,.27,.265),void(),h); torus((0,-.35,-.03),.245,.045,go,h,rot=(97,0,0),scale=(1.15,1,1))
    for q in(-1,1):
        y=.73+.06*q; tube([(q*.15,-.03,.3),(q*.26,-.08,.52),(q*.3,-.16,y-.07)],[.07,.05,.045],pk,h)
        sph((q*.3,-.18,y),(.115,.115,.115),mat('#ffe9a8',emit=.8),h,seg=18); sph((q*.29,-.275,y+.03),(.045,.025,.06),void(),h,seg=10); sph((q*.3,-.165,y+.05),(.128,.128,.095),pk,h,rot=(30,q*8,0),seg=16)
    faces(r,h,(0,-.15,-.03,.33,.27,.265),glow=G,dx=.115,z=.005,rx=.052,rz=.075,mz=-.135,mw=.1,mcol=G,bcol=go,bz=.11,bl=.06,bt=.022)
    for q,k in((-1,'handL'),(1,'handR')):
        e=empty(k,b,(q*.62,-1.0,.62)); r[k]=e; sph((0,0,0),(.13,.13,.12),pk,e,wob=.01); tube([(0,0,0),(-q*.14,.2,.05),(-q*.3,.38,.02)],[.085,.08,.09],pk,e)
    for i in range(4): piece(r.handR,(R.uniform(-.015,.015),-.03,.11+i*.036),(R.uniform(-6,6),R.uniform(-6,6),0),.105)
    return r
def etal(loc=(0,0,0),yaw=0,scale=1.):
    """tonneau trapu, coussin à pompons : la relique flotte au-dessus"""
    r=rig('etal',loc,yaw,scale); b=r.body; w=mat('#7a4a2a',.85); w2=mat('#5f3820',.85); go=mat(GOLD,.4)
    lathe([(.0005,0),(.8,0),(.98,.5),(.86,1.),(.0005,1.)],w2,b,scale=(.31,.31,.5),wob=.01)
    for i in range(10): a=i*math.pi/5; tube([(.255*math.cos(a),.255*math.sin(a),.02),(.31*math.cos(a),.31*math.sin(a),.25),(.275*math.cos(a),.275*math.sin(a),.5)],[.075,.09,.075],[w,w2][i%2],b,res=3,wob=.01)
    for z,s in((.1,.335),(.4,.35)): torus((0,0,z),s,.028,go,b)
    lathe([(.0005,-1),(.7,-.8),(1.,0),(.7,.75),(.0005,.45)],mat('#7c2630',.95),b,loc=(0,0,.585),scale=(.36,.36,.1),wob=.02); torus((0,0,.585),.35,.022,go,b)
    for i in range(4): a=math.pi/4+i*math.pi/2; sph((.37*math.cos(a),.37*math.sin(a),.56),(.055,.055,.065),go,b,seg=12)
    return r
def image(out,w=1300):
    reset(); fl=mat('#4c5557',.9,scale=2.); R.seed(3)
    for i in range(-6,7):
        for j in range(-7,6): box((i*.98+(j%2)*.4,j*.68,-.1+R.uniform(-.02,.01)),(.96,.66,.2),fl,rot=(0,0,R.uniform(-1.5,1.5)),bevel=.04,wob=.02)
    r=marchand((0,1.75,0)); r.head.rotation_euler[0]-=math.radians(16)
    for i in range(4): s=i-1.5; etal((s*1.8,.95-.7*(s*s-.25),0))
    guerrier((-1.1,-1.9,0),150,1.18); mage((1.5,-1.7,0),205,1.18)
    area((-3,-6,5),(0,0,.8),'#ffd9b0',420,3); area((-3,4,4),(0,0,1),'#6a9bd0',400,3); area((4,3,3),(0,0,1),'#ff9a50',260,2.5)
    p=math.radians(56); camera((0,.2-9.5*math.cos(p),.6+9.5*math.sin(p)),(0,.2,.6),fov=52); render(out,w,int(w*.62),18,amb='#1c3345',ambs=.35,expo=.2)
if __name__=='__main__':
    if len(sys.argv)>1: image(sys.argv[1])
    else:
        import json; from export_ue import export,OUT
        n=[export('marchand',marchand,None,14500,'personnages'),export('etal',etal,None,2600,'decor')]
        p=OUT+'manifest.json'; m=json.load(open(p)); neuf={x['fichier']:x for x in n}
        m['fichiers']=[neuf.pop(x['fichier'],x) for x in m['fichiers']]+list(neuf.values()); json.dump(m,open(p,'w'),ensure_ascii=False,indent=1)
        for x in n: print(x['fichier'],x['triangles_affiches'],x['hauteur_totale_m'],[(o['nom'],o['parent'],o['pivot_parent_m']) for o in x['objets']])
