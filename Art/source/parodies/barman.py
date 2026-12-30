import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from base import *
D = os.environ.get('SORTIE', '/tmp/parodies') + '/'; os.makedirs(D, exist_ok=True)
Q = float(os.environ.get('Q', '1')); N = int(os.environ.get('N', '40'))
S = neuf(); fond((.55, .62, .62), .7)
W, H = int(900 * Q), int(1200 * Q)
R = (0, 6, 0)
d = charge('citoyen_barman', 'peur', cache=('arme',), pose={'tete': (4, 9, 0)}, rz=16)
raye = motif('raye', '#232f45', [('X', .15, .022, 0, '#c79a62'), ('X', .15, .012, .28, '#8fa3bb')])
for k in ('corps', 'bras_g', 'bras_d'):
    for i in range(len(d[k].data.materials)): d[k].data.materials[i] = raye
camera((.12, -3.3, 1.7), (.06, 0, 1.75), 49)
# le chapeau
import math
t = d['tete']; bpy.context.view_layer.update()
pr = [(.56, -.02), (.58, .02), (.57, .06)] + [(.555 * (1 - s) + .05 * s, 0.06 + 1.18 * s) for s in [i / 24 for i in range(25)]] + [(.03, 1.27), (.0, 1.28)]
h = tour(pr, mat('#d41420', .95), perso=True, sub=1)
h.rotation_euler = (math.radians(-13), math.radians(-9), 0); h.location = (.06, .06, 1.46)
ca = d['visage_peur'].data.color_attributes['Color'].data   # le blanc des yeux devient rouge
for c in ca:
    if min(c.color[:3]) > .5: c.color = (.72, .008, .01, 0)
BARBE = mat('#2b2226', .9)
import random; random.seed(2)
for i in range(420):
    a = math.radians(random.uniform(-8, 188)); k = random.uniform(.72, 1.04); p, n, o = pixel(.47 + .195 * k * math.cos(a), .755 + .118 * k * math.sin(a), 900, 1200)
    if p and o.name.startswith('tete'): boule(p, random.uniform(.028, .05), BARBE, seg=12, perso=True)
# la voiture
gris, fonce, noir = mat('#7d8583', .9), mat('#4d5557', .9), mat('#22282c', .8)
dehors = bpy.data.images.new('d', 8, 8)
nappe(lambda u, v: Vector(((u - .5) * 6, 4, 3.0 - 3.2 * v)), image_mat(D + 'foret.png', .6), 1, 1)
boite((0, 2.35, 2.92), (6, 3.4, .5), gris, biseau=.2, rot=(-7, 0, 0))          # plafond
boite((0, 1.55, 2.5), (6, .3, .3), fonce, biseau=.06)
boite((0, 1.5, .62), (6, .3, 1.15), noir, biseau=.08)                              # portiere
boite((0, 1.34, 1.17), (6, .22, .1), gris, biseau=.04)
boite((-1.0, 1.3, .98), (.75, .1, .07), fonce, biseau=.03)
boite((1.62, 1.4, 1.75), (.2, .2, 1.7), fonce, biseau=.06, rot=(0, -28, 0))      # montant
tube([(.32, 1.15, 2.42), (.34, .95, 2.24), (.62, .93, 2.2), (.9, .95, 2.24), (.92, 1.15, 2.42)], .045, gris)   # poignee
boite((1.02, .55, 2.36), (1.0, .7, .07), gris, biseau=.03, rot=(-20, 0, 0))      # pare-soleil
boite((.98, .42, 2.26), (.34, .26, .02), mat('#e8c93a'), biseau=.004, rot=(-20, 0, 0))
boite((.98, .36, 2.235), (.34, .13, .02), mat('#f2efe4'), biseau=.004, rot=(-20, 0, 0))
boite((1.5, .5, .85), (.75, .4, 1.0), gris, biseau=.18)                              # sieges
boite((-1.55, .5, .6), (.75, .4, .9), gris, biseau=.18)
lampe((1.6, -3, 2.6), (0, 0, 1.4), 130, 1.2, '#fff4e4'); lampe((-3, 2.5, 2.2), (0, 0, 1.4), 90, 1.5, '#e6f3ff')
rend(D + 'barman.png', W, H, N)
