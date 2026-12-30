"""Les photos du téléphone : l'idée d'un mème connu, avec nos personnages, nos décors et toujours le même visage (tetes.py).
   python3 scenes.py [nom,nom]     (essai rapide : Q=.5 N=8)     écrit <nom>.jpg, 640 x 640, dans SORTIE (Content/Arc/Telephone)
Une nouvelle photo = une fonction de plus ici, puis une entrée dans Content/Arc/Textes/telephone.txt."""
import os, sys
ICI = os.path.dirname(os.path.abspath(__file__)); sys.path[:0] = [os.path.join(ICI, '..', 'parodies')]
from base import *
import random
from PIL import Image, ImageDraw, ImageFont
RACINE = os.path.normpath(os.path.join(ICI, '..', '..', '..')); SORTIE = os.environ.get('SORTIE', os.path.join(RACINE, 'Content', 'Arc', 'Telephone')); TMP = '/tmp/telephone'; os.makedirs(TMP, exist_ok=True); os.makedirs(SORTIE, exist_ok=True)
Q, N = float(os.environ.get('Q', '1')), int(os.environ.get('N', '20')); T = 640


def gars(tenue, visage, ou=(0, 0, 0), rz=0., ech=1., tete=(0, 0, 0), cou=.86, taille=1., mine='neutre', chapeau=False, pose=None, cache=(), avance=0., doux=1):
    """un corps du jeu et le visage de tout le monde ; tete : rotation (x, y, z) en degrés"""
    c = charge(tenue, 'aucun', ou=(0, 0, 0), pose=pose, cache=cache, doux=doux)
    for k, o in c.items():
        if k == 'tete' or (not chapeau and k in ('chapeau', 'couronne')) or k.startswith('visage'): o.hide_render = True
    t = charge('tete_' + visage, mine, doux=doux); t['tete'].location = (0, 0, 0); h = t['racine']; h.parent = c['racine']; h.location = (0, avance, cou); h.scale = (taille,) * 3; h.rotation_euler = [math.radians(a) for a in tete]
    r = c['racine']; r.location = ou; r.rotation_euler = (0, 0, math.radians(rz)); r.scale = (ech,) * 3; bpy.context.view_layer.update(); return c, t


def visage_seul(visage, ou, rot=(0, 0, 0), ech=1., mine='neutre'):
    t = charge('tete_' + visage, mine); t['tete'].location = (0, 0, 0); h = t['racine']; h.location = ou; h.rotation_euler = [math.radians(a) for a in rot]; h.scale = (ech,) * 3; bpy.context.view_layer.update(); return t


def flamme(ou, h):
    """trois langues qui ondulent, chacune avec un coeur plus clair"""
    g = random.Random(int(ou[0] * 77 + ou[1] * 13 + h * 100)); P = [(0, 0), (.62, .03), (.95, .13), (1., .25), (.84, .42), (.56, .60), (.32, .77), (.13, .91), (0, 1.)]
    for dx, k in ((0, 1.), (-.23, .62), (.24, .72)):
        v = g.choice((-1, 1)) * g.uniform(.8, 1.2)
        for q, c, f, dy in ((1., '#e4431c', .55, 0), (.70, '#ff8f1f', .8, -.09), (.40, '#ffd85a', 1., -.16)):
            H = h * k * q; o = tour([(r * h * .20 * k ** .5 * q, z * H) for r, z in P for _ in (0,)], mat(c, .9, f), (ou[0] + dx * h, ou[1] + dy * h, ou[2]), seg=28)
            for p in o.data.vertices: z = p.co.z / (h * k); p.co.x += v * h * k * .10 * math.sin(z * 5.2) * z ** .7


def photo(nom, retouche=None, **k):
    w = int(T * Q); s = '%s/%s.png' % (TMP, nom)
    if not (os.environ.get('TEXTE') and os.path.exists(s)): rend(s, w, w, N, **k)  # TEXTE=1 : refaire seulement les mots
    im = Image.open(s).convert('RGB'); w = im.width; im = im.crop((5, 5, w - 5, w - 5)).resize((T, T), Image.LANCZOS)
    if retouche: retouche(im)
    im.save('%s/%s.jpg' % (SORTIE, nom), quality=88, subsampling=0); print('OK', nom, flush=True)


def ecrit(im, texte, x, y, corps=44, coul='#ffffff', bord='#17121f', ancre='mm', gras=5):
    f = ImageFont.truetype(POLICE, corps); ImageDraw.Draw(im).multiline_text((x, y), texte, font=f, fill=coul, stroke_width=gras, stroke_fill=bord, anchor=ancre, align='center', spacing=2)


POLICE = os.environ.get('POLICE', '/usr/share/fonts/opentype/inter/Inter-ExtraBold.otf')


def sol(c, y=0.): boite((0, 12, -.1), (60, 60, .2), mat(c, .95), biseau=0)


def caisse():
    """il se retourne sur une caisse à briser, et sa quête n'est pas contente"""
    neuf(); fond((.95, .72, .5), .75); sol('#d08a52')
    for n, x, y, a in (('western_saloon', -4.5, 11, 0), ('western_banque', 4.8, 11.5, 0)): charge(n, ou=(x, y, 0), rz=a, perso=False, doux=0)
    gars('guerrier', 'heros', ou=(.35, .5, 0), rz=28, tete=(0, 0, -72), cou=.84, cache=('bouclier',))
    gars('citoyenne_vachere', 'blonde', ou=(1.75, .75, 0), rz=-38, tete=(4, 6, -6), cou=.80, taille=.92, ech=1.0)
    with Groupe() as G:
        charge('caisse', perso=False, doux=0); visage_seul('rouge', (0, -.30, .24), ech=1.05, mine='content')
    G.placer((-1.22, -1.0, 0), (0, 0, 16), .92)
    camera((.1, -7.2, 1.75), (.12, 0, 1.0), 62); lampe((-5, -6, 8), (0, 0, 0), 3.4, .06, '#ffe2b8', 'SUN')
    photo('caisse', lambda im: [ecrit(im, *a) for a in (('UNE CAISSE\nÀ BRISER', 150, 575, 38), ('MOI', 352, 480, 46), ('MA QUÊTE', 520, 500, 38))])


def lave():
    """il boit son café dans la forge en feu"""
    neuf(); fond((.5, .16, .10), .8); sol('#4a2a2c')
    for x in (-3, -1, 1, 3): charge('mur', ou=(x, 4.2, 0), perso=False, doux=0)
    gars('mage', 'ancien', ou=(-.25, .55, .05), rz=8, tete=(0, 0, -2), cou=.88, taille=1.05, mine='content', cache=('arme', 'bras_g', 'bras_d'))
    boite((0, -.35, .62), (2.3, 1.0, .11), mat('#8a5530', .8), biseau=.03)
    for x in (-.95, .95): boite((x, -.35, .28), (.16, .8, .6), mat('#6d4024', .8), biseau=.03)
    manche, main = mat('#4b3a86', .8), mat('#e3b592', .7)
    tube([(-.62, .35, .72), (-.86, .0, .80), (-.62, -.42, .84)], .12, manche, perso=True); boule((-.60, -.46, .84), .13, main, perso=True); charge('western_chope', ou=(-.60, -.62, .68), perso=False, doux=0, ech=1.6)
    tube([(.16, .35, .72), (.42, .05, .76), (.34, -.30, .78)], .12, manche, perso=True); boule((.34, -.34, .78), .13, main, perso=True); charge('western_bouteille', ou=(.85, -.35, .68), perso=False, doux=0, ech=1.5)
    for x, y, h in ((-1.35, 1.7, 1.9), (-.55, 2.4, 1.7), (1.25, 1.6, 2.1), (.45, 2.4, 1.9), (-1.2, -1.2, .6), (1.2, -1.2, .7)): flamme((x, y, 0), h)
    camera((0, -5.6, 1.75), (0, 0, 1.0), 66); lampe((-3, -5, 5), (0, 0, .8), 260, 1.5, '#ffd9b0'); lampe((2.5, 1, 1.5), (0, 0, 1), 160, .5, '#ff7a2a', 'POINT'); lampe((-2.5, 1, 1.5), (0, 0, 1), 160, .5, '#ff7a2a', 'POINT')
    photo('lave')


def choix():
    """non, puis oui"""
    ims = []
    for i, (rz, t, mine) in enumerate(((34, (6, -8, 24), 'neutre'), (-14, (-6, 6, -8), 'content'))):
        neuf(); fond((1, .62, .16) if not i else (.98, .7, .2), 1.); boite((0, 3, 0), (20, .1, 20), mat('#e8a02a', .9), biseau=0)
        gars('archer', 'violet', rz=rz, tete=t, cou=.92, cache=('arme', 'bras_g'))
        for s, p in ((1, [(.35, -.1, .8), (.75, -.35, .85), (.72, -.62, 1.22)] if not i else [(.3, -.1, .75), (.62, -.4, .72), (.98, -.62, .98)]),): tube(p, .1, mat('#4d7a4a', .8), perso=True); boule(p[-1], .15, mat('#a58fc9', .7), perso=True); [tube([p[-1], (p[-1][0] + (.07 * d if not i else .24), p[-1][1] - .02, p[-1][2] + (.27 - .02 * d * d if not i else .05))], .042, mat('#a58fc9', .7), perso=True) for d in ((-1.5, -.5, .5, 1.5) if not i else (0,))]
        camera((.18, -5.4, 1.35), (.18, 0, 1.10), 84); lampe((-3, -5, 5), (0, 0, 1), 420, 1.5)
        w = int(T * Q / 2); s = '%s/choix_%d.png' % (TMP, i); rend(s, w, w, N); ims.append(Image.open(s).convert('RGB').crop((5, 5, w - 5, w - 5)).resize((T // 2, T // 2), Image.LANCZOS))
    im = Image.new('RGB', (T, T), '#f3e8cf'); d = ImageDraw.Draw(im)
    for i, p in enumerate(ims): im.paste(p, (0, i * T // 2)); ecrit(im, ('LIRE LE\nTUTORIEL', 'MOURIR AU\nPREMIER\nGOBELIN')[i], 480, 160 + i * 320, 44, '#2b2338', '#f3e8cf', gras=0)
    d.rectangle((0, T // 2 - 4, T, T // 2 + 3), fill='#17121f'); d.rectangle((T // 2 - 3, 0, T // 2 + 3, T), fill='#17121f'); im.save(SORTIE + '/choix.jpg', quality=88, subsampling=0); print('OK choix', flush=True)


def saloon():
    """le saloon brûle derrière ; il sourit à l'appareil"""
    neuf(); fond((.95, .62, .42), .8); sol('#c97f4a')
    charge('western_saloon', ou=(-1.2, 9, 0), perso=False, doux=0)
    for x, y, z, h in ((-3.9, 6.6, 0, 3.6), (-2.2, 6.3, 0, 2.4), (-.3, 6.4, 0, 3.0), (1.9, 6.6, 0, 3.8), (-2.9, 6.9, 2.9, 2.2), (.2, 6.9, 2.9, 2.5)): flamme((x, y, z), h)
    gars('citoyen_barman', 'ancien', ou=(-1.75, 3.0, 0), rz=-60, tete=(0, 10, -10), cou=.80, taille=.9); gars('sherif', 'rouge', ou=(-.55, 3.9, 0), rz=62, tete=(0, -8, 20), cou=.80, taille=.9, cache=('arme',))
    gars('citoyenne_vachere', 'brune', ou=(.95, -2.5, -.12), rz=-10, tete=(-4, 7, -14), cou=.80, taille=.95, mine='neutre')
    camera((0, -6.6, 1.25), (0, 0, 1.38), 52); lampe((-5, -7, 7), (0, 0, 0), 3., .06, '#ffe2b8', 'SUN'); lampe((-.5, 5, 3), (0, 0, 1), 500, 1., '#ff7a2a', 'POINT')
    photo('saloon')


def etiquette():
    """la marque inventée « Raisin d'Être », avec la face du sage au milieu"""
    neuf(); fond((1, 1, 1), .8); boite((0, 3, 0), (20, .1, 20), mat('#f2b63c', .9, .3), biseau=0); visage_seul('plant', (0, 0, 0), (-4, 0, 10), mine='content'); camera((0, -4.5, .40), (0, 0, .36), 140); lampe((-3, -5, 4), (0, 0, .4), 300, 1.5)
    f = TMP + '/etiquette_face.png'; rend(f, 420, 420, N); w, h = 1500, 900; im = Image.new('RGB', (w, h), '#7d4bb0'); d = ImageDraw.Draw(im)
    for i in range(36): a = math.radians(i * 10); b = a + math.radians(5); d.polygon([(w / 2, 560), (w / 2 + 1500 * math.cos(a), 560 + 1500 * math.sin(a)), (w / 2 + 1500 * math.cos(b), 560 + 1500 * math.sin(b))], fill='#8d5bc0')
    r = rond(Image.open(f), 520, 16); im.paste(r, (w // 2 - 260, 300), r)
    ecrit(im, "RAISIN D'ÊTRE", w // 2, 185, 150, '#ffe27a', gras=18); d.rounded_rectangle((w / 2 - 330, 770, w / 2 + 330, 872), 40, fill='#c93a2e', outline='#17121f', width=10); ecrit(im, 'GOÛT RAISIN, PRESQUE', w // 2, 819, 48, '#ffffff', gras=5)
    for y in (0, h - 26): d.rectangle((0, y, w, y + 26), fill='#ffe27a')
    im.save(TMP + '/etiquette.png'); return TMP + '/etiquette.png'


def boisson():
    """une réclame : la bouteille devant, et celui qui vient d'y goûter"""
    e = etiquette(); neuf(); fond((1, .8, .45), .8); sol('#d9893f'); boite((0, 5, 5), (40, .2, 20), mat('#f4b942', .9, .15), biseau=0)
    gars('citoyen_mineur', 'heros', ou=(.78, .1, 0), rz=-20, tete=(-6, 14, 4), cou=.82, taille=1.05, ech=1.22, cache=('arme',)); tour([(0, 0), (.10, 0), (.135, .30), (.12, .30), (.10, .24), (0, .24)], mat('#dff0f2', .2), c=(.14, -.54, .56)); tour([(0, 0), (.118, 0), (0, .012)], mat('#7a35a8', .3), c=(.14, -.54, .845))
    with Groupe() as G:
        jus, bou = mat('#4c2170', .22), mat('#2f6fc4', .5)
        tour([(0, 0), (.36, 0), (.43, .05), (.45, .16), (.42, .42), (.37, .60), (.40, .74), (.45, .82), (.45, 1.52), (.42, 1.66), (.30, 1.84), (.17, 1.96), (.15, 2.02), (0, 2.02)], jus)
        tour([(0, 2.0), (.19, 2.0), (.20, 2.03), (.20, 2.20), (.18, 2.23), (0, 2.23)], bou)
        for k in range(20): a = k * math.pi / 10; boite((.2 * math.cos(a), .2 * math.sin(a), 2.11), (.03, .03, .15), bou, biseau=.008, rot=(0, 0, math.degrees(a)))
        nappe(lambda u, v: Vector((.462 * math.sin((u - .5) * 2.75), -.462 * math.cos((u - .5) * 2.75), 1.53 - .72 * v)), image_mat(e), 48, 8)
    G.placer((-.62, -.9, 0), (0, 0, 6), 1.)
    camera((0, -6.6, 1.35), (0, 0, 1.08), 72); lampe((-4, -6, 7), (0, 0, .6), 3., .08, '#ffeccb', 'SUN'); lampe((-3, -4, 2), (-.6, -.9, 1.2), 90, .5)
    photo('boisson')


def refus(nom=None):
    """adossé au mur, il refuse la belle quête : il a déjà son revolver. NOM : le mot au-dessus de lui"""
    neuf(); fond((1, .86, .7), .8); sol('#a8683e'); boite((0, 1.15, 3), (30, .3, 8), mat('#cbb08c', .95), biseau=0)
    for i, (x, z, l) in enumerate(((-1.7, 1.9, .7), (-1.2, 2.5, .5), (1.5, 2.3, .8), (-1.9, .9, .6), (1.7, 1.2, .5))): boite((x, .99, z), (l, .03, .05), mat('#a98f6e', .95), biseau=.01, rot=(0, (-9, 14, 8, -6, 12)[i], 0))
    gars('bandit_revolver', 'heros', ou=(-.12, .42, 0), rz=6, tete=(4, 7, 4), cou=.84, taille=1.02, cache=('bras_g',))
    peau, manche = mat('#e6ad84', .7), mat('#7a4630', .8)
    tube([(.34, .3, .80), (.72, -.1, .78), (.66, -.62, .92)], .11, manche, perso=True); boule((.62, -.72, 1.0), (.19, .09, .19), peau, perso=True)
    for dx, a, l in ((-.135, -13, .27), (-.045, -4, .33), (.045, 5, .32), (.135, 15, .25)): a = math.radians(a); tube([(.62 + dx, -.75, 1.10), (.62 + dx + l * math.sin(a), -.78, 1.12 + l * math.cos(a))], .044, peau, perso=True)
    tube([(.48, -.74, .96), (.36, -.80, 1.02), (.30, -.80, 1.12)], .05, peau, perso=True)
    p2 = mat('#a58fc9', .7); parch = mat('#f1dfb0', .9)
    tube([(1.35, -2.7, -.1), (.95, -2.35, .36), (.62, -2.1, .60)], .16, mat('#4d7a4a', .8), perso=True); boule((.52, -2.05, .68), (.19, .15, .17), p2, perso=True)
    tour([(0, -.36), (.075, -.36), (.075, .36), (0, .36)], parch, c=(.40, -2.12, .98), rot=(0, -8, 0)); tour([(.082, -.05), (.085, .05)], mat('#c93a2e', .7), c=(.41, -2.12, .92), rot=(0, -8, 0))
    for z, r in ((.62, .1), (.76, .1)): tube([(.54, -2.14, z + .02), (.42, -2.26, z + .03), (.31, -2.2, z + .03)], .055, p2, perso=True)
    camera((0, -6.2, 1.35), (.05, 0, 1.06), 84); lampe((-4, -6, 7), (0, 0, .6), 3., .08, '#ffeccb', 'SUN')
    n = nom or os.environ.get('NOM', 'JUSTIN'); photo('refus', lambda im: [ecrit(im, *a) for a in ((n, 318, 45, 46), ('UNE BELLE\nQUÊTE', 480, 545, 42), ('ENCORE UN\nTABARNAK DE DUEL\nAU REVOLVER', 160, 562, 28))])


def affiche():
    """une affiche électorale sur un poteau, dans la rue"""
    neuf(); fond((1, .62, .3), 1.); boite((0, 3, 0), (20, .1, 20), mat('#e9dfc8', .9, .3), biseau=0); gars('bandit_dynamite', 'ancien', ou=(0, 0, 0), rz=8, tete=(0, 0, 4), cou=.84, taille=1.05, mine='neutre'); camera((0, -5, 1.05), (0, 0, 1.0), 118); lampe((-3, -5, 4), (0, 0, 1), 420, 1.5)
    f = TMP + '/affiche_face.png'; rend(f, 560, 560, N); w, h = 1500, 960; im = Image.new('RGB', (w, h), '#f7f0de'); d = ImageDraw.Draw(im); im.paste(Image.open(f).convert('RGB').resize((860, 860), Image.LANCZOS), (40, 50))
    d.rectangle((40, 50, 900, 910), outline='#17121f', width=10); d.rectangle((900, 50, w - 40, 910), fill='#f7f0de', outline='#17121f', width=10)
    d.ellipse((1010, 90, 1350, 430), fill='#f7f0de', outline='#c93a2e', width=34); encre = dict(coul='#17121f', gras=0)
    ecrit(im, 'RECULONS', 1180, 260, 56, **encre); ecrit(im, 'VOTEZ BOB', 1180, 520, 84, **encre); ecrit(im, 'pour un maximum\nde dynamite gratuite\nau magasin général', 1180, 690, 46, **encre); d.rectangle((960, 820, 1400, 838), fill='#c93a2e')
    e = TMP + '/affiche.png'; im.save(e)
    neuf(); fond((.95, .72, .5), .85); sol('#d08a52')
    for n, x, y, a in (('western_saloon', -5.2, 12, 0), ('western_banque', 4.8, 12.5, 0)): charge(n, ou=(x, y, 0), rz=a, perso=False, doux=0)
    boite((.1, .12, 1.5), (.26, .2, 5), mat('#6d4024', .85), biseau=.03)
    with Groupe() as G:
        boite((0, .02, 0), (2.62, .05, 1.70), mat('#8a5530', .85), biseau=.01); nappe(lambda u, v: Vector((-1.25 + 2.5 * u, -.03 - .015 * math.sin(u * 9), .8 - 1.6 * v)), image_mat(e), 40, 4)
        for x in (-1.2, 1.2):
            for z in (-.74, .74): boule((x, -.05, z), .035, mat('#4b4650', .4))
    G.placer((0, -.12, 1.72), (0, -4, 0), 1.)
    camera((-.35, -6.6, 1.5), (0, 0, 1.42), 72); lampe((-4, -6, 7), (0, 0, .6), 3., .08, '#ffeccb', 'SUN')
    photo('affiche', lambda im: ecrit(im, 'PAS MEILLEUR QUE LE SHÉRIF', 320, 590, 38))


def dauphin(visage, rz=0., mine='content'):
    """un dauphin en pâte avec le visage de tout le monde ; il saute vers la droite"""
    c, v = mat('#4f86b8', .5), mat('#cfe3ea', .6); P = []
    for i in range(23):
        t = i / 22; a = math.radians(205 - 150 * t); P.append((Vector((math.cos(a) * 1.0, 0, math.sin(a) * 1.0)), .05 + .27 * math.sin(math.pi * min(1, t * .62 + .02)) ** 1.1, a))
    n = 28; V = [tuple(p + Vector((math.cos(a) * r * math.cos(k * 2 * math.pi / n), r * .95 * math.sin(k * 2 * math.pi / n), math.sin(a) * r * math.cos(k * 2 * math.pi / n)))) for p, r, a in P for k in range(n)]
    F = [(i * n + k, i * n + (k + 1) % n, (i + 1) * n + (k + 1) % n, (i + 1) * n + k) for i in range(22) for k in range(n)]; maille('dauphin', V, F, c, perso=True)
    q = P[0][0]
    for s in (-1, 1): boule(q + Vector((-.10 - .10 * (s > 0), s * .10, -.10 + .10 * s)), (.27, .10, .07), c, rot=(0, -12 - 50 * (s > 0), 0), perso=True)
    h = P[12][0]; tour([(.17, 0), (.13, .14), (.07, .30), (.02, .38), (0, .385)], c, c=tuple(h * 1.14), rot=(0, -38, 0), perso=True); boule(P[13][0] * .86 + Vector((0, -.06, 0)), (.42, .25, .16), v, rot=(0, 5, 0), perso=True)
    for s in (-1, 1): boule(P[16][0] + Vector((-.02, s * .30, -.16)), (.24, .07, .10), c, rot=(0, -50, s * 10), perso=True)
    visage_seul(visage, (P[-1][0].x + .02, -.10, P[-1][0].z - .36), (0, 0, 28), 1.05, mine)


def dauphins(nom=None):
    """la paix, enfin"""
    neuf(); fond((.42, .72, 1.), 1.); boite((0, 26, 6), (90, .2, 60), mat('#58b4ee', .9, .45), biseau=0); blanc = mat('#ffffff', .9, .25)
    nappe(lambda u, v: Vector((-14 + 28 * u, 14 - 17 * v, .10 * math.sin(u * 34 + v * 9) + .08 * math.sin(v * 40))), mat('#1f7fc0', .3), 90, 60)
    for i, k in enumerate(('#e9574a', '#f2953c', '#ffe27a', '#6fbf6a', '#4d8fd6', '#9a62c4')): r = 6.0 - i * .27; tube([(r * math.cos(math.radians(a)), 12, r * math.sin(math.radians(a)) - .4) for a in range(0, 181, 9)], .15, mat(k, .8, .3))
    g = random.Random(4)
    for x, z, t in ((-4.6, 5.6, 1.), (3.9, 6.4, .9), (-1.0, 7.0, .7), (5.2, 3.2, .7), (-5.4, 2.6, .8)):
        for _ in range(7): boule((x + g.uniform(-.9, .9) * t, 15, z + g.uniform(-.2, .3) * t), g.uniform(.35, .6) * t, blanc)
    for x, z, k in ((-3.1, 4.5, '#c93a2e'), (2.9, 5.0, '#f2b63c'), (.9, 5.9, '#8d5bc0')):
        boule((x, 11, z), (.36, .36, .42), mat(k, .6)); boite((x, 11, z - .62), (.18, .18, .15), mat('#8a5530', .8)); [tube([(x + d, 11, z - .3), (x + d * .4, 11, z - .55)], .012, mat('#17121f')) for d in (-.22, .22)]
    for v, ou, rot, e in (('plant', (.15, 0, 1.35), (0, -14, 0), 1.0), ('blonde', (-2.25, 3.2, .75), (0, -30, 0), .8), ('violet', (2.45, 3.6, .8), (0, 6, 0), .8)):
        with Groupe() as G: dauphin(v)
        G.placer(ou, rot, e)
        for _ in range(26): a = g.uniform(0, 6.3); r = g.uniform(.1, .55) * e; boule((ou[0] - .9 * e + r * math.cos(a), ou[1] + r * math.sin(a) * .6, g.uniform(.0, .55) * e), g.uniform(.03, .085), blanc)
    for v, x, z in (('rouge', -1.35, .02), ('heros', 1.45, .06)): visage_seul(v, (x, -1.2, z), (0, 0, 14 if x < 0 else -14), .95, 'content')
    camera((0, -7.6, 2.0), (0, 0, 1.75), 58); lampe((-4, -6, 8), (0, 0, 1), 3.2, .08, '#fff4dc', 'SUN')
    n = nom or os.environ.get('NOM', 'JUSTIN'); photo('dauphins', lambda im: ecrit(im, 'QUAND %s FERME ENFIN\nSA CALICE DE GUEULE' % n, 320, 583, 36))


def filtre(nom=None):
    """selfie dans le noir sur un chantier, avec un filtre qui fait une mâchoire carrée"""
    neuf(); fond((.05, .05, .09), .25); boite((0, 4, 1), (30, .2, 20), mat('#14121c', .95), biseau=0)
    peau, tissu, vert, gris = mat('#a86f4c', .7), mat('#8a2f28', .85), mat('#5f9a35', .8), mat('#e6e0cc', .6)
    maille('torse', [(x * w, y * d, z) for z, w, d in ((-1.4, 1.02, .5), (-.35, 1.06, .5), (.02, .55, .34)) for x, y in ((-1, -1), (1, -1), (1, 1), (-1, 1))], [(i * 4 + k, i * 4 + (k + 1) % 4, i * 4 + 4 + (k + 1) % 4, i * 4 + 4 + k) for i in range(2) for k in range(4)] + [(3, 2, 1, 0), (8, 9, 10, 11)], tissu, perso=True, biseau=.14)
    tour([(.30, -.2), (.33, .30)], peau, perso=True)
    for s in (-1, 1):
        for m, l, y in ((vert, .15, -.55), (gris, .075, -.66)): tube([(s * .42, y + .28, .04), (s * .60, y - .02, -.35), (s * .60, y - .02, -1.4)], l, m, perso=True)
        boite((s * .27, -.44, .05), (.40, .07, .20), tissu, rot=(20, s * 28, s * 16), perso=True)
    t = visage_seul('brune', (0, -.12, .12), (-3, 5, 7), 1.18)
    with Groupe() as G:
        boite((0, -.13, .035), (.66, .46, .26), peau, biseau=.07, perso=True)
        for x in (-.055, .055): boule((x, -.365, -.02), (.062, .03, .052), peau, perso=True)
    G.placer((0, -.12, .12), (-3, 5, 7), 1.18)
    camera((.25, -4.6, .34), (0, 0, .16), 84); lampe((-.5, -3.6, .9), (0, 0, .45), 42, .3, '#ffd9b0'); lampe((2.4, -1.2, 1.4), (0, 0, .4), 20, .4, '#7f9be0')
    n = nom or os.environ.get('NOM', 'Justin')
    def bande(im):
        d = ImageDraw.Draw(im, 'RGBA'); d.rectangle((0, 474, T, 622), fill=(12, 9, 18, 190)); f = ImageFont.truetype(POLICE.replace('ExtraBold', 'Medium'), 25)
        d.multiline_text((T / 2, 548), "La vie quand %s (alias le pas bon, le roux,\nle nain, le gobelin qui fait 4 pommes,\nle gros bot, le méga bot, le p'tit nain roux)\nferme sa calice" % n, font=f, fill='#ffffff', anchor='mm', align='center', spacing=6)
        x, y = 350, 226; d.polygon([(x, y - 26), (x + 5, y - 5), (x + 26, y), (x + 5, y + 5), (x, y + 26), (x - 5, y + 5), (x - 26, y), (x - 5, y - 5)], fill='#ffffff')
    photo('filtre', bande)


def vignette(nom, t=150):
    """le portrait d'un modèle du jeu, cadré tout seul"""
    neuf(); fond((1, 1, 1), .75); c = charge(nom, rz=18); bpy.context.view_layer.update(); O = [o for k, o in c.items() if o.type == 'MESH' and not o.hide_render]; q = [o for o in O if o.name.split('.')[0] == 'tete'] or O
    if nom == 'caisse': visage_seul('rouge', (.10, -.34, .20), (0, 0, 18), .95, 'content')
    P = [o.matrix_world @ Vector(b) for o in q for b in o.bound_box]; a, b = (Vector([f(p[i] for p in P) for i in range(3)]) for f in (min, max)); m, r = (a + b) / 2, max(b.x - a.x, b.z - a.z) * (.42 if nom in ('gobelin', 'pieuvre', 'follet') else .60)
    boite((m.x, b.y + r * 3, m.z), (r * 40, .1, r * 40), mat('#6f5a86', .9, .25), biseau=0); camera((m.x, a.y - r * 6, m.z + r * .5), m, 18 / (r / (m.y - a.y + r * 6))); lampe((m.x - r * 3, a.y - r * 4, m.z + r * 4), m, 60 * r * r + 40 * r, r * 2); f = '%s/tuile_%s.png' % (TMP, nom); rend(f, t, t, max(N, 10)); return Image.open(f).convert('RGB').resize((t, t), Image.LANCZOS)


RANGS = (('S', '#f2776b', ('caisse', 'caisse', 'caisse')), ('A', '#f5b06a', ('gobelin', 'follet', 'squelette')), ('B', '#f7dc74', ('micacael', 'ogre', 'pieuvre', 'cheval_bai')), ('C', '#e6ee7c', ('citoyenne_poule',)), ('D', '#a9d873', ('dragon', 'maitre_forge', 'peintre')))


def rangs():
    """le classement des ennemis, avis très objectif"""
    im = Image.new('RGB', (T, T), '#2b2338'); d = ImageDraw.Draw(im); V = {n: vignette(n) for _, _, L in RANGS for n in dict.fromkeys(L)}; h = 106
    d.text((22, 45), 'Les ennemis, du meilleur au pire', font=ImageFont.truetype(POLICE, 33), fill='#fbf1d8', anchor='lm')
    for i, (l, c, L) in enumerate(RANGS):
        y = 88 + i * h; d.rectangle((16, y, T - 16, y + h), fill='#1d1727', outline='#0e0a14', width=5); d.rectangle((16, y, 16 + h, y + h), fill=c, outline='#0e0a14', width=5); ecrit(im, l, 16 + h / 2, y + h / 2, 52, '#17121f', gras=0)
        for k, n in enumerate(L): im.paste(V[n].resize((h - 9, h - 9), Image.LANCZOS), (16 + h + 3 + k * (h - 4), y + 5))
    im.save(SORTIE + '/rangs.jpg', quality=90, subsampling=0); print('OK rangs', flush=True)


def fusil():
    """un gala ; quelqu'un a prononcé le mot"""
    neuf(); fond((.30, .26, .62), .55); sol('#3a2c5a'); boite((0, 9, 3), (40, .2, 14), mat('#2c2352', .95), biseau=0)
    for x, z, k in ((-3.1, 3.0, '#5aa7f0'), (-1.2, 3.5, '#f08ad0'), (1.4, 3.3, '#5aa7f0'), (3.2, 2.7, '#ffc46a')): boule((x, 8, z), .42, mat(k, .5, 2.2))
    gars('citoyen_dandy', 'brune', ou=(.05, 0, 0), rz=-4, tete=(2, 0, 2), cou=.84)
    for c, v, x, y, rz in (('bandit_fusil', 'heros', -1.35, 1.3, 14), ('bandit_revolver', 'blonde', 1.35, 1.2, -14), ('citoyenne_mamie', 'ancien', -.62, 2.1, 8), ('bandit_dynamite', 'violet', .75, 2.2, -8), ('sherif', 'rouge', 2.5, 2.3, -20), ('bandit_fusil', 'os', -2.6, 2.5, 20)): gars(c, v, ou=(x, y, 0), rz=rz, tete=(0, 0, 0), cou=.82, doux=0)
    gars('citoyen_barman', 'rouge', ou=(-1.05, -1.75, -.05), rz=160, tete=(0, 0, 0), cou=.82, doux=0)
    camera((.1, -6.2, 1.45), (0, 0, 1.12), 68); lampe((-4, -5, 6), (0, 0, 1), 380, 1.5, '#e6d2ff'); lampe((3, -4, 3), (0, 0, 1), 160, 1., '#ffd9a8')
    photo('fusil', lambda im: ecrit(im, "T'AS-TU DIT « FUSIL » ?", 320, 585, 46))


def boule_magique():
    """on a demandé un chevalier sur son cheval à la boule de cristal qui dessine"""
    ims = []
    for i in range(2):
        neuf(); fond((.95, .78, .55) if not i else (.8, .72, .95), .85); sol('#d08a52' if not i else '#8f7bb8'); boite((0, 6, 5), (40, .2, 20), mat('#f4c878' if not i else '#b7a4dc', .9, .15), biseau=0)
        if not i:
            tour([(0, 0), (.62, 0), (.55, .12), (.30, .22), (.28, .34), (0, .34)], mat('#8a5530', .7), c=(-1.0, -.4, 0)); boule((-1.0, -.4, .86), .58, mat('#a77fe0', .15, .35)); visage_seul('violet', (-1.0, -.98, .55), (0, 0, 10), .55, 'content')
            gars('guerrier', 'heros', ou=(.95, 0, 0), rz=-32, tete=(0, 0, -6), cou=.84, cache=('bouclier',)); camera((0, -6.4, 1.3), (0, 0, .92), 100)
        else:
            c = gars('guerrier', 'heros', ou=(0, 0, 0), rz=14, tete=(0, 12, 0), cou=.84, cache=('bouclier',)); visage_seul('heros', (.62, .1, .95), (0, 28, -14), .8, 'content'); visage_seul('heros', (-.60, .1, 1.05), (0, -30, 20), .7)
            with Groupe() as G: charge('cheval_bai')
            G.placer((-.1, .15, 1.62), (0, 0, 42), .60)
            peau = mat('#e6ad84', .7); boule((.80, -.72, .62), (.17, .10, .17), peau, perso=True)
            for k in range(9): a = math.radians(-100 + 25 * k); tube([(.80 + .12 * math.sin(a), -.74, .62 + .12 * math.cos(a)), (.80 + .38 * math.sin(a), -.78, .62 + .38 * math.cos(a))], .038, peau, perso=True)
            camera((0, -7.2, 1.6), (0, 0, 1.52), 62)
        lampe((-4, -6, 7), (0, 0, .6), 3., .08, '#ffeccb', 'SUN'); w = int(T * Q); s = '%s/magie_%d.png' % (TMP, i); rend(s, w, w // 2, N); ims.append(Image.open(s).convert('RGB').crop((4, 4, w - 4, w // 2 - 4)).resize((T, T // 2), Image.LANCZOS))
    im = Image.new('RGB', (T, T)); [im.paste(p, (0, i * T // 2)) for i, p in enumerate(ims)]; ImageDraw.Draw(im).rectangle((0, T // 2 - 4, T, T // 2 + 3), fill='#17121f')
    ecrit(im, '« DESSINE UN CHEVALIER SUR SON CHEVAL »', 320, 288, 25); ecrit(im, 'VIOLÀ VORTE\nCHVEALEIR', 128, 586, 32); im.save(SORTIE + '/boule_magique.jpg', quality=88, subsampling=0); print('OK boule_magique', flush=True)


def direct():
    """le sage est en direct et ne comprend pas ce qui se passe"""
    neuf(); fond((.9, .85, .75), .7); boite((0, 2.2, 1), (20, .2, 12), mat('#b9b98f', .95), biseau=0)
    for x, z, w, h, k in ((-1.15, 1.75, 1.0, .75, '#d9b07c'), (1.35, 1.95, .8, .8, '#2b2338'), (1.25, .85, .6, .5, '#d9b07c')): boite((x, 2.05, z), (w, .08, h), mat(k, .8)); boite((x, 2.0, z), (w - .16, .06, h - .16), mat('#efe6cf', .9), biseau=0); boule((x - .1, 1.97, z - .05), (.14, .03, .18), mat('#c9764a', .8)); boule((x + .13, 1.97, z - .08), (.10, .03, .14), mat('#6fae9a', .8))
    gars('citoyen_fermier', 'plant', ou=(.12, 0, 0), rz=0, tete=(4, 0, 0), cou=.84, taille=1.1); camera((.05, -4.6, 1.2), (.02, 0, 1.02), 100); lampe((-2, -5, 3), (0, 0, 1), 260, 2., '#fff0dc')
    def mots(im):
        d = ImageDraw.Draw(im, 'RGBA'); g = ImageFont.truetype(POLICE, 21); f = ImageFont.truetype(POLICE.replace('ExtraBold', 'Medium'), 23)
        for i, (n, v, t) in enumerate((('josee_quete', 'blonde', 'Allô'), ('heros_du_93', 'heros', 'Première !'), ('prof_violet', 'violet', 'PAIX ET AMOUR, VIEUX SAGE'), ('caisse_no_4', 'rouge', 'Je vais manger ta casquette'))):
            y = 322 + i * 78; a = Image.open('%s/visage_%s.png' % (os.path.join(RACINE, 'Content', 'Arc', 'Telephone'), v)).resize((56, 56), Image.LANCZOS); im.paste(a, (14, y), a); d.text((82, y + 14), n, font=g, fill='#ffffff', anchor='lm', stroke_width=2, stroke_fill='#17121f'); d.text((82, y + 42), t, font=f, fill='#ffffff', anchor='lm', stroke_width=2, stroke_fill='#17121f')
        c = Image.open(os.path.join(RACINE, 'Content', 'Arc', 'Telephone', 'coeur_plein.png')); q = random.Random(5)
        for i in range(15): k = q.randint(20, 46); e = c.resize((k, k), Image.LANCZOS); im.paste(e, (int(548 + q.uniform(-1, 1) * 34 + i % 2 * 24), 600 - i * 23 - k // 2), e)
        d.rounded_rectangle((16, 16, 146, 54), 9, fill='#c93a2e', outline='#17121f', width=3); d.text((81, 35), 'EN DIRECT', font=g, fill='#ffffff', anchor='mm')
    photo('direct', mots)


def langue():
    """grosse mèche, éclairage rose, un doigt sur la langue"""
    neuf(); fond((1, .8, .9), .55); boite((0, 3, 0), (20, .1, 20), mat('#fff6fa', .9, .5), biseau=0); noir, rose, peau = mat('#231a2c', .5), mat('#c2286a', .35), mat('#d9674e', .7)
    boule((0, .35, -.62), (1.25, .5, .75), noir, perso=True); visage_seul('heros', (0, 0, -.05), (2, 0, 0), 1.25)
    boite((0, -.10, .80), (.92, .72, .17), noir, biseau=.06, perso=True)
    for i in range(9): x = .42 - i * .105; tube([(x, .1, .84), (x - .05, -.28, 1.12 + .05 * (i % 2)), (x - .36, -.42, 1.10 - .02 * i), (x - .52, -.42, .86 - .035 * i)], .075, rose if i % 3 == 1 else noir, perso=True)
    tube([(.42, -1.0, -.75), (.22, -.95, -.35), (.08, -.86, -.02), (.05, -.80, .10)], .085, mat('#e6ad84', .7), perso=True); boule((.05, -.885, .09), (.05, .02, .06), mat('#f7d3bb', .5), perso=True)
    camera((0, -5.2, .40), (0, 0, .42), 92); lampe((-3, -4, 3), (0, 0, .4), 260, 1.2, '#ff8fc0'); lampe((3, -3, 1), (0, 0, .4), 150, 1., '#ff4f96')
    photo('langue')


def camion():
    """la caravane a une face, et de grandes dents"""
    neuf(); fond((.95, .72, .5), .85); sol('#d08a52'); bois, noir = mat('#7a4630', .85), mat('#2b2338', .6)
    charge('western_banque', ou=(4.5, 13, 0), perso=False, doux=0)
    boite((-1.15, .9, 1.05), (2.2, 1.7, 1.5), bois, rot=(0, 0, 28), biseau=.08); boite((-1.05, .7, 1.95), (2.0, 1.5, .5), mat('#efe0bd', .9), rot=(0, 0, 28), biseau=.18)
    for x, y in ((-1.45, -.25), (.62, .45)): tour([(0, -.10), (.44, -.10), (.44, .10), (0, .10)], noir, c=(x, y, .44), rot=(90, 0, 28)); tour([(0, -.14), (.17, -.14), (.17, .14), (0, .14)], mat('#e0a93a', .5), c=(x, y - .02, .44), rot=(90, 0, 28))
    with Groupe() as G:
        visage_seul('violet', (0, 0, 0), (0, 0, 0), 1.8)
        for x in (-.135, .135): boite((x, -.90, .30), (.25, .12, .30), mat('#fff8e6', .4), biseau=.03, perso=True)
    G.placer((.28, -.45, .42), (0, 0, 22), 1.)
    tube([(1.05, -.2, .5), (1.5, -.7, .62), (1.62, -1.0, .85)], .12, mat('#8b8894', .3)); boule((1.62, -1.02, .93), (.085, .085, .03), noir)
    camera((.1, -6.8, 1.5), (-.15, 0, 1.12), 58); lampe((-4, -6, 7), (0, 0, .6), 3., .08, '#ffeccb', 'SUN')
    def mots(im):
        ecrit(im, 'MON CHUM', 165, 585, 52); d = ImageDraw.Draw(im); x, y, r = 375, 583, 40; d.ellipse((x - r, y - r, x + r, y + r), fill='#ffd23f', outline='#17121f', width=4)
        for s in (-1, 1): d.arc((x + s * 17 - 12, y - 14, x + s * 17 + 12, y + 2), 0, 180, fill='#17121f', width=4); d.rectangle((x + s * 17 - 7, y - 3, x + s * 17 + 7, y + 30), fill='#4da3e8')
        d.ellipse((x - 8, y + 8, x + 8, y + 26), fill='#7a2a22')
    photo('camion', mots)


def eclair(d, a, b, g, larg=9, n=9):
    P = [(a[0] + (b[0] - a[0]) * i / n + (g.uniform(-22, 22) if 0 < i < n else 0), a[1] + (b[1] - a[1]) * i / n + (g.uniform(-22, 22) if 0 < i < n else 0)) for i in range(n + 1)]
    d.line(P, fill='#e08a1e', width=larg + 8, joint='curve'); d.line(P, fill='#ffe27a', width=larg, joint='curve'); return P


def architecte():
    """il a posé une planche, et il veut que ça se sache"""
    neuf(); fond((.08, .06, .08), .5); boite((0, 5, 2), (30, .2, 20), mat('#17121f', .95), biseau=0)
    for x, y, h in ((-1.9, .9, 1.9), (-1.35, 1.4, 1.5), (1.9, .9, 2.0), (1.35, 1.4, 1.6), (-.7, 1.7, 1.5), (.7, 1.7, 1.5)): flamme((x, y, 0), h)
    gars('citoyen_mineur', 'brune', ou=(0, 0, 0), rz=0, tete=(-4, 0, 0), cou=.84, taille=1.12); camera((0, -5.6, 1.25), (0, 0, 1.30), 84); lampe((-2.5, -4, 1), (0, 0, 1), 170, 1., '#ffc46a'); lampe((2.5, -4, 3), (0, 0, 1), 150, 1., '#ffd9a8')
    def mots(im):
        d = ImageDraw.Draw(im); g = random.Random(8)
        for a, b in (((120, 120), (20, 380)), ((60, 60), (0, 200)), ((520, 120), (625, 370)), ((590, 60), (640, 220)), ((90, 150), (150, 330)), ((560, 150), (500, 320))): eclair(d, a, b, g, 5)
        ecrit(im, "JE SUIS UN TABARNAK", 320, 48, 46, '#ffd23f', '#a83a12', gras=6); ecrit(im, "D'ARCHITECTE", 320, 118, 76, '#ffd23f', '#a83a12', gras=8)
        from PIL import ImageFilter, ImageChops
        h = Image.new('RGB', im.size); e = ImageDraw.Draw(h)
        for x, y in YEUX: e.ellipse((x - 20, y - 15, x + 20, y + 15), fill='#ffe27a'); e.polygon([(x - 150, y), (x, y - 6), (x + 150, y), (x, y + 6)], fill='#ffb52e')
        im.paste(ImageChops.add(ImageChops.add(im, h.filter(ImageFilter.GaussianBlur(12))), h.filter(ImageFilter.GaussianBlur(3)))); e = ImageDraw.Draw(im)
        for x, y in YEUX: e.ellipse((x - 14, y - 10, x + 14, y + 10), fill='#fffbe0')
    photo('architecte', mots)


YEUX = ((270, 289), (371, 289))


def chien():
    """il est rentré tout seul dans le saloon ; personne ne pose de question"""
    neuf(); fond((.55, .5, .55), .5); sol('#8f8a86'); boite((1.2, 2.0, 1.5), (3.2, .3, 4), mat('#cfc6b8', .9), rot=(0, 0, -8), biseau=.02); boite((-2.6, 3.6, 1.5), (5, .3, 4), mat('#7a6d74', .95), biseau=0)
    poil, blanc = mat('#b5763f', .8), mat('#efe0cc', .85); tour([(0, 0), (.36, 0), (.42, .24), (.37, .24), (.32, .06), (0, .06)], mat('#6fae9a', .4), c=(-1.55, 1.7, 0))
    with Groupe() as G:
        boule((0, -.45, .92), (.40, .48, .42), poil, perso=True); boule((0, .15, .95), (.32, .62, .32), poil, perso=True); boule((0, .68, .96), (.36, .38, .37), poil, perso=True); boule((0, -.80, .82), (.20, .16, .22), blanc, perso=True)
        for s in (-1, 1): tube([(s * .25, -.55, .85), (s * .29, -.58, .45), (s * .29, -.60, .06)], .115, poil, perso=True); boule((s * .29, -.68, .07), (.13, .18, .08), blanc, perso=True); tube([(s * .24, .75, .90), (s * .30, .98, .50), (s * .27, .82, .06)], .115, poil, perso=True); boule((s * .27, .74, .07), (.12, .17, .08), poil, perso=True)
        tube([(0, 1.0, 1.1), (.02, 1.22, 1.35), (.0, 1.12, 1.55)], .07, poil, perso=True); tube([(0, -.55, 1.05), (0, -.68, 1.38)], .26, poil, perso=True); visage_seul('heros', (0, -.70, 1.26), (0, 0, -20), 1.12)
    G.placer((.12, 0, 0), (0, 0, 32), 1.)
    camera((0, -6.6, 2.0), (.05, 0, 1.03), 84); lampe((-2.5, -5, 4), (0, 0, 1), 260, 1., '#ffe6cc')
    photo('chien')


def plan():
    """il dessine un escalier, l'autre monte dedans depuis ce matin"""
    neuf(); fond((.45, .7, 1.), .95); boite((0, 24, 6), (90, .2, 60), mat('#63b8ee', .9, .4), biseau=0); sol('#d08a52'); bois = [mat(k, .85) for k in ('#8a5530', '#7a4630')]
    for i in range(16): boite((-1.75 + i * .06, 1.6 + i * .42, .16 + i * .27), (2.9, .46, .30), bois[i % 2], biseau=.03)
    gars('gobelin' if False else 'bandit_revolver', 'rouge', ou=(-1.55, 3.0, 1.32), rz=172, tete=(0, 0, 0), cou=.84, doux=0)
    for x, y, h in ((-2.6, .9, 3.6), (2.35, 1.2, 4.2), (2.85, .4, 2.8)):
        for k in range(int(h / .5)): tour([(.12, 0), (.145, .03), (.125, .08), (.125, .42), (.145, .47), (.12, .5)], mat('#6fae3f', .6), c=(x + .03 * k, y, k * .5))
    gars('guerrier', 'heros', ou=(.75, -.4, 0), rz=-14, tete=(0, 6, -6), cou=.84, taille=1.08, ech=1.12, mine='content', cache=('arme', 'bouclier', 'epee'))
    e = Image.new('RGB', (900, 640), '#2f6fc4'); d = ImageDraw.Draw(e); c = '#dff0ff'; d.rectangle((24, 24, 875, 615), outline=c, width=8); [d.line((24 + i * 85, 24, 24 + i * 85, 615), fill='#4a86d6', width=3) for i in range(1, 10)]; [d.line((24, 24 + i * 85, 875, 24 + i * 85), fill='#4a86d6', width=3) for i in range(1, 7)]
    P = [(110, 540)]; [P.extend([(110 + i * 75, 540 - (i + 1) * 58), (185 + i * 75, 540 - (i + 1) * 58)]) for i in range(7)]; d.line(P + [(635, 540), (110, 540)], fill='#ffffff', width=12, joint='curve'); d.text((250, 110), 'ESCALIER', font=ImageFont.truetype(POLICE, 78), fill='#ffffff', anchor='mm'); d.text((250, 175), '(encore)', font=ImageFont.truetype(POLICE, 44), fill='#ffffff', anchor='mm'); e.save(TMP + '/plan_bleu.png')
    with Groupe() as G: nappe(lambda u, v: Vector((-.62 + 1.24 * u, -.10 * math.sin(u * math.pi) - .02, .44 - .88 * v)), image_mat(TMP + '/plan_bleu.png'), 24, 6, epais=.012)
    G.placer((.06, -1.15, .70), (-14, 8, -6), 1.)
    with Groupe() as G: tour([(0, 0), (.05, .10), (.05, .62), (0, .62)], mat('#f2b63c', .6)); tour([(.055, .62), (.055, .74), (0, .76)], mat('#e9574a', .6)); tour([(0, -.01), (.02, .03), (0, .03)], mat('#17121f', .6))
    G.placer((1.42, -1.0, .78), (0, -24, 0), 1.)
    camera((0, -6.4, 1.55), (.05, 0, 1.18), 66); lampe((-4, -6, 7), (0, 0, .6), 3., .08, '#ffeccb', 'SUN')
    photo('plan')


def bruh():
    """oh my god, bruh : les deux mains sur la tête"""
    neuf(); fond((1, .9, .9), .7); boite((0, 3, 0), (20, .1, 20), mat('#f2776b', .9, .35), biseau=0); peau, manche = mat('#e6ad84', .7), mat('#3f8f4f', .8)
    with Groupe() as G: visage_seul('heros', (0, 0, 0), (2, 0, 0), 1.25)
    G.placer((0, 0, 0), (0, 0, 0), 1.); boule((0, .35, -.62), (1.0, .45, .75), manche, perso=True)
    for s in (-1, 1):
        tube([(s * .85, .1, -.5), (s * 1.08, -.1, .10), (s * .74, -.30, .60)], .13, manche, perso=True); boule((s * .60, -.40, .72), (.16, .13, .15), peau, perso=True)
        for k in range(4): tube([(s * .56, -.46, .66 + k * .075), (s * .40, -.56, .69 + k * .085), (s * .25, -.55, .71 + k * .09)], .045, peau, perso=True)
    camera((0, -4.6, .30), (0, 0, .36), 72); lampe((-3, -4, 3), (0, 0, .4), 260, 1.2)
    def mots(im):
        c = im.copy(); w = Image.new('RGB', im.size)
        for k in range(10): z = 1 + .02 * (9 - k); q = c.resize((int(T * z), int(T * z)), Image.LANCZOS).crop((int(T * (z - 1) / 2), int(T * (z - 1) / 2), int(T * (z - 1) / 2) + T, int(T * (z - 1) / 2) + T)); w = q if not k else Image.blend(w, q, 1 / (k + 1))
        m = Image.new('L', im.size, 255); ImageDraw.Draw(m).ellipse((60, 60, 580, 600), fill=0)
        from PIL import ImageFilter
        im.paste(w, (0, 0), m.filter(ImageFilter.GaussianBlur(50))); ecrit(im, 'OH MY GOD', 320, 52, 78); ecrit(im, 'BRUH', 320, 574, 104, gras=8)
    photo('bruh', mots)


def fonds():
    """les fonds en image des messages : seul le milieu se voit (640 x 330 à 640 x 640)"""
    from PIL import ImageFilter
    def garde(nom, flou): photo('fond_' + nom, lambda im: (im.paste(im.filter(ImageFilter.GaussianBlur(flou))), im.paste(Image.blend(im, Image.new('RGB', im.size, '#17121f'), .28))))
    neuf(); fond((.5, .16, .10), .8); sol('#4a2a2c')
    for x in (-3, -1, 1, 3): charge('mur', ou=(x, 3.2, 0), perso=False, doux=0)
    for i in range(9): flamme((-2.4 + i * .6, 1.0 + i % 3 * .6, 0), 1.5 + i % 2 * .7)
    camera((0, -5.6, 1.2), (0, 0, 1.1), 62); lampe((0, -3, 3), (0, 1, .5), 220, 1.5, '#ff9a4a'); garde('lave', 1.5)
    neuf(); fond((.95, .62, .42), .8); sol('#c97f4a')
    for n, x, y in (('western_saloon', -3.4, 9), ('western_banque', 4.2, 9.5)): charge(n, ou=(x, y, 0), perso=False, doux=0)
    camera((0, -6, 1.5), (0, 0, 1.6), 46); lampe((-5, -5, 5), (0, 0, 0), 3., .06, '#ffb87a', 'SUN'); garde('ville', 2.)
    neuf(); fond((.8, .7, .6), .6); sol('#8a6a4a'); g = random.Random(2)
    for z in range(5):
        for i in range(5): charge('caisse', ou=(-1.9 + i * .87 + (z % 2) * .2, .6 + g.uniform(-.06, .06), z * .80), rz=g.uniform(-9, 9), perso=False, doux=0)
    camera((0, -6, 1.7), (0, 0, 1.7), 62); lampe((-3, -5, 5), (0, 0, 1), 420, 1.5); garde('caisses', 1.)
    im = Image.new('RGB', (T, T)); d = ImageDraw.Draw(im); g = random.Random(6)
    for y in range(T): k = y / T; d.line((0, y, T, y), fill=(int(28 + 70 * k), int(22 + 40 * k), int(66 + 80 * k)))
    for _ in range(170): x, y, r = g.uniform(0, T), g.uniform(0, T), g.choice((1, 1, 2, 3)); d.ellipse((x - r, y - r, x + r, y + r), fill=g.choice(('#ffffff', '#ffe9b0', '#cfe3ff')))
    d.ellipse((470, 150, 580, 260), fill='#ffe9b0', outline='#17121f', width=4); d.ellipse((500, 185, 520, 205), fill='#e8cf90'); d.ellipse((535, 215, 550, 230), fill='#e8cf90'); im.save(SORTIE + '/fond_etoiles.jpg', quality=88, subsampling=0); print('OK etoiles')


def noir():
    """le carré noir qui revient quand on défile trop longtemps : noir_0 (rien) à noir_5. Ne rien expliquer : une forme, des vestiges, jamais d'objet reconnaissable"""
    import numpy as np; from PIL import ImageFilter
    g = np.random.default_rng(3); yy, xx = np.mgrid[0:T, 0:T] / T - .5; bord = np.clip(1.15 - 1.5 * np.hypot(xx, yy), 0, 1)[..., None]
    def sombre(nom, im, force):
        a = np.asarray(im.filter(ImageFilter.GaussianBlur(2.2)).convert('L')).astype('f4')[..., None] / 255 if im else np.zeros((T, T, 1), 'f4')
        a = a * force * bord + .018 + g.normal(0, .006, (T, T, 1)); Image.fromarray((np.clip(a * np.array([.86, .88, 1.]), 0, 1) * 255).astype('u1')).save('%s/%s.jpg' % (SORTIE, nom), quality=93, subsampling=0); print('OK', nom, flush=True)
    sombre('noir_0', None, 0)
    def forme(y, x=0.):
        """quelqu'un, ou pas : grand, sans visage"""
        n = mat('#000000', 1.); tour([(0, 0), (.36, 0), (.30, .7), (.25, 1.3), (.30, 1.72), (.24, 1.86), (.10, 1.95), (.09, 2.02), (0, 2.02)], n, c=(x, y, 0)); boule((x + .03, y, 2.20), (.17, .17, .22), n, rot=(0, 9, 0))
        for s in (-1, 1): tube([(x + s * .27, y, 1.74), (x + s * .36, y - .03, 1.2), (x + s * .31, y - .05, .62)], .065, n)
    def vestiges():
        p = mat('#77727c', .95)
        for x, y, h, r in ((-2.1, 3.2, 3.4, 0), (-1.25, 5.4, 2.0, 5), (1.45, 5.2, 3.9, 0), (2.3, 3.0, 1.5, -7), (.3, 9, 3.0, 0), (-3.1, 8, 4.2, 3), (3.4, 8.5, 2.6, 0)):
            tour([(0, 0), (.42, 0), (.42, .16), (.30, .24), (.27, h), (.20, h + .10), (0, h - .05)], p, c=(x, y, 0), rot=(r, r, 0), seg=14); boite((x, y, .05), (1.0, 1.0, .2), p, rot=(0, 0, 9 * x))
        boite((1.0, 5.2, 4.05), (1.5, .6, .34), p, rot=(0, 7, 0)); tour([(0, 0), (.27, 0), (.27, 1.7), (0, 1.8)], p, c=(-.9, 2.6, .27), rot=(90, 0, 62), seg=14)
        for i in range(12): boite((g.uniform(-3, 3), g.uniform(1.5, 7), .08), tuple(g.uniform(.12, .42, 3)), p, rot=tuple(g.uniform(0, 90, 3)))
    # (vestiges, forme en y, x, force)
    for i, v, y, x, f in ((1, 0, 7.5, .5, .20), (2, 1, 7.0, .45, .34), (3, 1, None, 0, .46), (4, 1, 3.2, .35, .46), (5, 1, -1.9, .1, .42)):
        neuf(); fond((.5, .5, .6), .10); sol('#4b4852'); boite((0, 16, 6), (60, .2, 40), mat('#8c8a99', 1., .20), biseau=0)
        if v: vestiges()
        if y is not None: forme(y, x)
        camera((0, -5.5, 1.35), (0, 0, 1.55), 40); lampe((-3, 12, 7), (0, 3, 0), 900, 4., '#cfd6ff'); s = '%s/noir_%d.png' % (TMP, i); w = int(T * Q); rend(s, w, w, N, encre=False); sombre('noir_%d' % i, Image.open(s).convert('RGB').resize((T, T), Image.LANCZOS), f)


def croix(x, y, t=.5, c='#c93a2e'):
    """un X peint par terre"""
    for a in (42, -48): boite((x, y, .02), (t * 2, t * .34, .03), mat(c, .8, .35), biseau=.01, rot=(0, 0, a))


def desert():
    neuf(); fond((.98, .74, .5), .85); sol('#dfa062')
    for n, x, y, e in (('desert_butte_1', -11, 26, 1), ('desert_butte_2', 12, 28, 1), ('desert_cactus_1', -3.6, 6.5, 1), ('desert_rocher_1', 4.6, 9, .8)): charge(n, ou=(x, y, 0), perso=False, doux=0, ech=e)


def piste_eolienne():
    """selfie devant l'éolienne : le X est derrière lui, il dit qu'il n'a rien enterré"""
    desert(); charge('desert_eolienne', ou=(1.1, 13.5, 0), rz=-15, perso=False, doux=0); croix(-1.15, 3.1, .62)
    boite((-1.95, 3.5, .10), (.7, .5, .22), mat('#b9713a', .95), biseau=.09, rot=(0, 0, 20)); boite((-1.95, 3.5, .62), (.055, .055, 1.0), mat('#8a5530', .8), rot=(8, 12, 0))
    gars('citoyen_mineur', 'rouge', ou=(.42, .0, 0), rz=-6, tete=(-4, 4, 4), cou=.86, taille=1.12, mine='content', cache=('arme',))
    camera((-.35, -2.9, 1.45), (.02, 1.5, 1.22), 30); lampe((-5, -6, 8), (0, 0, 0), 3.4, .06, '#ffe2b8', 'SUN'); photo('piste_eolienne')


def piste_job():
    """un gars louche et sa pancarte : une job, pas de questions"""
    neuf(); fond((.95, .72, .5), .75); sol('#d08a52')
    charge('western_saloon', ou=(-3.6, 10.5, 0), perso=False, doux=0); charge('western_chariot', ou=(2.0, 3.6, 0), rz=25, perso=False, doux=0)
    gars('citoyen_dandy', 'violet', ou=(.0, .4, 0), rz=8, tete=(4, 0, -8), cou=.88, taille=1.05, chapeau=False, cache=('bras_g', 'bras_d', 'main_g', 'main_d'))
    peau, manche = mat('#8d6bb5', .7), mat('#3c3350', .8)
    boite((0, -.42, .52), (1.62, .06, .78), mat('#c99a62', .95), biseau=.02, rot=(-6, 0, 0))
    for k in (-1, 1): tube([(k * .34, .30, .82), (k * .74, .02, .70), (k * .80, -.36, .58)], .10, manche, perso=True); boule((k * .80, -.47, .56), (.12, .10, .13), peau, perso=True)
    camera((0, -5.2, 1.35), (0, 0, .95), 62); lampe((-5, -6, 8), (0, 0, 0), 3.2, .06, '#ffe2b8', 'SUN')
    photo('piste_job', lambda im: [ecrit(im, 'JOB', 320, 396, 58, '#17121f', '#c99a62', gras=0), ecrit(im, '20 PIÈCES', 320, 448, 40, '#17121f', '#c99a62', gras=0), ecrit(im, 'PAS DE QUESTIONS', 320, 490, 27, '#17121f', '#c99a62', gras=0)])


def piste_carcasse():
    """photo de vacances devant la carcasse ; derrière, deux bandits partent avec ses bagages"""
    desert(); charge('desert_carcasse', ou=(-.6, 8.2, 0), rz=12, perso=False, doux=0)
    for n, x, y, r in (('bandit_revolver', 1.75, 4.3, 62), ('bandit_dynamite', 2.75, 5.1, 70)): gars(n, 'os', ou=(x, y, 0), rz=r, chapeau=True)
    charge('western_bagages', ou=(1.35, 3.5, 0), rz=20, perso=False, doux=0, ech=.8)
    gars('citoyenne_mamie', 'blonde', ou=(-.45, .1, 0), rz=6, tete=(-3, -4, -4), cou=.84, taille=1.12, mine='content')
    camera((.25, -3.0, 1.75), (.12, 1.5, 1.02), 32); lampe((-5, -6, 8), (0, 0, 0), 3.4, .06, '#ffe2b8', 'SUN'); photo('piste_carcasse')


# ------------------------------------------------------------------ « Les Aventuriers 5 », le film que tout le monde a vu dans notre univers : aucun nom, aucun costume, aucune image d'un vrai film
def arme(nom, ou, rot=(0, 0, 0), ech=1., part='arme'):
    """seulement l'arme d'un personnage, centrée sur ou"""
    O = charge(nom, doux=0); a = O[part]; M = a.matrix_world.copy()
    for k, o in O.items():
        if k != 'racine' and o.type == 'MESH' and o is not a: o.hide_render = True
    c = M @ (sum((Vector(q) for q in a.bound_box), Vector()) / 8); a.parent = None
    R = Matrix.Rotation(math.radians(rot[2]), 4, 'Z') @ Matrix.Rotation(math.radians(rot[1]), 4, 'Y') @ Matrix.Rotation(math.radians(rot[0]), 4, 'X')
    a.matrix_world = Matrix.Translation(ou) @ R @ Matrix.Scale(ech, 4) @ Matrix.Translation(-c) @ M


def film_affiche():
    """l'affiche du film : beaucoup trop de héros"""
    neuf(); fond((.45, .5, .95), .6); boite((0, 9, 4), (40, .2, 24), mat('#33306e', 1., .35), biseau=0); boule((0, 8, 3.6), (3.0, .2, 3.0), mat('#ff9d3c', 1., 1.3))
    G = random.Random(4); V = ('blonde', 'violet', 'ancien', 'os', 'rouge', 'brune', 'heros')
    L = [(n, x, y, z) for z, y, r in ((0, 0, ('archer', 'guerrier', 'mage', 'clerc')), (.75, 1.1, ('pistolero', 'musicien', 'chevalier', 'necromancien', 'sherif')), (1.5, 2.2, ('citoyen_cuisinier', 'bandit_dynamite', 'citoyen_fermier', 'citoyenne_poule', 'citoyen_mineur', 'citoyenne_mamie'))) for x, n in zip([(i - (len(r) - 1) / 2) * (1.02 - .04 * z) for i in range(len(r))], r)]
    for i, (n, x, y, z) in enumerate(L): gars(n, V[i % 7], ou=(x, y, z), rz=-x * 11, tete=(0, G.uniform(-6, 6), 0), cou=.84, mine='content' if i % 3 == 0 else 'neutre', doux=0)
    camera((0, -7.5, 1.6), (0, 0, 1.55), 58); lampe((-4, -6, 6), (0, 0, 1.4), 620, 2., '#ffe2c0'); lampe((4, 5, 6), (0, 0, 2), 500, 2., '#ff9d5a')
    photo('film_affiche', lambda im: [ecrit(im, 'LES AVENTURIERS 5', 320, 498, 58, '#ffd85a'), ecrit(im, 'LA FIN DE LA FIN', 320, 553, 44), ecrit(im, 'avec tout le monde, et 47 autres', 320, 602, 25)])


def film_armes():
    """le chouchou du réalisateur a pris toutes les armes"""
    neuf(); fond((.7, .75, 1.), .7); sol('#5a5f8c'); boite((0, 5, 3), (30, .2, 14), mat('#7c84b8', .95), biseau=0)
    gars('guerrier', 'heros', ou=(0, 0, 0), tete=(0, 0, 0), cou=.86, taille=1.05, mine='content')
    for n, ou, rot, e, q in (('mage', (-.72, -.18, 1.15), (0, -28, 0), 1., 'arme'), ('archer', (.80, -.15, 1.25), (0, 20, 0), 1., 'arme'), ('clerc', (-.98, .05, .85), (0, -52, 0), 1., 'arme'), ('ogre', (.98, .15, .95), (0, 48, 0), .75, 'arme'), ('chevalier', (-.45, .32, 1.75), (0, -18, 0), 1., 'arme'), ('musicien', (.42, .32, 1.72), (0, 150, 0), 1., 'arme'), ('necromancien', (.1, -.48, .55), (0, 0, 10), .9, 'arme'), ('guerrier', (-.55, -.42, .60), (0, 0, 0), .9, 'bouclier'), ('pistolero', (.52, -.45, .72), (0, 0, 0), 1.2, 'arme')): arme(n, ou, rot, e, q)
    for c, v, x, y, rz in (('archer', 'blonde', -1.85, .5, 30), ('citoyen_mineur', 'ancien', 1.85, .5, -30), ('clerc', 'os', -1.75, 2.2, 30), ('sherif', 'violet', 1.85, 2.2, -30)): gars(c, v, ou=(x, y, 0), rz=rz, tete=(8, 0, 0), cou=.84, doux=0, cache=('arme', 'bouclier'))
    camera((0, -7.0, 1.6), (0, 0, 1.12), 56); lampe((-4, -6, 7), (0, 0, .8), 3., .08, '#fff0dc', 'SUN')
    photo('film_armes', lambda im: [ecrit(im, 'LE PRÉFÉRÉ DU RÉALISATEUR', 320, 42, 38), ecrit(im, 'LES 60 AUTRES HÉROS', 320, 596, 44)])


def film_salle():
    """au cinéma : lui, il a reconnu quelqu'un ; elle, non"""
    neuf(); fond((.25, .3, .65), .35); boite((0, 9, 3), (30, .2, 14), mat('#1d1836', .95), biseau=0); siege = mat('#a8322c', .9)
    def rang(y, z, X):
        for x in X: boite((x, y + .30, z + .75), (.86, .22, 1.05), siege, biseau=.10); boite((x, y - .05, z + .22), (.86, .7, .24), siege, biseau=.08)
    rang(0, 0, (-1.35, -.45, .45, 1.35)); rang(1.6, .55, (-1.8, -.9, 0, .9, 1.8)); rang(3.2, 1.1, (-2.25, -1.35, -.45, .45, 1.35, 2.25))
    for i, (n, v, x, y, z) in enumerate((('citoyen_fermier', 'ancien', -1.8, 1.45, .75), ('sherif', 'rouge', -.9, 1.45, .75), ('citoyenne_mamie', 'brune', .05, 1.45, .75), ('citoyen_mineur', 'violet', 1.8, 1.45, .75), ('bandit_fusil', 'os', -1.35, 3.05, 1.3), ('mage', 'heros', .45, 3.05, 1.3), ('clerc', 'blonde', 1.35, 3.05, 1.3))): gars(n, v, ou=(x, y, z), cou=.84, doux=0, mine='content' if i % 2 else 'neutre', cache=('arme',))
    gars('citoyen_dandy', 'plant', ou=(-.45, -.1, .34), tete=(-8, 0, 6), cou=.86, taille=1.06, mine='content', cache=('bras_g', 'bras_d', 'main_g', 'main_d'))
    gars('citoyenne_vachere', 'brune', ou=(.52, -.1, .30), rz=12, tete=(2, 0, 28), cou=.84, mine='neutre')
    peau, manche = mat('#6fae5a', .7), mat('#3c3350', .8)
    for k, dx in ((-1, -.12), (1, .02)): tube([(-.45 + k * .30, -.05, 1.12), (-.45 + k * .52, -.2, 1.35), (-.45 + k * .46 + dx, -.28, 1.98)], .09, manche, perso=True); boule((-.45 + k * .46 + dx, -.30, 2.08), (.13, .11, .14), peau, perso=True)
    g = random.Random(2); mais = mat('#fff0b8', .8)
    tour([(0, 0), (.17, 0), (.23, .42), (.20, .42), (0, .38)], mat('#e9e2d2', .8), c=(.05, -.62, .72), rot=(14, -38, 0)); tour([(.200, .14), (.216, .28)], mat('#c93a2e', .8), c=(.05, -.62, .72), rot=(14, -38, 0))
    for _ in range(46): boule((g.gauss(-.05, .55), -.6 + g.gauss(0, .15), 1.25 + abs(g.gauss(0, .5))), g.uniform(.035, .055), mais, seg=12)
    camera((0, -5.2, 1.75), (0, 0, 1.35), 62); lampe((0, -7, 4), (0, 0, 1.2), 520, 3., '#a9c4ff'); lampe((-3, -3, 1), (0, 0, 1), 60, 1., '#ffcf9a')
    photo('film_salle', lambda im: [ecrit(im, "C'EST LUIIII !!!", 200, 44, 54, '#ffd85a'), ecrit(im, "c'est qui, lui ?", 480, 596, 36)])


def film_mondes():
    """le début du film : deux mondes se rentrent dedans, et trois gars s'obstinent quand même"""
    neuf(); fond((1., .55, .42), .7); boite((0, 12, -.1), (120, 60, .2), mat('#c98a56', .95), biseau=0); boite((0, 44, 6), (120, .2, 90), mat('#e8664a', 1., .55), biseau=0); boule((-1, 42, 6), (17, .2, 5.5), mat('#ffd27a', 1., 1.2))
    for n, x, y, a in (('western_maison', -6.2, 21, 14), ('western_eglise', 6.4, 24, -12)): charge(n, ou=(x, y, 0), rz=a, perso=False, doux=0)
    with Groupe() as G:                                    # l'autre monde, à l'envers
        boite((0, 0, -.6), (60, 16, 1.2), mat('#5f8f58', .95), biseau=0)
        for n, x, y, a in (('western_saloon', -4.6, -.5, 10), ('western_hotel', 4.4, .5, -8), ('western_chateau_eau', .2, .5, 0)): charge(n, ou=(x, y, 0), rz=a, perso=False, doux=0)
    G.placer((0, 26, 13.4), (180, 6, 0), 1.)
    g = random.Random(5)
    for _ in range(26): e = g.uniform(.12, .42); boite((g.uniform(-5, 5), g.uniform(5, 10), g.uniform(2.2, 6)), (e, e * .8, e * .9), mat(g.choice(('#8a5530', '#5f8f58', '#c98a56')), .9), biseau=.03, rot=tuple(g.uniform(0, 90) for _ in range(3)))
    fer, noir, corde = mat('#b9bfc9', .35, metal=.7), mat('#2b2338', .5), mat('#caa468', .9)
    gars('citoyen_cuisinier', 'ancien', ou=(-1.25, .1, 0), rz=24, tete=(4, 0, 12), cou=.84, cache=('arme',))
    for k in (-1, 1):                                      # des fourchettes entre les doigts
        for j in range(3): tube([(-1.25 + k * .50 + .05 * j, -.38, .60 + .05 * j), (-1.25 + k * .56 + .09 * j, -.62, .92 + .03 * j)], .022, fer); [tube([(-1.25 + k * .56 + .09 * j + t, -.62, .92 + .03 * j), (-1.25 + k * .57 + .09 * j + t, -.66, 1.04 + .03 * j)], .008, fer) for t in (-.025, 0, .025)]
    gars('bandit_revolver', 'rouge', ou=(-.15, .75, 0), rz=6, tete=(0, 8, 8), cou=.84, mine='content', cache=('arme',))
    boule((-.12, .02, .62), .30, noir); tube([(-.12, .02, .9), (-.05, .0, 1.06), (.05, .0, 1.08)], .025, corde); boule((.07, 0, 1.10), .07, mat('#ffb02e', .5, 5.))
    with Groupe() as H: gars('citoyen_mineur', 'violet', ou=(0, 0, 0), cou=.86, taille=1.05, mine='neutre', cache=('arme',))
    H.placer((1.35, .1, 2.55), (0, 180, 18), 1.); tube([(1.35, .1, 2.45), (1.42, .2, 4.0), (1.3, .5, 7)], .035, corde)
    camera((0, -6.4, 1.55), (0, 0, 1.45), 54); lampe((-5, -7, 7), (0, 0, 1), 3.2, .06, '#ffdcb8', 'SUN')
    photo('film_mondes', lambda im: [ecrit(im, "TASSE-TOI,\nLE JEUNE.", 130, 560, 40), ecrit(im, "J'AI 51 ANS.", 505, 590, 40)])


def film_masque():
    """dans le vaisseau : il a un seau sur la tête, et le héros est certain de l'avoir déjà vu quelque part"""
    neuf(); fond((.35, .45, .8), .45); fer, clair, vitre = mat('#59607a', .6), mat('#8d95ad', .5), mat('#0e1030', .4, .2); sol('#474d66'); boite((0, 3.2, 2), (14, .2, 7), fer, biseau=0)
    g = random.Random(8)
    for x in (-1.75, 0, 1.75):
        tour([(.62, 0), (.74, .02), (.74, .10), (.62, .12)], clair, c=(x, 3.08, 2.0), rot=(90, 0, 0)); boule((x, 3.05, 2.0), (.63, .02, .63), vitre)
        for _ in range(16):
            a, q = g.uniform(0, 6.3), .58 * g.random() ** .5; boule((x + q * math.cos(a), 3.0, 2.0 + q * math.sin(a)), g.uniform(.008, .02), mat('#fff4d0', .5, 6.), seg=8)
    for x in range(-6, 7): boule((x * .55, 3.05, .95), .045, clair, seg=12)
    boite((0, 2.6, .35), (9, .9, .7), clair, biseau=.08)
    for i in range(18): boule((-2.6 + i * .31, 2.2, .78), .05, mat(g.choice(('#ff5a4a', '#ffd23e', '#5ad48a', '#5aa7f0')), .4, 2.5), seg=12)
    gars('mage', 'heros', ou=(.78, .0, 0), rz=-14, tete=(0, 0, -10), cou=.86, taille=1.06, mine='neutre', cache=('arme',))
    gars('guerrier', 'heros', ou=(-.72, -.05, 0), rz=36, tete=(8, 0, 26), cou=.86, taille=1.04, mine='neutre', cache=('arme', 'bouclier'))
    # le seau : relevé juste assez pour voir le nez, la moustache et la langue
    seau = mat('#a9afbb', .35, metal=.6); c, r = (.79, -.03, 1.40), (-10, 6, 0)
    with Groupe() as G:
        tour([(.50, 0), (.53, .0), (.53, .04), (.505, .05), (.43, .62), (0, .62)], seau); tour([(.475, .30), (.492, .30), (.485, .35), (.468, .35)], mat('#7b8190', .4, metal=.6))
        for k in (-1, 1): boule((k * .17, -.462, .20), (.085, .05, .055), mat('#17121f', .9))
        tube([(-.52, 0, .06), (-.62, -.12, -.18), (-.3, -.62, -.38), (.3, -.62, -.38), (.62, -.12, -.18), (.52, 0, .06)], .016, mat('#7b8190', .4, metal=.6))
    G.placer(c, r, 1.)
    camera((.08, -4.6, 1.5), (.08, 0, 1.22), 62); lampe((-3, -5, 5), (0, 0, 1.1), 420, 1.6, '#dfe6ff'); lampe((3, -3, 1), (0, 0, 1), 60, 1., '#ffb98a')
    photo('film_masque', lambda im: [ecrit(im, "TU ME RAPPELLES\nQUELQU'UN...", 205, 62, 42), ecrit(im, 'non', 500, 590, 48)])


def rond(im, t=112, bord=6):
    """une pastille cernée d'encre"""
    g = t * 4; m = Image.new('L', (g, g)); d = ImageDraw.Draw(m); d.ellipse((0, 0, g - 1, g - 1), fill=255); o = Image.new('RGBA', (g, g), '#17121f')
    n = Image.new('L', (g, g)); ImageDraw.Draw(n).ellipse((bord * 4, bord * 4, g - 1 - bord * 4, g - 1 - bord * 4), fill=255); o.paste(im.convert('RGB').resize((g, g), Image.LANCZOS), (0, 0), n); o.putalpha(m); return o.resize((t, t), Image.LANCZOS)


def avatars():
    for v in ('plant', 'heros', 'blonde', 'brune', 'rouge', 'violet', 'ancien', 'os'):
        neuf(); fond((1, 1, 1), .7); c = {'plant': '#f0b43c', 'heros': '#5aa7b8', 'blonde': '#c9553a', 'brune': '#e8c25a', 'rouge': '#6fae9a', 'violet': '#e08a3a', 'ancien': '#7a6bb0', 'os': '#a8443a'}[v]; boite((0, 3, 0), (20, .1, 20), mat(c, .9, .25), biseau=0)
        visage_seul(v, (0, 0, 0), (-4, 0, 14), mine='content' if v in ('violet', 'blonde') else 'neutre'); camera((0, -4.5, .40), (0, 0, .36), 110); lampe((-3, -5, 4), (0, 0, .4), 300, 1.5)
        s = '%s/visage_%s.png' % (TMP, v); rend(s, 192, 192, N); rond(Image.open(s)).save('%s/visage_%s.png' % (SORTIE, v), optimize=True); print('OK', v, flush=True)


if __name__ == '__main__':
    for n in sys.argv[1].split(',') if len(sys.argv) > 1 else ('avatars', 'caisse', 'lave', 'choix', 'saloon', 'boisson', 'refus', 'affiche', 'dauphins', 'filtre', 'rangs', 'fusil', 'boule_magique', 'direct', 'langue', 'camion', 'architecte', 'chien', 'plan', 'bruh', 'fonds', 'noir', 'piste_eolienne', 'piste_job', 'piste_carcasse', 'film_affiche', 'film_armes', 'film_salle', 'film_mondes', 'film_masque'): globals()[n]()
