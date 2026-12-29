"""Le train vu par la caméra du jeu, n'importe où sur le parcours. Reprend LayTile et Curve de ArcTrain.cpp et ArcTrainCore.h.
python3 voyage.py sortie.png distance(dalles) heros_y(cm) heros_z(cm) inclinaison(degrés) [largeur] [qualité]
Il faut bpy, et /tmp/cam : la caméra (voir LISEZMOI.md)."""
import sys, os, math, random, subprocess
ICI = os.path.dirname(os.path.abspath(__file__)); ART = os.path.join(ICI, '..', '..', 'Art')
sys.path.insert(0, os.path.join(ART, 'source'))
from lib import *; import numpy as np
sortie, N0, HY, HZ, PITCH = sys.argv[1], float(sys.argv[2]), float(sys.argv[3]), float(sys.argv[4]), float(sys.argv[5])
W = int(sys.argv[6]) if len(sys.argv) > 6 else 960; SPP = int(sys.argv[7]) if len(sys.argv) > 7 else 6
M, TILE, LOOP = 130., 3640., 40
HALF = (4 * 910 + 2 * 1092 + 5 * 90) / 2; REAR = [-HALF, -HALF + 1000, -HALF + 2000, -HALF + 3182, -HALF + 4182, -HALF + 5182]; RAIL = -169.
reset()
m = D.materials.new('a'); m.use_nodes = True; N, L = m.node_tree.nodes, m.node_tree.links; b = N['Principled BSDF']; c = N.new('ShaderNodeVertexColor'); c.layer_name = 'Color'; b.inputs['Roughness'].default_value = .75
L.new(c.outputs[0], b.inputs['Base Color']); L.new(c.outputs[0], b.inputs['Emission Color']); mu = N.new('ShaderNodeMath'); mu.operation = 'MULTIPLY'; mu.inputs[1].default_value = 5; L.new(c.outputs[1], mu.inputs[0]); L.new(mu.outputs[0], b.inputs['Emission Strength'])
CACHE = {}
def charge(n):
    """un modèle en un seul maillage : sommets (loin, le long, haut), en mètres de modèle, posé comme sur la voie"""
    if n in CACHE: return CACHE[n]
    f = next(p for p in (os.path.join(ART, d, n + '.glb') for d in ('decor', 'personnages', 'monstres', 'heros', 'boss')) if os.path.exists(p))
    a = set(D.objects); bpy.ops.import_scene.gltf(filepath=f); bpy.context.view_layer.update(); V, F, C, k = [], [], [], 0
    for o in set(D.objects) - a:
        if o.type != 'MESH' or (o.name.startswith('visage_') and 'neutre' not in o.name): continue
        me = o.data; me.calc_loop_triangles(); v = np.empty(len(me.vertices) * 3, 'f'); me.vertices.foreach_get('co', v); v = v.reshape(-1, 3); w = np.array(o.matrix_world); v = v @ w[:3, :3].T + w[:3, 3]
        t = np.empty(len(me.loop_triangles) * 3, 'i'); me.loop_triangles.foreach_get('vertices', t); lo = np.empty(len(me.loop_triangles) * 3, 'i'); me.loop_triangles.foreach_get('loops', lo)
        at = me.color_attributes[0]; col = np.empty(len(at.data) * 4, 'f'); at.data.foreach_get('color', col); col = col.reshape(-1, 4); F.append(t + k); C.append(col[lo] if at.domain == 'CORNER' else col[t]); V.append(v); k += len(v)
    for o in set(D.objects) - a: D.objects.remove(o)
    v = np.concatenate(V); CACHE[n] = (np.stack([v[:, 0], -v[:, 1], v[:, 2]], 1), np.concatenate(F), np.concatenate(C)); return CACHE[n]
FAT = {}
def bend(d):
    n = (d / TILE) % LOOP
    for a, b_, w in ((3.5, 11, 1), (21, 27, -.7), (29, 38, 1)):
        if a < n < b_: k = min(1, (n - a) / 2, (b_ - n) / 2); return w * k * k * (3 - 2 * k)
    return 0
WAY = bend(N0 * TILE)
def courbe(P):
    u = np.maximum(0, np.abs(P[:, 1]) - (HALF - 150)); lag = WAY / 16000 * np.clip(P[:, 0], -1500, 6000); return np.stack([P[:, 0] + .5 * WAY / 5200 * u * u, P[:, 1] * (1 - lag), P[:, 2]], 1)
def pose(n, x, y, z, yaw=90., s=1.3, tilt=(0, 0), plie=False, rigide=False):
    """x, y, z en cm du jeu ; yaw comme dans le jeu (90 : comme sur la voie)"""
    v, f, col = charge(n); a = math.radians(yaw - 90); p, r = map(math.radians, tilt); P = v * 100 * s
    ca, sa = math.cos(p), math.sin(p); P = np.stack([P[:, 0], P[:, 1] * ca - P[:, 2] * sa, P[:, 1] * sa + P[:, 2] * ca], 1); ca, sa = math.cos(r), math.sin(r); P = np.stack([P[:, 0] * ca + P[:, 2] * sa, P[:, 1], -P[:, 0] * sa + P[:, 2] * ca], 1)
    ca, sa = math.cos(a), math.sin(a); P = np.stack([P[:, 0] * ca - P[:, 1] * sa, P[:, 0] * sa + P[:, 1] * ca, P[:, 2]], 1)
    if rigide:
        q = courbe(np.array([[0, y - 50, z], [0, y + 50, z]])); t = math.atan2(q[1, 0] - q[0, 0], q[1, 1] - q[0, 1]); P = np.stack([P[:, 0] * math.cos(t) + P[:, 1] * math.sin(t), P[:, 1] * math.cos(t) - P[:, 0] * math.sin(t), P[:, 2]], 1); P += q.mean(0) + (x, 0, 0)
    else: P = P + (x, y, z); P = courbe(P) if plie else P
    FAT.setdefault('v', []).append(np.stack([P[:, 1], P[:, 0], P[:, 2]], 1) / 100); FAT.setdefault('f', []).append((f, col))
def sol(x, y): # ArcTrain::Ground
    t = 2 * math.pi * x / 28; a = abs(y); r = min(1, max(0, (a - 3.2) / 5)); return -.05 + r * (.35 * math.sin(t + y * .25) + .22 * math.sin(2 * t - y * .4 + 1)) + .02 * max(0, y - 14)
# --------------------------------------------------------------- le paysage
REPERES = [(1, 'brique_4x8', 2, 12.5, -.5, 24, 35, 14), (6, 'brique_2x2', -6, -7.4, -.35, -12, 20, 16), (9, 'brique_1x1', 5, 7, -.3, 18, 50, -10), (11, 'brique_4x4', -4, 15, -.6, -20, 65, 12), (23, 'brique_2x2', 3, 9, -.4, 28, 10, 0), (28, 'brique_4x8', 0, 17, -1.3, 58, 80, 10), (33, 'brique_1x1', -8, -7, -.25, 10, 30, 20), (36, 'brique_4x4', 6, 11, -.3, 14, -25, -16)]
for n in range(math.floor(N0 + .5) - 4, math.floor(N0 + .5) + 6):
    h = n % LOOP; mid = (n - N0) * TILE; g = h - 14 if 15 <= h < 20 else 0; q = random.Random(h * 977 + 12); R = q.uniform
    put = lambda mod, al, aw, up, yaw=90., s=1., tilt=(0, 0): pose(mod, aw * M, mid + al * M, RAIL + up * M, yaw, 1.3 * s, tilt, True)
    st = lambda mod, al, aw, up=0., *a: put(mod, al, aw, sol(al, aw) + up, *a)
    put('desert_canyon_%d' % g if g else 'desert_sol', 0, 0, 0)
    for k in range(7): put('train_voie', (k - 3) * 4, 0, 0)
    if g: [put('train_pont', -10.5 + 7 * k, 0, 0) for k in range(4)]; continue
    for k in range(2): st('desert_poteau', -7 + 14 * k, 10, 0, 90 + R(-5, 5))
    if h % 4 == 1: st('desert_vautour', 7, 10, 5.27, 180, 1.3)
    for i in range(6):
        a = (R(-13, 13), R(7, 24), 0, R(90, 270), R(.8, 1.25))
        if h % 5 < 2 or i % 3 == h % 3: st('desert_cactus_%d' % (i % 3 + 1), *a)
    for i in range(6): st('desert_rocher_%d' % (i % 3 + 1), R(-13, 13), R(5.5, 30) if i < 4 else R(-9.5, -5), 0, R(0, 360), R(.35, 1.1))
    for i in range(3):
        loin = i == h % 3; a = (R(-9, 9), R(37, 46) if loin else R(27, 31), 0, R(0, 360), R(1.1, 1.6) if loin else R(.55, .8))
        if loin or (h % 3 == 0 and i == (h + 1) % 3): st('desert_butte_%d' % (i + 1), *a)
    if h % 6 == 3: st('desert_crane_vache', 4, -6.6, 0, 200, 1.2)
    if h % 3 == 2: st('desert_virevoltant', R(-8, 8), -7 if h % 2 else 8, 0, R(0, 360), 1.1)
    for r in REPERES:
        if r[0] == h: st(r[1], r[2], r[3], r[4], r[6], 1., (r[5], r[7]))
def cap(d): # ArcTrain::Heading, en degrés
    n = d / TILE; return 8 * sum(bend((i + .5) * .05 * TILE) * .05 for i in range(int(n / .05)))
pose('desert_ciel', 0, 0, RAIL - 24 * M, 90 + cap(N0 * TILE))
# --------------------------------------------------------------- le train
TOP = [0, 215, 380, 0, 130, 380]; LONG = [910, 910, 1092, 910, 910, 1092]; NOMS = ['wagon_plat', 'citerne', 'voiture_fermee', 'wagon_plat', 'wagon_foin', 'wagon_prison']
for i in range(6): pose('train_' + NOMS[i], 0, REAR[i] + LONG[i] / 2, RAIL)
for i in range(1, 6): pose('train_passerelle', 0, REAR[i] - 45, min(TOP[i - 1], TOP[i]))
for mod, top, d, l, z in (('_2', REAR[1], 1, 290, 0), ('_3', REAR[2], 1, 215, 215), ('', REAR[2] + 1092, -1, 480, 0), ('_4', REAR[4], 1, 180, 0), ('_5', REAR[5], 1, 325, 130)): pose('train_rampe' + mod, 185, top - d * l / 2, z, d * 90)
pose('train_tender', 0, HALF + 312, RAIL, rigide=True); pose('train_locomotive', 0, HALF + 949, RAIL, rigide=True)
pose('train_coffre_fort', -190, REAR[3] + 205, 0, 152, 1.); pose('train_levier', 60, HALF - 170, 380, 180, 1.); pose('train_dynamite', 255, -HALF + 90, 0, 180, 1.)
q = random.Random(5)
for n, x, dy, k in (('guerrier', 0, 0, 0), ('mage', -120, -190, 0), ('bandit_revolver', -60, 420, 180), ('bandit_fusil', 120, 640, 180), ('bandit_dynamite', -100, -560, 0)):
    y = HY + dy; i = max(j for j in range(6) if y >= REAR[j] - 1) if y > REAR[0] else 0
    try: pose(n, x, y, TOP[i], 90 + k, 1.)
    except StopIteration: print('pas de', n)
k = 0; F = []; C = []
for v, (f, col) in zip(FAT['v'], FAT['f']): F.append(f + k); C.append(col); k += len(v)
V, F, C = np.concatenate(FAT['v']).astype('f'), np.concatenate(F).reshape(-1, 3)[:, ::-1], np.concatenate(C).reshape(-1, 3, 4)[:, ::-1].reshape(-1, 4)
me = D.meshes.new('monde'); me.vertices.add(len(V)); me.vertices.foreach_set('co', V.ravel()); me.loops.add(F.size); me.loops.foreach_set('vertex_index', F.ravel()); me.polygons.add(len(F)); me.polygons.foreach_set('loop_start', np.arange(0, F.size, 3)); me.update(calc_edges=True); me.color_attributes.new('Color', 'FLOAT_COLOR', 'CORNER').data.foreach_set('color', C.ravel()); me.polygons.foreach_set('use_smooth', np.zeros(len(F), bool)); me.materials.append(m)
bpy.context.collection.objects.link(D.objects.new('monde', me)); print('triangles', len(F))
# --------------------------------------------------------------- lumière et caméra du jeu
l = bpy.data.lights.new('s', 'SUN'); l.color = lin('#ffc890'); l.energy = 4.2; l.angle = .05; o = bpy.data.objects.new('s', l); bpy.context.collection.objects.link(o); az = math.radians(35 + 24 * WAY); el = math.radians(48)
o.rotation_euler = Vector((-math.sin(az) * math.cos(el), -math.cos(az) * math.cos(el), math.sin(el))).to_track_quat('Z', 'Y').to_euler()
e = [float(x) / 100 for x in subprocess.run(['/tmp/cam', '0', str(HY), str(HZ), str(PITCH)] + os.environ.get('CADRE', '1400 .8').split(), capture_output=True, text=True).stdout.split()]; p = math.radians(PITCH)
cam = camera((e[1], e[0], e[2]), (e[1], e[0] + 10 * math.cos(p), e[2] - 10 * math.sin(p)), fov=55); cam.data.clip_end = 900
brume = bpy.context.scene.world
render(sortie, W, W * 9 // 16 // 2 * 2, SPP, amb='#8a7ab0', ambs=.75)
