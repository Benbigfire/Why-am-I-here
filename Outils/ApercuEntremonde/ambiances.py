"""Trois autres ambiances pour l'entremonde, en images seulement : rien de tout ça n'est dans le jeu.
python3 ambiances.py sortie.png scene [largeur] [qualité]     scènes : spirale:20 nuit:30 suite_reve fin:60 fin:0-276:2:0 pate_voyage pate_devine pate_vu pate_noms nuit_voyage nuit_reveil page_voyage page_reveil melange_voyage melange_reveil
Demande les modèles de Art/bd (python3 Art/source/styliser.py neutre porte ...)."""
import os, sys, math
ICI = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, os.path.join(ICI, '..', '..', 'Art', 'source', 'parodies'))
import base as B
from base import *
import numpy as np
sortie, scene = sys.argv[1:3]; W = int(sys.argv[3]) if len(sys.argv) > 3 else 640; Q = int(sys.argv[4]) if len(sys.argv) > 4 else 8; H = W * 9 // 16 // 2 * 2
neuf(); S = B.S; S.view_settings.view_transform = 'Standard'; g = np.random.default_rng(7); pi = math.pi
VOL = {'bras_g': (-60, 40, 0), 'bras_d': (-50, -50, 0), 'jambe_g': (25, 0, 0), 'jambe_d': (-20, 0, 0)}


def heros(ou, rot=(0, 0, 0), visage='neutre', pose=None, ech=1.):
    O = charge('neutre', ou=ou, ech=ech, visage=visage, pose=pose or {}); O['racine'].rotation_euler = [math.radians(a) for a in rot]; return O


def objet(nom, ou, rot=(0, 0, 0), taille=None, coul=None):
    """un modèle du jeu ; taille : sa plus grande dimension en mètres ; coul : tout d'une couleur"""
    O = charge(nom, perso=False, doux=0); r = O['racine']; M = [o for o in O.values() if o.type == 'MESH' and not o.hide_render]
    P = np.array([o.matrix_world @ Vector(c) for o in M for c in o.bound_box]); r.scale = (taille / (P.max(0) - P.min(0)).max(),) * 3 if taille else r.scale
    if coul:
        for o in M: o.data.materials.clear(); o.data.materials.append(mat(coul, .85, .12))
    r.location = ou; r.rotation_euler = [math.radians(a) for a in rot]; return O


def pate(place, bande, haut, coul, n, m, lueur=.12, brille={}):
    """une nappe de colombins serrés : place(u, v) → points, bande(u, v) → numéro continu ; chaque bande est un boudin d'une seule couleur"""
    u, v = np.meshgrid(np.linspace(0, 1, n), np.linspace(0, 1, m)); b = bande(u, v); f = b - np.floor(b); h = haut * np.sqrt(np.clip(1 - (2 * f - 1) ** 2, 0, 1)); P = place(u, v, h).reshape(-1, 3)
    i = (np.arange(m - 1)[:, None] * n + np.arange(n - 1)[None]).ravel(); F = np.stack([i, i + 1, i + n + 1, i + n], 1)
    me = bpy.data.meshes.new('pate'); me.vertices.add(len(P)); me.vertices.foreach_set('co', P.astype('f4').ravel()); me.loops.add(F.size); me.loops.foreach_set('vertex_index', F.ravel().astype('i4')); me.polygons.add(len(F)); me.polygons.foreach_set('loop_start', np.arange(0, F.size, 4, dtype='i4')); me.update()
    for c in coul: me.materials.append(mat(c, .55, brille.get(c, lueur)))
    c = (np.floor((b[:-1, :-1] + b[1:, 1:]) / 2).astype(int) % len(coul)).ravel(); me.polygons.foreach_set('material_index', c.astype('i4')); me.polygons.foreach_set('use_smooth', [True] * len(F)); me.validate()
    o = bpy.data.objects.new('pate', me); S.collection.objects.link(o); return o


def remous(x, y, centres):
    """tourbillons : le plan est tordu autour de chaque centre"""
    for cx, cy, r, tours in centres:
        dx, dy = x - cx, y - cy; a = tours * 2 * pi * np.exp(-(dx * dx + dy * dy) / (r * r)); x, y = cx + dx * np.cos(a) - dy * np.sin(a), cy + dx * np.sin(a) + dy * np.cos(a)
    return x, y


def colombin(pts, r, c, lueur=.12): return tube(pts, r, mat(c, .6, lueur))




def bruit(p, e, s=0.):
    from mathutils import noise
    return noise.noise(Vector(p) * e + Vector((s, s * 1.7, -s)))


def motte(c, r, m, s=0., plis=.22, det=5, plat=1.):
    """un morceau de pâte brute : une boule chiffonnée, avec des plis et des creux de pouce"""
    b = bmesh.new(); bmesh.ops.create_icosphere(b, subdivisions=det, radius=1)
    for v in b.verts:
        n = v.co.normalized(); k = 1 + plis * (1.5 * bruit(n, 1.3, s) - .75 * math.sqrt(bruit(n, 2., s + 5) ** 2 + .012) + .1 * bruit(n, 4, s + 9)); v.co = n * k
    me = bpy.data.meshes.new('motte'); b.to_mesh(me); b.free(); me.materials.append(m); me.polygons.foreach_set('use_smooth', [True] * len(me.polygons)); o = bpy.data.objects.new('motte', me); S.collection.objects.link(o); o.location = c; r = (r,) * 3 if isinstance(r, (int, float)) else r; o.scale = (r[0], r[1], r[2] * plat); return o


def etiquette(nom, garde, encre='#23304f'):
    """notre étiquette, usée : seules les lettres de garde (numéros) se lisent encore bien"""
    from PIL import Image, ImageDraw, ImageFont, ImageFilter
    L, T = 1500, 640; im = Image.new('RGB', (L, T), '#f3e4c4'); d = ImageDraw.Draw(im); r = np.random.default_rng(sum(map(ord, nom)))
    for y, c in ((26, '#e07a3f'), (54, '#6a4fb0'), (T - 82, '#6a4fb0'), (T - 54, '#e07a3f')): d.rectangle((0, y, L, y + 16), fill=c)
    t = 250
    while True:
        f = ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSerif-Bold.ttf', t)
        if f.getlength(nom) + 12 * len(nom) < L - 170: break
        t -= 6
    x = (L - f.getlength(nom) - 12 * (len(nom) - 1)) / 2; mots = Image.new('L', (L, T), 0); usure = np.zeros((T, L), 'f4'); yy, xx = np.mgrid[:T, :L]
    for i, l in enumerate(nom):
        w = f.getlength(l); ImageDraw.Draw(mots).text((x, T / 2), l, font=f, fill=255, anchor='lm')
        if i not in garde and l != ' ':
            for _ in range(16): cx, cy, q = x + w * r.uniform(0, 1), T / 2 + r.uniform(-.42, .42) * t, min(t * .34, w * r.uniform(.3, .55)); usure = np.maximum(usure, ((xx - cx) ** 2 + ((yy - cy) * 1.4) ** 2 < q * q).astype('f4'))
        x += w + 12
    for _ in range(26): cx, cy, q = r.uniform(0, L), r.choice([r.uniform(0, 100), r.uniform(T - 100, T)]), r.uniform(12, 55); usure = np.maximum(usure, ((xx - cx) ** 2 + ((yy - cy) * 1.8) ** 2 < q * q).astype('f4'))
    us = Image.fromarray((usure * 255).astype('u1')).filter(ImageFilter.GaussianBlur(5)).point(lambda v: 255 if v > 120 else 0)
    a = np.asarray(us) / 255.; k = np.asarray(mots) / 255.; reste = .1 * k * a   # une ombre de lettre sous l'usure
    I = np.asarray(im).astype('f4'); e = np.array([int(encre[i:i + 2], 16) for i in (1, 3, 5)], 'f4'); I = I * (1 - (k * (1 - a) + reste)[..., None]) + e * (k * (1 - a) + reste)[..., None]
    nu = np.array([226, 210, 176], 'f4'); I = np.where((a > .5)[..., None], nu * (1 - reste[..., None]) + e * reste[..., None], I)
    q = '/tmp/etiquette_%s.png' % ''.join(c for c in nom if c.isalnum()); Image.fromarray(I.clip(0, 255).astype('u1')).save(q); return q


def pot(c=(0, 0, 0), ech=1., corps='#2f8f8a', couv='#e07a3f', rot=(0, 0, 0), ouvert=False, dedans=None, nom=None, garde=(), ferme=True, s=0.):
    """notre pot : trapu, ventru, à dix côtes, avec un gros bouton sur le couvercle. Haut de 2 m à l'échelle 1"""
    r0 = bpy.data.objects.new('pot', None); S.collection.objects.link(r0); O = []
    def rev(P, m, cotes=0., nn=120):
        v = [(q * (1 + cotes * k * abs(math.cos(5 * 2 * pi * j / nn))) * math.cos(2 * pi * j / nn), q * (1 + cotes * k * abs(math.cos(5 * 2 * pi * j / nn))) * math.sin(2 * pi * j / nn), z) for q, z, k in P for j in range(nn)]
        f = [(i * nn + j, i * nn + (j + 1) % nn, (i + 1) * nn + (j + 1) % nn, (i + 1) * nn + j) for i in range(len(P) - 1) for j in range(nn)]; o = maille('pot', v, f, m); O.append(o); return o
    rev([(.01, .02, 0), (.78, 0, 1), (.92, .08, 1), (1.04, .3, 1), (1.12, .42, .15), (1.16, .7, 0), (1.16, 1.0, 0), (1.12, 1.26, .15), (1.02, 1.42, 1), (.9, 1.56, 1), (.9, 1.66, 0), (.8, 1.66, 0), (.8, 1.5, 0), (.95, 1.2, 0), (.95, .4, 0), (.01, .3, 0)], mat(corps, .45, .06), .07)
    def couvercle(dz, q=(0, 0, 0), dx=(0, 0)):
        a = rev([(.01, .3, 0), (.2, .3, 0), (.26, .24, 0), (.24, .14, 0), (.34, .1, 0), (.9, .06, 1), (1.02, 0, 1), (1.04, -.16, 1), (.96, -.2, 1), (.01, -.1, 0)], mat(couv, .45, .06), .09); a.location = (*dx, dz); a.rotation_euler = [math.radians(x) for x in q]
    if ouvert:
        if dedans: O.append(motte((0, 0, 1.48), (.82, .82, .5), mat(dedans, .7, .08), s, .3)); O.append(motte((.2 * math.cos(s), .2 * math.sin(s), 1.78), (.5, .45, .36), mat(dedans, .7, .08), s + 3, .3))
        if ferme: couvercle(.62, (68, 0, 25), (1.5, -.5))
    else: couvercle(1.78)
    if nom:
        im = image_mat(etiquette(nom, garde), .12); A = math.radians(54); O.append(nappe(lambda u, v: (1.18 * math.sin((u - .5) * 2 * A), -1.18 * math.cos((u - .5) * 2 * A), 1.22 - v * .72), im, 60, 8, epais=.012))
    for o in O: o.parent = r0
    r0.location = c; r0.scale = (ech,) * 3; r0.rotation_euler = [math.radians(a) for a in rot]; return r0


def sol(x, y):
    bpy.context.view_layer.update(); ok, q, *_ = S.ray_cast(bpy.context.evaluated_depsgraph_get(), Vector((x, y, 6.)), Vector((0, 0, -1))); return q.z if ok else 0.


def yeux(c, r, e, dy=-1.):
    for q in (-1, 1): boule((c[0] + q * e, c[1], c[2]), r, mat('#fffaf0', .5, .15), seg=20); boule((c[0] + q * e * .9, c[1] + dy * r * .72, c[2] + .1 * r), r * .5, mat('#2a2230', .5), seg=16)


def chenille(x, y, z, e, C):
    for i, c in enumerate(C):
        k = (x + e * i * .82, y + e * .25 * math.sin(i * 1.7), z + e * (.5 + .22 * abs(math.sin(i * 1.2)))); motte(k, e * (.56 if i else .7), mat(c, .7, .1), i, .1, 4)
        for q in (-1, 1): boule((k[0], k[1] + q * e * .45, z + e * .1), e * .16, mat(C[(i + 1) % len(C)], .7, .1), seg=16)
    yeux((x - e * .12, y - e * .55, z + e * .85), e * .2, e * .22)
    for q in (-1, 1): tube([(x + q * e * .2, y, z + e * 1.1), (x + q * e * .3, y, z + e * 1.4), (x + q * e * .5, y, z + e * 1.55)], e * .06, mat(C[1], .7, .1))


def etoile(x, y, z, e, c):
    v = [(x, y - e * .32, z + e), (x, y + e * .32, z + e)]
    for i in range(10): a = pi / 2 + i * pi / 5; q = e * (1. if i % 2 == 0 else .52); v.append((x + q * math.cos(a), y, z + e + q * math.sin(a)))
    maille('etoile', v, [(0, 2 + i, 2 + (i + 1) % 10) for i in range(10)] + [(1, 2 + (i + 1) % 10, 2 + i) for i in range(10)], mat(c, .7, .1), sub=2); yeux((x, y - e * .3, z + e * 1.12), e * .13, e * .15); tube([(x - e * .16, y - e * .3, z + e * .88), (x, y - e * .33, z + e * .8), (x + e * .16, y - e * .3, z + e * .88)], e * .035, mat('#2a2230', .5))


def champignon(x, y, z, e, c):
    motte((x, y, z + e * .4), (e * .26, e * .26, e * .5), mat('#f6ead0', .7, .1), x, .1, 4); tour([(.01, 1.25), (.35, 1.2), (.62, 1.), (.72, .74), (.6, .68), (.01, .74)], mat(c, .7, .1), c=(x, y, z), sub=1).scale = (e,) * 3
    for i in range(9): a = i * 2.4; q = .16 + .05 * i; boule((x + e * q * math.cos(a), y + e * q * math.sin(a), z + e * (1.25 - .75 * q * q * 1.5)), (e * .08, e * .08, e * .05), mat('#fffaf0', .6, .15), seg=14)


def bete(x, y, z, e, c, p, sens=1):
    """un petit lézard à crête"""
    motte((x, y, z + e * .5), (e * .8, e * .42, e * .42), mat(c, .7, .1), 3, .1, 4); motte((x - sens * e * .95, y - .05 * e, z + e * .72), (e * .4, e * .34, e * .32), mat(c, .7, .1), 4, .1, 4); tube([(x + sens * e * k, y, z + e * h) for k, h in ((.6, .5), (1.1, .35), (1.5, .4), (1.75, .7))], e * .13, mat(c, .7, .1))
    for i in range(5): boule((x + sens * e * (-.6 + .3 * i), y, z + e * (.98 - .05 * abs(i - 1.5))), (e * .13, e * .07, e * .2), mat(p[i % len(p)], .7, .1), seg=16)
    for i in range(6): boule((x + sens * e * (-.4 + .2 * i), y - e * .4, z + e * (.5 + .16 * (i % 2))), e * .06, mat(p[(i + 1) % len(p)], .7, .15), seg=12)
    for a in (-.45, .45):
        for q in (-1, 1): motte((x + a * e, y + q * e * .3, z + e * .13), e * .17, mat(c, .7, .1), a, .1, 3)
    for q in (-.5, .5): boule((x - sens * e * 1.0 + q * e * .3, y - e * .32, z + e * .86), e * .11, mat('#fffaf0', .5, .15), seg=16); boule((x - sens * e * 1.0 + q * e * .3, y - e * .41, z + e * .87), e * .055, mat('#2a2230', .5), seg=12)


def arc_en_ciel(c, R, r, C, rx=0., rz=0.):
    """des boudins roulés à la main, posés l'un contre l'autre"""
    for i, k in enumerate(C):
        q = R - i * r * 1.92; P = []
        for j in range(25): a = pi * j / 24; w = 1 + .02 * math.sin(j * 1.9 + i * 2); p = Matrix.Rotation(math.radians(rz), 3, 'Z') @ Matrix.Rotation(math.radians(rx), 3, 'X') @ Vector((q * w * math.cos(a), .15 * r * math.sin(j + i), q * w * math.sin(a) * .92 - (.6 * r if j in (0, 24) else 0))); P.append(Vector(c) + p)
        tube(P, r, mat(k, .7, .1))


NOMS = (('JOE PATO', (1, 2, 4, 5, 6)), ('PÂTE MAGIQUE', (2, 3, 5, 6, 7, 8)), ('MALAXOU', (1, 2, 3, 4, 5)))
PC = ['#e8584a', '#f08a3c', '#f2c53d', '#5cbf6a', '#2f9fc4', '#6a5cc8', '#e8689a']


def monde(c, R, n, t, fl, P, det=900):
    """une boule de pâte pétrie, à bandes"""
    def ou(u, v, h): a = 2 * pi * u; b = pi * v; r = R + h; return np.stack([c[0] + r * np.sin(b) * np.cos(a), c[1] + r * np.sin(b) * np.sin(a), c[2] + r * np.cos(b)], -1)
    def ba(u, v): a = 2 * pi * u; b = pi * v; x, y, z = np.sin(b) * np.cos(a), np.sin(b) * np.sin(a), np.cos(b); w = t * z; x, y = x * np.cos(w) - y * np.sin(w), x * np.sin(w) + y * np.cos(w); return n * (x + .28 * np.sin(4 * y + 2 * z)) + 40
    pate(ou, ba, fl, P, det, det * 2 // 3, .15)


OR, JA = '#e8622a', '#efbd2e'


def epee(e=1.):
    """la première arme : une plaque, un boudin, un manche"""
    r = bpy.data.objects.new('epee', None); S.collection.objects.link(r)
    O = [motte((0, 0, 1.02), (.17, .07, .62), mat(OR, .6, .1), 3, .05, 4), tube([(-.3, 0, .38), (0, 0, .36), (.3, 0, .38)], .085, mat(JA, .6, .1)), tube([(0, 0, -.16), (0, 0, .36)], .075, mat('#8a5a3a', .7, .1)), boule((0, 0, -.2), .11, mat(JA, .6, .1), seg=20)]
    for o in O: o.parent = r
    r.scale = (e,) * 3; return r


def main(O):
    """le milieu de la main droite, dans le monde"""
    bpy.context.view_layer.update(); o = O['bras_d']; return sum((o.matrix_world @ Vector(c) for c in o.bound_box), Vector()) / 8


FR = 12.   # images par seconde, comme une vraie animation en pâte
doux = lambda a, b, t: (lambda k: k * k * (3 - 2 * k))(min(1, max(0, (t - a) / (b - a)))); mel = lambda a, b, k: a + (b - a) * k
flot = lambda t, T, d=0.: math.sin(2 * pi * t / T + d)   # tout le flottement du passage : des sinus lents, jamais de coup sec


def film(moment):
    """scene:12 = l'instant 1,2 s ; scene:0-96:2:0 = les images 0 à 95, une sur deux, à partir de la première, dans le dossier « sortie » (reprend où il en était)"""
    a = scene.split(':')[1:]
    if '-' not in a[0]: moment(float(a[0]) / 10); return
    x, y = map(int, a[0].split('-')); pas, dep = int(a[1]), int(a[2])
    for f in range(x + dep, y, pas):
        q = os.path.join(sortie, '%03d.png' % f)
        if os.path.exists(q): continue
        moment(f / FR); rend(q, W, H, Q, 1., vite=True); os.remove(q[:-3] + 'exr'); print('image', f, flush=True)
    sys.exit()


def refaire(vieux, *a, **k):
    if vieux: m = vieux.data; bpy.data.objects.remove(vieux); bpy.data.meshes.remove(m)
    return pate(*a, **k)


# ---------------------------------------------------------------- la suite choisie par Benjamin le 30 décembre : spirale, nuit liquide, page blanche, désert
if scene.startswith('spirale'):
    # spirale:N : aspiré, mais en apesanteur ; on dérive vers la nuit qu'on voit au bout
    M = ['#ff6a3d', '#ffd23f', '#ff4f8b', '#7b3fe4', '#1fb5a8', '#fff0d0', '#3a6ff0']; fond(lin('#ffe2b8'), .8); tun = [None]
    def ou(u, v, h, t):   # la grille suit les bandes : des bords nets
        z = v ** 1.5 * 95 - 6; a = 2 * pi * (u - (z * .27 + .35 * np.sin(z * .5) + .55 * t) / 14); r = 7.2 - h + .8 * np.sin(z * .22 + a); k = np.clip(z / 20, 0, 1); return np.stack([r * np.cos(a) + 3.2 * np.sin(z * .045) * k, z, r * np.sin(a) + 2 * np.sin(z * .06) * k], -1)
    nuit = boule((2.4, 66, 1.6), 9, mat('#15123c', .9, .6), seg=48); et = [(boule((0, 0, 0), .16, mat('#fff6dc', .5, 1.), seg=12), g.uniform(-4, 4), g.uniform(-4, 4)) for i in range(14)]
    O = heros((0, 0, 0), (-24, 22, 26), 'neutre', VOL, 1.1); bd = {k: (O[k], O[k].rotation_euler.copy(), i) for i, k in enumerate(VOL)}
    L = [(motte((0, 0, 0), g.uniform(.1, .42), mat(M[i % 7], .7, .14), i, .22, 4), g.uniform(0, 6.3), g.uniform(1.8, 5.2), 34 * g.random() ** 1.2) for i in range(52)]
    camera((0, -3.5, .4), (.2, 10, -.1), 21, 16); lampe((0, 40, 2), (0, 0, 0), 7000, 7, '#fff0c8'); lampe((0, -4, 4), (0, 8, 0), 800, 4, '#ffffff')
    def moment(t):
        tun[0] = refaire(tun[0], lambda u, v, h: ou(u, v, h, t), lambda u, v: u * 14, .8, M, 14 * 24 + 1, 420, .25)
        w = doux(4.5, 8.2, t) ** 2; nuit.location = (mel(2.4, .3, w), mel(66, 13, w), mel(1.6, 0, w))
        for o, x, z in et: o.location = nuit.location + Vector((x, -math.sqrt(max(1, 84 - x * x - z * z)), z)) * 1.
        h = O['racine']; h.location = (-.3 + .35 * flot(t, 9), 1.5 + 1.6 * w, -.75 + .22 * flot(t, 6, 1)); h.rotation_euler = [math.radians(q) for q in (-24 + 9 * flot(t, 8), 22 + 10 * t, 26 + 8 * flot(t, 7, 2))]
        for o, e, i in bd.values(): o.rotation_euler = (e.x + .16 * flot(t, 4.5, i * 1.3), e.y + .16 * flot(t, 5.5, i), e.z)
        for i, (o, a, d, y) in enumerate(L): y = 2.5 + (y + .9 * t) % 34; o.location = (d * math.cos(a + .16 * t), y, d * math.sin(a + .16 * t)); o.rotation_euler = (.3 * t + i, .2 * t, 0)
        vise(S.camera, (.2, 10, -.1), 16 + 3.5 * flot(t, 14))
    film(moment)
if scene == 'suite_reve':
    N = ['#1c1a4a', '#2b2470', '#1c1a4a', '#43309a', '#1c1a4a', '#17627e', '#2b2470', '#35e0d0', '#1c1a4a', '#7a3cc0', '#2b2470', '#ff5fb0', '#1c1a4a', '#2f4fc0', '#2b2470', '#ffd75a']
    fond(lin('#15123c'), .9); C = [(-14, 16, 8, .8), (15, 22, 9, -.8), (0, 42, 12, .7), (-9, 1, 4, -.5), (10, 4, 4, .5)]
    pate(lambda u, v, h: np.stack([(u - .5) * 120 * (.35 + v), -8 + 78 * v ** 1.4, h - .75], -1), lambda u, v: (lambda q: q[1] * .62 + 1.1 * np.sin(q[0] * .2) + 60)(remous((u - .5) * 120 * (.35 + v), -8 + 78 * v ** 1.4, C)), .5, N, 1700, 1100, brille={'#35e0d0': .5, '#ff5fb0': .45, '#ffd75a': .55, '#7a3cc0': .3, '#17627e': .2})
    tour([(.01, .02), (2.6, .02), (3.5, -.08), (3.9, -.5), (3.7, -1.1)], mat('#4a3aa8', .8, .15), sub=1)
    O = heros((-.75, -.6, .42), (-90, 0, 90), 'content'); O['racine'].rotation_euler = (Matrix.Rotation(math.radians(74), 3, 'Z') @ Matrix.Rotation(math.radians(-88), 3, 'X')).to_euler()
    import json, subprocess   # l'arme du rêve : les boules mêmes du jeu
    for X, Y, Z, rr, *rgb in json.loads(subprocess.run(['/tmp/verif_entremonde', 'json', 'reve', '17.2'], capture_output=True, text=True).stdout)['boules']: boule((Y / 72 + .3, X / 100 + 1.6, Z / 72 - .1), rr / 72, mat('#%02x%02x%02x' % tuple(int(c) for c in rgb), .6, .3), seg=24)
    for i in range(70): boule((g.uniform(-55, 55), 75, g.uniform(8, 42)), g.uniform(.1, .32), mat('#fff6dc', .5, 1.), seg=12)
    camera((0, -7.6, 2.3), (0, 3, 2.35), 32); lampe((-5, -8, 8), (0, 0, .5), 800, 3, '#ffe9d0'); lampe((0, 0, 0), (.3, .8, -1), 1.1, .1, '#aeb6ff', 'SUN')
if scene.startswith('fin'):
    # fin:N : il flotte avec son arme dans le monde blanc ; une goutte de couleur tombe, le monde se pose et se colore autour de lui
    BL = '#f4eee2'; TC, TB, VI = 4., 16., .83   # la première couleur, le boum (mêmes temps que la musique), la vitesse de la vague
    fond(lin('#ffeacb'), .8); libres = []
    def libre(O):
        """ces pièces gardent leurs couleurs : elles viennent du héros"""
        for o in O:
            for i, m in enumerate(o.data.materials if o.type in ('MESH', 'CURVE') else ()):
                n = 'libre_' + m.name.replace('libre_', ''); q = bpy.data.materials.get(n) or m.copy(); q.name = n; o.data.materials[i] = q
    nu = heros((0, 0, 0), (0, 0, -8), 'content'); lui = charge('guerrier', visage='attaque', cache=('arme',)); lui['racine'].rotation_euler = (0, 0, math.radians(-8)); E = epee(.95)
    P0 = nu['bras_d'].location.copy(); G0 = nu['bras_g'].location.copy(); J0 = {n: nu[n].location.copy() for n in ('jambe_g', 'jambe_d')}; libre([o for O in (nu, lui) for o in O.values()] + list(E.children))
    boules_ = [boule((0, 0, 0), .001, mat(c, .6, .12), seg=20) for c in [OR, '#3f7fd0', JA, '#e8488a', '#22a9b8'] * 5]; libre(boules_)
    bouffe = [motte((0, 0, 0), .001, mat('#fff4e0', .8, .3), i, .25, 4) for i in range(16)]; libre(bouffe)
    av = set(bpy.data.objects); PT = pot((0, 0, 0), 11., '#2f8f8a', '#e07a3f', nom=NOMS[0][0], garde=NOMS[0][1])   # le pot, qui s'en va derrière les nuages
    NU = [(motte((0, 0, 0), .001, mat('#fff6e6', .9, .35), i * 1.7, .24, 4), x, z, q) for i, (x, z, q) in enumerate(((-13, -7, 8), (-4, -10, 9), (6, -9, 9.5), (14, -5, 8), (-15, 3, 6), (16, 4, 6.5), (-22, -6, 6), (23, -7, 7), (9, 1, 4.6), (-10, 0, 4.4)))]; libre(set(bpy.data.objects) - av)
    nappe(lambda u, v: ((u - .5) * 190, -22 + 170 * v, -.02 + (.5 + .5 * math.sin(u * 14 + v * 5)) * 1.8 * min(1, max(0, (v - .2) * 4)) ** 2), mat('#e3a057', .9, 0), 110, 110)
    ciel = boule((0, 10, 0), 118, mat('#7cc9d6', 1, .95), seg=64); ciel.visible_shadow = ciel.visible_diffuse = ciel.visible_glossy = False
    T = []; tb = bpy.data.objects.new('etabli', None); S.collection.objects.link(tb); tb.location = (2.3, .9, 0); tb.rotation_euler = (0, 0, math.radians(-14))   # la table où il vient de la faire
    for o in [boite((0, 0, .82), (1.9, .95, .2), mat('#8a5a34', .8), .08)] + [boite((x, y, .36), (.2, .2, .74), mat('#6e4527', .8), .05) for x in (-.78, .78) for y in (-.32, .32)] + [motte((-.55, 0, 1.02), .2, mat('#3f7fd0', .7), 1, .2, 4), motte((-.1, .12, 1.0), .16, mat(JA, .7), 2, .2, 4), motte((.35, -.1, 1.02), .19, mat(OR, .7), 3, .2, 4), tube([(.5, .2, .98), (.75, .1, .98)], .06, mat('#e8488a', .7))]: o.parent = tb
    # déjà là, en blanc ; naît : sort du sol quand la couleur arrive
    for n, q, z, t, naît in (('western_eglise', (-15, 30, .4), 200, 11, 0), ('western_saloon', (17, 32, .6), 12, 11, 0), ('desert_butte_1', (33, 62, 0), 40, 28, 0), ('desert_butte_1', (-40, 66, 0), 160, 32, 0), ('desert_cactus_1', (-7.5, 14, 0), 0, 4, 0), ('desert_cactus_2', (8.6, 13, 0), 30, 3.4, 0), ('western_chariot', (-12, 12, 0), 60, 4.4, 0),
            ('desert_butte_2', (4, 74, 0), 10, 26, 1), ('desert_butte_3', (-68, 60, 0), 80, 30, 1), ('desert_butte_2', (66, 58, 0), 120, 30, 1), ('western_chateau_eau', (7.5, 30, .4), 0, 9, 1), ('desert_rocher_1', (-4.6, 5.2, 0), 20, 1.8, 1), ('desert_rocher_2', (6.2, 4.2, 0), 60, 1.6, 1), ('desert_rocher_3', (11.5, 8, 0), 60, 2.6, 1), ('desert_cactus_3', (4.2, 8.6, 0), 0, 2.6, 1), ('desert_cactus_1', (14.5, 19, .2), 50, 4.4, 1), ('desert_cactus_2', (-10.5, 7, 0), 0, 2.4, 1), ('desert_crane_vache', (-2.7, 2.7, 0), 30, .8, 1), ('desert_poteau', (-4.6, 19, .1), 0, 4.6, 1), ('desert_poteau', (2.2, 24, .2), 0, 4.8, 1), ('western_tonneau', (3.4, 1.9, 0), 0, .9, 1), ('desert_cactus_1', (-20, 22, .2), 90, 4.6, 1), ('desert_cactus_3', (-3.4, -3.4, 0), 0, 1.7, 1), ('desert_rocher_1', (5., -2.6, 0), 0, 1.3, 1)): T.append((objet(n, q, (0, 0, z), t), naît))
    T = [(O['racine'], O['racine'].location.copy(), O['racine'].rotation_euler.copy(), O['racine'].scale.copy(), math.hypot(O['racine'].location.x, O['racine'].location.y), b) for O, b in T] + [(tb, tb.location.copy(), tb.rotation_euler.copy(), tb.scale.copy(), 2.4, 0)]
    # la vague de couleur : tout est blanc au-delà de son rayon
    ondes = []
    for m in bpy.data.materials:
        if m.name.startswith('libre_') or not m.use_nodes or 'Principled BSDF' not in m.node_tree.nodes: continue
        n, l = m.node_tree.nodes, m.node_tree.links; b = n['Principled BSDF']; e = b.inputs['Base Color']; x = n.new('ShaderNodeMix'); x.data_type = 'RGBA'; x.inputs[6].default_value = (*lin('#fbf5ea' if m == ciel.data.materials[0] else BL), 1)
        if e.is_linked: l.new(e.links[0].from_socket, x.inputs[7])
        else: x.inputs[7].default_value = e.default_value
        def op(o, a, q):
            k = n.new('ShaderNodeMath'); k.operation = o
            for i, w in enumerate((a, q)):
                if isinstance(w, (int, float)): k.inputs[i].default_value = w
                else: l.new(w, k.inputs[i])
            return k.outputs[0]
        geo = n.new('ShaderNodeNewGeometry'); sep = n.new('ShaderNodeSeparateXYZ'); l.new(geo.outputs['Position'], sep.inputs[0]); com = n.new('ShaderNodeCombineXYZ'); l.new(sep.outputs[0], com.inputs[0]); l.new(sep.outputs[1], com.inputs[1]); lo = n.new('ShaderNodeVectorMath'); lo.operation = 'LENGTH'; l.new(com.outputs[0], lo.inputs[0])
        br = n.new('ShaderNodeTexNoise'); br.inputs['Scale'].default_value = .02 if m == ciel.data.materials[0] else .55; br.inputs['Detail'].default_value = 0; l.new(geo.outputs['Position'], br.inputs['Vector']); R = n.new('ShaderNodeValue'); ondes.append(R)
        l.new(op('GREATER_THAN', R.outputs[0], op('MULTIPLY', lo.outputs['Value'], op('ADD', op('MULTIPLY', br.outputs[0], .9), .55))), x.inputs[0]); l.new(x.outputs[2], e); l.new(x.outputs[2], b.inputs['Emission Color'])
    lampe((0, 0, 0), (.6, .75, -.9), 1.7, .06, '#fff1dc', 'SUN'); camera((0, -5, 2), (0, 0, 1), 32); cam = S.camera
    def rebond(k): return 0. if k <= 0 else 1 - math.exp(-1.7 * k) * math.cos(2.3 * k)   # comme dans l'eau
    def moment(t):
        R = 0 if t < TC else .3 + VI * (t - TC) ** 2 + 60 * max(0, t - TB + .8) ** 2
        for o in ondes: o.outputs[0].default_value = R
        for i, (r, l0, r0, e, d, b) in enumerate(T):
            k = t - TC - math.sqrt(max(0, d - .3) / VI)
            if b: z = rebond(k); x = z ** .5 if z > 0 else 0; leve = .35 * min(d, 12) ** .5 * (1 - doux(0, 2.6, k))
            else: z = x = 1; leve = (.25 + .1 * min(d, 40)) * (1 - doux(-1.2, 2.2, k))   # les morceaux flottent, puis se posent
            r.scale = (e.x * max(x, .0001), e.y * max(x, .0001), e.z * max(z, .0001)); r.location = l0 + Vector((0, 0, leve * (1 + .22 * flot(t, 6.5, i * 1.9)))); q = min(1, leve) * .07; r.rotation_euler = (r0.x + q * flot(t, 8, i), r0.y + q * flot(t, 9.5, i * 2.3), r0.z)
        # il flotte, lève doucement son arme, une goutte de couleur en tombe
        leve = doux(1.2, 3.2, t); fini = t >= TB; O = lui if fini else nu; pose = doux(12.5, TB, t); haut = (.75 + .2 * flot(t, 5.5)) * (1 - pose)
        for Q, vu in ((nu, not fini), (lui, fini)):
            for o in Q.values():
                if o.type == 'MESH' and not (o.name.startswith('visage') and o.hide_viewport) and not o.name.startswith('arme'): o.hide_render = not vu
            Q['racine'].location = (0, 0, haut); Q['racine'].rotation_euler = [math.radians(a) for a in (5 * flot(t, 7.5) * (1 - pose), 6 * flot(t, 6.2, 1) * (1 - pose), -8 + 14 * flot(t, 13) * (1 - pose))]
        nu['bras_d'].location = P0 + Vector((.05, 0, .85 + .06 * flot(t, 4))) * leve; nu['bras_g'].location = G0 + Vector((.08, 0, .16 + .12 * flot(t, 4.8)))
        for q, (n, z0) in enumerate(J0.items()): nu[n].location = z0 + Vector((0, .1 * flot(t, 4.2, q * 2.4), .05 * flot(t, 3.6, q * 2))) * (1 - pose)
        h = main(O); E.location = h + Vector((0, -.06, 0)); E.rotation_euler = (math.radians(mel(18, -4, leve) + 4 * flot(t, 5)), math.radians(5 * flot(t, 6)), math.radians(-8)) if not fini else (math.radians(24), math.radians(-12), 0)
        for i, o in enumerate(boules_):   # les gouttes de couleur tournent lentement autour de lui ; la première tombe et colore le sol
            k = t - 2.6 - .28 * i; q = (.06 + .03 * (i % 4)) * doux(0, 1.4, k) * (1 - doux(TB - .5, TB + .3, t)); a = pi / 2 + 1.95 * flot(t, 26, i * 2.4); d = mel(.35, 1.5 + 1.3 * ((i * 7) % 11) / 11, doux(0, 5, k)); o.location = (d * math.cos(a), d * math.sin(a) * .8 + .25, mel(2.5, .7 + 2.4 * ((i * 5) % 13) / 13, doux(0, 5, k)) + .14 * flot(t, 5, i))
            if i == 0: q = .15 * doux(2.2, 3., t) * (t < TC + .05); c = max(0, (t - 3.) / (TC - 3.)); o.location = (mel(-.75, -.1, c), mel(-.35, -.3, c), mel(2.2, .08, c * c))
            o.scale = (max(q, .0001),) * 3
        for i, o in enumerate(bouffe): k = (t - TB + .7) / 2.4; a = i * 2.4 + .25 * t; q = 0 if not 0 < k < 1 else 1.05 * math.sin(pi * k ** .75) ** .6; o.location = (mel(.35, 2.9, k * k) * math.cos(a), mel(.35, 2.4, k * k) * math.sin(a) - .3, .4 + 1.3 * ((i * 7) % 16) / 16 + .9 * k * k); o.scale = (max(q * (.65 + .3 * (i % 3) / 2), .0001),) * 3
        w = doux(17.6, 20., t); z = doux(TB, TB + 2, t); part = max(0, t - 21) ** 2 * 4
        for o in PT.children: o.hide_render = t < TB + .5
        PT.location = (3, 74, 42 + part + .5 * flot(t, 5)); PT.rotation_euler = (math.radians(24), math.radians(-13 + 3 * flot(t, 6)), math.radians(4))
        for i, (o, x, y, q) in enumerate(NU): o.location = (3 + x + .35 * (t - TB), 60, 45 + y + .3 * flot(t, 6, i)); o.scale = (max(q * z, .0001), max(q * z * .6, .0001), max(q * z * .72, .0001))
        u = doux(4.5, 15.5, t); f = 1 - doux(14, 17, t)   # la caméra flotte aussi : lente, deux degrés de roulis au plus
        cam.location = (mel(.9, 0, u) + .3 * flot(t, 12) * f, mel(-5.6, -8.8, u), mel(1.9, 4.3, u) + .15 * flot(t, 7) * f); vise(cam, (mel(.1, 0, u), mel(0, 5, u), mel(1.75, 1.9, u) + 4.7 * w), 2 * flot(t, 11) * f); cam.data.lens = mel(33, 29, u)
    film(moment)
if scene.startswith('pate'):
    # ---------------------------------------------------------------- 0. la boîte à pâte (images de Benjamin) : pâte brute, pots géants, créations d'enfant
    TE = ['#2f8f8a', '#3c6fa8', '#7a5aa8', '#2f8f8a', '#c05a78', '#3c6fa8']
    if scene == 'pate_voyage':
        fond(lin('#f6e6cf'), .8); maille('sol', [(-60, -60, -.02), (60, -60, -.02), (60, 60, -.02), (-60, 60, -.02)], [(0, 1, 2, 3)], mat('#f3dfc0', .9))
        for i in range(-4, 5):
            for j in range(-3, 4):
                k = (i * 3 + j * 5) % 7; x = i * 4.75 + (2.37 if j % 2 else 0); y = j * 4.1; pot((x + g.uniform(-.2, .2), y + g.uniform(-.2, .2), 0), 1.95, TE[(i + 2 * j) % 6], PC[k], (0, 0, g.uniform(0, 360)), True, PC[k], ferme=False, s=i * 3.1 + j * 7.7)
        for i in range(24): x, y = g.uniform(-11, 11), g.uniform(-7, 7); boule((x, y, g.uniform(4.2, 9)), g.uniform(.12, .32), mat(PC[i % 7], .6, .12), seg=24)
        heros((.7, -1.3, 8.2), (-62, 16, 22), 'peur', VOL, 1.35); camera((0, -5.6, 17.4), (0, .2, 0), 33, 10); lampe((0, 0, 0), (.5, .5, -1), 2.2, .1, '#fff1dc', 'SUN')
    elif scene == 'pate_devine':
        # le monde est au fond d'un pot, mais rien ne le dit : une paroi ronde, un rond de lumière très haut
        fond(lin('#fff3d6'), 1.); R = 34.
        nn = 160; Z = (-6, 0, 4, 8, 12, 16, 20, 23, 24.); RR = (.97, 1, 1, 1, 1, .97, .9, .8, .78); v = [(R * q * (1 + .045 * abs(math.cos(5 * 2 * pi * j / nn))) * math.cos(2 * pi * j / nn), 8 + R * q * (1 + .045 * abs(math.cos(5 * 2 * pi * j / nn))) * math.sin(2 * pi * j / nn), z) for q, z in zip(RR, Z) for j in range(nn)]
        maille('paroi', v, [(i * nn + j, i * nn + (j + 1) % nn, (i + 1) * nn + (j + 1) % nn, (i + 1) * nn + j) for i in range(len(Z) - 1) for j in range(nn)], mat('#58b5ad', .8, .1))
        for i in range(26):
            a = .1 + pi * .98 * (i % 13) / 12.; d = 16 + 9 * (i // 13) + g.uniform(-2, 2); motte((d * math.cos(a) * 1.05, 6 + d * math.sin(a) * .95, -1 + 1.3 * (i // 13)), (g.uniform(4, 6.4), g.uniform(4, 6), g.uniform(3., 5.6) + 1.6 * (i // 13)), mat(PC[(i * 3 + i // 13) % 7], .8, .08), i * 2.3, .3)
        motte((0, 3, -7.05), (14, 13, 7), mat('#f2c53d', .85, .06), 1., .05, 6)
        arc_en_ciel((1.5, 17, 0), 9.6, .72, ['#e8584a', '#f08a3c', '#f2c53d', '#5cbf6a', '#2f9fc4', '#6a5cc8'], -6, -8)
        for a in range(9): motte((-9 + 18.5 * (a % 2) + g.uniform(-2, 2), 5 + a * .8, -.3), g.uniform(.5, 1.1), mat(PC[a % 7], .8, .1), a, .28, 4)
        chenille(3.2, 4.2, sol(3.2, 4.2) - .1, .78, PC[3:] + PC[:2]); champignon(-4.4, 4.2, sol(-4.4, 4.2), 1.6, '#e8584a'); champignon(-5.7, 5.2, sol(-5.7, 5.2), 1., '#6a5cc8'); etoile(-2.6, 7., .1, .85, '#f08a3c')
        heros((0, -.6, sol(0, -.6)), (0, 0, -10), 'neutre')
        for i, c in enumerate(['#e8622a', '#3f7fd0', '#efbd2e', '#e8622a', '#b9b1a6']): a = math.radians(200 - 55 * i); x, y = 2.6 * math.cos(a), -.7 + 1.2 * math.sin(a); boule((x, y, sol(x, y) + .27), .3, mat(c, .6, .12), seg=32)
        camera((0, -8.4, 2.9), (0, 4, 3.7), 25); lampe((0, 10, 33), (0, 6, 0), 9000, 14, '#fff0cc'); lampe((-5, -9, 10), (0, 2, 0), 620, 5, '#fff4e4')
    elif scene == 'pate_vu':
        fond(lin('#ffcf9e'), 1.); nappe(lambda u, v: ((u - .5) * 170, -14 + 150 * v, -.03 + 1.2 * max(0, v - .16) * (1 + math.sin(u * 19 + v * 6)) * 3), mat('#f2cf8e', .9), 90, 90)
        pot((-10.5, 15, 0), 6.6, '#2f8f8a', '#e07a3f', (0, 0, 32), nom=NOMS[0][0], garde=NOMS[0][1])
        pot((12, 18, .2), 6.6, '#7a5aa8', '#f2c53d', (0, 0, -20), True, '#e8689a', ferme=False, s=2)
        for i, (x, y, z, r) in enumerate(((9.6, 12.1, 9.4, 1.9), (8.6, 10.6, 6., 2.), (8., 10., 2.9, 2.2), (7.2, 9.0, .6, 2.3))): motte((x, y, z), (r, r * .9, r * 1.2), mat('#e8689a', .8, .08), i + 20, .26)   # elle a débordé
        pot((-27, 38, .5), 6.5, '#c05a78', '#5cbf6a', (0, 0, 10)); pot((-13, 47, .8), 7.5, '#3c6fa8', '#e8584a'); pot((30, 44, .8), 7., '#2f8f8a', '#6a5cc8', (0, 0, 40)); pot((46, 60, 1), 8, '#3c6fa8', '#f2c53d'); pot((-48, 60, 1), 8, '#7a5aa8', '#2f9fc4')
        arc_en_ciel((.6, 34, 0), 15, 1.05, ['#e8584a', '#f08a3c', '#f2c53d', '#5cbf6a', '#2f9fc4', '#6a5cc8'], 0, 4)
        bete(3.6, 4.6, 0, 1.15, '#3f56a8', ['#f2c53d', '#e8584a', '#5cbf6a']); champignon(-4.3, 4.6, 0, 1.4, '#e8584a'); etoile(-3.0, 8.4, 0, 1.0, '#f2c53d'); chenille(.8, 9.5, 0, .7, PC)
        for i in range(8): motte((g.uniform(-9, 9), g.uniform(3, 12), .1), g.uniform(.25, .6), mat(PC[i % 7], .8, .1), i, .28, 4)
        heros((0, -1.6, 0), (0, 0, -10), 'neutre'); camera((0, -8.4, 2.1), (0, 4, 3.75), 25); lampe((0, 0, 0), (.55, .8, -.75), 2.1, .06, '#fff0d8', 'SUN')
    else:
        fond(lin('#ffe6c6'), .85); nappe(lambda u, v: ((u - .5) * 60, -8 + 14 * min(1, v * 1.6), 9 * max(0, v - .625) ** 1.3 * 6), mat('#f3dfc0', .9), 4, 60)
        for i, ((n, k), c, q) in enumerate(zip(NOMS, ('#2f8f8a', '#7a5aa8', '#c05a78'), ('#e07a3f', '#f2c53d', '#2f9fc4'))): pot(((i - 1) * 2.95, .3 * abs(i - 1) * -1, 0), 1.15, c, q, (0, 0, (1 - i) * 15), nom=n, garde=k)
        for i in range(7): motte((-4.2 + 1.4 * i, -2. - .2 * (i % 2), .2), .26, mat(PC[i], .8, .1), i, .28, 4)
        camera((0, -9.6, 2.3), (0, 0, .98), 56); lampe((0, 0, 0), (.4, .8, -.8), 2.3, .08, '#fff0d8', 'SUN')
elif scene.startswith('nuit'):
    # ---------------------------------------------------------------- A. la nuit liquide : une rivière de pâte qui brille dans le noir, lente
    N = ['#1c1a4a', '#2b2470', '#1c1a4a', '#43309a', '#1c1a4a', '#17627e', '#2b2470', '#35e0d0', '#1c1a4a', '#7a3cc0', '#2b2470', '#ff5fb0', '#1c1a4a', '#2f4fc0', '#2b2470', '#ffd75a']
    BR = {'#35e0d0': .9, '#ff5fb0': .8, '#ffd75a': 1., '#7a3cc0': .45, '#17627e': .3}
    fond(lin('#15123c'), .9)
    if scene.startswith('nuit:'):
        # nuit:N : il flotte sur le dos au-dessus de la rivière, vue de haut
        C = [(-5, 2.5, 4.2, .9), (6.5, -1.5, 3.6, -.8), (1.5, 6.5, 3.4, .7), (-9, -5.5, 3.2, -.7), (12, 6, 3.6, .8)]; nn = (1400, 870) if '-' in scene else (1500, 930); riv = [None]
        O = heros((0, 0, 5.), (-80, 0, 24), 'content', VOL, 1.3); bd = [(O[k], O[k].rotation_euler.copy(), i) for i, k in enumerate(VOL)]; lampe((-1, -7, 10), (.6, -1.6, 5.5), 420, 2, '#ffe9d0')
        bu = [(boule((0, 0, 0), g.uniform(.05, .2), mat(['#ffd75a', '#35e0d0', '#ff5fb0', '#fff6dc'][i % 4], .5, 1.), seg=20), g.uniform(-13, 13), g.uniform(-7.5, 7.5), g.uniform(0, 6)) for i in range(60)]
        camera((0, -5.5, 15.5), (0, .1, 0), 36); lampe((0, 0, 0), (.4, .6, -1), 1.7, .1, '#aeb6ff', 'SUN'); lampe((-5, 2.5, 5), (-5, 2.5, 0), 260, 3, '#54fff0'); lampe((6.5, -1.5, 5), (6.5, -1.5, 0), 260, 3, '#ff7cc4')
        def moment(t):
            D = [(x + .5 * flot(t, 16, i), y + .4 * flot(t, 13, i * 2), r, q + math.copysign(.028 * t, q)) for i, (x, y, r, q) in enumerate(C)]
            def ba(u, v): x, y = remous((u - .5) * 46, (v - .5) * 30, D); return y * 1.15 + .9 * np.sin(x * .35 - .35 * t) + 60 + .22 * t
            riv[0] = refaire(riv[0], lambda u, v, h: np.stack([(u - .5) * 46, (v - .5) * 30, h + .25 * np.sin(u * 13 + .5 * t) * np.sin(v * 9 - .4 * t)], -1), ba, .3, N, *nn, brille=BR)
            h = O['racine']; h.location = (.6 + .9 * flot(t, 17), -1.6 + .5 * flot(t, 12, 1), 5 + .35 * flot(t, 6)); h.rotation_euler = (Matrix.Rotation(math.radians(24 + 4 * t), 3, 'Z') @ Matrix.Rotation(math.radians(-72 + 7 * flot(t, 7)), 3, 'X') @ Matrix.Rotation(math.radians(9 * flot(t, 8.5)), 3, 'Y')).to_euler()
            for o, e, i in bd: o.rotation_euler = (e.x + .2 * flot(t, 5, i * 1.4), e.y + .2 * flot(t, 6.2, i), e.z)
            for i, (o, x, y, z) in enumerate(bu): z = (z + .16 * t) % 6; o.location = (x + .3 * flot(t, 7, i), y + .3 * flot(t, 8, i * 2), z)
            S.camera.location = (.6 * flot(t, 18), -5.5, 15.5 - .1 * t); vise(S.camera, (.3 * flot(t, 18), .1, 0), 6 + 3 * flot(t, 15))
        film(moment)
    elif scene == 'nuit_voyage':
        C = [(-5, 2.5, 4.2, .9), (6.5, -1.5, 3.6, -.8), (1.5, 6.5, 3.4, .7), (-9, -5.5, 3.2, -.7), (12, 6, 3.6, .8)]
        def ou(u, v, h): return np.stack([(u - .5) * 42, (v - .5) * 26, h], -1)
        def ba(u, v): x, y = remous((u - .5) * 42, (v - .5) * 26, C); return y * 1.15 + .9 * np.sin(x * .35) + 60
        pate(ou, ba, .3, N, 1500, 930, brille=BR)
        heros((1.6, -2.6, 5.), (-62, 18, 24), 'peur', VOL, 1.3); lampe((-1, -7, 10), (1.6, -2.6, 5.5), 420, 2, '#ffe9d0')
        for i in range(46): x, y = g.uniform(-13, 13), g.uniform(-7.5, 7.5); boule((x, y, g.uniform(.8, 5)), g.uniform(.05, .2), mat(['#ffd75a', '#35e0d0', '#ff5fb0', '#fff6dc'][i % 4], .5, 1.), seg=20)
        camera((0, -5.5, 15.5), (0, .1, 0), 36, 9)
        lampe((0, 0, 0), (.4, .6, -1), 1.7, .1, '#aeb6ff', 'SUN'); lampe((-5, 2.5, 5), (-5, 2.5, 0), 260, 3, '#54fff0'); lampe((6.5, -1.5, 5), (6.5, -1.5, 0), 260, 3, '#ff7cc4')
    else:
        C = [(-14, 16, 8, .8), (15, 22, 9, -.8), (0, 42, 12, .7), (-9, 1, 4, -.5), (10, 4, 4, .5)]
        def ou(u, v, h): return np.stack([(u - .5) * 120 * (.35 + v), -8 + 78 * v ** 1.4, h - .75], -1)
        def ba(u, v): x, y = remous((u - .5) * 120 * (.35 + v), -8 + 78 * v ** 1.4, C); return y * .62 + 1.1 * np.sin(x * .2) + 60
        pate(ou, ba, .5, N, 1500, 1000, brille=BR)
        tour([(.01, .02), (2.6, .02), (3.5, -.08), (3.9, -.5), (3.7, -1.1)], mat('#4a3aa8', .8, .15), sub=1)   # un galet
        heros((0, -.4, 0), (0, 0, -16), 'neutre', {'tete': (-8, 0, 0)})
        for i, c in enumerate(['#ff7a3a', '#4aa0ff', '#ffd75a', '#ff7a3a', '#e8e0d0']): a = math.radians(205 - 57 * i); boule((2.5 * math.cos(a), .3 + 1.5 * math.sin(a), .3), .3, mat(c, .5, .8), seg=32)
        for k, (c, x0, d, z) in enumerate([('#35e0d0', -4, 58, 17), ('#7a5cff', 10, 66, 22), ('#ff5fb0', -16, 72, 25), ('#2f7fd0', 22, 62, 15)]):   # des rubans de pâte dans le ciel
            nappe(lambda u, v, x0=x0, d=d, z=z, k=k: (x0 + (u - .5) * 74, d + 4.5 * math.sin(u * 9 + k * 2), z + 5 * math.sin(u * 5 + k) - v * (3.4 + 1.6 * math.sin(u * 11 + k))), mat(c, .6, .75), 90, 4, epais=.5)
        for i in range(70): boule((g.uniform(-55, 55), 75, g.uniform(8, 42)), g.uniform(.1, .32), mat('#fff6dc', .5, 1.), seg=12)
        camera((0, -7.6, 3.1), (0, 3, 2.35), 32); lampe((-5, -8, 8), (0, 0, .5), 900, 3, '#ffe9d0'); lampe((0, 0, 0), (.3, .8, -1), 1.1, .1, '#aeb6ff', 'SUN')
elif scene.startswith('page'):
    # ---------------------------------------------------------------- B. la page blanche : rien n'existe encore, la couleur vient du héros
    BL = '#f4eee2'; K = ['#e8622a', '#3f7fd0', '#efbd2e', '#e8488a', '#22a9b8', '#4db86a', '#7a4fc0']
    fond(lin('#fbf5ea' if scene == 'page_voyage' else '#ffeacb'), 1. if scene == 'page_voyage' else .8)
    if scene == 'page_voyage':
        for i in range(34):   # de longs fils de pâte qui se déroulent avec lui
            a = i * 2.4; d = 1.9 + .32 * i; x, y = d * math.cos(a), 2.5 + d * math.sin(a) * .8; r = .12 + .16 * g.random(); s = g.random() * 6; q = .3 + .5 * g.random()
            colombin([(x + q * math.sin(z * .55 + s), y + q * math.cos(z * .6 + s), z) for z in np.arange(-30, 22, 1.6)], r, K[i % 7] if i % 3 else '#e6dccb')
        heros((0, 0, 0), (-28, 14, 20), 'peur', VOL, 1.25)
        for i in range(26): a = g.uniform(0, 6.3); d = g.uniform(1.4, 4); boule((d * math.cos(a), d * math.sin(a) * .7, g.uniform(-9, 5)), g.uniform(.07, .24), mat(K[i % 7], .6, .12), seg=24)
        camera((1.2, -5.2, 7.2), (.1, .2, -.1), 26, -14); lampe((0, 0, 0), (.35, .7, -1), 2.2, .1, '#fff4e4', 'SUN')
    else:
        nappe(lambda u, v: ((u - .5) * 160, -14 + 150 * v, -.02 + (.5 + .5 * math.sin(u * 14 + v * 5)) * 1.6 * min(1, max(0, (v - .16) * 4)) ** 2), mat(BL, .9, 0), 90, 90)
        for i in range(9):   # chaque pas laisse une flaque de couleur
            y = .9 + i * 1.25; x = 1.0 + i * .75 + .5 * math.sin(i * .9) + (.3 if i % 2 else -.3)
            c = K[i % 7]; e = .42 + .05 * i; w = g.random() * 6; tour([(.01, .1), (.7 * e, .1), (e, .05), (1.06 * e, -.03)], mat(c, .55, .12), c=(x, y, .0), seg=36, rot=(0, 0, w * 50))
            for j in range(3): a = w + j * 2.1; boule((x + 1.5 * e * math.cos(a), y + 1.5 * e * math.sin(a), .03), (.12 * e, .12 * e, .06), mat(c, .55, .12), seg=16)
        tour([(.01, .1), (.8, .1), (1.02, .05), (1.08, -.03)], mat('#7a4fc0', .55, .12), c=(0, -.15, 0), seg=40)
        heros((0, -.15, .1), (0, 0, 14), 'content')
        for i, c in enumerate(['#e8622a', '#3f7fd0', '#efbd2e', '#e8622a', '#b9b1a6']): a = math.radians(200 - 55 * i); boule((3. * math.cos(a), -.4 + 1.6 * math.sin(a), .3), .3, mat(c, .6, .12), seg=32)
        # au loin, un monde qui attend sa couleur
        for n, p, z, t in (('western_eglise', (-15, 30, .4), 200, 11), ('western_saloon', (17, 32, .6), 12, 11), ('desert_butte_1', (31, 58, 0), 40, 26), ('desert_butte_1', (-36, 62, 0), 160, 30), ('desert_cactus_1', (-7.5, 15, .1), 0, 4), ('desert_cactus_2', (8.6, 14, .1), 30, 3.4), ('western_chariot', (-13, 13, .1), 60, 4.4), ('arche', (4.5, 44, .8), 0, 11)): objet(n, p, (0, 0, z), t, '#efe7d8')
        camera((0, -8.2, 3.9), (.3, 3.2, 1.35), 32); lampe((0, 0, 0), (.6, .75, -.9), 1.5, .06, '#fff1dc', 'SUN')
elif scene.startswith('melange'):
    # ---------------------------------------------------------------- C. le grand mélange : la tour et l'Ouest pétris ensemble
    M = ['#ff6a3d', '#ffd23f', '#ff4f8b', '#7b3fe4', '#1fb5a8', '#fff0d0', '#3a6ff0']
    if scene == 'melange_voyage':
        fond(lin('#ffe2b8'), .8)
        def ou(u, v, h): a = 2 * pi * u; z = v ** 1.5 * 95 - 6; r = 7.2 - h + .8 * np.sin(z * .22 + a); return np.stack([r * np.cos(a) + 4.5 * np.sin(z * .045) * np.clip(z / 20, 0, 1), z, r * np.sin(a) + 3 * np.sin(z * .06) * np.clip(z / 20, 0, 1)], -1)
        def ba(u, v): z = v ** 1.5 * 95 - 6; return u * 14 + z * .27 + .35 * np.sin(z * .5 + u * 4 * pi) + 40
        pate(ou, ba, .75, M, 900, 1100, .25)
        heros((-.7, 2., -1.5), (-22, 25, 28), 'peur', VOL, 1.1)
        for n, p, r, t in (('porte', (2.9, 7, 1.6), (30, 40, 25), 3), ('tonneaux', (-3.3, 6.5, 1.7), (60, 20, 40), 2), ('desert_cactus_1', (2.8, 5., -1.7), (-30, 50, 10), 2.4), ('western_chariot', (-3.7, 10, -2.6), (30, -40, 60), 4), ('horloge', (.8, 13, 3.6), (20, 70, 15), 3.2), ('fauteuil', (1.9, 17, -3.), (70, 20, 90), 2.2), ('banniere', (-2.5, 19, 3), (10, 50, 30), 3.4), ('train_locomotive', (2.4, 32, .8), (20, 30, 60), 7), ('desert_cactus_2', (-1.8, 25, -.8), (60, 0, 20), 2.6)): objet(n, p, r, t)
        camera((0, -3.5, .4), (.2, 10, -.1), 21, 16); lampe((0, 45, 2), (0, 0, 0), 9000, 7, '#fff0c8'); lampe((0, -4, 4), (0, 8, 0), 700, 4, '#ffffff')
    else:
        fond(lin('#ff9e7a'), .9)
        def monde(c, R, n, t, fl, P=M):
            def ou(u, v, h): a = 2 * pi * u; b = pi * v; r = R + h; return np.stack([c[0] + r * np.sin(b) * np.cos(a), c[1] + r * np.sin(b) * np.sin(a), c[2] + r * np.cos(b)], -1)
            def ba(u, v): a = 2 * pi * u; b = pi * v; x, y, z = np.sin(b) * np.cos(a), np.sin(b) * np.sin(a), np.cos(b); w = t * z; x, y = x * np.cos(w) - y * np.sin(w), x * np.sin(w) + y * np.cos(w); return n * (x + .28 * np.sin(4 * y + 2 * z)) + 40
            pate(ou, ba, fl, P, 900, 600, .15)
        R = 5.; monde((0, 0, -R), R, 5.5, 2.6, .16, ['#7b3fe4', '#8f5cf0', '#ff6a3d', '#7b3fe4', '#1fb5a8', '#8f5cf0', '#ffd23f'])
        def dessus(n, lat, lon, t, tourne=0, enfonce=.15, c=(0, 0, -5.), R=5.):   # posé sur la petite planète, debout
            d = Vector((math.sin(math.radians(lat)) * math.cos(math.radians(lon)), math.sin(math.radians(lat)) * math.sin(math.radians(lon)), math.cos(math.radians(lat)))); O = objet(n, Vector(c) + d * (R - enfonce), (0, 0, 0), t); O['racine'].rotation_euler = (d.to_track_quat('Z', 'Y').to_matrix() @ Matrix.Rotation(math.radians(tourne), 3, 'Z')).to_euler()
        for a in (('western_saloon', 44, 150, 4.2, 200), ('porte', 38, 42, 2.8, 160), ('desert_cactus_1', 30, 100, 2.6, 0), ('horloge', 34, 68, 2.8, 180), ('desert_cactus_2', 58, 12, 2.4, 0), ('tonneaux', 42, 190, 1.7, 0), ('train_locomotive', 80, -12, 4.4, 90), ('pilier_casse', 64, 172, 2.4, 0), ('arche', 72, 120, 4, 0)): dessus(*a)
        heros((0, -1.2, -.02), (8, 0, -12), 'neutre')
        for i, c in enumerate(['#e8622a', '#3f7fd0', '#efbd2e', '#e8622a', '#b9b1a6']): a = math.radians(196 - 52 * i); x, y = 2.1 * math.cos(a), -1. + 1.2 * math.sin(a); boule((x, y, math.sqrt(26.6 - x * x - y * y) - 5 + .22), .27, mat(c, .6, .12), seg=32)
        for c, r, n, t, P in (((-13, 24, 6), 4.2, 5, 2, M), ((14, 30, 10), 5.5, 4, -2.5, ['#1fb5a8', '#fff0d0', '#3a6ff0', '#1fb5a8']), ((5, 40, 17), 3.2, 4, 3, ['#ffd23f', '#ff4f8b', '#fff0d0'])): monde(c, r, n, t, .2, P)
        dessus('western_eglise', 25, 250, 4.5, 0, .2, (-13, 24, 6), 4.2); dessus('desert_butte_1', 20, 200, 6, 0, .4, (14, 30, 10), 5.5); dessus('desert_cactus_1', 60, 20, 4, 0, .2, (-13, 24, 6), 4.2)
        for i in range(12): boule((g.uniform(-26, 26), g.uniform(26, 44), g.uniform(-6, 22)), g.uniform(.25, .8), mat(M[i % 7], .6, .12), seg=24)
        camera((0, -9.6, 3.4), (0, 2, 1.55), 33); lampe((0, 0, 0), (.55, .8, -.8), 2.6, .06, '#fff0d8', 'SUN')
rend(sortie, W, H, Q, 1.); print('OK', sortie)
