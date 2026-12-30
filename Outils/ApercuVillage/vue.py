import os
"""Le village vu par la caméra du jeu. Le plan vient de verif_village (même code que le jeu).
python3 vue.py sortie.png graine X Y [calme|combat] [largeur] [qualité]     X=0 et Y=1..5 : dans ce bâtiment
python3 vue.py sortie.png modeles nom1,nom2,...                             les modèles côte à côte"""
import sys, os, json, math, random, subprocess
ICI = os.path.dirname(os.path.abspath(__file__)); ART = os.path.join(ICI, '..', '..', 'Art'); sys.path.insert(0, os.path.join(ART, 'source'))
from lib import *; import numpy as np
A = sys.argv[1:]; sortie = A[0]; MOD = A[1] == 'modeles'
W = int(A[5]) if len(A) > 5 and not MOD else 1280; SPP = int(A[6]) if len(A) > 6 and not MOD else 12
reset()
m = D.materials.new('a'); m.use_nodes = True; N, L = m.node_tree.nodes, m.node_tree.links; b = N['Principled BSDF']; c = N.new('ShaderNodeVertexColor'); c.layer_name = 'Color'; b.inputs['Roughness'].default_value = .75
L.new(c.outputs[0], b.inputs['Base Color']); L.new(c.outputs[0], b.inputs['Emission Color']); mu = N.new('ShaderNodeMath'); mu.operation = 'MULTIPLY'; mu.inputs[1].default_value = 5; L.new(c.outputs[1], mu.inputs[0]); L.new(mu.outputs[0], b.inputs['Emission Strength'])
CACHE, FAT, MANQUE = {}, {'v': [], 'f': []}, set()
POINGS = not MOD and A[2:4] == ['0', '1']  # au saloon, les armes restent à l'entrée
def charge(n):
    """sommets dans le repère du modèle importé dans Unreal (avant : +Y), en mètres"""
    if n in CACHE: return CACHE[n]
    f = next((p for p in (os.path.join(ART, d, n + '.glb') for d in ('decor', 'personnages', 'boss')) if os.path.exists(p)), None)
    if not f: MANQUE.add(n); CACHE[n] = None; return None
    a = set(D.objects); bpy.ops.import_scene.gltf(filepath=f); bpy.context.view_layer.update(); V, F, C, k = [], [], [], 0
    for o in set(D.objects) - a:
        if o.type != 'MESH' or (o.name.startswith('visage_') and 'neutre' not in o.name) or (POINGS and o.name.split('.')[0] in ('arme', 'bouclier')): continue
        me = o.data; me.calc_loop_triangles(); v = np.empty(len(me.vertices) * 3, 'f'); me.vertices.foreach_get('co', v); v = v.reshape(-1, 3); w = np.array(o.matrix_world); v = v @ w[:3, :3].T + w[:3, 3]
        t = np.empty(len(me.loop_triangles) * 3, 'i'); me.loop_triangles.foreach_get('vertices', t); lo = np.empty(len(me.loop_triangles) * 3, 'i'); me.loop_triangles.foreach_get('loops', lo)
        at = me.color_attributes[0]; col = np.empty(len(at.data) * 4, 'f'); at.data.foreach_get('color', col); col = col.reshape(-1, 4); F.append(t + k); C.append(col[lo] if at.domain == 'CORNER' else col[t]); V.append(v); k += len(v)
    for o in set(D.objects) - a: D.objects.remove(o)
    v = np.concatenate(V); CACHE[n] = (np.stack([v[:, 0], -v[:, 1], v[:, 2]], 1), np.concatenate(F), np.concatenate(C)); return CACHE[n]
def rot(p, y, r):
    """FRotator d'Unreal dans le repère du personnage (devant, droite, haut), ramené dans celui de Blender"""
    p, y, r = map(math.radians, (p, y, r)); cp, sp, cy, sy, cr, sr = math.cos(p), math.sin(p), math.cos(y), math.sin(y), math.cos(r), math.sin(r)
    R = np.array([[cp * cy, cp * sy, sp], [sr * sp * cy - cr * sy, sr * sp * sy + cr * cy, -sr * cp], [-(cr * sp * cy + sr * sy), cy * sr - cr * sp * sy, cr * cp]]).T
    return PASSE @ R @ PASSE.T
PASSE = np.array([[0, -1, 0], [-1, 0, 0], [0, 0, 1.]])
VISAGES = ['neutre', 'attaque', 'touche', 'mort', 'content', 'peur']
def gens(n, x, y, z, yaw, parts, visage=0, tient=None, libre=False):
    """un personnage de ArcTroupe : ses morceaux tournés comme par UArcModel::Pose. tient : (main, modèle, où)"""
    f = os.path.join(ART, 'personnages', n + '.glb')
    if not os.path.exists(f): f = os.path.join(ART, 'decor', n + '.glb')
    if not os.path.exists(f): MANQUE.add(n); return
    a = set(D.objects); bpy.ops.import_scene.gltf(filepath=f); bpy.context.view_layer.update(); N = {o.name.split('.')[0]: o for o in set(D.objects) - a}
    from mathutils import Matrix
    for k, (p, w, r, av, dr, ha) in parts.items():
        o = N.get(k)
        if o: o.matrix_basis = Matrix.Translation(o.location + Vector((-dr, -av, ha)) / 100) @ Matrix(rot(p, w, r).tolist()).to_4x4()
    bpy.context.view_layer.update(); V, F, C, k = [], [], [], 0
    lot = [(o, None) for q, o in N.items() if o.type == 'MESH' and not (q.startswith('visage_') and q != 'visage_' + VISAGES[visage]) and not (libre and q == 'arme')]
    if tient and tient[0] in N:
        b = set(D.objects); g = os.path.join(ART, 'decor', tient[1] + '.glb')
        if os.path.exists(g):
            bpy.ops.import_scene.gltf(filepath=g); bpy.context.view_layer.update(); w = N[tient[0]].matrix_world @ Matrix.Translation(Vector((tient[2][0], -tient[2][1], tient[2][2])) / 100)
            lot += [(o, w) for o in set(D.objects) - b if o.type == 'MESH']
        else: MANQUE.add(tient[1])
    for o, sur in lot:
        me = o.data; me.calc_loop_triangles(); v = np.empty(len(me.vertices) * 3, 'f'); me.vertices.foreach_get('co', v); v = v.reshape(-1, 3); w = np.array(sur @ o.matrix_world if sur else o.matrix_world); v = v @ w[:3, :3].T + w[:3, 3]
        t = np.empty(len(me.loop_triangles) * 3, 'i'); me.loop_triangles.foreach_get('vertices', t); lo = np.empty(len(me.loop_triangles) * 3, 'i'); me.loop_triangles.foreach_get('loops', lo)
        at = me.color_attributes[0]; col = np.empty(len(at.data) * 4, 'f'); at.data.foreach_get('color', col); col = col.reshape(-1, 4); F.append(t + k); C.append(col[lo] if at.domain == 'CORNER' else col[t]); V.append(v); k += len(v)
    for o in set(D.objects) - a: D.objects.remove(o)
    v = np.concatenate(V); cle = f'{n}#{len(CACHE)}'; CACHE[cle] = (np.stack([v[:, 0], -v[:, 1], v[:, 2]], 1), np.concatenate(F), np.concatenate(C)); pose(cle, x, y, z, yaw)
def pose(n, x, y, z=0, yaw=90., s=(1, 1, 1), roll=0., penche=0.):
    d = charge(n)
    if not d: return
    v, f, col = d; a = math.radians(yaw - 90); P = v * 100 * np.array(s if hasattr(s, '__len__') else (s,) * 3); ca, sa = math.cos(a), math.sin(a)
    if penche: b = math.radians(penche); P = np.stack([P[:, 0], P[:, 1] * math.cos(b) + P[:, 2] * math.sin(b), P[:, 2] * math.cos(b) - P[:, 1] * math.sin(b)], 1)
    P = np.stack([P[:, 0] * ca - P[:, 1] * sa + x, P[:, 0] * sa + P[:, 1] * ca + y, P[:, 2] + z], 1)
    FAT['v'].append(np.stack([P[:, 1], P[:, 0], P[:, 2]], 1) / 100); FAT['f'].append((f, col))
if MOD:
    x = 0; noms = A[2].split(','); H = 0
    for n in noms:
        d = charge(n)
        if not d: continue
        w = np.ptp(d[0][:, 0]) + .5; x += w / 2; pose(n, 0, (x - (d[0][:, 0].max() + d[0][:, 0].min()) / 2) * 100, 0, 180 + (-12)); x += w / 2; H = max(H, d[0][:, 2].max())
    oeil = [-(x * 1.05 + H) * 100, x * 50, (H * .75 + .5) * 100]; P = 9; fov = 50
else:
    J = json.loads(subprocess.run(['/tmp/verif_village', 'json', A[1], A[2], A[3], A[4] if len(A) > 4 else 'calme'], capture_output=True, text=True).stdout); S = J['salle']
    for n, X, Y, Z, yaw, sx, sy, sz, room in J['items']:
        if room in (S, -2): pose(n, X, Y, Z, yaw, (sx, sy, sz))
    if S == 1:
        for n, X, Y, Z, yaw, penche, teinte in J['bricoles']: pose(n, X, Y, Z, yaw, 1.15, penche=penche)  # ce qu'on attrape (ArcBagarreCore)
    sys.path.insert(0, ICI)
    try: import horizon; horizon.pose_tout(pose, S, J, D)
    except ImportError: pass
    hx, hy = float(A[2]), float(A[3])
    if hx == 0 and 0 < hy < 6: g = J['portes'][S - 1]; hx, hy = g[0] - 60, math.copysign(1600 if S == 4 else 2150, g[1])
    if os.environ.get('VUE_PLAN') and S == 0: hx, hy = -3780, 0
    if os.environ.get('VUE_PLAN') and S: hx, hy = J['portes'][S - 1][0] + 50, math.copysign(1300 + 250, J['portes'][S - 1][1])  # à l'arrivée, juste devant la porte
    q = random.Random(3); heros = ['guerrier', 'mage', 'clerc', 'archer']
    for k, n in enumerate(heros): pose(n, hx - 90 * (k // 2), hy + 170 * (k % 2) - 85, 0, 0 if S == 0 else 90 + 60 * k)
    if S == 0 and A[4:5] == ['combat']:
        for k, (dx, dy) in enumerate(((520, 260), (760, -420), (950, 520), (1100, -150))): pose(['bandit_revolver', 'bandit_fusil', 'bandit_dynamite'][k % 3], hx + dx, hy + dy, 0, 180)
    TENU = {1: 'western_chope', 3: 'western_chope', 2: 'western_cartes', 5: 'western_sac_butin'}
    if os.environ.get('TROUPE') != 'non':
        for n, X, Y, Z, yaw, room, acte, visage, foe, parts in J['troupe']:
            if room == S and not (foe >= 0 and A[4:5] == ['combat']): gens(n, X, Y, Z, yaw, parts, visage, ('bras_g', TENU[acte], {1: (25, 18, -26), 3: (25, 18, -26), 2: (25, 18, -22), 5: (12, 24, -34)}[acte]) if acte in TENU else None, S == 1 or acte in (5, 7))
    if S == 4:  # comme AArcCoffreFort : COFFRE=ouvert pour la grande porte rabattue ; BAISSE=1, les murs baissés comme quand un héros est dedans
        o_ = os.environ.get('COFFRE') == 'ouvert'
        gens('western_chambre_forte', *J['coffre'], 0, 180, {'porte': (0, 162, 0, 0, 0, 0), 'volant': (0, 0, 140, 0, 0, 0)} if o_ else {})
        if os.environ.get('BAISSE'): FAT['v'][-1][:, 2] *= .12
        for x, y in J['coffres']: gens('western_petit_coffre', x, y, 0, 180, {'porte': (0, 115, 0, 0, 0, 0)} if o_ else {})
    if S == 3 or (S in (1, 2, 4) and A[4:5] == ['combat']):
        for k in range(4): x, y = q.choice([p for p in J['spawns'] if (abs(p[1]) > 1200) and abs(p[0] - hx) < 1000 and p[1] * hy > 0]); pose('squelette' if S == 3 else ['bandit_revolver', 'bandit_fusil'][k % 2], x, y, 0, 200 + 40 * k)
    oeil, P, fov = J['oeil'], J['angle'], 55
    if os.environ.get('VUE_LARGE') and 0 < S < 6: oeil, P, fov = [J['milieux'][S - 1][0] - 1900, J['milieux'][S - 1][1], 2150], 50, 62  # toute la salle d'un coup, pour juger comme elle est remplie
VERS = None
if os.environ.get('VUE_PLAN'):  # un plan de la cinématique : numéro et moment (0 début, 1 fin), comme « 2.5 » ; les points sont ceux de ArcVillage::Shots
    k = float(os.environ['VUE_PLAN']); q_ = J['plans'][int(k)]; k = min(.999, k % 1) ; m2 = lambda a, b: [u + (w - u) * k for u, w in zip(q_[a:a + 3], q_[b:b + 3])]; oeil, VERS, fov, P = m2(1, 4), m2(7, 10), q_[13] + (q_[14] - q_[13]) * k, 0
if MANQUE: print('absents :', sorted(MANQUE))
k = 0; F = []; C = []
for v, (f, col) in zip(FAT['v'], FAT['f']): F.append(f + k); C.append(col); k += len(v)
V, F, C = np.concatenate(FAT['v']).astype('f'), np.concatenate(F).reshape(-1, 3)[:, ::-1], np.concatenate(C).reshape(-1, 3, 4)[:, ::-1].reshape(-1, 4)
me = D.meshes.new('monde'); me.vertices.add(len(V)); me.vertices.foreach_set('co', V.ravel()); me.loops.add(F.size); me.loops.foreach_set('vertex_index', F.ravel()); me.polygons.add(len(F)); me.polygons.foreach_set('loop_start', np.arange(0, F.size, 3)); me.update(calc_edges=True); me.color_attributes.new('Color', 'FLOAT_COLOR', 'CORNER').data.foreach_set('color', C.ravel()); me.polygons.foreach_set('use_smooth', np.zeros(len(F), bool)); me.materials.append(m)
bpy.context.collection.objects.link(D.objects.new('monde', me)); print('triangles', len(F))
l = D.lights.new('s', 'SUN'); l.color = lin('#ffc890'); l.energy = 4.2; l.angle = .03; o = D.objects.new('s', l); bpy.context.collection.objects.link(o)
az, el = math.radians(35 if MOD else -52), math.radians(40 if MOD else 34)   # d'où vient le soleil : derrière à gauche (comme UArcVillage)
o.rotation_euler = Vector((-math.sin(az) * math.cos(el) if MOD else math.sin(az) * math.cos(el), -math.cos(az) * math.cos(el), math.sin(el))).to_track_quat('Z', 'Y').to_euler()
e = [v / 100 for v in oeil]; p = math.radians(P); cam = camera((e[1], e[0], e[2]), (VERS[1] / 100, VERS[0] / 100, VERS[2] / 100) if VERS else (e[1], e[0] + 10 * math.cos(p), e[2] - 10 * math.sin(p)), fov=fov); cam.data.clip_end = 1200
render(sortie, W, W * 9 // 16 // 2 * 2, SPP, amb='#8a7ab0', ambs=.75)
