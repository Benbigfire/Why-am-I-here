"""Une image d'un moment de l'entremonde, au style du jeu (BD avec empreintes), avec les caméras et les vagues mêmes du jeu.
g++ -std=c++17 -O2 -I../../Source/Arcanes verif_entremonde.cpp -o /tmp/verif_entremonde
python3 image.py sortie.png moment secondes [largeur] [qualité] [heros]      moments : aspire vagues reveil marche sommeil reve lever recolte emporte
Demande bpy, numpy, pillow, OpenEXR et les modèles de Art/bd : python3 Art/source/styliser.py neutre entre_vague entre_ile entre_trou nuage"""
import os, sys, json, math, subprocess
ICI = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, os.path.join(ICI, '..', '..', 'Art', 'source', 'parodies'))
import base as B
from base import *
import numpy as np
A = sys.argv[1:]; sortie, moment, t = A[0], A[1], float(A[2]); W = int(A[3]) if len(A) > 3 else 1280; Q = int(A[4]) if len(A) > 4 else 24; H = W * 9 // 16 // 2 * 2
J = json.loads(subprocess.run(['/tmp/verif_entremonde', 'json', moment, str(t)], capture_output=True, text=True).stdout)
HEROS = A[5] if len(A) > 5 else 'guerrier' if moment in ('aspire',) else 'neutre'
neuf(); S = B.S; ici = lambda p: Vector((p[1], p[0], p[2])) / 100; tour_ = moment == 'aspire'
hexa = lambda c: '#%02x%02x%02x' % tuple(c)
if tour_: fond(lin('#46507f'), .9)
else: fond(lin('#ffd3c4') if J['lumiere'] > .6 else lin('#2c2460'), .85)


def teinte(o, h):
    """comme le paramètre Color du jeu : la couleur du sommet multipliée"""
    o.data.materials.clear(); o.data.materials.append(mat(h, .75, .12))


def modele(nom, ou, yaw=90., ech=1., perso=False, **k):
    O = charge(nom, ou=ici(ou), rz=180 - yaw, ech=ech, perso=perso, **k); return O


# le héros
x, y, z, yaw, pitch, roll, couche = J['heros']; libre = moment in ('aspire', 'vagues', 'emporte')
pose = {'bras_g': (-60, 40, 0), 'bras_d': (-50, -50, 0), 'jambe_g': (25, 0, 0), 'jambe_d': (-20, 0, 0)} if libre else {}
O = modele(HEROS, (x, y, z), yaw, perso=True, visage='peur' if libre else 'content' if couche > .5 and moment != 'reveil' else 'content' if moment == 'recolte' else 'neutre', pose=pose, cache=('arme', 'bouclier') if HEROS != 'neutre' and not tour_ else ())
r = O['racine']; Rz = r.rotation_euler.to_matrix()
R = Rz @ Matrix.Rotation(math.radians(pitch + (-84 * couche if not libre else 0)), 3, 'X') @ Matrix.Rotation(math.radians(roll), 3, 'Y'); c = Vector((0, 0, .8 if libre else 0))
r.rotation_euler = R.to_euler(); r.location = r.location + c - R @ c + Vector((0, 0, .42 * couche if not libre else 0))
# les vagues et le plateau
if not tour_:
    o = charge('entre_vague', perso=False, doux=1)['corps']; bpy.context.view_layer.update(); src = bpy.data.meshes.new_from_object(o.evaluated_get(bpy.context.evaluated_depsgraph_get())); o.hide_render = True; mailles = {}
    for X, Y, Z, s, *rgb in J['rangs']:
        h = hexa([int(q * J['lumiere'] ** .45) for q in rgb])
        if h not in mailles: mailles[h] = src.copy(); mailles[h].materials.clear(); mailles[h].materials.append(mat(h, .8, .1))
        for k in range(-9, 9):
            o = bpy.data.objects.new('v', mailles[h]); S.collection.objects.link(o)
            o.location = ici((X, Y + k * 1200 + 600, Z)); o.scale = (1, s, s)
    boite((0, 40, -7.6), (260, 260, .4), mat(hexa([int(q * J['lumiere'] ** .45) for q in (74, 48, 138)]), .8, .1), biseau=0)
    if moment != 'vagues' or t > 8.6: modele('entre_ile', (0, 0, 0), doux=0)
on, X, Y, Z, s, tour_t = J['trou']
if on:
    modele('entre_trou', (X, Y, Z), tour_t, s, doux=0)
    lampe(ici((X, Y, Z + 900)), ici((0, 0, 0)), 22000 if tour_ else 9000, 6., '#fff0d0')
    nu = mat('#c9c4e4' if tour_ else '#fff1e6', .95, .25)   # des nuages en pâte devant le bord (Puff, les mêmes que dans le jeu) : on ne voit jamais le trou en entier
    for px, py, pz, pr, ph in J['nuages']: boule(ici((X + px, Y + py, Z + pz)), (pr / 100, pr / 100, ph / 100), nu, seg=28)
for X, Y, Z, rr, *rgb in J['boules']: boule(ici((X, Y, Z)), rr / 100, mat(hexa(rgb), .7, .08), seg=28)
# lumière et caméra
lampe((0, 0, 0), (0.35, .5, -1) if not tour_ else (.3, .3, 1), (3.4 if J['lumiere'] > .6 else 1.6) if not tour_ else 1.4, .06, '#fff0dc' if not tour_ else '#fff0d0', 'SUN')
if tour_: lampe((0, 0, 0), (0.35, .8, -1), 2.2, .1, '#aab8ff', 'SUN')
f = math.radians(J['fov']); camera(ici(J['oeil']), ici(J['vise']), 18 / math.tan(math.atan(math.tan(f / 2) * 9 / 16)), J['roulis']); cam = S.camera; cam.data.clip_end = 600
S.view_settings.view_transform = 'Standard'
rend(sortie, W, H, Q, 1.)
# flou de vitesse : les vagues filent, le héros reste net
from PIL import Image
if J['flou'] > .02:
    import OpenEXR
    ch = {k.split('ViewLayer.')[-1]: v.pixels for p in OpenEXR.File(os.path.splitext(sortie)[0] + '.exr').parts for k, v in p.channels.items()}
    un = lambda a: a[..., 0] if a.ndim == 3 else a
    im = np.asarray(Image.open(sortie).convert('RGB')).astype('f4'); h, w = im.shape[:2]; red = lambda a: np.asarray(Image.fromarray(un(a).astype('f4')).resize((w, h), Image.NEAREST))
    prof = np.minimum(red(ch['Depth.Z']), 300); ix = red(ch['Object Index.X']) > .5; bpy.context.view_layer.update(); M = np.array(cam.matrix_world.to_3x3()); fo = h / 2 / (18 / cam.data.lens)
    yy, xx = np.mgrid[:h, :w].astype('f4'); P = np.stack([(xx - w / 2) / fo * prof, -(yy - h / 2) / fo * prof, -prof], -1)
    dt = J['flou'] / 30 * .45; v = np.array(ici((-J['vitesse'], 0, 0) if moment == 'vagues' else (0, 0, -900))) @ M; P2 = P + v * dt
    z2 = np.minimum(P2[..., 2], -.2); dx = P2[..., 0] / -z2 * fo + w / 2 - xx; dy = -P2[..., 1] / -z2 * fo + h / 2 - yy; n = np.hypot(dx, dy); k = np.minimum(1, .09 * w / np.maximum(n, 1e-3)); dx, dy = dx * k, dy * k
    out = np.zeros_like(im); poids = np.zeros((h, w, 1), 'f4')
    for a in np.linspace(-.5, .5, 25):
        X = np.clip(xx + dx * a, 0, w - 1).astype(int); Y = np.clip(yy + dy * a, 0, h - 1).astype(int); p = (~ix[Y, X])[..., None].astype('f4') + 1e-4; out += im[Y, X] * p; poids += p
    im = np.where(ix[..., None], im, out / poids); Image.fromarray(im.clip(0, 255).astype('u1')).save(sortie)
e = J['yeux']
if e < .99:   # paupières
    im = np.asarray(Image.open(sortie).convert('RGB')).astype('f4'); h, w = im.shape[:2]; yy, xx = np.mgrid[:h, :w]; u = (xx / w - .5) * 2; v = np.abs(yy / h - .5) * 2; m = np.clip((e * 1.5 * np.sqrt(np.maximum(0, 1.25 - u * u)) - v) / .12, 0, 1)[..., None]
    Image.fromarray((im * m + np.array([38, 20, 30]) * (1 - m)).astype('u1')).save(sortie)
os.remove(os.path.splitext(sortie)[0] + '.exr'); print('OK', sortie)
