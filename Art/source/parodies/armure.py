import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from base import *
D = os.environ.get('SORTIE', '/tmp/parodies') + '/'; os.makedirs(D, exist_ok=True)
Q = float(os.environ.get('Q', '1')); N = int(os.environ.get('N', '40'))
S = neuf()
W = H = int(1000 * Q)
# ciel de studio : bandes claires et noires, pour que le chrome ait quelque chose a refleter
n, l = S.world.node_tree.nodes, S.world.node_tree.links; tc = n.new('ShaderNodeTexCoord'); wv = n.new('ShaderNodeTexWave'); wv.inputs['Scale'].default_value = .55; wv.inputs['Distortion'].default_value = 5; wv.inputs['Detail'].default_value = 1; r = n.new('ShaderNodeValToRGB'); r.color_ramp.elements[0].position = .36; r.color_ramp.elements[1].position = .6; r.color_ramp.elements[0].color = (.015, .015, .015, 1); r.color_ramp.elements[1].color = (1, 1, 1, 1)
l.new(tc.outputs['Generated'], wv.inputs[0]); l.new(wv.outputs[1], r.inputs[0]); l.new(r.outputs[0], n['Background'].inputs[0]); n['Background'].inputs[1].default_value = 1.2
d = charge('armure', 'neutre', cache=('arme', 'bras_g', 'bras_d', 'jambe_g', 'jambe_d'))
chrome, noir, blanc = mat('#d8d8d8', .13, metal=1.), mat('#5a5a5a', .18, metal=.9), mat('#e8e8e8', .2, metal=.85)
def peins(o, m, garde_lueur=False):
    for i in range(len(o.data.materials)): o.data.materials[i] = m
# le casque devient chrome ; l'interieur sombre et les yeux gardent leur matiere
m = argile().copy(); m.name = 'casque'; n, l = m.node_tree.nodes, m.node_tree.links; b = n['Principled BSDF']; a = next(q for q in n if q.type == 'VERTEX_COLOR'); bw = n.new('ShaderNodeRGBToBW'); l.new(a.outputs['Color'], bw.inputs[0]); gt = n.new('ShaderNodeMath'); gt.operation = 'GREATER_THAN'; gt.inputs[1].default_value = .06; l.new(bw.outputs[0], gt.inputs[0])
l.new(gt.outputs[0], b.inputs['Metallic']); b.inputs['Roughness'].default_value = .12
peins(d['tete'], m)
for o in d['tete'].children_recursive:
    if o.name.startswith('visage_neutre'): print('VIS', o.name)
peins(d['corps'], noir)
camera((0, -6, 1.66), (0, 0, 1.66), 138)
# epaules de veston
for s in (-1, 1): boule((s * .56, .05, 1.0), (.44, .36, .33), noir, (0, s * 18, 0), perso=True)
boule((0, .02, .8), (.72, .52, .62), noir, perso=True)
sur = devant([d['corps']] + [o for o in S.objects if o.name.startswith('boule')])
drape(((-.3, 1.27), (.3, 1.27), (.1, .55), (-.1, .55)), sur, blanc, .02, perso=True)
for s in (-1, 1):
    drape(((s * .30, 1.30), (s * .47, 1.17), (s * .2, .5), (s * .06, .5)), sur, noir, .05, epais=.03, perso=True)   # revers
    drape(((s * .47, 1.17), (s * .56, 1.02), (s * .36, .94), (s * .36, 1.02)), sur, noir, .055, epais=.03, perso=True)
    drape(((s * .02, 1.27), (s * .31, 1.38), (s * .33, 1.2), (s * .17, 1.06)), sur, blanc, .09, epais=.03, perso=True)   # col
drape(((-.08, 1.24), (.08, 1.24), (.055, 1.1), (-.055, 1.1)), sur, noir, .11, epais=.05, perso=True)
drape(((-.05, 1.1), (.05, 1.1), (.1, .5), (-.1, .5)), sur, noir, .07, epais=.04, perso=True)
drape(((.52, .86), (.68, .9), (.68, .82), (.52, .78)), sur, blanc, .05, epais=.02, perso=True)
# les cheveux gomines, raie sur le cote
import math
from mathutils.bvhtree import BVHTree
bpy.context.view_layer.update(); bm = bmesh.new(); bm.from_mesh(d['tete'].data); bm.transform(d['tete'].matrix_world); T = BVHTree.FromBMesh(bm)
for i in range(17):
    s_ = (i / 16 - .5) * 2; pt = []
    for q in range(9):
        u = q / 8; x = s_ * .33 + .10 * u * (1 if i > 4 else -1); h = T.ray_cast(Vector((x, -.30 + .6 * u, 5)), Vector((0, 0, -1)))[0]
        if h: pt.append((x, h.y, h.z + .03 + .05 * math.sin(math.pi * u) * (1 - s_ * s_)))
    if len(pt) > 3: tube(pt, .042, mat('#0c0c0c', .15), perso=True)
boite((0, 5, 1.6), (12, .1, 12), mat('#3b3635', .9), biseau=0)
lampe((-2.2, -4, 3), (0, 0, 1.5), 160, .8); lampe((2.4, -4, 2.4), (0, 0, 1.5), 130, .6)
rend(D + '3b.png', W, H, N)
import numpy as np
from PIL import Image
from scipy.ndimage import gaussian_filter, maximum_filter
a = np.asarray(Image.open(D + '3b.png').convert('RGB')).astype('f4') / 255; g = a @ [.3, .6, .1]; g = np.clip((g - .05) / .68, 0, 1)
e = gaussian_filter(np.clip(g - .72, 0, 1), W / 160); g2 = np.clip(g + 1.6 * e, 0, 1.3)
m = gaussian_filter(g, W / 250); pic = (m == maximum_filter(m, int(W * .055))) & (m > .82); yy, xx = np.mgrid[:H, :W]; rg = np.random.default_rng(3)   # eclats en etoile
for y, x in np.argwhere(pic):
    t = W * rg.uniform(.012, .034); dx, dy = abs(xx - x) / t, abs(yy - y) / t; g2 = g2 + 1.1 * np.exp(-dx * 1.6 - dy * 16) + 1.1 * np.exp(-dy * 1.6 - dx * 16) + .6 * np.exp(-(dx ** 2 + dy ** 2) * 14)
g2 = np.clip(g2, 0, 1); k = np.array([[0, .02, .015, .025], [.45, .36, .32, .34], [.8, .9, .74, .88], [1, 1, .95, 1]]); im = np.stack([np.interp(g2, k[:, 0], k[:, i]) for i in (1, 2, 3)], -1)
b = round(W * .105); c = im[:, b:-b]; z = c.shape[1]   # les bords repetent l'image agrandie
gros = np.asarray(Image.fromarray((im * 255).astype('u1')).resize((W * 2, H * 2), Image.LANCZOS)) / 255.
im[:, :b] = gros[H // 2 - H // 8:H // 2 - H // 8 + H, W * 2 - b - W // 3:W * 2 - W // 3] * .92; im[:, -b:] = gros[H // 2 - H // 8:H // 2 - H // 8 + H, W // 3:W // 3 + b] * .92
Image.fromarray((im * 255).astype('u1')).save(D + 'armure.png')
