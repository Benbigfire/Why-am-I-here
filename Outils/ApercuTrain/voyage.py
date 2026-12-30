"""Le train vu par la caméra du jeu, n'importe où sur le parcours. Reprend LayTile et Curve de ArcTrain.cpp et ArcTrainCore.h.
python3 voyage.py sortie.png distance(dalles) heros_y(cm) heros_z(cm) inclinaison(degrés) [largeur] [qualité]
Il faut bpy, et /tmp/cam : la caméra (voir LISEZMOI.md)."""
import sys, os, math, random, subprocess
ICI = os.path.dirname(os.path.abspath(__file__)); ART = os.path.join(ICI, '..', '..', 'Art')
sys.path.insert(0, os.path.join(ART, 'source'))
from lib import *; import numpy as np
sortie, N0, HY, HZ, PITCH = sys.argv[1], float(sys.argv[2]), float(sys.argv[3]), float(sys.argv[4]), float(sys.argv[5])
W = int(sys.argv[6]) if len(sys.argv) > 6 else 960; SPP = int(sys.argv[7]) if len(sys.argv) > 7 else 6
M, TILE, LOOP, RAIL = 130., 3640., 120, -169.
MES = [l.split() for l in subprocess.run([os.environ.get('MESURES', '/tmp/mesures'), str(N0), str(HY)], capture_output=True, text=True).stdout.splitlines()]
HALF, LARGE, WAY, CAP, TENDER, LOCO, PLAT, COFFRE = map(float, MES[0][1:]); FOCUS = HY; LEV = [float(x) for x in MES[1][1:]]
WAGONS = [(l[1], *map(float, l[2:])) for l in MES if l[0] == 'wagon']; RAMPES = [(l[1], *map(float, l[2:])) for l in MES if l[0] == 'rampe']; DALLES = [tuple(map(int, l[1:])) for l in MES if l[0] == 'dalle']; REPERES = [(int(l[1]), l[2], *map(float, l[3:])) for l in MES if l[0] == 'repere']; OEIL = next(l for l in MES if l[0] == 'oeil')[1:]
reset()
m = D.materials.new('a'); m.use_nodes = True; N, L = m.node_tree.nodes, m.node_tree.links; b = N['Principled BSDF']; c = N.new('ShaderNodeVertexColor'); c.layer_name = 'Color'; b.inputs['Roughness'].default_value = .75
L.new(c.outputs[0], b.inputs['Base Color']); L.new(c.outputs[0], b.inputs['Emission Color']); mu = N.new('ShaderNodeMath'); mu.operation = 'MULTIPLY'; mu.inputs[1].default_value = 5; L.new(c.outputs[1], mu.inputs[0]); L.new(mu.outputs[0], b.inputs['Emission Strength'])
VOILE = [float(x) for x in next(l for l in MES if l[0] == 'voile')[1:]]; FOV = float(os.environ.get('FOV', 55)); HAUT = float(os.environ.get('HAUT', 9 / 16)) # HAUT=.625 : 1280 x 800
ANNEAUX = [[float(x) for x in l[1:]] for l in MES if l[0] == 'anneau']; RANG = 0
PIED = [float(x) for x in next(l for l in MES if l[0] == 'pied')[1:]]
CACHE = {}; PALE = {}; PORTE = float(os.environ.get('PORTE', 0)); PORTE_SENS = 1
def charge(n):
    """un modèle en un seul maillage : sommets (loin, le long, haut), en mètres de modèle, posé comme sur la voie"""
    if n in CACHE: return CACHE[n]
    f = next(p for p in (os.path.join(ART, d, n + '.glb') for d in ('decor', 'personnages', 'monstres', 'heros', 'boss')) if os.path.exists(p))
    a = set(D.objects); bpy.ops.import_scene.gltf(filepath=f); bpy.context.view_layer.update(); V, F, C, k = [], [], [], 0
    for o in set(D.objects) - a:
        if o.type != 'MESH' or (o.name.startswith('visage_') and 'neutre' not in o.name): continue
        me = o.data; me.calc_loop_triangles(); v = np.empty(len(me.vertices) * 3, 'f'); me.vertices.foreach_get('co', v); v = v.reshape(-1, 3); w = np.array(o.matrix_world); v = v @ w[:3, :3].T + w[:3, 3]
        if n == 'train_wagon_prison' and 'porte' in o.name and PORTE: # PORTE=1 : la petite porte ouverte
            q, t_ = math.radians(PORTE_SENS * 98 * PORTE), w[:3, 3]; v = (v - t_) @ np.array([[math.cos(q), math.sin(q), 0], [-math.sin(q), math.cos(q), 0], [0, 0, 1]]) + t_
        t = np.empty(len(me.loop_triangles) * 3, 'i'); me.loop_triangles.foreach_get('vertices', t); lo = np.empty(len(me.loop_triangles) * 3, 'i'); me.loop_triangles.foreach_get('loops', lo)
        at = me.color_attributes[0]; col = np.empty(len(at.data) * 4, 'f'); at.data.foreach_get('color', col); col = col.reshape(-1, 4); F.append(t + k); C.append(col[lo] if at.domain == 'CORNER' else col[t]); V.append(v); k += len(v); PALE.setdefault(n, []).append(np.full(len(C[-1]), o.name.startswith(('tete', 'visage', 'foulard')) or 'arme' in o.name))
    for o in set(D.objects) - a: D.objects.remove(o)
    v = np.concatenate(V); CACHE[n] = (np.stack([v[:, 0], -v[:, 1], v[:, 2]], 1), np.concatenate(F), np.concatenate(C)); return CACHE[n]
FAT = {}; BANDIT = [float(x) for x in os.environ.get('BANDIT', '').split()] # BANDIT="revolver fusil dynamite lueur" : les nombres de AArcBandit::Readable
def courbe(P):
    d = P[:, 1] - FOCUS; u = np.maximum(0, np.abs(d) - PLAT); lag = WAY / 16000 * np.clip(P[:, 0], -1500, 6000); return np.stack([P[:, 0] + WAY / 5200 * np.where(u < PIED[3], .5 * u * u, PIED[3] * (u - .5 * PIED[3])), P[:, 1] - d * lag, P[:, 2]], 1)
def le_long(y): # ArcTrain::AlongCurve
    v = y - FOCUS; s = abs(v) - PLAT; c = abs(WAY) / 5200; L_ = PIED[3]; arc = lambda k: .5 * (k * math.sqrt(1 + c * c * k * k) + math.asinh(c * k) / c); u = min(s, L_)
    if s <= 0 or c < 1e-8: return y
    if s > arc(L_): u = L_ + (s - arc(L_)) / math.sqrt(1 + c * c * L_ * L_)
    else:
        for _ in range(5): u -= (arc(u) - s) / math.sqrt(1 + c * c * u * u)
    return FOCUS + math.copysign(PLAT + u, v)
def voile(V): # ArcTrain::Veil
    k = np.clip((np.abs(V) - 12500) / (np.where(V > 0, VOILE[0], VOILE[1]) - 12500), 0, 1); return k * k * (3 - 2 * k)
OEILM = [float(x) for x in (OEIL if os.environ.get('LOIN', '1') == '1' else os.environ['LOIN'].split())]
def replie(P): # le fond de la vallée rentre sous la falaise avant que la voie ne le courbe : comme REPLI (Art/importer_unreal.py)
    pas = lambda a, b, t: (lambda k: k * k * (3 - 2 * k))(np.clip((t - a) / (b - a), 0, 1)); r = (1 - pas(-1400, -600, P[:, 2])) * pas(8000, 12500, np.abs(P[:, 1] - FOCUS)) * pas(1000, 2200, P[:, 0])
    P = P.copy(); P[:, 0] += r * np.minimum(0, float(os.environ.get('PLI', 2600)) - P[:, 0]); P[:, 2] += r * float(os.environ.get('MONTE', .6)) * np.maximum(0, -1400 - P[:, 2]); return P
def pose(n, x, y, z, yaw=90., s=1.3, tilt=(0, 0), plie=False, rigide=False, teint=None):
    """x, y, z en cm du jeu ; yaw comme dans le jeu (90 : comme sur la voie)"""
    v, f, col = charge(n); col = col if teint is None else col * np.array([*teint, 1.])
    if n.startswith('bandit') and BANDIT: k_ = BANDIT[('revolver', 'fusil', 'dynamite').index(n.split('_')[1])]; col = np.where(np.concatenate(PALE[n])[:, None], col, col * (k_, k_, k_, 1) + (0, 0, 0, BANDIT[3] / 5))
    FAT.setdefault('n', []).append(n in ('guerrier', 'mage', 'clerc') or n.startswith('bandit')); a = math.radians(yaw - 90); p, r = map(math.radians, tilt); P = v * 100 * s
    ca, sa = math.cos(p), math.sin(p); P = np.stack([P[:, 0], P[:, 1] * ca - P[:, 2] * sa, P[:, 1] * sa + P[:, 2] * ca], 1); ca, sa = math.cos(r), math.sin(r); P = np.stack([P[:, 0] * ca + P[:, 2] * sa, P[:, 1], -P[:, 0] * sa + P[:, 2] * ca], 1)
    ca, sa = math.cos(a), math.sin(a); P = np.stack([P[:, 0] * ca - P[:, 1] * sa, P[:, 0] * sa + P[:, 1] * ca, P[:, 2]], 1)
    if rigide is not False:
        P[:, 1] += y - rigide; y = le_long(rigide); q = courbe(np.array([[0, y - 50, z], [0, y + 50, z]])); t = math.atan2(q[1, 0] - q[0, 0], q[1, 1] - q[0, 1]); P = np.stack([P[:, 0] * math.cos(t) + P[:, 1] * math.sin(t), P[:, 1] * math.cos(t) - P[:, 0] * math.sin(t), P[:, 2]], 1); P += q.mean(0) + (x, 0, 0)
    else: P = P + (x, y, z); Q_ = P; P = courbe(replie(P)) if plie else P
    k_ = np.zeros(len(P)); GARDE = None
    if plie and VOILE[2]: k_ = voile(Q_[:, 1] - FOCUS) # comme ciel.voile
    elif plie and 'LOIN' in os.environ: # avant : Unreal ne dessine pas une chose dont la place sur la voie droite est hors de l'image
        lo, hi = Q_.min(0), Q_.max(0); a_ = np.array(OEILM); D_ = np.array([[X_, Y_, Z_] for X_ in (lo[0], hi[0]) for Y_ in (lo[1], hi[1]) for Z_ in (lo[2], hi[2])]) - a_[:3]; la = math.radians(a_[3]); av = D_[:, 0] * math.cos(la) + D_[:, 1] * math.sin(la); co = D_[:, 1] * math.cos(la) - D_[:, 0] * math.sin(la); t_ = math.tan(math.radians(FOV / 2))
        if (av < 0).all() or (co > av * t_).all() or (co < -av * t_).all(): GARDE = False
    if GARDE is False: FAT['n'].pop(); return
    FAT.setdefault('k', []).append(k_)
    FAT.setdefault('v', []).append(np.stack([P[:, 1], P[:, 0], P[:, 2]], 1) / 100); FAT.setdefault('f', []).append((f, col))
def sol(x, y): # ArcTrain::Ground
    w = 2 * math.pi / 28; d = max(0, abs(y) - 3.2); k = min(1, d / 9)
    return -.19 + .05 * math.sin(w * 3 * x + y * 1.3) * min(1, d) + k * (.28 * math.sin(w * 2 * x + y * .33) + .2 * math.sin(w * x - y * .21 + 1) + .16 * math.sin(w * 4 * x + y * .5)) + .55 * k * k * (1 if y > 0 else .3)
# --------------------------------------------------------------- le paysage : comme LayTile (ArcTrain.cpp)
GARE = float(os.environ['GARE']) if 'GARE' in os.environ else None # Y du milieu du quai
for n, gorge, bord, zone in DALLES:
    h = n % LOOP; mid = (n - N0) * TILE; q = random.Random(n * 977 + 12); R = q.uniform; C_, B_ = zone == 1, zone == 2
    put = lambda mod, al, aw, up, yaw=90., s=1., tilt=(0, 0): pose(mod, aw * M, mid + al * M, RAIL + up * M, yaw, 1.3 * s, tilt, True)
    def st(mod, al, aw, up=0., *a):
        if (bord and aw > 10.9) or (GARE is not None and 3 < aw < 19 and abs(mid + al * M - GARE) < 2350): return
        put(mod, al, aw, sol(al, aw) + up, *a)
    put('desert_canyon_%d' % gorge if gorge else 'desert_corniche_%d' % bord if bord else 'desert_sol', 0, 0, 0)
    for k in range(7): put('train_voie', (k - 3) * 4, 0, 0)
    for r in REPERES:
        if r[0] == h: (st if r[9] else put)(r[1], r[2], r[3], r[4], r[6] + 90, r[8], (r[5], r[7]))
    if gorge: [put('train_pont', -10.5 + 7 * k, 0, 0) for k in range(4)]; continue
    put('desert_avant', 0, 0, 0)
    for k in range(2): st('desert_poteau', -7 + 14 * k, 10.8, 0, 90 + R(-5, 5))
    if h % 7 == 1: st('desert_vautour', 7, 10.8, 5.27, 180, 1.3)
    for i in range(12):
        a = (R(-13, 13), R(11, 17) if i < 5 else R(13, 17.3), 0, R(90, 270), R(.8, 1.7 if C_ else 1.2))
        if (i < 9 + h % 4) if C_ else i == h % 5: st('desert_cactus_%d' % (i % 3 + 1), *a)
    for i in range(9 if B_ else 6): st('desert_rocher_%d' % (i % 3 + 1), R(-13, 13), R(-16, -11) if i % 3 == 2 else R(11, 17.3), 0, R(0, 360), R(.35, 1.6 if B_ else 1.))
    for i in range(12): st('desert_rocher_%d' % (i % 3 + 1), R(-13, 13), (1 if i % 2 else -1) * R(4.8, 10), 0, R(0, 360), R(.1, .2))
    i = h // 2 % 3; al, t, k = R(-6, 6), R(0, 360), R(0, 1) # une butte au bord du plateau, une dalle sur deux dans leur vallée
    if B_ and h % 2 == 0: st('desert_butte_%d' % (i + 1), al, 15.8 + 1.2 * k, 0, t, .42 + .2 * k)
    if h % 9 == 3: st('desert_crane_vache', 4, -11.2, 0, 200, 1.5)
    if h % 4 == 2: st('desert_virevoltant', R(-8, 8), -11 if h % 8 == 2 else 10.9, 0, R(0, 360), 1.1)
for l in MES:
    if l[0] in ('fumee', 'poussiere', 'caillou'): x_, y_, z_, s_, a_ = map(float, l[1:]); pose({'fumee': 'train_volute', 'poussiere': 'train_volute', 'caillou': 'desert_rocher_1'}[l[0]], x_, y_, z_, a_, s_, teint={'fumee': (1.5, 1.35, 1.3), 'poussiere': (1.35, .72, .4), 'caillou': (1, 1, 1)}[l[0]])
# --------------------------------------------------------------- le train
SANS = [int(t) - 1 for t in os.environ.get('SANS', '').split()] # wagons ôtés de l'image
for i, (n, rear, long_, top, etage, _) in enumerate(WAGONS):
    if i in SANS: continue
    c = rear + long_ / 2; pose(n, 0, c, RAIL, rigide=c)
    if i:
        a = WAGONS[i - 1]; pose('train_passerelle', 0, rear - 45, min(a[3], top), rigide=c)
        if (etage or top > 300) and (a[4] or a[3] > 300) and (etage or a[4]): pose('train_passerelle', 230, rear - 45, 380, s=.75, rigide=c)
for n, x, y, z, d, haut in RAMPES: c = min((r + l / 2 for _, r, l, *_ in WAGONS), key=lambda c: abs(c - y)); any(abs(c - WAGONS[k][1] - WAGONS[k][2] / 2) < 1 for k in SANS) or pose(n, x, y, z, d * 90, rigide=c)
pose('train_tender', 0, TENDER, RAIL, rigide=TENDER); pose('train_locomotive', 0, LOCO, RAIL, rigide=LOCO)
pose('train_coffre_fort', LEV[3], COFFRE, 0, 152, 1.); pose('train_levier', LEV[0], LEV[1], LEV[2], 180, 1., rigide=HALF - 455); pose('train_dynamite', -400, -HALF + 90, 0, 180, 1.)
if GARE is not None: pose('gare_tapis', 520, GARE, 0); pose('gare_quai', 520, GARE, RAIL); pose('western_grande_gare', 520 + 1000 + 10, GARE, 0, 180, 1.); pose('gare_annonce', 520 + 190, GARE + 3600, RAIL, 90, 1.3)
SX = float(os.environ.get('MARCHAND', 520)) # le magasin : comme ArcShopCore.h, à cette distance du bord
if GARE is not None:
    for l in subprocess.run([os.environ.get('MESURES', '/tmp/mesures'), 'magasin'], capture_output=True, text=True).stdout.splitlines(): n_, x_, y_ = l.split(); pose(n_, 520 + SX + float(x_), GARE + float(y_), 0, 180 if n_ == 'marchand' else 90, 1.)
for t in os.environ.get('HEROS', '').split(';'):
    if t: n_, x_, y_, z_, a_ = t.split(); pose(n_, float(x_), float(y_), float(z_), float(a_), 1.)
q = random.Random(5)
for n, x, dy, k in (('guerrier', 0, 0, 0), ('mage', -220, -190, 0), ('bandit_revolver', -160, 420, 180), ('bandit_fusil', 320, 640, 180), ('bandit_dynamite', -200, -560, 0)):
    y = HY + dy; w = max([w for w in WAGONS if y >= w[1] - 1] or WAGONS[:1], key=lambda w: w[1]); z = w[3] or (380 if w[4] and x > -60 and HZ > 300 else 0)
    try: pose(n, x, y, z, 90 + k, 1.)
    except StopIteration: print('pas de', n)
k = 0; F = []; C = []
for v, (f, col) in zip(FAT['v'], FAT['f']): F.append(f + k); C.append(col); k += len(v)
V, F, C = np.concatenate(FAT['v']).astype('f'), np.concatenate(F).reshape(-1, 3)[:, ::-1], np.concatenate(C).reshape(-1, 3, 4)[:, ::-1].reshape(-1, 4)
me = D.meshes.new('monde'); me.vertices.add(len(V)); me.vertices.foreach_set('co', V.ravel()); me.loops.add(F.size); me.loops.foreach_set('vertex_index', F.ravel()); me.polygons.add(len(F)); me.polygons.foreach_set('loop_start', np.arange(0, F.size, 3)); me.update(calc_edges=True); me.color_attributes.new('Color', 'FLOAT_COLOR', 'CORNER').data.foreach_set('color', C.ravel()); me.attributes.new('voile', 'FLOAT', 'POINT').data.foreach_set('value', np.concatenate(FAT['k']).astype('f')); me.polygons.foreach_set('use_smooth', np.zeros(len(F), bool)); me.materials.append(m)
bpy.context.collection.objects.link(D.objects.new('monde', me)); print('triangles', len(F))
# --------------------------------------------------------------- lumière et caméra du jeu
CLEF = [list(map(float, l[1:])) for l in MES if l[0] == 'soleil'][0]
for yaw_, bas_, c_, e_, ang in ((CLEF[3] + 24 * WAY, -CLEF[4], '#ffba7a', 6., .05), (CLEF[5], -CLEF[6], '#ffa060', 2.2, .2)): # comme AArcArena::Theme et UArcTrain::MoveLand
    l = bpy.data.lights.new('s', 'SUN'); l.color = lin(c_); l.energy = e_; l.angle = ang; o = bpy.data.objects.new('s', l); bpy.context.collection.objects.link(o); az = math.radians(yaw_); el = math.radians(bas_)
    o.rotation_euler = Vector((-math.sin(az) * math.cos(el), -math.cos(az) * math.cos(el), math.sin(el))).to_track_quat('Z', 'Y').to_euler()
FONDS = os.environ.get('FONDS', os.path.join(ART, 'fond'))
for l in MES: # la vallée : des images plates, déjà éclairées
    if l[0] != 'fond': continue
    x_, haut, bas, long_, u, tour = (float(t) / 100 for t in l[2:]); u *= 100; me_ = D.meshes.new('fond'); f0 = FOCUS / 100
    if tour: a_ = np.linspace(-math.pi, math.pi, 129); bx, by, uu = tour * np.cos(a_), f0 + tour * np.sin(a_), a_ / 2 / math.pi * ANNEAUX[RANG][0] + u # nuages et montagnes : tout autour
    else: y_ = np.arange(-VOILE[1] - 600, VOILE[0] + 601, 100.) + FOCUS; q_ = courbe(np.stack([y_ * 0 + x_ * 100, y_, y_ * 0], 1)) / 100 if WAY < 0 else np.stack([y_ * 0 + x_, y_ / 100], 1); bx, by, uu = q_[:, 0], q_[:, 1], y_ / 100 / long_ + u # le reste longe la voie, comme la terre
    vu = np.ones(len(bx), bool)
    if not tour: vu = y_ * 0 + x_ * 100 > PIED[4] + courbe(np.stack([y_ * 0, FOCUS + (y_ - FOCUS) / (1 - max(0, WAY) * PIED[4] / 16000), y_ * 0], 1))[:, 0] * (WAY > 0) # passé la voie, l'image s'arrête : ArcTrain::FondEdge
    n_ = len(bx); me_.from_pydata([(by[i], bx[i], z_) for z_ in (bas, haut) for i in range(n_)], [], [(i, i + 1, n_ + i + 1, n_ + i) for i in range(n_ - 1) if vu[i] and vu[i + 1]]); uv = me_.uv_layers.new(name='uv')
    for k_, l_ in enumerate(me_.loops): i = l_.vertex_index; uv.data[k_].uv = (uu[i % n_], .003 if i < n_ else .997)
    if not tour: at_v = me_.attributes.new('voile', 'FLOAT', 'POINT'); at_v.data.foreach_set('value', np.tile(voile(y_ - FOCUS), 2).astype('f'))
    mt = D.materials.new('fond' + ('_tour%d' % RANG if tour else '')); RANG += bool(tour); mt.use_nodes = True; nn, ll = mt.node_tree.nodes, mt.node_tree.links; nn.clear(); im = nn.new('ShaderNodeTexImage'); im.image = D.images.load(os.path.join(FONDS, l[1] + '.png')); em = nn.new('ShaderNodeEmission'); tr = nn.new('ShaderNodeBsdfTransparent'); mx = nn.new('ShaderNodeMixShader'); so = nn.new('ShaderNodeOutputMaterial'); gt = nn.new('ShaderNodeMath'); gt.operation = 'GREATER_THAN'; gt.inputs[1].default_value = .4
    ll.new(im.outputs[0], em.inputs[0]); ll.new(im.outputs[1], gt.inputs[0]); ll.new(gt.outputs[0], mx.inputs[0]); ll.new(tr.outputs[0], mx.inputs[1]); ll.new(em.outputs[0], mx.inputs[2]); ll.new(mx.outputs[0], so.inputs[0]); me_.materials.append(mt); of = D.objects.new('fond', me_); bpy.context.collection.objects.link(of)
    of.visible_shadow = of.visible_diffuse = of.visible_glossy = False
e = [float(x) / 100 for x in subprocess.run(['/tmp/cam', '0', str(HY), str(HZ), str(PITCH)] + os.environ.get('CADRE', '1400 .8').split(), capture_output=True, text=True).stdout.split()]; p = math.radians(PITCH)

if 'LOIN' in os.environ: # le plan d'ouverture, ou un œil au choix : LOIN=1 ou LOIN="x y z lacet inclinaison"
    ex, ey, ez, la, inc = map(float, OEIL if os.environ['LOIN'] == '1' else os.environ['LOIN'].split()); la, inc = math.radians(la), math.radians(inc)
    cam = camera((ey / 100, ex / 100, ez / 100), (ey / 100 + 10 * math.sin(la) * math.cos(inc), ex / 100 + 10 * math.cos(la) * math.cos(inc), ez / 100 - 10 * math.sin(inc)), fov=FOV)
else: cam = camera((e[1], e[0], e[2]), (e[1], e[0] + 10 * math.cos(p), e[2] - 10 * math.sin(p)), fov=55)
cam.data.clip_end = 9000
bpy.context.view_layer.update(); import ciel; T0 = -cam.matrix_world.to_3x3().col[2]; az0 = math.atan2(T0.x, T0.y); A_, E_ = np.meshgrid(np.linspace(-60, 60, 2400) + math.degrees(az0), np.linspace(-35, 45, 1600)) # le ciel : une toile courbe autour de l'œil
px = np.ones((1600, 2400, 4), 'f'); OE = [cam.matrix_world.translation[k] * 100 for k in (1, 0, 2)]; DER = float(next(l for l in MES if l[0] == 'plaine')[1]); px[..., :3] = ciel.image(np, A_, E_, CLEF[:3], OE, DER); im_ = D.images.new('ciel', 2400, 1600, float_buffer=True); im_.colorspace_settings.name = 'Non-Color'; im_.pixels.foreach_set(px.ravel())
V_, F_, U_ = [], [], []; o_ = cam.matrix_world.translation
for j in range(41):
    for i in range(61): a_, e_ = az0 + math.radians(-60 + 2 * i), math.radians(-35 + 2 * j); V_.append((o_.x + 4500 * math.sin(a_) * math.cos(e_), o_.y + 4500 * math.cos(a_) * math.cos(e_), o_.z + 4500 * math.sin(e_)))
F_ = [(j * 61 + i, j * 61 + i + 1, j * 61 + i + 62, j * 61 + i + 61) for j in range(40) for i in range(60)]; mc = D.meshes.new('ciel'); mc.from_pydata(V_, [], F_); uv = mc.uv_layers.new(name='uv')
for k_, l_ in enumerate(mc.loops): uv.data[k_].uv = (l_.vertex_index % 61 / 60, l_.vertex_index // 61 / 40)
mt = D.materials.new('ciel'); mt.use_nodes = True; nn, ll = mt.node_tree.nodes, mt.node_tree.links; nn.clear(); im = nn.new('ShaderNodeTexImage'); im.image = im_; em = nn.new('ShaderNodeEmission'); so = nn.new('ShaderNodeOutputMaterial'); ll.new(im.outputs[0], em.inputs[0]); ll.new(em.outputs[0], so.inputs[0]); mc.materials.append(mt); of = D.objects.new('ciel', mc); bpy.context.collection.objects.link(of)
of.visible_shadow = of.visible_diffuse = of.visible_glossy = False
brume = bpy.context.scene.world
def fondre(mt, sortie_, y_max=None):
    """la brume du désert : la matière laisse voir la toile du ciel, comme ciel.voile dans le jeu"""
    nn, ll = mt.node_tree.nodes, mt.node_tree.links; so = next(n for n in nn if n.type == 'OUTPUT_MATERIAL'); geo = nn.new('ShaderNodeNewGeometry')
    if not D.images.get('sans_soleil'):
        g = D.images.new('sans_soleil', 2400, 1600, float_buffer=True); g.colorspace_settings.name = 'Non-Color'; p1 = np.ones((1600, 2400, 4), 'f'); p1[..., :3] = ciel.image(np, A_, E_, None, OE, DER); g.pixels.foreach_set(p1.ravel())
    # la toile, lue dans la direction du regard : -180 à 180 degrés autour de l'axe de la vue
    M_ = lambda op, a, b=None: (lambda n: ([ll.new(v, n.inputs[k]) if hasattr(v, 'links') else setattr(n.inputs[k], 'default_value', v) for k, v in enumerate((a, b)) if v is not None], n.outputs[0])[1])((lambda n: (setattr(n, 'operation', op), n)[1])(nn.new('ShaderNodeMath')))
    se = nn.new('ShaderNodeSeparateXYZ'); ll.new(geo.outputs['Incoming'], se.inputs[0]); dx, dy, dz = (M_('MULTIPLY', se.outputs[k], -1.) for k in range(3)); f_, d_ = M_('ADD', M_('MULTIPLY', dy, math.cos(az0)), M_('MULTIPLY', dx, math.sin(az0))), M_('SUBTRACT', M_('MULTIPLY', dx, math.cos(az0)), M_('MULTIPLY', dy, math.sin(az0)))
    co = nn.new('ShaderNodeCombineXYZ'); ll.new(M_('ADD', M_('DIVIDE', M_('ARCTAN2', d_, f_), math.radians(120)), .5), co.inputs[0]); ll.new(M_('DIVIDE', M_('ADD', M_('ARCSINE', dz), math.radians(35)), math.radians(80)), co.inputs[1]); ra = nn.new('ShaderNodeTexImage'); ra.image = D.images['sans_soleil']; ra.extension = 'EXTEND'; ll.new(co.outputs[0], ra.inputs[0])
    em = nn.new('ShaderNodeEmission'); ll.new(ra.outputs[0], em.inputs[0]); mx = nn.new('ShaderNodeMixShader'); ll.new(sortie_(nn, ll, geo), mx.inputs[0]); a = so.inputs[0].links[0].from_socket; ll.new(a, mx.inputs[1]); ll.new(em.outputs[0], mx.inputs[2]); ll.new(mx.outputs[0], so.inputs[0])
def attribut(nn, ll, geo): a = nn.new('ShaderNodeAttribute'); a.attribute_name = 'voile'; return a.outputs['Fac']
if VOILE[2]:
    fondre(m, attribut)
    for mt in D.materials:
        if not mt.name.startswith('fond'): continue
        nn, ll = mt.node_tree.nodes, mt.node_tree.links; em = next(n for n in nn if n.type == 'EMISSION') # seulement la couleur : ce qui est découpé le reste
        mxs = next(n for n in nn if n.type == 'MIX_SHADER'); so = next(n for n in nn if n.type == 'OUTPUT_MATERIAL'); ll.new(em.outputs[0], so.inputs[0])
        if mt.name.startswith('fond_tour0'): ll.new(mxs.outputs[0], so.inputs[0]); continue
        def pied(nn, ll, geo, mt=mt): # la brume au pied des montagnes : ArcTrain::Rings
            i_ = nn.new('ShaderNodeSeparateXYZ'); ll.new(geo.outputs['Incoming'], i_.inputs[0]); q_ = nn.new('ShaderNodeMapRange'); q_.interpolation_type = 'SMOOTHSTEP'; q_.inputs[1].default_value = -math.sin(math.radians(ANNEAUX[int(mt.name[9])][1])); q_.inputs[2].default_value = -math.sin(math.radians(ANNEAUX[int(mt.name[9])][2])); ll.new(i_.outputs[2], q_.inputs[0]); q_.inputs[3].default_value = ANNEAUX[int(mt.name[9])][3]; return q_.outputs[0]
        loin = pied if mt.name.startswith('fond_tour') else attribut
        fondre(mt, loin); der = so.inputs[0].links[0].from_socket; ll.new(der, mxs.inputs[2]); ll.new(mxs.outputs[0], so.inputs[0])
if 'RAYON' in os.environ: # RAYON="x y x y" (0 a 1, depuis le haut a gauche) : ce que la camera voit a ces points
    bpy.context.scene.render.resolution_x, bpy.context.scene.render.resolution_y = W, int(W * HAUT); bpy.context.view_layer.update(); dg = bpy.context.evaluated_depsgraph_get(); r = [float(t) for t in os.environ['RAYON'].split()]; cm = bpy.context.scene.camera; co = cm.data.view_frame(scene=bpy.context.scene)
    lim = np.cumsum([len(q) // 3 if q.ndim == 1 else len(q) for q, _ in FAT['f']])
    for x_, y_ in zip(r[::2], r[1::2]):
        dr = cm.matrix_world.to_3x3() @ (co[3].lerp(co[0], x_).lerp(co[2].lerp(co[1], x_), y_)); o_ = cm.matrix_world.translation
        for _ in range(4):
            ok, p_, n_, i_, ob, _m = bpy.context.scene.ray_cast(dg, o_, dr)
            if not ok: break
            j = int(np.searchsorted(lim, i_, 'right')) if ob.name == 'monde' else -1
            print('RAYON', x_, y_, ob.name, [round(t * 100) for t in p_], 'objet', j, (FAT['v'][j].min(0) * 100).round() if j >= 0 else '', (FAT['v'][j].max(0) * 100).round() if j >= 0 else '')
            o_ = p_ + dr.normalized() * .01
    sys.exit()
if 'BD' not in os.environ: render(sortie, W, int(W * HAUT) // 2 * 2, SPP, amb='#7a74b8', ambs=.68); sys.exit()
# BD=exposition : l'image passe par le dessin du jeu (Art/source/encre.hlsl)
at_ = D.objects['monde'].data.polygons; mi = np.concatenate([np.full(len(f) // 3 if f.ndim == 1 else len(f), g) for g, (f, _) in zip(FAT['n'], FAT['f'])]).astype('i')
m2 = m.copy(); m2.pass_index = 1; D.objects['monde'].data.materials.append(m2); at_.foreach_set('material_index', mi); D.objects['monde'].data.update()
sc = bpy.context.scene; vl = bpy.context.view_layer; vl.use_pass_z = vl.use_pass_normal = vl.use_pass_material_index = vl.use_pass_diffuse_color = True
exr = sortie[:-4] + '.exr'
def _exr():
    st = sc.render.image_settings
    if hasattr(st, 'media_type'): st.media_type = 'MULTI_LAYER_IMAGE'
    st.file_format = 'OPEN_EXR_MULTILAYER'; st.color_depth = '32'; sc.render.filepath = exr
W2 = W * 3 // 2
render(sortie + '.brouillon.png', 32, 18, 1, amb='#7a74b8', ambs=.68, glare=False); os.remove(sortie + '.brouillon.png'); _exr(); sc.cycles.samples = SPP; sc.render.resolution_x, sc.render.resolution_y = W2, int(W2 * HAUT); bpy.ops.render.render(write_still=True)
sys.path.insert(0, os.path.join(ICI, '..', 'ApercuBD')); import encre; encre.principal(exr, sortie, PITCH, float(os.environ['BD'])); os.remove(exr)
