"""Quelle part de l'écran un bâtiment couvre quand le héros est derrière lui (caméra solo, écran du Steam Deck).
python3 toits.py [nom ...]      les noms : ceux de ArcVilleCore.h ; rien : toute la ville. Il lui faut numpy, et /tmp/verif_ouest à jour.
Pour chaque bâtiment : la pire place, et combien de places (un mètre carré) où il couvre plus de 45 % de l'écran, dont celles sur un chemin."""
import sys, os, json, math, struct, subprocess
from collections import defaultdict
from multiprocessing import Pool
import numpy as np
DECOR = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'Art', 'decor')
TROP = .45; NX, NY = 48, 30; TAN = math.tan(math.radians(27.5)); ASPECT = 1.6

def coque(P):
    """enveloppe convexe de points du plan"""
    P = sorted(set(map(tuple, P)))
    if len(P) < 3: return P
    def moitie(L):
        H = []
        for p in L:
            while len(H) > 1 and (H[-1][0] - H[-2][0]) * (p[1] - H[-2][1]) - (H[-1][1] - H[-2][1]) * (p[0] - H[-2][0]) <= 0: H.pop()
            H.append(p)
        return H
    return moitie(P)[:-1] + moitie(P[::-1])[:-1]
def modele(n):
    """le bâtiment en tranches d'un demi-mètre de haut, chacune réduite à son enveloppe : x, y, z en mètres, façade vers -y"""
    f = open(os.path.join(DECOR, n + '.glb'), 'rb').read(); L = struct.unpack('<I', f[12:16])[0]; J = json.loads(f[20:20 + L]); B = f[28 + L:]
    V = []
    def noeud(i, M):
        N = J['nodes'][i]; T = np.eye(4)
        if 'matrix' in N: T = np.array(N['matrix']).reshape(4, 4).T
        else:
            x, y, z, w = N.get('rotation', (0, 0, 0, 1))
            R = np.array([[1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)], [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)], [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)]])
            T[:3, :3] = R * np.array(N.get('scale', (1, 1, 1))); T[:3, 3] = N.get('translation', (0, 0, 0))
        M = M @ T
        if 'mesh' in N:
            for p in J['meshes'][N['mesh']]['primitives']:
                a = J['accessors'][p['attributes']['POSITION']]; v = J['bufferViews'][a['bufferView']]
                P = np.frombuffer(B, 'f4', a['count'] * 3, v.get('byteOffset', 0) + a.get('byteOffset', 0)).reshape(-1, 3); V.append(P @ M[:3, :3].T + M[:3, 3])
        for c in N.get('children', []): noeud(c, M)
    for i in J['scenes'][J.get('scene', 0)]['nodes']: noeud(i, np.eye(4))
    V = np.concatenate(V); V = np.stack([V[:, 0], -V[:, 2], V[:, 1]], 1)  # glb : Y en haut
    S = []
    for k in range(int(V[:, 2].max() / .5) + 1):
        T = V[(V[:, 2] >= k * .5) & (V[:, 2] < k * .5 + .5)]
        if len(T) > 2: H = coque(T[:, :2].round(2)); S += [(x, y, z) for x, y in H for z in (T[:, 2].min(), T[:, 2].max())]
    return np.array(S)
GX, GY = np.meshgrid((np.arange(NX) + .5) / NX * 2 - 1, (np.arange(NY) + .5) / NY * 2 - 1)
def couvre(P, oeil, angle):
    """part de l'écran couverte par l'enveloppe de ces points"""
    d = P - oeil; a = math.radians(angle); prof = d[:, 0] * math.cos(a) - d[:, 2] * math.sin(a); ok = prof > 60
    if ok.sum() < 3: return 0.
    d = d[ok]; prof = prof[ok]; X = d[:, 1] / (prof * TAN); Y = (d[:, 0] * math.sin(a) + d[:, 2] * math.cos(a)) * ASPECT / (prof * TAN)
    if X.max() < -1 or X.min() > 1 or Y.max() < -1 or Y.min() > 1: return 0.
    H = coque(np.stack([X, Y], 1)); D = np.ones_like(GX, bool)
    for (x0, y0), (x1, y1) in zip(H, H[1:] + H[:1]): D &= (x1 - x0) * (GY - y0) - (y1 - y0) * (GX - x0) >= 0
    return float(D.mean())
def une(A):
    m, S, places, yeux = A; nom, front, x, y, z, yaw, sx, sy, sz, q = m
    a = math.radians(yaw - 90); u, v = S[:, 0] * 100 * sx, S[:, 1] * 100 * sy
    R = []
    for repere in (1,):
        # repère du modèle importé : x vers sa droite, -y vers la rue, comme vue.py
        P = np.stack([u * math.cos(a) + v * math.sin(a) + x, u * math.sin(a) - v * math.cos(a) + y, S[:, 2] * 100 * sz + z], 1)
    res = []
    for o in yeux:
        L = [(couvre(P, np.array([p[0] + o[0], p[1] + o[1], p[2] + o[2]]), o[3]), p) for p in places if -200 < p[0] - x < 2400 and abs(p[1] - y) < 1600]
        L = [l for l in L if l[0] > .02]; T = [l for l in L if l[0] > TROP]; pire = max(L, default=(0, (0, 0, 0, 0)))
        res.append((pire[0], pire[1][:2], len(T), sum(l[1][3] for l in T)))
    return nom, front, q, yaw, res
if __name__ == '__main__':
    J = json.loads(subprocess.run(['/tmp/verif_ouest', 'toits'], capture_output=True, text=True).stdout); C = {}
    M = [m for m in J['maisons'] if len(sys.argv) < 2 or m[0] in sys.argv[1:]]
    for m in M: C[m[1]] = C.get(m[1]) if m[1] in C else modele(m[1])
    with Pool() as pool: R = pool.map(une, [(m, C[m[1]], J['places'], J['yeux']) for m in M], 1)
    R.sort(key=lambda r: -r[4][0][2]); tot = [0, 0, 0, 0]
    print('%-22s %-24s %-11s %5s   %-34s %s' % ('batiment', 'modele', 'quartier', 'angle', 'camera proche : pire, places, rue', 'large'))
    for n, f, q, yaw, r in R:
        for i in (0, 1): tot[2 * i] += r[i][2]; tot[2 * i + 1] += r[i][3]
        if r[0][2]: print('%-22s %-24s %-11s %5.0f   %3.0f %% %5d %4d  en %6.0f %6.0f    %3.0f %% %5d %4d' % (n, f, q, yaw, 100 * r[0][0], r[0][2], r[0][3], *r[0][1], 100 * r[1][0], r[1][2], r[1][3]))
    print('en tout, plus de %.0f %% : proche %d places dont %d de rue, large %d dont %d' % (100 * TROP, *tot))
