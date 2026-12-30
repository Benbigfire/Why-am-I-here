import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from base import *
import math, random
D = os.environ.get("SORTIE", "/tmp/parodies") + "/"; os.makedirs(D, exist_ok=True)
Q = float(os.environ.get("Q", "1")); N = int(os.environ.get("N", "40"))
S = neuf(); fond((.75, .6, .5), .38)
W, H = int(900 * Q), int(1200 * Q)
d = charge('ogre', 'neutre', cache=('arme', 'jambe_g', 'jambe_d'), pose={'tete': (-2, 10, 14), 'bras_g': (0, 10, 0), 'bras_d': (0, -8, 0)})
camera((.35, -5.4, 1.55), (.26, 0, 2.3), 66, 9)
nappe(lambda u, v: Vector(((u - .5) * 14, 7, 9.5 - 14 * v)), image_mat(D + 'feuillage.png', .22), 1, 1)
# le soleil passe entre les feuilles : un carton troue devant la lampe
soleil = lampe((-5, -6.5, 8.5), (.2, 0, 2.0), 8, .01, '#ffc486', 'SUN'); random.seed(21)
dr = (Vector((.2, 0, 2.0)) - soleil.location).normalized(); c0 = Vector((.2, 0, 2.0)) - dr * 3.4; ux = dr.cross(Vector((0, 0, 1))).normalized(); uy = ux.cross(dr)
for i in range(24):
    x, y = random.uniform(-1.7, 1.9), random.uniform(-1.7, 1.5); a = random.uniform(0, 3.14); l, g = random.uniform(.3, .6), random.uniform(.13, .26)
    f = maille('feuille', [tuple(c0 + ux * (x + l * math.cos(t) * math.cos(a) - g * math.sin(t) * math.sin(a)) + uy * (y + l * math.cos(t) * math.sin(a) + g * math.sin(t) * math.cos(a))) for t in [k * math.pi / 8 for k in range(16)]], [tuple(range(16))], mat('#3a4a20')); f.visible_camera = False
lampe((3.5, 3, 3.5), (.5, 0, 2.2), 130, 1, '#ffe2b8')
rend(D + 'ogre_soleil.png', W, H, N)
import numpy as np
from PIL import Image
a = np.asarray(Image.open(D + 'ogre_soleil.png')).astype('f4') / 255; g = a.mean(-1, keepdims=True); a = np.clip((a * [1.13, .96, .80] - .5) * 1.08 + .5, 0, 1); Image.fromarray((a * 255).astype('u1')).save(D + 'ogre_soleil.png')   # tirage chaud
