"""Exécute le texte même de Art/source/tempete.hlsl sur une image de image.py (module des autres scripts de ce dossier)."""
import os, re, json
import numpy as np, OpenEXR
from PIL import Image
ART = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'Art')


class V(np.ndarray):
    def __getattr__(s, n):
        if n and all(c in 'xyzwrgba' for c in n): return np.asarray(s)[..., ['xyzwrgba'.index(c) % 4 for c in n]].view(V)
        raise AttributeError(n)


v = lambda a: np.asarray(a, 'f4').view(V)
SABLE = np.asarray(Image.open(os.path.join(ART, 'tempete', 'T_Sable.png')), 'f4') / 255


def lisse(a, b, x): t = np.clip((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)
def vec(*a):
    f = np.broadcast_shapes(*[np.shape(y)[:-1] for y in a if np.ndim(y)], ()) + (1,)
    return np.concatenate([np.broadcast_to(np.asarray(x, 'f4') if np.ndim(x) else np.full((1,) * len(f), x, 'f4'), f) for x in a], -1).view(V)
def lire(t, s, uv, niveau):
    n = len(SABLE); u = np.asarray(uv) % 1 * n - .5; i = np.floor(u).astype(int); f = (u - i)[..., None]; a, b = i[..., 0] % n, i[..., 1] % n; c, d = (a + 1) % n, (b + 1) % n; fx, fy = f[..., 0, :], f[..., 1, :]
    return ((SABLE[b, a] * (1 - fx) + SABLE[b, c] * fx) * (1 - fy) + (SABLE[d, a] * (1 - fx) + SABLE[d, c] * fx) * fy).view(V)


FONCTIONS = dict(vec=vec, dot=lambda a, b: (a * b).sum(-1, keepdims=True).view(V), length=lambda a: np.sqrt((a * a).sum(-1, keepdims=True)).view(V), smoothstep=lisse, lerp=lambda a, b, t: a + (b - a) * t,
                 max=np.maximum, min=np.minimum, abs=np.abs, cos=np.cos, sin=np.sin, step=lambda a, x: (np.asarray(x) >= np.asarray(a)).astype('f4').view(V), Texture2DSampleLevel=lire, Nuages=None, NuagesSampler=None)
TEXTE = []
for l in open(os.path.join(ART, 'source', 'tempete.hlsl'), encoding='utf-8'):
    l = l.split('//')[0].strip()
    if l:
        assert l.endswith(';') and l.count('(') == l.count(')'), l
        TEXTE.append(compile(re.sub(r'\bfloat[234]\(', 'vec(', re.sub(r'^(float[234]?\s+|return\s+)', lambda m: 'RESULTAT = ' if m[0].startswith('return') else '', l[:-1])), l, 'exec'))


def lit(exr):
    """image linéaire, position de chaque point dans le jeu (cm), caméra"""
    d = {}
    for p in OpenEXR.File(exr).parts:
        for k, c in p.channels.items(): d[k.split('ViewLayer.')[-1]] = c.pixels.astype('f4')
    C = d['Combined'][..., :3]; z = d.get('Depth.Z', d.get('Depth.V', d.get('Depth'))); z = (z[..., 0] if z.ndim == 3 else z) * 100; cam = json.load(open(os.path.splitext(exr)[0] + '.json'))
    H, W = z.shape; f = np.tan(cam['angle'] / 2); y, x = np.mgrid[:H, :W]; X = ((x + .5) / W * 2 - 1) * f; Y = (1 - (y + .5) / H * 2) * f * H / W
    P = np.array(cam['oeil']) + (np.array(cam['devant']) + X[..., None] * np.array(cam['droite']) + Y[..., None] * np.array(cam['haut'])) * np.minimum(z, 2e5)[..., None]
    return C, P.astype('f4'), cam, z


def tempete(C, P, oeil, **r):
    e = dict(FONCTIONS, C=v(C), P=v(P), Oeil=v(oeil), Vent=v(r.pop('Vent')), Glisse=v(r.pop('Glisse')), Sable=v(r.pop('Sable')), Piece=v(r.pop('Piece', (0, 0, 0))), Demi=v(r.pop('Demi', (0, 0, 0))), **r)
    for l in TEXTE: exec(l, e)
    return np.asarray(e['RESULTAT'])


def ecran(c):
    c = np.clip(c, 0, None); p = c.max(-1, keepdims=True); q = np.where(p > .76, 1 - .24 ** 2 / (p + .24 - .76), p); c = c * q / np.maximum(p, 1e-6)
    return (np.where(c <= .0031308, c * 12.92, 1.055 * c ** (1 / 2.4) - .055) * 255 + .5).clip(0, 255).astype('u1')
