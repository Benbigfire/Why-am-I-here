"""Une image d'un moment de l'entremonde, au style du jeu (BD avec empreintes), avec les caméras, le décor et le texte même des matières du jeu (Art/source/entre_*.hlsl).
g++ -std=c++20 -O2 -I../../Source/Arcanes verif_entremonde.cpp -o /tmp/verif_entremonde
python3 image.py sortie.png moment secondes [largeur] [qualité] [heros]      moments : aspire spirale nuit reveil marche sommeil reve lever recolte table couleurs
Demande bpy, numpy, pillow, OpenEXR et les modèles de Art/bd : voir LISEZMOI.md. L'éclairage n'est pas celui d'Unreal."""
import os, sys, json, math, subprocess
ICI = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, os.path.join(ICI, '..', '..', 'Art', 'source', 'parodies'))
import base as B
from base import *
import numpy as np
from PIL import Image
A = sys.argv[1:]; sortie, moment, t = A[0], A[1], float(A[2]); W = int(A[3]) if len(A) > 3 else 1280; Q = int(A[4]) if len(A) > 4 else 24; H = W * 9 // 16 // 2 * 2
J = json.loads(subprocess.run(['/tmp/verif_entremonde', 'json', moment, str(t)], capture_output=True, text=True, check=True).stdout)
HEROS = A[5] if len(A) > 5 else 'guerrier' if moment == 'aspire' else 'neutre'
neuf(); S = B.S; ici = lambda p: Vector((p[1], p[0], p[2])) / 100
TUNNEL, RIVIERE, PAGE = (J['monde'] == k for k in (1, 2, 3)); tour_ = moment == 'aspire'
hexa = lambda c: '#%02x%02x%02x' % tuple(c)
BASE = Vector(J['base'])
fond(lin('#46507f') if tour_ else lin('#8d7ad0') if TUNNEL else lin('#5a4bb0') if RIVIERE else lin('#fff6ea'), .9)
CIEL, NUIT, EAU, MUR, BLANC, ETOILE = range(20, 26)   # numéros d'objet : quelle matière du jeu peindre sur l'image


def numero(o, n): o.pass_index = n; return o


def modele(nom, ou, tourne=0., ech=1., perso=False, **k):
    O = charge(nom, ou=ici(ou), rz=tourne, ech=ech, perso=perso, **k); return O


# le héros
x, y, z, yaw, pitch, roll, couche = J['heros']; f = J['flotte']; r_ = J['leve']; s = lambda p, d=0: math.sin(6.2832 * J['horloge'] / p + d)
pose = {'bras_g': (-60, 40, 0), 'bras_d': (-50, -50, 0), 'jambe_g': (25, 0, 0), 'jambe_d': (-20, 0, 0)} if tour_ else \
    {'bras_g': (0, f * (62 + 10 * s(4.4, 1)), 0), 'bras_d': (0, -f * (62 + 10 * s(4.1, 3)) * (1 - r_) - 168 * r_, 0), 'jambe_g': (f * 14 * s(4.2), 0, 0), 'jambe_d': (f * 14 * s(4.6, 2.4), 0, 0)} if f else {}
O = modele(HEROS, (x + BASE.x, y + BASE.y, z), 90 - yaw + 90, perso=True, visage='peur' if tour_ else 'content' if f or couche > .3 else 'neutre', pose=pose, cache=('arme', 'bouclier') if HEROS != 'neutre' and not tour_ else ())
r = O['racine']; Rz = r.rotation_euler.to_matrix(); c = Vector((0, 0, .8 if f or tour_ else 0))
R = Rz @ Matrix.Rotation(math.radians(-pitch + (0 if f else -84 * couche)), 3, 'X') @ Matrix.Rotation(math.radians(-roll), 3, 'Y')
r.rotation_euler = R.to_euler(); r.location = r.location + c - R @ c + Vector((0, 0, .42 * couche))
# le décor
rien = mat('#000000', 1.)
if TUNNEL:
    def paroi(u, v):
        a = 2 * math.pi * u; d = v ** 1.5 * 95 - 6; q = 6.8 + .8 * math.sin(d * .22 + a); k = min(1, max(0, d / 20))
        return ici((d * 100, (q * math.cos(a) + .9 * math.sin(d * .045) * k) * 100, 1000 + (q * math.sin(a) + .6 * math.sin(d * .06) * k) * 100))
    numero(nappe(paroi, rien, 84, 150), MUR); numero(boule(ici(J['nuit']), 9., rien, seg=64), NUIT)
if RIVIERE:
    numero(boite((0, 0, -.65), (228, 228, .1), rien, biseau=0), EAU)
    if moment != 'nuit': modele('entre_ile', (0, 0, 0), doux=0)
if PAGE:
    def sol(u, v):
        large = lambda k: 114 * (2 * k - 1) * (.25 + .75 * (2 * k - 1) ** 2)
        X, Y = large(u) * 100, large(v) * 100; k = min(1, max(0, (math.hypot(X, Y) - 2000) / 5000)); k = k * k * (3 - 2 * k)
        return ici((X, Y, -3 + 90 * k * (1 + math.sin(Y * .00074 + X * .00029))))
    numero(nappe(sol, mat('#e3a057', .9), 70, 70), BLANC)
    for nom, X, Y, Z, turn, p, q, taille, large, haut in J['decor']:
        O = modele(nom, (X, Y, Z), 0, doux=0); r = O['racine']; m = [o for k, o in O.items() if k != 'racine' and o.type == 'MESH']
        g = taille / max(max(o.dimensions) for o in m); r.scale = (g * large, g * large, g * haut); r.rotation_euler = (math.radians(p), math.radians(q), math.radians(turn))
        for o in m: numero(o, BLANC)
on, X, Y, Z, e, tour_t = J['trou']
if on:
    r = modele('entre_trou', (X, Y, Z), 90 - tour_t, e, doux=0)['racine']; r.rotation_euler = (Vector((0, 0, 1)).rotation_difference(ici((.601, -.214, .770)).normalized()).to_matrix() @ r.rotation_euler.to_matrix()).to_euler()
    lampe(ici((X, Y, Z + 900)), ici((0, 0, 0)), 22000, 6., '#fff0d0')
on, X, Y, Z, tour_p = J['pot']
if on: modele('entre_pot', (X, Y, Z), -tour_p, doux=0)
for X, Y, Z, rx, rz, *rgb in J['etoiles']: numero(boule(ici((X, Y, Z)), rx / 100, rien, seg=10), ETOILE)
for X, Y, Z, rx, rz, *rgb in J['nuages']: boule(ici((X, Y, Z)), (rx / 100, rx / 100, rz / 100), mat(hexa(rgb), .95, .3), seg=28)
for X, Y, Z, rx, rz, *rgb in J['boules']: boule(ici((X, Y, Z)), rx / 100, mat(hexa(rgb), .7, 1.2 if RIVIERE and moment != 'reve' else .25), seg=28)
# lumière et caméra
lampe((0, 0, 0), (.35, .5, -1) if not tour_ else (.3, .3, 1), 1.4 if tour_ else 1.2 if RIVIERE else 2., .06, '#fff0dc', 'SUN')
if tour_: lampe((0, 0, 0), (.35, .8, -1), 2.2, .1, '#aab8ff', 'SUN')
fo = math.radians(J['fov']); camera(ici(Vector(J['oeil']) + BASE), ici(Vector(J['vise']) + BASE), 18 / math.tan(math.atan(math.tan(fo / 2) * 9 / 16)), J['roulis']); cam = S.camera; cam.data.clip_end = 600
S.view_settings.view_transform = 'Standard'


def peindre(d):
    """les matières de l'entremonde, à la place des objets numérotés : le texte même que lit Unreal"""
    import encre as E
    un = lambda a: a[..., :1] if a.ndim == 3 else a[..., None]; v = E.v
    n = np.rint(un(d['Object Index.X'])); d['Object Index.X'] = (n[..., 0] == 1).astype('f4'); h, w = n.shape[:2]
    prof = un(d['Depth.Z']); bpy.context.view_layer.update(); M = np.array(cam.matrix_world); g = h / 2 / (cam.data.lens / 18); yy, xx = np.mgrid[:h, :w].astype('f4')
    rayon = np.stack([(xx + .5 - w / 2) * g / (h / 2) / (h / 2), -(yy + .5 - h / 2) * g / (h / 2) / (h / 2), -np.ones((h, w))], -1) @ M[:3, :3].T
    loin_ = prof > 1e4; P = M[:3, 3] + rayon * np.where(loin_, 115 / np.linalg.norm(rayon, axis=-1, keepdims=True), prof); P = np.stack([P[..., 1], P[..., 0], P[..., 2]], -1) * 100   # repère du jeu
    C, Al = d['Combined'], d['Diffuse Color']; force = 1.35

    def pose_(masque, coul):
        C[..., :3] = np.where(masque, np.asarray(coul), C[..., :3]); Al[..., :3] = np.where(masque, 0, Al[..., :3])
    ciel = lambda a, b, part, f_: E.executer(dict(P=v(P), Couleur=v(lin(a)), Couleur2=v(lin(b)), Part=part, Force=f_), 'entre_ciel.hlsl')
    if TUNNEL:
        D = P[..., :1] / 100; k = np.clip(D / 20, 0, 1); a = np.arctan2(P[..., 2:] / 100 - 10 - .6 * np.sin(D * .06) * k, P[..., 1:2] / 100 - .9 * np.sin(D * .045) * k)
        U = np.concatenate([(a / 6.2832) % 1, np.clip((D + 6) / 95, 0, 1) ** (1 / 1.5)], -1)
        pose_(n == MUR, E.executer(dict(U=v(U), Temps=J['horloge'], Force=force), 'entre_spirale.hlsl')); pose_(n == NUIT, np.array(lin('#15123c')))
    if RIVIERE: pose_(n == EAU, E.executer(dict(P=v(P), Temps=J['horloge'], Force=force * J['lumiere']), 'entre_nuit.hlsl')); pose_(loin_, ciel('#15123c', '#15123c', 0., force))
    if PAGE:
        pose_(loin_, ciel('#fbf5ea', '#7cc9d6', J['ciel'], force * 1.5))
        ici_ = np.asarray(E.executer(dict(P=v(P), Centre=v([*J['spot'], 0]), Rayon=J['rayon']), 'entre_page.hlsl')); av = np.maximum(Al[..., :3], 1e-3); ap = np.where(ici_ > .5, Al[..., :3], np.array([.905, .855, .76])); p = n == BLANC
        C[..., :3] = np.where(p, C[..., :3] / av * ap + .25 * ap, C[..., :3]); Al[..., :3] = np.where(p, ap, Al[..., :3])
    pose_(n == ETOILE, np.array([2., 1.84, 1.44]))


rend(sortie, W, H, Q, 1., retouche=peindre)
im = np.asarray(Image.open(sortie).convert('RGB')).astype('f4'); h, w = im.shape[:2]; *vc, va = J['voile']; im = im * (1 - va) + np.array(vc) * va; e = J['yeux']
if e < .99:   # paupières
    yy, xx = np.mgrid[:h, :w]; u = (xx / w - .5) * 2; q = np.abs(yy / h - .5) * 2; m = np.clip((e * (1.5 + e ** 4) * np.sqrt(np.maximum(0, 1.25 - u * u)) - q) / .12, 0, 1)[..., None]; im = im * m + np.array([38, 20, 30]) * (1 - m)
Image.fromarray(im.clip(0, 255).astype('u1')).save(sortie)
os.remove(os.path.splitext(sortie)[0] + '.exr'); print('OK', sortie)
