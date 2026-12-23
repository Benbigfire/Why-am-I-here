# Effets d'attaque sculptes en pate a modeler (memes outils que les personnages).
# Usage : blender -b -P effets.py -- <dossier de Art/source> <image.png> [largeur hauteur echantillons]
import sys
A = sys.argv[sys.argv.index('--') + 1:]
sys.path.insert(0, A[0])
from lib import *
import lib

ROUGE, ORANGE, JAUNE, CREME = '#c8321a', '#f0701c', '#ffb92e', '#ffe9a0'
FUMEE, FUMEE2 = '#5b5560', '#7d7680'
CL = {}


def argile(hexc, lueur=0., rough=.7):
    """Pate a modeler : couleur tachee, bosses de doigts, et une lueur interieure qui garde le relief."""
    k = (hexc, lueur, rough)
    if k in CL:
        return CL[k]
    m = mat(hexc, rough, wear=.35, bump=.45, scale=4.5).copy()
    b = m.node_tree.nodes['Principled BSDF']
    b.inputs['Emission Color'].default_value = (*lin(hexc), 1)
    b.inputs['Emission Strength'].default_value = lueur * .5
    CL[k] = m
    return m


def langue(p, d, l, r, m, parent, courbe=.25, wob=.03):
    """Une langue de pate : ventrue en bas, effilee et recourbee au bout."""
    d = Vector(d).normalized()
    c = d.cross(Vector((0, 1, .3))).normalized() * (R.choice((-1, 1)) * courbe * l)
    p = Vector(p)
    pts = [p, p + d * l * .3 + c * .35, p + d * l * .65 - c * .15, p + d * l + c * .7]
    return tube([tuple(q) for q in pts], [r * .75, r, r * .55, r * .07], m, parent, res=6, wob=wob)


def boule(p, r, m, parent, wob=.06, sc=(1, 1, 1)):
    return sph(p, tuple(r * s for s in sc), m, parent, wob=wob, seg=28)


def boule_de_feu(loc=(0, 0, 0), yaw=0):
    e = empty('boule_feu', None, loc, (0, 0, yaw))
    boule((0, 0, 0), .42, argile(ORANGE, .9), e)
    boule((.13, -.1, .06), .34, argile(JAUNE, 1.3), e)
    boule((.24, -.2, .1), .2, argile(CREME, 1.8), e)
    for i in range(9):  # flammes couchees vers l'arriere
        a = 2 * math.pi * i / 9
        y, z = math.cos(a) * .27, math.sin(a) * .27
        langue((-.08, y, z), (-1, y * .7, z * .7 + .12), R.uniform(.6, .95), .17, argile(ORANGE if i % 2 else ROUGE, .7), e)
    for i in range(5):
        a = 2 * math.pi * i / 5 + .4
        langue((-.2, math.cos(a) * .12 - .1, math.sin(a) * .14), (-1, 0, .1), .8, .13, argile(JAUNE, 1.1), e)
    for x, r, c in ((-1.15, .15, FUMEE), (-1.42, .11, FUMEE2), (-1.62, .07, FUMEE)):
        boule((x, R.uniform(-.1, .1), .12 + R.uniform(-.08, .12)), r, argile(c), e)
    return e


def explosion(loc=(0, 0, 0)):
    e = empty('explosion', None, loc)
    for i in range(13):
        a = 2 * math.pi * i / 13
        langue((math.cos(a) * .2, math.sin(a) * .2, .1), (math.cos(a), math.sin(a), R.uniform(.35, .9)), R.uniform(.75, 1.05), .2, argile(ROUGE if i % 2 else ORANGE, .7), e)
    for i in range(8):
        a = 2 * math.pi * i / 8 + .2
        langue((math.cos(a) * .1, math.sin(a) * .1, .25), (math.cos(a) * .7, math.sin(a) * .7, 1), .8, .17, argile(JAUNE, 1.1), e)
    boule((0, 0, .38), .3, argile(CREME, 1.6), e)
    for i in range(9):
        a = 2 * math.pi * i / 9 + .3
        boule((math.cos(a) * .95, math.sin(a) * .95, .12), R.uniform(.13, .24), argile(R.choice((FUMEE, FUMEE2))), e)
    for i in range(12):  # miettes de braise
        a = R.uniform(0, 6.28); d = R.uniform(.9, 1.4)
        boule((math.cos(a) * d, math.sin(a) * d, R.uniform(.3, 1.1)), R.uniform(.03, .06), argile(JAUNE, 1.4), e, wob=.02)
    return e


def fleche(loc=(0, 0, 0), yaw=0, pointe='#7fdcf5', plume='#d8f4ff', glace=True):
    e = empty('fleche', None, loc, (0, 0, yaw))
    tube([(-.85, 0, 0), (0, 0, .015), (.7, 0, 0)], .045, argile('#8a5a30'), e, wob=.015)
    cyl((.62, 0, 0), .15, .01, .42, argile(pointe, .8 if glace else 1.), e, rot=(0, 90, 0), seg=6 if glace else 24, smooth=not glace)
    for a in (90, 210, 330):
        o = empty('p', e, (-.72, 0, 0), (a, 0, 0))
        poly([(-.24, .03), (.1, .03), (.2, .05), (.02, .2), (-.3, .23)], .04, argile(plume, .2), o)
    if glace:
        for i in range(8):
            a = i * 2.4; x = .5 - i * .17
            langue((x, 0, 0), (-1, math.cos(a), math.sin(a)), R.uniform(.24, .36), .055, argile('#a8ecff', .7), e, courbe=0, wob=0)
    return e


def coup(loc=(0, 0, 0), yaw=0, c1='#e8b060', c2='#fff0cc'):
    """Croissant de pate etire : epais au milieu, pointu aux bouts, avec des filets etires derriere."""
    e = empty('coup', None, loc, (0, 0, yaw))
    for r, w, z, m, a0, a1 in ((1.15, .17, 0, argile(c1, .55), -62, 66), (1.24, .09, .07, argile(c2, 1.2), -50, 70),
                               (.9, .06, .03, argile(c1, .4), -45, 40), (.72, .035, .02, argile(c2, .5), -30, 25)):
        n = 11; pts = []; rad = []
        for i in range(n):
            t = i / (n - 1); a = math.radians(a0 + (a1 - a0) * t)
            pts.append((math.cos(a) * r, math.sin(a) * r, z)); rad.append(max(.004, w * math.sin(math.pi * t ** 1.5) ** .8))
        tube(pts, rad, m, e, res=6, wob=.03, scale=(1, 1, .55))
    for i in range(5):
        a = math.radians(R.uniform(20, 75)); d = R.uniform(1.4, 1.6)
        boule((math.cos(a) * d, math.sin(a) * d, .1), R.uniform(.03, .06), argile(c2, 1.), e, wob=.02)
    return e


def eclair(loc=(0, 0, 0)):
    e = empty('eclair', None, loc)

    def trait(p0, p1, n, amp, r, m):
        p0, p1 = Vector(p0), Vector(p1); q = p0
        for i in range(1, n + 1):
            p = p0.lerp(p1, i / n)
            if i < n:
                p += Vector(((-1) ** i * amp, R.uniform(-.06, .06), R.uniform(-.05, .05)))
            k = 1 - .55 * i / n
            tube([tuple(q), tuple((q + p) / 2), tuple(p)], [r * k * 1.05, r * k, r * k * .95], m, e, wob=.02)
            boule(tuple(p), r * k * 1.05, m, e, wob=.0)
            q = p
    trait((.1, 0, 2.3), (0, 0, .1), 6, .2, .12, argile('#ffd23c', 1.3))
    trait((-.18, 0, 1.2), (-.75, -.1, .55), 3, .1, .055, argile('#fff0a0', 1.4))
    trait((.2, 0, 1.55), (.7, -.1, 1.), 3, .09, .05, argile('#fff0a0', 1.4))
    for i in range(9):
        a = 2 * math.pi * i / 9
        langue((0, 0, .08), (math.cos(a), math.sin(a), .25), R.uniform(.35, .6), .08, argile('#ffe26a', 1.2), e, courbe=.05, wob=.01)
    return e


def glace(loc=(0, 0, 0)):
    e = empty('glace', None, loc)
    for i in range(13):
        a = i * 2.399; d = .09 * math.sqrt(i) * 2.1
        h = 1.25 * (1 - .06 * i) * R.uniform(.75, 1.1)
        cyl((math.cos(a) * d, math.sin(a) * d, 0), .17 - .004 * i, .015, h, argile(R.choice(('#5cc4ec', '#8fe2fa', '#cdf5ff')), .4, .35), e,
            rot=(-math.sin(a) * d * 48, math.cos(a) * d * 48, i * 40), seg=6, smooth=False, bevel=.02)
    return e


def vague(loc=(0, 0, 0), yaw=0):
    e = empty('vague', None, loc, (0, 0, yaw))
    prof = [(-.75, .02), (-.35, .3), (-.05, .75), (.3, .98), (.62, .85), (.6, .6), (.4, .68), (.22, .5), (.22, .2), (.4, .02)]
    v = []; f = []; N = 15; P = len(prof)
    for j in range(N):
        t = j / (N - 1); s = math.sin(math.pi * (.08 + .84 * t)) ** .7
        for x, z in prof:
            v.append((x * s + .25 * math.cos((t - .5) * 2.6) - .2, (t - .5) * 2.1, max(0, z * s + .05 * math.sin(t * 19) * z)))
    for j in range(N - 1):
        for i in range(P):
            k = (i + 1) % P; f.append((j * P + i, j * P + k, (j + 1) * P + k, (j + 1) * P + i))
    f += [tuple(reversed(range(P))), tuple(range((N - 1) * P, N * P))]
    link(mesh(v, f), argile('#2a78d8', .3, .4), e, sub=2, wob=.04)
    for j in range(13):  # ecume : boulettes blanches sur la crete
        t = (j + .5) / 13; s = math.sin(math.pi * (.08 + .84 * t)) ** .7
        boule((.36 * s + .25 * math.cos((t - .5) * 2.6) - .2, (t - .5) * 2.1, .96 * s), R.uniform(.09, .14), argile('#eaf6ff', .25), e, wob=.03)
    return e


def planche(img, w, h, spp):
    reset(); CL.clear()
    # deux rangees, vues comme dans le jeu, sur un sol de donjon sombre
    boule_de_feu((-2.9, 1.5, .85), -14)
    explosion((.2, 1.7, .1))
    eclair((3.2, 1.7, 0))
    fleche((-3.5, -1.3, .6), -10)
    fleche((-3.2, -2.1, .55), -10, '#ff8a2a', '#c8321a', False)
    coup((-1.75, -1.6, .45), -20)
    glace((1.3, -1.6, 0))
    vague((3.35, -1.6, 0), -35)
    pierre = mat('#3a3a48', .9)
    for x in range(-6, 7):
        for y in range(-4, 6):
            box((x * 1.25 + (y % 2) * .6, y * 1.25, -.1 + R.uniform(-.025, .025)), (1.18, 1.18, .2), pierre, None, bevel=.05, wob=.03)
    for p, c, en in (((-2.4, .8, 1.8), '#ff8a30', 120), ((.2, .9, 1.7), '#ff8a30', 130), ((3, .9, 1.6), '#ffd860', 90),
                     ((1.3, -2.6, 1.5), '#8fdcff', 50), ((-1., -2.4, 1.5), '#ffdca0', 50)):
        plight(p, c, en, .3)
    area((-5, -6, 8), (0, 0, 0), '#ffd9b0', 420, 4)
    area((6, 5, 7), (0, 0, 0), '#6f8cff', 380, 4)
    camera((0, -9.2, 8.3), (0, .05, .35), fov=46)
    s = bpy.context.scene
    render(img, w, h, spp, amb='#2a3050', ambs=.4, glare=False)


if __name__ == '__main__':
    n = [int(x) for x in A[2:5]] + [1000, 620, 24][len(A[2:5]):]
    planche(A[1], *n)
    print('IMAGE OK', A[1])
