import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from base import *
D = os.environ.get('SORTIE', '/tmp/parodies') + '/'; os.makedirs(D, exist_ok=True)
Q = float(os.environ.get('Q', '1')); N = int(os.environ.get('N', '40'))
S = neuf(); fond((.012, .016, .03), 1.)
W, H = int(900 * Q), int(1200 * Q)
d = charge('dragon', 'neutre', pose={'tete': (23, 0, 0), 'cou': (4, 0, 0), 'aile_g': (0, 14, 0), 'aile_d': (0, -14, 0)}, cache=('jambe_avg', 'jambe_avd', 'jambe_arg', 'jambe_ard'))
d['corps'].scale.x *= 1.5; d['cou'].scale.x /= 1.25
camera((.1, -5.75, 2.75), (.0, -1.6, 3.72), 25, 3)
lampe((.5, -6.3, 3.3), (0, -1.6, 3.7), 260, .25, '#fff2e2')
boite((0, 3.2, 3), (30, .5, 30), mat('#16323a', .9), biseau=0)
boite((-.3, 1.2, 4.9), (5.2, 1.1, 3.2), mat('#1d4650', .9), biseau=.5, rot=(0, 4, 0))
charge('tas_d_or', ou=(3.3, .3, 4.6), ech=1.0, perso=False)
JV, JR, JL = .465, .185, .30
paup = mat('#8f2a26', .6)
for u, v, k in ((.295, .335, .17), (.68, .345, .10)):   # paupieres lourdes, l'une plus basse que l'autre
    p, n, o = pixel(u, v, 900, 1200); boule(p + n * -.16 + Vector((0, 0, .24 + (.1 - k) * .9)), (.37, .30, .27), paup, perso=True)
import random; random.seed(4)
g = [mat(c, .9) for c in ('#b9bcb8', '#8d9494', '#5d6668', '#d6d6cf')]
import math
for i in range(1500):   # le collier de barbe grise, sous la machoire et sur les joues
    a = math.radians(random.uniform(8, 172)); k = random.gauss(1, .04)
    p, n, o = pixel(.505 + JL * k * math.cos(a), JV + JR * k * math.sin(a), 900, 1200)
    if p and o.name.startswith(('tete', 'visage')): boule(p, random.uniform(.014, .03), random.choice(g), seg=8, perso=True)
rend(D + 'dragon.png', W, H, N)

import numpy as np
from PIL import Image
a = np.asarray(Image.open(D + 'dragon.png')).astype('f4'); y, x = np.mgrid[:H, :W]; r = np.hypot((x / W - .5) * 1.05, (y / H - .5) * 1.1)   # le flash n'eclaire que le milieu
a *= np.clip(1.12 - 1.5 * np.clip(r - .22, 0, 1) ** 1.2, .1, 1.1)[..., None]; Image.fromarray(np.clip(a, 0, 255).astype('u1')).save(D + 'dragon.png')
