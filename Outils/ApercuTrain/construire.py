"""L'attaque du train : construit la scène animée et l'enregistre dans un .blend (boucle de 96 images, 24 images/s).
python3 construire.py scene.blend     puis rendre.py pour les images. bandits.py est lu dans Art/source (ou dans ARC_BANDITS).
Le train ne bouge pas : c'est le monde (84 m, qui se répète) qui recule."""
import sys, os, time
ICI = os.path.dirname(os.path.abspath(__file__)); ART = os.path.join(ICI, '..', '..', 'Art')
sys.path[:0] = [os.path.join(ART, 'source'), os.environ.get('ARC_BANDITS', os.path.join(ART, 'source'))]
from train import *; import train as TR; from meubles import tonneaux; from decor import caisse; import numpy as np, bandits as B
from mathutils import noise
t0 = time.time(); reset(); q = random.Random(12); G = 1.18; P = 84.; N_ = 96
S = bpy.context.scene; S.render.fps = 24; S.frame_start, S.frame_end = 0, N_ - 1
def coll(n): c = D.collections.new(n); S.collection.children.link(c); return c
FINI, TUILE = coll('fini'), coll('tuile'); couche = bpy.context.view_layer.layer_collection.children; couche['fini'].exclude = couche['tuile'].exclude = True
def enfants(o): return [o] + [x for c in o.children for x in enfants(c)]
def fige(r, dest):
    """un seul maillage par articulation, puis l'objet sort de la scène de travail : la construction reste rapide"""
    root = r.root if hasattr(r, 'root') and r.root else r; bpy.context.view_layer.update(); dg = bpy.context.evaluated_depsgraph_get(); tout = enfants(root); morts = []
    for e in tout:
        if e.type != 'EMPTY': continue
        V, Lo, St, Mi, mats, nv, nl = [], [], [], [], [], 0, 0
        for o in e.children:
            if o.type != 'MESH': continue
            morts.append(o)
            if o.hide_render: continue
            me = D.meshes.new_from_object(o.evaluated_get(dg)); M = o.matrix_parent_inverse @ o.matrix_basis; me.transform(M)
            if M.determinant() < 0: me.flip_normals()
            a = np.empty(len(me.vertices) * 3, np.float32); me.vertices.foreach_get('co', a); b = np.empty(len(me.loops), np.int32); me.loops.foreach_get('vertex_index', b); c = np.empty(len(me.polygons), np.int32); me.polygons.foreach_get('loop_start', c)
            m = o.data.materials[0]; mats.append(m) if m not in mats else None
            V.append(a.reshape(-1, 3)); Lo.append(b + nv); St.append(c + nl); Mi.append(np.full(len(c), mats.index(m), np.int32)); nv += len(a) // 3; nl += len(b); D.meshes.remove(me)
        if V:
            me = D.meshes.new('fige'); me.vertices.add(nv); me.vertices.foreach_set('co', np.concatenate(V).ravel()); me.loops.add(nl); me.loops.foreach_set('vertex_index', np.concatenate(Lo)); s = np.concatenate(St); me.polygons.add(len(s)); me.polygons.foreach_set('loop_start', s)
            [me.materials.append(m) for m in mats]; me.polygons.foreach_set('material_index', np.concatenate(Mi)); me.polygons.foreach_set('use_smooth', np.ones(len(s), bool)); me.update(calc_edges=True); me.validate(); o = D.objects.new(e.name + '_m', me); o.parent = e; dest.objects.link(o)
    for o in morts: D.objects.remove(o)
    for o in enfants(root):
        if dest not in o.users_collection: dest.objects.link(o)
        if S.collection in o.users_collection: S.collection.objects.unlink(o)
    return r
def pose(f, loc=(0, 0, 0), rz=0, s=1., par=None, dest=FINI, *a):
    r = f(*a); r.root.location = loc; r.root.rotation_euler[2] = rad(rz); r.root.scale = tuple(c * s for c in r.root.scale); r.root.parent = par; return fige(r, dest)
def copie(r, loc, rz=0., s=1., dest=TUILE):
    M = {}
    for o in enfants(r.root):
        n = o.copy(); dest.objects.link(n); M[o] = n; n.parent = M.get(o.parent)
    n = M[r.root]; n.location = loc; n.rotation_euler[2] = rad(rz); n.scale = tuple(c * s for c in r.root.scale); return n
def cle(o, champ, f, v=None, ix=None):
    if v is not None:
        if ix is None: setattr(o, champ, v)
        else: getattr(o, champ)[ix] = v
    o.keyframe_insert(champ, index=-1 if ix is None else ix, frame=f)
# ---------------------------------------------------------------- le désert, qui se répète tous les 84 m
def tour(x, y, k, z=0., p=P):
    """bruit sans raccord : x tourne sur un cercle"""
    R_ = p * k / (2 * pi); a = 2 * pi * x / p; return noise.noise_vector(Vector((R_ * cos(a) + 3 * z, R_ * sin(a) + y * k, z * 1.7 + y * k * .73)))
def sol(x, y):
    d = max(0, abs(y) - 2.6); t = min(1, d / 3.2); t = t * t * (3 - 2 * t); a = tour(x, y, .075, 1.); b = tour(x, y, .25, 4.)
    rides = .04 * sin(y * 5.2 + 2 * pi * x * 14 / P + 3.5 * a.y) * max(0, .4 + a.z); return -.2 + t * (-.28 + .62 * a.x + .17 * b.x + rides + max(0, y - 20) ** 1.5 * .02)
def terrain():
    X = np.linspace(-P / 2, P / 2, 561); Y = np.concatenate([np.linspace(-34, -14, 80, endpoint=False), np.linspace(-14, 14, 230, endpoint=False), np.linspace(14, 95, 130)]); n = len(X)
    v = [(x, y, sol(x, y)) for y in Y for x in X]; f = [(j * n + i, j * n + i + 1, j * n + n + i + 1, j * n + n + i) for j in range(len(Y) - 1) for i in range(n - 1)]; o = mesh(v, f)
    A, C_, E_ = (np.array(lin(c)) for c in ('#7a4538', '#a26140', '#c48a5c')); K = np.ones((len(v), 4), np.float32)
    for i, (x, y, z) in enumerate(v):
        a = tour(x, y, .16, 7.); u = max(0, min(1, .5 + .62 * a.x + .28 * a.y + .1 * tour(x, y, .7, 2.).x)); c = A + (C_ - A) * u * 2 if u < .5 else C_ + (E_ - C_) * (u * 2 - 1); K[i, :3] = c * (1 - .28 * max(0, 1 - abs(abs(y) - 1.4) / 2.2))
    o.data.attributes.new('teinte', 'FLOAT_COLOR', 'POINT').data.foreach_set('color', K.ravel())
    m = D.materials.new('sable'); m.use_nodes = True; N, L = m.node_tree.nodes, m.node_tree.links; b = N['Principled BSDF']; b.inputs['Roughness'].default_value = .95; h = N.new('ShaderNodeVertexColor'); h.layer_name = 'teinte'; L.new(h.outputs[0], b.inputs['Base Color'])
    bp = N.new('ShaderNodeBump'); bp.inputs['Strength'].default_value = .55; bp.inputs['Distance'].default_value = .06; c = N.new('ShaderNodeTexNoise'); c.inputs['Scale'].default_value = 3.; c.inputs['Detail'].default_value = 6; g = N.new('ShaderNodeTexCoord')
    L.new(g.outputs['Object'], c.inputs['Vector']); L.new(c.outputs['Fac'], bp.inputs['Height']); L.new(bp.outputs[0], b.inputs['Normal']); link(o, m); S.collection.objects.unlink(o); TUILE.objects.link(o)
terrain(); print('terrain', time.time() - t0, flush=True)
T_ = dict(par=None, dest=TUILE); RES = coll('reserve'); couche['reserve'].exclude = True; F_ = dict(par=None, dest=RES)
v0 = pose(voie, **F_); [copie(v0, (x + 2, 0, 0), 180 * (i % 2)) for i, x in enumerate(range(-42, 42, 4))]
T1 = TERRE; T2 = ['#9a6458', '#8a5650', '#a8705e', '#7d4e50', '#b07c68']  # plus loin, plus pâle
for v, x, y, rz, k, c in ((0, -27, 34, 10, 1.15, T1), (2, -11, 37, 0, .95, T1), (1, 5, 42, -8, 1.25, T1), (0, 25, 36, 40, 1.0, T1), (2, 38, 31, 70, .85, T1), (1, -38, 56, 0, 1.7, T2), (0, 14, 68, 0, 2.0, T2), (2, -10, 70, 0, 2.1, T2), (2, -4, 25, 30, .33, T1), (2, 17.5, 24, 100, .28, T1), (1, -33, 23, 60, .24, T1)): pose(lambda: butte(v, k, c), (x, y, sol(x, y)), rz, **T_)
C = [pose(lambda: cactus(i), **F_) for i in range(3)]; Ro = [pose(lambda: rocher(i), **F_) for i in range(3)]
for k, x, y, rz, s in ((0, -6.6, 11, -4, 1.05), (0, 27, 10.6, 14, 1.), (1, -19, 11, 20, 1.05), (2, 14.6, 9.8, -30, 1.), (1, 11.5, 14, 60, 1.), (1, 3.8, 20, 200, 1.1), (2, -12.5, 9.6, 0, 1.1), (2, -20.5, -10.5, 50, 1.2), (1, -29, 20, 90, 1.2), (1, 21, 15, 10, 1.15), (0, 34, 21, 0, 1.2), (1, -16, 25, 140, 1.2), (2, 6, 13.5, 90, .8), (2, 3.5, -10.2, 0, .9), (1, 38, 12, -40, 1.), (2, 23.5, -10., 0, 1.), (1, -36, 10.4, 70, 1.1), (0, -40, 13.5, -10, 1.), (1, -31, -9.5, 30, .9)): copie(C[k], (x, y, sol(x, y)), rz, s)
for i in range(260):
    x, y = q.uniform(-42, 42), q.uniform(-18, 27)
    if abs(y) < 4.2 or 4 < y < 11 or -9 < y < -4 and i % 5: continue
    copie(Ro[0 if q.random() < .75 else 1 if q.random() < .7 else 2], (x, y, sol(x, y)), q.uniform(0, 360), q.uniform(.25, 1.))
for x, y, s, i in ((-9.5, -10.6, 1.1, 2), (15.5, -10.2, 1.15, 2), (-2.5, -10.5, .8, 1), (32, -11, 1.2, 2), (-27, -10.4, 1., 2)): copie(Ro[i], (x, y, sol(x, y)), x * 40, s)
P0 = pose(poteau, **F_); PX = [-35 + 14 * i for i in range(6)]; [copie(P0, (x, 13, sol(x, 13)), q.uniform(-5, 5)) for x in PX]
for i, a in enumerate(PX):
    b_ = a + 14
    for y in (-.75, .75): o = tube([(a, 13 + y, sol(a, 13) + 5.4), ((a + b_) / 2, 13 + y, 4.6), (b_, 13 + y, sol(b_, 13) + 5.4)], .018, mat('#2a2228', .8), res=2); S.collection.objects.unlink(o); TUILE.objects.link(o)
pose(vautour, (PX[2], 13, sol(PX[2], 13) + 5.27), 20, 1.35, **T_); pose(vautour, (PX[5], 13, sol(PX[5], 13) + 5.27), -25, 1.25, **T_); pose(crane_vache, (-5.3, -9.6, sol(-5.3, -9.6)), 25, 1.15, **T_)
for x, y, s in ((8.6, -9.8, 1.1), (-17, 11.5, 1.)): pose(virevoltant, (x, y, sol(x, y)), x * 20, s, **T_)
# les panneaux : au départ, le premier est à 35 m devant celui qu'il va frapper
XL, XT, XP, XV = 9.0, 4.1, -1.8, -10.4; TOIT = SOL + 2.72 + .55; HIT = 34; XB = XV + 1.9; V = P / N_
xp = (XB + .35 + V * HIT + 42) % P - 42; pose(lambda: panneau(0), (xp, 0, 0), **T_); x2 = (xp + 42 + 42) % P - 42; pose(lambda: panneau(1), (x2, 0, 0), **T_)
monde = D.objects.new('monde', None); FINI.objects.link(monde)
for k in range(-2, 4): o = D.objects.new('tuile', None); o.instance_type = 'COLLECTION'; o.instance_collection = TUILE; o.location.x = k * P; o.parent = monde; FINI.objects.link(o)
cle(monde, 'location', -8, (V * 8, 0, 0)); cle(monde, 'location', N_ + 8, (-V * (N_ + 8), 0, 0)); print('monde', time.time() - t0, flush=True)
# ---------------------------------------------------------------- le train
def loco_():
    r = locomotive(); [setattr(o, 'hide_render', k != 'visage_attaque') for k in r if k.startswith('visage_') for o in r[k].children]; return r
L_, Te, Pl, Vo = [pose(f, (x, 0, 0)) for f, x in ((loco_, XL), (tender, XT), (wagon_plat, XP), (voiture, XV))]; Z = SOL + .02
pc = lambda f, W, x, y, rz, s=1.: pose(f, (x, y, Z), rz, s, W.body)
pc(coffre_fort, Vo, 3.0, 1.25, -10); pc(banquette, Vo, -2.75, 1.65, 0); pc(banquette, Vo, -.55, 1.68, 4); pc(tonneaux, Pl, -2.2, 1.35, -8, .92); pc(dynamite, Pl, 2.6, 1.55, 12); pc(sacs_or, Pl, .6, 1.45, 0, .95); pc(caisse, Pl, 2.75, -1.75, 18, .95); pose(echelle, (-4.62, -1.35, .75), -90, 1., Vo.body)
RAY = {'motrice': .82, 'porteuse': .42}
for W, ry, ph in ((L_, None, 0), (Te, .48, 1), (Pl, .44, 2), (Vo, .44, 3)):
    for n, e in W.items():
        if n.startswith(('roue_', 'motrice', 'porteuse')):
            R_ = ry or RAY[n.split('_')[0]]; tr = round(P / R_ / (2 * pi)); cle(e, 'rotation_euler', 0, 0., 1); cle(e, 'rotation_euler', N_, 2 * pi * tr, 1)
    for f in range(N_ + 1): # le châssis tremble sur les joints de rail
        a = 2 * pi * f / N_; b = W.body; cle(b, 'location', f, (0, .018 * sin(5 * a + ph), .018 * sin(16 * a + ph) + .02 * sin(7 * a + 2 * ph))); cle(b, 'rotation_euler', f, (rad(.7 * sin(4 * a + ph) + .3 * sin(11 * a)), rad(.22 * sin(6 * a + ph)), 0))
for t in 'gd':
    e = L_['bielle_' + t]; x0, y0, _ = e.location; tr = round(P / .82 / (2 * pi))
    for f in range(N_ + 1): a = 2 * pi * tr * f / N_ + (pi / 2 if t == 'g' else 0); cle(e, 'location', f, (x0 + .22 * cos(a), y0, .82 - .22 * sin(a)))
for f in range(N_ + 1):
    a = 2 * pi * f / N_; [cle(Vo[f'lanterne_{i+1}'], 'rotation_euler', f, (rad(4 + 5 * sin(4 * a + i)), rad(-14 + 7 * sin(6 * a + 1.3 * i)), 0)) for i in range(3)]; cle(L_.cloche, 'rotation_euler', f, (0, rad(26 * sin(6 * a)), 0)); cle(L_.mecanicien, 'rotation_euler', f, (rad(3 * sin(8 * a)), rad(4 * sin(6 * a)), rad(28)))
# vapeur et poussière : des bouffées de pâte qui grossissent, reculent et se défont
CH = Vector((XL + 1.9, 0, 5.35)); cs = ['#c9a690', '#ab8d8a', '#92808a', '#806f80']; VOL = [[pose(lambda: volute(v, c), **F_) for v in range(3)] for c in cs]
def flux(r, tours, d, chemin, taille):
    """une bouffée parcourt son chemin un nombre entier de fois par boucle"""
    o = r if isinstance(r, bpy.types.Object) else r.root
    for f in range(N_ + 1):
        u = (d + tours * f / N_) % 1.; cle(o, 'location', f, chemin(u)); s = max(.001, taille(u)); cle(o, 'scale', f, (s, s, s)); cle(o, 'rotation_euler', f, (0, -2.4 * u, d * 40))
for i in range(26):
    d = i / 26; j = [q.uniform(-1, 1) for _ in range(3)]
    flux(copie(VOL[i % 4][i % 3], (0, 0, 0), 0, 1., FINI), 4, d, lambda u, j=j: (CH.x - .2 - 24 * u ** 1.12, .1 + 7.5 * u ** 1.25 + .7 * j[0] * u, CH.z + .3 + 3.4 * u ** .55 + .5 * j[1] * u), lambda u: (.42 + 1.5 * u ** .7) * min(1, u * 18) * min(1, (1 - u) * 5) ** .7)
SB = [pose(lambda: volute(4 + v, '#cf9f78'), **F_) for v in range(3)]
for i in range(64):
    y = q.choice([-1, 1]) * q.uniform(1.6, 2.5); x0 = q.choice([XL + 2.6, XL, XT, XP + 2, XP - 2, XV + 2.6, XV - 2.6]) + q.uniform(-.6, .6); k = q.uniform(.12, .3); d = q.random(); L0 = q.uniform(5, 9)
    flux(copie(SB[i % 3], (0, 0, 0), 0, 1., FINI), q.choice([7, 8, 9]), d, lambda u, x0=x0, y=y, L0=L0, k=k: (x0 - L0 * u, y * (1 + .55 * u), -.1 + 1.5 * k * u ** .6), lambda u, k=k: k * (.4 + 1.1 * u) * min(1, u * 9) * min(1, (1 - u) * 3))
print('train', time.time() - t0, flush=True)
# ---------------------------------------------------------------- les héros
def anneau_(par, x, y, z, c): r = base('a'); torus((0, 0, 0), .62, .024, mat(c, emit=1.5), r.body); r.root.location = (x, y, z + .05); r.root.parent = par; fige(r, FINI)
def montre(r, expr):
    for k in FC.EXPR:
        if 'visage_' + k in r:
            for o in enfants(r['visage_' + k]): o.hide_render = k != expr
def heros(f, W, x, y, z, yaw, c, expr):
    r = f((x, y, z), yaw, G); r.head.rotation_euler[0] += rad(-13); montre(r, expr); r.root.parent = W; fige(r, FINI); anneau_(W, x, y, z, c); plight((x - .3, y - 1.2, z + 2.3), '#ffe2c0', 16, .4, W); return r
gu = heros(guerrier, Pl.body, .1, -1.45, Z, 52, '#ff4a3a', 'attaque'); ma = heros(mage, Pl.body, -2.45, -.55, Z, 38, '#a05cff', 'attaque'); cl = heros(clerc, Vo.body, -.35, -1.2, Z, 40, '#ffd24a', 'neutre'); ar = heros(archer, Vo.body, -2.5, -.1, TOIT, 58, '#7dff5a', 'content')
def remue(o, f, d): e = o['repos'] if 'repos' in o else None; o['repos'] = e or list(o.rotation_euler); cle(o, 'rotation_euler', f, tuple(b + rad(c) for b, c in zip(o['repos'], d)))
bosse = lambda f, c, l: max(0, 1 - abs((f - c + N_ / 2) % N_ - N_ / 2) / l) # triangle autour de l'image c
for f in range(N_ + 1):
    a = 2 * pi * f / N_
    c = (f % 32) / 32; k = sin(min(1, c / .22) * pi / 2) if c < .22 else 1 - 2.1 * min(1, (c - .22) / .1) if c < .32 else -1.1 * (1 - min(1, (c - .32) / .45)); remue(gu.handR, f, (-70 * k, 0, 0)); remue(gu.body, f, (-8 * k, 0, 26 * k)); remue(gu.head, f, (4 * k, 0, -12 * k)) # il frappe trois fois
    remue(ma.handR, f, (-28 * max(0, sin(3 * a)) , 0, 0)); cle(ma.body, 'location', f, (0, 0, .05 * abs(sin(3 * a)))); remue(ma.body, f, (6 * sin(3 * a), 0, 0))
    remue(cl.body, f, (0, 5 * sin(4 * a), 0)); remue(cl.handR, f, (-55 * max(0, sin(4 * a)), 0, 0)); remue(cl.head, f, (4 * sin(8 * a), 0, 0))
    b = max(min(1, 1.6 * bosse(f, HIT + 5.5, 13)), min(1, 1.6 * bosse(f, HIT + 5.5 + 48, 13))); cle(ar.body, 'scale', f, (1 + .12 * b, 1 + .12 * b, 1 - .42 * b)); remue(ar.body, f, (16 * b, 0, 0)) # il se baisse sous les panneaux
# ---------------------------------------------------------------- les bandits
def bandit_(x, y, z, yaw, var, ps, expr='attaque', par=None, **k): r = B.bandit((x, y, z), yaw, G, var, ps, **k); B.expression(r, expr); r.root.parent = par; return fige(r, FINI)
A_ = lambda n, d: n if n in B.POSES else d
fu = bandit_(2.05, -.35, Z, -62, 'fusil', 'vise', par=Pl.body, tir=True); dy = bandit_(2.35, -1.0, Z, -48, 'dynamite', 'lance', par=Vo.body)
def empties(r): return [e for e in enfants(r.root) if e.type == 'EMPTY' and e != r.root]
def joue(r, fn, f, es):
    fn()
    for e in es: cle(e, 'rotation_euler', f); cle(e, 'location', f)
def flamme_(r, f, t):
    for e in enfants(r.root):
        if e.name.startswith('eclair'): cle(e, 'scale', f, (max(.001, 1.5 * (1 - t * 9)),) * 3)
        if e.type == 'LIGHT': e.data.energy = 60 * max(0, 1 - t * 8); e.data.keyframe_insert('energy', frame=f)
E1, E2 = empties(fu), empties(dy)
for f in range(N_ + 1): t = ((f + 6) % 32) / 32; joue(fu, lambda: B.tire(fu, t), f, E1); flamme_(fu, f, t); joue(dy, lambda: B.lance_(dy, (f % 48) / 48), f, E2)
# celui du toit : il vise l'archer, prend le panneau en pleine figure ; un autre saute du talus pour le remplacer
def cache(r, f, v): cle(r.root, 'scale', f, (v * G,) * 3)
h1 = bandit_(XB, .1, TOIT, -60, 'revolver', 'vise', tir=True); E1 = empties(h1); h2 = bandit_(XB, .1, TOIT, -60, 'revolver', 'touche', 'touche'); h3 = bandit_(XB, .1, TOIT, -60, 'revolver', 'saute')
for f in range(N_ + 1):
    n1 = f <= HIT or f >= 86; n2 = HIT < f < 70; n3 = 62 <= f < 86; [cache(r, f, 1. if n else .0001) for r, n in ((h1, n1), (h2, n2), (h3, n3))]
    u = max(0, min(1, (f - HIT) / 34)); cle(h2.root, 'location', f, (XB - 17 * u, .1 + 5.5 * u * u, TOIT + .5 + 5.6 * u - 11.5 * u * u)); cle(h2.root, 'rotation_euler', f, (rad(560 * u), rad(-60 * u), rad(-90)))
    u = max(0, min(1, (f - 62) / 24)); cle(h3.root, 'location', f, (XB - 3.5 * (1 - u), .1 + 7 * (1 - u), -.2 + (TOIT + .2) * u + 9 * u * (1 - u))); cle(h3.root, 'rotation_euler', f, (rad(-20 * sin(pi * u)), 0, rad(20 - 80 * u)))
    t = ((f + 12) % 24) / 24; joue(h1, lambda: B.tire(h1, t), f, E1); flamme_(h1, f, t); u = max(0, min(1, (f - HIT) / 20)); cle(h2.chapeau, 'location', f, (0, .045 + .9 * u, .105 + 1.9 * u)); cle(h2.chapeau, 'rotation_euler', f, (rad(-15 - 500 * u), rad(200 * u), 0))
def interp(o, ty='CONSTANT'):
    ad = o.animation_data; act = ad.action
    for fc in act.layers[0].strips[0].channelbag(ad.action_slot).fcurves:
        for k in fc.keyframe_points: k.interpolation = ty
for r in (h1, h2, h3): # l'échelle change d'un coup, le reste glisse
    ad = r.root.animation_data
    for fc in ad.action.layers[0].strips[0].channelbag(ad.action_slot).fcurves:
        for k in fc.keyframe_points: k.interpolation = 'CONSTANT' if fc.data_path == 'scale' else 'LINEAR'
# étoiles du choc
e_ = base('choc'); et = mat('#ffe08a', emit=1.25)
for i in range(6): a = i * pi / 3; poly([((.22 if k % 2 == 0 else .09) * sin(k * pi / 5), (.22 if k % 2 == 0 else .09) * cos(k * pi / 5)) for k in range(10)], .06, et, e_.body, loc=(.2, cos(a) * .85, sin(a) * .85), rot=(0, 0, 60))
fige(e_, FINI)
for f in range(N_ + 1): u = (f - HIT) / 9; s = 0 if u < 0 or u > 1 else sin(pi * min(1, u * 1.1 + .15)) ; cle(e_.root, 'scale', f, (max(.0001, .6 + u) * max(.0001, s),) * 3); cle(e_.root, 'location', f, (XB - 1.2 * max(0, min(1, u)), .1, TOIT + 1.35)); cle(e_.root, 'rotation_euler', f, (1.5 * u, 0, 0))
print('bandits', time.time() - t0, flush=True)
# les cavaliers
CAV = []
for x, y, robe, var, ph, ps, w in ((-4.4, 6.3, 'bai', 'revolver', .1, 'selle_cote', 1), (-10.6, 10.6, 'noir', 'fusil', .45, 'selle_cote', 2), (1.2, 10.8, 'creme', 'dynamite', .75, 'selle_lance', 1), (-7.6, -6.6, 'creme', 'revolver', .3, 'selle_vise', 1)):
    r = B.monte((x, y, 0), 90, G, robe, var, ph, ps, poussiere_=False, tir=(ps == 'selle_vise')); CAV.append(r); [B.expression(k, 'attaque') for k in (r.cavalier,)]; fige(r, FINI); os_ = [e for e in {**{'b': r.body}, **{k: v for k, v in r.items() if hasattr(v, 'animation_data')}, **{'c' + k: v for k, v in r.cavalier.items() if hasattr(v, 'animation_data')}}.values() if e.type == 'EMPTY']
    TE = [e for e in enfants(r.root) if e.name.startswith('eclair') or e.type == 'LIGHT']; tmp = [o for o in enfants(r.root)]; [S.collection.objects.link(o) for o in tmp]
    for f in range(N_ + 1):
        B.galop(r, (ph + 8 * f / N_) % 1.); a = 2 * pi * f / N_
        for e in os_:
            if e != r.root: cle(e, 'rotation_euler', f); cle(e, 'location', f)
        t = (f % 32) / 32
        for e in TE:
            if e.type == 'LIGHT': e.data.energy = 60 * max(0, 1 - t * 8); e.data.keyframe_insert('energy', frame=f)
            else: cle(e, 'scale', f, (max(.001, 1.5 * (1 - t * 9)),) * 3)
        X = x + 1.1 * sin(w * a + ph * 9); Y = y + .35 * sin(a + ph * 5); cle(r.root, 'location', f, (X, Y, sol(0, y) * .3 - .33)); cle(r.root, 'rotation_euler', f, (0, 0, rad(90 + 3 * sin(a + ph))))
    [S.collection.objects.unlink(o) for o in tmp]
    for i in range(16):
        k = q.uniform(.2, .42); d = i / 16; j = q.uniform(-.5, .5); L0 = q.uniform(4, 7); flux(copie(SB[i % 3], (0, 0, 0), 0, 1., FINI), 8, d, lambda u, x=x, y=y, j=j, L0=L0, k=k: (x - .6 - L0 * u, y + j * (1 + u), -.35 + 2. * k * u ** .6), lambda u, k=k: k * (.4 + 1.3 * u) * min(1, u * 9) * min(1, (1 - u) * 3))
    print('cavalier', time.time() - t0, flush=True)
for o in D.objects:
    if o.animation_data and o.animation_data.action and o not in (h1.root, h2.root, h3.root): interp(o, 'LINEAR')
# ---------------------------------------------------------------- matières : le grain des doigts, et la brume avec la distance
for m in D.materials:
    if not m.use_nodes: continue
    N, L = m.node_tree.nodes, m.node_tree.links; b = N.get('Principled BSDF')
    if not b: continue
    lum_ = b.inputs['Emission Strength'].default_value
    if not lum_ and m.name != 'sable':
        g = N.new('ShaderNodeTexCoord'); a = N.new('ShaderNodeTexNoise'); a.inputs['Scale'].default_value = 6.5; a.inputs['Detail'].default_value = 3.5; a.inputs['Distortion'].default_value = .9
        bp = N.new('ShaderNodeBump'); bp.inputs['Strength'].default_value = .5; bp.inputs['Distance'].default_value = .04; L.new(g.outputs['Object'], a.inputs['Vector']); L.new(a.outputs['Fac'], bp.inputs['Height'])
        n = b.inputs['Normal']; [L.new(l.from_socket, bp.inputs['Normal']) for l in list(n.links)]; L.new(bp.outputs[0], n)
    c = N.new('ShaderNodeCameraData'); r = N.new('ShaderNodeMapRange'); r.inputs[1].default_value = 34; r.inputs[2].default_value = 125; r.inputs[4].default_value = .82; e = N.new('ShaderNodeEmission'); e.name = 'brume'; e.inputs[0].default_value = (*lin('#b0705c'), 1); e.inputs[1].default_value = .8; x = N.new('ShaderNodeMixShader')
    out = next(n for n in N if n.type == 'OUTPUT_MATERIAL'); L.new(c.outputs['View Distance'], r.inputs[0]); L.new(r.outputs[0], x.inputs[0]); L.new(b.outputs[0], x.inputs[1]); L.new(e.outputs[0], x.inputs[2]); L.new(x.outputs[0], out.inputs[0])
f = Vector((XL + 2.42, 0, 2.55)); plight((f.x + 1.6, f.y - .9, f.z - .6), '#ffb860', 16, .3, None); plight((f.x + 1.4, 0, 4.3), '#ffdc9a', 90, .15)
net = [gu, ma, cl, ar, fu, dy, h1, h2, h3] + CAV
for r in net: # les personnages restent nets, seul le décor file
    for o in enfants(r.root): o.cycles.use_motion_blur = False
couche['fini'].exclude = False; bpy.ops.wm.save_as_mainfile(filepath=os.path.abspath(sys.argv[1]), compress=False); print('fini', time.time() - t0, len(D.objects), flush=True)
