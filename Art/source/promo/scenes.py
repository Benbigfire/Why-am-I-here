"""Visuels promotionnels au style du jeu (BD avec empreintes) : une fonction par piste.
Chaque fonction monte sa scene pour un format ('capsule' 600x900 ou 'hero' 1920x620) et rend moment(t) : t va de 0 a 1, et 1 = 0 (boucle parfaite).
L'indice de la pate a modeler reste discret dans chaque piste ; le pot n'est jamais montre."""
import os, sys, math
BASE = os.environ.get('ARC_BASE', '/home/user/base'); sys.path.insert(0, os.path.join(BASE, 'Art', 'source', 'parodies'))
import base as B
from base import *
import numpy as np
from PIL import Image, ImageDraw, ImageFilter
pi = math.pi; g = np.random.default_rng(7)
sn = lambda t, n=1, d=0.: math.sin(2 * pi * n * t + d)            # n entier : la boucle se referme
doux = lambda a, b, t: (lambda k: k * k * (3 - 2 * k))(min(1, max(0, (t - a) / (b - a)))); mel = lambda a, b, k: a + (b - a) * k
bosse = lambda a, b, t, m=.12: doux(a, a + m, t) * (1 - doux(b - m, b, t))
rad = lambda q: [math.radians(a) for a in q]


def argile():
    """la matiere du jeu, avec ses empreintes discretes (alpha 2/255, dose 0,2)"""
    m = bpy.data.materials.get('argile')
    if m: return m
    m = bpy.data.materials.new('argile'); m.use_nodes = True; n = m.node_tree.nodes; l = m.node_tree.links; b = n['Principled BSDF']; a = n.new('ShaderNodeVertexColor'); a.layer_name = 'Color'
    def op(o, *v):
        q = n.new('ShaderNodeMath'); q.operation = o
        for i, w in enumerate(v):
            if isinstance(w, (int, float)): q.inputs[i].default_value = w
            else: l.new(w, q.inputs[i])
        return q.outputs[0]
    t = n.new('ShaderNodeTexImage'); t.image = bpy.data.images.load(os.path.join(BASE, 'Art/bd/empreinte.png'), check_existing=True); t.image.colorspace_settings.name = 'Non-Color'
    k = op('SUBTRACT', 1., op('MULTIPLY', op('MULTIPLY', t.outputs[0], op('MULTIPLY', op('GREATER_THAN', a.outputs['Alpha'], .004), op('LESS_THAN', a.outputs['Alpha'], .02))), .13)); v = n.new('ShaderNodeVectorMath'); v.operation = 'SCALE'; l.new(a.outputs['Color'], v.inputs[0]); l.new(k, v.inputs['Scale'])
    l.new(v.outputs[0], b.inputs['Base Color']); l.new(a.outputs['Color'], b.inputs['Emission Color']); l.new(op('GREATER_THAN', a.outputs['Alpha'], .3), b.inputs['Emission Strength']); b.inputs['Roughness'].default_value = .62
    return m
B.argile = argile


VISE = float(os.environ.get("VISE", 5))


class Perso:
    """un modele du jeu dont on peut bouger chaque morceau autour de son pivot, et changer le visage"""
    def __init__(s, nom, ou=(0, 0, 0), rz=0., ech=1., visage='neutre', cache=(), perso=True, doux=1):
        s.O = charge(nom, visage=visage, perso=perso, cache=cache, doux=doux); s.r = s.O['racine']; s.M = {k: o.matrix_local.copy() for k, o in s.O.items() if k != 'racine' and not k.startswith('visage')}; s.v = None; s.place(ou, (0, 0, rz), ech)
    def place(s, ou=None, rot=None, ech=None):
        if ou is not None: s.r.location = ou
        if rot is not None: s.r.rotation_euler = rad(rot)
        if ech is not None: s.r.scale = (ech,) * 3 if isinstance(ech, (int, float)) else ech
    def pose(s, **P):
        for k, a in P.items():
            if k not in s.M: continue
            L = s.M[k]; R = Matrix.Identity(3)
            for ax, v in zip('XYZ', a): R = Matrix.Rotation(math.radians(v), 3, ax) @ R
            d = Vector(a[3:6]) if len(a) > 3 else Vector((0, 0, 0)); s.O[k].matrix_local = Matrix.Translation(L.translation + d) @ R.to_4x4() @ Matrix.Translation(-L.translation) @ L
    def visage(s, v):
        if v == s.v: return
        s.v = v
        for k, o in s.O.items():
            if k.startswith('visage') and k != 'visage_mort':
                for q in [o] + list(o.children_recursive): q.hide_render = q.hide_viewport = k != 'visage_' + v


def decor(nom, ou, rz=0, taille=None, coul=None, ech=None, lisse=0):
    O = charge(nom, perso=False, doux=lisse); r = O['racine']; M = [o for o in O.values() if o.type == 'MESH' and not o.hide_render]
    P = np.array([o.matrix_world @ Vector(c) for o in M for c in o.bound_box]); r.scale = (ech or (taille / (P.max(0) - P.min(0)).max() if taille else 1),) * 3; r['bas'] = float(P.min(0)[2])
    if coul:
        for o in M: o.data.materials.clear(); o.data.materials.append(mat(coul, .85, .12))
    r.location = ou; r.rotation_euler = (0, 0, math.radians(rz)); return O


def toile(im, ou, w, h, nom, lueur=1.):
    """une image peinte au fond, qui s'eclaire toute seule : ni trait ni ombre"""
    q = '/tmp/promo_%s_%d.png' % (nom, os.getpid()); im.save(q); m = image_mat(q, lueur); b = m.node_tree.nodes['Principled BSDF']
    for l in list(b.inputs['Base Color'].links): m.node_tree.links.remove(l)
    b.inputs['Base Color'].default_value = (0, 0, 0, 1); b.inputs['Specular IOR Level'].default_value = 0; m.node_tree.nodes['Image Texture'].extension = 'EXTEND'
    o = nappe(lambda u, v: (ou[0] + (u - .5) * w, ou[1], ou[2] + (.5 - v) * h), m, 1, 1); o.visible_shadow = o.visible_diffuse = o.visible_glossy = False; return o


def fond_peint(im, y, nom):
    """toile du fond, exactement a la taille de ce que voit la camera (plus 6 %)"""
    c = B.S.camera; bpy.context.view_layer.update(); k = y - c.location.y; h = k * 36 / c.data.lens * 1.06; o = toile(im, (0, 0, 0), h * im.width / im.height, h, nom); o.matrix_world = c.matrix_world @ Matrix.Translation((0, 0, -k)) @ Matrix.Rotation(-pi / 2, 4, 'X'); return o


def degrade(L, H, C):
    y = np.linspace(0, 1, H); a = np.stack([np.interp(y, [c[0] for c in C], [int(c[1][i:i + 2], 16) for c in C]) for i in (1, 3, 5)], -1); return Image.fromarray(np.repeat(a[:, None], L, 1).astype('u1'))


def tourbillon(r, dose=26):
    """empreinte de doigt geante, a peine visible : l'indice du soleil"""
    n = 2 * r; y, x = np.mgrid[:n, :n]; X, Y = (x - r) / r, (y - r) / r; q = np.hypot(X * 1.15, (Y + .12) * .9) + .05 * np.sin(3 * X + 2 * Y); b = np.clip((Y - .15) / .6, 0, 1); q = q * (1 - b) + (Y * .95 + .45 * X * X) * b
    k = np.clip((.5 + .5 * np.cos(2 * pi * 7 * q) - .3) / .3, 0, 1) * np.clip((.86 - np.hypot(X, Y)) / .1, 0, 1); return Image.fromarray((k * dose).astype('u1'))


SOIR = [(0, '#4b4a9c'), (.3, '#8a62ac'), (.52, '#e07f86'), (.7, '#ff9e54'), (.85, '#ffcf62'), (1, '#ffe08a')]


def soir(L, H, sx, sy, sr, nuages=6, ligne=.8):
    """ciel du train au couchant, gros soleil bas"""
    im = degrade(L, H, [(a * ligne, c) for a, c in SOIR] + [(1, SOIR[-1][1])]).convert('RGB'); d = ImageDraw.Draw(im, 'RGBA'); r = np.random.default_rng(4)
    for k, a in ((1.9, 26), (1.5, 40), (1.22, 60)): d.ellipse((sx - sr * k, sy - sr * k, sx + sr * k, sy + sr * k), fill=(255, 226, 130, a))
    d.ellipse((sx - sr, sy - sr, sx + sr, sy + sr), fill='#fff0a0'); im.paste(Image.new('RGB', (2 * sr, 2 * sr), '#e88a3a'), (sx - sr, sy - sr), tourbillon(sr, 60)); d = ImageDraw.Draw(im, 'RGBA')
    for i in range(nuages):
        x, y, w = r.uniform(0, L), H * ligne * r.uniform(.12, .62), L * r.uniform(.05, .11)
        for q in range(6): a = r.uniform(.3, .62) * w * (1 - abs(q - 2.5) / 5); cx = x + (q - 2.5) * w * .36; d.pieslice((cx - a, y - a, cx + a, y + a), 180, 360, fill='#ffdcb4' if q % 2 else '#ffe7c4')
        d.rounded_rectangle((x - w * 1.15, y - 2, x + w * 1.15, y + w * .1), w * .05, fill='#f3b490')
    return im


def sable(amp=.5, c='#e08a48', y0=-14, creux=3.):
    return nappe(lambda u, v: ((u - .5) * 170, y0 + 120 * v, -.02 + (.5 + .5 * math.sin(u * 17 + v * 6)) * amp * min(1, max(0, (v - creux / 40) * 4)) ** 2), mat(c, .95), 130, 130)


# ------------------------------------------------------------------ 1. le pistolero, au couchant
def pistolero(f):
    cap = f == 'capsule'; fond(lin('#c78fb0'), .75)
    if cap: camera((.1, -5.0, .62), (-.12, 0, 1.68), 41); fond_peint(soir(1200, 1800, 690, 960, 440, 5, .74), 60, 'ciel')
    else: camera((-1.75, -5.2, .72), (-1.75, 0, 1.28), 47); fond_peint(soir(3000, 970, 2010, 500, 330, 8, .80), 60, 'ciel')
    sable(.8); P = Perso('pistolero', (.42 if cap else .55, 0, 0), -15 if cap else -24, 1.12, 'neutre', ('revolver_g', 'tromblon_main', 'revolver_etui'))
    for n, q, z, h in (('desert_butte_1', (-19, 44, -.6), 20, 15), ('desert_butte_2', (21, 48, -.6), 80, 15), ('desert_butte_3', (-40, 50, -.6), 10, 20), ('desert_butte_1', (44, 52, -.6), 200, 18), ('desert_cactus_1', (-6.5, 11, 0) if cap else (6.6, 9, 0), 20, 4.2), ('desert_cactus_2', (7.5, 14, 0), 0, 3.6), ('desert_cactus_1', (17, 20, .1), 130, 4.4), ('desert_cactus_2', (-23, 22, .1), 60, 4), ('desert_crane_vache', (1.7, -.7, 0) if cap else (-1.3, -.6, 0), 24, .95), ('desert_rocher_1', (2.3, 1.9, 0), 0, 1.2), ('desert_rocher_3', (-3.2, 4.4, 0), 50, 1.4), ('desert_rocher_2', (4.4, .2, 0), 50, 1.3)): decor(n, q, z, h)
    C = []
    for i, (x, y, n) in enumerate(((-7.6, 8.5, 'fusil'), (-5.2, 7.4, 'revolver'), (-10.2, 7.8, 'dynamite')) if not cap else ((-4.4, 17, 'fusil'), (4.6, 18, 'revolver'))): C.append((Perso('bandit_' + n, (x, y, 0), 25 if x < 0 else -25, 1.15, 'neutre'), i))
    V = decor('desert_virevoltant', (0, 5, .4), 0, 1.)['racine']; vy = 5 if cap else 4
    poux = [boule((0, 0, 0), .001, mat('#f3b98a', .9, .2), seg=16) for i in range(9)]
    lampe((0, 0, 0), (.35, -1, -.5) if cap else (.5, -1, -.45), 4.2, .05, '#ffb060', 'SUN'); lampe((-3.5, -6, 4.), (0, 0, 1.2), 520, 3, '#ffe4c8'); lampe((3.5, -4, 1.), (0, 0, 1.2), 90, 2, '#b58cff')
    def moment(t):
        w = bosse(.36, .86, t, .07); clin = .20 < t < .245 or .275 < t < .305   # il plisse les yeux, vise, puis se detend
        P.visage('attaque' if w > .5 else 'content' if clin else 'neutre')
        P.pose(corps=(1.2 * sn(t, 2), 0, 1.5 * sn(t)), tete=(mel(-3, 7, w) + 1.2 * sn(t, 2, .6), mel(0, -5, w), 2 * sn(t)), bras_d=(mel(34, 6, w) + 1.5 * sn(t, 2), 0, mel(-8, VISE if cap else -30, w)), bras_g=(4 * sn(t, 2, 1), 0, 0), bouclier=(1.5 * sn(t, 2, 2), 0, 1.5 * sn(t, 1, 1)))
        for q, i in C: q.pose(corps=(1.5 * sn(t, 2, i), 0, 0), tete=(0, 6 * sn(t, 1, i * 2), 0)); q.visage('attaque' if w > .5 else 'neutre')
        k = (t * 1.) % 1; e = 9 if cap else 17; V.location = (mel(-e, e, k), vy, .5 + .55 * abs(math.sin(pi * 5 * k))); V.rotation_euler = (0, 2 * pi * 4 * k, .4)
        for i, o in enumerate(poux): k = (t + i / 14) % 1; o.location = ((-6 if cap else -11) + 1.15 * i * (1 if cap else 1.5) + 3 * k, 2.5 + (i * 7 % 5), .1 + .5 * k); o.scale = (max(.001, .06 * math.sin(pi * k) * (1 + i % 3 * .4)),) * 3
    return moment, .95


# ------------------------------------------------------------------ 2. le guerrier et son epee molle, dans la tour
def guerrier(f):
    cap = f == 'capsule'; fond(lin('#3a4a70'), .38); R = np.random.default_rng(5)
    S_ = ['#5a626c', '#525a66', '#646468', '#4a545e']
    for i in range(-13, 14):
        for j in range(-6, 9): boite((i * 1.0 + (j % 2) * .5, j * .78, -.1 + R.uniform(-.025, .015)), (.95, .73, .2), mat(S_[R.integers(4)], .9), .05, (R.uniform(-1, 1), R.uniform(-1, 1), R.uniform(-1, 1)))
    for k in range(11):
        x = -15 - (k % 2) * .5
        while x < 15: w = R.uniform(1., 1.6); boite((x + w / 2, 6.6 + R.uniform(-.06, .06), .35 + k * .72), (w - .05, .8, .67), mat(S_[R.integers(4)], .9), .08); x += w
    P = Perso('guerrier', (.38 if cap else .1, 0, 0), 8, 1.15, 'neutre', ('arme',)); m = mat('#ff7a2e', .5, .05); mj = mat('#ffc83a', .5, .05)
    foe = [('squelette', -2.5, 2.5, 24), ('gobelin', 2.35, 2.1, -26), ('ogre', 1.3, 5.0, -8), ('armure', -1.6, 4.4, 12)] if cap else [('squelette', -2.9, 1.3, 28), ('gobelin', 2.6, 1.0, -28), ('ogre', 4.7, 4.1, -22), ('armure', -5.2, 2.9, 28), ('mutant', -7.6, 3.6, 34), ('gobelin', -1.7, 4.0, 10), ('squelette', 7.4, 2.4, -36), ('gobelin', 9.6, 3.6, -40), ('squelette', -10.2, 2.8, 40)]
    F = [(Perso(n, (x, y, 0), z, 1. if n != 'ogre' else .92, 'neutre'), i) for i, (n, x, y, z) in enumerate(foe)]
    for x, y in ((-3.7, 5.2), (3.7, 5.2)) if cap else ((-3.8, 5.0), (7.2, 5.0), (-11, 4.8)): decor('brasero', (x, y, 0), 0, 1.7); lampe((x, y - .4, 2.2), (x, y - 1, 0), 330, .4, '#ff8a3a', 'POINT')
    decor('os', (1.5, -.7, 0), 40, .6); decor('crane', (-1.5, -.55, 0), 25, .55)
    if not cap: decor('tas_de_cranes', (-6.4, .8, 0), 20, 1.9); decor('tas_de_cranes', (6.4, .4, 0), -20, 1.7); decor('champignons', (-4.1, .2, 0), 0, 1.1); decor('banniere', (-7.6, 6.1, 2.1), 0, 2.6); decor('banniere', (2.2, 6.1, 2.1), 0, 2.6)
    lampe((-2.5, -4.5, 5.5), (0, 0, 1), 560, 1.4, '#ffe2bd'); lampe((3, 5, 5), (0, 0, 1), 420, 2., '#5ad0ff'); lampe((-5, 3, 4), (-1, 0, 1), 160, 2, '#ff9a50')
    if cap: camera((.1, -6.7, 1.75), (0, 0, 2.05), 43)
    else: camera((-1.2, -7.4, 1.8), (-1.2, 0, 1.36), 53)
    fil = [None]
    def lame(b):
        """l'epee en pate : b = 0 droite, 1 toute molle"""
        if fil[0]:
            for o in fil[0]: d = o.data; bpy.data.objects.remove(o); (bpy.data.curves if isinstance(d, bpy.types.Curve) else bpy.data.meshes).remove(d)
        bpy.context.view_layer.update(); o = P.O['bras_d']; h = sum((o.matrix_world @ Vector(c) for c in o.bound_box), Vector()) / 8 + Vector((0, -.12, 0)); a = math.radians(8); p = Vector(h) + Vector((-.02, 0, .18)); Q = [p.copy()]; n = 14
        for i in range(n): a = math.radians(-6 - 172 * b * (i / n) ** .8); p = p + Vector((math.sin(a) * .115, -.012 * b, math.cos(a) * .115)); Q.append(p.copy())
        L = tube(Q, .105, m, perso=True); L.data.splines[0].order_u = 4
        for i, q in enumerate(L.data.splines[0].points): q.radius = 1.12 - .38 * max(0, i - 10) / 4
        fil[0] = [L, tube([h + Vector((-.27, 0, .16)), h + Vector((0, -.02, .14)), h + Vector((.27, 0, .16))], .075, mj, perso=True), boule(h + Vector((0, 0, -.2)), .1, mj, seg=20, perso=1), boule(Q[-1], .078, m, seg=20, perso=1)]
    def moment(t):
        # elle se redresse d'un coup, tient un instant, puis retombe en se balancant
        if t < .12: b = mel(.93, .0, doux(0, .12, t)) - .10 * math.sin(pi * t / .12)
        elif t < .42: b = .03 * math.sin((t - .12) * 60) * math.exp(-(t - .12) * 14)
        else: k = (t - .42) / .58; b = .93 * (1 - math.exp(-6.2 * k) * math.cos(15 * k)) if k < .97 else .93
        fier = .08 < t < .43; P.visage('attaque' if fier else 'peur' if .43 <= t < .62 else 'neutre')
        w = bosse(.03, .47, t, .07); P.pose(corps=(-3 * w + 1.2 * sn(t, 2), 0, 0), bras_d=(-38 - 26 * w, 0, 0, 0, 0, .10 + .22 * w), bras_g=(3 * sn(t, 2), 0, 0), tete=(mel(4, -7, w) + 1.2 * sn(t, 2), mel(-5, 0, w), mel(16, 0, w))); lame(max(-.12, b))
        for q, i in F:
            rit = t > .60 + .03 * (i % 4) and t < .96; q.visage('peur' if fier and t > .1 + .02 * (i % 3) else 'content' if rit else 'neutre'); k = abs(sn(t, 6, i)) * .07 if rit else 0; q.r.location.z = k; q.pose(tete=(0, 5 * sn(t, 1, i), 0))
    return moment, 1.15


# ------------------------------------------------------------------ 3. le mage aspire dans la spirale
def mage(f):
    cap = f != 'hero'; lar = f == 'large'; vx = -3.1 if lar else .2; M = ['#ff6a3d', '#ffd23f', '#ff4f8b', '#7b3fe4', '#1fb5a8', '#fff0d0', '#3a6ff0']; fond(lin('#ffe2b8'), .8); tun = [None]; NB = 14
    def ou(u, v, h, t): z = v ** 1.5 * 95 - 6; a = 2 * pi * (u - (z * .27 + .35 * np.sin(z * .5) + 7 * t) / NB); r = 7.2 - h + .8 * np.sin(z * .22 + a); k = np.clip(z / 20, 0, 1); return np.stack([r * np.cos(a) + 3.2 * np.sin(z * .045) * k, z, r * np.sin(a) + 2 * np.sin(z * .06) * k], -1)
    def pate(t, n=NB * 24 + 1, m=420):
        u, v = np.meshgrid(np.linspace(0, 1, n), np.linspace(0, 1, m)); b = u * NB; q = b - np.floor(b); h = .8 * np.sqrt(np.clip(1 - (2 * q - 1) ** 2, 0, 1)); P = ou(u, v, h, t).reshape(-1, 3).astype('f4')
        if tun[0]: tun[0].data.vertices.foreach_set('co', P.ravel()); tun[0].data.update(); return
        i = (np.arange(m - 1)[:, None] * n + np.arange(n - 1)[None]).ravel(); F = np.stack([i, i + 1, i + n + 1, i + n], 1); me = bpy.data.meshes.new('pate'); me.vertices.add(len(P)); me.vertices.foreach_set('co', P.ravel()); me.loops.add(F.size); me.loops.foreach_set('vertex_index', F.ravel().astype('i4')); me.polygons.add(len(F)); me.polygons.foreach_set('loop_start', np.arange(0, F.size, 4, dtype='i4')); me.update()
        for c in M: me.materials.append(mat(c, .55, .25))
        c = (np.floor((b[:-1, :-1] + b[1:, 1:]) / 2).astype(int) % 7).ravel(); me.polygons.foreach_set('material_index', c.astype('i4')); me.polygons.foreach_set('use_smooth', [True] * len(F)); me.validate(); tun[0] = bpy.data.objects.new('pate', me); B.S.collection.objects.link(tun[0])
    boule((2.4, 66, 1.6), 9, mat('#15123c', .9, .6), seg=48)
    for i in range(14): x, z = g.uniform(-4, 4), g.uniform(-4, 4); boule((2.4 + x, 66 - math.sqrt(84 - x * x - z * z), 1.6 + z), .16, mat('#fff6dc', .5, 1.), seg=12)
    H = [(Perso('mage', ech=1.6 if lar else 1.18 if cap else 1.1, visage='peur'), (1.0, .35, -.95) if lar else (0, .9, -.95) if cap else (1.0, .1, -.72), (-16, 14, 14), 0.)]
    if not cap: H += [(Perso(n, ech=.95, visage=v), p, q, d) for n, v, p, q, d in (('guerrier', 'peur', (-2.7, 3.2, -1.3), (-30, -40, 30), 1.4), ('clerc', 'neutre', (4.1, 3.6, .6), (20, 60, -20), 2.5), ('archer', 'peur', (3.6, 1.8, -1.75), (-20, 35, -30), 4.), ('pistolero', 'content', (-1.7, 6.2, 1.5), (15, -120, 10), 5.2))]
    L = []
    for i in range(46):
        c = mat(M[i % 7], .7, .14); r = g.uniform(.09, .34); o = boule((0, 0, 0), (r, r * g.uniform(.6, .9), r * g.uniform(.7, 1.)), c, seg=24) if i % 3 else tube([(-r * 1.6, 0, 0), (-r * .5, r * .4, 0), (r * .5, -r * .3, .1), (r * 1.6, r * .2, 0)], r * .38, c); L.append((o, g.uniform(0, 6.3), g.uniform(2.3, 5.4), g.random(), int(g.integers(1, 3))))
    camera((0, -3.5, .4), (vx, 10, -.1), 27 if lar else 24 if cap else 31, 10); lampe((0, 40, 2), (0, 0, 0), 7000, 7, '#fff0c8'); lampe((0, -4, 4), (0, 8, 0), 800, 4, '#ffffff')
    def moment(t):
        pate(t)
        for i, (p, l, q, d) in enumerate(H):
            p.place((l[0] + .16 * sn(t, 1, d), l[1] + .2 * sn(t, 1, d + 2), l[2] + .16 * sn(t, 1, d + 1)), (q[0] + 7 * sn(t, 1, d), q[1] + 14 * sn(t, 1, d + 1.5), q[2] + 8 * sn(t, 1, d + 3))); w = 14
            P = dict(bras_g=(-70 + w * sn(t, 2, d), 50 + w * sn(t, 1, d), 0), bras_d=(-60 + w * sn(t, 2, d + 2), -55 + w * sn(t, 1, d + 1), 0), jambe_g=(28 + 16 * sn(t, 2, d), 0, 0), jambe_d=(-24 - 16 * sn(t, 2, d), 0, 0), tete=(6 * sn(t, 1, d + 2), 7 * sn(t, 1, d), 0)); p.pose(**P)
            if i == 0: p.visage('touche' if .47 < t < .52 or .56 < t < .60 else 'peur')
        for i, (o, a, d, y, n) in enumerate(L): y = 1.2 + 32 * ((y - t) % 1); a = a + 2 * pi * t * -1 * (1 if i % 2 else .0) ; o.location = (d * math.cos(a), y, d * math.sin(a)); o.rotation_euler = (2 * pi * n * t + i, 2 * pi * t, 0); o.scale = [abs(s) for s in o.scale]
        vise(B.S.camera, (vx, 10, -.1), 10 + 3 * sn(t))
    return moment, 1.


# ------------------------------------------------------------------ 4. Vorgath de tout pres, et un tout petit heros
def vorgath(f):
    cap = f == 'capsule'; fond(lin('#241a3a'), .5); toile(degrade(16, 256, [(0, '#0c0a1c'), (.55, '#2a1236'), (.8, '#7a2420'), (1, '#c0452a')]), (0, 26, 8), 90, 36, 'nuit')
    D = Perso('dragon', (0, 2.5, -2.3) if cap else (1.25, 1.9, -2.72), 0 if cap else -10, 1., 'attaque', doux=1); R = np.random.default_rng(3)
    for i in range(-12, 13):
        for j in range(-5, 4): boite((i * .8 + (j % 2) * .4, j * .62, -.1 + R.uniform(-.02, .02)), (.76, .58, .2), mat(['#5a5668', '#524e60', '#646070', '#4a4658'][R.integers(4)], .9), .04, (R.uniform(-1, 1), R.uniform(-1, 1), R.uniform(-1, 1)))
    P = Perso('guerrier', (-.05, -2.2, 0) if cap else (-2.35, -1.3, 0), 176 if cap else 128, .42 if cap else .46, 'attaque')
    A = [] if cap else [(Perso(n, (x, y, 0), z, .46, 'peur'), i) for i, (n, x, y, z) in enumerate((('mage', -3.3, -1.2, 110), ('clerc', -4.1, -1.0, 100), ('archer', -4.95, -1.3, 95)))]
    if not cap: decor('tas_de_cranes', (5.6, .6, 0), -25, 1.9); decor('tas_de_cranes', (-7.4, .9, 0), 25, 1.6)
    fumee = [boule((0, 0, 0), .001, mat('#8a6a86', .9, .1), seg=24) for i in range(20)]; br = [boule((0, 0, 0), .001, mat('#ffb03a', .5, 1.), seg=10) for i in range(30)]
    lampe((0, -4.4, .2) if cap else (-1.2, -4, .3), (0, 2, 2.3), 330, 1.2, '#ff7a30'); lampe((-4.5, -5, 6), (0, 1, 2), 620, 2.5, '#ffd9b0'); lampe((5, 5, 7), (0, 2, 2), 900, 3, '#4ab0ff'); lampe((-1.5, -4.5, 3.4), P.r.location + Vector((0, 0, .3)), 60, .6, '#ffe6c0')
    if cap: camera((0, -6.9, .95), (0, 1, 2.4), 44)
    else: camera((-1.2, -6.9, 1.0), (-1.2, 1, 1.72), 56)
    def moment(t):
        w = bosse(.50, .90, t, .08); D.pose(corps=(0, 0, 0, 0, 0, .05 * sn(t, 1)), cou=(2 * sn(t, 1, 1), 0, 0), tete=(mel(4, 11, w) + 1.5 * sn(t, 1, .5), 2.5 * sn(t, 1), 4 * sn(t, 1, .8)), heaume=(0, 6 * sn(t, 2), 0))
        D.visage('neutre' if t < .44 or t > .92 else 'content' if t < .50 else 'attaque')
        P.pose(bras_d=(-70 * (1 - w) - 15 * w + 3 * sn(t, 2), 0, 0), corps=(3 * w, 0, 0, .012 * sn(t, 16) * w, 0, 0), tete=(-14 - 8 * w, 0, 0)); 
        for q, i in A: q.pose(corps=(0, 0, 0, .014 * sn(t, 14 + i, i) * (.35 + w), 0, 0), bras_g=(-60 * w, 0, 0), bras_d=(-50 * w, 0, 0), tete=(-10, 0, 0))
        bpy.context.view_layer.update(); T = D.O['tete'].matrix_world
        for i, o in enumerate(fumee): k = (t * 1 + (i // 2) / 10) % 1; s = 1 if i % 2 else -1; p = T @ Vector((s * .3, -1.45, .1)); o.location = p + Vector((s * (.25 + 2.5 * k), -.25 * k, -.30 + .15 * sn(k, 1, i) + 1.0 * k ** 2.2)); o.scale = (max(.001, (.27 if cap else .27) * math.sin(pi * k) ** .5 * (.6 + k)),) * 3
        for i, o in enumerate(br): k = (t + i * .377) % 1; o.location = (((i * 37) % 60 / 60 - .5) * (7 if cap else 15) + .3 * sn(k, 1, i), -1.5 + (i * 13 % 7) * .55, 5.4 * k); o.scale = (max(.001, .042 * math.sin(pi * k)),) * 3
    return moment, 1.05


# ------------------------------------------------------------------ 5. le petit bonhomme neuf, sur la page blanche ; une grande ombre ronde le couvre
def page(f):
    cap = f == 'capsule'; BL = '#fbf4e4'; fond(lin('#cfc4ea'), .34); toile(degrade(16, 256, [(0, '#fff3dc'), (1, '#fffaf0')]), (0, 95, 20), 400, 170, 'page', 1.35)
    nappe(lambda u, v: ((u - .5) * 190, -22 + 170 * v, -.02 + (.5 + .5 * math.sin(u * 14 + v * 5)) * 1.8 * min(1, max(0, (v - .2) * 4)) ** 2), mat(BL, .95, .06), 110, 110)
    N = Perso('neutre', (0, 0, 0) if cap else (.4, 0, 0), 10 if cap else -4, 1.05, 'neutre')
    for n, q, z, h in (('western_eglise', (-15, 34, .4), 200, 11), ('western_saloon', (15, 32, .6), 12, 11), ('desert_butte_1', (33, 62, 0), 40, 28), ('desert_butte_1', (-40, 66, 0), 160, 32), ('desert_cactus_1', (-7.5, 16, 0), 0, 4), ('desert_cactus_2', (9.6, 15, 0), 30, 3.4), ('western_chariot', (-13, 14, 0), 60, 4.4), ('desert_butte_2', (4, 80, 0), 10, 26), ('train_locomotive', (24, 24, .3), -62, 9), ('desert_eolienne', (-25, 34, .4), 10, 11), ('pilier_casse', (-20, 11, 0), 0, 3)): decor(n, q, z, h, coul=BL)
    PC = ['#ff7a2e', '#3f7fd0', '#ffc83a', '#e8488a', '#22a9b8', '#7b3fe4']   # ses pas laissent de la couleur
    for i in range(9): x = -.75 - .72 * i; o = boule(((x + (.4 if not cap else 0)), (.24 if i % 2 else -.12) + (.10 * i if not cap else .5 * i), .0), (.24, .15, .03), mat(PC[i % 6], .6, .08), rot=(0, 0, 8), seg=24)
    q = 1.2 if cap else 2.; B0 = [(boule((0, 0, 0), .15, mat(c, .6, .05), seg=24), a) for c, a in zip(PC[:3], (0, 2.1, 4.2))]
    flaque = boule((0, 0, 0), .001, mat(PC[3], .6, .08), seg=32); goutte = boule((0, 0, 0), .001, mat(PC[3], .6, .08), seg=24); gx, gy = (.95, -.75) if cap else (2.0, -.5)
    # hors champ : la forme qui fait l'ombre, ronde, avec un gros bouton
    d = Vector((.55, .30, -.78)).normalized(); K = tour([(.01, .5), (.42, .5), (.5, .38), (.46, .22), (.62, .18), (1.9, .1), (2.1, 0), (2.1, -.6), (1.75, -.65), (1.8, -3.2), (.01, -3.2)], mat('#e07a3f', .6), seg=60)
    K.visible_camera = K.visible_diffuse = K.visible_glossy = False; K.scale = (1.15,) * 3 if cap else (1.5,) * 3
    lampe((0, 0, 0), d, 3.4, .015, '#fff1dc', 'SUN'); lampe((-3, -6, 4), (0, 0, 1), 60, 3, '#ffffff')
    if cap: camera((0, -6.6, 2.5), (0, .4, 1.72), 43)
    else: camera((-1.5, -7.2, 2.3), (-1.5, .4, 1.32), 53)
    def moment(t):
        w = bosse(.18, .84, t, .14); c = Vector((.35, 1.0, 0) if cap else (2.2, 1.7, 0)) + Vector((-6.5, -2.2, 0)) * (1 - w) * 1. + Vector((.12 * sn(t, 2), 0, 0)); K.location = c - d * 16; K.rotation_euler = (math.radians(-52), 0, math.radians(18 + 3 * sn(t)))
        haut = bosse(.3, .8, t, .08); N.visage('content' if .06 < t < .09 or .95 < t < .98 else 'peur' if .42 < t < .78 else 'neutre')
        N.pose(tete=(-26 * haut + 1.5 * sn(t, 2), 4 * sn(t), mel(-20, 14, haut)), corps=(1.2 * sn(t, 2), 0, 0), bras_g=(-14 * haut + 3 * sn(t, 2), 0, 0), bras_d=(-14 * haut - 3 * sn(t, 2), 0, 0))
        for o, a in B0: r = .8; a += 2 * pi * t; o.location = (N.r.location.x + r * math.cos(a), r * .75 * math.sin(a), (2.4 if f == "capsule" else 2.62) + .1 * sn(t, 2, a))
        k = doux(.50, .60, t) ** 2; s = 0 if t < .46 or t > .60 else .17; goutte.location = (gx, gy, mel(6, .05, k)); goutte.scale = (max(s, .001) * .9, max(s, .001) * .9, max(s, .001) * 1.35); e = (1 - math.exp(-9 * max(0, t - .6) * 3) * math.cos(30 * max(0, t - .6))) * (t > .6) * (1 - doux(.9, .99, t)); flaque.location = (gx, gy, 0); flaque.scale = (max(.001, .5 * e), max(.001, .36 * e), .04)
    return moment, .82


# ------------------------------------------------------------------ 6. la locomotive a visage, et toute la bande
def train(f):
    cap = f == 'capsule'; fond(lin('#c78fb0'), .7); T = Perso('train_locomotive', (0, 0, 0), 0, 1., 'attaque', perso=True, doux=0); X = lambda o: o
    sable(1.2, y0=-30); rails = []
    if cap:
        T.place((0, 0, 0), (0, 0, -16)); camera((-2.4, -12.6, 1.1), (.1, 0, 5.35), 31); fond_peint(soir(1200, 1800, 800, 1090, 330, 6, .78), 80, 'ciel'); axe = Matrix.Rotation(math.radians(-16), 3, 'Z') @ Vector((0, -1, 0))
        H = [(Perso(n, ech=1.32, visage=v, cache=c), p, z, i) for i, (n, v, c, p, z) in enumerate((('guerrier', 'content', (), (-2.35, .2, 1.95), -4), ('pistolero', 'attaque', ('revolver_g', 'tromblon_main', 'revolver_etui'), (2.5, .9, 1.95), -30)))]
    else:
        T.place((-1.3, 0, 0), (0, 0, -60)); camera((-1.6, -17.5, 2.6), (-1.6, 0, 3.0), 60); fond_peint(soir(3000, 970, 640, 470, 230, 9, .78), 80, 'ciel'); axe = Matrix.Rotation(math.radians(-60), 3, 'Z') @ Vector((0, -1, 0)); axe = Vector((1, 0, 0)) if False else axe
        H = []
    dr = -axe; cote = Vector((-axe.y, axe.x, 0)); a = math.degrees(math.atan2(axe.y, axe.x)); pas = 1.35
    for s in (-1, 1): boite(cote * 1.45 * s + T.r.location + dr * 24 + Vector((0, 0, .1)), (84, .16, .2), mat('#6a6478', .5), .03, (0, 0, a))
    tr = [boite((0, 0, 0), (.62, 4.1, .2), mat(['#6b4228', '#7a4c2e', '#5f3a24'][i % 3], .9), .05, (0, 0, a)) for i in range(54)]
    ex = [];
    if not cap:
        w = [('train_tender', 8.2), ('train_wagon_plat', 17.), ('train_wagon_foin', 28.)]
        for n, q in w: ex.append((Perso(n, perso=False, doux=0), T.r.location + dr * q)); ex[-1][0].place(ex[-1][1], (0, 0, -60))
        for i, (n, v, q, c, z, zz) in enumerate((('guerrier', 'attaque', 13.9, (), 0, -40), ('mage', 'attaque', 16.2, (), 0, -30), ('clerc', 'neutre', 18.4, (), 0, -20), ('archer', 'attaque', 20.6, (), 0, -40), ('pistolero', 'content', 8.1, ('revolver_g', 'tromblon_main', 'revolver_etui'), 2.2, -30))): H.append((Perso(n, ech=1.35, visage=v, cache=c), tuple(T.r.location + dr * q + Vector((0, 0, 1.45 + z))), zz, i))
    CH = [(Perso('cheval_bai' if i else 'cheval_noir', ech=1.15), Perso('bandit_%s_selle' % n, ech=1.12, visage='peur'), p, i) for i, (n, p) in enumerate((('revolver', (-9.6, -4.6, 0)), ('fusil', (-13.4, -3.2, 0)))) if not cap]
    dc = [(decor(n, (0, 0, 0), z, h)['racine'], x, y) for n, z, h, x, y in (('desert_cactus_1', 0, 4.6, 0, 9), ('desert_cactus_2', 40, 4., 8, 13), ('desert_rocher_1', 0, 2., 15, 7), ('desert_cactus_1', 90, 5., 21, 15), ('desert_poteau', 0, 6.4, 27, 8), ('desert_rocher_3', 0, 2.2, 5, 8), ('desert_poteau', 0, 6.4, 9, 8))]
    for n, q, z, h in (('desert_butte_1', (-26, 58, -.5), 20, 20), ('desert_butte_2', (27, 60, -.5), 80, 20), ('desert_butte_3', (-54, 62, -.5), 10, 26), ('desert_butte_1', (52, 60, -.5), 200, 22)): decor(n, q, z, h)
    fu = [(boule((0, 0, 0), .001, mat(['#fff0dc', '#ffdcc0', '#f6c6b0'][i % 3], .9, .15), seg=28), i / 16, g.uniform(-1, 1)) for i in range(16)]; po = [boule((0, 0, 0), .001, mat('#f0b078', .9, .1), seg=16) for i in range(20)]
    # l'indice : un nuage un peu trop rond, d'ou depasse a peine un bord orange
    nx = (-9, 58, 34) if cap else (-13, 58, 18.2); e = 3.2 if cap else 2.6
    tour([(.01, .3), (.26, .24), (.3, .12), (.9, .08), (1.03, 0), (1.03, -.2), (.96, -.24), (.96, -1.), (.01, -1.)], mat('#e07a3f', .6, .25), c=nx, rot=(20, -14, 0)).scale = (e,) * 3
    for i, (x, z, r) in enumerate(((-1.1, -.85, .8), (0, -1.05, 1.0), (1.05, -.8, .9), (-.5, -.65, .7), (.7, -.5, .6), (-1.8, -.9, .6), (1.8, -.9, .6))): boule((nx[0] + x * e, nx[1] - 3.2, nx[2] + z * e), (r * e, r * e * .7, r * e * .72), mat('#ffe2c0', .9, .35), seg=32)
    lampe((0, 0, 0), (-.2, -1, -.55) if cap else (.5, -1, -.45), 3.6, .05, '#ffb060', 'SUN'); lampe((-8, -13, 9) if cap else (-6, -18, 10), (0, 0, 3), 3600 if cap else 6000, 6, '#ffe4c8'); lampe((8, -8, 3), (0, 0, 3), 500, 4, '#b58cff')
    def moment(t):
        v = 18; T.pose(corps=(.5 * sn(t, 8), .7 * sn(t, 4), 0, 0, 0, .05 * abs(sn(t, 8))), cheminee=(2 * sn(t, 8), 0, 0), cloche=(0, 0, 0)); T.visage('content' if .55 < t < .6 else 'attaque')
        for k in ('motrice_d1', 'motrice_d2', 'motrice_g1', 'motrice_g2'): T.pose(**{k: (360 * 3 * t, 0, 0)})
        for k in ('porteuse_d', 'porteuse_g'): T.pose(**{k: (360 * 6 * t, 0, 0)})
        an = 2 * pi * 3 * t
        for k in ('bielle_d', 'bielle_g'): T.pose(**{k: (0, 0, 0, 0, .3 * math.sin(an), .3 * (math.cos(an) - 1))})
        for i, o in enumerate(tr): o.location = T.r.location + dr * ((i - 12) * pas + (v * t) % 1 * pas) + Vector((0, 0, -.02))
        for q, l in ex: q.place(l + Vector((0, 0, .04 * abs(sn(t, 8, l.x)))))
        for p, l, z, i in H: p.place((l[0], l[1], l[2] + .06 * abs(sn(t, 8, i))), (0, 0, z)); p.pose(corps=(3 * sn(t, 4, i), 3 * sn(t, 2, i), 0), bras_d=(-60 + 14 * sn(t, 4, i), 0, 0, 0, 0, .06), bras_g=(-14 + 8 * sn(t, 4, i), 0, 0), tete=(4 * sn(t, 4, i + 1), 0, 0))
        for c, b, l, i in CH:
            k = 2 * pi * 6 * t + i * 2; h = .16 * abs(math.sin(k)); c.place((l[0] + .5 * sn(t, 1, i), l[1], h), (4 * math.sin(k), 0, -78)); b.place((l[0] + .5 * sn(t, 1, i), l[1], h + 1.75), (4 * math.sin(k), 0, -78)); s = math.sin(k); q = math.sin(k + .7)
            c.pose(avantL=(42 * s, 0, 0), avantR=(42 * q, 0, 0), arriereL=(-42 * q, 0, 0), arriereR=(-42 * s, 0, 0), cou=(6 * s, 0, 0), queue=(-30 + 10 * s, 0, 0)); b.pose(bras_d=(-20 + 5 * s, 0, 0))
        for o, x, y in dc: k = ((x + 36 * t) % 36) - 18; o.location = (k * 1.5, y + 6, 0) if not cap else (0, 0, 0); 
        if cap:
            for i, (o, x, y) in enumerate(dc): k = (i / 7 + t) % 1; s = -1 if i % 2 else 1; o.location = Vector((0, 0, 0)) + dr * mel(46, -10, k) + cote * s * (5.5 + (i % 3) * 2.2)
        c = T.r.location + axe * 2.77 + Vector((0, 0, 6.4))
        for o, d, r in fu: k = (d + 2 * t) % 1; o.location = c + dr * (.4 + 17 * k ** 1.15) + Vector((.5 * r * k, .8 * r * k, 3.6 * k ** .6)); o.scale = (max(.001, (.45 + 1.7 * k) * min(1, (1 - k) * 4)),) * 3
        for i, o in enumerate(po): k = (i / 20 + 2 * t) % 1; s = -1 if i % 2 else 1; o.location = T.r.location + dr * (-3 + 15 * k + (i % 5)) + cote * s * (2 + .8 * k) + Vector((0, 0, .15 + .7 * k)); o.scale = (max(.001, (.24 + .05 * (i % 3)) * math.sin(pi * k)),) * 3
    return moment, .95


SCENES = dict(pistolero=pistolero, guerrier=guerrier, mage=mage, vorgath=vorgath, page=page, train=train)
TAILLES = dict(capsule=(600, 900), hero=(1920, 620), large=(920, 430))
