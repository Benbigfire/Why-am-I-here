"""Les icônes de la carte (ArcCarteCore.cpp) en pâte à modeler, comme les sorts : un galet de couleur à bord clair, le dessin en boudins et en galettes posé dessus.
   python3 carte.py [--brouillon] [nom ...]     Images : ../carte/T_Carte_<nom>.png, 256 pixels (pip install bpy pillow). Brouillon : /home/user/out/br/carte.
Elles se lisent à 30 pixels : peu de morceaux, gros, cernés d'un trait foncé.
Pour en ajouter une : une ligne dans ICONES. Dessin dans un carré de 100 de côté (0, 0 en haut à gauche), chaque morceau par-dessus le précédent :
   F('M..Z', couleur) galette ; L('M..', couleur, épaisseur) boudin ; O(x, y, rayon, couleur) boule aplatie ; T('M..', épaisseur) trait foncé, sans cerne.
Puis Outils/ath.ps1 -Importer."""
import re
from argile import *
NOIR='#1c1218'; CREME='#fff0d2'; JAUNE='#ffc02a'; BRUN='#8f5630'; ROUGE='#dc3a2c'; GRIS='#c3c0cb'; PAILLE='#dca05a'
F=lambda d,c,e=.2: ('F',d,c,e)
L=lambda d,c=CREME,e=8: ('L',d,c,e)
O=lambda x,y,r,c=CREME: ('O',(x,y,r),c,0)
T=lambda d,e=5: ('T',d,NOIR,e)
def etoile(x,y,r,n,k):
    p=[]
    for i in range(2*n): a=math.pi*(i/n-.5); q=r*k if i%2 else r; p.append(f'{x+q*math.cos(a):.1f} {y+q*math.sin(a):.1f}')
    return 'M'+'L'.join(p)+'Z'
def tourne(d,deg,cx,cy):
    a=math.radians(deg); return re.sub(r'(-?[\d.]+) (-?[\d.]+)',lambda m:(lambda x,y:f'{cx+x*math.cos(a)-y*math.sin(a):.1f} {cy+x*math.sin(a)+y*math.cos(a):.1f}')(float(m[1])-cx,float(m[2])-cy),d)
ICONES={
 'eglise':('#8468d0',[F('M26 82V54L50 38L74 54V82Z',CREME),F('M38 50V36L50 22L62 36V50Z',CREME),L('M50 22V6M41 13H59',JAUNE,7),F('M41 82V68Q50 56 59 68V82Z',BRUN)]),
 'saloon':('#c8372c',[L('M68 44H78Q84 44 84 52Q84 64 78 64H68',CREME,9),F('M26 36H70V82H26Z',JAUNE),T('M41 50V72M55 50V72'),O(33,31,13),O(48,26,15),O(63,31,13)]),
 'sherif':('#2f6cb8',[F(etoile(50,51,40,5,.5),JAUNE,.26),O(50,52,9)]),
 'hotel':('#8a50b8',[L('M17 26V80M83 58V80',BRUN,10),F('M17 54H83V72H17Z',ROUGE),F('M24 54Q22 38 36 38Q50 38 48 54Z',CREME)]),
 'banque':('#4c9a3a',[F('M38 34Q14 54 18 72Q22 86 50 86Q78 86 82 72Q86 54 62 34Z','#e8bd7c',.34),F('M32 14Q50 24 68 14L60 32H40Z','#e8bd7c'),L('M61 51Q50 42 41 50Q40 58 50 60Q61 63 58 71Q49 78 39 71M50 41V80',NOIR,5)]),
 'magasin':('#e8932a',[F('M24 46H76V84H24Z',CREME),F('M44 84V60H60V84Z',BRUN),F('M18 20H34V48Q26 58 12 48Z',ROUGE),F('M34 20H50V48Q42 58 34 48Z',CREME),F('M50 20H66V48Q58 58 50 48Z',ROUGE),F('M66 20H82L88 48Q76 58 66 48Z',CREME)]),
 'barbier':('#2fa39c',[L('M30 16L60 62',GRIS,10),L('M70 16L40 62',GRIS,10),L('M44 72A12 12 0 1 1 20 72A12 12 0 1 1 44 72Z',ROUGE,8),L('M80 72A12 12 0 1 1 56 72A12 12 0 1 1 80 72Z',ROUGE,8),O(50,46,5,JAUNE)]),
 'ecurie':('#9c5c30',[L('M34 80Q14 48 28 30Q50 8 72 30Q86 48 66 80',GRIS,17)]+[('P',(x,y,3.6),NOIR,0) for x,y in((28,66),(23,46),(35,27),(65,27),(77,46),(72,66))]),
 'entrepot':('#7a9440',[F('M22 24H78V80H22Z',PAILLE,.2),L('M28 74L72 30',BRUN,9),L('M24 26H76V78H24Z',BRUN,10)]),
 'pompes':('#5d5570',[F('M37 10H63L77 36L63 90H37L23 36Z',BRUN,.28),L('M50 24V64M37 38H63',JAUNE,8)]),
 'distillerie':('#f0609c',[F('M32 50L8 30Q3 50 8 70Z',JAUNE),F('M68 50L92 30Q97 50 92 70Z',JAUNE),O(50,50,26,ROUGE),('T','M40 31Q58 40 50 50Q42 60 60 69',CREME,8)]),
 'puits':('#2f94d0',[F('M26 58H74V86H26Z',GRIS,.3),L('M31 58V36M69 58V36',BRUN,8),F('M14 38L50 10L86 38Z',ROUGE),T('M27 72H73M42 60V71M58 73V84',3.5),F('M42 44H58L55 57H45Z',PAILLE)]),
 'cimetiere':('#5f9a70',[F('M28 80V42Q28 14 50 14Q72 14 72 42V80Z',GRIS,.26),T('M50 30V60M39 41H61',7),L('M18 82Q50 74 82 82','#5a9a34',12)]),
 'chateau_eau':('#3aa0d8',[L('M34 56L24 88M66 56L76 88M29 73H71',BRUN,7),F('M25 32H75V62H25Z',PAILLE,.3),T('M42 36V60M58 36V60',4),F('M18 34L50 8L82 34Z',ROUGE)]),
 'eolienne':('#e8803a',[L('M50 40L34 90M50 40L66 90M40 72H60',BRUN,7)]+[F(tourne('M47 32L40 6L60 6L53 32Z',i*60,50,38),CREME,.12) for i in range(6)]+[O(50,38,8,ROUGE)]),
 'carcasse':('#e07a34',[L('M34 36Q12 36 10 16',CREME,9),L('M66 36Q88 36 90 16',CREME,9),F('M28 42Q28 24 50 24Q72 24 72 42Q70 60 62 66L58 86Q50 92 42 86L38 66Q30 60 28 42Z',CREME,.3),('P',(40,47,7),NOIR,0),('P',(60,47,7),NOIR,0),T('M46 76V82M54 76V82',4)]),
 'campement':('#5f9a34',[L('M54 26L42 10M46 26L58 10',BRUN,6),F('M50 18L87 80H13Z',CREME),F('M50 42L64 80H36Z',BRUN)]),
 'pont':('#a84a30',[L('M10 82Q22 74 34 82T58 82T90 82','#58c0f0',8),L('M10 48Q50 12 90 48',BRUN,6),F('M8 56Q50 24 92 56V72Q50 40 8 72Z',PAILLE,.28),T('M25 48V62M42 42V56M58 42V56M75 48V62',4)]),
 'route':('#4c9a3a',[L('M50 18V90',BRUN,10),F('M22 18H70L86 31L70 44H22Z',CREME),F('M78 52H34L18 65L34 78H78Z',JAUNE)]),
 'etabli':('#c8372c',[L('M50 44V90',BRUN,13),F('M18 18H66Q86 20 88 38L68 40V46H18Z',GRIS,.34)]),
 'gare':('#5d5570',[F('M18 42H54V26H84V72H18Z',ROUGE,.28),F('M23 42V20H39V42Z','#4a3f55'),F('M60 32H77V48H60Z',CREME,.14),O(32,76,12,JAUNE),O(66,76,12,JAUNE)]),
 'lieu':('#e8932a',[F('M50 92Q18 56 20 40Q22 12 50 12Q78 12 80 40Q82 56 50 92Z',ROUGE,.32),O(50,40,13)]),
 'tresor':('#a84a30',[F('M16 48Q16 22 38 22H62Q84 22 84 48Z',JAUNE,.3),F('M16 48H84V80H16Z',PAILLE,.3),F('M41 40H59V60H41Z',GRIS)]),
 'porte':('#2f6cb8',[F('M26 86V40Q26 12 50 12Q74 12 74 40V86Z',BRUN,.24),T('M42 20V84M58 20V84',4),O(66,54,6,JAUNE)]),
 'escalier':('#2f6cb8',[F('M12 84V66H32V50H51V34H70V18H88V84Z',CREME,.3)]),
 'marchand':('#4c9a3a',[O(50,50,36,JAUNE),T('M50 34V66',8)]),
 'boss':('#a02424',[F('M18 46Q16 14 50 14Q84 14 82 46Q82 62 68 66V86H32V66Q18 62 18 46Z',CREME,.34),('P',(36,46,9),NOIR,0),('P',(64,46,9),NOIR,0),T('M43 72V84M57 72V84M50 56V60',5)]),
 'carriere':('#b06a3c',[L('M30 88L62 28',BRUN,11),F('M18 40Q42 8 84 34L92 48Q62 30 46 34Q30 36 22 50Z',GRIS,.3)]),
 'grotte':('#3f7f78',[F('M10 82Q8 54 24 42Q28 20 50 18Q74 18 78 42Q94 54 90 82Z',GRIS,.3),F('M32 82V62Q34 44 50 44Q66 44 68 62V82Z','#33242e',.3),O(44,74,7,JAUNE),O(57,76,6,JAUNE)]),
 'ranch':('#5f9a34',[F('M16 84V46L30 24L50 14L70 24L84 46V84Z',ROUGE,.28),F('M34 84V54H66V84Z',CREME),L('M37 57L63 81M63 57L37 81',ROUGE,5),O(50,36,7)]),
 'belvedere':('#4a90d8',[F('M9 78L34 34L50 56L64 40L91 78Z','#9a7a68',.26),F('M34 34L44 49L34 54L24 49Z',CREME,.12),L('M66 42V12',BRUN,7),F('M68 12L90 21L68 31Z',ROUGE)]),
 'hameau_abandonne':('#6a5f8a',[F('M22 84V44Q24 14 50 14Q76 14 78 44V84L64 74L50 86L36 74Z',CREME,.32),('P',(40,42,6.5),NOIR,0),('P',(60,42,6.5),NOIR,0),('P',(50,58,6),NOIR,0)]),
 'gue':('#2f94d0',[L('M10 30Q22 22 34 30T58 30T90 30','#a8e4ff',7),L('M10 76Q22 68 34 76T58 76T90 76','#a8e4ff',7),O(24,58,13,GRIS),O(51,50,14,GRIS),O(78,42,12,GRIS)]),
 'sage':('#e8932a',[F(tourne('M50 52L38 28L50 3L62 28Z',d,50,52),'#3f8f3a',.14) for d in (-104,104,-70,70,-36,36,0)]+[F('M24 50Q24 28 50 28Q76 28 76 50Q78 82 50 84Q22 82 24 50Z','#8cc152',.3),F('M22 42Q24 20 50 20Q76 20 78 42Q50 32 22 42Z','#4a3a5c',.2),
  O(37,51,6.5),O(63,51,6.5),('P',(38,52,4),NOIR,0),('P',(62,52,4),NOIR,0),F('M31 64Q50 70 69 64Q66 80 50 80Q34 80 31 64Z','#5a1c26',.1),F('M41 70H60V84Q59 95 50 95Q42 95 41 84Z','#e8403a',.2),O(50,59,7,'#a5d468'),L('M29 42L43 41M57 41L71 42','#f5922e',5)]),
 # sans galet : ce ne sont pas des lieux
 'inconnu':(None,[('D',None,'#f3e3c0',0),L('M36 38Q36 24 51 24Q66 25 65 39Q64 48 55 53Q50 56 50 63','#9a8468',11),('P',(50,79,6.5),'#9a8468',0)]),
 'ennemi':(None,[('H',None,CREME,44),O(50,50,37,'#e02a20')]),
 'demande':(None,[('B','M12 10H88V68H64L50 92L36 68H12Z',CREME,15),F('M12 10H88V68H64L50 92L36 68H12Z',JAUNE,.3),T('M50 24V44',13),('P',(50,57,6.5),NOIR,0)]),
 'quete':(None,[('B','M26 94V10',CREME,24),('B','M26 12L90 33L26 56Z',CREME,15),L('M26 92V10',BRUN,9),F('M26 12L90 33L26 56Z',JAUNE,.24)]),
}
GALET='M50 2Q80 1 93 24Q104 50 92 76Q77 99 49 98Q20 99 7 75Q-4 50 8 24Q21 2 50 2Z'
def chemins(d,pas=9):
    """les tracés d'un chemin SVG (M L H V Q T A Z) en listes de points, et s'ils sont fermés"""
    out=[]; x=y=0.; q=None; cur=[]
    for c,a in re.findall(r'([MLHVQTAZ])([^MLHVQTAZ]*)',d):
        n=[float(v) for v in re.findall(r'-?[\d.]+',a)]
        if c=='Z': out.append((cur,True)); cur=[]; continue
        if c=='M' and cur: out.append((cur,False)); cur=[]
        k={'M':2,'L':2,'H':1,'V':1,'Q':4,'T':2,'A':7}[c]
        for i in range(0,len(n),k):
            v=n[i:i+k]
            if c in 'ML': x,y=v; cur.append((x,y))
            elif c=='H': x=v[0]; cur.append((x,y))
            elif c=='V': y=v[0]; cur.append((x,y))
            elif c in 'QT':
                if c=='T': v=[2*x-q[0],2*y-q[1],*v]
                q=v[:2]
                for j in range(1,pas+1): t=j/pas; cur.append(((1-t)**2*x+2*t*(1-t)*v[0]+t*t*v[2],(1-t)**2*y+2*t*(1-t)*v[1]+t*t*v[3]))
                x,y=v[2:]
            else: # seulement des demi-cercles
                mx,my=(x+v[5])/2,(y+v[6])/2
                for j in range(1,pas+1): t=math.pi*j/pas; cur.append((mx+(x-mx)*math.cos(t)-(y-my)*math.sin(t),my+(y-my)*math.cos(t)+(x-mx)*math.sin(t)))
                x,y=v[5:]
    if cur: out.append((cur,False))
    return [([p for i,p in enumerate(c) if i==0 or math.dist(p,c[i-1])>.3][:(-1 if f and math.dist(c[0],c[-1])<.3 else None)],f) for c,f in out]
P2=lambda x,y:((x-50)/50,(50-y)/50)
MAT={}
def pate(c):
    if c==NOIR: return clay(NOIR,rough=.6,prints=0,bump=.15)
    return clay(c,rough=.5,prints=.7,bump=.5,scale=1.6)
def boudin(pts,r,m,y,ferme=False,plat=.8):
    """un trait rond, coins nets"""
    c=D.curves.new('c','CURVE'); c.dimensions='3D'; c.bevel_depth=r; c.bevel_resolution=5; c.use_fill_caps=True
    fin=[] # un point juste avant et juste après chaque coin : sans cela le boudin s'amincit sur toute sa longueur
    for i,p in enumerate(pts):
        for q in (pts[i-1],None,pts[(i+1)%len(pts)]):
            if q is None: fin.append(p); continue
            d=math.dist(p,q)
            if d>6 and (ferme or 0<=i+(1 if q is not pts[i-1] else -1)<len(pts)): fin.append((p[0]+(q[0]-p[0])*.5/d,p[1]+(q[1]-p[1])*.5/d))
    s=c.splines.new('POLY'); s.points.add(len(fin)-1); s.use_cyclic_u=ferme
    for p,b in zip(fin,s.points): x,z=P2(*p); b.co=(x,0,z,1)
    t=D.objects.new('t',c); bpy.context.scene.collection.objects.link(t); bpy.context.view_layer.update()
    me=D.meshes.new_from_object(t.evaluated_get(bpy.context.evaluated_depsgraph_get())); D.objects.remove(t); me.materials.clear()
    link(D.objects.new('b',me),m,None,loc=(0,y,0),scale=(1,plat,1))
    for i,p in enumerate(pts): # bouts et coins arrondis
        a,b=pts[i-1],pts[(i+1)%len(pts)]; u=(p[0]-a[0],p[1]-a[1]); v=(b[0]-p[0],b[1]-p[1]); n=math.hypot(*u)*math.hypot(*v)
        if (not ferme and i in(0,len(pts)-1)) or (n and (u[0]*v[0]+u[1]*v[1])/n<.9): x,z=P2(*p); sph((x,y,z),(r,r*plat,r),m)
CERNE=.05
def dessine(couleur,morceaux):
    noir=pate(NOIR); y=haut=0.
    if couleur:
        pts=chemins(GALET)[0][0]
        puff([P2(*p) for p in pts],.2,pate(couleur),bevel=.08,wob=.02)
        boudin(pts,.075,pate(CREME),-.03,True,1.); y=haut=-.12
    for g,d,c,e in morceaux:
        m=pate(c)
        if g=='F':
            pts=chemins(d)[0][0]; boudin(pts,CERNE,noir,y-.02,True); puff([P2(*p) for p in pts],e,m,loc=(0,y-e/2,0),bevel=.075,wob=.015); haut=y-e; y-=e*.55
        elif g in 'LTB':
            r=e/100; y=haut if g=='T' else y
            if g=='B': y+=r
            for pts,f in chemins(d):
                if g=='L': boudin(pts,r+CERNE,noir,y,f,.6)
                boudin(pts,r,m,y-(.0 if g=='T' else .07),f)
            y-=.0 if g=='T' else .08 if g=='L' else r; haut=min(haut,y)
        elif g in 'OP':
            x,z=P2(*d[:2]); r=d[2]/50; y=haut
            if g=='O': sph((x,y,z),(r+CERNE,.06,r+CERNE),noir)
            sph((x,y-.03,z),(r,min(r*.7,.2) if g=='O' else .07,r),m,wob=.012 if g=='O' else 0)
            if g=='O': y-=.03; haut=y-min(r*.7,.2)*.8
        elif g=='H': sph((0,.05,0),(e/50,.1,e/50),m)
        elif g=='D': # une galette pâle au bord en petites boules : pas encore visité
            sph((0,.05,0),(.78,.12,.78),m)
            for i in range(14): a=2*math.pi*i/14; sph((.8*math.cos(a),0,.8*math.sin(a)),(.1,.09,.1),pate('#9a8468'))
def principal():
    from PIL import Image
    a=sys.argv[1:]; br='--brouillon' in a; a=[x for x in a if x[0]!='-']
    ici=os.path.dirname(os.path.abspath(__file__)); ou='/home/user/out/br/carte' if br else '/home/user/out/carte'; os.makedirs(ou,exist_ok=True) # en grand, pour regarder
    for n,(c,m) in ICONES.items():
        if a and n not in a: continue
        reset_(); lights('#ffe2c0',1.05,.55); dessine(c,m)
        p=os.path.join(ou,f'T_Carte_{n}.png'); shoot(p,256 if br else 512,16 if br else 32,cam=1.055,outline=.016,amb='#fff2e0',ambs=.55)
        if not br: Image.open(p).resize((256,256),Image.LANCZOS).save(os.path.join(ici,'..','carte',f'T_Carte_{n}.png'))
        print('OK',n,flush=True)
if __name__=='__main__': principal()
