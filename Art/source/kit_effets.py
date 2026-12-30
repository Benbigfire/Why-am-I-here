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


# Pieces deja colorees (le jeu les teinte en blanc) : la pate chaude au coeur, la pate rouge au bout.
CREME, JAUNE, ORANGE, ROUGE = '#ffe39a', '#ffc445', '#ff9a2c', '#ee5f22'


def T(c):
    return mat(c, .7, wear=.4)


RETOUCHE = {}  # piece -> retouche des couleurs apres la cuisson (veines, tons melanges)


def petrir(e, bosses=.02, plis=.03, doigts=8, rayon=.11, creux=.045, f=5.):
    """Sculpte toute la piece : bosses, plis creuses, empreintes de doigts avec leur bourrelet."""
    from mathutils import noise
    bpy.context.view_layer.update()
    dg = bpy.context.evaluated_depsgraph_get()
    objs = [o for o in D.objects if o.type == 'MESH']
    neufs = [(o, D.meshes.new_from_object(o.evaluated_get(dg))) for o in objs]
    pts = [o.matrix_world @ v.co for o, m in neufs for v in m.vertices]
    ext = sorted(pts, key=lambda p: -p.length)[:max(1, len(pts) * 2 // 3)]
    pouces = [(lib.R.choice(ext), rayon * lib.R.uniform(.7, 1.3)) for _ in range(doigts)]
    for o, m in neufs:
        o.modifiers.clear(); o.data = m
        M = o.matrix_world.copy(); I = M.inverted(); N3 = I.transposed().to_3x3()
        nor = [(N3 @ v.normal).normalized() for v in m.vertices]
        for v, n in zip(m.vertices, nor):
            p = M @ v.co
            q = p * f + Vector((3.1, 1.7, 0)) + noise.noise_vector(p * f * .7) * .6
            h = bosses * noise.noise(q * 1.7)
            h -= plis * max(0, 1 - abs(noise.noise(q)) / .13) ** 1.4
            for c, rr in pouces:
                k = (p - c).length / rr
                if k < 1.5: h += creux * (-(1 - k * k) if k < 1 else .45 * math.sin(math.pi * (k - 1) / .5))
            v.co = I @ (p + n * h)
        m.update()


def marbrer(*tons, f=4.5, seuil=.12, vert=9.):
    """Melange deux autres tons de pate en veines tordues. Un ton = facteurs (r, v, b).
    vert = part de vert permise par rapport au rouge : au-dela, le jaune tourne a l'olive dans l'ombre."""
    def fait(d):
        from mathutils import noise
        for p, c in zip(d[0], d[3]):
            q = Vector(p) * f; q += noise.noise_vector(q * .6) * 1.1
            for i, t in enumerate(tons):
                k = max(0, min(1, (noise.noise(q + Vector((7.3 * i, 0, 2.1 * i))) - seuil) / .1))
                for j in range(3): c[j] = min(1, c[j] * (1 + (t[j] - 1) * k))
            c[1] = min(c[1], vert * c[0])
            if vert < 1: c[2] = min(c[2], .3 * c[1])  # sinon le creme devient rose
        return d
    return fait


for n_ in ('langue_1', 'langue_2', 'boum', 'mur_feu', 'eclair_boum'): RETOUCHE[n_] = marbrer((.9, .6, .45), (1.1, 1.12, 1.3), f=2.6, seuil=.16, vert=.59)
RETOUCHE['boum'] = RETOUCHE['eclair_boum'] = marbrer((.97, .7, .5), (1.15, 1.18, 1.4), f=2.6, seuil=.16, vert=.63)  # plus chaudes que les langues
RETOUCHE['volute'] = marbrer((.85, .82, .85), (1.12, 1.1, 1.08), f=2, seuil=.18)


def langue_feu(l, r, courbe, cote, parent, p=(0, 0, 0), d=(0, 0, 1)):
    """Une langue orange au bout rouge, et des lechures jaunes plus fines collees autour, de hauteurs differentes."""
    p, d, c = Vector(p), Vector(d).normalized(), Vector(cote).normalized() * courbe * l
    axe = lambda t: p + d * l * t + c * (math.sin(t * 4.2) * .55 + t * t * .5)
    gros = lambda t: r * (.75 + 1.3 * t if t < .2 else 1.01 * max(0, 1 - ((t - .2) / .8) ** 1.5) + .04)
    tube([tuple(axe(t)) for t in (0, .2, .45, .7, .88)], [gros(t) for t in (0, .2, .45, .7)] + [r * .06], T(ORANGE), parent, res=5, wob=.03, sub=1)
    tube([tuple(axe(t)) for t in (.5, .68, .85, 1)], [gros(t) * k for t, k in ((.5, .5), (.68, 1.12), (.85, 1.1))] + [r * .05], T(ROUGE), parent, res=4, wob=.02, sub=1)
    u = d.orthogonal().normalized(); w = d.cross(u)
    for i, fin in enumerate((.66, .46, .74, .5)):
        def bord(t):
            a = 1.57 * i + .4 + 1.1 * t
            return axe(t) + (u * math.cos(a) + w * math.sin(a)) * gros(t) * .72
        tube([tuple(bord(fin * k)) for k in (0, .3, .65, 1)], [r * k for k in (.42, .5, .3, .04)], T(CREME if i == 1 else '#ffb83c' if i % 2 == 0 else JAUNE), parent, res=3, wob=.02, sub=1)


@piece(2600)
def langue_1(e):
    langue_feu(1, .2, .22, (1, .2, 0), e)
    petrir(e, .018, .022, 8, .1, .035, 3.2)


@piece(3400)
def langue_2(e):
    langue_feu(1, .21, -.25, (.5, 1, 0), e)
    langue_feu(.6, .13, .3, (1, 0, 0), e, (.1, 0, .02), (.55, .1, 1))
    petrir(e, .018, .022, 10, .1, .035, 3.2)


@piece(5500)
def boum(e):
    """Boule de feu en chou-fleur, rayon 0.5 : coeur creme visible entre des bosses orange, rouges dessous."""
    sph((0, 0, 0), .37, T('#ffd27a'), e, wob=.06, seg=32)
    n = 19
    for i in range(n):
        z = 1 - 2 * (i + .5) / n; a = i * 2.39996; k = math.sqrt(1 - z * z); r = lib.R.uniform(.11, .22); q = .5 - r * .8
        c = ROUGE if z < -.75 else (ORANGE, JAUNE, '#ff8f2c', '#ffb83c', JAUNE)[i % 5]
        sph((math.cos(a) * k * q, math.sin(a) * k * q, z * q), (r, r * lib.R.uniform(.8, 1.15), r * .9), T(c), e, wob=.1, seg=20)
    petrir(e, .02, .028, 22, .1, .04, 3.4)


@piece(4000)
def eclair_boum(e):
    """Eclat a plat de l'explosion : pointes tordues et inegales, creme au centre, jaune puis orange au bout."""
    sph((0, 0, .06), (.3, .3, .16), T(CREME), e, wob=.06, seg=24)
    for i in range(11):
        a = 2 * math.pi * (i + lib.R.uniform(-.25, .25)) / 11; l = (.95, .6, .8, .52)[i % 4]; r = lib.R.uniform(.1, .15)
        d = Vector((math.cos(a), math.sin(a), .18)); u = Vector((-math.sin(a), math.cos(a), 0)) * lib.R.uniform(-.12, .12)
        q = lambda t: tuple(d * l * t + u * math.sin(t * 3) + Vector((0, 0, .05)))
        tube([q(.1), q(.3), q(.55), q(.75)], [r * .8, r, r * .7, r * .2], T(JAUNE), e, res=5, wob=.03, sub=1)
        tube([q(.5), q(.68), q(.85), q(1)], [r * .4, r * .66, r * .38, r * .05], T(ORANGE), e, res=4, wob=.02, sub=1)
    petrir(e, .02, .025, 14, .1, .035, 3.4)


@piece(3200)
def mur_feu(e):
    """Morceau de vague de feu : large de 1 (Y), avance vers +X, haut de 0.6."""
    tube([(-.02, -.56, .06), (.05, -.2, .1), (.05, .2, .1), (-.02, .56, .06)], [.1, .17, .17, .1], T(JAUNE), e, res=5, wob=.04, sub=1)
    tube([(.03, -.54, .14), (.11, -.18, .22), (.09, .22, .2), (.02, .54, .14)], [.07, .13, .14, .07], T(ORANGE), e, res=5, wob=.05, sub=1)
    for y, h, r, b in ((-.4, .32, .1, .1), (-.14, .5, .13, -.08), (.13, .36, .11, .1), (.38, .44, .12, -.1)):
        tube([(.04, y, .1), (.08, y + b * .4, .1 + h * .5), (.14, y + b, .1 + h * .95), (.2, y + b * .5, .1 + h * 1.3)], [r, r * .95, r * .55, r * .12], T(ORANGE if h > .4 else JAUNE), e, res=4, wob=.03)
        tube([(.115, y + b * .8, .1 + h * .75), (.15, y + b, .1 + h * 1.02), (.21, y + b * .45, .1 + h * 1.4)], [r * .55, r * .68, r * .1], T(ROUGE if h > .4 else ORANGE), e, res=4, wob=.02)
    petrir(e, .018, .022, 10, .1, .035, 3.2)


@piece(4500)
def volute(e):
    """Bouffee de fumee : bosses rondes et un rouleau en colimacon."""
    for x, y, z, r, c in ((0, 0, -.04, .34, '#b8b0b4'), (.27, .08, -.06, .24, '#a79fa5'), (-.25, .12, -.08, .25, '#a79fa5'), (-.05, -.26, -.05, .23, '#b8b0b4'), (.08, .24, .1, .22, '#d8d0d0')):
        sph((x, y, z), r, T(c), e, wob=.03, seg=20)
    pts = []; ray = []
    for i in range(15):
        t = i / 14; a = 9.4 * t; q = .31 * (1 - t) + .02
        pts.append((-.04 + math.cos(a) * q, -.03 + math.sin(a) * q, .22 + .16 * t)); ray.append(.095 - .02 * t)
    tube(pts, ray, T(BLANC), e, res=4, wob=.015)
    petrir(e, .008, .006, 7, .08, .025, 3)


# ---- glace, eau, foudre ----
@piece(90)
def eclat(e): cyl((0, 0, 0), .15, .012, 1, P(), e, seg=6, smooth=False, bevel=.015)


@piece(420)
def eclat_double(e):
    """Cristal a deux pointes : facettes ebrechees et deux echardes collees."""
    lathe([(.0005, -.5), (.17, -.12), (.15, .12), (.0005, .5)], T('#dcd8d2'), e, seg=6, smooth=False, bevel=.02)
    lathe([(.0005, -.26), (.075, -.04), (.06, .08), (.0005, .3)], T('#ffffff'), e, seg=5, smooth=False, bevel=.01, loc=(.11, .05, .02), rot=(0, 9, 0))
    lathe([(.0005, -.2), (.06, 0), (.0005, .22)], T('#a39d96'), e, seg=5, smooth=False, bevel=.01, loc=(-.1, -.07, -.08), rot=(6, -10, 0))


@piece(700)
def goutte(e):
    """Goutte dodue : pli en creux, larme claire et boulette collees dessus."""
    tube([(0, 0, -.34), (0, 0, -.1), (.02, 0, .25), (0, 0, .5)], [.2, .3, .13, .015], T('#d6d0c8'), e, res=5, wob=.05)
    tube([(.2, .1, -.28), (.26, .1, -.05), (.14, .06, .2), (.04, .02, .4)], [.03, .07, .05, .015], T('#ffffff'), e, res=3)
    tube([(-.16, -.2, -.24), (-.2, -.2, 0), (-.08, -.1, .24)], [.02, .055, .02], T('#9a948c'), e, res=3)
    sph((.02, .27, -.16), .07, T('#ffffff'), e, seg=10)


@piece(260)
def segment(e):
    tube([(0, 0, 0), (0, 0, .5), (0, 0, 1)], [.46, .5, .46], P(), e, res=5, wob=.0)


@piece(1700)
def etoile(e):
    """Etoile herissee : branches ambrees, nervures claires, coeur petri."""
    for i in range(9):
        a = 2 * math.pi * i / 9; l = (.95, .62, .8)[i % 3]
        langue((0, 0, .06), (math.cos(a), math.sin(a), .16), l, .16, .05, (0, 0, 1), e, .03).data.materials[0] = T(('#e8e2d8', '#c9bfae')[i % 2])
        tube([(math.cos(a) * l * k, math.sin(a) * l * k, .17 + .1 * k - .05 * k * k) for k in (.12, .4, .72)], [.05, .045, .01], T('#ffffff'), e, res=3)
    for i in range(6):
        bosse(e, .11 * math.cos(i * 1.05), .11 * math.sin(i * 1.05), .17, .09, ('#ffffff', '#d8cfc0')[i % 2])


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


def bosse(e, x, y, z, r, c, plat=1.):
    sph((x, y, z), (r, r, r * plat), T(c), e, wob=r * .15, seg=20)


def cristal(e, x, y, r, h, penche, vers, c):
    """Prisme a six pans qui se termine en pointe, penche vers l'angle donne (degres)."""
    lathe([(r * .8, 0), (r, h * .62), (.002, h)], T(c), e, seg=6, smooth=False, bevel=r * .12, loc=(x, y, 0), rot=(0, penche, vers))


@piece(1300)
def cristaux(e):
    """Bouquet de cristaux de glace : pousse vers +Z, haut de 1. Aretes blanches, eclats et neige petrie au pied."""
    cristal(e, 0, 0, .16, 1, 4, 30, '#dff6ff')
    for a, p, r, h, c in ((20, 24, .13, .74, '#8cc4e6'), (95, 36, .11, .55, '#f4fcff'), (165, 22, .14, .66, '#6fb0dc'), (235, 40, .1, .5, '#dff6ff'), (300, 30, .12, .6, '#9ad4f2')):
        ca, sa = math.cos(math.radians(a)), math.sin(math.radians(a)); cristal(e, ca * .1, sa * .1, r, h, p, a, c)
        s, k = math.sin(math.radians(p)), math.cos(math.radians(p))
        tube([(ca * (.1 + s * h * q + r * .8 * k), sa * (.1 + s * h * q + r * .8 * k), h * q * k - r * .5 * s) for q in (.08, .35, .6)], [.012, .022, .012], T('#ffffff'), e, res=2)
        bosse(e, ca * .25, sa * .25, .03, .09, ('#ffffff', '#cfeaf8')[a % 2], .7)
    for a, z in ((60, .5), (190, .68), (310, .36)):
        cristal(e, .14 * math.cos(math.radians(a)), .14 * math.sin(math.radians(a)), .04, .16, 50, a, '#ffffff')


@piece(700)
def eclair(e):
    """Le petit eclair des bandes dessinees, epais : talon en bas, pointe a Z = 1. Nervure claire et coups d'ongle."""
    poly([(-.15, 0), (.13, 0), (.25, .46), (.09, .43), (.11, 1), (-.17, .32), (-.02, .35)], .16, T('#e2d8c2'), e, bevel=.04, wob=.03)
    for y in (-.085, .085):
        tube([(0, y, .06), (.08, y, .24), (.1, y, .39)], [.035, .04, .02], T('#ffffff'), e, res=2)
        tube([(-.06, y, .37), (.02, y, .56), (.09, y, .86)], [.03, .035, .01], T('#ffffff'), e, res=2)
        for x, z in ((-.05, .13), (.0, .24), (.06, .5)): sph((x, y, z), (.045, .02, .018), T('#a08c60'), e, seg=8, rot=(0, 25, 0))


@piece(3000)
def rouleau(e):
    """Vague qui deferle vers +X : large de 2, haute de 1, creux sombre et creme d'ecume sur la crete."""
    prof = [(-.8, .0), (-.45, .22), (-.15, .6), (.12, .86), (.42, .9), (.58, .72), (.4, .7), (.24, .5), (.2, .22), (.34, 0)]
    N = 17; n = len(prof); v = []; f = []
    def haut(t): return (math.sin(math.pi * (.1 + .8 * t)) ** .6) * (1 + .07 * math.sin(t * 17))
    def recul(t): return .3 * math.cos((t - .5) * 2.6) - .25
    for j in range(N):
        t = j / (N - 1); s = haut(t)
        v += [(x * s + recul(t), (t - .5) * 2, z * s) for x, z in prof]
    for j in range(N - 1):
        for i in range(n):
            k = (i + 1) % n; f.append((j * n + i, j * n + k, (j + 1) * n + k, (j + 1) * n + i))
    f += [tuple(reversed(range(n))), tuple(range((N - 1) * n, N * n))]
    link(mesh(v, f), T('#7cc0f8'), e, sub=1, wob=.04)
    for x, z, r, c in ((-.68, .08, .05, '#4c98e4'), (-.5, .19, .045, '#b4e0ff'), (-.34, .37, .05, '#569fe8'), (-.2, .55, .05, '#c4e8ff'), (-.02, .75, .055, '#dcf2ff'), (.38, .66, .05, '#4c98e4')):
        tube([(x * haut(t) + recul(t), (t - .5) * 1.8, z * haut(t)) for t in (.06, .3, .5, .7, .94)], [r * .3, r, r * 1.2, r, r * .3], T(c), e, res=4, wob=.02)
    for i in range(13):
        t = .05 + .9 * i / 12; s = haut(t)
        bosse(e, .47 * s + recul(t), (t - .5) * 2, .84 * s, (.15, .1, .13)[i % 3], ('#ffffff', '#e2f3ff')[i % 2])


@piece(900)
def troncon(e):
    """Morceau d'eclair le long de Z (longueur 1, rayon 0.5) : torsade de trois boudins de tons differents."""
    tube([(0, 0, 0), (0, 0, .5), (0, 0, 1)], [.46, .4, .26], T('#ffe9a0'), e, res=2, wob=.03)
    for k, (c, r) in enumerate((('#ffffff', .2), ('#fff6cc', .17), ('#e2b45c', .11))):
        tube([((.36 - .025 * q) * math.cos(q * .4 + k * 2.1), (.36 - .025 * q) * math.sin(q * .4 + k * 2.1), q / 6) for q in range(7)], [r, r * 1.1, r, r * .95, r * .8, r * .65, r * .45], T(c), e, res=3)


@piece(2600)
def nuage_orage(e):
    """Nuage d'orage petri, sombre, avec des colimacons plus clairs ; meme taille que nuage."""
    for i, (x, y, z, r) in enumerate(((0, 0, 0, .5), (.55, .1, -.08, .38), (-.55, -.05, -.06, .4), (.2, .38, -.05, .34), (-.2, -.36, -.04, .36), (.1, -.05, .26, .36), (-.3, .3, .06, .27), (.38, -.3, .02, .27))):
        sph((x, y, z), (r, r, r * .72), T(('#98a0ba', '#828aa8', '#a8b0ca')[i % 3]), e, wob=.09, seg=20)
        tube([(x + r * .62 * (1 - q / 9) * math.cos(q * .95 + i), y + r * .62 * (1 - q / 9) * math.sin(q * .95 + i), z + r * .72 * (.8 + .035 * q)) for q in range(8)], [.012, .03, .038, .042, .042, .04, .036, .03], T(('#c4cce4', '#d8def0', '#6c7494')[i % 3]), e, res=2)

def bague(e, r, t, c, ondule=.02, plat=1.):
    v = []; f = []; A = 64; B = 8
    for i in range(A):
        a = 2 * math.pi * i / A; q = r + ondule * (math.sin(a * 5) + .7 * math.sin(a * 11 + 1)); u = t * (1 + .25 * math.sin(a * 7 + 2))
        for j in range(B):
            b = 2 * math.pi * j / B
            v.append(((q + u * math.cos(b)) * math.cos(a), (q + u * math.cos(b)) * math.sin(a), u * plat * math.sin(b)))
            f.append((i * B + j, ((i + 1) % A) * B + j, ((i + 1) % A) * B + (j + 1) % B, i * B + (j + 1) % B))
    link(mesh(v, f), T(c), e)


# Couronnes : bord d'une zone ou onde de choc, rayon 1. En une seule piece pour rester leger.
@piece(2200)
def couronne_glace(e):
    bague(e, .93, .045, '#eefaff', .015, .7)
    n = 34
    for i in range(n):
        a = 360 * (i + lib.R.uniform(-.3, .3)) / n; h = (.24, .12, .17, .1)[i % 4] * lib.R.uniform(.85, 1.2)
        q = lib.R.uniform(.88, .96); cristal(e, q * math.cos(math.radians(a)), q * math.sin(math.radians(a)), .03 + h * .08, h, lib.R.uniform(12, 38), a, ('#dff6ff', '#9ad4f2', '#f6fdff')[i % 3])


@piece(3200)
def couronne_vague(e):
    prof = [(-.12, 0), (-.06, .07), (-.02, .17), (.02, .21), (.055, .17), (.03, .13), (.0, .07), (.02, 0)]
    A = 72; n = len(prof); v = []; f = []
    h = lambda a: 1 + .22 * math.sin(a * 6) + .12 * math.sin(a * 11 + 1)
    for i in range(A):
        a = 2 * math.pi * i / A; v += [((.93 + x) * math.cos(a), (.93 + x) * math.sin(a), z * h(a)) for x, z in prof]
        for j in range(n):
            k = (j + 1) % n; o = ((i + 1) % A) * n; f.append((i * n + j, i * n + k, o + k, o + j))
    link(mesh(v, f), T('#a4d6fc'), e, wob=.01)
    for i in range(40):
        a = 2 * math.pi * i / 40; r = (.05, .03, .04)[i % 3]
        bosse(e, .96 * math.cos(a), .96 * math.sin(a), .19 * h(a), r, ('#ffffff', '#d8efff')[i % 2])


@piece(1800)
def couronne_foudre(e):
    n = 26; pts = []
    for i in range(n):
        a = 2 * math.pi * (i + lib.R.uniform(-.2, .2)) / n; q = (.99, .83)[i % 2] + lib.R.uniform(-.02, .02)
        pts.append((q * math.cos(a), q * math.sin(a), (.03, .1)[i % 2]))
    for i in range(n):
        tube([pts[i], pts[(i + 1) % n]], [.034, .026], T(('#fff0bc', '#fffbe6', '#f4d890')[i % 3]), e, res=3)
        sph(pts[i], .042, T('#fffdf0'), e, seg=10)


@piece(1900)
def couronne_bulles(e):
    n = 46
    for i in range(n):
        a = 2 * math.pi * (i + lib.R.uniform(-.25, .25)) / n; r = (.07, .04, .055, .032)[i % 4] * lib.R.uniform(.85, 1.15); q = .97 - r * .7
        sph((q * math.cos(a), q * math.sin(a), r * .35), r, T(('#f4f0ea', '#ffffff', '#cfcac0')[i % 3]), e, wob=.008, seg=12)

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


@piece(300)
def pointe(e):
    """Fer de fleche a barbelures : losange aplati, lisible vu de haut."""
    o = empty('o', e, (0, 0, 0), (0, 90, 0))
    lathe([(.0005, .03), (.07, -.02), (.27, -.1), (.2, .1), (.0005, .5)], P(), o, seg=4, smooth=False, bevel=.018, scale=(.6, 1, 1))


def ogive(e, prof, m, **k):
    o = empty('o', e, (0, 0, 0), (0, 90, 0))
    lathe(prof, m, o, seg=20, **k)


@piece(700)
def balle(e):
    """Balle de revolver, trop grosse, deja coloree : metal presque noir, une gorge, l'ogive a peine plus claire. 1 m de long, vers +X."""
    ogive(e, [(.0005, -.5), (.18, -.5), (.2, -.47), (.2, -.16), (.16, -.14), (.16, -.08), (.2, -.06), (.2, .06)], T('#2b2a31'))
    ogive(e, [(.0005, .0), (.19, .02), (.2, .06), (.19, .16), (.165, .27), (.12, .38), (.06, .47), (.0005, .5)], T('#4a4650'))


@piece(400)
def balle_contour(e):
    """Coque retournee autour de la balle : on n'en voit que le bord, comme un trait d'encre (materiau M_Contour, une seule face)."""
    ogive(e, [(.0005, -.585), (.25, -.585), (.285, -.55), (.285, .08), (.27, .2), (.24, .31), (.185, .43), (.12, .53), (.06, .58), (.0005, .6)], P(), bevel=0, wob=0)


@piece(400)
def plumes(e):
    for a in (90, 210, 330):
        o = empty('p', e, (0, 0, 0), (a, 0, 0))
        poly([(-.24, .03), (.1, .03), (.2, .05), (.02, .2), (-.3, .23)], .045, P(), o)


@piece(1800)
def marteau_tete(e):
    box((0, 0, 0), (.48, .8, .48), mat('#a89c94', .7), e, bevel=.05, wob=.05)
    for y in (-.4, .4):
        box((0, y, 0), (.64, .3, .64), P(), e, bevel=.08, wob=.06)
        for x, z, d in ((0, .3, (0, 0, 1)), (.3, .02, (1, 0, 0)), (-.3, 0, (-1, 0, 0))):
            pastille(e, (x, y, z), d, .13, '#d9ccc2', .5)
        for x, z in ((-.12, .1), (.14, -.08)):
            pastille(e, (x, y * 1.36, z), (0, y, 0), .13, '#e6dcd4', .5)
    for a in range(4):
        q = math.radians(a * 90 + 8); box((math.cos(q) * .25, 0, math.sin(q) * .25), (.17, .2, .3), mat('#e0cdb8', .7), e, rot=(0, -a * 90 - 8, 0), bevel=.05, wob=.05)


@piece(300)
def marteau_manche(e): cyl((0, 0, 0), .075, .095, 1.25, P(), e, rot=(0, -90, 0), wob=.015, seg=14)


@piece(400)
def croix(e):
    box((0, 0, 0), (.3, .3, 1), P(), e, bevel=.08, wob=.04)
    box((0, 0, 0), (.3, 1, .3), P(), e, bevel=.08, wob=.04)


def pastille(e, p, d, r, c, h=.6):
    """Boulette ecrasee au pouce : creux au milieu, bourrelet autour. d = direction du dessus."""
    o = lathe([(.0005, -.02), (.42, .06), (.76, .3), (1, .08), (.9, -.25), (.0005, -.4)], mat(c, .7), e, seg=12, sub=1, wob=r * .22, scale=(r, r * .86, r * h))
    o.location = p; o.rotation_mode = 'QUATERNION'; o.rotation_quaternion = Vector(d).normalized().to_track_quat('Z', 'Y')
    return o


def balayage(e, fin):
    """Coup de lame de -60 a <fin> degres : boudins etires au doigt, serres et marques, queue effilee, tete en pointe. Bord exterieur a 1 m."""
    for m, (r, w, z, debut, recul, c) in enumerate(((.945, .055, .02, 0, 0, BLANC), (.86, .085, .05, .05, 2, '#dcc3ae'), (.765, .085, .035, .18, 6, BLANC), (.675, .075, .02, .3, 11, '#a5897b'), (.6, .05, 0, .48, 18, '#7d6055'))):
        a0 = -60 + debut * (fin + 60); a1 = fin - recul; n = 24; pts = []; rad = []
        for i in range(n):
            t = i / (n - 1); a = math.radians(a0 + (a1 - a0) * t); k = max(0, math.sin(math.pi * t ** 2.1)) ** .75
            pts.append((math.cos(a) * r, math.sin(a) * r, z * k)); rad.append(max(.004, w * k * (1 + (.13 if m else .04) * math.sin(i * 2.1 + m * 1.7))))
        tube(pts, rad, mat(c, .7, wear=.4), e, res=4, wob=.03, scale=(1, 1, 1.1))
    for i in range(5):  # traces de doigt vers la tete du coup
        t = .42 + .11 * i; a = math.radians(-60 + (fin + 60) * t); r = (.86, .76)[i % 2]
        pastille(e, (math.cos(a) * r, math.sin(a) * r, .1), (0, 0, 1), .055, ('#c9ad9a', '#efe0d2')[i % 2], .8)

# trois poses successives du meme coup (animation par remplacement)
@piece(1700)
def taille_1(e): balayage(e, -12)


@piece(2200)
def taille_2(e): balayage(e, 26)


@piece(2800)
def taille_3(e): balayage(e, 60)


@piece(300)
def lambeau(e):
    """Morceau d'arc effile aux deux bouts, long de 1 m sur Y, courbure tournee vers +X."""
    tube([(-.1, -.5, 0), (.02, -.2, .02), (.04, .15, .02), (-.08, .5, 0)], [.006, .07, .1, .008], P(), e, res=4, wob=.02, scale=(1, 1, .7))


@piece(260)
def copeau(e):
    """Copeau de pate enroule."""
    pts = [(math.cos(a) * r, 0, math.sin(a) * r) for a, r in ((0, .5), (.9, .47), (1.9, .4), (2.9, .32), (3.9, .24), (4.9, .17))]
    tube(pts, [.02, .07, .085, .085, .075, .03], P(), e, res=3, wob=.02, scale=(1, 2.4, 1))


@piece(1500)
def impact(e):
    """Etoile de choc : longues pointes inegales, coeur clair en relief."""
    for i in range(11):
        a = 2 * math.pi * (i + .22 * math.sin(i * 2.4)) / 11; l = (1, .6, .82, .52)[i % 4]
        cyl((0, 0, 0), .17, .008, l, mat('#d9b9a4', .7), e, rot=(0, 90 - 9, math.degrees(a)), seg=6, smooth=False, bevel=.012)
    for i in range(7):
        a = 2 * math.pi * (i + .4) / 7
        cyl((0, 0, .1), .13, .01, (.5, .38)[i % 2], P(), e, rot=(0, 90 - 24, math.degrees(a)), seg=6, smooth=False, bevel=.012)
    sph((0, 0, .1), (.2, .2, .15), P(), e, wob=.04, seg=20)


@piece(2600)
def onde(e, fin=1.):
    """Onde de choc : terre soulevee, crete dechiquetee et irreguliere, bord exterieur a 1 m, haut de 20 cm."""
    A = 110
    for prof, c, g0, dec in (([(-.17, 0), (-.12, .08), (-.06, .16), (-.01, .2), (0, .13), (-.015, .06), (-.02, 0)], BLANC, 1, 0), ([(-.3, 0), (-.25, .06), (-.19, .1), (-.13, .09), (-.1, 0)], '#a8897a', .99, 2.2)):
        v = []; f = []; n = len(prof)
        for i in range(A):
            a = 2 * math.pi * i / A
            u = .5 + .28 * math.sin(a * 13 + dec) + .16 * math.sin(a * 23 + 2 * dec) + .1 * math.sin(a * 7 + 1); g = min(1, g0 * (.95 + .05 * u))
            for x, z in prof:
                r = g + x * fin * (.8 + .3 * u); v.append((r * math.cos(a), r * math.sin(a), z * (.35 + .75 * u) * (.4 + .6 * fin)))
            f += [(i * n + j, i * n + (j + 1) % n, ((i + 1) % A) * n + (j + 1) % n, ((i + 1) % A) * n + j) for j in range(n)]
        link(mesh(v, f), mat(c, .7, wear=.4), e, wob=.02)
    for i in range(16 if fin == 1 else 0):
        a = 2 * math.pi * (i + .3 * math.sin(i * 3.1)) / 16
        pastille(e, (math.cos(a) * .82, math.sin(a) * .82, .07), (math.cos(a) * -.5, math.sin(a) * -.5, 1), .06 + .02 * (i % 3), ('#d2bfb0', '#8f7265')[i % 2], .8)


@piece(2000)
def onde_fine(e): onde(e, .4)  # grands rayons : le bord reste net sans remplir l'ecran


@piece(700)
def sillage(e):
    """Queue de comete : trois boudins tordus ensemble qui finissent en pointe. De l'origine a -X, 1 m, rayon 25 cm."""
    for k, c in enumerate((BLANC, '#d8c2b4', '#a58a80')):
        pts = []; rad = []
        for i in range(9):
            t = i / 8; a = k * 2.094 + t * 4.6; r = .13 * (1 - t) ** .8
            pts.append((-t * (1, .86, .72)[k], math.cos(a) * r, math.sin(a) * r)); rad.append(max(.005, .125 * (1 - t) ** .75 * min(1, .75 + t * 2)))
        tube(pts, rad, mat(c, .7, wear=.4), e, res=3, wob=.015)


@piece(1700)
def astre(e):
    """Etoile vrillee : six bras courbes comme un moulinet, faits de deux boudins ; coeur clair marque au pouce."""
    for i in range(6):
        a = 2 * math.pi * i / 6; d = (math.cos(a), math.sin(a), 0); c = (-d[1], d[0], 0); l = .5 if i % 2 else .42
        langue((d[0] * .12, d[1] * .12, 0), d, l, .14, .42, c, e, .03)
        p, q = Vector(d), Vector(c)
        tube([tuple(p * .1 - q * .1 + Vector((0, 0, .05))), tuple(p * .28 - q * .06 + Vector((0, 0, .08))), tuple(p * l * .95 + q * .02)], [.05, .06, .006], mat('#a9968c', .7), e, res=3, wob=.02)
    for z in (-1, 1):
        langue((0, 0, z * .1), (0, 0, z), .26, .12, .2, parent=e)
        for i in range(4):
            a = i * math.pi / 2 + .4; pastille(e, (math.cos(a) * .17, math.sin(a) * .17, z * .15), (math.cos(a) * .7, math.sin(a) * .7, z), .085, ('#ffffff', '#cdbab0')[i % 2], .8)
    sph((0, 0, 0), .23, P(), e, wob=.06, seg=20)


@piece(160)
def zigzag(e):
    """Eclair de bande dessinee, long de 1 m sur X, a plat."""
    poly([(-.5, .13), (.08, .25), (.03, .07), (.5, -.08), (-.1, -.22), (-.04, -.05)], .17, P(), e, bevel=.035, rot=(90, 0, 0))


@piece(1800)
def crachat(e):
    """Glaire en vol : tete bosselee vers +X, bulles crevees, filets baveux vers -X."""
    tube([(.42, 0, 0), (.2, 0, 0), (-.1, 0, .02), (-.35, .03, 0), (-.7, 0, .03)], [.08, .27, .3, .15, .01], mat('#cfd8c0', .7), e, res=5, wob=.09)
    for k in range(9):
        a = k * 2.4; x = .3 - .07 * k; q = .27 * math.sqrt(max(.1, 1 - (x / .45) ** 2))
        pastille(e, (x, q * math.cos(a), q * math.sin(a)), (x * .6, math.cos(a), math.sin(a)), (.12, .08, .1)[k % 3], ('#ffffff', '#8fa070', '#e8f0c8')[k % 3], .9)
    for k in range(3):
        a = k * 2.1 + .5; y, z = math.cos(a), math.sin(a)
        tube([(.05, y * .22, z * .22), (-.25, y * .25, z * .25), (-.55 - .1 * k, y * .2, z * .24 - .05)], [.05, .075, .01], P(), e, res=3, wob=.03)

@piece(7000)
def boule_feu(e):
    """Boule de feu en vol (deja coloree : la teinter en blanc) : coeur creme craquele, ecailles pressees au pouce, langues tordues vers -X."""
    sph((0, 0, 0), .4, mat('#ffd873', .7), e, wob=.09, seg=24)
    cs = ('#e03008', '#ff8a1c', '#ffbe3a', '#8c1806', '#f45a0e')
    n = 26
    for k in range(n):  # ecailles reparties en spirale, avec du jour entre elles
        z = 1 - 2 * (k + .5) / n; a = k * 2.39996; q = math.sqrt(1 - z * z); d = Vector((z, q * math.cos(a), q * math.sin(a)))
        r = (.17, .12, .145, .1)[k % 4]
        pastille(e, d * (.41 + .02 * (k % 3)), d + Vector((-.25, 0, 0)), r, cs[(k * 3 + k // 5) % 5], .75)
    for k in range(9):  # langues a deux boudins colles, comme de la pate roulee
        ph = 2 * math.pi * k / 9; l = (.95, .7, .82)[k % 3]
        for j, (dv, w) in enumerate(((0, .085), (.24, .06))):
            pts = []
            for th, r, v in ((88, .43, 0), (118, .5, .3), (146, .52, .65)):
                q = math.radians(th); b = ph + v + dv
                pts.append((math.cos(q) * r, math.sin(q) * r * math.cos(b), math.sin(q) * r * math.sin(b)))
            b = ph + 1.25 + dv * .4; h = .34 - .1 * (k % 2)
            pts.append((-l + .12 * j, h * math.cos(b), h * math.sin(b)))
            tube(pts, [.03, w, w * 1.15, .006], mat(cs[(k * 2 + j * 2) % 5], .7), e, res=3, wob=.03)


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


def galette(e, c, h=1., creux=1.):
    """Disque de pate etale au pouce : plis concentriques, empreintes de doigts et bosses, rayon 1."""
    v = [(0, 0, .055 * h)]; f = []; A = 60; prof = [(.12, .058), (.24, .06), (.36, .06), (.48, .062), (.6, .066), (.7, .07), (.8, .076), (.89, .072), (.96, .045), (1., .0)]
    pouces = [(.86 * math.sqrt((i + .5) / 13) * math.cos(i * 2.39996 + 1), .86 * math.sqrt((i + .5) / 13) * math.sin(i * 2.39996 + 1), lib.R.uniform(.07, .12)) for i in range(13)]
    for k, z in prof:
        for i in range(A):
            a = 2 * math.pi * i / A; r = .97 + (.025 * math.sin(a * 3 + .5) + .02 * math.sin(a * 7) + .012 * math.sin(a * 11)) * k
            x, y = k * r * math.cos(a), k * r * math.sin(a)
            if z > .05:
                z2 = z + creux * (.012 * math.sin(k * 26 + 2 * math.sin(a * 2 + k * 4)) + .008 * math.sin(a * 5 + k * 9))
                for px, py, pr in pouces:
                    d = ((x - px) ** 2 + (y - py) ** 2) / pr ** 2; z2 += creux * (-.03 * math.exp(-d) + .014 * math.exp(-(d - 2.2) ** 2))
            else: z2 = z
            v.append((x, y, z2 * h))
    f += [(0, 1 + i, 1 + (i + 1) % A) for i in range(A)]
    for q in range(len(prof) - 1):
        for i in range(A):
            a = 1 + q * A + i; b = 1 + q * A + (i + 1) % A; f.append((a, a + A, b + A, b))
    link(mesh(v, f), T(c), e, wob=.012)


def fissure(e, a, r0, r1, ep, c, z=.066):
    """Boudin en ligne brisee qui part du centre."""
    pts = []; n = 5
    for i in range(n):
        q = r0 + (r1 - r0) * i / (n - 1); b = a + lib.R.uniform(-.28, .28)
        pts.append((q * math.cos(b), q * math.sin(b), z + (.012 if .3 < q < .9 else 0)))
    tube(pts, [ep, ep * 1.2, ep, ep * .8, ep * .3], T(c), e, res=2, scale=(1, 1, 1))
    return pts


@piece(3200)
def braisier(e):
    """Sol brule, rayon 1 : croute noire, fentes et charbons ardents (ils brillent plus que la croute quand Glow monte)."""
    galette(e, '#5c4a44')
    for i in range(7):
        p = fissure(e, 2 * math.pi * i / 7 + .3, .12, lib.R.uniform(.7, .88), .011, ('#ffb040', '#ff9430')[i % 2])
        q = p[2]; tube([q, (q[0] * 1.25 - q[1] * .3, q[1] * 1.25 + q[0] * .3, .078)], [.009, .003], T('#ffa038'), e, res=2)
    for i in range(22):
        a = i * 2.39996; q = .92 * math.sqrt((i + .5) / 22); r = lib.R.uniform(.03, .06)
        bosse(e, q * math.cos(a), q * math.sin(a), .075, r, ('#5a4642', '#6e5048', '#ffa040')[i % 3], .7)


@piece(2800)
def dalle_glace(e):
    """Plaque de glace, rayon 1 : givre blanc sur les fentes et taches plus sombres."""
    galette(e, '#d3f0fc')
    for i in range(6):
        p = fissure(e, 2 * math.pi * i / 6 + .5, .06, lib.R.uniform(.6, .85), .013, '#ffffff', .068)
        q = p[3]; tube([q, (q[0] * 1.15 + q[1] * .3, q[1] * 1.15 - q[0] * .3, .078)], [.012, .004], T('#ffffff'), e, res=2)
    for i in range(20):  # petits tas de neige
        a = i * 2.39996 + .8; q = .9 * math.sqrt((i + .5) / 20); bosse(e, q * math.cos(a), q * math.sin(a), .064, lib.R.uniform(.02, .05), ('#ffffff', '#e8f8ff', '#a8d8f0')[i % 3], .6)


@piece(1900)
def jonc(e):
    """Cordelette de pate torsadee, rayon 1 : bord net d'une zone."""
    v = []; f = []; A = 192; B = 6
    for i in range(A):
        a = 2 * math.pi * i / A; q = .975 + .004 * math.sin(a * 5)
        for j in range(B):
            b = 2 * math.pi * j / B; u = .021 * (1 + .34 * math.sin(2 * b - a * 32))
            v.append(((q + u * math.cos(b)) * math.cos(a), (q + u * math.cos(b)) * math.sin(a), u * math.sin(b)))
            f.append((i * B + j, ((i + 1) % A) * B + j, ((i + 1) % A) * B + (j + 1) % B, i * B + (j + 1) % B))
    link(mesh(v, f), T('#f4f0ea'), e)


@piece(3000)
def mare(e):
    """Flaque epaisse, rayon 1, a teinter : colimacons clairs, creux sombres, grumeaux."""
    galette(e, '#d0cac2')
    for cx, cy, r, sens, c in ((.32, .3, .3, 1, '#f4f0ea'), (-.42, .12, .27, -1, '#d8d2ca'), (.12, -.48, .26, 1, '#f4f0ea'), (-.3, .62, .16, 1, '#a49e96'), (.64, -.2, .17, -1, '#a49e96'), (-.5, -.45, .2, 1, '#d8d2ca')):
        pts = [(cx + r * (1 - k / 11) * math.cos(sens * k * .95), cy + r * (1 - k / 11) * math.sin(sens * k * .95), .07) for k in range(10)]
        tube(pts, [.006, .016, .021, .024, .025, .025, .025, .024, .022, .02], T(c), e, res=2, wob=.008)
    for i in range(16):
        a = i * 2.39996 + .4; q = .9 * math.sqrt((i + .5) / 16); bosse(e, q * math.cos(a), q * math.sin(a), .068, lib.R.uniform(.02, .045), ('#ffffff', '#85807a', '#c8c2ba')[i % 3], .6)


@piece(800)
def bulle(e):
    """Bulle a teinter, rayon 0.5 : reflets en virgule, plis et grumeaux au pied."""
    sph((0, 0, 0), .47, T('#cfc8be'), e, wob=.07, seg=24)
    tube([(-.3, -.12, .3), (-.2, .1, .42), (-.02, .22, .42)], [.03, .07, .025], T('#ffffff'), e, res=3)
    sph((-.36, -.24, .12), .06, T('#ffffff'), e, seg=10)
    tube([(.2, -.38, -.1), (.4, -.12, -.02), (.4, .16, -.08)], [.02, .055, .02], T('#8a847c'), e, res=3)
    for i in range(7):
        bosse(e, .42 * math.cos(i * .9), .42 * math.sin(i * .9), -.2, .1, ('#a8a29a', '#e6e0d8')[i % 2])


@piece(800)
def croix_ornee(e):
    """Croix doree petrie, haute de 1 (Z), bras le long de Y : liseré clair, perle au centre, boules aux bouts."""
    box((0, 0, 0), (.2, .26, .86), T('#e8b040'), e, bevel=.07, wob=.06)
    box((0, 0, .05), (.2, .8, .26), T('#e8b040'), e, bevel=.07, wob=.06)
    for x in (-.11, .11):
        tube([(x, 0, -.34), (x, .01, 0), (x, 0, .36)], [.03, .045, .03], T('#fff0b8'), e, res=3)
        tube([(x, -.32, .05), (x, 0, .06), (x, .32, .05)], [.03, .045, .03], T('#fff0b8'), e, res=3)
        sph((x * 1.2, 0, .05), .1, T('#fff8e0'), e, seg=12)
    for y, z in ((0, .43), (0, -.43), (.4, .05), (-.4, .05)): bosse(e, 0, y, z, .12, '#ffd25a')


@piece(2000)
def couronne_flammes(e):
    n = 24
    for i in range(n):
        a = 2 * math.pi * (i + lib.R.uniform(-.25, .25)) / n; h = (.26, .15, .2)[i % 3]; q = .94
        for c, l, r in (('#ff7a40', 1, .04), ('#ffd060', .62, .047)):
            p = (q * math.cos(a), q * math.sin(a), 0); s = lib.R.uniform(-.04, .04)
            tube([p, (p[0] - s * p[1], p[1] + s * p[0], h * l * .5), (p[0] * 1.03 + s * p[1], p[1] * 1.03 - s * p[0], h * l)], [r, r * .8, r * .12], T(c), e, res=3)


@piece(1500)
def flamme_sol(e):
    """Flamme de sol, haute de 1 : pied jaune dodu, milieu orange, pointes rouges ; chaque ton reste visible d'en haut."""
    for x, y, h, k, cb in ((0, 0, 1, 1, .1), (.13, .1, .66, .7, -.12), (-.13, .06, .56, .66, .1), (.02, -.15, .48, .62, -.08)):
        for c, l, g in (('#ff6a38', 1, .1), ('#ffa040', .72, .125), ('#ffdc70', .42, .15)):
            H = h * l
            tube([(x, y, 0), (x + cb * .5 * l, y, H * .35), (x - cb * .4 * l, y + cb * .3, H * .7), (x + cb * l, y, H)], [g * k, g * k * 1.05, g * k * .6, g * k * .08], T(c), e, res=4, wob=.03)
    for i in range(6): bosse(e, .2 * math.cos(i * 1.05), .2 * math.sin(i * 1.05), .03, .06, ('#ffe9a0', '#ffb050')[i % 2])


@piece(1800)
def couronne_sacre(e):
    """Bord du sanctuaire : deux joncs dores, des perles et des rayons vers l'interieur."""
    bague(e, .96, .026, '#ffd25a', .003); bague(e, .74, .012, '#ffe9a8', .003)
    n = 24
    for i in range(n):
        a = 360 * i / n; ca, sa = math.cos(math.radians(a)), math.sin(math.radians(a))
        if i % 2: cyl((.93 * ca, .93 * sa, .005), .035, .004, .15, T('#ffc23c'), e, rot=(0, -90, a), seg=8, bevel=.004)
        else: sph((.96 * ca, .96 * sa, .02), .042, T('#fff6d8'), e, seg=14)


@piece(700)
def chevron(e):
    """Fleche au sol : large de 1 (Y), pointe vers +X. Boudin petri, nervure claire et coups d'ongle."""
    for s in (-1, 1): tube([(-.28, s * .44, 0), (-.03, s * .2, .02), (.19, s * -.02, .03)], [.1, .13, .12], T('#d2cbc2'), e, res=4, wob=.04, scale=(1, 1, .55))
    tube([(-.26, -.4, .04), (-.02, -.18, .07), (.17, 0, .08), (-.02, .18, .07), (-.26, .4, .04)], [.02, .04, .045, .04, .02], T('#ffffff'), e, res=3, wob=.02)
    for s in (-1, 1):
        for k in (.25, .55, .85):
            sph((.12 - .4 * k + .05, s * (.04 + .4 * k), .055), (.05, .018, .02), T('#8d857c'), e, seg=8, rot=(0, 0, s * 40))


@piece(700)
def fleche(e):
    """Fleche entiere, longue de 1.2 ; la pointe est a l'origine et regarde +X."""
    tube([(-1.12, 0, 0), (-.6, 0, .012), (-.12, 0, 0)], .04, T('#e4bc86'), e, res=3, wob=.008)
    cyl((-.24, 0, 0), .095, .006, .28, T('#eef2fa'), e, rot=(0, 90, 0), seg=8, smooth=False, bevel=.012)
    for a, c in ((90, '#f07a60'), (210, '#fff6e4'), (330, '#f07a60')):
        o = empty('p', e, (-.92, 0, 0), (a, 0, 0))
        poly([(-.2, .02), (.18, .02), (.2, .05), (.04, .17), (-.26, .19)], .04, T(c), o)


@piece(2000)
def tentacule(e):
    """Tentacule dresse, haut de 1, bout enroule vers +X, ventouses du meme cote."""
    pts = [(0, 0, -.05), (.05, 0, .25), (-.02, 0, .52), (.0, 0, .78), (.12, 0, .94), (.26, 0, .9), (.27, 0, .78)]
    rad = [.15, .125, .1, .078, .058, .04, .022]
    tube(pts, rad, T('#c088d4'), e, res=5, wob=.02)
    for z, x, r in ((.1, .13, .05), (.24, .165, .048), (.38, .115, .043), (.51, .075, .038), (.63, .06, .033), (.74, .068, .028)):
        for y in (-.045, .045):
            sph((x, y, z), (r * .55, r, r), T('#f3a9cc'), e, seg=10)
    for x, y, z in ((-.09, .07, .3), (-.12, -.03, .5), (-.07, .03, .68)):
        bosse(e, x, y, z, .035, '#a070b8')

# ---- pans de vague ----
# Un pan = un quartier de la nappe qui s'etale : crete a X = 0 (large de 1 m sur Y), traine jusqu'a X = -1, haut de 1.
# Le jeu en met une couronne et les etire du centre jusqu'a la limite (FArcFxPart::Vague).
def nappe_pan(e, prof, c, wob=.03):
    v = []; f = []; N = 9; n = len(prof)
    for j in range(N):
        t = j / (N - 1) * 2 - 1
        for x, z in prof:
            v.append((x - .05 * t * t * (1 + x), t * (.36 + .2 * (1 + x)), z * (1 + .1 * math.sin(t * 7 + x * 3))))
    for j in range(N - 1):
        for i in range(n):
            k = (i + 1) % n; f.append((j * n + i, j * n + k, (j + 1) * n + k, (j + 1) * n + i))
    f += [tuple(reversed(range(n))), tuple(range((N - 1) * n, N * n))]
    link(mesh(v, f), T(c), e, sub=1, wob=wob)


def boudin_pan(e, x, z, r, c, bosses=.05):
    """Boudin couche en travers du pan : un pli de la nappe."""
    l = .36 + .2 * (1 + x)
    tube([(x + lib.R.uniform(-bosses, bosses), y * l, z + lib.R.uniform(-.02, .03)) for y in (-1, -.5, 0, .5, 1)], [r * .7, r * lib.R.uniform(.9, 1.2), r, r * lib.R.uniform(.9, 1.2), r * .7], T(c), e, res=4, wob=.03)


@piece(3200)
def pan_feu(e):
    nappe_pan(e, [(-1, 0), (-.7, .08), (-.4, .2), (-.18, .42), (-.05, .5), (0, .3), (-.03, 0)], '#c8380e')
    for x, z, r, c in ((-.86, .05, .05, '#8a2410'), (-.68, .1, .07, '#b8300e'), (-.5, .18, .08, ROUGE), (-.33, .29, .09, ORANGE), (-.17, .42, .1, JAUNE), (-.07, .3, .09, JAUNE)):
        boudin_pan(e, x, z, r, c)
    for y, x, h, r, b in ((-.42, -.16, .4, .12, .08), (-.16, -.1, .56, .15, -.06), (.1, -.18, .44, .13, .07), (.36, -.1, .52, .14, -.07), (-.3, -.46, .24, .09, .05), (.2, -.5, .28, .1, -.05)):
        z = .38 if x > -.3 else .16
        tube([(x, y, z), (x - .04, y + b * .5, z + h * .4), (x + .02, y + b, z + h * .8), (x + .09, y + b * .4, z + h * 1.1)], [r, r * .95, r * .6, r * .08], T(ORANGE if r > .11 else ROUGE), e, res=4, wob=.03)
        tube([(x - .01, y + b * .8, z + h * .62), (x + .03, y + b, z + h * .85), (x + .1, y + b * .35, z + h * 1.16)], [r * .6, r * .66, r * .08], T(ROUGE if r > .11 else '#a82a10'), e, res=4, wob=.02)
    petrir(e, .015, .02, 10, .1, .03, 3.2)


def bruit_rond(x, y, fx, fy, k=0.):
    """Bruit qui se repete d'un pan a l'autre (pas de 1 / 1.22 m, voir AddWave) : aucun raccord visible sur la crete."""
    from mathutils import noise
    u = 2 * math.pi * y * 1.22; r = fy / 1.22 / (2 * math.pi)
    return noise.noise(Vector((r * math.cos(u) + k, r * math.sin(u), x * fx + k)))


@piece(3400)
def pan_eau(e):
    """Houle lisse d'un seul morceau : dos rond, crete qui s'enroule, mousse gonflee dans la meme pate. Rien de rapporte dessus :
    toute piece posee s'etire avec le pan et devient une pointe. Les couleurs sont peintes par peindre_eau."""
    prof = [(-1, 0), (-.9, .025), (-.78, .075), (-.66, .15), (-.54, .25), (-.42, .38), (-.31, .53), (-.21, .68), (-.12, .8), (-.03, .85), (.04, .8), (.06, .69), (.02, .58), (-.04, .46), (-.06, .3), (-.03, .14), (.02, 0)]
    N = 25; n = len(prof); v = []; f = []
    for j in range(N):
        t = j / (N - 1) * 2 - 1
        for i, (x, z) in enumerate(prof):
            y = t * (.36 + .2 * min(1, 1 + x))
            u = 2 * math.pi * y * 1.22
            houle = .03 * math.sin(u + x * 5) * min(1, z * 3)
            # bourrelets de mousse : bosses rondes, creux doux entre elles
            m = max(0, min(1, (z - .5) / .25)) * (.05 + .05 * math.sin(u + 1.3 * math.sin(x * 24)) * math.sin(x * 30 + 1.2 * math.sin(u)) + .02 * math.sin(u * 2 - x * 17))
            v.append((x + m * .2 - .045 * t * t * (1 + x), y, max(0, z + houle + m) if 0 < i < n - 1 else 0))
    for j in range(N - 1):
        for i in range(n - 1): f.append((j * n + i, j * n + i + 1, (j + 1) * n + i + 1, (j + 1) * n + i))
    link(mesh(v, f), T('#ffffff'), e, sub=1)
    petrir(e, .0, .0, 4, .13, .012, 2.4)


def peindre_eau(d):
    """Degrade du bleu au turquoise vers la crete, puis dentelle d'ecume. d[0] = (x, hauteur, y)."""
    tons = [lib.lin(h) for h in ('#5c9ad6', '#7cbcec', '#aee4f6', '#ffffff')]
    def fondu(a, b, k): k = max(0, min(1, k)); k = k * k * (3 - 2 * k); return [p + (q - p) * k for p, q in zip(a, b)]
    for p, c in zip(d[0], d[3]):
        x, z, y = p; w = bruit_rond(x, y, 4.5, 1.6) * .16
        t = fondu(tons[0], tons[1], (x + .95 + w) / .45); t = fondu(t, tons[2], (x + .5 + w) / .4)
        ecume = (z - .66 + .1 * bruit_rond(x, y, 8, 2.6, 3)) / .1
        dentelle = (.07 - abs(bruit_rond(x + w * .3, y, 9, 2.6, 9))) / .06 * max(0, min(1, (x + .8) / .3)) * .4
        t = fondu(t, tons[3], max(ecume, min(.55, dentelle)))
        k = .8 + .2 * min(1, max(c[0], c[1], c[2]))
        for j in range(3): c[j] = min(1, t[j] * k)
    # le jeu etire le pan deux fois plus en longueur : on resserre la texture d'autant, sinon l'eau a l'air brossee
    for i, (p, uv) in enumerate(zip(d[0], d[2])):
        if abs(abs(uv[0]) - abs(p[0]) * 2) < 1e-3: d[2][i] = (uv[0] * 2.2, uv[1])
    return d

@piece(2600)
def pan_choc(e):
    """Pate soulevee par un choc : plaques qui se chevauchent, crete dechiree. Claire, le jeu la teinte."""
    nappe_pan(e, [(-1, 0), (-.7, .09), (-.42, .22), (-.2, .46), (-.06, .62), (0, .4), (-.03, 0)], '#b89a8a')
    # ecailles en quinconce, de tailles inegales : des rangees droites feraient des anneaux une fois les pans cote a cote
    for i in range(15):
        x = -.82 + .72 * ((i * .618) % 1); q = (x + .82) / .72
        y = (-.9 + 1.8 * ((i * .3819 + .1) % 1)) * (.36 + .2 * (1 + x)); z = .02 + .36 * q * q; h = (.18 + .3 * q) * lib.R.uniform(.75, 1.25)
        tube([(x - .1, y, z), (x, y + .02, z + h * .55), (x + .09, y + lib.R.uniform(-.06, .06), z + h)], [.13, .125, .04], T(('#c8ac9c', '#a88a7c', '#d8c2b4')[i % 3]), e, res=3, wob=.04)
    for y, h in ((-.44, .4), (-.15, .5), (.14, .38), (.42, .46)):
        tube([(-.14, y, .32), (-.06, y + .03, .32 + h * .55), (.0, y - .04, .32 + h)], [.15, .15, .04], T(BLANC), e, res=3, wob=.04)
    petrir(e, .02, .028, 10, .1, .035, 3.2)


# ---- musicien : notes, pinata et piste de danse ----
@piece(420)
def note(e):
    """Croche, face a -X (la camera). Claire, le jeu la teinte."""
    sph((0, -.12, -.33), (.13, .2, .15), P(), e, rot=(24, 0, 0), wob=.02, seg=16)
    tube([(0, .05, -.3), (0, .055, .1), (0, .05, .46)], [.07, .065, .075], P(), e, res=3, wob=.01)
    tube([(0, .05, .44), (0, .2, .3), (0, .33, .14), (0, .27, -.06)], [.075, .085, .06, .012], P(), e, res=4, wob=.01)


@piece(620)
def croches(e):
    """Deux croches liees, face a -X."""
    for y, z in ((-.33, -.36), (.2, -.28)):
        sph((0, y, z), (.12, .17, .13), P(), e, rot=(24, 0, 0), wob=.02, seg=16)
        tube([(0, y + .14, z + .03), (0, y + .145, z + .4), (0, y + .14, z + .72)], [.065, .06, .065], P(), e, res=3, wob=.01)
    tube([(0, -.21, .35), (0, .07, .42), (0, .36, .44)], [.09, .085, .09], P(), e, res=4, wob=.01)


@piece(3800)
def pinata(e):
    """Petit ane en papier frise, une bande de couleur par rang, pendu a sa ficelle. Deja colore."""
    C = ['#e8345a', '#ffb02a', '#1fb09a', '#f06ab8', '#7cc23a', '#f4722a']
    # corps : anneaux franges, du derriere vers le poitrail
    for i in range(7):
        x = -.36 + .115 * i; r = .2 + .05 * math.sin(math.pi * (i + .6) / 7.2)
        lathe([(.0005, -.075), (r * .92, -.075), (r * 1.08, .03), (r * .9, .075), (.0005, .08)], T(C[i % 6]), e, seg=18, rot=(0, 90, 0), loc=(x, 0, 0), wob=.03)
    for k, (x, y) in enumerate(((-.27, -.13), (-.27, .13), (.24, -.13), (.24, .13))):
        for j in range(3):
            lathe([(.0005, 0), (.1, 0), (.075, .13), (.0005, .13)], T(C[(j * 2 + k) % 6]), e, seg=12, loc=(x, y, -.5 + .11 * j), wob=.025)
    # cou, tete, museau
    for j in range(3):
        sph((.36 + .065 * j, 0, .14 + .11 * j), (.15, .13, .1), T(C[(j + 2) % 6]), e, wob=.04, seg=16)
    sph((.6, 0, .44), (.2, .155, .15), T('#1fb09a'), e, rot=(0, 18, 0), wob=.03, seg=18)
    sph((.77, 0, .36), (.11, .125, .11), T('#ffe39a'), e, wob=.03, seg=16)
    for q in (-1, 1):
        sph((.68, q * .125, .5), (.045, .035, .055), T('#ffffff'), e, wob=0, seg=12)
        sph((.71, q * .15, .5), (.022, .018, .032), T('#1c1420'), e, wob=0, seg=10)
        sph((.86, q * .05, .39), (.02, .02, .024), T('#8a3a2a'), e, wob=0, seg=8)
        tube([(.5, q * .09, .55), (.44, q * .15, .7), (.4, q * .19, .86)], [.05, .065, .012], T('#f06ab8'), e, res=4, wob=.02)
    for j in range(5):
        sph((.5 - .07 * j, 0, .62 - .1 * j), (.06, .045, .075), T(C[(j * 5) % 6]), e, wob=.05, seg=10)
    tube([(-.44, 0, .05), (-.58, 0, .02), (-.62, 0, -.16)], [.04, .035, .07], T('#e8345a'), e, res=4, wob=.04)
    tube([(0, 0, .2), (.02, 0, .8), (0, 0, 2.6)], [.022, .02, .02], T('#d8c090'), e, res=2, wob=.01)
    for q in (-1, 1):
        tube([(0, 0, .3), (.02, q * .13, .4), (0, q * .15, .25)], [.03, .05, .02], T('#ffb02a'), e, res=3, wob=.02)


@piece(360)
def bonbon(e):
    """Bonbon dans son papier. Clair, le jeu le teinte."""
    sph((0, 0, 0), (.24, .2, .2), P(), e, wob=.03, seg=14)
    for q in (-1, 1):
        lathe([(.03, 0), (.05, .06), (.19, .24), (.16, .25), (.0005, .12)], P(), e, seg=10, rot=(0, q * 90, 0), loc=(q * .19, 0, 0), wob=.05)


@piece(1500)
def piste(e):
    """Piste de danse ronde, rayon 1 : dalles de pate de toutes les couleurs. Deja coloree, plate."""
    C = ['#8f2f45', '#a8752a', '#1f6f66', '#98502a', '#8a4470', '#54782f']
    lathe([(.0005, 0), (1., 0), (1.02, .02), (.98, .035), (.0005, .035)], T('#3a2028'), e, seg=40, wob=.004)
    lathe([(.0005, .03), (.17, .03), (.16, .065), (.0005, .07)], T('#b89a58'), e, seg=16, wob=.005)
    for a, b, n in ((.2, .44, 6), (.47, .7, 12), (.73, .95, 18)):
        for i in range(n):
            u, v = 2 * math.pi * (i + .06) / n, 2 * math.pi * (i + .94) / n
            pts = [(r * math.cos(t), r * math.sin(t)) for r, t in ((a, u), (b, u), (b * 1.015, (u + v) / 2), (b, v), (a, v), (a, (u + v) / 2))]
            poly(pts, .035, T(C[(i + int(a * 10)) % 6]), e, loc=(0, 0, .045), rot=(-90, 0, 0), bevel=.008)


for n_, t_ in (('pan_feu', ((1.35, .62, .5), (.62, .4, .5))), ('pan_choc', ((.72, .66, .64), (1.2, 1.18, 1.15)))):
    RETOUCHE[n_] = marbrer(*t_, vert=.62 if n_ == 'pan_feu' else 9.)
RETOUCHE['pan_eau'] = peindre_eau


def retourner(d):
    """Les faces regardent vers l'interieur : de la camera, on ne voit que le fond de la coque, donc un trait autour de la piece."""
    P_, N, U, C, I = d
    return P_, [(-a, -b, -c) for a, b, c in N], U, C, [i for k in range(0, len(I), 3) for i in (I[k], I[k + 2], I[k + 1])]


RETOUCHE['balle_contour'] = retourner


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
    d = RETOUCHE.get(nom, lambda x: x)(d)
    os.makedirs(SORTIE, exist_ok=True)
    EX.glb(os.path.join(SORTIE, nom + '.glb'), [(nom, None, Vector(), d)])
    print('PIECE', nom, len(d[4]) // 3, 'triangles')
    for z, r in ((.06, .15), (.17, .137), (.31, .125), (.45, .11), (.58, .098), (.7, .086)):
        tube([(-.02 + r * 1.02 * math.cos(a) + (.02 if .1 < z < .4 else 0), r * 1.02 * math.sin(a), z + .015 * math.sin(a * 2)) for a in (1.2, 2.1, 3.14, 4.2, 5.1)], [.006, .016, .02, .016, .006], T('#9460ac'), e, res=2)


if __name__ == '__main__':
    a = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
    for n in (a[0].split(',') if a else PIECES):
        exporter(n)
    print('KIT OK')
