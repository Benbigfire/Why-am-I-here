"""Contrôle du style « BD » sans Unreal : exécute le texte même de Art/source/encre.hlsl sur une image de Blender (EXR à plusieurs passes).
python3 encre.py entree.exr sortie.png pente(degrés) [exposition] [Nom=Valeur ...]     passes : Combined, Depth, Normal, Object Index (1 = personnage), Diffuse Color, trace
Les réglages viennent de Art/importer_bd.py, la force des empreintes de Art/importer_unreal.py (Empreinte=0.2). L'éclairage n'est pas celui d'Unreal : seuls le dessin et l'absence d'erreur se jugent ici."""
import os, re, sys
import numpy as np
import OpenEXR
from PIL import Image

ART = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'Art')


class V(np.ndarray):
    def __getattr__(s, n):
        if n and all(c in 'xyzwrgba' for c in n): return np.asarray(s)[..., ['xyzwrgba'.index(c) % 4 for c in n]].view(V)
        raise AttributeError(n)


v = lambda a: np.asarray(a, 'f4').view(V)
def lisse(a, b, x): t = np.clip((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)
FONCTIONS = dict(vec=lambda *a: np.concatenate([np.broadcast_to(v(x)[..., None] if np.ndim(x) == 0 else x, np.broadcast_shapes(*[np.shape(y)[:-1] for y in a if np.ndim(y)], ()) + (1,)) for x in a], -1).view(V),
                 dot=lambda a, b: (a * b).sum(-1, keepdims=True).view(V), step=lambda e, x: v(x >= e), smoothstep=lisse, lerp=lambda a, b, t: a + (b - a) * t, frac=lambda x: x - np.floor(x), saturate=lambda x: np.clip(x, 0, 1),
                 clamp=np.clip, max=np.maximum, min=np.minimum, abs=np.abs, floor=np.floor, sqrt=lambda x: np.sqrt(np.maximum(x, 0)), log=np.log, log2=np.log2, exp2=np.exp2, sin=np.sin, cos=np.cos, exp=np.exp, pow=lambda a, b: np.maximum(a, 0) ** b,
                 DDX=lambda a: v(np.diff(a, axis=1, append=a[:, -1:])), DDY=lambda a: v(np.diff(a, axis=0, append=a[-1:])))


def executer(entrees, fichier='encre.hlsl'):
    e = dict(FONCTIONS, **entrees)
    for l in open(os.path.join(ART, 'source', fichier), encoding='utf-8'):
        l = l.split('//')[0].strip()
        if not l: continue
        assert l.endswith(';') and l.count('(') == l.count(')'), l
        exec(re.sub(r'\bfloat[234]\(', 'vec(', re.sub(r'^(float[234]?\s+|return\s+)', lambda m: 'RESULTAT = ' if m[0].startswith('return') else '', l[:-1])), e)
    return e['RESULTAT']


def principal(entree, sortie, pente, expo=1., **regl):
    d = {}; plein = regl.pop('Plein', 0); retouche = regl.pop('retouche', None); dose = regl.pop('Empreinte', float(re.search(r'^EMPREINTE = ([\d.]+)', open(os.path.join(ART, 'importer_unreal.py'), encoding='utf-8').read(), re.M)[1]))
    for p in OpenEXR.File(entree).parts:
        for k, c in p.channels.items(): d[k.split('ViewLayer.')[-1]] = c.pixels.astype('f4')
    if retouche: retouche(d)   # d'autres matières du jeu, peintes sur l'image de Blender (ApercuEntremonde/image.py)
    un = lambda a: a[..., :1] if a.ndim == 3 else a[..., None]
    tr = d.get('trace.X', d.get('trace')); tr = 0. * un(d['Depth.Z']) if tr is None else np.clip(un(tr), 0, 1); C = d['Combined'][..., :3] * expo * (1 - dose * tr); A = d['Diffuse Color'][..., :3] * (1 - dose * tr); D = np.minimum(un(d['Depth.Z']) * 100, 1e7); N = np.stack([d['Normal.' + q] for q in 'XYZ'], -1)
    H, W = D.shape[:2]; S = .5 + .15 * (un(d['Object Index.X'] if 'Object Index.X' in d else d['Material Index.X']) > .5) + .05 * (tr > .02)
    y, x = np.mgrid[:H, :W]; f = 1 / np.tan(np.radians(27.5)); X = (x / W * 2 - 1) / f; Y = (1 - y / H * 2) / f * H / W; p = np.radians(pente); P = np.stack([X, np.cos(p) + Y * np.sin(p), Y * np.cos(p) - np.sin(p)], -1) * D
    def vois(a, dx, dy, r): r = max(1, round(r * H / 1080)); return v(np.roll(a, (-dy * r, -dx * r), (0, 1)))
    e = dict(C=v(C), A=v(A), N=v(N), S=v(S), D=v(D), P=v(P), T=v([W, H]))
    for i, (dx, dy) in enumerate(((1, 0), (0, 1)), 1): e['N%d' % i] = vois(N, dx, dy, 1.4); e['A%d' % i] = vois(A, dx, dy, 1.4)
    e['Z'] = v(np.concatenate([vois(D, dx, dy, 1.4) for dx, dy in ((-1, 0), (1, 0), (0, -1), (0, 1))], -1))
    for i, (dx, dy) in enumerate(((-1, -1), (1, -1), (-1, 1), (1, 1)), 1): e['W%d' % i] = vois(S, dx, dy, 1.9)
    t = open(os.path.join(ART, 'importer_bd.py'), encoding='utf-8').read(); e.update({n: float(a) for n, a in re.findall(r'\("(\w+)", (-?[\d.]+)\)', re.search(r'^REGLAGES = (.*)$', t, re.M)[1])}); e.update(regl)
    c = np.asarray(executer(e)); assert np.isfinite(c).all() and c.shape == (H, W, 3); c = np.clip(c, 0, 1); c = np.where(c <= .0031308, c * 12.92, 1.055 * c ** (1 / 2.4) - .055)
    Image.fromarray((c * 255 + .5).astype('u1')).resize((W, H) if plein else (W * 2 // 3, H * 2 // 3), Image.LANCZOS).save(sortie)


if __name__ == '__main__':
    a = sys.argv[1:]; r = dict((q.split('=')[0], float(q.split('=')[1])) for q in a if '=' in q); a = [q for q in a if '=' not in q]; principal(a[0], a[1], float(a[2]), *(float(q) for q in a[3:4]), **r)
