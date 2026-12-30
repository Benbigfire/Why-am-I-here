"""Musique de l'entremonde : spirale, nuit liquide, page blanche (trois boucles), puis les couleurs et le désert (un seul morceau).
Usage : python3 entremonde.py [dossier de sortie] [nom ...]     écrit MUS_entre_<nom>.ogg
Tout est calculé ici, sans échantillon ni instrument de banque : la musique est à nous.
Les trois boucles sont en ré majeur sur une même note tenue, sans battement : on peut fondre l'une dans l'autre à n'importe quel moment.
BOUM : seconde où le désert s'ouvre dans « couleurs ». Pour changer la durée de la montée, changer ce chiffre."""
import functools, os, sys
import numpy as np, soundfile as sf
from multiprocessing import Pool
SR = 44100; T = 96.; MES = 8.; BOUM = 16.; FIN = 38.
NOTES = {n: i for i, n in enumerate('C C# D D# E F F# G G# A A# B'.split())}
def m(n): return NOTES[n[:-1]] + 12 * int(n[-1]) + 12
def hz(n): return 440 * 2 ** ((n - 69) / 12)
# basse, puis les quatre voix ; huit secondes par accord
ACCORDS = [(b, v.split()) for b, v in (('D2', 'A3 C#4 E4 F#4'), ('G2', 'G3 B3 D4 F#4'), ('B1', 'A3 B3 D4 E4'), ('E2', 'G3 B3 E4 F#4'), ('G2', 'B3 D4 F#4 A4'), ('F#2', 'A3 D4 E4 A4'),
    ('F#2', 'A3 C#4 F#4 B4'), ('B1', 'B3 C#4 D4 F#4'), ('G2', 'B3 D4 F#4 C#5'), ('E2', 'G3 B3 D4 E4'), ('A2', 'A3 D4 E4 B4'), ('A2', 'G3 B3 E4 A4'))]
# l'air de l'entremonde : (note, durée en s). On l'entend par bouts dans la nuit, simple sur la page blanche, en entier dans les couleurs
AIR = (('A4', 2), ('B4', 1), ('F#5', 3), ('E5', 2), ('D5', 4), ('B4', 2), ('D5', 1), ('A4', 5))


class Piste:
    """une piste stéréo ; en boucle, ce qui dépasse la fin revient au début"""
    def __init__(s, d, boucle=True): s.n = int(d * SR); s.b = boucle; s.y = np.zeros((s.n, 2)); s.envoi = np.zeros((s.n, 2))
    def pose(s, x, t, v=1., pan=0., salle=.5):
        """pan de -1 à 1 ; un nombre ou un tableau (le son bouge)"""
        if x.ndim == 1: a = (np.asarray(pan) + 1) * np.pi / 4; x = np.stack([x * np.cos(a), x * np.sin(a)], 1) * 1.2
        i = int(t * SR); k = np.arange(i, i + len(x))
        if s.b: k %= s.n
        else: g = (k >= 0) & (k < s.n); k = k[g]; x = x[g]
        s.y[k] += x * v; s.envoi[k] += x * v * salle      # aucun son posé n'est plus long que la boucle
    def fini(s, duree=6.5, humide=1.):
        """un très grand espace, doux dans l'aigu ; circulaire si c'est une boucle : aucun raccord"""
        r = np.random.default_rng(7); n = int(duree * 1.3 * SR); t = np.arange(n) / SR; L = s.n if s.b else s.n + n; e = np.zeros((L, 2))
        for c in (0, 1):
            ir = np.zeros(n)
            for a, b, d, g in ((60, 400, 1., .8), (400, 1600, .85, 1.), (1600, 4200, .5, .7), (4200, 9000, .28, .35)): ir += filtre(r.normal(0, 1, n), a, b) * np.exp(-6.9 * t / (duree * d)) * g
            ir *= np.clip((t - .025) / .12, 0, 1); ir /= np.sqrt((ir ** 2).sum()); e[:, c] = np.fft.irfft(np.fft.rfft(s.envoi[:, c], L) * np.fft.rfft(ir, L), L)
        souffle = 1 + (.2 * np.sin(2 * np.pi * np.arange(s.n) / s.n * round(s.n / SR / 16)) if s.b else 0 * np.arange(s.n)); return (s.y + e[:s.n] * humide) * souffle[:, None]     # tout enfle et se retire, comme on respire en dormant


def filtre(x, a, b):
    """passe-bande très doux, sur un son qui boucle"""
    X = np.fft.rfft(x, axis=0); f = np.fft.rfftfreq(len(x), 1 / SR); g = 1 / (1 + (a / np.maximum(f, 1e-3)) ** 4) / (1 + (f / b) ** 4)
    return np.fft.irfft(X * (g if x.ndim == 1 else g[:, None]), len(x), axis=0)
OUH = ((330, 90, 1.), (800, 130, .35), (2500, 300, .05)); AAH = ((620, 130, 1.), (1080, 160, .55), (2600, 300, .12))
@functools.lru_cache(None)
def nappe(n, sorte, d):
    """une note tenue faite de milliers de sons purs voisins : elle respire toute seule et boucle sans raccord"""
    f0 = hz(n); N = int(d * SR); f = np.fft.rfftfreq(N, 1 / SR); r = np.random.default_rng(n * 13 + len(sorte)); S = np.zeros(len(f)); df = f[1]
    pente, large, maxi = {'chaud': (1.9, 26, 14), 'verre': (2.4, 9, 6), 'air': (1.5, 48, 10), 'ouh': (1.1, 22, 24), 'aah': (1.05, 24, 30), 'grave': (2.6, 7, 5)}[sorte]
    for h in range(1, maxi + 1):
        c = f0 * h * (1.0 if sorte != 'verre' else 1 + .0006 * h * h); a = h ** -pente
        if c > 9000: break
        if sorte in ('ouh', 'aah'): a *= .02 + sum(g * np.exp(-.5 * ((c - q) / w) ** 2) for q, w, g in (OUH if sorte == 'ouh' else AAH))
        w = max(.12, c * (2 ** (large / 1200) - 1)); i = int(c / df); k = np.arange(max(1, i - int(4 * w / df)), min(len(S), i + int(4 * w / df))); S[k] += a * np.exp(-.5 * ((f[k] - c) / w) ** 2) / np.sqrt(w)
    y = np.stack([np.fft.irfft(S * np.exp(2j * np.pi * r.uniform(0, 1, len(S))), N) for _ in (0, 1)], 1); mid = y.mean(1, keepdims=True); y = mid + .55 * (y - mid)
    return y / np.sqrt((y ** 2).mean())
def forme(d, monte, tombe):
    n = int(d * SR); t = np.arange(n) / SR; return (np.sin(np.pi / 2 * np.clip(t / monte, 0, 1)) ** 2 * np.sin(np.pi / 2 * np.clip((d - t) / tombe, 0, 1)) ** 2)[:, None]
def tenue(p, n, sorte, t, d, v, monte=3., tombe=4., salle=.5):
    x = nappe(n, sorte, T); k = np.arange(int(t * SR), int(t * SR) + int(d * SR)) % len(x); p.pose(x[k] * forme(d, monte, tombe), t, v, salle=salle)
def accords(p, sorte, v, L=ACCORDS, oct=0, voix=(0, 1, 2, 3), salle=.5):
    for i, (b, N) in enumerate(L):
        for q in voix: tenue(p, m(N[q]) + 12 * oct, sorte, i * MES - 1.5 + .35 * q, MES + 4.5, v * (1, .9, .8, .7)[q], 3.2, 4.2, salle)
def basse(p, v, L=ACCORDS):
    for i, (b, _) in enumerate(L): tenue(p, m(b), 'grave', i * MES - .5, MES + 2.5, v, 2., 2.5, .1)


# ------------------------------------------------------------------ les notes jouées
def perle(n, d=5., dur=.35):
    """une note de verre : un sinus, sa petite cloche, une attaque ronde"""
    t = np.arange(int(d * SR)) / SR; f = hz(n); x = np.sin(2 * np.pi * f * t + dur * np.exp(-t * 5) * np.sin(2 * np.pi * f * 3.0 * t)) * np.exp(-t * 1.25)
    x += .22 * np.sin(2 * np.pi * f * 2.001 * t) * np.exp(-t * 2.2) + .05 * np.sin(2 * np.pi * f * 5.02 * t) * np.exp(-t * 7); return x * np.clip(t / .012, 0, 1) * np.clip((d - t) / .5, 0, 1)
def feutre(n, d=6.):
    """un piano étouffé, tout près"""
    t = np.arange(int(d * SR)) / SR; f = hz(n); x = sum(h ** -1.7 * np.sin(2 * np.pi * f * h * np.sqrt(1 + .0002 * h * h) * t + h) * np.exp(-t * (.55 + .5 * h)) for h in range(1, 9) if f * h < 6000)
    c = filtre(np.random.default_rng(n).normal(0, 1, len(t)), 120, 500) * np.exp(-t * 60) * .35; return (x + c) * np.clip(t / .008, 0, 1) * np.clip((d - t) / .5, 0, 1)
def goutte(n, r, d=.5):
    """une goutte accordée : la note monte à peine en tombant dans l'eau"""
    t = np.arange(int(d * SR)) / SR; f = hz(n) * (1 + .35 * np.exp(-t * 55) - .06 * np.exp(-t * 9)); return np.sin(2 * np.pi * np.cumsum(f) / SR) * np.exp(-t * r.uniform(9, 14)) * np.clip(t / .004, 0, 1)
def glisse(L, vib=.12, d_fin=2.5, retard=.45, sorte=0):
    """un chant qui glisse d'une note à l'autre, comme une scie musicale ou une guitare couchée. L = (note, durée)"""
    D = sum(q for _, q in L) + d_fin; n = int(D * SR); t = np.arange(n) / SR; c = np.zeros(n); a = 0; v = np.zeros(n)
    for k, (no, q) in enumerate(L): i = int(a * SR); c[i:] = m(no) if isinstance(no, str) else no; v[i:int((a + q) * SR)] = 1; a += q
    e = lambda x, s: np.convolve(np.pad(x, (len(w(s)) // 2, len(w(s)) - 1 - len(w(s)) // 2), 'edge'), w(s), 'valid') if len(x) < 5000 else np.interp(np.arange(len(x)), np.arange(0, len(x), 64), e(x[::64], s / 64))
    w = lambda s: np.hanning(max(3, int(s * SR))) / np.hanning(max(3, int(s * SR))).sum()
    c = e(c, retard); v = e(v, 1.6); c += vib * np.sin(2 * np.pi * 4.6 * t) * np.clip(np.sin(2 * np.pi * t / 5.3) * .5 + .5, .2, 1); ph = 2 * np.pi * np.cumsum(hz(c)) / SR
    x = np.sin(ph) + (.16 * np.sin(2 * ph) + .05 * np.sin(3 * ph) if sorte == 0 else .4 * np.sin(2 * ph) + .22 * np.sin(3 * ph) + .1 * np.sin(4 * ph) + .05 * np.sin(5 * ph)); return x * v
def echo(p, x, t, v, pan, pas=1.5, n=3, salle=.8):
    for k in range(n): p.pose(x, t + k * pas, v * .42 ** k, pan * (-1) ** k, salle)
def houle(p, quand, v, a=120, b=700, r=None):
    """une vague lente, très loin : elle enfle, passe et se retire"""
    for k, (t, d) in enumerate(quand):
        n = int(d * SR); q = np.linspace(0, 1, n); x = r.normal(0, 1, n); sombre = filtre(x, a, b); clair = filtre(x, b * .7, b * 3.4)
        g = np.sin(np.pi * q ** .8) ** 2; y = sombre * g + clair * g ** 3 * .35; p.pose(y / np.sqrt((y ** 2).mean()), t, v, np.sin(q * np.pi) * .5 * (-1) ** k, .3)
def ecrit(nom, x, dossier, niveau, boucle=True):
    x = filtre(x, 28, 11000); ref = x if boucle else x[int(2 * SR):int((BOUM + 8) * SR)]; x = x * niveau / np.sqrt((ref ** 2).mean()); c = np.abs(x).max(); x = np.where(np.abs(x) > .7, np.sign(x) * (.7 + .25 * np.tanh((np.abs(x) - .7) / .25)), x)
    if not boucle: x[-int(6 * SR):] *= np.linspace(1, 0, int(6 * SR))[:, None] ** 1.5; x[:200] *= np.linspace(0, 1, 200)[:, None]
    with sf.SoundFile(os.path.join(dossier, f'MUS_entre_{nom}.ogg'), 'w', SR, 2, format='OGG', subtype='VORBIS', compression_level=.5) as o:
        for i in range(0, len(x), SR): o.write(x[i:i + SR].astype(np.float32))
    saut = np.abs(x[0] - x[-1]).max(); pas = np.abs(np.diff(x[:SR], axis=0)).max(); print(f'MUS_entre_{nom}.ogg {len(x) / SR:.1f} s  crête {c:.2f}  raccord {saut:.4f} (pas normal {pas:.4f})', flush=True)


# ------------------------------------------------------------------ 1. la spirale : des perles qui montent sans fin et tournent autour de la tête
def spirale():
    d = 48.; p = Piste(d); L = ACCORDS[:6]; r = np.random.default_rng(1)
    accords(p, 'chaud', .05, L); accords(p, 'air', .02, L, 1); basse(p, .13, L)
    gamme = [k for k in range(50, 105) if k % 12 in (2, 4, 6, 9, 11)]; pas = .25; k = 0
    for i in range(int(d / pas)):                      # l'escalier qui monte toujours : chaque perle naît tout bas et s'éteint tout en haut
        for etage in range(-1, 3):
            g = 15 * etage + (i * 15 / 64) % 15; q = int(g) + (0, 2, 1, 3)[i % 4]
            if 0 <= q < len(gamme): n = gamme[q]; v = np.exp(-.5 * ((n - 74) / 8.5) ** 2); p.pose(perle(n, 2.6, .2), i * pas + r.uniform(0, .03), .05 * v, .85 * np.sin(2 * np.pi * i * pas / 6 + etage), .8)
    n = int(d * SR); q = np.arange(n) / SR; x = filtre(r.normal(0, 1, n), 180, 900) * (.6 + .4 * np.sin(2 * np.pi * q / 6)); p.pose(x / np.sqrt((x ** 2).mean()), 0, .022, .7 * np.sin(2 * np.pi * q / 6 + 1), .4)
    p.pose(glisse((('D4', 5), ('A4', 5), ('B4', 4), ('F#5', 7)), .08, 3, 2.5), 10, .035, .2, 1.); return p.fini()
# ------------------------------------------------------------------ 2. la nuit liquide : on flotte, des gouttes accordées, un chant au loin
def nuit():
    p = Piste(T); r = np.random.default_rng(2); accords(p, 'chaud', .06); accords(p, 'ouh', .03, salle=.9); accords(p, 'verre', .022, oct=1, voix=(1, 3), salle=1.); accords(p, 'air', .02, oct=1, voix=(0, 2, 3), salle=1.); basse(p, .15)
    houle(p, ((2, 15), (19, 13), (36, 17), (52, 12), (69, 16), (86, 14)), .03, r=r)
    t = 3.
    while t < T - 1:                                   # jamais le même écart, jamais la même note deux fois de suite
        N = ACCORDS[int(t // MES) % 12][1]; n = m(N[r.integers(4)]) + 12 * r.integers(1, 3); echo(p, goutte(n, r), t, r.uniform(.045, .085), r.uniform(-.8, .8), r.uniform(.5, .8), 4, 1.); t += r.uniform(1.1, 5.2)
    p.pose(glisse(AIR[:5], .1, 3, .9), 12, .05, -.25, 1.2); p.pose(glisse((('F#5', 3), ('E5', 2), ('C#5', 3), ('D5', 6)), .1, 3, .9), 40, .042, .3, 1.2); p.pose(glisse(AIR[5:], .1, 3, .9), 68, .05, -.1, 1.2)
    for t, n in ((28, 'F#5'), (30.6, 'A5'), (58, 'E5'), (60.2, 'B5'), (63.5, 'A5'), (84, 'D5'), (87, 'E5')): echo(p, perle(m(n)), t, .035, r.uniform(-.6, .6), 1.9, 3, 1.1)
    return p.fini(7.5, 1.1)
# ------------------------------------------------------------------ 3. la page blanche : presque rien, un piano étouffé et de l'air
def page():
    p = Piste(T); r = np.random.default_rng(3); accords(p, 'air', .022, oct=1, salle=.9); accords(p, 'verre', .016, voix=(0, 2, 3), salle=.9); accords(p, 'chaud', .022); basse(p, .07)
    def air(L, t, v, oct=0):
        for n, q in L: p.pose(feutre(m(n) + 12 * oct), t, v * r.uniform(.85, 1.05), r.uniform(-.15, .15), .75); t += q * 1.25 + r.uniform(-.04, .07)
    air(AIR[:5], 2, .13); air(AIR[5:], 26, .12); air((('F#4', 2), ('A4', 1), ('C#5', 4), ('B4', 3)), 42, .11); air(AIR[:4], 58, .12); air((('G4', 2), ('B4', 2), ('D5', 5)), 74, .11); air((('E5', 2), ('D5', 1), ('B4', 5)), 84.5, .1)
    for t, n in ((1.6, 'D3'), (17.5, 'G3'), (33, 'A3'), (50, 'F#3'), (66, 'D3'), (81, 'E3'), (90, 'A3')): p.pose(feutre(m(n), 8), t, .1, -.2, .6)
    for t, n in ((14, 'A5'), (21, 'E6'), (38, 'D6'), (54, 'B5'), (55.3, 'F#6'), (71, 'A5'), (93, 'E6')): echo(p, perle(m(n), 5, .15), t, .024, r.uniform(-.7, .7), 1.7, 3, 1.2)
    return p.fini(7., 1.)
# ------------------------------------------------------------------ 4. les couleurs : huit entrent une par une, le monde se construit, le désert s'ouvre
def couleurs():
    p = Piste(FIN, False); r = np.random.default_rng(4); B = BOUM; PREMIERE = 4.; pas = (B - PREMIERE) / 8
    tenue(p, m('D2'), 'grave', 0, B + 1, .09, 4, 1.5, .1); [tenue(p, m(k), q, 0, B + 1, v, 1.2, 2) for k, q, v in (('A3', 'verre', .04), ('D4', 'air', .04), ('E4', 'chaud', .035))]
    for i, (n, s) in enumerate((('D4', 'chaud'), ('F#4', 'chaud'), ('A4', 'ouh'), ('B4', 'chaud'), ('C#5', 'ouh'), ('E5', 'chaud'), ('F#5', 'aah'), ('A5', 'ouh'))):
        t = PREMIERE + i * pas; tenue(p, m(n), s, t, B + 1.5 - t, .034 + .003 * i, 1.8, 2, .7)
        for k, o in enumerate((0, 7, 12)): echo(p, perle(m(n) + (o if o != 7 or m(n) % 12 in (2, 4, 6, 9, 11) else 5), 5, .3), t + .11 * k, .05 + .005 * i, (-.7, .7)[i % 2] * (1 - .3 * k), .8, 2, 1.)
    p.pose(glisse((('A4', 3), ('D5', 3)), .08, 2, 1.5), .3, .03, -.2, 1.2)      # les quatre premières secondes : on flotte encore
    n = int(B * SR); q = np.linspace(0, 1, n); x = r.normal(0, 1, n); x = filtre(x, 150, 700) * (1 - q)[:, ] + filtre(x, 700, 4500) * q; p.pose(x * q ** 2.6 / np.sqrt((x ** 2).mean()), 0, .1, .6 * np.sin(q * 14), .5)
    # le boum : doux et très grave, puis tout l'accord s'ouvre
    t = np.arange(int(3.5 * SR)) / SR; p.pose(np.sin(2 * np.pi * np.cumsum(36.7 + 45 * np.exp(-t * 16)) / SR) * np.exp(-t * 1.5) * np.clip(t / .01, 0, 1), B, .6, 0, .15)
    D = FIN - B
    for k, (n, s, v) in enumerate((('D2', 'grave', .2), ('D3', 'chaud', .09), ('A3', 'chaud', .08), ('D4', 'aah', .07), ('F#4', 'chaud', .065), ('A4', 'aah', .06), ('E5', 'ouh', .035), ('F#5', 'verre', .016))): tenue(p, m(n), s, B - .05, D * (.62 if s == 'aah' else .95), v, .5 + .15 * k, D * .5, .6)
    for k, n in enumerate(('D4', 'A4', 'D5', 'F#5', 'A5', 'E6')): p.pose(perle(m(n), 6), B + .05 * k, .06, (-.6, .6)[k % 2], 1.)
    p.pose(glisse(AIR, .16, 3, .35, 1), B + 1.2, .08, .15, .9)     # l'air en entier, sur une guitare qui glisse : déjà l'Ouest
    for t, n in ((B + 5, 'D3'), (B + 9, 'A3'), (B + 13, 'D3')): p.pose(feutre(m(n), 8), t, .1, -.2, .6)
    n = int((D - 5) * SR); q = np.linspace(0, 1, n); x = filtre(r.normal(0, 1, n), 200, 1100); p.pose(x / np.sqrt((x ** 2).mean()) * np.sin(np.pi * q ** .7) ** 2 * (.7 + .3 * np.sin(q * 23)), B + 5, .035, .5 * np.sin(q * 8), .3)
    return p.fini(6., .9)


# un peu plus fort que les musiques d'étage au repos (0,062) : pas fort, mais présent
MORCEAUX = {'spirale': (spirale, .066, True), 'nuit': (nuit, .066, True), 'page': (page, .046, True), 'couleurs': (couleurs, .08, False)}
def fait(a): nom, dossier = a; f, v, b = MORCEAUX[nom]; ecrit(nom, f(), dossier, v, b)
if __name__ == '__main__':
    D = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'); os.makedirs(D, exist_ok=True)
    with Pool(4) as q: q.map(fait, [(n, D) for n in (sys.argv[2:] or MORCEAUX)], chunksize=1)
