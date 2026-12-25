"""Musiques du musicien : grands classiques du domaine public, réarrangés à notre façon et joués par de vrais échantillons.
Usage : python3 musiques.py [nom ...]      écrit ../MUS_<nom>.wav
Demande numpy, fluidsynth et la banque FluidR3 GM (licence MIT) : apt install fluidsynth fluid-soundfont-gm
Soutien = majeur, guitares, violons chauds, trompettes à la tierce. Attaque = mineur, aigus stridents, demi-tons qui frottent."""
import os, re, struct, subprocess, sys, tempfile, wave
import numpy as np
ICI = os.path.dirname(os.path.abspath(__file__)); BANQUE = '/usr/share/sounds/sf2/FluidR3_GM.sf2'; SR = 44100
GUITARE, CONTREBASSE, TREMOLO, PIZZ, TIMBALES, VIOLONS, TUTTI, TROMPETTE, TROMBONE, ORGUE, PICCOLO, CLOCHES, ACCORDEON, VIOLON, XYLO, HARPE, CHOEUR = 24, 32, 44, 45, 47, 48, 55, 56, 57, 19, 72, 14, 21, 40, 13, 46, 52
NOTES = dict(C=0, D=2, E=4, F=5, G=7, A=9, B=11)


def h(n):
    m = re.match(r'([A-G])([#b]?)(-?\d)$', n); return 12 * (int(m[3]) + 1) + NOTES[m[1]] + {'#': 1, 'b': -1, '': 0}[m[2]]


class Partition:
    """Temps en noires. Une piste par instrument ; les humains ne jouent jamais pile ensemble."""
    def __init__(s, bpm, graine=1): s.bpm = bpm; s.ev = []; s.canaux = {}; s.r = np.random.default_rng(graine); s.fin = 0.

    def canal(s, prog, pan, vol):
        k = (prog, pan)
        if k not in s.canaux:
            c = len(s.canaux); c += c >= 9; assert c < 16; s.canaux[k] = c
            s.ev += [(0, 0, bytes([0xC0 | c, prog])), (0, 0, bytes([0xB0 | c, 7, vol])), (0, 0, bytes([0xB0 | c, 10, pan])), (0, 0, bytes([0xB0 | c, 91, 58])), (0, 0, bytes([0xB0 | c, 93, 12]))]
        return s.canaux[k]

    def note(s, c, t, d, n, v, flou=.012):
        t = max(0, t + s.r.normal(0, flou) * s.bpm / 100); v = int(np.clip(v + s.r.normal(0, 4), 1, 127))
        s.ev += [(t, 2, bytes([0x90 | c, n, v])), (t + d, 1, bytes([0x80 | c, n, 0]))]; s.fin = max(s.fin, t + d)

    def chant(s, prog, texte, t=0., u=.5, oct=0, v=96, pan=64, vol=100, lie=.92, tierce=None, vib=0):
        """« F5:3 A5:2 -:1 » : hauteur et durée en unités u. tierce = gamme où ajouter la voix du dessous."""
        c = s.canal(prog, pan, vol)
        for mot in texte.split():
            n, d = mot.split(':'); d = float(d) * u
            if n != '-':
                p = h(n) + 12 * oct; s.note(c, t, d * lie, p, v)
                if tierce:
                    g = [q for q in range(p - 1, p - 6, -1) if q % 12 in tierce]; s.note(c, t, d * lie, g[1], v - 10)
                if vib and d >= 1:
                    for i in range(int(d * 16)): s.ev.append((t + i / 16, 0, bytes([0xE0 | c, *self_bend(vib * np.sin(i * 2.4) * min(1, i / 6))])))
                    s.ev.append((t + d, 0, bytes([0xE0 | c, 0, 64])))
            t += d
        return t

    def accord(s, prog, notes, t, d, v=80, pan=64, vol=90, rasgueo=.0, haut=False):
        c = s.canal(prog, pan, vol); L = [h(n) for n in notes.split()]
        for i, n in enumerate(L[::-1] if haut else L): s.note(c, t + i * rasgueo * s.bpm / 60, d, n, v - 2 * i, .003)

    def frappe(s, quoi, t, v=90): s.note(9, t, .2, quoi, v)

    def rendu(s, nom, boucle=None, queue=1.8, gain=.55):
        """boucle = longueur en noires : on joue deux tours et on garde le second, la fin de l'un sonne dans le début de l'autre"""
        E = list(s.ev)
        if boucle:
            E += [(t + boucle * k, o, b) for k in (1, 2) for t, o, b in s.ev if b[0] >> 4 in (8, 9, 14)]
        E.sort(key=lambda e: (e[0], e[1])); P = 480; trk = bytearray(b'\0\xff\x51\x03' + int(6e7 / s.bpm).to_bytes(3, 'big')); av = 0
        for t, _, b in E:
            k = round(t * P); x = k - av; av = k; q = [x & 127]; x >>= 7
            while x: q.append(x & 127 | 128); x >>= 7
            trk += bytes(q[::-1]) + b
        trk += b'\x8f\x00\xff\x2f\0'; mid = b'MThd' + struct.pack('>IHHH', 6, 0, 1, P) + b'MTrk' + struct.pack('>I', len(trk)) + bytes(trk)
        with tempfile.TemporaryDirectory() as d:
            open(d + '/a.mid', 'wb').write(mid)
            subprocess.run(['fluidsynth', '-niq', '-r', str(SR), '-g', str(gain), '-o', 'synth.reverb.room-size=0.55', '-o', 'synth.reverb.level=0.45', '-O', 'float', '-T', 'raw', '-F', d + '/a.raw', BANQUE, d + '/a.mid'], check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
            x = np.fromfile(d + '/a.raw', np.float32).reshape(-1, 2).astype(np.float64)
        f = lambda t: int(t * 60 / s.bpm * SR)
        if boucle:
            # le choeur du synthétiseur ne retombe pas sur ses pieds : la toute fin se fond dans ce qui précède le début
            d, m = f(boucle), SR // 25; g = np.linspace(0, 1, m)[:, None]; y = x[d:f(2 * boucle)].copy(); y[-m:] = y[-m:] * (1 - g) + x[d - m:d] * g; x = y
        else:
            n = min(len(x), f(s.fin) + int(queue * SR)); x = x[:n]; m = int(queue * SR * .8); x[-m:] *= np.linspace(1, 0, m)[:, None] ** 1.5
        x = mastering(x, bool(boucle)); w = wave.open(os.path.join(ICI, '..', f'MUS_{nom}.wav'), 'wb'); w.setparams((2, 2, SR, 0, 'NONE', '')); w.writeframes((x * 32767).astype('<i2').tobytes()); w.close()
        print(f'MUS_{nom}.wav  {len(x) / SR:.1f} s  niveau {20 * np.log10(np.sqrt((x ** 2).mean())):.1f} dB  crête {abs(x).max():.2f}' + (f'  raccord {abs(x[0] - x[-1]).max():.3f}' if boucle else ''))


def self_bend(demi): k = int(np.clip(8192 + demi * 4096, 0, 16383)); return k & 127, k >> 7


def mastering(x, tour):
    """même niveau partout, puis un écrêtage doux : le jeu règle ensuite un seul volume"""
    n = len(x); F = np.fft.rfft(x, axis=0); f = np.fft.rfftfreq(n, 1 / SR); eq = 1 / (1 + (45 / np.maximum(f, 1)) ** 4) * (1 + .35 / (1 + (2800 / np.maximum(f, 1)) ** 2))
    x = np.fft.irfft(F * eq[:, None], n, axis=0); x *= .16 / np.sqrt((x ** 2).mean()); return np.tanh(x * 1.15) * .93


FA = {5, 7, 9, 10, 0, 2, 4}; DO = {0, 2, 4, 5, 7, 9, 11}
CASTAGNETTES, MARACAS, TAMBOURIN, MAINS, CAISSE, GROSSE, CYMBALE, CHARLEY, GUIRO = 85, 70, 54, 39, 38, 36, 49, 42, 73


def jarabe():
    """Danse endiablée. Jarabe tapatío (traditionnel, XIXe siècle) : impossible de rester en place."""
    p = Partition(156, 5); u = .5   # croche ; la mesure à 6/8 fait trois noires
    A = 'G5:1 C6:2 G5:1 C6:2 G5:1 C6:3 -:3 G5:1 C6:1 D6:1 C6:1 B5:1 C6:1 D6:3 -:2 G5:1 B5:2 G5:1 B5:2 G5:1 B5:3 -:3 G5:1 B5:1 C6:1 B5:1 A5:1 B5:1 C6:4'
    p.chant(TROMPETTE, A, 0, u, v=104, pan=44, vol=94, lie=.7, tierce=DO); p.chant(VIOLONS, A, 0, u, v=96, pan=88, vol=84, lie=.8); p.chant(XYLO, A, 0, u, oct=1, v=70, pan=70, vol=56)
    H = ['C', 'C', 'C', 'G', 'G', 'G', 'G', 'C']; V = dict(C='E3 G3 C4 E4', G='F3 G3 B3 D4'); B = dict(C='C2', G='G1')
    for i, k in enumerate(H):
        t = .5 + 3 * i
        if i == 7: p.accord(GUITARE, 'C3 G3 C4 E4 G4', t, 2, 110, 58, 104, .012); p.chant(CONTREBASSE, 'C2:3', t, v=112, vol=115); p.frappe(CYMBALE, t, 70); p.frappe(MAINS, t, 90); break
        for q in (0, 1.5): p.chant(CONTREBASSE, f'{B[k]}:2', t + q, u, v=106, vol=115, lie=.7); p.accord(GUITARE, V[k], t + q + .5, .3, 88, 58, 104, .008); p.accord(GUITARE, V[k], t + q + 1, .3, 78, 58, 104, .008, True)
        for q in range(6): p.frappe(CASTAGNETTES, t + q / 2, 92 if q % 3 == 0 else 66)
        if i % 2: p.frappe(MAINS, t + 1.5, 96); p.frappe(MAINS, t + 2.5, 96); p.frappe(TAMBOURIN, t + 2, 80)
    p.rendu('jarabe', queue=1.2)


def joie():
    """Piñata. Beethoven, l'Ode à la joie, en polka de fête : on sait que ça va faire du bien."""
    p = Partition(196, 6)
    M = 'A5:1 A5:1 Bb5:1 C6:1 C6:1 Bb5:1 A5:1 G5:1 F5:1 F5:1 G5:1 A5:1 G5:1.5 F5:.5 F5:2'
    p.chant(TROMPETTE, M, 0, 1, v=94, pan=48, vol=88, lie=.8, tierce=FA); p.chant(VIOLONS, M, 0, 1, v=90, pan=86, vol=92, lie=1.); p.chant(ACCORDEON, M, 0, 1, v=70, pan=36, vol=60)
    p.chant(XYLO, M, 0, 1, oct=1, v=64, pan=74, vol=54)
    V = dict(F='F3 A3 C4 F4', C='E3 G3 Bb3 C4')
    for i, k in enumerate('FCFCFCCF'):
        t = 2 * i; p.chant(CONTREBASSE, f"{'F2' if k == 'F' else 'C2'}:1", t, 1, v=104, vol=114, lie=.7); p.accord(GUITARE, V[k], t + 1, .5, 88, 58, 104, .01); p.accord(GUITARE, V[k], t + 1.5, .3, 62, 58, 104, .01, True)
        for q in range(4): p.frappe(MARACAS, t + q / 2, 82 if q % 2 == 0 else 58)
        p.frappe(MAINS, t + 1, 72)
    p.accord(TROMPETTE, 'F5 A5 C6', 16, 1.6, 100, 48, 88); p.accord(GUITARE, 'F3 C4 F4 A4 C5', 16, 2, 104, 58, 104, .014); p.accord(VIOLONS, 'A5 C6 F6', 16, 2, 92, 86, 92); p.chant(CONTREBASSE, 'F2:2', 16, 1, v=112, vol=114); p.frappe(CYMBALE, 16, 78)
    p.chant(XYLO, 'C6:1 F6:1 A6:1 C7:3', 16, .33, v=84, pan=74, vol=70); p.rendu('joie', queue=1.4)


def destin():
    """Piñata au piment. Beethoven, la Cinquième : quatre coups à la porte."""
    p = Partition(168, 7)
    for t, M in ((0, 'G4:1 G4:1 G4:1 Eb4:6'), (5, 'F4:1 F4:1 F4:1 D4:7')):
        for pr, o, vol, pan in ((TREMOLO, 1, 104, 96), (VIOLON, 1, 104, 40), (TROMPETTE, 0, 96, 50), (TROMBONE, -1, 100, 76), (CONTREBASSE, -2, 118, 64)): p.chant(pr, M, t, .5, oct=o, v=120, pan=pan, vol=vol, lie=.95, vib=.25 if pr == VIOLON else 0)
        p.chant(TIMBALES, 'G2:1 G2:1 G2:1 C3:6' if t == 0 else 'G2:1 G2:1 G2:1 G2:7', t, .5, v=118, vol=110); p.frappe(CYMBALE, t + 1.5, 110)
    p.chant(PICCOLO, 'Ab6:2 G6:4', 6.5, .5, v=112, pan=92, vol=84, vib=.5); p.chant(TREMOLO, 'Ab6:7', 6.5, .5, v=112, pan=30, vol=96); p.chant(TUTTI, 'G3:2', 10, 1, v=124, vol=96); p.frappe(CYMBALE, 10, 118); p.frappe(GROSSE, 10, 122); p.accord(TROMPETTE, 'B4 D5 F5 Ab5', 10, 1.4, 124, 50, 96)
    p.rendu('destin', queue=1.6)


def toccata():
    """Grito. Bach, Toccata en ré mineur : l'orgue, puis tout l'orchestre hurle avec lui."""
    p = Partition(60, 8)      # une noire = une seconde
    M = 'A5:.09 G5:.08 A5:.75 -:.1 G5:.09 F5:.09 E5:.09 D5:.09 C#5:.36 D5:.85'; T = [0]
    for pr, o, vol, pan in ((ORGUE, 0, 118, 64), (ORGUE, -1, 118, 64), (VIOLON, 1, 96, 36), (TROMPETTE, 0, 88, 84), (PICCOLO, 1, 74, 96)): p.chant(pr, M, 0, 1, oct=o, v=118, pan=pan, vol=vol, lie=1., vib=.35 if pr == VIOLON else 0)
    p.accord(TREMOLO, 'A6 Bb6 E7', .17, .8, 118, 30, 96); p.chant(TIMBALES, ' '.join(['A2:.06'] * 14), .1, 1, v=112, vol=104); p.frappe(CYMBALE, .17, 118); p.frappe(GROSSE, .17, 122)
    p.chant(TUTTI, 'D3:.6', 1.75, 1, v=122, vol=92); p.chant(ORGUE, 'D2:1.3', 1.75, 1, v=122, pan=64, vol=118); p.frappe(GROSSE, 1.75, 118)
    for i, n in enumerate('C#3 E3 G3 Bb3 C#4 E4 G4 Bb4'.split()): p.chant(ORGUE, f'{n}:{1.15 - .07 * i:.2f}', 2.6 + .07 * i, 1, v=120, pan=64, vol=118, lie=1.)
    p.accord(TREMOLO, 'C#6 G6 Bb6 C7', 2.9, .75, 120, 30, 96); p.chant(TIMBALES, ' '.join(['C#3:.06'] * 12), 3., 1, v=112, vol=104)
    p.accord(ORGUE, 'D2 A2 D3 F#3 A3 D4 F#4', 3.8, 1.1, 118, 64, 118); p.accord(TROMPETTE, 'A4 D5 F#5', 3.8, 1., 112, 84, 88); p.chant(TUTTI, 'D3:.8', 3.8, 1, v=124, vol=92); p.frappe(CYMBALE, 3.8, 112)
    p.rendu('toccata', queue=1.6)


def cancan():
    """Fiesta. Offenbach, le Galop infernal d'Orphée aux enfers : la fête à son maximum, puis tout le monde salue."""
    p = Partition(176, 9); u = .5
    M = 'C5:4 D5:1 F5:1 E5:1 D5:1 G5:2 G5:2 G5:1 A5:1 E5:1 F5:1 D5:2 D5:2 D5:1 F5:1 E5:1 D5:1 C5:1 C6:1 B5:1 A5:1 G5:1 F5:1 E5:1 D5:1'
    p.chant(TROMPETTE, M, 0, u, v=104, pan=46, vol=92, lie=.75, tierce=DO); p.chant(VIOLONS, M, 0, u, oct=0, v=98, pan=88, vol=90, lie=.85); p.chant(PICCOLO, M, 0, u, oct=1, v=70, pan=96, vol=52, lie=.6); p.chant(ACCORDEON, M, 0, u, v=76, pan=36, vol=62)
    V = dict(C='E3 G3 C4 E4', G='F3 G3 B3 D4')
    for i, k in enumerate('CGCCGGCG'):
        t = 2 * i; p.chant(CONTREBASSE, f"{'C2' if k == 'C' else 'G1'}:1 {'G1' if k == 'C' else 'D2'}:1", t, 1, v=110, vol=116, lie=.6)
        for q in (.5, 1.5): p.accord(GUITARE, V[k], t + q, .3, 92, 58, 108, .008)
        for q in range(4): p.frappe(MARACAS, t + q / 2, 86 if q % 2 else 60); p.frappe(MAINS, t + q / 2, 86) if q in (1, 3) else p.frappe(GROSSE, t + q / 2, 80)
        p.frappe(TAMBOURIN, t + 1.5, 76)
    t = 16; p.chant(TROMPETTE, 'C6:2 G5:1 G5:1 C6:4', t, u, v=110, pan=46, vol=92, lie=.8, tierce=DO); p.chant(VIOLONS, 'C6:2 G5:1 G5:1 C6:4', t, u, v=100, pan=88, vol=90)
    for q in (0, 2): p.accord(GUITARE, 'C3 G3 C4 E4 G4', t + q, 1.6, 108, 58, 108, .012); p.chant(CONTREBASSE, 'C2:2', t + q, u, v=114, vol=116); p.frappe(CYMBALE, t + q, 88); p.frappe(MAINS, t + q, 100)
    p.rendu('cancan', queue=1.5)


def macabre():
    """Danse macabre. Saint-Saëns, opus 40 (1874) : minuit sonne, la Mort accorde son violon, les os claquent, puis tout le cimetière valse."""
    p = Partition(222, 10)      # à trois temps ; les deux thèmes sont lus sur la partition
    # la Mort accorde : mi bémol contre la, l'intervalle du diable, sur les coups de minuit
    p.chant(VIOLON, 'Eb5:1 Eb5:1 Eb5:2 A4:2 Eb5:1 Eb5:1 Eb5:2 D5:2', 0, v=122, pan=44, vol=112, lie=.85); p.chant(VIOLON, 'A4:1 A4:1 A4:2 A4:2 A4:1 A4:1 A4:2 A4:2', 0, v=112, pan=44, vol=112, lie=.85)
    for t in (0, 3): p.chant(HARPE, 'D4:3', t, 1, v=112, pan=64, vol=110); p.chant(CLOCHES, 'D4:3', t, 1, v=104, pan=70, vol=92); p.chant(TREMOLO, 'A5:3' if t else 'Ab5:3', t, 1, v=84, pan=96, vol=78)
    # premier thème : le xylophone fait les os, le violon ricane avec lui
    A = 'G4:1 Bb4:1 G4:1 A4:1 Bb4:2 A4:1 Bb4:1 G4:1 Bb4:1 A4:.3 Bb4:.3 A4:.4 G4:1 G4:1 Bb4:1 G4:1 A4:1 Bb4:2 A4:1 Bb4:1 G4:1 Bb4:1 Ab4:1 -:1 Ab4:1 C5:1 Ab4:1 Bb4:1 C5:2 Bb4:1 C5:1 Ab4:1 C5:1 Bb4:.3 C5:.3 Bb4:.4 Ab4:1 Ab4:1 C5:1 Ab4:1 Bb4:1 C5:2 Ab4:1 C5:1 Bb4:1 Ab4:1 G4:2'
    p.chant(XYLO, A, 7, oct=1, v=116, pan=84, vol=118, lie=.6); p.chant(VIOLON, A, 7, oct=1, v=104, pan=44, vol=94, lie=.5); p.chant(PIZZ, A, 7, v=108, pan=70, vol=92, lie=.5)
    # second thème : la valse descend marche par marche, tout le monde s'y met
    B = 'D4:1 G4:2 G4:1 F4:2 F4:1 E4:2 E4:1 Eb4:2 Eb4:1 D4:1 E4:1 G4:1 F#4:1 E4:1 D4:1 E4:2 E4:1 F#4:2 D4:1 G4:3'
    for pr, o, vol, pan in ((VIOLON, 1, 112, 44), (TROMPETTE, 0, 92, 52), (TROMBONE, -1, 88, 78), (VIOLONS, 1, 88, 90)): p.chant(pr, B, 32, 1, oct=o, v=116, pan=pan, vol=vol, lie=.95, vib=.2 if pr == VIOLON else 0)
    for i, n in enumerate(('G5 Bb5 D6', 'F5 Bb5 D6', 'E5 Bb5 D6', 'Eb5 Bb5 D6', 'D5 Bb5 D6', 'D5 A5 D6', 'E5 A5 C#6', 'D5 F#5 A5')):
        a, b, c = n.split(); p.chant(XYLO, f'{c}:1 {b}:1 {c}:1 {b}:1 {a}:1 {b}:1', 33 + 3 * i, v=92, pan=84, vol=104, lie=.5)
        p.accord(CHOEUR, n, 33 + 3 * i, 2.9, 92, 100, 84)
    V = dict(g='G3 Bb3 D4 G4', a='Ab3 C4 Eb4 Ab4', d='F#3 A3 D4 F#4', f='F3 Bb3 D4 G4', e='E3 Bb3 D4 G4', c='Eb3 Bb3 D4 G4', x='E3 A3 C#4 G4'); F = dict(g='G2', a='Ab2', d='D2', f='F2', e='E2', c='Eb2', x='A1')
    for i, k in enumerate('ggggaaad' + 'gfecgdxd'):
        t = 9 + 3 * i; p.chant(CONTREBASSE, f'{F[k]}:1', t, 1, v=112, vol=118, lie=.8); p.frappe(GROSSE, t, 88 if i < 8 else 108)
        for q in (1, 2): p.accord(GUITARE, V[k], t + q, .4, 96 - 8 * q, 58, 112, .01, q == 2); p.frappe(CASTAGNETTES, t + q, 88); p.frappe(CASTAGNETTES, t + q + .5, 60) if q == 2 else None
    p.frappe(CYMBALE, 33, 104); p.chant(TIMBALES, 'D3:.5 ' * 6, 30, .66, v=104, vol=104)
    # le coq a chanté : un dernier coup, et plus personne
    p.accord(TROMPETTE, 'G4 Bb4 D5', 57, 1, 120, 52, 92); p.accord(GUITARE, 'G2 D3 G3 Bb3 D4 G4', 57, 2, 116, 58, 112, .012); p.accord(CHOEUR, 'G4 Bb4 D5 G5', 57, 2, 108, 100, 84); p.chant(TUTTI, 'G3:1', 57, 1, v=122, vol=88); p.frappe(CYMBALE, 57, 110); p.frappe(GROSSE, 57, 120); p.chant(XYLO, 'G6:1 D6:1 Bb5:1 G5:1 D5:1 G4:2', 58, .5, v=108, pan=84, vol=118)
    p.rendu('macabre', queue=1.4)


BOITE = 10


def canon():
    """Écho. Pachelbel, le Canon en ré : une voix joue, l'autre la répète ; c'est un écho écrit vers 1700."""
    p = Partition(134, 11); RE = {2, 4, 6, 7, 9, 11, 1}      # un accord tous les deux temps
    M = 'A5:2 F#5:1 G5:1 A5:2 F#5:1 G5:1 A5:1 A4:1 B4:1 C#5:1 D5:1 E5:1 F#5:1 G5:1 F#5:2 D5:1 E5:1 F#5:2 F#4:1 G4:1 A4:1 B4:1 A4:1 G4:1 A4:1 F#4:1 G4:1 A4:1'
    L = 'F#5:2 E5:2 D5:2 C#5:2'
    p.chant(TROMPETTE, M, 0, .25, v=100, pan=24, vol=92, lie=.8); p.chant(VIOLONS, L, 0, 1, v=78, pan=36, vol=74)       # l'allié, à gauche
    p.chant(GUITARE, M, 8, .25, v=112, pan=100, vol=122, lie=.95); p.chant(HARPE, M, 8, .25, v=74, pan=106, vol=88); p.chant(VIOLONS, L, 8, 1, v=84, pan=88, vol=86, tierce=RE)   # la guitare répond, à droite
    V = dict(D='F#3 A3 D4', A='E3 A3 C#4', B='F#3 B3 D4', F='F#3 A3 C#4', G='G3 B3 D4'); B = dict(D='D2', A='A1', B='B1', F='F#2', G='G2')
    for t in range(18):
        k = 'DDAABBFFDDAABBFFGA'[t]; p.chant(CONTREBASSE, f'{B[k]}:1', t, 1, v=100, vol=112, lie=.9); p.accord(GUITARE, V[k], t + .5, .4, 70, 58, 122, .01); p.frappe(MARACAS, t, 50); p.frappe(MARACAS, t + .5, 72)
        if t % 2: p.frappe(MAINS, t, 58)
    p.chant(VIOLONS, 'B4:1 C#5:1', 16, 1, v=88, pan=88, vol=86, tierce=RE); p.chant(GUITARE, 'G5:1 D5:1 B4:1 G4:1 A4:1 C#5:1 E5:1 G5:1', 16, .25, v=108, pan=100, vol=122)
    p.accord(GUITARE, 'D3 A3 D4 F#4 A4', 18, 2, 100, 100, 122, .016); p.accord(TROMPETTE, 'F#5 A5', 18, 1.2, 88, 24, 92); p.accord(VIOLONS, 'D5 F#5 A5', 18, 2, 84, 88, 86); p.chant(CONTREBASSE, 'D2:2', 18, 1, v=106, vol=112)
    p.rendu('canon', queue=1.6)


def berceuse():
    """Berceuse. Brahms, opus 49 no 4 (1868) : la guitare, une boîte à musique, et tout le monde dort."""
    p = Partition(118, 12)
    M = 'E5:1 E5:1 G5:3 E5:1 E5:2 G5:4 E5:1 G5:1 C6:2 B5:3 A5:1 A5:2 G5:2 D5:1 E5:1 F5:2 D5:2 D5:1 E5:1 F5:4 D5:1 F5:1 B5:1 A5:1 G5:2 B5:2 C6:6'
    p.chant(GUITARE, M, 0, .5, oct=-1, v=96, pan=54, vol=122, lie=1.1, tierce=DO); p.chant(BOITE, M, 0, .5, v=82, pan=84, vol=104); p.chant(VIOLONS, M, 0, .5, v=58, pan=40, vol=74, lie=1.)
    H = ['C', 'C', 'C', 'C', 'G', 'G', 'G', 'C']; V = dict(C=('C3', 'G3', 'E4'), G=('G2', 'F3', 'D4'))
    for i, k in enumerate(H):
        t = 1 + 3 * i
        for q, n in enumerate(V[k]): p.chant(HARPE, f'{n}:1', t + q, 1, v=74 - 6 * q, pan=70, vol=100, lie=1.6)
        p.chant(CONTREBASSE, f'{V[k][0]}:3', t, 1, oct=-1, v=70, vol=96); p.accord(CHOEUR, 'E4 G4 C5' if k == 'C' else 'D4 G4 B4', t, 2.9, 52, 100, 70)
    p.chant(BOITE, 'C6:1 E6:1 G6:1 C7:3', 23, .5, v=70, pan=84, vol=104); p.rendu('berceuse', queue=2.)


def bolero(temps=6, nom='bolero'):
    """Boléro. Grieg, Dans l'antre du roi de la montagne (1875), sur un rythme de boléro espagnol : ça enfle à chaque temps, puis tout éclate.
    Le Boléro de Ravel n'est pas utilisé : ses droits sont encore devant la cour d'appel de Versailles (audience de novembre 2026).
    À 120, un temps = une demi-seconde = un coup du sort (AArcHero::Crescendo). Le grand coup tombe au temps « temps »."""
    p = Partition(120, 13)
    A = 'A3 B3 C4 D4 E4 C4 E4:2 D#4 B3 D#4:2 D4 Bb3 D4:2'; Z = 'A3 B3 C4 D4 E4 C4 E4 A4 G4 E4 C4 E4 G4:4'; E_ = 'E4 F#4 G#4 A4 B4 G#4 B4:2 C5 G#4 C5:2 B4 G#4 B4:2'
    F = [A, Z, E_] if temps == 6 else [A, Z, E_, 'A4 B4 C5 D5 E5 C5 E5:2 D#5 B4 D#5:2 D5 G#4 B4:2']
    for i, m in enumerate(F):
        m = ' '.join(x if ':' in x else x + ':1' for x in m.split()); u = 1 / 8; t = 2 * i; k = i / (len(F) - 1); f = lambda a, b: a + (b - a) * k   # tout enfle
        p.chant(PIZZ, m, t, u, v=f(92, 120), pan=70, vol=118, lie=.6); p.chant(GUITARE, m, t, u, oct=0, v=f(100, 124), pan=48, vol=124, lie=.7); p.chant(CONTREBASSE, m, t, u, oct=-1, v=f(80, 118), vol=112, lie=.6)
        if i: p.chant(TROMBONE, m, t, u, v=f(70, 122), pan=82, vol=100, lie=.7); p.chant(VIOLON, m, t, u, oct=1, v=f(80, 122), pan=36, vol=104, lie=.7)
        if i > 1: p.chant(TROMPETTE, m, t, u, oct=1, v=f(80, 122), pan=52, vol=96, lie=.7); p.chant(PICCOLO, m, t, u, oct=2, v=100, pan=94, vol=70, lie=.6); p.chant(XYLO, m, t, u, oct=1, v=112, pan=84, vol=104, lie=.5)
    for b in range(temps):
        k = b / (temps - 1); v = 58 + 62 * k; p.frappe(GROSSE, b, v); p.chant(TIMBALES, 'A2:1', b, .5, v=v, vol=112)
        for q in (0, 1 / 4, 1 / 3, 5 / 12, 1 / 2, 3 / 4, 5 / 6, 11 / 12): p.frappe(CAISSE, b + q, v - (6 if q in (0, .5) else 26))   # croche, triolet : le tambour du boléro
        for q in (0, .5, .75): p.frappe(CASTAGNETTES, b + q, v - 8)
        p.accord(GUITARE, 'A3 C4 E4' if b < temps - 2 else 'G#3 B3 E4', b + .5, .3, v, 58, 124, .008)
    p.chant(TREMOLO, 'E5:1 F5:1 F#5:1 G#5:1', temps - 2, .5, v=118, pan=96, vol=104)
    t = temps; p.accord(TROMPETTE, 'A4 C5 E5 A5', t, 1.6, 124, 52, 100); p.accord(TROMBONE, 'A2 E3 A3', t, 1.6, 122, 78, 104); p.accord(TREMOLO, 'A5 C6 E6', t, 1.8, 120, 96, 104); p.accord(GUITARE, 'A2 E3 A3 C4 E4 A4', t, 2, 124, 58, 124, .01); p.chant(TUTTI, 'A3:1.5', t, 1, v=126, vol=100); p.chant(TIMBALES, 'A2:.5 ' * 5, t, .5, v=122, vol=112); p.frappe(CYMBALE, t, 124); p.frappe(GROSSE, t, 126)
    p.rendu(nom, queue=1.6)


TOUT = dict(canon=canon, berceuse=berceuse, bolero=bolero, bolero_long=lambda: bolero(8, 'bolero_long'), macabre=macabre, jarabe=jarabe, joie=joie, destin=destin, toccata=toccata, cancan=cancan)
if __name__ == '__main__':
    for n in sys.argv[1:] or TOUT: TOUT[n]()
