import os,sys,math,random,zlib
import numpy as np
from shapely.geometry import Polygon,Point,LineString,MultiPolygon
from shapely.ops import unary_union
from shapely import affinity
from fontTools.fontBuilder import FontBuilder
from fontTools.pens.ttGlyphPen import TTGlyphPen
from fontTools.feaLib.builder import addOpenTypeFeaturesFromString
from lettres import *
U=100
def lis(t):
    pts=[];co=[]
    for p in t.split():
        co.append(p.endswith('!')); pts.append(tuple(map(float,p.rstrip('!').split(','))))
    return pts,co
def spline(P,n=12):
    P=np.array(P,float)
    if len(P)==2: return [tuple(P[0]+(P[1]-P[0])*i/n) for i in range(n+1)]
    Q=np.vstack([2*P[0]-P[1],P,2*P[-1]-P[-2]]); out=[]
    for i in range(1,len(Q)-2):
        a,b,c,d=Q[i-1:i+3]
        # centripète : pas de boucles
        t0=0;t1=t0+max(1e-3,np.linalg.norm(b-a)**.5);t2=t1+max(1e-3,np.linalg.norm(c-b)**.5);t3=t2+max(1e-3,np.linalg.norm(d-c)**.5)
        for t in np.linspace(t1,t2,n,endpoint=False):
            A1=(t1-t)/(t1-t0)*a+(t-t0)/(t1-t0)*b;A2=(t2-t)/(t2-t1)*b+(t-t1)/(t2-t1)*c;A3=(t3-t)/(t3-t2)*c+(t-t2)/(t3-t2)*d
            B1=(t2-t)/(t2-t0)*A1+(t-t0)/(t2-t0)*A2;B2=(t3-t)/(t3-t1)*A2+(t-t1)/(t3-t1)*A3
            out.append(tuple((t2-t)/(t2-t1)*B1+(t-t1)/(t2-t1)*B2))
    out.append(tuple(P[-1])); return out
def trait(t,r,S):
    pts,co=lis(t); j=S['tremble']
    minus=len(pts)==2 and math.dist(*pts)<.3
    if not minus: pts=[(x+r.gauss(0,j),y+r.gauss(0,j)) for x,y in pts]
    segs=[];cur=[pts[0]]
    for i in range(1,len(pts)):
        cur.append(pts[i])
        if co[i] and i<len(pts)-1: segs.append(cur);cur=[pts[i]]
    segs.append(cur); L=[]
    for s in segs:
        if len(s)==2 and not minus:   # une droite d'enfant n'est jamais droite
            (x0,y0),(x1,y1)=s; d=math.dist(*s); b=r.gauss(0,S['courbe'])*d; k=r.uniform(.35,.65)
            s=[s[0],(x0+(x1-x0)*k-(y1-y0)/d*b,y0+(y1-y0)*k+(x1-x0)/d*b),s[1]]
        q=spline(s); L+=q if not L else q[1:]
    # petit tremblement lent le long du trait
    if S['frisson'] and not minus:
        ph=[r.uniform(0,6.28) for _ in range(4)];s=0;o=[]
        for i,(x,y) in enumerate(L):
            if i: s+=math.dist(L[i-1],L[i])
            o.append((x+S['frisson']*(math.sin(s*2.1+ph[0])+.6*math.sin(s*4.7+ph[1])),y+S['frisson']*(math.sin(s*2.4+ph[2])+.6*math.sin(s*5.1+ph[3]))))
        L=o
    return L
def gras(L,r,S,point=False):
    """épaisseur variable, comme la pression de la main"""
    e=S['gras']/2; e*=1.28 if point else 1
    d=[0]
    for a,b in zip(L,L[1:]): d.append(d[-1]+math.dist(a,b))
    ph=r.uniform(0,6.28);ph2=r.uniform(0,6.28);F=[]
    for s in d:
        p=1+S['pression']*(math.sin(s*1.1+ph)*.7+math.sin(s*2.9+ph2)*.3)
        if S.get('bouts'): # boudin : bouts un peu renflés
            q=min(s,d[-1]-s); p*=1+S['bouts']*math.exp(-(q/.7)**2)
        F.append(e*p)
    C=[Point(x*U,y*U).buffer(w*U,16) for (x,y),w in zip(L,F)]
    if len(C)==1: return C[0]
    return unary_union([a.union(b).convex_hull for a,b in zip(C,C[1:])])
def cire(g,r,S):
    """crayon de cire : bord rongé et petits manques de grain, étirés dans un sens"""
    x0,y0,x1,y1=g.bounds; T=[]
    n=int((x1-x0+60)*(y1-y0+60)/S['grain'])
    for _ in range(n):
        x=r.uniform(x0-20,x1+20);y=r.uniform(y0-20,y1+20)
        a=r.lognormvariate(2.0,.42);k=r.randint(5,7);p0=r.uniform(0,6.28)
        P=Polygon([(x+a*r.uniform(.6,1.3)*math.cos(p0+6.283*i/k)*1.5,y+a*r.uniform(.5,1.1)*math.sin(p0+6.283*i/k)) for i in range(k)])
        T.append(affinity.rotate(P.buffer(0),38))
    g=g.difference(unary_union(T))
    return unary_union([p for p in polys(g) if p.area>160])
def polys(g): return [g] if isinstance(g,Polygon) else [p for p in getattr(g,'geoms',[]) if isinstance(p,Polygon)]
def anneau(pen,c,pas,ccw):
    l=LineString(c);
    n=max(5,int(l.length/pas)); P=[l.interpolate(i/n,normalized=True) for i in range(n)]
    P=[(p.x,p.y) for p in P]
    if (sum(a[0]*b[1]-b[0]*a[1] for a,b in zip(P,P[1:]+P[:1]))>0)!=ccw: P=P[::-1]
    # tous les points hors courbe : TrueType en fait une courbe lisse
    pen.qCurveTo(*[(round(x),round(y)) for x,y in P],None); pen.closePath()
def glyphe(g,pas):
    pen=TTGlyphPen(None)
    for p in polys(g):
        if p.is_empty: continue
        anneau(pen,p.exterior.coords,pas,False)
        for i in p.interiors:
            if Polygon(i).area>70: anneau(pen,i.coords,pas,True)
    return pen.glyph()
def squelette(ch,S,v):
    T=dict(PONCT);T.update(S['lettres']); caps=S.get('capitales')
    k=S.get('petites',1) if caps and ch.islower() else 1
    def base(c):
        if caps: c={'ı':'I'}.get(c,c.upper() if c not in 'ßµ' else c)
        if v==2 and c in S.get('envers',{}): return S['envers'][c]
        return T.get(c)
    if ch in 'ŒœÆæ':
        a,b=[('O','E'),('A','E')][ch in 'Ææ']
        if ch in 'œæ' : a,b=a.lower(),b.lower()
        A,B=base(a),base(b); w=max(lis(t)[0][i][0] for t in A for i in range(len(lis(t)[0])))
        B=[' '.join(f"{float(p.rstrip('!').split(',')[0])+w-.15},{p.split(',')[1]}" for p in t.split()) for t in B]
        return A+B,None,k
    if ch in COMP:
        b,a=COMP[ch]; G=base(b)
        if b in 'Iı': G=[G[0]]
        return G,a,k
    if ch=='ß' and caps: return base('S')+[],None,k
    return base(ch),None,k
def dessine(ch,S,v):
    q=squelette(ch,S,v)
    if q[0] is None: return None
    G,a,k=q; r=random.Random(zlib.crc32(f"{S['nom']}{ch}{v}".encode()))
    tr=[(trait(t,r,S),len(t)<24 and math.dist(lis(t)[0][0],lis(t)[0][-1])<.3) for t in G]
    ech=k*(1+r.gauss(0,S['taille'])); lar=ech*S.get('large',1)*(1+r.gauss(0,S['taille']*.6))
    tr=[([(x*lar,y*ech) for x,y in L],p) for L,p in tr]
    if a:
        X=[x for L,_ in tr for x,_ in L];Y=[y for L,_ in tr for _,y in L]; cx=(min(X)+max(X))/2
        y0=(max(Y)+.75+S['gras']*.55) if a!='¸' else 0
        for t in ACC[a]:
            pt=a=='¨'; tr.append(([(x+cx,y+y0) for x,y in trait(t,r,{**S,'tremble':S['tremble']*.5,'frisson':0})],pt))
    alpha=ch.isalnum()
    ang=r.gauss(0,S['penche']) if alpha else r.gauss(0,S['penche']*.4); dy=r.gauss(0,S['saute']) if alpha else 0
    if S.get('separe'):  # boudins posés l'un sur l'autre, fente fine entre les morceaux
        g=None
        for L,p in tr:
            m=gras(L,r,S,p)
            g=m if g is None else unary_union([p for p in polys(g.difference(m.buffer(S['separe'])).buffer(-14).buffer(14)) if p.area>2200]+[m])
    else: g=unary_union([gras(L,r,S,p) for L,p in tr])
    if S.get('grain'): g=cire(g,r,S)
    g=affinity.rotate(g,ang,origin=(0,0)); g=affinity.skew(g,S.get('italique',0),origin=(0,0))
    return affinity.translate(g,0,dy*U)
def marges(g,haut,S):
    """espace optique : l'air de chaque côté est mesuré, pas la boîte"""
    x0,_,x1,_=g.bounds; g1=[];g2=[]
    for i in range(10):
        y=haut*U*(i+.5)/10; c=g.intersection(LineString([(x0-9,y),(x1+9,y)]))
        cap=S['cap']*U
        if c.is_empty: g1.append(cap);g2.append(cap)
        else: b=c.bounds; g1.append(min(cap,b[0]-x0)); g2.append(min(cap,x1-b[2]))
    e=S['espace']*U
    return e-.75*np.mean(g1), e-.75*np.mean(g2)
CH=[c for c in dict.fromkeys(list('ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789')+list(PONCT)+sorted(COMP)+list('ŒœÆæß'))]
def profil(g,adv):
    P=[]
    for i in range(16):
        y=-150+(i+.5)*65; c=g.intersection(LineString([(-900,y),(2500,y)]))
        P.append((None,None) if c.is_empty else (c.bounds[0],adv-c.bounds[2]))
    return P
def crenage(F,S):
    fam={}   # une classe = la lettre, ses trois dessins et ses accents
    for (ch,v),_ in F.items():
        b=COMP[ch][0] if ch in COMP else ch
        fam.setdefault(b,[]).append((ch,v))
    fam={b:m for b,m in fam.items() if b.isalpha() or b in ".,'’-"}
    def ecart(a,b):
        d=[]
        for p,q in zip(F[a],F[b]):
            if p[1] is not None and q[0] is not None: d.append(p[1]+q[0])
        return min(d) if d else 400
    R={}
    for a in fam:
        for b in fam:
            e=[ecart((a,v),(b,w)) for v in range(3) for w in range(3) if (a,v) in F and (b,w) in F]
            if not e: continue
            moy=sum(e)/len(e); vise=S['espace']*U*.62
            k=0
            if moy>vise*1.5 and b not in '.,': k=-min(110,(moy-vise*1.5)*.7)
            if min(e)<vise*.45: k=vise*.45-min(e)
            if abs(k)>=12: R[a,b]=round(k)
    nm=lambda c,v:f'uni{ord(c):04X}'+('' if v==0 else '.'+'bc'[v-1])
    t=''.join(f"@k{ord(b):04X}=[{' '.join(nm(*m) for m in ms)}];\n" for b,ms in fam.items())
    t+='feature kern{\n'+''.join(f'pos @k{ord(a):04X} @k{ord(b):04X} {k};\n' for (a,b),k in R.items())+'}kern;\n'
    return t,len(R)
def fait(S,dest):
    F={}
    V=3; ordre=['.notdef','space','space.b','space.c'];G={};M={};cmap={32:'space',0xA0:'space',0x202F:'space',0x2009:'space'}
    p=TTGlyphPen(None)
    for q in ([(60,0),(60,700),(440,700),(440,0)],[(120,60),(380,60),(380,640),(120,640)]):
        p.moveTo(q[0]);[p.lineTo(z) for z in q[1:]];p.closePath()
    G['.notdef']=p.glyph();M['.notdef']=(500,60)
    sp=int(S['mot']*U)
    for s in ordre[1:]: G[s]=TTGlyphPen(None).glyph();M[s]=(sp,0)
    K=[['space'],['space.b'],['space.c']]; total=0
    for ch in CH:
        haut=7 if (S.get('capitales') or ch.isupper() or ch.isdigit() or ch in 'bdfhklt') else 4.4
        base=f'uni{ord(ch):04X}'
        for v in range(V if (ch.isalnum()) else 1):
            g=dessine(ch,S,v)
            if g is None: print('manque',ch);continue
            l,rr=marges(g,haut,S); x0,_,x1,_=g.bounds
            if not ch.isalnum(): l=max(l,S['espace']*U*.55);rr=max(rr,S['espace']*U*.55)
            g=affinity.translate(g,l-x0,0); F[ch,v]=profil(g,l+x1-x0+rr); n=base+('' if v==0 else '.'+'bc'[v-1])
            gl=glyphe(g,S['pas']); G[n]=gl; M[n]=(max(60,round(l+x1-x0+rr)),round(l)); ordre.append(n);K[v].append(n); total+=1
        cmap[ord(ch)]=base
    cmap[0x2011]=cmap[ord('-')]
    fb=FontBuilder(1000,isTTF=True); fb.setupGlyphOrder(ordre); fb.setupCharacterMap(cmap); fb.setupGlyf(G)
    M={n:(M[n][0],getattr(fb.font['glyf'][n],'xMin',0) if n not in('space','space.b','space.c') else 0) for n in ordre}
    fb.setupHorizontalMetrics(M); asc,desc=1000,-300; fb.setupHorizontalHeader(ascent=asc,descent=desc)
    fam=S['nom']; ps=S['fichier']+'-Regular'
    fb.setupNameTable(dict(familyName=fam,styleName='Regular',uniqueFontIdentifier=ps+' 1.0',fullName=fam,psName=ps,version='Version 1.000',description="Ecriture d'enfant, dessinee pour le jeu Why Am I Here."))
    hi=max(fb.font['glyf'][n].yMax for n in ordre if hasattr(fb.font['glyf'][n],'yMax')); lo=min(fb.font['glyf'][n].yMin for n in ordre if hasattr(fb.font['glyf'][n],'yMin'))
    fb.setupOS2(sTypoAscender=asc,sTypoDescender=desc,sTypoLineGap=0,usWinAscent=max(asc,hi),usWinDescent=max(-desc,-lo),sxHeight=440,sCapHeight=700,fsType=0,achVendID='WAIH')
    fb.setupPost()
    # Les trois dessins d'une lettre tournent tout seuls. Les signes sans variante ne coupent que la rotation.
    alt=[n for n in K[0] if n+'.b' in G]
    fea="@a=[%s];@b=[%s];@c=[%s];\n"%tuple(' '.join(n+s for n in alt) for s in('','.b','.c'))
    fea+="lookup B{sub @a by @b;}B;lookup C{sub @a by @c;}C;\nfeature calt{lookup R{sub @b @a' lookup C;sub @a @a' lookup B;}R;}calt;\n"
    kf,nk=crenage(F,S); fea+=kf
    addOpenTypeFeaturesFromString(fb.font,fea)
    fb.save(dest); print(fam,total,'dessins',hi,lo,nk,'paires')
STY={
'maternelle':dict(nom='WAIH Maternelle',fichier='WAIH-Maternelle',lettres=PETIT,envers=PEIGNE,capitales=1,petites=.84,gras=1.08,pression=.12,tremble=.2,courbe=.045,frisson=.04,taille=.10,penche=5.5,saute=.3,large=1.08,espace=1.12,cap=2.2,mot=3.2,pas=17),
'cahier':dict(nom='WAIH Cahier',fichier='WAIH-Cahier',lettres=ECOLE,gras=.64,pression=.10,tremble=.09,courbe=.018,frisson=.016,taille=.03,penche=1.8,saute=.09,espace=.85,cap=1.7,mot=2.9,pas=15),
'boudins':dict(nom='WAIH Boudins',fichier='WAIH-Boudins',lettres=ROULEAU,capitales=1,petites=.86,gras=1.62,pression=.07,bouts=.10,tremble=.10,courbe=.02,frisson=.02,taille=.035,penche=2.5,saute=.10,large=1.25,separe=15,espace=1.3,cap=2.0,mot=3.2,pas=20),
'cire':dict(nom='WAIH Crayon de cire',fichier='WAIH-CrayonDeCire',lettres=MEL,envers=MEL_ENVERS,capitales=1,petites=.88,gras=.95,pression=.13,tremble=.15,courbe=.025,frisson=.03,taille=.06,penche=4,saute=.18,grain=1500,espace=1.1,cap=2.1,mot=3.3,pas=11),
}
if __name__=='__main__':
    os.makedirs('out',exist_ok=True)
    for k in (sys.argv[1:] or STY): fait(STY[k],f"out/{STY[k]['fichier']}.ttf")
