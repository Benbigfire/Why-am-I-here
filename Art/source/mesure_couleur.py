"""Part de la couleur de la classe, vue à la caméra du jeu, sur les maillages exportés (sans lumière : couleur peinte seule).
Usage : python3 mesure_couleur.py [classes]   -> pour chaque palier : couleurs d'origine gardées (vers 80 % ou plus),
surface à la couleur de la classe, surface à la couleur du sort (20 % au plus)."""
import json,math,os,struct,sys
import numpy as np
A=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..'); TETE=1.22; LEVE=6.   # comme ArcModel.cpp
def lire(f):
    b=open(f,'rb').read(); n=struct.unpack('<I',b[12:16])[0]; g=json.loads(b[20:20+n]); q=b[28+n:]; ty={5126:np.float32,5123:np.uint16,5125:np.uint32}
    def ac(i): a=g['accessors'][i]; v=g['bufferViews'][a['bufferView']]; c={'SCALAR':1,'VEC2':2,'VEC3':3,'VEC4':4}[a['type']]; return np.frombuffer(q,ty[a['componentType']],a['count']*c,v['byteOffset']).reshape(-1,c)
    return {nd['name']:(ac(p['attributes']['POSITION']),ac(p['attributes']['COLOR_0'])/65535.,ac(p['indices']).reshape(-1,3)) for nd in g['nodes'] if 'mesh' in nd for p in [g['meshes'][nd['mesh']]['primitives'][0]]}
def lab(c):
    M=np.array([[.4124,.3576,.1805],[.2126,.7152,.0722],[.0193,.1192,.9505]]); x=(c[...,:3]@M.T)/np.array([.9505,1,1.089]); f=np.where(x>.008856,np.cbrt(np.maximum(x,1e-9)),7.787*x+16/116); return np.stack([116*f[...,1]-16,500*(f[...,0]-f[...,1]),200*(f[...,1]-f[...,2])],-1)
def image(P,taille=200,yaw=16.):
    """tampon de profondeur, projection à 56 degrés ; P : [(positions m, couleurs, triangles)]"""
    Z=np.full((taille,taille),-1e9); C=np.zeros((taille,taille,4)); e=math.radians(56); y=math.radians(yaw)
    for p,c,t in P:
        X,Y,H=p[:,0],-p[:,2],p[:,1]; X,Y=X*math.cos(y)-Y*math.sin(y),X*math.sin(y)+Y*math.cos(y); u=X; v=(H-1)*math.cos(e)+Y*math.sin(e); w=(H-1)*math.sin(e)-Y*math.cos(e); u=(u/3.6+.5)*taille; v=(.5-v/3.6)*taille
        for a,b,d in t:
            x0,x1=int(max(0,min(u[a],u[b],u[d]))),int(min(taille-1,max(u[a],u[b],u[d]))+1); y0,y1=int(max(0,min(v[a],v[b],v[d]))),int(min(taille-1,max(v[a],v[b],v[d]))+1)
            if x1<=x0 or y1<=y0: continue
            D=(v[b]-v[d])*(u[a]-u[d])+(u[d]-u[b])*(v[a]-v[d])
            if abs(D)<1e-9: continue
            gx,gy=np.meshgrid(np.arange(x0,x1)+.5,np.arange(y0,y1)+.5); l0=((v[b]-v[d])*(gx-u[d])+(u[d]-u[b])*(gy-v[d]))/D; l1=((v[d]-v[a])*(gx-u[d])+(u[a]-u[d])*(gy-v[d]))/D; l2=1-l0-l1; z=l0*w[a]+l1*w[b]+l2*w[d]
            S=Z[y0:y1,x0:x1]; m=(l0>=0)&(l1>=0)&(l2>=0)&(z>S); S[m]=z[m]; C[y0:y1,x0:x1][m]=(l0[...,None]*c[a]+l1[...,None]*c[b]+l2[...,None]*c[d])[m]
    return C[Z>-1e8]
def classe(c,L):
    """pixels de la couleur de la classe"""
    l,a,b=L[...,0],L[...,1],L[...,2]; h=np.degrees(np.arctan2(b,a))%360; s=np.hypot(a,b)
    return {'guerrier':(s>18)&((h<48)|(h>345)),'archer':(s>10)&(h>98)&(h<165),'mage':(s>14)&(h>278)&(h<335),'necromancien':(l<34)&(s<16),'clerc':((s<26)&(l>50)&(h>60)&(h<110))|((s<30)&(h>230)&(h<290)&(l<52)),'musicien':np.zeros_like(l,bool)}[c]
def pieces(c,e,G,T,a,b,k):
    piv={}; R=[]
    for o in e['objets']:
        n=o['nom']
        if n.startswith('visage_') and n!='visage_neutre': continue
        p,sc=piv.get(o['parent'],(np.zeros(3),1.)); q=np.array(o['pivot_parent_m']); q=np.array([q[0],q[2],-q[1]]); w=p+q*sc
        if n=='tete': sc*=TETE; w=w+np.array([0,LEVE/100,0])
        piv[n]=(w,sc); d=T.get(f"{n}_{a if n!='corps' else b}_{k}",G.get(n)) if k else G.get(n)
        if d is not None and n!='arme': R.append((d[0]*sc+w,d[1],d[2]))
    return R
if __name__=='__main__':
    M=json.load(open(A+'/manifest.json',encoding='utf-8'))['fichiers']
    for c in (sys.argv[1] if len(sys.argv)>1 else 'guerrier,mage,clerc,archer,necromancien,musicien').split(','):
        e=next(x for x in M if x['fichier']==f'personnages/{c}.glb'); G=lire(f'{A}/personnages/{c}.glb'); T=lire(f'{A}/parures/tenues_{c}.glb')
        if os.environ.get('ESSAI'):
            import glob,pickle; T={n:(np.array(d[0]),np.array(d[3]),np.array(d[4]).reshape(-1,3)) for f in glob.glob(f'/tmp/ess/{c}_*.pkl') for n,_,_,d in pickle.load(open(f,'rb'))[0]}
        L0=lab(image(pieces(c,e,G,T,'','',0))); base=L0[np.random.default_rng(1).permutation(len(L0))[:700]]; poids=np.array([.35,1,1])
        def garde(L): return (np.array([np.sqrt((((base-q)*poids)**2).sum(1)).min()<11 for q in L])|classe(c,L))
        print(f'{c} au départ : {classe(c,L0).mean():.0%} de couleur de classe'); tri={}
        for n in T:
            mo,s,k=n.split('_',1)[0],n.split('_',1)[1].rsplit('_',1)[0],int(n[-1])
            if mo=='corps' and k in(1,3,5): I=image(pieces(c,e,G,T,s,s,k)); L=lab(I); p=garde(L); print(f'  {s:14} palier {k} : garde {p.mean():.0%}, classe {classe(c,L).mean():.0%}, sort {((I[:,3]>.03)&~p).mean():.0%}')
