"""Musique bonus : premier essai pour l'Ouest, gardé pour un remix plus tard (Benjamin, 2026-12-30). Le jeu ne la joue pas encore. Direction voulue par Benjamin (2026-12-30) : l'esprit du jeu Big Walk, sans rien copier.
Des voix hachées (les siennes, prises du studio), des lames en boucles qui se décalent doucement, des petits bruits de bouche en guise de batterie, un sifflet de cow-boy.
Usage : python3 bonus_ouest.py [dossier]     écrit MUS_bonus_ouest.ogg ; avec « pistes » en plus, chaque instrument à part (pour l'écoute)."""
import os, sys
import numpy as np, soundfile as sf
from multiprocessing import Pool
from scipy.ndimage import uniform_filter1d
import entremonde as E
from entremonde import SR, Piste, m, hz, tenue, glisse, echo, filtre, perle
BRUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'sons', 'source', 'brut')
BPM = 108; C = 60 / BPM / 2; MES = 12 * C; N = 40; DUREE = N * MES      # douze croches par mesure, quarante mesures
# basse, puis les notes de l'accord ; quatre mesures chacun (sol majeur, jamais pressé)
ACC = [(b, v.split()) for b, v in (('G2', 'G3 B3 D4 A4'), ('E2', 'G3 B3 E4 F#4'), ('C2', 'G3 C4 E4 B4'), ('G2', 'G3 B3 D4 E4'), ('A2', 'A3 C4 E4 G4'),
    ('C2', 'G3 C4 E4 D4'), ('G2', 'G3 D4 A4 B4'), ('E2', 'G3 B3 D4 F#4'), ('C2', 'G3 C4 E4 A4'), ('D2', 'A3 D4 E4 G4'))]
def acc(mes): return ACC[int(mes) % N // 4]


# ------------------------------------------------------------------ la voix de Benjamin, coupée en notes
GRAINS = (('mica_arrive_1', .04, .5), ('peintre_mort_1', .96, .4), ('mica_question_2', .96, .45), ('peintre_rire_2', .04, .24), ('peintre_coup_3', .52, .33), ('mica_mort_1', .12, .4), ('casse_pieces_2', .15, .38), ('peintre_coup_4', .2, .34))
def lit(nom):
    x, sr = sf.read(os.path.join(BRUT, f'studio_{nom}.flac')); x = x if x.ndim == 1 else x.mean(1); return x if sr == SR else np.interp(np.arange(0, len(x), sr / SR), np.arange(len(x)), x)
def suit(x):
    """la hauteur, tous les centièmes de seconde"""
    h = SR // 100; n = SR // 20; P = []
    for i in range(0, max(1, len(x) - 2 * n), h):
        a = x[i:i + 2 * n]; a = (a - a.mean()) * np.hanning(len(a)); c = np.fft.irfft(np.abs(np.fft.rfft(a, 16384)) ** 2)[:n]; w = np.correlate(np.hanning(2 * n), np.hanning(2 * n), 'full')[2 * n - 1:3 * n - 1]; c = c / w; lo, hi = SR // 900, SR // 80; P.append(SR / (lo + np.argmax(c[lo:hi] / c[0])))
    P = np.array(P); M = np.median(P); P = np.where(np.abs(np.log2(P / M)) > .35, M, P); return np.interp(np.arange(len(x)), np.arange(len(P)) * h + n, uniform_filter1d(P, 5, mode='nearest'))
_G = {}
def grain(k, note, d):
    """une syllabe ramenée pile sur la note : sa mélodie d'origine est aplatie"""
    k %= len(GRAINS)
    if k not in _G: n, a, l = GRAINS[k]; x = lit(n); x = x[int(a * SR):int((a + l) * SR)]; _G[k] = (x / np.abs(x).max(), suit(x))
    x, f = _G[k]; med = np.median(f); note = note + 12 * round((12 * np.log2(med / 440) + 69 - note) / 12 * .85); pas = hz(note) / f
    t = np.interp(np.arange(0, len(x) / np.mean(pas)), np.concatenate([[0], np.cumsum(1 / pas)[:-1]]), np.arange(len(x))); y = np.interp(t, np.arange(len(x)), x); y = y[:int(d * SR)]; n = len(y); q = np.arange(n) / SR
    return y * np.clip(q / .006, 0, 1) * np.clip((n / SR - q) / min(.09, d * .5), 0, 1)
def bouche(nom, d, k=1.):
    x = lit(nom); x = x[np.flatnonzero(np.abs(x) > .06 * np.abs(x).max())[0]:]; x = np.interp(np.arange(0, len(x), k), np.arange(len(x)), x)[:int(d * SR)]; q = np.arange(len(x)) / SR; return x / np.abs(x).max() * np.exp(-q / d * 3.5) * np.clip((len(x) / SR - q) / .02, 0, 1)
def lame(n, d=1.3, dur=1.):
    """une lame de bois, mailloche douce"""
    t = np.arange(int(d * SR)) / SR; f = hz(n); return (np.sin(2 * np.pi * f * t) * np.exp(-t * 4.2) + .28 * dur * np.sin(2 * np.pi * f * 3.98 * t) * np.exp(-t * 13) + .07 * dur * np.sin(2 * np.pi * f * 9.9 * t) * np.exp(-t * 34)) * np.clip(t / .003, 0, 1) * np.clip((d - t) / .1, 0, 1)
def fort(mes, L):
    """volume d'une piste selon la mesure : points (mesure, volume), en boucle"""
    return float(np.interp(mes % N, *zip(*L)))


# ------------------------------------------------------------------ les pistes
MOTIF = (0, 2, 3, 1, 2, 0, 3, 2, 1, 3, 0, 2); JOUE = (1, 0, 1, 1, 0, 1, 1, 0, 1, 0, 1, 1)
def lames():
    p = Piste(DUREE); r = np.random.default_rng(1)
    for i in range(N * 12):                    # deux joueurs, le même motif ; le second glisse d'une croche toutes les quatre mesures
        me = i / 12; A = acc(me)[1]
        k = i % 12
        if JOUE[k]: p.pose(lame(m(A[MOTIF[k]]) + 12, dur=r.uniform(.5, 1.)), i * C + r.uniform(0, .006), .1 * r.uniform(.75, 1.05) * (1.2 if k in (0, 6) else 1) * fort(me, ((0, 1), (24, .9), (28, .55), (36, .7), (40, 1))), -.5, .4)
        k = (i + int(me // 4)) % 12; v = fort(me, ((0, 0), (4, .15), (8, .9), (26, .9), (32, .5), (38, .1), (40, 0)))
        if JOUE[k] and v > .02: p.pose(lame(m(A[MOTIF[k]]) + (24 if k % 5 == 0 else 12), dur=r.uniform(.3, .8)), i * C + r.uniform(0, .008), .085 * v * r.uniform(.7, 1.05), .5, .5)
    return p.fini(2.6, .55)
def voix():
    p = Piste(DUREE); r = np.random.default_rng(2)
    SAUTS = ((0, 0, 0), (3, 2, 12), (5, 1, 0), (6, 3, 12), (9, 2, 0), (11, 0, 12)); AUTRE = ((0, 2, 0), (2, 0, 12), (5, 3, 0), (8, 1, 12), (9, 2, 0))
    for me in range(N):
        v = fort(me, ((0, .45), (6, .55), (12, .75), (16, .95), (24, .9), (26, .5), (32, .65), (36, .5), (40, .45))); A = acc(me)[1]; L = (SAUTS, AUTRE, SAUTS, AUTRE[:3])[me % 4]
        for q, (s, no, o) in enumerate(L):
            if v < .5 and (q + me) % 3: continue
            g = (me // 2 * 3 + q) % len(GRAINS); x = grain(g, m(A[no]) + o, r.uniform(.16, .3)); echo(p, x, me * MES + s * C, .1 * v * r.uniform(.8, 1.1), (-.55, .6, -.15, .35)[q % 4], 3 * C, 3, .6)
    for me in range(16, 26, 2):                # le chœur haché : tout l'accord d'un coup, répété et de plus en plus doux
        for j in range(4):
            for q, no in enumerate(acc(me)[1]): p.pose(grain((q * 2 + me) % len(GRAINS), m(no), .2), me * MES + (j * 2 + 6) * C, .035 * (1 - .2 * j), (-.7, -.2, .3, .7)[q], .6)
    return p.fini(3.2, .7)
def sifflet():
    """un cow-boy qui siffle en marchant, tout seul au loin"""
    p = Piste(DUREE); r = np.random.default_rng(3); K = 3 * C
    for t0, L, v in ((24, (('D5', 2), ('G5', 2), ('A5', 1), ('B5', 3), ('A5', 1), ('G5', 1), ('E5', 4)), 1), (28.5, (('E5', 1), ('G5', 2), ('D5', 5)), .85), (32, (('C5', 1), ('E5', 1), ('G5', 2), ('A5', 1), ('G5', 1), ('E5', 2), ('D5', 5)), .9), (9.5, (('B4', 1), ('D5', 1), ('E5', 4)), .5)):
        x = glisse([(n, d * K) for n, d in L], .18, .8, .14); q = np.arange(len(x)) / SR; s = filtre(r.normal(0, 1, len(x)), 1200, 3200) * np.abs(filtre(np.abs(x), 1, 12)) * .22; p.pose((x + s) * (1 - .1 * np.sin(q * 3)), t0 * MES, .05 * v, .3 * np.sin(q * .35), 1.)
    x = glisse((('G4', 2 * K), ('B4', 3 * K), ('A4', 2 * K), ('D4', 6 * K)), .14, 2, .3, 1); p.pose(x, 36 * MES, .035, -.35, 1.); return p.fini(4.5, .9)
def marche():
    """la batterie : des bruits de bouche, et une basse ronde"""
    p = Piste(DUREE); r = np.random.default_rng(4); S = [bouche(f'tempete_frappe_{k}', .12, q) for k in (1, 2, 3, 4) for q in (1., 1.25)]; B = [bouche(f'casse_bois_{k}', .16, 1.35) for k in (1, 2)]; P = [bouche('hoquet_1', .14, .9), bouche('hoquet_2', .14, 1.1), bouche('bonbon_mange_1', .14, 1.2)]
    t = np.arange(int(.35 * SR)) / SR; coeur = np.sin(2 * np.pi * np.cumsum(48 + 70 * np.exp(-t * 45)) / SR) * np.exp(-t * 11)
    for i in range(N * 12):
        me = i / 12; k = i % 12; v = fort(me, ((0, .1), (6, .3), (8, .8), (24, 1), (27, .6), (34, .7), (38, .15), (40, .1)))
        if k % 3 == 2 or (k % 3 == 1 and r.random() < .35): p.pose(S[r.integers(len(S))], i * C + r.uniform(0, .01), .035 * v * r.uniform(.5, 1), .55, .25)
        if k == 6: p.pose(B[int(me) % 2], i * C, .06 * v, -.3, .35)
        if k in (0, 7): p.pose(coeur, i * C, .17 * v, 0, .05)
        if int(me) % 4 == 3 and k in (9, 10, 11) and v > .4: p.pose(P[k - 9], i * C, .055 * v, (-.6, 0, .6)[k - 9], .5)
        b = m(acc(me)[0]); w = fort(me, ((0, .5), (8, 1), (36, .8), (40, .5)))
        if k in (0, 5, 9): n = b + (0, 12, 7)[(0, 5, 9).index(k)]; q = np.arange(int(.9 * SR)) / SR; p.pose((np.sin(2 * np.pi * hz(n) * q) + .25 * np.sin(4 * np.pi * hz(n) * q)) * np.exp(-q * 3.2) * np.clip(q / .012, 0, 1) * np.clip((.9 - q) / .1, 0, 1), i * C, .13 * w * (1, .55, .6)[(0, 5, 9).index(k)], 0, .08)
    return p.fini(1.6, .4)
def air():
    p = Piste(DUREE); r = np.random.default_rng(5)
    for i, (b, A) in enumerate(ACC):
        for q, no in enumerate(A): tenue(p, m(no), 'chaud' if q % 2 else 'air', i * 4 * MES - 1.2, 4 * MES + 3.5, .022, 3, 3.6, .6)
    for me, no in ((3, 'D6'), (7, 'B5'), (14, 'G6'), (22, 'E6'), (30, 'D6'), (35, 'B5'), (38.5, 'A6')): echo(p, perle(m(no), 4, .2), me * MES + 3 * C, .02, r.uniform(-.7, .7), 3 * C, 4, 1.)
    E.houle(p, ((6, 13), (47, 15), (88, 14), (117, 14)), .012, 200, 1000, r); return p.fini(5., .9)
DOSAGE = {'voix': 5., 'lames': 1.5, 'marche': 2.4, 'sifflet': .55, 'air': .42}      # les voix devant, le reste autour
PISTES = {'lames': lames, 'voix': voix, 'sifflet': sifflet, 'marche': marche, 'air': air}
def rend(n): x = filtre(PISTES[n](), 28, 12000) * DOSAGE[n]; print(n, 'rms %.4f crête %.2f' % (np.sqrt((x ** 2).mean()), np.abs(x).max()), flush=True); return x


if __name__ == '__main__':
    D = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'); os.makedirs(D, exist_ok=True)
    with Pool(4) as q: X = dict(zip(PISTES, q.map(rend, PISTES, chunksize=1)))
    tout = sum(X.values()); g = .066 / np.sqrt((tout ** 2).mean())
    def ogg(nom, x):
        x = np.where(np.abs(x) > .7, np.sign(x) * (.7 + .25 * np.tanh((np.abs(x) - .7) / .25)), x)
        with sf.SoundFile(os.path.join(D, nom), 'w', SR, 2, format='OGG', subtype='VORBIS', compression_level=.5) as o:
            for i in range(0, len(x), SR): o.write(x[i:i + SR].astype(np.float32))
        print(nom, '%.2f s crête %.2f raccord %.4f' % (len(x) / SR, np.abs(x).max(), np.abs(x[0] - x[-1]).max()))
    ogg('MUS_bonus_ouest.ogg', tout * g)
    if 'pistes' in sys.argv:
        for n, x in X.items(): ogg(f'piste_{n}.ogg', x * g)
