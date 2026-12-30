import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from base import *
D = os.environ.get("SORTIE", "/tmp/parodies") + "/"; os.makedirs(D, exist_ok=True)
Q = float(os.environ.get("Q", "1")); N = int(os.environ.get("N", "40"))
import math
S = neuf(); fond((.6, .68, .8), .6)
W, H = int(1200 * Q), int(1000 * Q)
d = charge('squelette', 'peur', cache=('arme', 'jambe_g', 'jambe_d', 'bras_g', 'bras_d'), pose={'tete': (0, 5, 0)}, ech=1.5, ou=(-.12, 0, -.12))
camera((0, -5.6, 1.75), (.0, 0, 1.52), 66)
nappe(lambda u, v: Vector(((u - .5) * 14, 7, 5 - 9 * v)), image_mat(D + 'desert.png', .5), 1, 1)
# cernes noirs, bouche bee
noir = mat('#1b1718', .9)
fer, sombre, rouille = mat('#5c5f63', .5), mat('#2b2d30', .7), mat('#8a4a2c', .7)
# la cuve : on n'en voit que le bord, devant
tour([(1.5, -1.2), (1.5, .52), (1.6, .54), (1.62, .62), (1.56, .68), (1.42, .68), (1.38, .6), (1.38, -1.2)], rouille, (0, .55, 0), seg=96)
for i in range(18): a = math.radians(180 + 10 + i * 9.4); boule((1.6 * math.cos(a), .55 + 1.6 * math.sin(a), .44), .045, fer, seg=16)
# le couvercle, souleve derriere la tete
c = tour([(0, 0), (1.45, 0), (1.62, -.03), (1.7, .03), (1.7, .12), (1.62, .18), (1.4, .2), (0, .3)], fer, (.12, 1.0, 1.95), seg=96, rot=(-108, 8, 0))
tour([(0, -.004), (1.36, -.004), (1.38, -.03), (1.44, -.03), (1.45, .02)], sombre, (.12, 1.0, 1.95), seg=96, rot=(-108, 8, 0))
for r in (.55, 1.0): t = tour([(r, -.03), (r + .05, -.05), (r + .1, -.03), (r + .1, .02), (r, .02), (r, -.03)], fer, (.12, 1.0, 1.95), seg=96, rot=(-108, 8, 0))
tube([(1.35, .9, 1.5), (1.42, .4, 1.1), (1.3, .2, .8), (1.2, .3, .5)], .035, noir)
os_ = mat('#dfe3ec', .6)
def os_bras(a, b, r=.075):   # un os : deux bouts ronds et un manche
    tube([a, tuple((Vector(a) + Vector(b)) / 2), b], r, os_, perso=True)
    for p in (a, b): boule(p, r * 1.75, os_, seg=24, perso=True)
os_bras((.32, .0, 1.0), (1.12, -.1, 1.12)); os_bras((1.12, -.1, 1.12), (.86, .25, 2.2)); boule((.84, .22, 2.32), (.19, .17, .16), os_, perso=True)
for k in range(4): tube([(.72 + k * .085, .1, 2.38), (.72 + k * .085, .06, 2.5), (.72 + k * .085, .2, 2.58)], .042, os_, perso=True)
os_bras((-.5, .0, 1.0), (-1.2, -.15, 1.12)); os_bras((-1.2, -.15, 1.12), (-1.08, -.78, .84)); boule((-1.05, -.84, .8), (.19, .17, .14), os_, perso=True)
for k in range(4): tube([(-1.18 + k * .085, -.92, .83), (-1.18 + k * .085, -1.05, .78), (-1.18 + k * .085, -1.09, .62)], .042, os_, perso=True)
lampe((-2.5, -5, 4), (0, 0, 1.3), 420, 1, '#fff1dc'); lampe((3, -4, 1.5), (0, 0, 1.3), 90, 1.5, '#cfe2ff')
rend(D + 'squelette.png', W, H, N)
