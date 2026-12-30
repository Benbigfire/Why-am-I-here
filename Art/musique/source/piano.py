"""L'air du pianiste du saloon : une boucle mono, jouée par le piano lui-même, à sa place sur la carte.
Un ragtime à nous, en sol comme la musique de l'Ouest (ouest.py) : les deux peuvent se croiser sans frotter.
Au milieu, sa main droite reste coincée sur trois notes qui se décalent contre la gauche : le clin d'oeil à Big Walk.
Usage : python3 piano.py [dossier]     écrit MUS_piano_saloon.ogg. Demande fluidsynth et la banque FluidR3 GM (licence MIT)."""
import os, sys
import numpy as np, soundfile as sf
from musiques import Partition, h, ICI, SR
BASTRINGUE, PIANO = 3, 0
BPM = 112; MESURES = 32
# une mesure par accord : basse, basse alternée, puis l'accord de la main gauche
G, G7, C, Cm, D, D7, Em, A7, B7 = (('G2', 'D2', 'B3 D4 G4'), ('G2', 'F2', 'B3 D4 F4'), ('C3', 'G2', 'C4 E4 G4'), ('C3', 'G2', 'C4 Eb4 G4'), ('D3', 'A2', 'A3 D4 F#4'), ('D3', 'A2', 'C4 D4 F#4'), ('E3', 'B2', 'B3 E4 G4'), ('A2', 'E2', 'A3 C#4 G4'), ('B2', 'F#2', 'A3 B3 D#4'))
GRILLE = [G, G, C, G, Em, A7, D7, D7,   G, B7, C, Cm, G, D7, G, G7,   C, C, G, G, C, C, A7, D7,   G, G, C, Cm, G, A7, D7, G]
# la main droite, en croches ; une ligne par groupe de quatre mesures
AIR = ['B4:1 D5:1 G5:1 D5:2 E5:1 D5:2 | B4:1 D5:1 E5:1 G5:2 E5:1 D5:2 | E5:1 G5:1 A5:1 G5:2 E5:1 C5:2 | D5:1 E5:1 D5:1 B4:3 -:2',
       'G5:1 F#5:1 G5:1 B5:2 G5:1 E5:2 | C#5:1 E5:1 G5:1 E5:2 G5:1 A5:2 | F#5:1 A5:1 F#5:1 D5:2 E5:1 F#5:2 | A5:3 F#5:1 D5:2 -:2',
       'B4:1 D5:1 G5:1 D5:2 E5:1 D5:2 | D#5:1 F#5:1 A5:1 F#5:2 B4:1 D#5:2 | E5:1 G5:1 C6:1 G5:2 A5:1 G5:2 | Eb5:1 G5:1 C6:1 G5:2 A5:1 G5:2',
       'D5:1 G5:1 B5:2 A5:1 G5:1 E5:2 | F#5:1 E5:1 D5:1 C5:2 A4:1 C5:2 | B4:1 D5:1 G5:3 -:1 D5:1 E5:1 | F5:1 -:1 F5:1 D5:2 B4:1 G4:2',
       None, None,      # huit mesures où les trois notes tournent en rond
       'B5:1 A5:1 G5:1 D5:2 E5:1 G5:2 | B5:1 A5:1 G5:1 E5:2 D5:1 B4:2 | C5:1 E5:1 G5:1 A5:2 G5:1 E5:2 | Eb5:1 G5:1 C6:3 A5:1 G5:2',
       'D5:1 G5:1 B5:1 D6:2 B5:1 G5:2 | A5:1 G5:1 E5:1 C#5:2 E5:1 G5:2 | F#5:1 A5:1 C6:1 A5:2 F#5:1 D5:2 | G5:1 D5:1 B4:1 G4:3 -:2']
TOURNE = {id(C): ('E5', 'G5', 'C6'), id(G): ('D5', 'G5', 'B5'), id(A7): ('C#5', 'G5', 'A5'), id(D7): ('C5', 'F#5', 'A5')}
def croche(k): return k // 2 + (.6 if k % 2 else 0)      # ça balance un peu : la deuxième croche arrive en retard


def morceau(prog, faux, vol):
    p = Partition(BPM, 41); c = p.canal(prog, 64, vol); v = int(8192 + faux / 200 * 8192); p.ev += [(0, 0, bytes([0xB0 | c, 91, 12])), (0, 0, bytes([0xB0 | c, 93, 0])), (0, 0, bytes([0xE0 | c, v & 127, v >> 7]))]
    for i, (b, a, acc) in enumerate(GRILLE):
        t = i * 4
        for q, n in ((0, b), (2, a)): p.note(c, t + q, .8, h(n), 78); p.note(c, t + q, .7, h(n) - 12, 62)
        for q in (1, 3):
            for n in acc.split(): p.note(c, t + q + .01, .35, h(n), 52)
    for j, L in enumerate(AIR):
        t = j * 16
        if L is None:
            for k in range(32):
                N = TOURNE[id(GRILLE[j * 4 + k // 8])]; p.note(c, t + croche(k), .42, h(N[k % 3]), 74 if k % 3 == 0 else 58)
                if k % 8 == 0: p.note(c, t + croche(k), .5, h(N[k % 3]) - 12, 58)
            continue
        k = 0
        for mot in L.replace('|', ' ').split():
            n, d = mot.split(':'); d = int(d)
            if n != '-':
                e = croche(k + d) - croche(k); p.note(c, t + croche(k), e * .85, h(n), 88 if d > 1 else 76)
                if d > 1: p.note(c, t + croche(k), e * .8, h(n) - 12, 64)
                if d == 3: p.note(c, t + croche(k) - .07, .08, h(n) - 1, 50)      # la petite note qui glisse dedans
            k += d
        assert k == 32, (j, k)
    nom = f'tmp_piano{prog}'; p.rendu(nom, boucle=MESURES * 4, gain=.6); f = os.path.join(ICI, '..', f'MUS_{nom}.wav'); x, _ = sf.read(f); os.remove(f); return x.mean(1)


if __name__ == '__main__':
    D = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ICI, '..'); os.makedirs(D, exist_ok=True)
    a, b = morceau(BASTRINGUE, -4, 100), morceau(PIANO, 13, 74); n = min(len(a), len(b)); x = a[:n] + .5 * b[:n]
    X = np.fft.rfft(x); q = np.fft.rfftfreq(n, 1 / SR); x = np.fft.irfft(X / (1 + (90 / np.maximum(q, 1)) ** 4) / (1 + (q / 5200) ** 4) * (1 + .5 * np.exp(-(np.log2(np.maximum(q, 1) / 850) / .6) ** 2)), n)      # une vieille caisse en bois
    x *= .1 / np.sqrt((x ** 2).mean()); x = np.tanh(x * 1.6) / 1.6
    with sf.SoundFile(os.path.join(D, 'MUS_piano_saloon.ogg'), 'w', SR, 1, format='OGG', subtype='VORBIS', compression_level=.5) as o:
        for i in range(0, n, SR): o.write(x[i:i + SR].astype(np.float32))
    print('%.2f s crête %.2f raccord %.4f (pas normal %.4f)' % (n / SR, np.abs(x).max(), abs(x[0] - x[-1]), np.abs(np.diff(x)).max()))
