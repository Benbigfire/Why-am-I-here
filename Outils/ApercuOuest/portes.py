"""Quelle part de l'écran un bâtiment couvre quand le héros est devant une porte, à l'arrêt puis en marchant vers la gauche ou la droite (caméra solo Proche).
python3 portes.py        mêmes besoins que toits.py. Seules les portes à revoir sont dites : plus de 45 % à l'arrêt, ou plus de 60 % en marche."""
import json, math, subprocess
import numpy as np
from toits import couvre, modele
J = json.loads(subprocess.run(['/tmp/verif_ouest', 'toits'], capture_output=True, text=True).stdout); o = J['yeux'][0]; C = {}; M = []
for n, f, x, y, z, yaw, sx, sy, sz, q in J['maisons']:
    S = C[f] = C[f] if f in C else modele(f); a = math.radians(yaw - 90); u, v = S[:, 0] * 100 * sx, S[:, 1] * 100 * sy
    M.append((n, q, x, y, yaw, np.stack([u * math.cos(a) + v * math.sin(a) + x, u * math.sin(a) - v * math.cos(a) + y, S[:, 2] * 100 * sz + z], 1)))
def pire(X, Y, z, ly): return max(((couvre(P, np.array([X + o[0], Y + o[1] + ly, z + o[2]]), o[3]), n) for n, q, x, y, yaw, P in M if abs(x - X) < 2600 and abs(y - Y) < 2000), default=(0, ''))
mal = 0
for n, q, x, y, yaw, _ in M:
    a = math.radians(yaw); R = []
    for d in (150, 280):  # devant la façade ; 260 : LeadSide, ArcSoloCore.h
        X, Y = x + d * math.cos(a), y + d * math.sin(a); z = min(J['places'], key=lambda p: abs(p[0] - X) + abs(p[1] - Y))[2]; R.append([pire(X, Y, z, l) for l in (0, -260, 260)])
    s, m = max(r[0] for r in R), max(c for r in R for c in r)
    if s[0] > .45 or m[0] > .6: mal += 1; print('%-20s %-13s %6d %6d   arret %3d %% (%s)   en marche %3d %% (%s)' % (n, q, x, y, 100 * s[0], s[1], 100 * m[0], m[1]))
print(mal, 'porte(s) a revoir')
