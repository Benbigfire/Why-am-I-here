# Cadres en pate a modeler pour des photos : tableau_4 a 6 (photos) et tableau_7 a 15 (parodies) (python seul, sans Blender).
# Chaque modele a deux objets : corps (le cadre) et photo (la toile, avec ses UV). Les photos n'y sont pas.
# Usage : python cadres_photos.py <dossier Art>
import json
import math
import os
import random
import struct
import sys


def lin(h):
    c = [int(h[i:i + 2], 16) / 255 for i in (1, 3, 5)]
    return [x / 12.92 if x <= .04045 else ((x + .055) / 1.055) ** 2.4 for x in c]


class Maille:
    def __init__(self):
        self.p, self.c, self.uv, self.f = [], [], [], []

    def grille(self, pts, n, m, coul, ferme_n=False):
        """n rangs de m points, relies entre eux"""
        b = len(self.p)
        for q in pts:
            self.p.append(q)
            k = random.uniform(.82, 1.15)
            self.c.append([min(1, x * k) for x in coul])
            self.uv.append((0, 0))
        for i in range(n if ferme_n else n - 1):
            for j in range(m - 1):
                a, d = b + i * m + j, b + ((i + 1) % n) * m + j
                self.f += [(a, d, d + 1), (a, d + 1, a + 1)]

    def boule(self, o, r, coul, seg=12):
        pts = []
        for i in range(seg // 2 + 1):
            t = math.pi * i / (seg // 2)
            for j in range(seg + 1):
                a = 2 * math.pi * j / seg
                pts.append((o[0] + r[0] * math.sin(t) * math.cos(a), o[1] + r[1] * math.cos(t), o[2] + r[2] * math.sin(t) * math.sin(a)))
        self.grille(pts, seg // 2 + 1, seg + 1, coul)
        self.oriente(o, (seg // 2) * seg * 2)

    def oriente(self, o, n):
        for k in range(len(self.f) - n, len(self.f)):
            a, b, c = (self.p[i] for i in self.f[k])
            u, v = [b[i] - a[i] for i in range(3)], [c[i] - a[i] for i in range(3)]
            w = (u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0])
            if sum(w[i] * (a[i] + b[i] + c[i] - 3 * o[i]) for i in range(3)) < 0:
                self.f[k] = (self.f[k][0], self.f[k][2], self.f[k][1])

    def normales(self):
        n = [[0, 0, 0] for _ in self.p]
        cle = {}
        ids = [cle.setdefault(tuple(round(x, 4) for x in q), i) for i, q in enumerate(self.p)]
        for t in self.f:
            a, b, c = (self.p[i] for i in t)
            u, v = [b[i] - a[i] for i in range(3)], [c[i] - a[i] for i in range(3)]
            w = (u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0])
            for i in t:
                for k in range(3):
                    n[ids[i]][k] += w[k]
        r = []
        for i in ids:
            l = math.sqrt(sum(x * x for x in n[i])) or 1
            r.append([x / l for x in n[i]])
        return r


def cadre(w, h, coul, orne):
    """w, h : la photo, en metres ; la face regarde vers +Z, le haut vers +Y"""
    m = Maille()
    L, E, N = .15, .11, 10
    profil = [(-.02, -.03)] + [(L * (.5 - .5 * math.cos(math.pi * k / 7)), E * math.sin(math.pi * k / 7) ** .7 + .01) for k in range(8)] + [(L, -.03)]
    coins = [(-1, -1), (1, -1), (1, 1), (-1, 1)]
    pts = []
    for q in range(4):
        a, b = coins[q], coins[(q + 1) % 4]
        for i in range(N):
            t = i / N
            sx, sy = a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t
            v = random.uniform(-.008, .008)
            for d, z in profil:
                pts.append((sx * (w / 2 + d + v), sy * (h / 2 + d + v), z + (v if z > 0 else 0)))
    avant = len(m.f)
    m.grille(pts, 4 * N, len(profil), lin(coul), True)
    # vers l'exterieur du boudin : son axe est au milieu de la largeur
    for k in range(avant, len(m.f)):
        a, b, c = (m.p[i] for i in m.f[k])
        g = [(a[i] + b[i] + c[i]) / 3 for i in range(3)]
        dx, dy = abs(g[0]) - w / 2, abs(g[1]) - h / 2
        s = [math.copysign(1, g[0]) * (dx - L / 2) if dx > dy else 0, math.copysign(1, g[1]) * (dy - L / 2) if dy >= dx else 0, g[2]]
        u, v = [b[i] - a[i] for i in range(3)], [c[i] - a[i] for i in range(3)]
        n = (u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0])
        if sum(n[i] * s[i] for i in range(3)) < 0:
            m.f[k] = (m.f[k][0], m.f[k][2], m.f[k][1])
    o = lin(orne)
    for x, y in coins:
        m.boule((x * (w / 2 + L / 2), y * (h / 2 + L / 2), .07), (.11, .11, .09), o)
    for x, y, r in ((0, .03, .1), (-.14, 0, .065), (.14, 0, .065)):
        m.boule((x, h / 2 + L / 2 + y, .08), (r, r, r * .8), o)
    p = Maille()
    p.p = [(-w / 2 - .02, -h / 2 - .02, .03), (w / 2 + .02, -h / 2 - .02, .03), (w / 2 + .02, h / 2 + .02, .03), (-w / 2 - .02, h / 2 + .02, .03)]
    p.uv = [(0, 1), (1, 1), (1, 0), (0, 0)]
    p.c = [[1, 1, 1]] * 4
    p.f = [(0, 1, 2), (0, 2, 3)]
    return m, p


def ecrire(chemin, objets):
    bin_, vues, acc, noeuds, mailles = b"", [], [], [], []

    def ajoute(data, cible, **k):
        nonlocal bin_
        vues.append({"buffer": 0, "byteOffset": len(bin_), "byteLength": len(data), "target": cible})
        bin_ += data + b"\0" * (-len(data) % 4)
        acc.append(dict(bufferView=len(vues) - 1, **k))
        return len(acc) - 1
    for nom, m in objets:
        n = len(m.p)
        f3 = lambda L: b"".join(struct.pack("<3f", *q) for q in L)
        at = {"POSITION": ajoute(f3(m.p), 34962, componentType=5126, count=n, type="VEC3", min=[min(q[i] for q in m.p) for i in range(3)], max=[max(q[i] for q in m.p) for i in range(3)]),
              "NORMAL": ajoute(f3(m.normales()), 34962, componentType=5126, count=n, type="VEC3"),
              "TEXCOORD_0": ajoute(b"".join(struct.pack("<2f", *q) for q in m.uv), 34962, componentType=5126, count=n, type="VEC2"),
              "COLOR_0": ajoute(b"".join(struct.pack("<4H", *[int(x * 65535) for x in q], 0) for q in m.c), 34962, componentType=5123, count=n, type="VEC4", normalized=True)}
        idx = ajoute(b"".join(struct.pack("<3I", *t) for t in m.f), 34963, componentType=5125, count=3 * len(m.f), type="SCALAR")
        mailles.append({"name": nom, "primitives": [{"attributes": at, "indices": idx, "material": 0}]})
        noeuds.append({"name": nom, "mesh": len(mailles) - 1})
    j = json.dumps({"asset": {"version": "2.0", "generator": "Why Am I Here art"}, "scene": 0, "scenes": [{"nodes": list(range(len(noeuds)))}], "nodes": noeuds, "meshes": mailles,
                    "accessors": acc, "bufferViews": vues, "materials": [{"name": "M_Argile", "pbrMetallicRoughness": {"metallicFactor": 0, "roughnessFactor": .75}}], "buffers": [{"byteLength": len(bin_)}]}).encode()
    j += b" " * (-len(j) % 4)
    with open(chemin, "wb") as f:
        f.write(struct.pack("<4sII", b"glTF", 2, 28 + len(j) + len(bin_)) + struct.pack("<I4s", len(j), b"JSON") + j + struct.pack("<I4s", len(bin_), b"BIN\0") + bin_)


# largeur et hauteur de la photo, couleur du cadre, couleur des boules
CADRES = {"tableau_4": (.92, 1.15, "#c8922e", "#7a2a30"), "tableau_5": (.75, 1.16, "#6a4a9a", "#e0b040"), "tableau_6": (1.2, 1.03, "#2f7a4a", "#e0b040"),
          "tableau_7": (.86, 1.147, "#8a3226", "#e0b040"), "tableau_8": (.86, 1.147, "#2f4f7a", "#d8d2c0"), "tableau_9": (1.05, 1.05, "#8d8f98", "#4a3a5a"), "tableau_10": (1.06, 1.152, "#c8922e", "#4a4fae"),
          "tableau_11": (1.26, 1.05, "#7a4a2c", "#dfe3ec"), "tableau_12": (1.05, 1.05, "#5a3a9a", "#e0b040"),
          "tableau_13": (.86, 1.147, "#b06a2c", "#4a4a5c"), "tableau_14": (1.24, 1.112, "#3a4654", "#f08a2c"), "tableau_15": (1.28, 1.05, "#dc3a2a", "#f4c21e")}

if __name__ == "__main__":
    art = sys.argv[1]
    mf = os.path.join(art, "manifest.json")
    with open(mf, encoding="utf-8") as f:
        man = json.load(f)
    liste = [e for e in man["fichiers"] if os.path.basename(e["fichier"])[:-4] not in CADRES]
    ou = max(i for i, e in enumerate(liste) if "tableau_" in e["fichier"]) + 1
    for k, (nom, (w, h, c, o)) in enumerate(CADRES.items()):
        random.seed(40 + k)
        corps, photo = cadre(w, h, c, o)
        ecrire(os.path.join(art, "decor", nom + ".glb"), [("corps", corps), ("photo", photo)])
        T = len(corps.f) + 2
        liste.insert(ou + k, {"fichier": "decor/%s.glb" % nom, "triangles_affiches": T, "hauteur_totale_m": round(h / 2 + .28, 2), "objets": [
            {"nom": n, "parent": None, "pivot_parent_m": [0., 0., 0.], "pivot_monde_m": [0., 0., 0.], "triangles": t, "visible_au_depart": True} for n, t in (("corps", T - 2), ("photo", 2))]})
        print(nom, T)
    man["fichiers"] = liste
    with open(mf, "w", encoding="utf-8", newline="\n") as f:
        json.dump(man, f, ensure_ascii=False, indent=1)
        f.write("\n")
