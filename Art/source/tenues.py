"""Tenues : le héros change d'allure à chaque amélioration (styles choisis par Benjamin le 2026-12-24).
Guerrier = style C, une tenue complète par palier. Mage = style B, la magie passe dans ses vêtements.
Un maillage remplace le morceau du corps du même nom : <morceau>_<sort>_<palier>, morceau = tete, corps ou bouclier.
Le palier est le nombre d'améliorations (1 à 5) ; le sort donne la couleur. Voir UArcParures (ArcParures.cpp).
Export : python3 tenues.py [guerrier,mage]"""
import lib, chars
from lib import *
from chars import iron,diron,gold,leath,wood,GOLD,IRON,WOOD
from mathutils import Matrix
PALIERS=5; MORCEAUX={'guerrier':('tete','corps','bouclier'),'mage':('tete','corps')}
# couleurs d'un sort, de la plus claire à la plus sombre
BRAISE=('#ffd35a','#ff8a1e','#e8420e','#8a2016'); FOUDRE=('#ffea80','#ffbf1a','#8f5cd6','#3f2a72'); VENT=('#eafff2','#6cf0c4','#1a9c88','#12504e'); GIVRE=('#eefcff','#7fd8ff','#2a78d8','#1c2f70'); PLUIE=('#d8fbff','#4fd2ff','#1f6fe0','#20308c'); ARCANE=('#fbeaff','#dda0ff','#a04dff','#4c2496')
SORTS={'guerrier':{'charge':BRAISE,'tourbillon':VENT,'marteau':FOUDRE,'cri':GIVRE},'mage':{'boule_feu':BRAISE,'chaine':FOUDRE,'orage':PLUIE,'pas_foudre':ARCANE}}
ROUGE,ROBE='#a32a24','#3b2f7a'
# ---------------------------------------------------------------- peinture : couleur et lueur par sommet
def fondu(stops,t):
    """stops : [(t, couleur, lueur)]"""
    for (t0,c0,e0),(t1,c1,e1) in zip(stops,stops[1:]):
        if t<=t1:
            k=max(0,min(1,(t-t0)/(t1-t0))) if t1>t0 else 1; a,b=lin(c0),lin(c1); return (*(x+(y-x)*k for x,y in zip(a,b)),e0+(e1-e0)*k)
    return (*lin(stops[-1][1]),stops[-1][2])
def peindre(o,fn,sub=0,simple=False):
    """fn(point dans le repère de l'objet) -> (r,g,b,lueur)"""
    if sub: s=o.modifiers.new('p','SUBSURF'); s.subdivision_type='SIMPLE' if simple else 'CATMULL_CLARK'; s.levels=s.render_levels=sub
    bpy.context.view_layer.update(); me=D.meshes.new_from_object(o.evaluated_get(bpy.context.evaluated_depsgraph_get())); o.modifiers.clear(); m=o.data.materials[0]; o.data=me
    me.materials.clear(); me.materials.append(m); a=me.attributes.new('peint','FLOAT_COLOR','POINT')
    for i,v in enumerate(me.vertices): a.data[i].color=fn(v.co)
    return o
def dans(o,parent):
    """repère de l'objet -> repère d'une articulation"""
    bpy.context.view_layer.update(); return parent.matrix_world.inverted()@o.matrix_world
def sombre(c,k): return tuple(x*k for x in c[:3])+(c[3]*k,)
def flammes(S,haut=1.): return [(0,S[0],1.*haut),(.16,S[1],.75*haut),(.36,S[2],.3*haut),(.62,S[3],.04)]
# ---------------------------------------------------------------- formes légères
def tuyau(P,W,m,par,cotes=10,plat=1.):
    """un anneau par point, bouts fermés"""
    P=[Vector(p) for p in P]; n=len(P); v=[];f=[]; u=None
    for i in range(n):
        t=(P[min(i+1,n-1)]-P[max(i-1,0)]).normalized()
        u=(u-t*u.dot(t)).normalized() if u else t.cross(Vector((0,0,1)) if abs(t.z)<.9 else Vector((1,0,0))).normalized(); w=t.cross(u)
        for j in range(cotes): a=2*math.pi*j/cotes; v.append(tuple(P[i]+(u*math.cos(a)+w*math.sin(a)*plat)*W[i]))
    for i in range(n-1):
        for j in range(cotes): a=i*cotes+j; b=i*cotes+(j+1)%cotes; f.append((a,b,b+cotes,a+cotes))
    f+=[tuple(reversed(range(cotes))),tuple(range((n-1)*cotes,n*cotes))]; return link(mesh(v,f),m,par)
def courbe(P,W,n):
    """lisse une ligne brisée (Catmull-Rom)"""
    P=[Vector(p) for p in P]; k=len(P)-1; A=[];B=[]
    for i in range(n):
        x=k*i/(n-1); j=min(int(x),k-1); t=x-j; p0,p1,p2,p3=P[max(j-1,0)],P[j],P[j+1],P[min(j+2,k)]
        A.append(.5*((2*p1)+(p2-p0)*t+(2*p0-5*p1+4*p2-p3)*t*t+(3*p1-p0-3*p2+p3)*t**3)); B.append(W[j]+(W[j+1]-W[j])*t)
    return A,B
def meche(par,P,W,stops,n=8,cotes=7,plat=1.,m=None):
    """langue de feu ou de crin : ventre rond, pointe effilée"""
    a,b=Vector(P[0]),Vector(P[-1]); L=(b-a).length_squared; A,B=courbe(P,W,n); return peindre(tuyau(A,B,m or mat(ROUGE,.8),par,cotes,plat),lambda p:fondu(stops,(p-a).dot(b-a)/L))
def tissu(par,prof,arc,ourlet,fn,seg=40,rangs=8,ep=.036,plis=.022):
    """étoffe drapée ; prof [(rayon, z)] de bas en haut, ourlet(u) = hauteur ajoutée au bord, fn(k) = couleur (k : 0 au bord, 1 en haut)"""
    v=[];f=[];K=[]
    for j in range(rangs+1):
        k=(j/rangs)**1.25; x=k*(len(prof)-1); i0=min(int(x),len(prof)-2); t=x-i0; r0,z0=(prof[i0][q]+(prof[i0+1][q]-prof[i0][q])*t for q in(0,1)); w=(1-k)**1.5
        for i in range(seg+1):
            u=i/seg; a=math.radians(arc[0]+(arc[1]-arc[0])*u); r=r0+plis*w*math.sin(u*math.pi*(arc[1]-arc[0])/16); v.append((r*math.cos(a),r*math.sin(a),z0+ourlet(u)*w)); K.append(k)
    for j in range(rangs):
        for i in range(seg): a=j*(seg+1)+i; f.append((a,a+1,a+seg+2,a+seg+1))
    me=mesh(v,f); q=me.data.attributes.new('k','FLOAT','POINT'); q.data.foreach_set('value',K); s=me.modifiers.new('t','SOLIDIFY'); s.thickness=ep; s.offset=0; o=link(me,mat(ROUGE,.88),par)
    o=peindre(o,lambda p:(1,1,1,0)); a=o.data.attributes['peint']; k=o.data.attributes['k']
    for i in range(len(o.data.vertices)): a.data[i].color=fn(k.data[i].value)
    return o
def langues(n,h,ph=0.): return lambda u:-h*(abs(math.sin((u+ph)*math.pi*n))**.55)*(.7+.3*math.sin(u*23+ph*7))+h*.35
def etoile(par,p,n,r,c):
    pts=[(r*(1 if k%2==0 else .42)*math.sin(k*math.pi/5),r*(1 if k%2==0 else .42)*math.cos(k*math.pi/5)) for k in range(10)]
    e=poly(pts,.04,c,par,bevel=0,loc=tuple(p+n*.006)); e.rotation_euler=n.to_track_quat('-Y','Z').to_euler()
def coul(o): return '#'+o.data.materials[0].name[2:8]
def morceaux(e,c=None): return [o for o in e.children if o.type=='MESH' and o.data.materials and (c is None or coul(o)==c)]
def oter(*L):
    for o in L: D.objects.remove(o)
def milieu(o): bpy.context.view_layer.update(); return sum((Vector(p) for p in o.bound_box),Vector())/8
def orr(): return mat('#d9a13a',.36,.75)
# ---------------------------------------------------------------- GUERRIER : le Chevalier Bélier
HEAUME=[(.352,-.33),(.367,-.1),(.377,.1),(.352,.27),(.22,.36),(.02,.39)]
def dessus(y):
    """hauteur du heaume à la distance y de son axe"""
    for (r0,z0),(r1,z1) in zip(HEAUME[2:],HEAUME[3:]):
        if abs(y)>=r1: return z0+(z1-z0)*max(0,min(1,(r0-abs(y))/(r0-r1)))
    return .39
def corne(h,s,stops,t):
    """part de la tempe, s'enroule vers l'extérieur, la pointe revient vers l'avant"""
    n=45; P=[];W=[]
    for i in range(n):
        u=i/(n-1); a=math.radians(138-305*u); r=.185*t*(1-.36*u+.5*max(0,u-.7)); P.append((s*(.30+.13*t+.95*r*math.cos(a)),.05-.24*u-.16*max(0,u-.6)+.10*math.cos(a)*(1-u),.13+1.08*r*math.sin(a))); W.append(.115*t*(1-u)**.8*(.86+.17*abs(math.sin(u*math.pi*11))**.5)+.008)
    L=[Vector(p) for p in P]
    def fn(p): i=min(range(n),key=lambda i:(L[i]-p).length_squared); u=i/(n-1); q=.6+.4*min(1,1.2*abs(math.sin(u*math.pi*11))**.5); c=fondu(stops,u); return (*(x*q for x in c[:3]),c[3])
    peindre(tuyau(P,W,mat('#ecdcb4',.6),h,10),fn)
def cimier(h,S,feu,t=1.):
    ys=[-.2,-.1,0,.1,.2,.29]; Z=[dessus(y) for y in ys]
    A,B=courbe([(0,y,z-.012) for y,z in zip(ys,Z)],[.055*t]*6,12); tuyau(A,B,orr(),h,8)
    if not feu:
        P=[(0,y*1.12,z+.12*t+.10*t*math.sin(math.pi*(i+.6)/6)) for i,(y,z) in enumerate(zip(ys,Z))]+[(0,.44,.13),(0,.5,-.02)]; A,B=courbe(P,[x*t for x in(.07,.14,.175,.185,.17,.14,.09,.01)],22)
        C=(('#5e1516',ROUGE,'#d8483a') if S is BRAISE else (S[3],S[2],S[2])); o=tuyau(A,B,mat(ROUGE,.9),h,12); o.scale=(.62,1,1); peindre(o,lambda p:fondu([(0,C[0],0),(.5,C[1],0),(1,C[2],.05)],(p.z-.25)/.42)); return
    fl=[(0,S[3],.1),(.3,S[2],.3),(.65,S[1],.55),(1,S[0],.85)]
    for i,(y,z) in enumerate(zip(ys,Z)):
        H=(.2,.32,.42,.4,.32,.24)[i]*t; q=.12+.05*i; x=.03*(-1)**i; w=.105*t; b=Vector((0,y,z+.01))
        meche(h,[b+Vector((0,0,-.05)),b+Vector((x*.2,-.1*q,H*.3)),b+Vector((x*.6,.25*q,H*.62)),b+Vector((x,q,H))],[w*.8,w,w*.55,.006],fl,10,9)
def laine(b,cols,lueur=None):
    for k in range(2):
        for i in range(12):
            a=2*math.pi*(i+.5*k)/12; rr=.37-.035*k; t=.1*R.uniform(.88,1.12); o=sph((rr*math.cos(a),rr*math.sin(a)*.92,.5+.075*k),(t,t,t*.9),mat(cols[(i*2+k)%len(cols)],.95),b,seg=8,sub=0)
            if lueur: c=lin(cols[(i*2+k)%len(cols)]); g=lin(lueur[0]); peindre(o,lambda p,c=c,g=g:(*(x+(y-x)*max(0,-p.z-.1)*lueur[1] for x,y in zip(c,g)),max(0,-p.z-.1)*lueur[1]*.6))
NOIR='#34323e'
def guerrier(sort,k):
    """1 cornes et laine ; 2 laine blanche, cimier, or ; 3 acier noir et feu ; 4 le feu monte ; 5 tout brûle"""
    S=SORTS['guerrier'][sort]; r=chars.guerrier(); b,h,s_=r.body,r.head,r.shield; feu=k>=3; g=max(0,k-3)/2   # g : 0, .5, 1 aux paliers 3, 4, 5
    rouges=morceaux(b,ROUGE); vieille=max(rouges,key=lambda o:milieu(o).y); jupe=min(rouges,key=lambda o:milieu(o).y); plumet=morceaux(h,ROUGE)[0]; dome=max(morceaux(h,IRON),key=lambda o:len(o.data.vertices)); fers=morceaux(b,IRON)
    os_=[(0,'#8d6f4a',0),(.25,'#c9ae7c',0),(.7,'#ecdcb4',0),(1,'#fff3d2' if S is BRAISE else S[1],0 if S is BRAISE else .15)]
    chaud=[(0,'#2b2430',0),(.4-.3*g,'#3c2428',0),(.62-.32*g,S[2],.35),(.82-.2*g,S[1],.8),(1,S[0],1.1)]
    for s in(-1,1): corne(h,s,chaud if feu else os_,min(1.28,.92+.12*k))
    if k==1: laine(b,['#d8c9a8','#c9b792','#e6dabc'])
    elif k==2: laine(b,['#f1e8d2','#e2d5b6','#fbf4e2'])
    else: laine(b,['#33262a','#2a2026','#46262a'] if S is BRAISE else ['#2b2a34','#24232c','#3a3946'],(S[1] if g>.6 else S[2],.7+.7*g))
    # frontal d'or, au-dessus du visage
    poly([(-.12,.02),(0,-.045),(.12,.02),(.075,.075),(0,.17),(-.075,.075)],.05,orr(),h,loc=(0,-.375,.15),rot=(12,0,0),bevel=.015); sph((0,-.405,.19),(.035,.03,.04),mat('#c23a2c' if S is BRAISE and not feu else S[1],.3,emit=1.2 if feu else 0.),h,seg=10,sub=0)
    lathe([(.0005,-1),(.7,-.92),(1,-.5),(1,.5),(.7,.92),(.0005,1)],orr(),b,loc=(0,-.285,.33),rot=(90,0,0),scale=(.105,.105,.05),seg=16,sub=0)
    oter(vieille); L=.86+.07*min(k,4); P=[(.62*L,.07),(.52,.2),(.4,.4),(.27,.61)]; fond=(ROUGE if S is BRAISE else S[3])
    if k==1: tissu(b,P,(18,162),lambda u:.03*math.sin(u*19),lambda q:fondu([(0,S[3] if S is not BRAISE else '#7d1c1b',0),(.35,ROUGE,0),(1,ROUGE,0)],q))
    elif k==2: tissu(b,P,(18,162),lambda u:.03*math.sin(u*19),lambda q:(*lin('#d9a13a'),0) if q<.13 else fondu([(0,'#7d1c1b' if S is BRAISE else S[3],0),(1,'#b5332b',0)],q))
    else: tissu(b,P,(18,162),langues(6,.2),lambda q:fondu([(0,S[0],1.),(.14+.16*g,S[1],.7),(.34+.3*g,S[2],.22+.15*g),(.55+.4*g,'#46191c' if S is BRAISE else S[3],.02),(1.01,'#2b151b' if S is BRAISE else '#1c1a28',0)],q))
    if k>=2:
        oter(plumet); cimier(h,S,feu,1.05+.1*g)
        for s in(-1,1):
            for j in range(3): lathe([(1.,-.4),(1.05,-.1),(.8,.45),(.0005,.75)],mat('#33303c',.4,.5) if feu else orr(),b,scale=(.185-.03*j,.195-.03*j,.12),loc=(s*.33,0,.45+.065*j),rot=(0,s*30,0),seg=14,sub=0)
    if feu:
        peindre(jupe,lambda p:fondu([(0,S[1],.7),(.3+.3*g,S[2],.12+.2*g),(1,'#33161c' if S is BRAISE else '#1c1a28',0)],(p.z-.03)/.4))
        for o in fers+[dome]:
            M=dans(o,h if o is dome else b); peindre(o,(lambda p,M=M:fondu([(0,NOIR,0),(.6-.25*g,NOIR,0),(.86-.2*g,S[3],.05),(1.05-.18*g,S[2],.4),(1.3-.25*g,S[1],.8)],((M@p).z+.33)/.72)) if o is dome and g else (lambda p:(*lin(NOIR),0)))
    # bouclier : planches qui rougeoient vers le bord
    if k>=2: torus((0,0,0),.345,.04,orr(),s_,rot=(90,0,0))
    if k>=2:
        l=(.09,.15,.24,.36)[k-2]
        for o in [o for o in s_.children if o.type=='MESH' and coul(o) in (ROUGE,WOOD)]:
            c0=coul(o); M=dans(o,s_)
            def fn(p,c0=c0,M=M): q=M@p; return fondu([(0,S[0],.9),(.25,S[1],.6),(.6,S[2],.15),(1,c0,0)],(.345-math.hypot(q.x,q.z))/l)
            peindre(o,fn,3,True)
    return r
# ---------------------------------------------------------------- MAGE : la magie monte dans ses vêtements
def mage(sort,k):
    """la couleur du sort monte de l'ourlet et de la pointe du chapeau ; des étoiles s'y allument"""
    S=SORTS['mage'][sort]; r=chars.mage(); b,h=r.body,r.head; t=(k-1)/(PALIERS-1)
    robe=max(morceaux(b,ROBE),key=lambda o:len(o.data.vertices)); bord,cone=sorted(morceaux(h,ROBE),key=lambda o:milieu(o).z); oter(morceaux(b,'#5a49a8')[0])
    moyen='#9a2f4a' if S is BRAISE else S[3]; nuit='#4a2f7c'
    monte=lambda l:[(0,S[0],1.),(.14*l,S[1],.75),(.32*l,S[2],.35),(.55*l,moyen,.06),(.8*l,nuit,0),(l,ROBE,0)]
    G=monte(.34+.96*t); tour=lambda p:.02*math.sin(8*math.atan2(p.y,p.x))
    peindre(robe,lambda p:fondu(G,(p.z-.07)/.55+tour(p)),1)
    tissu(b,[(.385+.03*t,.05),(.36,.14),(.34,.21)],(0,360),langues(8,.07),lambda q:fondu(G,q*.25),64,5,plis=.0)
    # bord du chapeau : du liseré à la braise entière
    e=.1+1.*t; M=dans(bord,h); Bo=[(0,S[0],1.1),(.22*e,S[1],.7),(.55*e,S[2],.3),(.9*e,moyen,.06),(1.15*e,nuit,0),(max(1.3*e,1.),ROBE,0)]
    c0=milieu(bord); peindre(bord,lambda p:fondu(Bo,(.61-math.hypot(p.x,p.y))/.3),1)
    e=.24+1.3*t; Po=[(0,S[0],1.1),(.2*e,S[1],.8),(.5*e,S[2],.35),(.78*e,moyen,.06),(e,nuit,0),(e+.25,ROBE,0)]; M=dans(cone,h)
    peindre(cone,lambda p:fondu(Po,1-((M@p).x+.25+(M@p).z)/1.35))
    if k>=2:
        n=(0,0,2,3,5,7)[k]; c=mat(S[0],emit=1.2)
        for o,par,L in((cone,h,[(-.16,.42),(.05,.52),(-.03,.30),(.13,.40),(-.20,.29),(.17,.25),(-.07,.56)]),(robe,b,[(-.13,.45),(.04,.24),(-.2,.27),(.2,.24),(.08,.46),(-.08,.17),(.24,.13)])):
            bpy.context.view_layer.update(); I=dans(o,par).inverted(); J=I.inverted()
            for dos in(1,-1):
                for i,(x,z) in enumerate(L[:n]):
                    ok,p,nn,_=o.ray_cast(I@Vector((x*dos,-2*dos,z)),(I.to_3x3()@Vector((0,dos,0))).normalized())
                    if ok: etoile(par,J@p,(J.to_3x3()@nn).normalized(),.036*(1.25 if i%2==0 else .85),c)
        for o in morceaux(b,'#c8772e'):
            q=.3+.7*t; peindre(o,lambda p:fondu([(0,S[1],.7*q),(q,S[2],.12),(1.01,S[2] if t>.4 else '#c8772e',.05)],(p.z-.2)/.45))
    return r
HEROS={'guerrier':guerrier,'mage':mage}
# ---------------------------------------------------------------- export
TRIANGLES={'tete':2900,'corps':2700,'bouclier':1100}; TRIANGLES_DE={}   # TRIANGLES_DE : exceptions, (héros, morceau)
def assemble(X,objs,dg,piv,sc):
    """comme export_ue.gather, en gardant la peinture des sommets"""
    V=[];F=[];C=[]
    for o in objs:
        ev=o.evaluated_get(dg); me=ev.to_mesh(); M=o.matrix_world; flip=M.determinant()<0; n=len(V); a=me.attributes.get('peint'); fixe=X.props(o.data.materials[0])
        for i,v in enumerate(me.vertices): p=(M@v.co-piv)*sc; V.append((-p.x,p.y,p.z)); C.append(X.peinture(a.data[i].color) if a else fixe)
        for f in me.polygons: t=[n+i for i in f.vertices]; F.append(t if flip else t[::-1])
        ev.to_mesh_clear()
    me=D.meshes.new('j'); me.from_pydata(V,[],F); a=me.attributes.new('peint','FLOAT_COLOR','POINT')
    for i,c in enumerate(C): a.data[i].color=c
    me.update(); return me
def exporter(nom,sorts=None,paliers=None):
    import export_ue as X; from mathutils.bvhtree import BVHTree
    noeuds=[];man=[]; NOMS={v:k for k,v in X.NOM.items() if k not in('handR','handL')}; sc=X.H[nom]/X.HEAD[nom]; mir=lambda p:Vector((-p.x,p.y,p.z))
    for sort in sorts or SORTS[nom]:
        for k in paliers or range(1,PALIERS+1):
            reset(); lib.R.seed(7); r=HEROS[nom](sort,k); bpy.context.view_layer.update(); dg=bpy.context.evaluated_depsgraph_get()
            art={e:n for n,e in r.items() if hasattr(e,'type') and e.type=='EMPTY' and n in X.NOM and n!='root'}
            def tenu(o):
                o=o.parent
                while o is not None and o not in art and not o.name.startswith('visage'): o=o.parent
                return art.get(o)
            for mo in MORCEAUX[nom]:
                e=r[NOMS[mo]]; objs=[o for o in D.objects if o.type=='MESH' and tenu(o)==NOMS[mo] and not any(n in o.name for n in('visage',))]; piv=e.matrix_world.translation.copy()
                me=assemble(X,objs,dg,piv,sc); bvh=BVHTree.FromPolygons([v.co+mir(piv*sc) for v in me.vertices],[p.vertices[:] for p in me.polygons]); n=X.tris(me)
                d=X.bake(me,None,min(1,TRIANGLES_DE.get((nom,mo),TRIANGLES[mo])/n),mir(piv*sc),bvh,False,len(nom)); w=mir(piv*sc); piece=f'{mo}_{sort}_{k}'
                noeuds.append((piece,None,tuple(w),d)); man.append({'nom':piece,'parent':mo,'pivot_parent_m':[0,0,0],'pivot_monde_m':[round(c,4) for c in w],'triangles':len(d[4])//3,'visible_au_depart':False})
    return noeuds,man
def ecrire(nom,noeuds,man):
    import export_ue as X,os
    os.makedirs(X.OUT+'parures',exist_ok=True); X.glb(f'{X.OUT}parures/tenues_{nom}.glb',[(a,b,Vector(t),d) for a,b,t,d in noeuds])
    return {'fichier':f'parures/tenues_{nom}.glb','triangles_affiches':max(m['triangles'] for m in man),'hauteur_totale_m':0,'objets':man}
if __name__=='__main__':
    import sys,json,os,pickle,subprocess,tempfile; from concurrent.futures import ThreadPoolExecutor
    if sys.argv[1:2]==['--un']: pickle.dump(exporter(sys.argv[2],[sys.argv[3]]),open(sys.argv[4],'wb')); sys.exit()
    f=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','manifest.json'); L=(sys.argv[1] if len(sys.argv)>1 else ','.join(HEROS)).split(',')
    M=json.load(open(f,encoding='utf-8'))
    with tempfile.TemporaryDirectory() as tmp:
        def un(a): p=os.path.join(tmp,'_'.join(a)); subprocess.run([sys.executable,os.path.abspath(__file__),'--un',*a,p],check=True); return pickle.load(open(p,'rb'))   # un sort par processus
        for n in L:
            with ThreadPoolExecutor(4) as pool: A=list(pool.map(un,[(n,s) for s in SORTS[n]]))
            e=ecrire(n,[x for a in A for x in a[0]],[x for a in A for x in a[1]]); M['fichiers']=[x for x in M['fichiers'] if x['fichier']!=e['fichier']]+[e]; print('OK',n,[(o['nom'],o['triangles']) for o in e['objets']])
    json.dump(M,open(f,'w',encoding='utf-8'),ensure_ascii=False,indent=1)
