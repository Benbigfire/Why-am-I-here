"""L'attaque du train : scène d'ensemble en image fixe.
python3 scene.py sortie.png largeur qualité vue [boites]   vue : affiche | jeu | tete | wagons | rasante ; bandits.py est lu dans Art/source (ou dans ARC_BANDITS)"""
import sys, os
ICI = os.path.dirname(os.path.abspath(__file__)); ART = os.path.join(ICI, '..', '..', 'Art')
sys.path[:0] = [os.path.join(ART, 'source'), os.environ.get('ARC_BANDITS', os.path.join(ART, 'source'))]
from train import *; from meubles import tonneaux; from decor import caisse; import numpy as np
from mathutils import noise
out, w, spp, vue = sys.argv[1], int(sys.argv[2]), int(sys.argv[3]), sys.argv[4]
reset(); q = random.Random(12); G = 1.18
def pose(f, loc=(0, 0, 0), rz=0, s=1., *a):
    r = f(*a); r.root.location = loc; r.root.rotation_euler[2] = rad(rz); r.root.scale = tuple(c * s for c in r.root.scale); return r
def enfants(o): return [o] + [x for c in o.children for x in enfants(c)]
def copie(r, loc, rz=0., s=1.):
    """même maillage, autre place"""
    M = {}
    for o in enfants(r.root):
        n = o.copy(); bpy.context.scene.collection.objects.link(n); M[o] = n
        if o.parent in M: n.parent = M[o.parent]; n.matrix_parent_inverse = o.matrix_parent_inverse.copy()
    n = M[r.root]; n.location = loc; n.rotation_euler[2] = rad(rz); n.scale = tuple(c * s for c in r.root.scale); return n
# ---------------------------------------------------------------- le désert
def sol(x, y):
    d = max(0, abs(y) - 2.6); t = min(1, d / 3.2); t = t * t * (3 - 2 * t)
    h = .55 * noise.noise(Vector((x * .07, y * .09, 1.))) + .16 * noise.noise(Vector((x * .22, y * .3, 4.)))
    rides = .035 * sin(y * 5.2 + x * 1.1 + 3.5 * noise.noise(Vector((x * .16, y * .16, 9.)))) * max(0, .4 + noise.noise(Vector((x * .1, y * .1, 14.))))
    fond = max(0, y - 20) ** 1.5 * .02
    return -.2 + t * (-.28 + h + rides + fond)
def terrain():
    X = np.concatenate([np.linspace(-85, -26, 90, endpoint=False), np.linspace(-26, 26, 420), np.linspace(26.4, 85, 90)]); Y = np.concatenate([np.linspace(-34, 16, 420, endpoint=False), np.linspace(16, 95, 130)])
    n = len(X); v = [(x, y, sol(x, y)) for y in Y for x in X]; f = [(j * n + i, j * n + i + 1, j * n + n + i + 1, j * n + n + i) for j in range(len(Y) - 1) for i in range(n - 1)]
    m = D.materials.new('sable'); m.use_nodes = True; N, L = m.node_tree.nodes, m.node_tree.links; b = N['Principled BSDF']; b.inputs['Roughness'].default_value = .95
    g = N.new('ShaderNodeNewGeometry'); a = N.new('ShaderNodeTexNoise'); a.inputs['Scale'].default_value = .16; a.inputs['Detail'].default_value = 5; r = N.new('ShaderNodeValToRGB'); e = r.color_ramp.elements
    e[0].position = .32; e[0].color = (*lin('#7d4636'), 1); e[1].position = .7; e[1].color = (*lin('#c98a58'), 1); x = e.new(.5); x.color = (*lin('#a8653f'), 1)
    L.new(g.outputs['Position'], a.inputs['Vector']); L.new(a.outputs['Fac'], r.inputs[0]); L.new(r.outputs[0], b.inputs['Base Color'])
    bp = N.new('ShaderNodeBump'); bp.inputs['Strength'].default_value = .5; bp.inputs['Distance'].default_value = .05; c = N.new('ShaderNodeTexNoise'); c.inputs['Scale'].default_value = 3.2; c.inputs['Detail'].default_value = 6
    L.new(g.outputs['Position'], c.inputs['Vector']); L.new(c.outputs['Fac'], bp.inputs['Height']); L.new(bp.outputs[0], b.inputs['Normal']); link(mesh(v, f), m)
terrain()
v0 = pose(voie, (-58, 0, 0)); [copie(v0, (x, 0, 0), 180 * (i % 2)) for i, x in enumerate(range(-54, 62, 4))]
T1 = ['#a35a36', '#8e4a30', '#b86c40', '#7a3d30', '#c07c4c']; T2 = ['#9a6458', '#8a5650', '#a8705e', '#7d4e50', '#b07c68']  # plus loin, plus pâle
for v, x, y, rz, k, c in ((0, -27, 34, 10, 1.15, T1), (2, -13, 38, 0, .95, T1), (1, 3, 41, -8, 1.25, T1), (0, 24, 37, 40, 1.0, T1), (2, 36, 30, 70, .85, T1), (1, -48, 48, 0, 1.6, T2), (0, 12, 66, 0, 2.0, T2), (1, 48, 58, 20, 1.9, T2), (2, -30, 68, 0, 2.1, T2), (2, -4, 24, 30, .33, T1), (2, 17.5, 23, 100, .28, T1)):
    pose(lambda: butte(v, k, c), (x, y, sol(x, y)), rz)
C = [pose(cactus, (-6.6, 10.6, 0), -4, 1., 0), pose(cactus, (-19, 11, 0), 20, 1.05, 1), pose(cactus, (14.6, 8.2, 0), -30, 1., 2)]
for k, x, y, rz, s in ((1, 11.5, 14, 60, 1.), (1, 3.8, 20, 200, 1.1), (2, -12.5, 8.4, 0, 1.1), (2, -20.5, -5.5, 50, 1.2), (1, -29, 20, 90, 1.2), (1, 21, 15, 10, 1.15), (0, 28, 21, 0, 1.2), (1, -16, 25, 140, 1.2), (2, 6, 13.5, 90, .8), (2, 3.5, -8.2, 0, .9), (1, -24, -4.6, -40, .9), (2, 21.5, 5.6, 0, 1.)): copie(C[k], (x, y, 0), rz, s)
Ro = [pose(rocher, (90 + i * 5, -30, 0), 0, 1., i) for i in range(3)]
for i in range(150):
    x, y = q.uniform(-32, 32), q.uniform(-20, 27)
    if abs(y) < 3.6 or 4 < y < 10 and i % 3: continue
    copie(Ro[0 if q.random() < .75 else 1 if q.random() < .7 else 2], (x, y, sol(x, y)), q.uniform(0, 360), q.uniform(.25, 1.))
for x, y, s, i in ((-9.5, -8.6, 1.1, 2), (15.5, -5.8, 1.15, 2), (-2.5, -9.5, .8, 1)): copie(Ro[i], (x, y, sol(x, y)), x * 40, s)
P0 = pose(poteau, (-40, 13, 0), 3); PX = [-27, -14.4, -1.8, 10.8, 23.4, 36]; [copie(P0, (x, 13, sol(x, 13)), q.uniform(-5, 5)) for x in PX]
for a, b_ in zip(PX, PX[1:]):
    for y in (-.75, .75): tube([(a, 13 + y, sol(a, 13) + 5.4), ((a + b_) / 2, 13 + y, 4.5), (b_, 13 + y, sol(b_, 13) + 5.4)], .018, mat('#2a2228', .8), res=2)
pose(vautour, (-1.8, 13, sol(-1.8, 13) + 5.27), 20, 1.35); pose(crane_vache, (-5.3, -6.6, sol(-5.3, -6.6)), 25, 1.15)
for x, y, s in ((8.6, -7.4, 1.1), (-17, 6.6, 1.)): pose(virevoltant, (x, y, sol(x, y)), x * 20, s)
# ---------------------------------------------------------------- le train
XL, XT, XP, XV = 9.0, 4.1, -1.8, -10.4
L_ = pose(locomotive, (XL, 0, 0)); pose(tender, (XT, 0, 0)); pose(wagon_plat, (XP, 0, 0)); Vo = pose(voiture, (XV, 0, 0))
for i, n in enumerate(('lanterne_1', 'lanterne_2', 'lanterne_3')): Vo[n].rotation_euler[1] = rad(-13 + 4 * i)
Z = SOL + .02
pose(coffre_fort, (XV + 3.0, 1.25, Z), -10); pose(banquette, (XV - 2.75, 1.65, Z), 0); pose(banquette, (XV - .55, 1.68, Z), 4)
pose(tonneaux, (XP - 2.2, 1.35, Z), -8, .92); pose(dynamite, (XP + 2.6, 1.55, Z), 12); pose(sacs_or, (XP + .6, 1.45, Z), 0, .95); pose(caisse, (XP + 2.75, -1.75, Z), 18, .95); pose(echelle, (XV - 4.62, -1.35, .75), -90)
# vapeur : elle part de la cheminée, vers l'arrière et loin de la caméra
CH = (XL + 1.85, 0, 5.75); cs = ['#c9a08c', '#a98a88', '#8f7a84', '#7c6c7c', '#6c6074']
for i in range(17):
    u = i / 16; x = CH[0] - .25 - 17.5 * u ** 1.25; y = .1 + 6.4 * u ** 1.3 + .5 * sin(i * 1.9); z = CH[2] + .35 + 3.1 * u ** .6 + .35 * sin(i * 2.7); pose(volute, (x, y, z), i * 67, .5 + 1.35 * u ** .75, i % 4, cs[min(4, int(u * 5.2))])
sable = mat('#c08a62', 1., wear=.2, scale=2., bump=.35)
for i in range(30): # poussière au ras de la voie
    x = XL + 3.2 - 25 * q.random() ** .9; s_ = q.choice([-1, 1]); y = s_ * q.uniform(1.9, 2.9); s = q.uniform(.1, .3); [sph((x + q.uniform(-.4, .4), y + q.uniform(-.2, .2), -.18 + s * q.uniform(.2, .9)), (s * q.uniform(.7, 1.2),) * 3, sable, seg=12, wob=.05) for _ in range(3)]
# ---------------------------------------------------------------- tout le monde à bord
def anneau_(x, y, z, c): torus((x, y, z + .05), .62, .024, mat(c, emit=1.5))
def heros(f, x, y, z, yaw, c, expr='neutre', pitch=-13):
    r = f((x, y, z), yaw, G); r.head.rotation_euler[0] += rad(pitch); anneau_(x, y, z, c)
    for k in FC.EXPR:
        for o in enfants(r['visage_' + k]): o.hide_render = k != expr
    plight((x - .3, y - 1.1, z + 2.3), '#ffe2c0', 14, .4); return r
TOIT = SOL + 2.72 + .62
heros(guerrier, XP - .1, -1.3, Z, 52, '#ff4a3a', 'attaque')
heros(mage, XP - 2.35, -.75, Z, 38, '#a05cff', 'attaque')
heros(clerc, XV + 1.0, -1.25, Z, 40, '#ffd24a', 'peur')
heros(archer, XV - 2.7, .1, TOIT, 62, '#7dff5a', 'content')
if 'boites' in sys.argv: B = None
else: import bandits as B
if B:
    b_ = lambda x, y, z, yaw, var, pose_, **k: B.bandit((x, y, z), yaw, G, var, pose_, **k)
    b_(XV + 2.6, .55, TOIT, -62, 'revolver', 'vise', tir=True); b_(XP + 1.95, -.2, Z, -58, 'fusil', B.PIED[0]); b_(XV + 3.0, -1.2, Z, -40, 'dynamite', B.PIED[1]) if hasattr(B, 'PIED') else None
    for x, y, robe, var, ph, ps in ((-3.6, 7.0, 'bai', 'revolver', .1, 'selle_cote'), (2.9, 6.2, 'creme', 'fusil', .45, 'selle_vise'), (8.2, 8.4, 'noir', 'dynamite', .75, 'selle_lance')): B.monte((x, y, sol(x, y)), 90 + q.uniform(-6, 6), G, robe, var, ph, ps, sable=sable)
# ---------------------------------------------------------------- pâte à modeler : le grain des doigts sur toutes les matières
for m in D.materials:
    if not m.use_nodes or m.name == 'sable': continue
    N, L = m.node_tree.nodes, m.node_tree.links; b = N.get('Principled BSDF')
    if not b or b.inputs['Emission Strength'].default_value: continue
    g = N.new('ShaderNodeTexCoord'); a = N.new('ShaderNodeTexNoise'); a.inputs['Scale'].default_value = 7.5; a.inputs['Detail'].default_value = 3.5; a.inputs['Distortion'].default_value = .8
    bp = N.new('ShaderNodeBump'); bp.inputs['Strength'].default_value = .42; bp.inputs['Distance'].default_value = .035; L.new(g.outputs['Object'], a.inputs['Vector']); L.new(a.outputs['Fac'], bp.inputs['Height'])
    n = b.inputs['Normal']; [(L.new(l.from_socket, bp.inputs['Normal'])) for l in list(n.links)]; L.new(bp.outputs[0], n)
# ---------------------------------------------------------------- lumière : fin du jour, soleil bas, ciel froid
def soleil(d, c, e, ang):
    l = D.lights.new('s', 'SUN'); l.color = lin(c); l.energy = e; l.angle = rad(ang); o = D.objects.new('s', l); bpy.context.scene.collection.objects.link(o); o.rotation_euler = Vector(d).to_track_quat('Z', 'Y').to_euler()
soleil((-.78, -.42, .5), '#ffb27a', 2.5, 3); soleil((.45, .8, .55), '#6f8cff', 1.1, 12)
bpy.context.view_layer.update(); f = L_['head'].matrix_world.translation; plight((f.x + 1.6, f.y - .9, f.z - .6), '#ffb860', 60, .3); plight((f.x + 1.4, 0, 4.3), '#ffdc9a', 90, .15)
s_ = D.lights.new('phare', 'SPOT'); s_.color = lin('#ffd893'); s_.energy = 2600; s_.spot_size = rad(46); s_.spot_blend = .7; s_.shadow_soft_size = .2; o = D.objects.new('phare', s_); bpy.context.scene.collection.objects.link(o); o.location = (f.x + .7, 0, 4.25); o.rotation_euler = Vector((-1, .05, .28)).to_track_quat('Z', 'Y').to_euler()
VUES = {'affiche': ((13.5, -23.5, 16.2), (-1.4, .9, 1.7), 47), 'jeu': ((-1.5, -15.5, 24.5), (-1.5, .6, 1.3), 50), 'tete': ((19.5, -9.5, 5.6), (7.5, .4, 2.5), 40), 'wagons': ((0, -14.5, 11.5), (-5.6, .3, 2.3), 48), 'rasante': ((19, -15, 3.4), (0, 3, 4.4), 52)}
cam = camera(*VUES[vue][:2], fov=VUES[vue][2]); cam.data.clip_end = 400; H = w * 9 // 16
render(out, w, H, spp, amb='#5a5a9a', ambs=.42, expo=.15, glare=False)
# brume : une passe de distance, mélangée après coup
s = bpy.context.scene; m = D.materials.new('dist'); m.use_nodes = True; N, L = m.node_tree.nodes, m.node_tree.links; N.clear(); c = N.new('ShaderNodeCameraData'); d = N.new('ShaderNodeMath'); d.operation = 'DIVIDE'; d.inputs[1].default_value = 130; e = N.new('ShaderNodeEmission'); o = N.new('ShaderNodeOutputMaterial'); L.new(c.outputs['View Distance'], d.inputs[0]); L.new(d.outputs[0], e.inputs[0]); L.new(e.outputs[0], o.inputs[0])
bpy.context.view_layer.material_override = m; s.cycles.samples = 6; s.cycles.use_denoising = False; s.cycles.max_bounces = 0; s.view_settings.view_transform = 'Raw'; s.view_settings.exposure = 0; s.world.node_tree.nodes['Background'].inputs[0].default_value = (1, 1, 1, 1); s.world.node_tree.nodes['Background'].inputs[1].default_value = 1; s.render.filepath = out[:-4] + '_z.png'; bpy.ops.render.render(write_still=True)
from PIL import Image
im = np.asarray(Image.open(out).convert('RGB'), np.float32) / 255; z = np.asarray(Image.open(out[:-4] + '_z.png').convert('RGB'), np.float32)[..., 0] / 255 * 130
d0 = {'jeu': 34, 'tete': 24}.get(vue, 36); k = (1 - np.exp(-np.clip(z - d0, 0, None) / 48))[..., None] * .8; yy = np.linspace(0, 1, H)[:, None, None]
brume = np.array([.56, .33, .33]) * (1 - yy) + np.array([.5, .3, .26]) * yy; im = im * (1 - k) + brume * k
xx = np.linspace(-1, 1, w)[None, :, None]; vg = 1 - .34 * np.clip((xx ** 2 * .8 + (yy * 2 - 1) ** 2 * .7) - .35, 0, 1); im = np.clip(im * vg, 0, 1)
Image.fromarray((im * 255 + .5).astype(np.uint8)).save(out); os.remove(out[:-4] + '_z.png'); bloom(out)
