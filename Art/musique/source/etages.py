"""Musiques de fond : un thème original par étage, et sa version combat quand le boss arrive.
Usage : python3 etages.py [nom ...]     écrit ../MUS_<nom>.ogg (boucles sans raccord). Demande aussi scipy, soundfile et ffmpeg.
Les cinq thèmes de repos sont discrets et longs (plus d'une minute) ; ceux des boss reprennent le même air, plus vite et plus fort."""
import os, sys
import numpy as np, soundfile as sf
import musiques as M
from musiques import Partition, h, ICI, SR
CELESTA, GLOCK, BOITE, VIBRA, MARIMBA, CLAVECIN, TUBULAIRE, TREM, PIZZ, HARPE, TIMB, CORDES, CORDES2, CHOEUR, OUH = 8, 9, 10, 11, 12, 6, 14, 44, 45, 46, 47, 48, 49, 52, 53
TROMPETTE, TROMBONE, TUBA, COR, CUIVRES, HAUTBOIS, ANGLAIS, BASSON, CLARINETTE, FLUTE, ORGUE, ACCORDEON, VIOLON, CELLO, CONTREB, TAIKO, TOM, HALO, NAPPE = 56, 57, 58, 60, 61, 68, 69, 70, 71, 73, 19, 21, 40, 42, 43, 116, 117, 94, 89
ACC = {'': (0, 4, 7), 'm': (0, 3, 7), 'o': (0, 3, 6), '7': (0, 4, 10), '+': (0, 4, 8), 's': (0, 5, 7)}


def accords(texte):
    """« Dm Gm A7 » : la racine (dans l'octave 3) et les trois notes"""
    L = []
    for a in texte.split():
        k = 2 if len(a) > 1 and a[1] in '#b' else 1; r = h(a[:k] + '3'); L.append((r, [r + i for i in ACC[a[k:]]]))
    return L


def nappe(p, prog, L, mes, v=52, oct=0, pan=64, vol=80, t=0):
    c = p.canal(prog, pan, vol)
    for i, (_, N) in enumerate(L):
        for n in N: p.note(c, t + i * mes, mes * 1.02, 48 + (n - 48) % 12 + 12 * oct, v)


def dessin(p, prog, L, mes, motif, v=70, oct=0, pan=64, vol=90, d=.5, t=0):
    """motif = (temps, degré 0-2 ou 3 = racine à l'octave, -1 = basse), répété à chaque accord"""
    c = p.canal(prog, pan, vol)
    for i, (r, N) in enumerate(L):
        for q, k in motif:
            n = r - 12 if k == -1 else r - 5 if k == -2 else (N + [r + 12])[k]
            p.note(c, t + i * mes + q, d, n + 12 * oct, v + (6 if q == 0 else 0))


def tambour(p, prog, frappes, tours, mes, vol=110, t=0):
    c = p.canal(prog, 64, vol)
    for i in range(tours):
        for q, n, v in frappes: p.note(c, t + i * mes + q, .4, n, v)


def fini(p, nom, temps, niveau=.075, ajout=None, aigus=1., gain=.5):
    """boucle : on garde le deuxième tour, la fin sonne donc dans le début"""
    p.rendu('tmp_' + nom, boucle=temps, gain=gain); f = os.path.join(ICI, '..', f'MUS_tmp_{nom}.wav'); x, _ = sf.read(f); os.remove(f)
    if ajout: x = x + ajout(len(x), p.bpm)
    if aigus < 1: X = np.fft.rfft(x, axis=0); q = np.fft.rfftfreq(len(x), 1 / SR); x = np.fft.irfft(X * (aigus + (1 - aigus) / (1 + (q / 2600) ** 2))[:, None], len(x), axis=0)
    x *= niveau / np.sqrt((x ** 2).mean()); m = np.abs(x).max(); x = np.where(np.abs(x) > .7, np.sign(x) * (.7 + .25 * np.tanh((np.abs(x) - .7) / .25)), x)
    with sf.SoundFile(os.path.join(ICI, '..', f'MUS_{nom}.ogg'), 'w', SR, 2, format='OGG', subtype='VORBIS', compression_level=.55) as o:
        for i in range(0, len(x), SR): o.write(x[i:i + SR].astype(np.float32))   # par morceaux : d'un seul coup, la bibliothèque plante
    print(f'MUS_{nom}.ogg {len(x) / SR:.1f} s  crête {m:.2f}  raccord {np.abs(x[0] - x[-1]).max():.3f}', flush=True)


def coups(nom, quand, mes, fort=.5):
    """de vrais coups d'enclume (Art/sons) posés sur la mesure"""
    L = [sf.read(os.path.join(ICI, '..', '..', 'sons', f'SON_{nom}_{i}.ogg'))[0] for i in (1, 2, 3)]
    def f(n, bpm):
        y = np.zeros((n, 2)); k = 0; tour = n * bpm / 60 / SR
        for m in range(int(round(tour / mes))):
            for q, v in quand:
                x = L[k % 3]; x = np.interp(np.arange(0, len(x), 32000 / SR), np.arange(len(x)), x); a = int((m * mes + q) * 60 / bpm * SR); g = .5 + .22 * (-1) ** k; k += 1
                i = (a + np.arange(len(x))) % n; y[i, 0] += x * v * fort * g; y[i, 1] += x * v * fort * (1 - g)
        return y
    return f


# ---------------------------------------------------------------- 1. Les égouts : on avance sur la pointe des pieds, ça goutte
AIR1 = 'D4:1 F4:1 A4:2 G#4:1 A4:3 | F4:1 E4:1 D4:2 C#4:2 A3:2 | D4:1 F4:1 A4:2 Bb4:1 A4:1 G4:2 | F4:1 E4:1 F4:1 G4:1 A4:4'
AIR1B = 'Bb4:3 A4:1 G4:2 D4:2 | A4:3 G4:1 F4:4 | G4:1 F4:1 E4:2 Bb4:2 G4:2 | A4:2 G#4:2 A4:4'
def net(t): return t.replace('|', ' ')
def egouts():
    p = Partition(92, 11); a = accords('Dm Dm A7 A7 Dm Gm Dm A7 ' * 2 + 'Gm Gm Dm Dm Gm Eo A7 A7 ' + 'Dm Bb Gm A7 Dm Bb Eo A7'); n = len(a) * 4
    nappe(p, CORDES, a, 4, 38, 0, 50, 62); dessin(p, PIZZ, a, 4, ((0, -1), (1.5, -2), (2, -1), (3, 1)), 66, 0, 70, 92, .4)
    dessin(p, MARIMBA, a, 4, ((.5, 2), (1.75, 1), (2.5, 3), (3.5, 0)), 44, 1, 96, 78, .3); dessin(p, VIBRA, a[::1], 4, ((3.25, 3),), 40, 2, 30, 70, 2)
    p.chant(BASSON, net(AIR1), 0, .5, 0, 76, 58, 96); p.chant(BASSON, net(AIR1), 32, .5, 0, 74, 58, 96); p.chant(CLARINETTE, net(AIR1), 48, .5, 1, 58, 82, 82)
    p.chant(CLARINETTE, net(AIR1B), 64, .5, 0, 70, 82, 82); p.chant(BASSON, 'D3:4 F3:4 Eb3:4 D3:4', 104, 1, 0, 62, 58, 96); fini(p, 'etage1', n, .062, aigus=.8)
def egouts_boss():
    p = Partition(148, 12); a = accords('Dm Dm Bb A7 Dm Eo Gm A7 ' * 2 + 'Gm Dm Eo A7 Gm Dm Bb A7 ' + 'Dm Ebo Eo A7 Dm Bb Gm A7'.replace('Ebo', 'Eb')); n = len(a) * 4
    dessin(p, CORDES, a, 4, tuple((k / 2, (-1, -1, 0, -1, 1, -1, 2, 1)[k]) for k in range(8)), 82, 0, 52, 100, .3); dessin(p, TUBA, a, 4, ((0, -1), (1.5, -1), (2, -2), (3.5, -2)), 98, 0, 70, 112, .5)
    nappe(p, TREM, a, 4, 58, 1, 90, 80); p.chant(TROMBONE, net(AIR1), 0, .5, 0, 96, 60, 104); p.chant(COR, net(AIR1), 32, .5, 0, 96, 76, 112); p.chant(TROMPETTE, net(AIR1), 48, .5, 1, 84, 76, 82)
    p.chant(CUIVRES, net(AIR1B), 64, .5, 0, 92, 64, 96); p.chant(CORDES2, 'D5:4 C#5:4 Bb4:4 A4:4 D5:4 F5:4 E5:4 C#5:4', 96, 1, 0, 88, 64, 100); p.chant(CLARINETTE, net('A5:1 G#5:1 A5:1 F5:1 D5:2 -:2 | ') * 8, 96, .5, 0, 66, 100, 70)
    tambour(p, TAIKO, ((0, 40, 112), (1.5, 43, 86), (2, 40, 98), (3, 45, 82), (3.5, 45, 90)), len(a), 4, 104); tambour(p, TIMB, ((0, 38, 100), (3.5, 33, 80)), len(a), 4, 100); fini(p, 'etage1_boss', n)


# ---------------------------------------------------------------- 2. La crypte : du verre, de la neige, un choeur au loin
AIR2 = 'E5:3 F#5:1 G5:2 B4:2 | C5:3 B4:1 A4:4 | A4:3 B4:1 C5:2 E5:2 | D#5:4 B4:4 | E5:3 F#5:1 G5:2 B5:2 | A5:3 G5:1 E5:4 | F#5:2 E5:2 D#5:2 C5:2 | B4:8'
def crypte():
    p = Partition(66, 21); a = accords('Em C Am B7 Em Am F B7 ' + 'C G Am Em C G F# B7 '.replace('F# ', 'F ') + 'Em C Am B7 Em Am F B7'); n = len(a) * 4
    nappe(p, CHOEUR, a, 4, 46, 0, 58, 74); nappe(p, NAPPE, a, 4, 40, 1, 74, 58); dessin(p, HARPE, a, 4, ((0, -1), (.5, 0), (1, 1), (1.5, 2), (2, 3), (2.5, 2), (3, 1)), 50, 0, 40, 84, 1.5)
    p.chant(CELESTA, net(AIR2), 0, .5, 0, 70, 80, 96); p.chant(FLUTE, 'E5:3 D5:1 B4:4 C5:3 B4:1 G4:4 E5:3 G5:1 D5:4 C5:2 A4:2 B4:4', 32, 1, 0, 52, 90, 74, vib=.12); p.chant(CELESTA, net(AIR2), 64, .5, 0, 66, 80, 96); p.chant(OUH, net(AIR2), 64, .5, -1, 54, 50, 82)
    c = p.canal(TUBULAIRE, 30, 70)
    for t in range(0, n, 16): p.note(c, t, 6, h('E3') if t % 32 == 0 else h('B3'), 52)
    fini(p, 'etage2', n, .058, aigus=.85)
def crypte_boss():
    """Micacaël : la grand-messe d'un faux dieu. L'orgue et le choeur y croient, le tuba et le basson beaucoup moins."""
    p = Partition(132, 22); air = 'C5:2 G4:1 C5:1 E5:3 D5:1 | C5:2 A4:2 G4:4 | F4:1 G4:1 A4:2 D5:3 C5:1 | B4:2 G4:2 D5:4 | E5:2 C5:1 E5:1 G5:3 F5:1 | E5:2 C5:2 A4:4 | D5:1 E5:1 F5:2 E5:2 D5:2 | C5:4 -:4'
    a = accords('C C F G C Am Dm G ' + 'C C F G C Am G C ' + 'Cm Ab Fm G Cm Ab Db G ' + 'C C F G C Am G C'); n = len(a) * 4
    nappe(p, ORGUE, a, 4, 66, 0, 64, 86); nappe(p, CHOEUR, a, 4, 82, 1, 64, 96); dessin(p, TUBA, a, 4, ((0, -1), (1, 0), (2, -2), (3, 0)), 104, 0, 70, 116, .35); dessin(p, BASSON, a, 4, ((.5, 0), (1.5, 1), (2.5, 0), (3.5, 1)), 78, 0, 50, 92, .25)
    p.chant(TROMPETTE, net(air), 0, .5, 0, 90, 76, 92, tierce=M.DO); p.chant(TROMPETTE, net(air), 32, .5, 0, 94, 76, 92, tierce=M.DO); p.chant(CORDES2, net(air), 32, .5, 1, 78, 54, 84)
    p.chant(TROMBONE, 'C4:2 Eb4:1 D4:1 C4:4 Ab3:2 C4:1 Bb3:1 Ab3:4 F3:2 Ab3:1 G3:1 F3:2 G3:2 B3:2 D4:2 G3:4', 64, 1, 0, 100, 60, 108); p.chant(BASSON, 'C3:1 -:1 Eb3:1 -:1 G3:1 F#3:1 G3:2 ' * 4, 64, .5, 0, 96, 50, 92)
    p.chant(TROMPETTE, net(air), 96, .5, 0, 98, 76, 92, tierce=M.DO); p.chant(GLOCK, net(air), 96, .5, 1, 70, 90, 84)
    for i in range(len(a)):
        for q, d, v in ((0, 36, 92), (1, 38, 60), (2, 36, 84), (3, 38, 70), (3.5, 38, 52)): p.frappe(d, i * 4 + q, v)
        if i % 4 == 0: p.frappe(49, i * 4, 84)
    c = p.canal(TUBULAIRE, 30, 88)
    for t in range(0, n, 8): p.note(c, t, 4, h('C4') if t % 16 == 0 else h('G4'), 88)
    fini(p, 'etage2_boss', n)


# ---------------------------------------------------------------- 3. La forge : le travail, les enclumes, la chaleur
AIR3 = 'C4:3 Eb4:1 D4:2 C4:2 | G3:6 -:2 | Ab3:2 C4:2 Eb4:3 D4:1 | D4:4 B3:4 | C4:3 Eb4:1 F4:2 G4:2 | Ab4:4 G4:4 | F4:2 Eb4:2 D4:2 B3:2 | C4:6 -:2'
def forge():
    p = Partition(88, 31); a = accords('Cm Cm Ab G Cm Fm G Cm ' + 'Fm Cm Ab Eb Fm Cm Ab G ' + 'Cm Cm Ab G Cm Fm G Cm ' + 'Cm Db Cm Bb Cm Db Ab G'); n = len(a) * 4
    dessin(p, CONTREB, a, 4, ((0, -1), (1.5, -1), (2, -1), (3.5, -2)), 78, 0, 60, 104, .45); nappe(p, CELLO, a, 4, 44, 0, 74, 72); nappe(p, CHOEUR, a[:], 4, 34, -1, 54, 66)
    p.chant(COR, net(AIR3), 0, .5, 0, 72, 60, 100); p.chant(TROMBONE, 'F3:3 G3:1 Ab3:2 C4:2 Eb4:3 D4:1 C4:4 C4:3 Bb3:1 Ab3:2 C4:2 D4:4 B3:4', 32, 1, 0, 60, 76, 84); p.chant(COR, net(AIR3), 64, .5, 0, 74, 60, 100); p.chant(ANGLAIS, net(AIR3), 64, .5, 1, 50, 90, 74)
    tambour(p, TAIKO, ((0, 38, 76), (2.5, 43, 48), (3, 43, 56)), len(a), 4, 88); fini(p, 'etage3', n, .064, coups('enclume', ((1, .9), (2.5, .35), (3, .7)), 4, .12), .8)
def forge_boss():
    p = Partition(138, 32); a = accords('Cm Cm Ab G Cm Fm G Cm ' * 2 + 'Fm Cm Db G Fm Cm Db G ' + 'Cm Eb Fm G Ab Fm G G'); n = len(a) * 4
    dessin(p, CONTREB, a, 4, tuple((k / 2, -1 if k % 8 not in (3, 6) else -2) for k in range(8)), 100, 0, 60, 116, .3); dessin(p, CORDES, a, 4, tuple((k / 2, (0, 0, 1, 0, 2, 0, 1, 0)[k]) for k in range(8)), 84, 0, 80, 96, .25)
    p.chant(CUIVRES, net(AIR3), 0, .5, 0, 100, 60, 104); p.chant(CUIVRES, net(AIR3), 32, .5, 0, 104, 60, 104); p.chant(TROMPETTE, net(AIR3), 32, .5, 1, 84, 84, 78); p.chant(TROMBONE, net('Ab3:2 F3:2 C4:4 Eb4:2 D4:2 C4:4 Db4:2 C4:1 Db4:1 F4:4 D4:4 B3:4 ') * 2, 64, .5, 0, 104, 70, 108)
    p.chant(COR, 'C4:4 Bb3:4 Ab3:4 B3:4 C4:4 F4:4 G4:4 D4:4', 96, 1, 1, 92, 56, 112); nappe(p, CHOEUR, a[16:], 4, 84, 0, 64, 96, 64)
    tambour(p, TAIKO, ((0, 38, 118), (.75, 43, 74), (1.5, 38, 96), (2, 43, 104), (3, 38, 100), (3.5, 45, 86), (3.75, 45, 90)), len(a), 4, 116); fini(p, 'etage3_boss', n, .075, coups('enclume', ((1, 1.), (3, 1.), (3.5, .45)), 4, .16))


# ---------------------------------------------------------------- 4. La galerie : une valse de Montmartre qui a mal tourné
AIR4 = 'E5:2 D#5:1 | E5:2 C5:1 | A4:3 | -:1 B4:1 C5:1 | D5:2 C5:1 | B4:2 G#4:1 | B4:3 | E4:3 | C5:2 B4:1 | A4:2 E5:1 | F5:3 | D5:3 | E5:1 D5:1 C5:1 | B4:2 G#4:1 | A4:3 | -:3'
AIR4B = 'A5:2 G#5:1 | A5:2 F5:1 | D5:3 | F5:3 | G5:2 F#5:1 | G5:2 E5:1 | C5:3 | E5:3 | F5:2 E5:1 | D5:2 B4:1 | C5:2 E5:1 | A5:3 | D#5:3 | F5:2 D#5:1 | E5:3 | E5:3'
VALSE = 'Am Am Am Am Dm E7 E7 E7 Am Am Dm Dm Am E7 Am Am'; VALSEB = 'Dm Dm Dm Dm C C C C Dm E7 Am Am B7 B7 E7 E7'
def valse(p, a, v): dessin(p, CONTREB, a, 3, ((0, -1),), v + 8, 0, 64, 96, .8); dessin(p, CLAVECIN, a, 3, tuple((q, k) for q in (1, 2) for k in (0, 1, 2)), v - 12, 0, 88, 74, .35)
def galerie():
    p = Partition(108, 41); a = accords(' '.join((VALSE, VALSEB, VALSE))); n = len(a) * 3; valse(p, a, 62)
    p.chant(ACCORDEON, net(AIR4), 0, 1, 0, 58, 46, 80, vib=.1); p.chant(VIOLON, net(AIR4B), 48, 1, 0, 54, 80, 74, vib=.22); p.chant(BOITE, net(AIR4), 96, 1, 1, 60, 90, 90); p.chant(ACCORDEON, 'A4:3 ' * 3 + 'G#4:3 F4:3 E4:3 D4:3 E4:3 A4:3 C5:3 A4:3 F4:3 E4:3 D4:3 C4:3 -:3', 96, 1, 0, 42, 46, 80)
    nappe(p, TREM, a[16:32], 3, 34, 0, 60, 60, 48); fini(p, 'etage4', n, .06, aigus=.85)
def galerie_boss():
    p = Partition(204, 42); a = accords(' '.join((VALSE, VALSE, VALSEB, VALSE))); n = len(a) * 3; valse(p, a, 88); r = np.random.default_rng(4)
    vite = 'E5:1 F5:1 E5:1 D#5:1 E5:1 C5:1 A4:1 B4:1 C5:1 D5:1 E5:1 A5:1 G#5:1 A5:1 G#5:1 F5:1 E5:1 D5:1 E5:1 D5:1 C5:1 B4:1 A4:1 G#4:1 '
    p.chant(ACCORDEON, net(AIR4), 0, 1, 0, 100, 46, 104, vib=.1); p.chant(ACCORDEON, (vite * 4), 48, .5, 0, 94, 46, 104); p.chant(VIOLON, net(AIR4), 48, 1, 0, 90, 84, 92, vib=.2); p.chant(VIOLON, net(AIR4B), 96, 1, 0, 98, 84, 92, vib=.25); p.chant(PIZZ, vite * 4, 96, .5, 0, 74, 100, 80)
    p.chant(ACCORDEON, net(AIR4), 144, 1, 1, 98, 46, 104, vib=.1); p.chant(CUIVRES, net(AIR4), 144, 1, -1, 84, 64, 90); p.chant(M.PICCOLO, vite * 4, 144, .5, 0, 62, 96, 66); dessin(p, TUBA, a, 3, ((0, -1),), 92, 0, 60, 100, .7)
    for i in range(len(a)):
        p.frappe(36, i * 3, 88); p.frappe(38, i * 3 + 1, 50); p.frappe(38, i * 3 + 2, 58)
        if i % 8 == 0: p.frappe(49, i * 3, 88)
    fini(p, 'etage4_boss', n)


# ---------------------------------------------------------------- 5. Le sommet : le ciel, le vide, et lui
AIR5 = 'D4:3 A4:5 | C5:2 Bb4:1 A4:5 | G4:3 A4:1 Bb4:4 | A4:8 | D4:3 A4:5 | D5:2 C5:1 A4:5 | Bb4:2 A4:2 G4:2 E4:2 | D4:8'
def sommet():
    p = Partition(72, 51); a = accords('Dm F Gm Am Dm F Gm Dm ' + 'Bb F C Dm Bb F Gm A ' + 'Dm F Gm Am Dm F Gm Dm'); n = len(a) * 4
    nappe(p, CORDES2, a, 4, 46, 0, 60, 80); nappe(p, HALO, a, 4, 34, 1, 74, 56); dessin(p, HARPE, a, 4, tuple((k / 2, (-1, 0, 2, 3, 2, 1, 2, 0)[k]) for k in range(8)), 44, 0, 44, 76, 1.2)
    p.chant(COR, net(AIR5), 0, .5, 0, 74, 56, 104); p.chant(CELLO, 'D4:2 F4:2 A4:3 G4:1 G4:2 E4:2 F4:4 D4:2 Bb3:2 C4:3 A3:1 Bb3:2 D4:2 C#4:4', 32, 1, 0, 70, 78, 96, vib=.18); p.chant(COR, net(AIR5), 64, .5, 0, 78, 56, 104); p.chant(CHOEUR, net(AIR5), 64, .5, 1, 58, 70, 84)
    tambour(p, TIMB, ((0, 38, 46), (3.5, 38, 30)), len(a), 4, 80); fini(p, 'etage5', n, .062, aigus=.85)
def sommet_boss():
    p = Partition(156, 52); a = accords('Dm Dm Bb C Dm Bb Gm A ' * 2 + 'Bb C Dm Dm Gm Eb A A ' + 'Dm F Gm A Dm Bb Gm A ' + 'Dm Eb Dm C Bb Gm A A'); n = len(a) * 4
    dessin(p, CORDES, a, 4, tuple((k / 2, (-1, 0, 2, 0, 3, 0, 2, 0)[k]) for k in range(8)), 90, 0, 50, 104, .3); dessin(p, CONTREB, a, 4, ((0, -1), (.5, -1), (1.5, -1), (2, -1), (3, -1), (3.5, -2)), 100, 0, 70, 114, .3)
    nappe(p, CHOEUR, a, 4, 92, 0, 64, 104); p.chant(CUIVRES, net(AIR5), 0, .5, 0, 104, 60, 106); p.chant(COR, net(AIR5), 32, .5, 0, 108, 74, 118); p.chant(TROMPETTE, net(AIR5), 32, .5, 1, 90, 84, 82)
    p.chant(TROMBONE, 'Bb3:2 D4:2 C4:2 E4:2 F4:3 E4:1 D4:4 G4:2 F4:2 Eb4:4 E4:4 C#4:4', 64, 1, 0, 104, 64, 112); p.chant(CORDES2, 'D5:4 C5:4 Bb4:4 C#5:4 F5:4 D5:4 G5:4 E5:4', 96, 1, 1, 96, 60, 104); p.chant(CUIVRES, net(AIR5), 96, .5, 0, 104, 60, 106)
    p.chant(COR, 'D4:3 Eb4:1 D4:4 A4:3 Bb4:1 A4:4 '.replace('A4:3 Bb4:1 A4:4', 'F4:3 G4:1 E4:4') + 'F4:2 D4:2 Bb4:4 A4:4 C#5:4', 128, 1, 0, 110, 74, 118)
    tambour(p, TAIKO, ((0, 36, 122), (.5, 43, 76), (1, 38, 88), (1.5, 36, 108), (2.5, 43, 90), (3, 36, 112), (3.5, 45, 92)), len(a), 4, 118); tambour(p, TIMB, ((0, 38, 112), (2, 33, 92)), len(a), 4, 106)
    for i in range(0, len(a), 4): p.frappe(49, i * 4, 100)
    fini(p, 'etage5_boss', n)


TOUT = dict(etage1=egouts, etage1_boss=egouts_boss, etage2=crypte, etage2_boss=crypte_boss, etage3=forge, etage3_boss=forge_boss, etage4=galerie, etage4_boss=galerie_boss, etage5=sommet, etage5_boss=sommet_boss)
if __name__ == '__main__':
    for n in sys.argv[1:] or TOUT: TOUT[n]()
