"""Les caves de la ville : la trappe (volet, trou) et l'échelle. Mètres, comme village.py : l'avant regarde vers -Y.
Le volet fermé se confond avec le parquet : mêmes lattes, mêmes couleurs. Son origine est la charnière, au fond ; il s'étend vers -Y.
Export : python3 cave.py [nom1,nom2]"""
from village import *
L_,P_=1.12,1.16  # largeur, profondeur
def volet():
    r=base('volet'); b=r.body; n=4; w=P_/n
    for j in range(n): pl(b,(0,-w*(j+.5),-.012),(L_,w*.97,.045),teinte(PLANCHES[(j+1)%5],.78),n=3,wob=.006)
    # dessous : deux traverses, qu'on ne voit qu'ouvert
    [pl(b,(s*.34,-P_/2,-.05),(.12,P_*.86,.04),teinte(PLANCHES[2],.62),n=1) for s in(-1,1)]
    return r
def trou():
    """le cadre et le noir en dessous ; à montrer seulement quand le volet se lève"""
    r=base('trou'); b=r.body; box((0,-P_/2,.004),(L_-.06,P_-.06,.012),mat('#0c0709',.95),b,bevel=0)
    for s in(-1,1): pl(b,(s*(L_/2-.02),-P_/2,.012),(.07,P_,.035),teinte(PLANCHES[3],.6),n=1)
    for y in(-.02,-P_+.02): pl(b,(0,y,.012),(L_,.07,.035),teinte(PLANCHES[3],.6),n=1)
    # les deux premiers barreaux, dans le noir
    [tube([(-.3,-P_/2+y,.02),(.3,-P_/2+y,.02)],.035,mat('#6d4a33',.9),b,res=1) for y in(-.16,.2)]; return r
def anneau():
    """l'anneau de fer du volet : une fois la trappe découverte, on la retrouve"""
    r=base('anneau'); b=r.body; torus((0,0,.02),.085,.016,fonte(),b); box((0,.085,.02),(.07,.05,.03),fonte(),b,bevel=.008); return r
def echelle():
    """dans la cave : elle monte jusqu'au cadre de la trappe, porté par deux poteaux contre le mur du fond"""
    r=base('echelle'); b=r.body; H=3.45
    for s in(-1,1): tube([(s*.33,-.22,-.02),(s*.29,.02,H)],.055,wood(),b,res=2)
    for i in range(10): z=.3+.33*i; y=-.22+.24*z/H; tube([(-.33,y,z),(.33,y,z+.01)],.04,mat(PLANCHES[(i*2)%5],.88,scale=3),b,res=1)
    for s in(-1,1): tube([(s*.62,.52,0),(s*.62,.52,H)],.08,wood(),b,res=2); pl(b,(s*.62,0,H),(.14,1.3,.14),PLANCHES[1],n=1); tube([(s*.62,.5,H-.55),(s*.62,.05,H-.08)],.05,wood(),b,res=1)
    for y in(-.62,.58): pl(b,(0,y,H+.02),(1.4,.14,.13),PLANCHES[2],n=1)
    return r
OBJ={'cave_volet':(volet,420),'cave_trou':(trou,320),'cave_anneau':(anneau,260),'cave_echelle':(echelle,1100)}
if __name__=='__main__':
    import sys,json,export_ue as X
    X.TACHE=3.; choix=sys.argv[1].split(',') if len(sys.argv)>1 else list(OBJ)
    for n in choix:
        f,bud=OBJ[n]; q.seed(sum(map(ord,n))*7); X.MARBRURE=1.
        e=X.export(n,droit(f),None,bud,'decor'); json.dump(e,open(f'/home/user/art/man_z_{n}.json','w')); print('OK',n,e['triangles_affiches'],e['hauteur_totale_m'],len(e['objets']),flush=True)
