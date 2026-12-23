# Kit des effets d'attaque en pate a modeler : une piece = un fichier Art/effets/<piece>.glb.
# Les pieces sont claires (presque blanches) : le jeu les teinte avec les parametres Color et Glow.
# Usage : blender -b --factory-startup -P Art/source/kit_effets.py -- [piece1,piece2]
# Repere d'une piece : comme dans Unreal (X devant, Z en haut), en metres. Une piece "longue" part de l'origine vers +Z.
import sys, os
sys.dont_write_bytecode = True
ICI = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, ICI)
from lib import *
import lib
import export_ue as EX

SORTIE = os.path.join(os.path.dirname(ICI), 'effets')
BLANC = '#f4f0ea'
PIECES = {}


def piece(triangles):
    def deco(f):
        PIECES[f.__name__] = (f, triangles)
        return f
    return deco


def P():
    return mat(BLANC, .7, wear=.4)


def langue(p, d, l, r, courbe, cote=(1, 0, 0), parent=None, wob=.03):
    p, d, c = Vector(p), Vector(d).normalized(), Vector(cote) * courbe * l
    pts = [p, p + d * l * .3 + c * .35, p + d * l * .65 - c * .15, p + d * l + c * .7]
    return tube([tuple(q) for q in pts], [r * .75, r, r * .55, r * .07], P(), parent, res=5, wob=wob)


# ---- feu et fumee ----
@piece(500)
def flamme_1(e): langue((0, 0, 0), (0, 0, 1), 1, .19, .25, parent=e)


@piece(500)
def flamme_2(e): langue((0, 0, 0), (0, 0, 1), 1, .22, -.32, (.8, .6, 0), parent=e)


@piece(800)
def flamme_3(e):
    langue((0, 0, 0), (0, 0, 1), 1, .18, .2, parent=e)
    langue((-.08, 0, .02), (-.35, .1, 1), .62, .12, -.25, parent=e)


@piece(700)
def boule(e): sph((0, 0, 0), .5, P(), e, wob=.05, seg=24)


@piece(900)
def fumee(e):
    for i, (x, y, z, r) in enumerate(((0, 0, 0, .36), (.24, .1, .08, .24), (-.22, .14, -.04, .25), (-.02, -.24, .06, .24), (.04, .06, .27, .22))):
        sph((x, y, z), r, P(), e, wob=.05, seg=20)


@piece(160)
def miette(e): sph((0, 0, 0), (.5, .42, .36), P(), e, wob=.22, seg=20)


# ---- glace, eau, foudre ----
@piece(90)
def eclat(e): cyl((0, 0, 0), .15, .012, 1, P(), e, seg=6, smooth=False, bevel=.015)


@piece(120)
def eclat_double(e):
    lathe([(.0005, -.5), (.17, -.12), (.15, .12), (.0005, .5)], P(), e, seg=6, smooth=False, bevel=.012)


@piece(400)
def goutte(e):
    tube([(0, 0, -.34), (0, 0, -.1), (.02, 0, .25), (0, 0, .5)], [.2, .3, .13, .015], P(), e, res=5, wob=.02)


@piece(260)
def segment(e):
    tube([(0, 0, 0), (0, 0, .5), (0, 0, 1)], [.46, .5, .46], P(), e, res=5, wob=.0)


@piece(1200)
def etoile(e):
    for i in range(9):
        a = 2 * math.pi * i / 9
        langue((0, 0, .06), (math.cos(a), math.sin(a), .16), (.95, .62, .8)[i % 3], .15, .05, (0, 0, 1), e, .015)


@piece(1400)
def vague(e):
    prof = [(-.75, .02), (-.35, .3), (-.05, .75), (.3, .98), (.62, .85), (.6, .6), (.4, .68), (.22, .5), (.22, .2), (.4, .02)]
    v = []; f = []; N = 15; n = len(prof)
    for j in range(N):
        t = j / (N - 1); s = math.sin(math.pi * (.08 + .84 * t)) ** .7
        v += [(x * s + .25 * math.cos((t - .5) * 2.6) - .2, (t - .5) * 2.1, max(0, z * s + .05 * math.sin(t * 19) * z)) for x, z in prof]
    for j in range(N - 1):
        for i in range(n):
            k = (i + 1) % n; f.append((j * n + i, j * n + k, (j + 1) * n + k, (j + 1) * n + i))
    f += [tuple(reversed(range(n))), tuple(range((N - 1) * n, N * n))]
    link(mesh(v, f), P(), e, sub=1, wob=.04)


# ---- coups et projectiles ----
def arc_pate(e, r, w, z, a0, a1, plat=.5):
    n = 13; pts = []; rad = []
    for i in range(n):
        t = i / (n - 1); a = math.radians(a0 + (a1 - a0) * t)
        pts.append((math.cos(a) * r, math.sin(a) * r, z)); rad.append(max(.004, w * math.sin(math.pi * t ** 1.5) ** .8))
    tube(pts, rad, P(), e, res=5, wob=.02, scale=(1, 1, plat))


@piece(900)
def croissant(e): arc_pate(e, .87, .13, 0, -62, 62)


@piece(600)
def filet(e): arc_pate(e, .95, .05, 0, -52, 56, .8)


@piece(500)
def hampe(e): tube([(-.85, 0, 0), (0, 0, .015), (.7, 0, 0)], .045, P(), e, res=4, wob=.012)


@piece(200)
def pointe(e): cyl((0, 0, 0), .16, .012, .45, P(), e, rot=(0, 90, 0), seg=8, smooth=False, bevel=.02)


@piece(400)
def plumes(e):
    for a in (90, 210, 330):
        o = empty('p', e, (0, 0, 0), (a, 0, 0))
        poly([(-.24, .03), (.1, .03), (.2, .05), (.02, .2), (-.3, .23)], .045, P(), o)


@piece(500)
def marteau_tete(e): box((0, 0, 0), (.62, 1.1, .62), P(), e, bevel=.09, wob=.05)


@piece(300)
def marteau_manche(e): cyl((0, 0, 0), .075, .095, 1.25, P(), e, rot=(0, -90, 0), wob=.015, seg=14)


@piece(400)
def croix(e):
    box((0, 0, 0), (.3, .3, 1), P(), e, bevel=.08, wob=.04)
    box((0, 0, 0), (.3, 1, .3), P(), e, bevel=.08, wob=.04)


# ---- sol ----
@piece(1100)
def anneau(e):
    v = []; f = []; A = 48; B = 8
    for i in range(A):
        a = 2 * math.pi * i / A; r = .93 + .02 * math.sin(a * 5) + .015 * math.sin(a * 11 + 1); t = .07 * (1 + .3 * math.sin(a * 7))
        for j in range(B):
            b = 2 * math.pi * j / B
            v.append(((r + t * math.cos(b)) * math.cos(a), (r + t * math.cos(b)) * math.sin(a), t * math.sin(b)))
            f.append((i * B + j, ((i + 1) % A) * B + j, ((i + 1) % A) * B + (j + 1) % B, i * B + (j + 1) % B))
    link(mesh(v, f), P(), e)


@piece(700)
def flaque(e):
    """Galette de pate : bord irregulier et arrondi, rayon 1 m, epaisseur 8 cm."""
    v = [(0, 0, .055)]; f = []; A = 44; prof = [(.45, .06), (.8, .075), (.95, .05), (1., .0)]
    for k, z in prof:
        for i in range(A):
            a = 2 * math.pi * i / A; r = 1 + (.05 * math.sin(a * 3 + .5) + .04 * math.sin(a * 5) + .02 * math.sin(a * 9)) * k - .08
            v.append((k * r * math.cos(a), k * r * math.sin(a), z))
    f += [(0, 1 + i, 1 + (i + 1) % A) for i in range(A)]
    for q in range(len(prof) - 1):
        for i in range(A):
            a = 1 + q * A + i; b = 1 + q * A + (i + 1) % A; f.append((a, a + A, b + A, b))
    link(mesh(v, f), P(), e)


@piece(1200)
def nuage(e):
    for x, y, z, r in ((0, 0, 0, .5), (.55, .1, -.08, .38), (-.55, -.05, -.06, .4), (.2, .38, -.05, .34), (-.2, -.36, -.04, .36), (.1, -.05, .26, .36)):
        sph((x, y, z), (r, r, r * .7), P(), e, wob=.05, seg=20)


def exporter(nom):
    f, budget = PIECES[nom]
    reset()
    lib.R.seed(sum(map(ord, nom)))
    e = empty(nom, None, (0, 0, 0), (0, 0, 180))  # demi-tour : l'export et l'import renversent X et Y
    f(e)
    bpy.context.view_layer.update()
    dg = bpy.context.evaluated_depsgraph_get()
    me, mats = EX.gather([o for o in D.objects if o.type == 'MESH'], dg, Vector(), 1.)
    d = EX.bake(me, mats, min(1, budget / EX.tris(me)), Vector(), None, False, len(nom))
    os.makedirs(SORTIE, exist_ok=True)
    EX.glb(os.path.join(SORTIE, nom + '.glb'), [(nom, None, Vector(), d)])
    print('PIECE', nom, len(d[4]) // 3, 'triangles')


if __name__ == '__main__':
    a = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
    for n in (a[0].split(',') if a else PIECES):
        exporter(n)
    print('KIT OK')
