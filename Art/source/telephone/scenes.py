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


def gars(tenue, visage, ou=(0, 0, 0), rz=0., ech=1., tete=(0, 0, 0), cou=.86, taille=1., mine='neutre', chapeau=False, pose=None, cache=(), avance=0.):
    """un corps du jeu et le visage de tout le monde ; tete : rotation (x, y, z) en degrés"""
    c = charge(tenue, 'aucun', ou=(0, 0, 0), pose=pose, cache=cache)
    for k, o in c.items():
        if k == 'tete' or (not chapeau and k in ('chapeau', 'couronne')) or k.startswith('visage'): o.hide_render = True
    t = charge('tete_' + visage, mine); t['tete'].location = (0, 0, 0); h = t['racine']; h.parent = c['racine']; h.location = (0, avance, cou); h.scale = (taille,) * 3; h.rotation_euler = [math.radians(a) for a in tete]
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
    w = int(T * Q); s = '%s/%s.png' % (TMP, nom); rend(s, w, w, N, **k); im = Image.open(s).convert('RGB').crop((5, 5, w - 5, w - 5)).resize((T, T), Image.LANCZOS)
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
    for n in sys.argv[1].split(',') if len(sys.argv) > 1 else ('avatars', 'caisse', 'lave', 'choix', 'saloon'): globals()[n]()
