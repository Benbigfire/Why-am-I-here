"""Style « BD avec empreintes » : reprend des modèles .glb de Art/ et écrit leur version stylée dans Art/bd/.
python3 Art/source/styliser.py guerrier bandit_revolver mur ...      (sans nom : tous)
- une seule couleur franche par morceau : les taches, l'usure et les ombres peintes disparaissent ;
- quelques creux de pouce, et des bosses légères sur les personnages. Aucun triangle ajouté, noms et pivots inchangés ;
- chaque creux reçoit une empreinte de doigt : ses triangles ont pour UV la position dans l'image empreinte.png, et 2/255 dans l'alpha de leur couleur.
  C'est à cet alpha que M_ArgileBD les reconnaît ; un modèle qui n'est pas passé par ici n'en a donc jamais.
Demande numpy, pas Blender. Le même modèle donne toujours le même résultat."""
import json, os, struct, sys, zlib
import numpy as np

ART = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
SANS_EMPREINTE = ('mur', 'pave_1', 'pave_3', 'dalle_1', 'dalle_3', 'eau', 'ecume', 'palissade', 'entre_vague', 'entre_ile')  # très répétés : la même empreinte partout ferait un motif
PEINTS = ('tableau_', 'toile_', 'desert_ciel', 'medaillon', 'western_avis')  # une image ou un dégradé peint : leurs couleurs restent telles quelles
DOSSIERS = ('personnages', 'decor', 'butin', 'parures')
MARQUE = 2 / 255
PAR_PERSO = 3  # empreintes au plus sur un personnage, jamais deux sur le même morceau
TAILLE = {5126: ('f4', 4), 5125: ('u4', 4), 5123: ('u2', 2)}; NB = {'SCALAR': 1, 'VEC2': 2, 'VEC3': 3, 'VEC4': 4}


def lire(chemin):
    b = open(chemin, 'rb').read(); n = struct.unpack('<I', b[12:16])[0]
    return json.loads(b[20:20 + n]), b[28 + n:]


def tableau(g, bloc, i):
    a = g['accessors'][i]; v = g['bufferViews'][a['bufferView']]; t = TAILLE[a['componentType']][0]; k = NB[a['type']]
    d = np.frombuffer(bloc, t, a['count'] * k, v.get('byteOffset', 0) + a.get('byteOffset', 0)).reshape(-1, k)
    return d.astype('f8') / 65535 if a.get('normalized') else d.astype('f8' if t == 'f4' else 'i8')


def ecrire(chemin, g, mailles):
    bloc = b''; vues, acc = [], []
    def ajoute(d, comp, genre, **k):
        nonlocal bloc
        bloc += b'\0' * (-len(bloc) % 4); vues.append({'buffer': 0, 'byteOffset': len(bloc), 'byteLength': d.nbytes}); bloc += d.tobytes()
        acc.append(dict(bufferView=len(vues) - 1, componentType=comp, count=len(d), type=genre, **k)); return len(acc) - 1
    for m, (P, N, U, C, I) in zip(g['meshes'], mailles):
        P = P.astype('<f4'); pr = m['primitives'][0]
        pr['attributes'] = {'POSITION': ajoute(P, 5126, 'VEC3', min=P.min(0).tolist(), max=P.max(0).tolist()), 'NORMAL': ajoute(N.astype('<f4'), 5126, 'VEC3'), 'TEXCOORD_0': ajoute(U.astype('<f4'), 5126, 'VEC2'),
                            'COLOR_0': ajoute(np.round(np.clip(C, 0, 1) * 65535).astype('<u2'), 5123, 'VEC4', normalized=True)}
        pr['indices'] = ajoute(I.astype('<u4').reshape(-1, 1), 5125, 'SCALAR')
    bloc += b'\0' * (-len(bloc) % 4); g['bufferViews'] = vues; g['accessors'] = acc; g['buffers'] = [{'byteLength': len(bloc)}]
    j = json.dumps(g, separators=(',', ':'), ensure_ascii=False).encode(); j += b' ' * (-len(j) % 4)
    os.makedirs(os.path.dirname(chemin), exist_ok=True)
    with open(chemin, 'wb') as f: f.write(struct.pack('<4sII', b'glTF', 2, 28 + len(j) + len(bloc)) + struct.pack('<II', len(j), 0x4E4F534A) + j + struct.pack('<II', len(bloc), 0x004E4942) + bloc)


def mondes(g):
    """matrice de chaque maillage dans le repère du modèle, et nom de l'objet"""
    R = [None] * len(g['meshes'])
    def suit(i, M):
        n = g['nodes'][i]; x, y, z, w = n.get('rotation', (0, 0, 0, 1)); L = np.eye(4); L[:3, 3] = n.get('translation', (0, 0, 0))
        L[:3, :3] = np.array([[1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)], [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)], [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)]]) * np.array(n.get('scale', (1, 1, 1)))
        M = M @ L
        if 'mesh' in n: R[n['mesh']] = (M, n['name'])
        for c in n.get('children', []): suit(c, M)
    for i in g['scenes'][g.get('scene', 0)]['nodes']: suit(i, np.eye(4))
    return R


def morceaux(F, n):
    """numéro du morceau d'un seul tenant auquel appartient chaque sommet"""
    e = np.arange(n)
    while True:
        m = e[F].min(1); a = e.copy()
        for k in range(3): np.minimum.at(a, F[:, k], m)
        a = a[a]
        if (a == e).all(): return np.unique(e, return_inverse=True)[1].ravel()
        e = a


def couleurs(C, lab):
    """C : couleur de chaque coin ; lab : son morceau"""
    s = C[:, :3].sum(1) + 1e-5; ch = C[:, :3] / s[:, None]; out = C.copy(); o = np.argsort(lab, kind='stable'); lim = np.flatnonzero(np.diff(lab[o])) + 1
    for ix in np.split(o, lim):
        reste = ix[C[ix, 3] < .5]
        while len(reste):
            d = np.abs(ch[reste] - np.median(ch[reste], 0)).sum(1); g = reste[d < .16]; tout = len(g) < max(4, .03 * len(reste)) or len(g) == len(reste)
            if tout: g = reste
            out[g, :3] = np.quantile(C[g, :3], .62, axis=0); reste = reste[:0] if tout else reste[d >= .16]
    return out


def bosse(p):
    """relief lent et régulier, entre -1 et 1 environ"""
    x, y, z = p.T
    return (np.sin(1.9 * x + 1.3 * np.sin(1.1 * y + .7)) * np.cos(1.6 * y + 1.1 * np.sin(1.4 * z)) + np.sin(1.7 * z + 1.2 * np.sin(1.5 * x + 2.))) * .5


def distance(c, T):
    """distance du point c à chaque triangle (T : n x 3 x 3)"""
    a, b, d = T[:, 0], T[:, 1], T[:, 2]; n = np.cross(b - a, d - a); n /= np.linalg.norm(n, axis=1)[:, None] + 1e-12; h = ((c - a) * n).sum(1); q = c - h[:, None] * n
    dedans = np.ones(len(T), bool); best = np.full(len(T), 1e9)
    for u, v in ((a, b), (b, d), (d, a)):
        e = v - u; dedans &= (np.cross(e, q - u) * n).sum(1) >= 0; t = np.clip(((c - u) * e).sum(1) / ((e * e).sum(1) + 1e-12), 0, 1); best = np.minimum(best, np.linalg.norm(u + t[:, None] * e - c, axis=1))
    return np.where(dedans, np.abs(h), best)


def normales(P, F, cos=.57):
    """douces, sauf aux arêtes de plus de 55 degrés"""
    f = np.cross(P[F[:, 1]] - P[F[:, 0]], P[F[:, 2]] - P[F[:, 0]]); u = f / (np.linalg.norm(f, axis=1)[:, None] + 1e-15); coin = F.ravel(); face = np.repeat(np.arange(len(F)), 3); o = np.argsort(coin, kind='stable'); out = np.zeros((len(coin), 3))
    for ix in np.split(o, np.flatnonzero(np.diff(coin[o])) + 1):
        k = face[ix]; out[ix] = ((u[k] @ u[k].T) > cos) @ f[k]
    l = np.linalg.norm(out, axis=1); mal = l < 1e-14; out[mal] = u[face[mal]]; l[mal] = 1; return out / l[:, None], u


def styliser(entree, sortie, perso):
    nom = os.path.splitext(os.path.basename(entree))[0]; peint = nom.startswith(PEINTS); nu = peint or nom in SANS_EMPREINTE or os.path.basename(os.path.dirname(entree)) == 'parures'; rg = np.random.default_rng(zlib.crc32(nom.encode())); g, bloc = lire(entree); W = mondes(g); O = []
    for m, w in zip(g['meshes'], W):
        a = m['primitives'][0]; at = a['attributes']; P = tableau(g, bloc, at['POSITION']); C = tableau(g, bloc, at['COLOR_0']); I = tableau(g, bloc, a['indices']).ravel()
        _, un, ix = np.unique(np.round(P / 2e-5).astype('i8'), axis=0, return_index=True, return_inverse=True); F = ix.ravel()[I].reshape(-1, 3); bon = (F[:, 0] != F[:, 1]) & (F[:, 1] != F[:, 2]) & (F[:, 0] != F[:, 2]); F = F[bon]
        # un modèle peut contenir une ancienne marque ou des traces d'alpha : seules les vraies lueurs restent
        C = C[I].reshape(-1, 3, 4)[bon].reshape(-1, 4); C[C[:, 3] < .02, 3] = 0
        O.append(dict(P=P[un], F=F, C=C, M=w[0], nom=w[1], fixe=w[1].startswith('visage')))
    monde = lambda o: o['P'] @ o['M'][:3, :3].T + o['M'][:3, 3]
    tout = np.concatenate([monde(o) for o in O if not o['fixe']] or [monde(o) for o in O]); ext = np.ptp(tout, 0)
    ray = .135 * ext[1] if perso else float(np.clip(.16 * ext.max(), .13, .42)); mailles = []; pouces = 0   # y vers le haut dans un .glb
    for o in O:
        P, F, C = o['P'], o['F'], o['C']; lab = morceaux(F, len(P)); C = C if peint else couleurs(C, lab[F.ravel()]); U = np.zeros((F.size, 2))
        if not o['fixe']:
            N0, fn = normales(P, F); no = np.zeros_like(P); np.add.at(no, F.ravel(), np.repeat(np.linalg.norm(np.cross(P[F[:, 1]] - P[F[:, 0]], P[F[:, 2]] - P[F[:, 0]]), axis=1), 3)[:, None] * np.repeat(fn, 3, 0)); no /= np.linalg.norm(no, axis=1)[:, None] + 1e-15
            k = lab.max() + 1; bas, haut = np.full((k, 3), 1e9), np.full((k, 3), -1e9); np.minimum.at(bas, lab, P); np.maximum.at(haut, lab, P); ep = np.sort(haut - bas, 1); gros = ep[lab, 0] > ray * .8
            dep = bosse(monde(o) / (ray * 1.3)) * ray * .07 * np.where(gros, 1, .06) if perso else np.zeros(len(P))
            T = P[F]; fc = T.mean(1); ar = np.linalg.norm(np.cross(T[:, 1] - T[:, 0], T[:, 2] - T[:, 0]), axis=1) / 2; lf = lab[F[:, 0]]; large = ep[lf, 1] > ray * 1.5; brille = C[::3, 3] > .4
            inv = np.linalg.inv(o['M']); autres = np.concatenate([monde(q) for q in O if q is not o] or [np.zeros((0, 3))]); autres = autres @ inv[:3, :3].T + inv[:3, 3]
            nb = ar[large].sum() / (ray * ray * (8 if perso else 60)); nb = int(nb) + (rg.random() < nb % 1); nb = 0 if nu else min(nb, 5)
            if perso and not nu: nb = min(1, PAR_PERSO - pouces) if ar[large].sum() > 2.6 * ray * ray and o['nom'] not in ('arme', 'bouclier') else 0   # Benjamin : elles étaient « vraiment trop présentes »
            poids = ar * large * ~brille; pris = []; libre = np.ones(len(F), bool)
            for _ in range(nb * 14):
                if len(pris) >= nb or poids.sum() <= 0: break
                i = rg.choice(len(F), p=poids / poids.sum()); t = rg.random(2); t = 1 - t if t.sum() > 1 else t; c = T[i, 0] + t[0] * (T[i, 1] - T[i, 0]) + t[1] * (T[i, 2] - T[i, 0]); n = fn[i]; r = ray * rg.uniform(.75, 1.1)
                if any(np.linalg.norm(c - q) < 2 * ray for q in pris): continue
                proche = distance(c, T); touche = (proche < r) & (fn @ n > .1); dans = (np.linalg.norm(fc - c, axis=1) < r) & (fn @ n > .35)
                # assez de place, assez plat, rien qui brille, et rien d'autre sous le pouce
                plan = ar[touche].sum()
                if plan < 1.55 * r * r or brille[touche].any() or not libre[touche].all() or (dans.any() and (fn[dans] @ n).mean() < (.6 if perso else .72)): continue
                if perso and ((lf[proche < r * .8] != lf[i]).any() or (len(autres) and np.linalg.norm(autres - c, axis=1).min() < r * .33)): continue
                # l'empreinte ne doit pas dépasser du bord : on sonde un cercle tout autour
                u = np.cross(n, [.31, .2, .93]); u /= np.linalg.norm(u) + 1e-9; v = np.cross(n, u)
                if not perso and any(distance(c + .85 * r * (np.cos(a) * u + np.sin(a) * v), T[touche]).min() > .12 * r for a in np.arange(8) * np.pi / 4): continue
                pris.append(c); libre &= ~touche; a = rg.uniform(-.7, .7); u, v = u * np.cos(a) + v * np.sin(a), v * np.cos(a) - u * np.sin(a)
                q = np.linalg.norm(P - c, axis=1) / r; face = no @ n > .1; dep -= face * np.where(q < 1, (1 - np.minimum(q, 1) ** 2) ** 2, 0) * r * (.23 if perso else .3); dep += face * np.exp(-((q - 1.08) / .17) ** 2) * r * .07
                j = np.flatnonzero(touche); h = T[j] - c; co = (j[:, None] * 3 + np.arange(3)).ravel(); U[co] = np.stack([h @ u, h @ v], -1).reshape(-1, 2) / (2 * r) + .5; C[co, 3] = MARQUE
            P = P + no * dep[:, None]; pouces += len(pris)
        N, _ = normales(P, F); V = np.concatenate([P[F.ravel()], N, U, C], 1); _, un, ix = np.unique(np.round(V * 1e5).astype('i8'), axis=0, return_index=True, return_inverse=True); V = V[un]
        mailles.append((V[:, :3], V[:, 3:6], V[:, 6:8], V[:, 8:12], ix.ravel()))
    g.setdefault('asset', {})['extras'] = {'style': 'bd', 'empreintes': pouces}; ecrire(sortie, g, mailles)
    return pouces, sum(len(m[4]) // 3 for m in mailles), sum(len(m[0]) for m in mailles)


def empreinte(chemin):
    """l'image d'une empreinte : blanc = encre, noir = rien"""
    from PIL import Image
    n = 512; y, x = np.mgrid[:n, :n] / (n - 1) * 2 - 1; x = x / .80; yy = y + .16; xs = x + .30 * np.clip(yy, 0, 2) ** 2 + .05 * np.sin(4 * y); r = np.hypot(xs, np.minimum(yy, 0) * .92)
    bas = np.clip((yy - .42) / .35, 0, 1); bas = bas * bas * (3 - 2 * bas); ph = 5.6 * (r * (1 - bas) + (yy * 1.05 + .45 * x * x) * bas) + .12 * np.sin(3 * x + 2 * y)
    tr = np.clip((.5 + .5 * np.cos(2 * np.pi * ph) - .25) / .4, 0, 1); m = np.clip((.95 - np.hypot(x, y)) / .14, 0, 1); Image.fromarray((tr * m * m * (3 - 2 * m) * 255).astype('u1')).save(chemin)


if __name__ == '__main__':
    empreinte(os.path.join(ART, 'bd', 'empreinte.png')) if os.path.isdir(os.path.join(ART, 'bd')) or os.makedirs(os.path.join(ART, 'bd')) is None else None
    for nom in sys.argv[1:] or sorted(f[:-4] for d in DOSSIERS for f in os.listdir(os.path.join(ART, d)) if f.endswith('.glb')):
        d = next(d for d in DOSSIERS if os.path.exists(os.path.join(ART, d, nom + '.glb')))
        print(nom, '%d empreintes, %d triangles, %d sommets' % styliser(os.path.join(ART, d, nom + '.glb'), os.path.join(ART, 'bd', d, nom + '.glb'), d == 'personnages'))
