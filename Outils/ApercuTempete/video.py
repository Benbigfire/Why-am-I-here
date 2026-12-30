"""La tempête en mouvement, avec le son, sur des images fixes de image.py. Le jeu, lui, bouge : ici seuls le sable et la caméra du bruit vivent.
python3 video.py sortie.mp4 image.exr genre(1 modérée, 2 grosse) durée combat(0 ou 1) distance_caméra_héros [largeur]
Demande /tmp/verif_tempete (même calcul que le jeu). Les grains visent les murs vus par la caméra, comme UArcTempete::Throw."""
import sys, os, subprocess, tempfile
import numpy as np, soundfile as sf
from concurrent.futures import ProcessPoolExecutor
from PIL import Image, ImageDraw
from shader import lit, tempete, ecran, ART
sortie, exr, genre, duree, combat, foyer = sys.argv[1], sys.argv[2], int(sys.argv[3]), float(sys.argv[4]), sys.argv[5], float(sys.argv[6]); LARGE = int(sys.argv[7]) if len(sys.argv) > 7 else 1280
FPS = 24; VENT = np.array([.5, -.866, 0]); SR = 32000
S = np.array([[float(q) for q in l.split()] for l in subprocess.run(['/tmp/verif_tempete', 'suite', str(genre), str(duree), combat, str(FPS)], capture_output=True, text=True, check=True).stdout.splitlines()])
C, P, cam, z = lit(exr); H, W = z.shape; o = np.array(cam['oeil']); dr, ha, de = (np.array(cam[k]) for k in ('droite', 'haut', 'devant')); F = np.tan(cam['angle'] / 2)
NOR = np.cross(np.gradient(P, axis=1), np.gradient(P, axis=0)); NOR /= np.linalg.norm(NOR, axis=-1, keepdims=True) + 1e-6; NOR *= np.sign(((o - P) * NOR).sum(-1, keepdims=True))
# les personnages ne sont pas des murs : dans le jeu, le lancer de rayon les traverse
HEROS = (np.linalg.norm(P - o, axis=-1) < foyer * 1.12) & (np.abs(np.arange(W) / W - .5) < .16)
def ecr(p):
    d = p - o; q = max(d @ de, 1); return (d @ dr / q / F + 1) / 2 * W, (1 - d @ ha / q / F * W / H) / 2 * H, q


def grains():
    """toutes les images d'un coup : listes de traits (a, b, épaisseur, ton) et moments des chocs"""
    r = np.random.default_rng(4); vol = [None] * 150; nuages = []; T = []; chocs = []; prochain = 0
    for i, s in enumerate(S):
        L = []; dt = 1 / FPS; prochain -= dt; veut = int(150 * s[5])
        for k in range(150):
            g = vol[k]
            if g is None and k < veut:
                for _ in range(2):
                    y, x = r.integers(0, H), r.integers(0, W); d = np.linalg.norm(P[y, x] - o); mur = d < s[2] * foyer and NOR[y, x] @ VENT < -.25 and abs(NOR[y, x, 2]) < .5 and not HEROS[y, x]
                    if mur: break
                if d < 900: continue
                but = P[y, x].astype(float) if d < 7000 else o + (P[y, x] - o) / d * foyer * r.uniform(.6, 1.4)
                if not mur: but = but + [0, 0, r.uniform(25, 260)]
                v = VENT + [r.uniform(-.08, .08), r.uniform(-.08, .08), r.uniform(-.12, .02)]; v = v / np.linalg.norm(v) * s[6] * r.uniform(.75, 1.2); t = r.uniform(.25, .5) * r.uniform(.3, 1)
                g = vol[k] = dict(p=but - v * t, v=v, t=t * (1 if mur else 1.8), mur=mur, n=NOR[y, x], taille=r.uniform(.5, 1.4), f=0)
            if g is None: continue
            if not g['f']:
                g['t'] -= dt; g['p'] = g['p'] + g['v'] * min(dt, dt + g['t'])
                if g['t'] <= 0:
                    if not g['mur']: vol[k] = None; continue
                    if r.random() < .4: nuages.append([g['p'] + g['n'] * 12, 0, r.uniform(22, 46)])
                    if prochain <= 0 and s[9] > .05: prochain = min(2.5, r.uniform(.35, 1.8) / s[9]); chocs.append((i / FPS, r.uniform(.45, 1) * s[10] * min(1, foyer / np.linalg.norm(g['p'] - o))))
                    g['v'] = (g['v'] - 2 * (g['v'] @ g['n']) * g['n']) * .14 + r.normal(size=3) * 50 + [0, 0, 110]; g['f'] = .45
            else:
                g['f'] -= dt; g['v'] = g['v'] - [0, 0, 950 * dt]; g['p'] = g['p'] + g['v'] * dt
                if g['f'] <= 0: vol[k] = None; continue
            vole = not g['f']; k2 = 1 if vole else g['f'] / .45; u = g['v'] / np.linalg.norm(g['v']); long = (18 + s[6] * .009 if vole else 6) * g['taille'] * k2 / 2
            L.append((g['p'] - u * long, g['p'] + u * long, 4 * g['taille'] * k2, 0))
        for n in nuages: n[1] += dt / .6; n[0] = n[0] + (VENT - (VENT @ [0, 1, 0]) * np.array([0, 1, 0])) * 160 * dt + [0, 0, 50 * dt]
        nuages = [n for n in nuages if n[1] < 1]; L += [(n[0], n[0], n[2] * np.sin(np.pi * n[1] ** .55), 1) for n in nuages]; T.append(L)
    return T, chocs


def image(a):
    i, traits, chemin = a; s = S[i]; c = ecran(tempete(C, P, cam['oeil'], Vent=list(VENT), Glisse=list(s[11:14]), Sable=[.8, .33, .16], Force=s[0], Debut=s[1] * foyer, Fin=s[2] * foyer, Plein=s[3], Ras=s[4], Sol=0.))
    m = Image.fromarray(c); d = ImageDraw.Draw(m, 'RGBA')
    for a, b, e, nuage in traits:
        x0, y0, q = ecr(a); x1, y1, _ = ecr(b); l = max(1, e / q / F * W / 2)
        if not (0 <= x0 < W and 0 <= y0 < H) or z[int(y0), int(x0)] < q - 40: continue
        t = (236, 172, 118) if nuage else (250, 205, 150)
        if nuage:
            for ox, oy, k in ((0, 0, 1), (.45, .12, .7), (-.4, .2, .6)): d.ellipse((x0 + l * (ox - k / 2), y0 + l * (oy - k / 2), x0 + l * (ox + k / 2), y0 + l * (oy + k / 2)), fill=(*t, 120))
        else: d.line((x0, y0, x1, y1), fill=t, width=max(1, round(l)))
    m.resize((LARGE, LARGE * H // W // 2 * 2), Image.LANCZOS).save(chemin % i, quality=93)


def son(chocs, chemin):
    n = int(duree * SR); t = np.arange(n) / SR; l = lambda nom: sf.read(os.path.join(ART, 'sons', f'SON_{nom}.ogg'))[0]; niv = lambda k: np.interp(t, np.arange(len(S)) / FPS, S[:, k]); r = np.random.default_rng(1)
    y = np.resize(l('tempete_vent_boucle'), n) * niv(7) + np.resize(l('tempete_sable_boucle'), n) * niv(8)
    def pose(x, a, v): i = int(a * SR); x = x[:max(0, n - i)]; y[i:i + len(x)] += x * v
    for k, (a, v) in enumerate(chocs): pose(l(f'tempete_frappe_{k % 8 + 1}'), a, v * .5)
    a, k = 4., 0
    while a < duree - 5:
        i = int(a * FPS)
        if S[i, 10] > .82 and S[i, 7] > .15: pose(l(f'tempete_bourrasque_{k % 6 + 1}'), a, S[i, 7] * .55); k += 1; a += r.uniform(7, 16)
        a += .25
    sf.write(chemin, np.clip(y * 1.3, -1, 1), SR)


if __name__ == '__main__':
    d = tempfile.mkdtemp(); T, chocs = grains(); son(chocs, d + '/son.wav'); print(len(S), 'images,', len(chocs), 'chocs')
    with ProcessPoolExecutor(4) as p: list(p.map(image, [(i, T[i], d + '/%05d.jpg') for i in range(len(S))], chunksize=8))
    subprocess.run(['ffmpeg', '-v', 'error', '-y', '-framerate', str(FPS), '-i', d + '/%05d.jpg', '-i', d + '/son.wav', '-c:v', 'libx264', '-crf', '20', '-pix_fmt', 'yuv420p', '-c:a', 'aac', '-b:a', '160k', '-shortest', sortie], check=True)
