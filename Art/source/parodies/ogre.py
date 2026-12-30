import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from base import *
D = os.environ.get('SORTIE', '/tmp/parodies') + '/'; os.makedirs(D, exist_ok=True)
Q = float(os.environ.get('Q', '1')); N = int(os.environ.get('N', '40'))
import math, random
S = neuf(); fond((.5, .62, .8), .75)
W, H = int(1000 * Q), int(1087 * Q)
E = D
d = charge('ogre', 'content', cache=('arme', 'jambe_g', 'jambe_d'), pose={'bras_g': (0, -12, 0), 'bras_d': (0, 12, 0)})
d['corps'].scale.x *= 1.6; d['corps'].scale.y *= 1.15; d['tete'].scale.x /= 1.6
chemise = motif('carreaux', '#4a4fae', [('X', .085, .014, 0, '#c9c4e6'), ('Z', .11, .016, 0, '#c9c4e6'), ('X', .085, .02, .5, '#343a8c')])
for k in ('corps', 'bras_g', 'bras_d'):
    for i in range(len(d[k].data.materials)): d[k].data.materials[i] = chemise
camera((0, -9.5, 3.6), (0, 0, 1.12), 52)
sur = devant([d['corps']])
b = mat('#454aa6', .8); bl = mat('#f4efe2', .4)
drape(((-.09, 2.36), (.09, 2.36), (.09, .7), (-.09, .7)), sur, b, .03, epais=.03, perso=True)
for z in (2.2, 1.85, 1.45, 1.05): p = sur(0, z, .07); boule(p, (.06, .03, .06), bl, perso=True)
for s in (-1, 1): drape(((s * .03, 2.36), (s * .5, 2.5), (s * .52, 2.3), (s * .3, 2.12)), sur, b, .08, epais=.05, perso=True)
drape(((.6, 2.08), (.94, 2.08), (.94, 1.67), (.6, 1.67)), sur, image_mat(E + 'ecusson.png'), .05, epais=.03, perso=True)
# lunettes
bpy.context.view_layer.update(); f = d['tete'].matrix_world.translation
GZ = 2.7
met = mat('#c9ced6', .3)
for s in (-1, 1):
    o = [(s * (.2 + .15 * math.copysign(abs(math.cos(a)) ** .5, math.cos(a))), -1.12, GZ + .11 * math.copysign(abs(math.sin(a)) ** .5, math.sin(a))) for a in [2 * math.pi * i / 24 for i in range(25)]]
    tube(o, .018, met, perso=True); tube([(s * .35, -1.12, GZ + .03), (s * .5, -.8, GZ + .05), (s * .52, -.4, GZ + .03)], .016, met, perso=True)
tube([(-.05, -1.12, GZ + .02), (0, -1.14, GZ + .05), (.05, -1.12, GZ + .02)], .016, met, perso=True)
# la rose des vents derriere la tete
bz = mat('#7fa6bd', .7)
tour([(.95, -.03), (.95, .03), (.8, .03), (.8, -.03), (.95, -.03)], bz, (0, .7, 2.8), rot=(90, 0, 0))
for i in range(8):
    a = i * math.pi / 4; r = 1.25 if i % 2 == 0 else .85; c = lambda t, q: (q * math.cos(a) - t * math.sin(a), .72, 2.8 + q * math.sin(a) + t * math.cos(a))
    maille('pointe', [c(-.12, .3), c(.12, .3), c(0, r), (0, .6, 2.8)], [(0, 1, 2), (0, 1, 3), (1, 2, 3), (0, 2, 3)], mat('#a9c9d8'), lisse=False)
nappe(lambda u, v: Vector(((u - .5) * 19, 14, 7.6 - 11 * v)), image_mat(E + 'ciel.png', .8), 1, 1)
random.seed(1)
for i in range(60): boule((-3.6 + random.uniform(-.9, .7), 5 + random.uniform(-.4, .4), random.uniform(-1, 2.0)), random.uniform(.2, .4), mat(random.choice(['#4f7a35', '#62913f', '#3d6630'])), seg=16)
# table et plateau
Z = .55; YP = -3.6
tour([(0, 0), (3.3, 0), (3.35, .05), (3.3, .1), (0, .1)], mat('#e2481c', .5), (0, YP + .5, Z - .1), seg=96)
v = mat('#b48ad0', .45); L, P = 1.42, 1.5
def bord(t, g):
    a = 2 * math.pi * t; c, s = math.cos(a), math.sin(a); return (L + g) * math.copysign(abs(c) ** .3, c), (P * .62 + g) * math.copysign(abs(s) ** .3, s)
def plateau(u, w):
    pr = [(-3, .02), (-.12, .02), (0, .05), (.07, .16), (.12, .17), (.13, .14)]; k = w * 5; i = min(4, int(k)); g = pr[i][0] + (pr[i + 1][0] - pr[i][0]) * (k - i); z = pr[i][1] + (pr[i + 1][1] - pr[i][1]) * (k - i)
    x, y = bord(u, max(g, -.93)); 
    if g < -.12: q = (g + 3) / 2.88; x0, y0 = bord(u, -.12); x, y = x0 * q, y0 * q
    return Vector((x + .3, YP - .35 + y, Z + z))
nappe(plateau, v, 96, 30)
def etiquette(img, x, y, z0, z1, r0, r1, ouv, vers=0, e=.012):
    a0 = math.radians(-90 + vers); o = math.radians(ouv)
    return nappe(lambda u, w: Vector((x + (r1 + (r0 - r1) * w + e) * math.cos(a0 + (u - .5) * o), y + (r1 + (r0 - r1) * w + e) * math.sin(a0 + (u - .5) * o), z1 + (z0 - z1) * w)), image_mat(E + img), 32, 8)
# gobelet de cola
x, y = -1.6, YP - .3
tour([(0, 0), (.33, 0), (.45, 1.25), (.49, 1.27), (.49, 1.33), (.43, 1.33), (.42, 1.15), (0, 1.15)], mat('#c01c4c', .4), (x, y, Z)); tour([(.45, 1.25), (.5, 1.27), (.5, 1.34), (.43, 1.34), (.42, 1.2)], mat('#f7f0ea', .4), (x, y, Z))
etiquette('cola.png', x, y, Z + .04, Z + 1.22, .334, .447, 150, 12)
tour([(0, 1.24), (.42, 1.24)], mat('#5a1f1c', .15), (x, y, Z))
for i in range(16): a = random.uniform(0, 6.28); r = random.uniform(0, .32); boite((x + r * math.cos(a), y + r * math.sin(a), Z + 1.25), (.13, .13, .13), mat(random.choice(['#a8624e', '#d9a690', '#7c342c']), .15), biseau=.02, rot=[random.uniform(0, 90) for _ in range(3)])
tube([(x + .2, y, Z + .9), (x + .28, y, Z + 1.4), (x + .42, y, Z + 1.95)], .045, mat('#e0262a', .3))
# gobelet d'eau
x, y = 1.36, YP + .3
tour([(0, 0), (.25, 0), (.36, 1.12), (.39, 1.14), (.38, 1.19), (.34, 1.18), (.31, .8), (0, .8)], mat('#f7f3e8', .5), (x, y, Z + .02)); etiquette('eau.png', x, y, Z + .35, Z + 1.1, .292, .359, 130, -6)
# boite du filet
x, y = .12, YP + .25
def bt(z0, z1, a0, a1, m): 
    q = [(x + sx * a, y + sy * a * .8, z) for z, a in ((z0, a0), (z1, a1)) for sx, sy in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
    return maille('b', q, [(0, 1, 2, 3), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)], m, biseau=.05)
bt(Z + .03, Z + .3, .36, .47, mat('#e87a48', .4)); bt(Z + .3, Z + .62, .47, .36, mat('#f08a54', .4))
nappe(lambda u, w: Vector((x + (u - .5) * (.62 + .18 * w), y - .8 * (.36 + .11 * w) - .012 - .0, Z + .6 - .27 * w)), image_mat(E + 'filet.png'), 4, 4)
# burger emballe
x, y, r = -.36, YP - .72, .64
o = boule((x, y, Z + .28), (r, r * .9, .38), mat('#f6f2ea', .6), seg=48)
for ve in o.data.vertices: a = math.atan2(ve.co.y, ve.co.x); k = 1 + .025 * math.sin(a * 11) * abs(ve.co.z) + .03 * math.sin(a * 5 + 1); ve.co.x *= k; ve.co.y *= k
inc = math.radians(38)
def surb(u, w):
    p, q = (u - .5) * .92, (.5 - w) * .74; t = (p * p + q * q) ; return Vector((x + p, y - .16 + q * math.cos(inc) - .0, Z + .28 + .0)) 
from mathutils.bvhtree import BVHTree
bpy.context.view_layer.update(); bm = bmesh.new(); bm.from_mesh(o.data); bm.transform(o.matrix_world); T = BVHTree.FromBMesh(bm); cam = S.camera.location
def colle(u, w):
    p = Vector((x + (u - .5) * .86, y - .2, Z + .4)) + Vector((0, math.cos(inc), math.sin(inc))) * ((.5 - w) * .62); h = T.ray_cast(cam, (p - cam).normalized()); return h[0] - (p - cam).normalized() * .012 if h[0] else p
nappe(colle, image_mat(E + 'burger.png'), 32, 32)
# frites
x, y = 1.0, YP - .74
nappe(lambda u, w: Vector((x + (u - .5) * (.92 - .2 * w), y - .22 - .1 * math.cos((u - .5) * 2.6) + .12 * w * 0, Z + .56 - .52 * w + .07 * math.cos((u - .5) * 3.1) * (1 - w) * -1)), image_mat(E + 'frites.png'), 24, 12, epais=.03)
boite((x, y + .02, Z + .25), (.74, .3, .46), mat('#b81f5e'), biseau=.05)
jaune = [mat(c, .5) for c in ('#e8a532', '#f2bd4a', '#d98f26')]
for i in range(62):
    a = random.uniform(-1, 1); px = x + a * .42; pz = Z + random.uniform(.5, .98 - .25 * abs(a)); t = random.uniform(-1.2, 1.2); lg = .15; py = y + random.uniform(-.14, .22)
    tube([(px + (q / 6 - .5) * 2 * lg * math.cos(t) - .022 * (-1) ** q * math.sin(t), py, pz + (q / 6 - .5) * 2 * lg * math.sin(t) + .022 * (-1) ** q * math.cos(t)) for q in range(7)], .045, random.choice(jaune))
# gomme
boite((-1.3, YP - 1.3, Z + .06), (.62, .2, .1), mat('#f4f2ea'), biseau=.02, rot=(0, 0, 33))
q = math.radians(33); nappe(lambda u, w: Vector((-1.3 + (u - .5) * .6 * math.cos(q) - (.5 - w) * .19 * math.sin(q), YP - 1.3 + (u - .5) * .6 * math.sin(q) + (.5 - w) * .19 * math.cos(q), Z + .122)), image_mat(E + 'gomme.png'), 4, 4)
# les cameras
cr, no, ve = mat('#c9c6be', .5), mat('#24262a', .25), mat('#5f86a8', .1)
for (cx, cy, cz, k, r) in ((2.3, -1.2, 3.1, .8, 0), (2.2, -1.2, 2.05, 1.25, -4), (2.4, -1.4, 1.2, 1.2, 6)):
    M = Matrix.Translation((cx, cy, cz)) @ Matrix.Rotation(math.radians(-32), 4, 'Z') @ Matrix.Rotation(math.radians(r), 4, 'Y') @ Matrix.Scale(k, 4)
    A = [boite((.12, .1, 0), (.42, .7, .36), cr, biseau=.05), tour([(0, 0), (.15, 0), (.15, .2), (.19, .22), (.19, .4), (.15, .4), (.13, .34), (0, .34)], no, (.06, -.24, 0), rot=(90, 0, 0)), boule((.06, -.58, 0), (.12, .05, .12), ve), boite((.0, -.22, .22), (.05, .05, .05), mat('#e0262a', .4, 1.), biseau=.01)]
    bpy.context.view_layer.update()
    for a in A: a.matrix_world = M @ a.matrix_world
tube([(2.6, -.9, 0), (2.6, -.9, 4)], .07, mat('#8d8f92'))
lampe((-3.5, -8, 7), (0, -1, 1.5), 900, 2, '#fff3e0'); lampe((4, -7, 4), (0, -1, 1.5), 250, 2)
rend(D + 'ogre.png', W, H, N)
