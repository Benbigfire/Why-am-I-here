"""Image d'aperçu d'une map (JSON de ./verif json) avec les modèles .glb du jeu et les personnages de Art/source.
python3 rendu.py map.json[,autre.json] sortie.png[,autre.png] largeur qualité vue thème(0 à 4) [cx cy distance]   vue : jeu | salle (caméra du jeu, cx = numéro de la salle, 0 à 5) | plan | tour (sortie = dossier, puis nombre d'images) ; après la distance : fichier des personnages, puis angle de la vue plan ; cx, cy en repère Unreal (cm)"""
import sys, json, os
ICI = os.path.dirname(os.path.abspath(__file__)); ART = os.path.join(ICI, '..', '..', 'Art')
sys.path.insert(0, os.path.join(ART, 'source')); sys.path.insert(0, '/home/user/art')
from chars import *; from magasin import marchand, etal
js, out, w, spp, vue, th = sys.argv[1], sys.argv[2], int(sys.argv[3]), int(sys.argv[4]), sys.argv[5], int(sys.argv[6])
J = json.load(open(js.split(',')[0])); reset(); R.seed(4)
FEU = ['#ff8430', '#ff9a4c', '#ff6a26', '#ffa040', '#ff7a30'][th]
CIEL = ['#6a9bd0', '#9cc4ff', '#a07c8c', '#a090c8', '#8fb0ff'][th]; ARG = [(1, 1, 1), (.85, 1.05, 1.35), (1.05, .82, .74), (1.1, .92, .95), (.9, .97, 1.15)][th]
FOG = [(.08, .11, .16), (.25, .32, .45), (.25, .09, .04), (.12, .09, .16), (.12, .17, .3)][th]  # Th.Fog dans ArcArena.cpp
BRUME = tuple((.8 if th == 4 else .4) * (c + .3 * FOG[0] + .59 * FOG[1] + .11 * FOG[2]) for c in FOG)
TINT = {0: (1, 1, 1), 1: tuple(a * 1.6 for a in ARG), 2: [(.9, 1.5, .6), (3, 3.3, 3.6), (1.3, 1.1, 1), (1, 1, 1), (1, 1, 1)][th], 3: ARG, 4: (1.5, 1.8, 2.5), 5: tuple(a * 1.09 for a in ARG), 6: BRUME}
P = lambda x, y, z=0: (y / 100, x / 100, z / 100)

def argile(t):
    m = D.materials.new('argile%d' % t); m.use_nodes = True; N, L = m.node_tree.nodes, m.node_tree.links; b = N['Principled BSDF']
    c = N.new('ShaderNodeVertexColor'); c.layer_name = 'Color'
    k = N.new('ShaderNodeVectorMath'); k.operation = 'MULTIPLY'; k.inputs[1].default_value = TINT[t]
    L.new(c.outputs[0], k.inputs[0])
    z = N.new('ShaderNodeMix'); z.data_type = 'RGBA'; z.inputs[7].default_value = (0, 0, 0, 1)  # ce qui brille ne prend pas la lumière
    L.new(c.outputs[1], z.inputs[0]); L.new(k.outputs[0], z.inputs[6]); L.new(z.outputs[2], b.inputs['Base Color']); b.inputs['Roughness'].default_value = .75
    L.new(c.outputs[0], b.inputs['Emission Color']); q = N.new('ShaderNodeMath'); q.operation = 'MULTIPLY'; q.inputs[1].default_value = .75
    L.new(c.outputs[1], q.inputs[0]); L.new(q.outputs[0], b.inputs['Emission Strength'])
    if t == 6: L.new(k.outputs[0], b.inputs['Emission Color']); L.new(k.outputs[0], b.inputs['Base Color']); b.inputs['Emission Strength'].default_value = .25; [L.remove(l) for l in list(b.inputs['Emission Strength'].links)]
    n = N.new('ShaderNodeTexImage'); n.image = D.images.load(os.path.join(ART, 'argile_normal.png'), check_existing=True); n.image.colorspace_settings.name = 'Non-Color'
    nm = N.new('ShaderNodeNormalMap'); nm.inputs[0].default_value = .8; L.new(n.outputs[0], nm.inputs[1]); L.new(nm.outputs[0], b.inputs['Normal'])
    return m
MAT = {t: argile(t) for t in TINT}; LIB = {}
def modele(nom, t):
    if (nom, t) not in LIB:
        a = set(D.objects); bpy.ops.import_scene.gltf(filepath=os.path.join(ART, 'effets' if nom == 'nuage' else 'decor', nom + '.glb')); r = []
        for o in set(D.objects) - a:
            me = o.data.copy(); me.materials.clear(); me.materials.append(MAT[t]); r.append((me, o.matrix_world.translation.copy()))
        for o in set(D.objects) - a: D.objects.remove(o)
        LIB[nom, t] = r
    return LIB[nom, t]
def pose(nom, x, y, z, yaw, sx, sy, sz, t):
    e = empty(nom, None, P(x, y, z), (0, 0, 180 - yaw)); e.scale = (sx, sy, sz)
    for me, d in modele(nom, t):
        o = D.objects.new(nom, me); bpy.context.scene.collection.objects.link(o); o.parent = e; o.location = d
# comme en jeu, on ne voit que la salle où l'on est (-2 : visible de partout) ; les autres vues montrent tout l'étage
SALLE = int(float(sys.argv[7])) if vue == 'salle' else -1
ici = lambda x, y: SALLE < 0 or any(b[0] - 1 <= x <= b[1] + 1 and b[2] - 1 <= y <= b[3] + 1 for b in [J['salles'][SALLE]])
for i in J['items']:
    if SALLE < 0 or i[9] in (SALLE, -2): pose(*i[:9])
for c in ('ground', 'water', 'bridges'): J[c] = [r for r in J[c] if ici((r[0] + r[1]) / 2, (r[2] + r[3]) / 2)]
for c in ('metal', 'fires', 'candles', 'windows', 'oil'): J[c] = [p for p in J[c] if ici(p[0], p[1])]
def pave(r, z0, z1, m): box(((r[2] + r[3]) / 200, (r[0] + r[1]) / 200, (z0 + z1) / 200), ((r[3] - r[2]) / 100, (r[1] - r[0]) / 100, (z1 - z0) / 100), m, bevel=0)
noir = mat('#0a0b0e', .95, wear=0, bump=0)
box((0, 0, (-40 if vue == 'salle' else -1.2) if th != 4 else -70), (300, 300, .1), mat('#030406', 1, wear=0, bump=0), bevel=0)
if th != 4:
    pass
else:
    # le sommet : la tour s'arrête là, le vide autour
    if vue != 'salle': box((0, 0, -30), (J['hy'] / 50 + 2.2, J['hx'] / 50 + 2.2, 59.9), noir, bevel=0)
    m = D.materials.new('nuages'); m.use_nodes = True; N, L = m.node_tree.nodes, m.node_tree.links; b = N['Principled BSDF']; b.inputs['Base Color'].default_value = (0, 0, 0, 1); b.inputs['Roughness'].default_value = 1
    g = N.new('ShaderNodeNewGeometry'); n = N.new('ShaderNodeTexNoise'); n.inputs['Scale'].default_value = .055; n.inputs['Detail'].default_value = 5; r = N.new('ShaderNodeValToRGB')
    r.color_ramp.elements[0].position = .42; r.color_ramp.elements[0].color = (*lin('#070a14'), 1); r.color_ramp.elements[1].position = .72; r.color_ramp.elements[1].color = (*lin('#48608c'), 1)
    L.new(g.outputs['Position'], n.inputs['Vector']); L.new(n.outputs['Fac'], r.inputs[0]); L.new(r.outputs[0], b.inputs['Emission Color']); b.inputs['Emission Strength'].default_value = 1
    box((0, 0, -40), (400, 400, .1), m, bevel=0)
# chaque salle à sa hauteur, l'eau 24 cm plus bas
dessous = mat('#1c6a72', .35, emit=.12, wear=0, bump=0) if th == 0 else noir  # les égouts : l'eau se voit entre les briques et sous les ponts
for r in J['ground']: pave(r, r[4] - 70, r[4] - (10 if th == 0 else 7), dessous)
for r in J['bridges']: pave(r, r[4] - 70, r[4] - 14, dessous)
for r in J['water']: pave(r, r[4] - 70, r[4] - 24, noir)
# les carreaux d'eau de 1 m se raccordent tous les 2 m, comme dans ArcWater.cpp
import bpy as _b
a_ = set(D.objects); _b.ops.import_scene.gltf(filepath=os.path.join(ART, 'decor', 'eau.glb')); n_ = set(D.objects) - a_; EAUX = {}
for o in n_: o.data.materials.clear(); o.data.materials.append(MAT[0]); EAUX[o.name[4:6]] = o.data
for o in n_: D.objects.remove(o)
for r in J['water']:
    for x in range(round(r[0] / 100), round(r[1] / 100)):
        for y in range(round(r[2] / 100), round(r[3] / 100)):
            o = D.objects.new('eau', EAUX['%d%d' % (x & 1, y & 1)]); bpy.context.scene.collection.objects.link(o); o.location = P(x * 100 + 50, y * 100 + 50, r[4] - 14); o.rotation_euler[2] = math.pi / 2
            de = ((x * 73856093 & 0xffffffff) ^ (y * 19349663 & 0xffffffff)) >> 4
            if de % 3 == 0: k = .75 + .1 * (de % 4); pose('ecume', x * 100 + 50, y * 100 + 50, r[4] - 14, 90 + (de % 5) * 9 - 18, k, k, k, 0)
for x, y, z in J['metal']: plight(P(x - 30, y, z + 310), '#6ad0ff', 60, .2)
for x, y, z in J['fires']: pose('brasero', x, y, z, 180, 1.15, 1.15, 1.15, 0); plight(P(x, y, z + 225), FEU, 900, .2)
for x, y, z in J['candles']: plight(P(x - 75, y - 60, z + 70), FEU, 14, .06)
for x, y, z in J.get('windows', []): plight(P(x, y, z + 130), '#8fb4ff', 26, .3)
for k, (x, y, z, yaw) in enumerate(J['gates']):
    if SALLE >= 0 and k != SALLE: continue
    c, n = math.cos(math.radians(yaw)), math.sin(math.radians(yaw)); ouvre = 100 if k == J.get('ouverte', -1) else 0
    # le battant tourne autour de son bord gauche (AArcArena::MoveDoors)
    u, v = -69 + 69 * math.cos(math.radians(ouvre)), 69 * math.sin(math.radians(ouvre))
    pose('porte', x + c * (10 + v) - n * u, y + n * (10 + v) + c * u, z, yaw - ouvre, .85, 1, .86, 1)
    if ouvre:
        o = box(P(x + c * 6, y + n * 6, z + 100), (1.4, .05, 2.), mat('#ffc860', emit=2.2), bevel=0); o.rotation_euler[2] = -math.radians(yaw - 180); plight(P(x + c * 170, y + n * 170, z + 190), '#ffc460', 500, .3)
for x, y, z, c, e in J.get('lueurs', []): plight(P(x, y, z), c, e, .3)  # ajoutées à la main pour un aperçu : la lave du maître de forge
if J.get('ouverte') == 'porte':
    # l'étage est gagné : la porte du grand escalier s'emplit de lumière (ArcStairs.cpp)
    x, y, z = J['sortie']; box(P(x + 148, y, z + 112), (2.5, .06, 2.2), mat('#59d9ff', emit=1.), bevel=0); plight(P(x, y, z + 220), '#59d9ff', 260, .3)
    for i in range(12): a = i * math.pi / 6; sph(P(x + 130 * math.cos(a), y + 420 * math.sin(a), z + 6), (.22, .12, .06), mat('#59d9ff', emit=1.2))
huile = mat('#1c1009', .3, wear=0, bump=.1)
for x, y, z in J['oil']:
    v = [P(x, y, z + 3)] + [P(x + 100 * k * math.cos(a), y + 100 * k * math.sin(a), z + 3) for a, k in ((i / 48 * 6.2832, 1.7 + .25 * math.sin(i * .39 + x) + .2 * math.sin(i * .92)) for i in range(48))]
    link(mesh(v, [(0, (i + 1) % 48 + 1, i + 1) for i in range(48)]), huile)

G = 1.18; ECH = {ogre: 1.55, armure: 1.25, mutant: 1.1, anguille: 1.1}
def perso(f, x, y, cible, ring=None, z=0, s=None):
    d = math.degrees(math.atan2(cible[0] - x, cible[1] - y))  # angle dans le repère Blender
    r = f(P(x, y, z), d + 90, s or G * (1 if f in HEROES else ECH.get(f, 1)))
    if f is not mutant and r.head: r.head.rotation_euler[0] -= math.radians(16)
    if ring: torus(P(x, y, z + 3), .6, .022, mat(ring, emit=1.6)); plight(P(x - 50, y, 190), '#ffe0b8', 11, .4)
    return r
def creature(nom, x, y, z, cible, s=1, visage='visage_neutre'):
    """une créature qui n'existe qu'en .glb (Art/personnages), avec un seul de ses visages"""
    a = set(D.objects); bpy.ops.import_scene.gltf(filepath=os.path.join(ART, 'personnages', nom + '.glb')); new = set(D.objects) - a
    for o in new:
        q = o
        while q and not q.name.startswith('visage_'): q = q.parent
        if q and q.name.split('.')[0] != visage: o.hide_render = True
        if o.type == 'MESH': o.data.materials.clear(); o.data.materials.append(MAT[0])
    e = empty(nom, None, P(x, y, z), (0, 0, math.degrees(math.atan2(cible[0] - x, cible[1] - y)) + 90)); e.scale = (s, s, s)
    for o in new:
        if o.parent is None: o.parent = e
if J['kind'] == 3 and len(J['toiles'][0]) > 3:
    # la salle du peintre ; la toile des vagues (mur de devant) reste cachée, comme pendant le combat
    for nom, k in (('balcon', 0), ('toile_cavalier', 1), ('toile_cri', 2), ('toile_portrait', 4)): a = J['toiles'][k]; pose(nom, *a[:3], a[3], 1, 1, 1, 0)
import builtins
for l in open(sys.argv[10]) if len(sys.argv) > 10 else []:
    if l.strip():
        a = l.split()
        if a[0] not in globals(): creature(a[0], float(a[1]), float(a[2]), float(a[5]), (float(a[3]), float(a[4])), float(a[7]) if len(a) > 7 else 1); continue
        fn = globals()[a[0]]; z = float(a[5]) if len(a) > 5 else 0; k = float(a[7]) if len(a) > 7 else None
        c = perso(fn, float(a[1]), float(a[2]), (float(a[3]), float(a[4])), a[6] if len(a) > 6 and a[6] != '-' else None, z, k)
        if fn in (pieuvre, tentacule): torus(P(float(a[1]), float(a[2]), -9), 1.35 * (k or 1) if fn is pieuvre else .5, .05, mat('#9fe8dc', emit=.6))

if vue == 'tour':
    # tour complet de la map en images fixes : sortie = dossier, qualité = échantillons, thème, puis nombre d'images
    n = int(sys.argv[7]); os.makedirs(out, exist_ok=True)
    area((-14, 10, 30), (0, 0, 0), CIEL, 4600, 22); area((10, -24, 24), (0, 0, 0), '#ffb070', 5200, 16)
    c = camera((0, -40, 40), (0, 0, 0), fov=45); s_ = bpy.context.scene; s_.render.use_persistent_data = True
    for k in range(n):
        u = 2 * math.pi * k / n; d = 47; p = math.radians(50)
        c.location = (d * math.cos(p) * math.sin(u), -d * math.cos(p) * math.cos(u), d * math.sin(p)); c.rotation_euler = (Vector((0, 0, -1)) - c.location).to_track_quat('-Z', 'Y').to_euler()
        render('%s/%03d.png' % (out, k), w, w, spp, amb='#1c3345', ambs=.3, expo=.35)
    sys.exit()
cx, cy, dist = [float(a) for a in sys.argv[7:10]] if len(sys.argv) > 9 else (0, 0, 9200)
cadre = J['cadres'][int(cx)] if vue == 'salle' else None
if cadre: cx, cy, _, dist = cadre
sol = max([r[4] for r in J['ground'] if vue != 'plan' and r[0] <= cx <= r[1] and r[2] <= cy <= r[3]] or [0])
if vue == 'plan':
    area((-14, 10, 30), (0, 0, 0), CIEL, 4600, 22); area((10, -24, 24), (0, 0, 0), '#ffb070', 5200, 16); fov = 45; pit = 68 if len(sys.argv) < 12 else float(sys.argv[11])
else:
    X, Y, Z = P(cx, cy, sol); g = dist / 2000; area((X - 5 * g, Y + 4 * g, Z + 12 * g), (X, Y, Z), CIEL, 480 * g * g, 8 * g); area((X + 5 * g, Y - 8 * g, Z + 10 * g), (X, Y, Z), '#ffc48c', 620 * g * g, 7 * g); fov = 55; pit = J['angle'][0] if cadre else 56
t = P(cx, cy, sol + (0 if cadre else 60)); d = dist / 100; p = math.radians(pit)
a = math.radians(J['angle'][1]) if cadre else 0
X_ = (t[0] - d * math.cos(p) * math.sin(a), t[1] - d * math.cos(p) * math.cos(a), t[2] + d * math.sin(p)); T_ = t; camera(X_, T_, fov=fov)
# d'autres angles de la même salle : map1.json,map2.json et image1.png,image2.png
for js2, o2 in list(zip(js.split(','), out.split(',')))[1:]:
    J2 = json.load(open(js2)); X2, Y2, Z2, d2 = J2['cadres'][int(float(sys.argv[7]))]; p = math.radians(J2['angle'][0]); a = math.radians(J2['angle'][1]); t = P(X2, Y2, Z2); d = d2 / 100
    c = camera((t[0] - d * math.cos(p) * math.sin(a), t[1] - d * math.cos(p) * math.cos(a), t[2] + d * math.sin(p)), t, fov=fov); render(o2, w, w * 10 // 16, spp, amb='#1c3345', ambs=.3, expo=.15)
out = out.split(',')[0]
if ',' in js: camera(X_, T_, fov=fov)
render(out, w, w if vue == 'plan' and pit > 60 else w * 10 // 16 if cadre else w * 9 // 16, spp, amb='#1c3345', ambs=.3, expo=.35 if vue == 'plan' else .15)
