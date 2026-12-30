"""La distillerie comme dans le jeu, style compris, sans Unreal. Le plan vient de /tmp/verif_distillerie (même code que le jeu).
python3 vue.py sortie.png dehors|dedans|libre|etoile [largeur] [qualité]"""
import json, subprocess, sys; from rendu import *
S, quoi, *r = sys.argv[1:]; W = int(r[0]) if r else 1600; Q = int(r[1]) if len(r) > 1 else 24
J = json.loads(subprocess.run(['/tmp/verif_distillerie', 'json'], capture_output=True, text=True).stdout); reset()
def met(nom, u, v, yaw=180, z=0, s=(1, 1, 1), **k):  # du plan (U vers le fond, V à droite, cm) à Blender (x à droite, y vers le fond, m)
    a = set(D.objects); pose(nom, v / 100, u / 100, z / 100, 180 - yaw, **k)
    if s != (1, 1, 1):
        M = Matrix.Translation((v / 100, u / 100, z / 100)) @ Euler((0, 0, math.radians(180 - yaw))).to_matrix().to_4x4(); C = M @ Matrix.Diagonal((*s, 1)) @ M.inverted()
        for o in set(D.objects) - a: o.matrix_world = C @ o.matrix_world
for i in range(-1, 1):  # le sol de la rue s'arrête à la façade
    for j in range(-1, 2): met('western_place', 1090 * (i - .5), 1090 * j, 90 * ((i * 3 + j) % 4))
dehors = quoi == 'dehors'
if dehors:
    met('western_distillerie', 0, 0); met('distillerie_porte', 15, 0); met('western_saloon', 0, 1230); met('western_barbier', 0, -960)
    for k in range(4):
        t = (k + .3) / 4; met('distillerie_nuage', 260, -340 + 210 * t * t, 180, 930 + 420 * t, s=(.55 + .75 * t,) * 3)
    met('guerrier', -430, 60, 0)
else:
    for n, u, v, z, yaw, sx, sy, sz in J['fixes']: met(n, u, v, yaw, z, (sx, sy, sz))
    libre = quoi != 'dedans'
    for n, u, v, yaw in J['mobiles']:
        if n == 'distillerie_boulet' and libre: continue
        if n == 'sorcier_bonbon': met(n, u, v, yaw, 20 if libre else 0, visage='content' if libre else 'peur', gestes={'bras_d': ((-150, 0, 0),), 'bras_g': ((-150, 0, 0),)} if libre else {'bras_d': ((-34, 0, 20),), 'tete': ((0, 0, 14),)})
        else: met(n, u, v, yaw, 262 if n == 'distillerie_guirlande' else 0)
    for k, (u, v) in enumerate(J['bonbons'][:1 if libre else 2]): met('bonbon_magique', u, v, 150 + 60 * k, 40, s=(.72,) * 3)
    if quoi == 'dedans':
        met('guerrier', 95, 0, 10)
        for n, u, v, y in (('bandit_revolver', 330, 190, 200), ('bandit_fusil', 400, -90, 160), ('bandit_revolver', 250, -170, 130), ('bandit_revolver', 480, 40, 185)): met(n, u, v, y)
    if quoi == 'libre': met('guerrier', 480, 110, 330)
    if quoi == 'etoile':
        met('guerrier', 300, 20, 150, sucre=True, visage='content')
        for n, u, v, y, z, t in (('bandit_revolver', 390, 260, 230, 90, 50), ('bandit_fusil', 420, -200, 130, 60, -55)):
            a = set(D.objects); met(n, u, v, y, z); C = Matrix.Translation((v / 100, u / 100, z / 100 + .8)) @ Euler((math.radians(-30), math.radians(t), 0)).to_matrix().to_4x4() @ Matrix.Translation((-v / 100, -u / 100, -z / 100 - .8))
            for o in set(D.objects) - a: o.matrix_world = C @ o.matrix_world
soleil()
def sucre(exr):
    """Remplace la couleur du héros par celle de M_Sucre : même texte sucre.hlsl, compilé dans verif_distillerie."""
    import OpenEXR
    f = OpenEXR.File(exr, separate_channels=True); C = {k: c for q in f.parts for k, c in q.channels.items()}; nom = lambda fin: next(k for k in C if k.endswith(fin))
    lu = lambda p, c='RGB': np.stack([C[nom(p + '.' + x)].pixels.astype('f4') for x in c], -1)
    m = C[nom('sucre.V') if any(k.endswith('sucre.V') for k in C) else nom('sucre.X')].pixels > .5; P = lu('Position', 'XYZ')[m]; A = lu('Diffuse Color')[m]; I = lu('Combined')[m]
    loc = np.stack([P[:, 1] * 100 - 300, P[:, 0] * 100 - 20, P[:, 2] * 100 - 95], 1).astype('f4')
    N = np.frombuffer(subprocess.run(['/tmp/verif_distillerie', 'sucre', '1.3', '1'], input=np.concatenate([loc, A], 1).astype('f4').tobytes(), capture_output=True).stdout, 'f4').reshape(-1, 3)
    ombre = (I.sum(1) / np.maximum(A.sum(1), .03))[:, None]; J_ = N * np.clip(ombre, .2, 3) + N * .45
    for p, X in (('Diffuse Color', N), ('Combined', J_)):
        for k, c in enumerate('RGB'): a = C[nom(p + '.' + c)].pixels.copy(); a[m] = X[:, k]; C[nom(p + '.' + c)].pixels = a
    f.write(exr)
p = 20 if dehors else 34; d = 19 if dehors else 12; but = (0, 1.2, 3.3) if dehors else (0, 4.3, .4); q_ = math.radians(p)
if quoi == 'etoile': d = 8; but = (.2, 3.6, .9)
rendre(S, (but[0], but[1] - d * math.cos(q_), but[2] + d * math.sin(q_)), p, W, W * 9 // 16, Q, apres=sucre if quoi == 'etoile' else None)
