"""Musique de l'Ouest. Demande de Benjamin (2026-12-30) : du vrai western, « on est tout seul là-dessus, il y a de la boucane de partout ».
Une guitare électrique douce, un harmonica loin dans la fumée, des bottes et des éperons, une cloche, le vent. Beaucoup de silence.
Version 2 : il a trouvé la guitare « trop forte » et « trop ominous ». Elle est trois fois moins forte, plus haute, elle tremble à peine, et tout est passé en sol majeur : seul, mais pas en danger.
L'air est à nous. Sol majeur, 60 à la noire, 36 mesures : comme le piano du saloon.
Usage : python3 ouest.py [dossier] [pistes]     écrit MUS_ouest.ogg ; avec « pistes », chaque instrument à part (pour l'écoute). Demande fluidsynth pour l'harmonica (FluidR3 GM, licence MIT)."""
import functools, os, sys
import numpy as np, soundfile as sf
from multiprocessing import Pool
from scipy.signal import lfilter
import entremonde as E
from entremonde import SR, Piste, m, hz, tenue, echo, filtre, glisse
from musiques import Partition, h as note_midi, ICI
MES = 4.; N = 36; DUREE = N * MES        # une noire dure une seconde
# un accord par mesure : (basse, notes)
_ = {'Em': ('E2', 'B2 E3 G3 B3 E4'), 'C': ('C3', 'G2 C3 E3 G3 C4'), 'G': ('G2', 'B2 D3 G3 B3 D4'), 'D': ('D3', 'A2 D3 F#3 A3 D4'), 'Am': ('A2', 'A2 E3 A3 C4 E4'), 'B7': ('B2', 'B2 D#3 A3 B3 F#4')}
ACC = [_[a] for a in ('G G C C  G G C D  G G G D  C G Am D  C G  G D C G  Am Em C D  G D C G  Am D G G  C G').split()]
assert len(ACC) == N


@functools.lru_cache(None)
def corde(n, d=6., pince=.13, brillant=.75, tient=1., k=0):
    """une corde pincée : un petit choc qui fait le tour de la corde et perd ses aigus à chaque passage"""
    f = hz(n); s = .5 - .38 * brillant; L = int(SR / f - s); f0 = SR / (L + s); r = np.random.default_rng(n * 7 + k); x = np.zeros(int(d * SR * 1.06))
    c = r.uniform(-1, 1, L); c = lfilter([.55], [1, -.45], c); q = max(1, int(L * pince)); c = c - np.roll(c, q); x[:L] = c - c.mean()
    perte = 10 ** (-3 / (f * 5.5 * tient)); a = np.zeros(L + 2); a[0] = 1; a[L] = -perte * (1 - s); a[L + 1] = -perte * s; y = lfilter([1], a, x)
    y = np.interp(np.arange(int(d * SR)) * f / f0, np.arange(len(y)), y); y /= np.abs(y).max(); t = np.arange(len(y)) / SR; return y * np.clip((d - t) / .6, 0, 1)
def plie(x, de, temps):
    """la note arrive par en dessous (ou par en dessus) et glisse à sa place"""
    n = len(x); t = np.arange(n) / SR; v = 2 ** (de * np.clip(1 - t / temps, 0, 1) ** 1.5 / 12); return np.interp(np.cumsum(v) - v[0], np.arange(n), x, right=0)
def ampli(x, vitesse=4.4, creux=.18, chaud=1.):
    """un vieil ampli à lampes : il tremble, il chauffe un peu"""
    t = np.arange(len(x)) / SR; y = filtre(np.concatenate([x, np.zeros(2048)]), 75, 3800)[:len(x)]; y = np.tanh(y * chaud) / chaud; return y * (1 - creux * np.clip(t / .5, 0, 1) * (.5 + .5 * np.sin(2 * np.pi * vitesse * t)))


# l'air de l'homme seul : (mesure, [(note, temps, durée, glissade)])
APPEL = [('G2', 0, 5, 0), ('D3', 1.5, 3, 0), ('G3', 2, 4, -1), ('B3', 3.5, 3, 0), ('A3', 4.5, 3, 0), ('D3', 6, 3, 0), ('G3', 6.5, 4, 0)]
REPONSE = [('C3', 0, 5, 0), ('G3', 1.5, 3, 0), ('E3', 2, 4, -1), ('A3', 3.5, 3, 0), ('G3', 4.5, 2, 0), ('E3', 5, 2, 0), ('D3', 5.5, 2, 0), ('E3', 6, 4, 0)]
GRAND = [  # huit mesures, sur G D C G Am Em C D
    ('B3', 0, 4, -2), ('G3', 2.5, 2, 0), ('B3', 3, 2, 0), ('A3', 4, 4, 0), ('F#3', 6, 2, 0), ('D3', 7, 2, 0), ('E3', 8, 4, -1), ('G3', 10, 2, 0), ('C4', 11, 2, 0), ('B3', 12, 5, 0), ('D3', 15, 2, 0),
    ('C4', 16, 4, -2), ('B3', 18, 2, 0), ('A3', 19, 2, 0), ('G3', 20, 4, 0), ('E3', 22.5, 3, 0), ('E3', 24, 3, 0), ('G3', 25.5, 2, 0), ('A3', 26.5, 2, 0), ('F#3', 28, 4, -1), ('A3', 30.5, 4, 0)]
def guitare():
    p = Piste(DUREE); r = np.random.default_rng(1)
    def joue(L, me, v=1., pan=-.12):
        for no, t, d, g in L:
            x = corde(m(no), d + 1.5, .1, .8, 2.2, r.integers(3)); x = plie(x, g, .16) if g else x; x = ampli(x); echo(p, x, me * MES + t + r.uniform(0, .025), .2 * v * r.uniform(.88, 1.08), pan, .5, 3, .55)
    joue(APPEL, 0, .8); joue(REPONSE, 2, .8); joue(APPEL, 4); joue([('C3', 0, 6, 0), ('G3', 1.5, 4, 0), ('E3', 2.5, 5, -1), ('D3', 5, 2, 0), ('F#3', 5.5, 4, 0)], 6)
    joue(APPEL, 8, .6); joue(GRAND, 18); joue(GRAND[:11], 26, .95); joue(APPEL[:4], 32, .8); joue([('C3', 0, 5, 0), ('E3', 2, 4, 0), ('G2', 4, 5, 0), ('D3', 5.5, 4, 0)], 34, .6)
    for me in range(10, 16):                 # sous l'harmonica, elle ne pose que la basse
        joue([(ACC[me][0], 0, 4, 0)], me, .45)
    joue([('C3', 0, 5, 0), ('G3', 3, 4, 0), ('B3', 5, 4, 0)], 16, .7)
    return p.fini(3.6, .8)
def seche():
    """une guitare de bois au coin du feu : elle égrène les accords, puis les gratte quand l'air s'ouvre"""
    p = Piste(DUREE); r = np.random.default_rng(2)
    for me in range(2, 34):
        L = ACC[me][1].split(); v = np.interp(me, (2, 10, 16, 18, 25, 30, 33), (.35, .8, .5, .9, 1, .9, .3)); large = 18 <= me < 30
        for t, q in ((0, 0), (.5, 2), (1, 3), (1.5, 4), (2, 3), (2.5, 2), (3, 1), (3.5, 2)):
            if (me, t) >= (32, 2) or (me < 10 and t % 1): continue
            p.pose(corde(m(L[q]), 3.2, .27, .92, .75, r.integers(3)), me * MES + t + r.uniform(0, .02), .075 * v * r.uniform(.75, 1.1), .42, .3)
        if large:
            for q, no in enumerate(L): p.pose(corde(m(no) + 12 * (q < 1), 4., .2, .95, .8, 5), me * MES + .028 * q, .055 * v, .3 + .05 * q, .4)
            if me % 2:                       # le galop, seulement au bout de la phrase
                for t in (3, 3.33, 3.66):
                    for q, no in enumerate(L[1:]): p.pose(corde(m(no), 1., .2, .9, .4, 6), me * MES + t + .012 * q, .04 * v, .35, .35)
    return p.fini(2.4, .55)
def harmonica():
    """de vraies notes d'harmonica, loin dans la fumée, avec la main qui s'ouvre et se ferme"""
    p = Partition(60, 5); c = p.canal(22, 64, 100); p.ev += [(0, 0, bytes([0xB0 | c, 91, 0])), (0, 0, bytes([0xB0 | c, 93, 0]))]
    def plis(t, d, de):
        for i in range(int(d * 40)):
            u = i / 40; b = de * max(0, 1 - u / .3) ** 1.5 + .1 * np.sin(2 * np.pi * 5 * u) * min(1, max(0, u - .5)); k = int(np.clip(8192 + b / 2 * 8191, 0, 16383)); p.ev.append((t + u, 0, bytes([0xE0 | c, k & 127, k >> 7])))
    L = [(10, 0, 'B4', 3, -1), (10, 3, 'D5', 1, 0), (11, 0, 'A4', 3.7, -1), (12, 0, 'G4', 1.5, 0), (12, 1.5, 'A4', .5, 0), (12, 2, 'E4', 2, -1), (13, 0, 'D4', 3.6, 0), (14, 0, 'E4', 1.5, -1), (14, 1.5, 'G4', .5, 0), (14, 2, 'A4', 2, 0), (15, 0, 'F#4', 3.8, -1), (16, 0, 'E4', 5, -1),
         (24, 2, 'E5', 2, -1), (25, 0, 'D5', 3.6, 0), (26, 0, 'D5', 3, -1), (26, 3, 'G5', 1, 0), (27, 0, 'F#5', 3.7, 0), (28, 0, 'E5', 2, -1), (28, 2, 'C5', 1.8, 0), (29, 0, 'D5', 2, 0), (29, 2, 'B4', 1.8, -1), (30, 0, 'C5', 2, -1), (30, 2, 'A4', 1.8, 0), (31, 0, 'F#4', 1.7, 0), (31, 2, 'D4', 1.8, 0), (32, 0, 'G4', 6, -1)]
    for me, t, n, d, g in L: p.note(c, me * 4 + t, d * .97, note_midi(n), 88, .008); plis(me * 4 + t, d, g)
    nom = 'tmp_harmonica'; p.rendu(nom, boucle=N * 4, gain=.6); f = os.path.join(ICI, '..', f'MUS_{nom}.wav'); x, _sr = sf.read(f); os.remove(f); x = x.mean(1); n = int(DUREE * SR); x = np.interp(np.arange(n) * len(x) / n, np.arange(len(x)), x) if abs(len(x) - n) > 2 else np.resize(x, n)
    x /= np.sqrt((x[np.abs(x) > .02 * np.abs(x).max()] ** 2).mean()); t = np.arange(n) / SR; main = .5 + .5 * np.sin(2 * np.pi * round(.35 * DUREE) / DUREE * t); x = filtre(x, 350, 1500) * (1 - main) + filtre(x, 350, 3000) * main; q = Piste(DUREE); q.pose(x, 0, .075, .22, 1.3); return q.fini(4.6, 1.)
def bottes():
    """il marche : le talon, puis l'éperon ; plus loin, un gros tambour, et les claquements quand l'air s'ouvre"""
    p = Piste(DUREE); r = np.random.default_rng(4); t = np.arange(int(.5 * SR)) / SR; T = np.arange(int(1.8 * SR)) / SR
    def talon(k): b = filtre(r.normal(0, 1, len(t)), 90, 420) * np.exp(-t * 38); g = filtre(r.normal(0, 1, len(t)), 1500, 4500) * np.exp(-((t - .05) / .035) ** 2) * .22; return b / np.abs(b).max() + g / np.abs(g).max() * .16 + .5 * np.sin(2 * np.pi * 72 * k * t) * np.exp(-t * 30)
    def eperon(): return sum(np.sin(2 * np.pi * f * t + a) * np.exp(-np.maximum(t - d, 0) * 26) * (t > d) * g for f, a, d, g in ((3150 * r.uniform(.97, 1.03), 0, .0, 1), (4420 * r.uniform(.97, 1.03), 1, .055, .7), (5230, 2, .1, .4)))
    gros = np.sin(2 * np.pi * np.cumsum(46 + 38 * np.exp(-T * 22)) / SR) * np.exp(-T * 3.4) * np.clip(T / .004, 0, 1)
    for i in range(N * 4):
        me = i / 4; v = np.interp(me, (0, 3.9, 4, 8, 16, 18, 30, 33, 35, 36), (0, 0, .5, .9, .8, .8, .8, .6, .15, 0))
        if v > .02:
            a = i + r.uniform(0, .03); p.pose(talon(1 if i % 2 else 1.1), a, .1 * v, -.15 if i % 2 else .15, .35)
            if i % 2: p.pose(eperon(), a + .09, .011 * v * r.uniform(.5, 1), .15, .7)
        if i % 8 == 0 and me >= 8 and me < 34: p.pose(gros, i, .09 * (1. if 18 <= me < 30 else .65), 0, .5)
        if 18 <= me < 30 and i % 8 == 6: p.pose(gros, i + .5, .06, 0, .5)
        if 18 <= me < 30 and i % 8 == 4:
            x = sum(np.roll(filtre(r.normal(0, 1, len(t)), 900, 2600) * np.exp(-t * 55), int(k * SR)) for k in (0, .011, .024)); p.pose(x / np.abs(x).max(), i, .055, .5, 1.2)
    return p.fini(2.8, .7)
def boucane():
    """la fumée : le vent, une note grave qui ne finit pas, un choeur d'hommes à peine là, et la cloche d'une église vide"""
    p = Piste(DUREE); r = np.random.default_rng(5); T = np.arange(int(9 * SR)) / SR
    for i in range(N // 4):
        t = i * 4 * MES; tenue(p, m('G2'), 'grave', t - 2, 4 * MES + 5, .028, 4, 4, .3); tenue(p, m('D3'), 'air', t - 1, 4 * MES + 4, .012, 4, 4, .8)
    for me in range(18, 32):
        L = ACC[me][1].split()
        for no in (L[1], L[2], L[3]): tenue(p, m(no), 'ouh', me * MES - .5, MES + 1.8, .02 * np.interp(me, (18, 22, 30, 32), (.4, 1, 1, .4)), 1.3, 1.6, 1.)
    for me, v in ((0, 1), (4, .7), (8, .8), (17, 1), (26, .7), (34, .9)):
        x = sum(g * np.sin(2 * np.pi * hz(m('G3')) * k * T + k) * np.exp(-T * a) for k, g, a in ((1, .5, .4), (2, 1, .6), (2.5, .3, .9), (3, .35, 1.1), (4, .5, 1.3), (5.35, .2, 2.4), (6.8, .1, 3.5))); p.pose(filtre(x * np.clip(T / .006, 0, 1) * np.clip((9 - T) / 1, 0, 1), 60, 2200), me * MES, .035 * v, -.55, 1.3)
    E.houle(p, ((0, 15), (10, 17), (24, 14), (36, 18), (52, 15), (66, 18), (82, 14), (96, 16), (110, 15), (122, 20), (135, 15)), .026, 230, 900, r)
    for t, d, f in ((5, 7, 620), (30, 8, 540), (64, 7, 690), (118, 9, 580), (134, 8, 640)):     # le vent siffle entre deux planches
        q = np.arange(int(d * SR)) / SR; x = filtre(r.normal(0, 1, len(q)), 5, 26); b = np.cumsum(f * (1 + .16 * np.sin(np.pi * q / d) + .03 * np.sin(q * 2.1))) / SR; x = x / np.abs(x).max() * np.sin(2 * np.pi * b) * np.sin(np.pi * q / d) ** 2; p.pose(x, t, .014, .6 * np.cos(q / d * np.pi), 1.)
    return p.fini(5., .9)
DOSAGE = {'guitare': .72, 'seche': 2.3, 'harmonica': .38, 'bottes': 1.7, 'boucane': .36}      # la guitare devant, l'harmonica au loin
PISTES = {'guitare': guitare, 'seche': seche, 'harmonica': harmonica, 'bottes': bottes, 'boucane': boucane}
def rend(n):
    x = filtre(PISTES[n](), 32, 11000) * DOSAGE[n]; print(n, 'crête %.2f' % np.abs(x).max(), 'par 4 mesures :', ' '.join('%.0f' % (20 * np.log10(np.sqrt((y ** 2).mean()) + 1e-6)) for y in np.array_split(x, 9)), flush=True); return x


if __name__ == '__main__':
    D = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ICI, '..'); os.makedirs(D, exist_ok=True)
    with Pool(4) as q: X = dict(zip(PISTES, q.map(rend, PISTES, chunksize=1)))
    tout = sum(X.values()); g = .054 / np.sqrt((tout ** 2).mean())
    def ogg(nom, x):
        x = np.where(np.abs(x) > .6, np.sign(x) * (.6 + .3 * np.tanh((np.abs(x) - .6) / .3)), x)
        with sf.SoundFile(os.path.join(D, nom), 'w', SR, 2, format='OGG', subtype='VORBIS', compression_level=.5) as o:
            for i in range(0, len(x), SR): o.write(x[i:i + SR].astype(np.float32))
        print(nom, '%.2f s crête %.2f raccord %.4f (pas normal %.4f)' % (len(x) / SR, np.abs(x).max(), np.abs(x[0] - x[-1]).max(), np.abs(np.diff(x[:SR], axis=0)).max()))
    ogg('MUS_ouest.ogg', tout * g)
    if 'pistes' in sys.argv:
        for n, x in X.items(): ogg(f'piste_{n}.ogg', x * g)
