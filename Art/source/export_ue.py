"""Exporte les personnages en .glb pour Unreal : objets nommés, pivot à l'articulation, couleur+lueur par sommet, UV en projection cubique."""
import sys; sys.path.insert(0,'/home/user/art')
import os,struct,json,numpy as np
from chars import *
import faces as FX
from mathutils import noise
from mathutils.bvhtree import BVHTree
OUT=os.environ.get('ARC_ART','/home/user/why-am-i-here/Art/')
TACHE=5.5; GRAINE=0.; MARBRURE=1.  # taille, tirage et force des taches de couleur (decor.py change les deux premiers pour les pavés, sobre.py la dernière)
NOM={'root':'racine','body':'corps','head':'tete','handL':'bras_d','handR':'bras_d','footL':'jambe_g','footR':'jambe_d','weapon':'arme','shield':'bouclier','pot':'casserole','jaw':'machoire','crown':'couronne','mid':'milieu','tip':'bout'}
# l'export est en miroir (x -> -x) : handR (à droite de l'image) devient la vraie main droite du personnage
NOM.update(handL='bras_g',handR='bras_d')
H={'danseuse_morte':1.2,'danseur_mort':1.35,'necromancien':1.85,'musicien':1.85,'pistolero':1.85,'guerrier':1.85,'mage':1.85,'clerc':1.85,'archer':1.85,'gobelin':1.3,'squelette':1.8,'armure':2.1,'follet':1.3,'mutant':1.5,'anguille':1.8,'ogre':3.2,'tentacule':4.7,'pieuvre':3.6,'dragon':None,'micacael':None,'micacael_volant':None}
HEAD={'necromancien':1.37,'pistolero':1.37,'musicien':1.37,'guerrier':1.37,'mage':1.4,'clerc':1.37,'archer':1.37}  # héros : même échelle, chapeaux et plumet en plus
for k in('bandit_revolver','bandit_fusil','bandit_dynamite','cheval_bai','cheval_creme','cheval_noir','bandit_revolver_selle','bandit_fusil_selle','bandit_dynamite_selle','caravane'): H[k],HEAD[k]=1.85,1.37  # bandits du train et chevaux : même échelle que les héros
for k in('citoyen_dandy','citoyenne_poule','citoyen_mineur','citoyen_barman','sherif','sherif_adjoint','citoyen_fermier','citoyenne_vachere','citoyen_croquemort','citoyenne_mamie','citoyen_cuisinier','citoyen_gamin','citoyen_pianiste','citoyen_pretre'): H[k],HEAD[k]=1.85,1.37  # habitants de l'Ouest (ouest.py) : même échelle
H['sorcier_bonbon'],HEAD['sorcier_bonbon']=1.55,1.37  # l'otage de la distillerie (distillerie.py), plus petit que tout le monde
BUD={'pistolero':10600,'caravane':12000,'cheval_bai':13500,'cheval_creme':13500,'cheval_noir':13500,'ogre':14500,'pieuvre':14500,'dragon':14900,'micacael':13500,'micacael_volant':13500,'ogre_champion':14500}
BUDZ={'ogre':9000,'ogre_champion':9000,'pieuvre':14500,'dragon':14900,'micacael':13500,'micacael_volant':13500}  # un serviteur est plus léger que l'original : il y en a plusieurs à l'écran
TAILLE=1.2  # un champion, par rapport à son modèle d'origine
def props(m):
    b=m.node_tree.nodes['Principled BSDF']; e=b.inputs['Emission Strength'].default_value
    if e: return (*b.inputs['Emission Color'].default_value[:3],min(1,e/1.25))
    c=lin('#'+m.name[2:8]); return (*c,0.)
def peinture(c): return (*c[:3],min(1,c[3]/1.25))   # sommet peint à la main (tenues.py), même échelle de lueur que props
def gather(objs,dg,piv,sc):
    """fusionne les objets dans le repère du pivot"""
    V=[];F=[];MI=[];mats=[]
    for o in objs:
        ev=o.evaluated_get(dg); me=ev.to_mesh(); M=o.matrix_world; flip=M.determinant()<0; n=len(V)
        k=len(mats); mats.append((*props(o.data.materials[0]),bool(o.get('franc'))))   # franc : pas d'ombre cuite (les doigts : celui du milieu devenait noir)
        for v in me.vertices: p=(M@v.co-piv)*sc; V.append((-p.x,p.y,p.z))
        for f in me.polygons:
            t=[n+i for i in f.vertices]; F.append(t if flip else t[::-1]); MI.append(k)
        ev.to_mesh_clear()
    me=D.meshes.new('j'); me.from_pydata(V,[],F); 
    for k in range(len(mats)): me.materials.append(D.materials.new(f'k{k}'))
    me.polygons.foreach_set('material_index',MI); me.update(); return me,mats
def tris(me): return sum(len(p.vertices)-2 for p in me.polygons)
def bake(me,mats,ratio,piv,bvh,face,seed):
    o=D.objects.new('j',me); bpy.context.scene.collection.objects.link(o)
    if ratio<.98: d=o.modifiers.new('d','DECIMATE'); d.ratio=ratio; d.use_collapse_triangulate=True
    bpy.context.view_layer.update(); m=D.meshes.new_from_object(o.evaluated_get(bpy.context.evaluated_depsgraph_get())); D.objects.remove(o)
    for p in m.polygons: p.use_smooth=True
    m.set_sharp_from_angle(angle=math.radians(42)); m.update()
    n=len(m.vertices); nb=[Vector() for _ in range(n)]; ct=[0]*n
    for e in m.edges:
        a,b=e.vertices; nb[a]+=m.vertices[b].co; nb[b]+=m.vertices[a].co; ct[a]+=1; ct[b]+=1
    vm=[0]*n; pe=m.attributes.get('peint')
    for p in m.polygons:
        for i in p.vertices: vm[i]=p.material_index
    rr=random.Random(5); dirs=[]
    while len(dirs)<14:
        d=Vector((rr.uniform(-1,1),rr.uniform(-1,1),rr.uniform(-1,1)))
        if .1<d.length<1: dirs.append(d.normalized())
    col=np.zeros((n,4),np.float32)
    for i,v in enumerate(m.vertices):
        r,g,b,e=pe.data[i].color if pe else mats[vm[i]][:4]; franc=not pe and mats[vm[i]][4]; w=v.co+piv
        if e and not pe or e>.6: col[i]=(r,g,b,e); continue
        N=v.normal; l=(nb[i]/max(1,ct[i])-v.co); cv=l.dot(N)/(l.length+.012)
        wear=max(.62,min(1.45,1-cv*1.1)); q=w*TACHE+Vector((0,GRAINE,0))
        bl=.5+.5*max(-1,min(1,1.5*noise.noise(q+Vector((seed,0,0)))+.6*noise.noise(q*2.7))); k=.97+(bl-.5)*.5*MARBRURE
        ao=1.
        if bvh and not face and not franc:
            h=0
            for d in dirs:
                d=d if d.dot(N)>0 else -d
                if bvh.ray_cast(w+N*.012,d,.38)[0] is not None: h+=1
            ao=1-.62*h/len(dirs)
        s=(1. if franc else k*wear*ao); s+=(1-s)*min(1,e/.6); col[i]=(min(1,r*s),min(1,g*s*(.98)),min(1,b*s*(1.06-.06*bl)),e)
    # sommets séparés par normale et UV
    m.calc_loop_triangles(); cn=m.corner_normals; seen={};P=[];Nn=[];U=[];C=[];I=[]
    for t in m.loop_triangles:
        fn=t.normal; ax=max(range(3),key=lambda a:abs(fn[a]))
        for li,vi in zip(t.loops,t.vertices):
            nn=cn[li].vector; key=(vi,round(nn.x,2),round(nn.y,2),round(nn.z,2),ax)
            if key not in seen:
                seen[key]=len(P); p=m.vertices[vi].co; w=p+piv; u=(w.y,w.z) if ax==0 else (w.x,w.z) if ax==1 else (w.x,w.y)
                P.append((p.x,p.z,-p.y)); Nn.append((nn.x,nn.z,-nn.y)); U.append((u[0]*2,1-u[1]*2)); C.append(col[vi])
            I.append(seen[key])
    return P,Nn,U,C,I
def glb(path,nodes):
    """nodes : [(nom, parent, translation (m, repère Blender miroir), données|None)]"""
    bn=bytearray(); g={'asset':{'version':'2.0','generator':'Why Am I Here art'},'scene':0,'scenes':[{'nodes':[]}],'nodes':[],'meshes':[],'accessors':[],'bufferViews':[],'materials':[{'name':'M_Argile','doubleSided':False,'pbrMetallicRoughness':{'baseColorFactor':[1,1,1,1],'metallicFactor':0,'roughnessFactor':.75}}]}
    def acc(a,typ,ct,tgt,norm=False,mm=False):
        while len(bn)%4: bn.append(0)
        g['bufferViews'].append({'buffer':0,'byteOffset':len(bn),'byteLength':a.nbytes,'target':tgt}); bn.extend(a.tobytes())
        x={'bufferView':len(g['bufferViews'])-1,'componentType':ct,'count':len(a),'type':typ}
        if norm:x['normalized']=True
        if mm:x['min']=[float(q) for q in a.min(0)];x['max']=[float(q) for q in a.max(0)]
        g['accessors'].append(x); return len(g['accessors'])-1
    ix={}
    for nm,par,t,d in nodes:
        nd={'name':nm,'translation':[round(t.x,5),round(t.z,5),round(-t.y,5)]}
        if d:
            P,N,U,C,I=d; f=np.float32
            at={'POSITION':acc(np.array(P,f),'VEC3',5126,34962,mm=True),'NORMAL':acc(np.array(N,f),'VEC3',5126,34962),'TEXCOORD_0':acc(np.array(U,f),'VEC2',5126,34962),
                'COLOR_0':acc((np.clip(np.array(C,f),0,1)*65535+.5).astype(np.uint16),'VEC4',5123,34962,True)}
            g['meshes'].append({'name':nm,'primitives':[{'attributes':at,'indices':acc(np.array(I,np.uint32),'SCALAR',5125,34963),'material':0}]}); nd['mesh']=len(g['meshes'])-1
        g['nodes'].append(nd); i=ix[nm]=len(g['nodes'])-1
        if par is None: g['scenes'][0]['nodes'].append(i)
        else: g['nodes'][ix[par]].setdefault('children',[]).append(i)
    g['buffers']=[{'byteLength':len(bn)}]; j=json.dumps(g,separators=(',',':')).encode(); j+=b' '*(-len(j)%4); bn+=b'\0'*(-len(bn)%4)
    open(path,'wb').write(struct.pack('<III',0x46546C67,2,28+len(j)+len(bn))+struct.pack('<II',len(j),0x4E4F534A)+j+struct.pack('<II',len(bn),0x004E4942)+bytes(bn))
def export(name,fn,height,budget,sub):
    zombie=name.startswith('zombie_'); entier=name; name=name.removeprefix('zombie_').removesuffix('_loin')  # un zombie suit les règles du modèle d'origine
    reset(); r=fn(); bpy.context.view_layer.update(); dg=bpy.context.evaluated_depsgraph_get()
    E={}   # empty -> nom
    for k,e in r.items():
        nm=NOM.get(k,k)
        if e is not None and hasattr(e,'type') and e.type=='EMPTY' and e not in E and not k.startswith('main_') and k!='root': E[e]=nm
    def owner(o):
        o=o.parent
        while o is not None and o not in E: o=o.parent
        return E.get(o) or 'corps'
    G={}
    for o in D.objects:
        if o.type=='MESH': G.setdefault(owner(o),[]).append(o)
    allm=[o for k,v in G.items() if not k.startswith('visage') for o in v]
    pts=[o.matrix_world@v.co for o in allm for v in o.evaluated_get(dg).data.vertices]; zmin=min(p.z for p in pts) if name=='follet' else 0.; zmax=max(p.z for p in pts)
    top=HEAD.get(name) or zmax
    if name in('armure','ogre','gobelin'): top=max((o.matrix_world@v.co).z for k in('corps','tete','casserole') if k in G for o in G[k] for v in o.evaluated_get(dg).data.vertices)
    sc=height/(top-zmin) if height else 1.
    if name.endswith('_champion'):  # même échelle que l'original, à la hauteur du cou près
        o=next(o for f in json.load(open(OUT+'manifest.json'))['fichiers'] if f['fichier']==f'personnages/{name[:-9]}.glb' for o in f['objets'] if o['nom']=='tete')
        sc=TAILLE*o['pivot_monde_m'][2]/r['head'].matrix_world.translation.z
    if zombie and sc!=1.:  # à l'échelle exacte de l'original : on compare le pivot le plus haut des deux
        o=max((o for f in json.load(open(OUT+'manifest.json'))['fichiers'] if f['fichier']==f'personnages/{name}.glb' for o in f['objets'] if not o['nom'].startswith('visage')),key=lambda o:o['pivot_monde_m'][2])
        sc=o['pivot_monde_m'][2]/(next(e for e,n in E.items() if n==o['nom']).matrix_world.translation.z-(zmin if name=='follet' else 0))
    off=Vector((0,0,zmin)) if sub=='personnages' and name not in('tentacule','pieuvre') else Vector()
    bv,bp=[],[]
    for o in allm:
        if name.startswith('micacael') and owner(o) not in('corps','milieu','tete'): continue  # ses grands gestes découvrent le tas : pas d'ombre de bras cuite dessus
        ev=o.evaluated_get(dg); me=ev.data; n=len(bv); 
        for v in me.vertices: p=(o.matrix_world@v.co-off)*sc; bv.append(Vector((-p.x,p.y,p.z)))
        bp+=[[n+i for i in f.vertices] for f in me.polygons]
    bvh=BVHTree.FromPolygons(bv,bp)
    par={nm:(owner(e) if nm!='corps' and e.parent is not r.root else None) for e,nm in E.items()}
    piv={nm:e.matrix_world.translation.copy() for e,nm in E.items()}
    raw={k:gather(v,dg,piv.get(k,Vector()),sc) for k,v in G.items()}
    tb=sum(tris(m) for k,(m,_) in raw.items() if not k.startswith('visage')); tf=max([tris(m) for k,(m,_) in raw.items() if k.startswith('visage')] or [0])
    fb=min(tf,budget*.3); rb=min(1,(budget-fb)/tb); rf=min(1,fb/tf) if tf else 1
    order=[]; 
    def visit(n):
        order.append(n)
        for c in E.values():
            if par[c]==n and c!=n: visit(c)
    for n in E.values():
        if par[n] is None: visit(n)
    nodes=[];man=[];vis=0;mx=0
    mir=lambda p:Vector((-p.x,p.y,p.z))
    for n in order:
        w=mir((piv[n]-off)*sc); pw=mir((piv[par[n]]-off)*sc) if par[n] else Vector(); d=None;t=0
        if n in raw:
            d=bake(*raw[n],rf if n.startswith('visage') else rb,w,bvh,n.startswith('visage'),len(name)); t=len(d[4])//3
        if n.startswith('visage'): mx=max(mx,t)
        else: vis+=t
        nodes.append((n,par[n],w-pw,d)); man.append({'nom':n,'parent':par[n],'pivot_parent_m':[round(c,4) for c in (w-pw)],'pivot_monde_m':[round(c,4) for c in w],'triangles':t,'visible_au_depart':not n.startswith('visage') or n=='visage_neutre'})
    import os; os.makedirs(OUT+sub,exist_ok=True); glb(f'{OUT}{sub}/{entier}.glb',nodes)
    return {'fichier':f'{sub}/{entier}.glb','triangles_affiches':vis+mx,'hauteur_totale_m':round((zmax-zmin)*sc,2),'objets':man}
def fabrique(n):
    import chars,champions,necro,sobre
    global MARBRURE; MARBRURE=sobre.MARBRURE if n in sobre.PALETTE else 1.
    if n in sobre.PALETTE: return sobre.sobre(n)
    if n=='sorcier_bonbon': import distillerie; return distillerie.sorcier_bonbon
    if n.startswith('danse'): import danseurs; return getattr(danseurs,n)
    if n.startswith(('citoyen','sherif','bandit_')): import ouest; return getattr(ouest,n)
    if n.startswith(('bandit_','cheval_','caravane')): import bandits; return getattr(bandits,n)
    return getattr(necro if n.startswith(('zombie_','necro')) else champions if n.endswith('_champion') else chars if hasattr(chars,n) else __import__(n),n)
if __name__=='__main__':
    for n in sys.argv[1].split(','):
        z=n.removeprefix('zombie_'); e=export(n,fabrique(n),H.get(z),BUDZ.get(z,4500) if z!=n else BUD.get(n,6500 if n.startswith('danse') else 7900),'personnages'); json.dump(e,open(f'/home/user/art/man_{n}.json','w')); print('OK',n,e['triangles_affiches'],e['hauteur_totale_m'],[(o['nom'],o['parent'],o['triangles']) for o in e['objets']])
