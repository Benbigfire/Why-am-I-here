"""La grande carte vue par la caméra du jeu, ou de haut. Le plan vient de verif_ouest (même code que le jeu).
python3 vue.py sortie.png X Y [calme|combat] [largeur] [qualité] [0|1]    ce que voit le joueur, héros en X, Y ; 0, 1 : caméra solo proche, large ; rien : l'ancienne
python3 vue.py sortie.png haut [largeur] [qualité]                  toute la carte
ARC_PLUS=dossier : d'autres modèles .glb, pas encore dans le dépôt. ARC_CAP=angle : où regarde le héros.
Seuls les quartiers assez proches pour être chargés sont dessinés, comme en jeu."""
import sys, os, json, math, subprocess
ICI = os.path.dirname(os.path.abspath(__file__)); ART = os.path.join(ICI, '..', '..', 'Art'); sys.path.insert(0, os.path.join(ART, 'source'))
from lib import *; import numpy as np
A = sys.argv[1:]; sortie = A[0]; HAUT = A[1] == 'haut'; reste = A[2:] if HAUT else A[4:]
W = int(reste[0]) if reste else 1280; SPP = int(reste[1]) if len(reste) > 1 else 12
reset()
m = D.materials.new('a'); m.use_nodes = True; N, L = m.node_tree.nodes, m.node_tree.links; b = N['Principled BSDF']; c = N.new('ShaderNodeVertexColor'); c.layer_name = 'Color'; b.inputs['Roughness'].default_value = .75
L.new(c.outputs[0], b.inputs['Base Color'])
CACHE, FV, FF, FC, MANQUE = {}, [], [], [], set()
def charge(n):
    """sommets dans le repère du modèle importé dans Unreal (avant : +Y), en mètres"""
    if n in CACHE: return CACHE[n]
    f = next((p for p in (os.path.join(ART, d, n + '.glb') for d in ('decor', 'personnages', 'boss')) if os.path.exists(p)), None) or next((p for p in (os.path.join(os.environ.get('ARC_PLUS', ''), n + '.glb'),) if os.path.exists(p)), None)
    if not f: MANQUE.add(n); CACHE[n] = None; return None
    a = set(D.objects); bpy.ops.import_scene.gltf(filepath=f); bpy.context.view_layer.update(); V, F, C, k = [], [], [], 0
    for o in set(D.objects) - a:
        if o.type != 'MESH' or (o.name.startswith('visage_') and 'neutre' not in o.name): continue
        me = o.data; me.calc_loop_triangles(); v = np.empty(len(me.vertices) * 3, 'f'); me.vertices.foreach_get('co', v); v = v.reshape(-1, 3); w = np.array(o.matrix_world); v = v @ w[:3, :3].T + w[:3, 3]
        t = np.empty(len(me.loop_triangles) * 3, 'i'); me.loop_triangles.foreach_get('vertices', t); lo = np.empty(len(me.loop_triangles) * 3, 'i'); me.loop_triangles.foreach_get('loops', lo)
        at = me.color_attributes[0]; col = np.empty(len(at.data) * 4, 'f'); at.data.foreach_get('color', col); col = col.reshape(-1, 4); F.append(t + k); C.append(col[lo] if at.domain == 'CORNER' else col[t]); V.append(v); k += len(v)
    for o in set(D.objects) - a: D.objects.remove(o)
    v = np.concatenate(V); CACHE[n] = (np.stack([v[:, 0], -v[:, 1], v[:, 2]], 1), np.concatenate(F), np.concatenate(C)); return CACHE[n]
def pose(n, x, y, z=0, yaw=90., sx=1, sy=1, sz=1):
    d = charge(n)
    if not d: return
    v, f, col = d; a = math.radians(yaw - 90); P = v * 100 * np.array((sx, sy, sz)); ca, sa = math.cos(a), math.sin(a)
    P = np.stack([P[:, 0] * ca - P[:, 1] * sa + x, P[:, 0] * sa + P[:, 1] * ca + y, P[:, 2] + z], 1)
    FV.append(np.stack([P[:, 1], P[:, 0], P[:, 2]], 1) / 100); FF.append(f); FC.append(col)
RELIEF = os.environ['ARC_RELIEF'] = '/tmp/relief_%d.bin' % os.getpid()
hx, hy = (0, 0) if HAUT else (float(A[1]), float(A[2]))
J = json.loads(subprocess.run(['/tmp/verif_ouest', 'json', str(hx), str(hy)] + ([] if HAUT else [A[3] if len(A) > 3 else 'calme'] + reste[2:3]), capture_output=True, text=True).stdout)
# ----- Le relief : le même que FMap::ReliefAt, triangles compris -----
_b = open(RELIEF, 'rb').read(); os.remove(RELIEF); GN = int(np.frombuffer(_b, 'i4', 1)[0]); RE = np.frombuffer(_b, 'f4', GN * GN, 4).reshape(GN, GN); RU = np.frombuffer(_b, 'u1', GN * GN, 4 + 4 * GN * GN).reshape(GN, GN) / 255.
G0 = -(GN - 1) * 50.
def sol(x, y):
    u, v = (x - G0) / 100, (y - G0) / 100; i, j = int(u), int(v); a, b = u - i, v - j; h = RE[i:i + 2, j:j + 2]
    return float(h[0, 0] + (h[1, 0] - h[0, 0]) * a + (h[1, 1] - h[1, 0]) * b if a > b else h[0, 0] + (h[0, 1] - h[0, 0]) * b + (h[1, 1] - h[0, 1]) * a)
def terrain():
    ii, jj = np.meshgrid(np.arange(GN), np.arange(GN), indexing='ij'); FV.append(np.stack([G0 + jj.ravel() * 100., G0 + ii.ravel() * 100., RE.ravel()], 1) / 100)
    a = (np.arange(GN - 1)[:, None] * GN + np.arange(GN - 1)[None]).ravel(); F = np.concatenate([np.stack([a, a + GN, a + GN + 1], 1), np.stack([a, a + GN + 1, a + 1], 1)])
    sable, rue, creux = (np.array(lin(c)[:3]) for c in ('#94603f', '#c28c60', '#6e432f')); t = RU.ravel()[:, None]; d = np.clip((100 - RE.ravel()) / 140, 0, 1)[:, None]
    c = sable * (1 - t) + rue * t; c = c * (1 - d) + creux * d; c = np.concatenate([c, np.ones((len(c), 1))], 1); FF.append(F.ravel()); FC.append(c[F].reshape(-1, 4))
CAVE = next((h for h in J['maisons'] if not h['front'] and h['etat'] == 2), None)  # sous terre : ni ville, ni soleil, des lampes (UArcOuest::Descend)
if CAVE: J['toujours'] = []
else: terrain()
for r in J.get('rivieres', []):  # l'eau : un ruban plat, à sa hauteur
    P = np.array(r['ligne'], float); T = np.gradient(P, axis=0); T /= np.linalg.norm(T, axis=1)[:, None]; O = np.stack([-T[:, 1], T[:, 0]], 1) * (r['demi'] + 45); n = len(P)
    V = np.concatenate([P + O, P - O]); F = np.array([f for k in range(n - 1) for f in ((k, k + n, k + 1), (k + 1, k + n, k + n + 1))])
    FV.append(np.stack([V[:, 1], V[:, 0], np.full(2 * n, r['z'])], 1).astype('f') / 100); FF.append(F.ravel()); FC.append(np.tile(np.array([*lin('#3f8fb0')[:3], 1.]), (len(F) * 3, 1)))
for i in J['toujours']:
    if not (HAUT and i[0] == 'desert_ciel'): pose(*i)
for q in J['quartiers']:
    if HAUT or q['dist'] < 5200:
        for i in q['items']: pose(*i)
for h in J['maisons']:
    if not HAUT and math.hypot(h['x'] - hx, h['y'] - hy) > 6500: continue
    e = h['etat']; sx, sy, sz = h['s']
    if e == 2:
        for i in h['items'] + h.get('mobiles', []): pose(*i)
    elif h['front']: pose(h['front'], h['x'], h['y'], h['z'], h['yaw'], sx, sy, sz * (float(os.environ.get('ARC_PLAT','.06')) if e == 1 else 1))
J['caisses'] = [c for c in J['caisses'] if HAUT or not any(h['etat'] == 2 and h['fermee'] >= 0 and c[0] in ('western_porte_barree', 'distillerie_porte') and math.hypot(h['x'] - c[1], h['y'] - c[2]) < 300 for h in J['maisons'])]
for n, x, y, yaw, la in J['caisses']: k = 1 if n == 'distillerie_porte' else 1.25; pose(n, x, y, sol(x, y), yaw, k * la, k, k * (1 + (la - 1) / 2))
for x, y, *nb in [] if 'ARC_LIBRE' in os.environ else J['camps']:  # ARC_LIBRE=1 : bandits battus, cellule ouverte
    k = 0
    for n, c in zip(('bandit_revolver', 'bandit_fusil', 'bandit_dynamite', 'squelette'), nb):
        for _ in range(c): a = k * 1.3; pose(n, x + 180 * math.cos(a), y + 180 * math.sin(a), sol(x, y), math.degrees(a)); k += 1
for _, n, x, y, yaw in J['gens']:
    if not HAUT and math.hypot(hx - x, hy - y) < 280: yaw = math.degrees(math.atan2(hy - y, hx - x))  # il se tourne vers celui qui approche
    pose(n if charge(n) else 'bandit_revolver', x, y, sol(x, y), yaw)
def boule(x, y, z, r, c, n=14):
    """une boule de pâte"""
    a, b = np.meshgrid(np.linspace(0, math.pi, n), np.linspace(0, 2 * math.pi, 2 * n), indexing='ij'); P = np.stack([y + r * np.sin(a) * np.sin(b), x + r * np.sin(a) * np.cos(b), z + r * .86 * (1 + np.cos(a))], -1).reshape(-1, 3) / 100
    i = (np.arange(n - 1)[:, None] * 2 * n + np.arange(2 * n - 1)[None]).ravel(); F = np.concatenate([np.stack([i, i + 1, i + 2 * n], 1), np.stack([i + 1, i + 2 * n + 1, i + 2 * n], 1)])
    FV.append(P); FF.append(F.ravel()); FC.append(np.tile(np.array(lin(c)[:3] + (1,) if isinstance(lin(c), tuple) else [*lin(c)[:3], 1]), (F.size, 1)))
def dedans(x, y): return next((h for h in J['maisons'] if (lambda dx, dy, a: abs(-dx * math.sin(a) + dy * math.cos(a)) < h['w'] / 2 and 0 < -(dx * math.cos(a) + dy * math.sin(a)) < h['d'])(x - h['x'], y - h['y'], math.radians(h['yaw']))), None)
for x, y, gros, *b in J['pate']:
    h = dedans(x, y)
    if HAUT or math.hypot(x - hx, y - hy) > 6000 or (h and h['etat'] != 2): continue
    for k in range(3 + 2 * gros): boule(x + (k > 0) * 34 * math.cos(k * 2.4), y + (k > 0) * 34 * math.sin(k * 2.4), sol(x, y), (34 if k else 42) * (1.3 if gros else 1), ('#a9a9b0', '#ff8a28', '#3f8fe8', '#ffd23c')[b[k % len(b)]])
for n, x, y in J['armes']:  # à la place d'une arme trouvée : une étoile
    h = dedans(x, y)
    if not HAUT and h and h['etat'] == 2: pose('western_etoile', x, y, sol(x, y) + 60, 180)
if not HAUT: pose('guerrier', hx, hy, sol(hx, hy), float(os.environ.get('ARC_CAP', 0)))
if CAVE:
    P = np.array([[hy + b * 45, hx + a * 45, 159.] for a, b in ((-100, -100), (-100, 100), (100, 100), (100, -100))], 'f'); FV.append(P / 100); FF.append(np.array([0, 2, 1, 0, 3, 2])); FC.append(np.tile(np.array([.004, .003, .004, 1.]), (6, 1)))
if MANQUE: print('absents :', sorted(MANQUE))
k = 0; F = []
for v, f in zip(FV, FF): F.append(f + k); k += len(v)
V, F, C = np.concatenate(FV).astype('f'), np.concatenate(F).reshape(-1, 3)[:, ::-1], np.concatenate(FC).reshape(-1, 3, 4)[:, ::-1].reshape(-1, 4)
me = D.meshes.new('monde'); me.vertices.add(len(V)); me.vertices.foreach_set('co', V.ravel()); me.loops.add(F.size); me.loops.foreach_set('vertex_index', F.ravel()); me.polygons.add(len(F)); me.polygons.foreach_set('loop_start', np.arange(0, F.size, 3)); me.update(calc_edges=True); me.color_attributes.new('Color', 'FLOAT_COLOR', 'CORNER').data.foreach_set('color', C.ravel()); me.polygons.foreach_set('use_smooth', np.zeros(len(F), bool)); me.materials.append(m)
bpy.context.collection.objects.link(D.objects.new('monde', me)); print('triangles', len(F))
l = D.lights.new('s', 'SUN'); l.color = lin('#ffc890'); l.energy = 4.2; l.angle = .03; o = D.objects.new('s', l); bpy.context.collection.objects.link(o)
az, el = math.radians(-52), math.radians(40); o.rotation_euler = Vector((math.sin(az) * math.cos(el), -math.cos(az) * math.cos(el), math.sin(el))).to_track_quat('Z', 'Y').to_euler()
if CAVE:
    l.energy *= .06; c_, s_ = -math.cos(math.radians(CAVE['yaw'])), -math.sin(math.radians(CAVE['yaw']))
    for u, d in ((-.27, .6), (.27, .45)):  # les deux lampes de UArcOuest::BuildCellars
        q_ = D.lights.new('c', 'POINT'); q_.energy = 330; q_.color = lin('#ffb46a')[:3]; q_.shadow_soft_size = .25; o = D.objects.new('c', q_); bpy.context.collection.objects.link(o)
        o.location = ((CAVE['y'] + s_ * d * CAVE['d'] + c_ * u * CAVE['w']) / 100, (CAVE['x'] + c_ * d * CAVE['d'] - s_ * u * CAVE['w']) / 100, CAVE['z'] / 100 + 3.)
if HAUT:
    p = math.radians(62); cam = camera((0, -130, 235), (0, -130 + 10 * math.cos(p), 235 - 10 * math.sin(p)), fov=62)
else:
    e = [v / 100 for v in J['oeil']]; p = math.radians(J['angle']); cam = camera((e[1], e[0], e[2]), (e[1], e[0] + 10 * math.cos(p), e[2] - 10 * math.sin(p)), fov=55)
cam.data.clip_end = 1200
render(sortie, W, W * 9 // 16 // 2 * 2, SPP, amb='#8a7ab0', ambs=.3 if CAVE else .75)
