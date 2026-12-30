"""Le vent des tempêtes de sable : deux boucles sans couture, entièrement fabriquées ici (aucun son source).
python3 tempete.py     écrit ../SON_tempete_vent_boucle.ogg et ../SON_tempete_sable_boucle.ogg
Leurs durées (37 s et 23 s) ne tombent ensemble que toutes les 14 minutes, et le jeu fait varier leur volume avec les rafales : l'oreille n'y trouve pas de répétition."""
import os
import numpy as np, soundfile as sf
SR = 32000; ICI = os.path.dirname(os.path.abspath(__file__))


def bruit(d, r, forme):
    """un bruit qui se referme sur lui-même ; forme(Hz) : son spectre"""
    n = int(d * SR); f = np.fft.rfftfreq(n, 1 / SR); s = np.fft.irfft(forme(f) * r.normal(size=len(f)) * np.exp(2j * np.pi * r.random(len(f))), n); return s / s.std()


def lent(d, r, n=9, pente=.6):
    """une courbe lente entre 0 et 1, qui se referme elle aussi"""
    t = np.arange(int(d * SR)) / SR / d; y = sum(np.sin(2 * np.pi * (k * t + r.random())) / k ** pente for k in range(1, n + 1)); return (y - y.min()) / np.ptp(y)


def hulule(d, r, f0, f1, large, n=7):
    """le vent qui siffle dans une fente : une note étroite qui monte quand il force"""
    e = lent(d, r, n); hz = f0 * (f1 / f0) ** e; ph = np.cumsum(hz) / SR; ph += np.linspace(0, round(ph[-1]) - ph[-1], len(ph)); g = lambda f: np.exp(-.5 * (f / large) ** 2)
    return (bruit(d, r, g) * np.cos(2 * np.pi * ph) + bruit(d, r, g) * np.sin(2 * np.pi * ph)) * e ** 1.7


def cloche(c, l): return lambda f: np.exp(-.5 * (np.log2(np.maximum(f, 1) / c) / l) ** 2)


def ecrit(nom, x, niveau):
    x = np.tanh(x * 10 ** (niveau / 20) / x.std()); assert abs(x[0] - x[-1]) < .12, nom
    sf.write(os.path.join(ICI, '..', f'SON_{nom}.ogg'), x.astype('f4'), SR, format='OGG', subtype='VORBIS'); print(nom, len(x) / SR, 's, crête', round(float(np.abs(x).max()), 2)); return x


def vent(d=37, r=np.random.default_rng(3)):
    return .9 * bruit(d, r, cloche(110, .8)) * (.45 + .55 * lent(d, r)) + .55 * bruit(d, r, cloche(420, .7)) * (.2 + .8 * lent(d, r, 14)) + .16 * bruit(d, r, cloche(1500, .8)) * lent(d, r, 20) ** 1.5 \
        + .55 * hulule(d, r, 230, 470, 16) + .3 * hulule(d, r, 520, 900, 22, 9)


def sable(d=23, r=np.random.default_rng(8)):
    n = int(d * SR); x = np.zeros(n); dens = .15 + .85 * lent(d, r, 25, .3) ** 1.6; k = r.integers(0, n, 26000); k = k[r.random(len(k)) < dens[k]]
    for a in k: m = r.integers(12, 90); np.add.at(x, (a + np.arange(m)) % n, r.normal(size=m) * np.exp(-np.arange(m) / (m * .25)) * r.uniform(.1, 1) ** 3)
    f = np.fft.rfftfreq(n, 1 / SR); x = np.fft.irfft(np.fft.rfft(x) * np.clip(f / 2200, 0, 1) ** 2 * np.exp(-(f / 11000) ** 2), n); return x / x.std() + .35 * bruit(d, r, cloche(4800, .6)) * dens


if __name__ == '__main__':
    ecrit('tempete_vent_boucle', vent(), -17); ecrit('tempete_sable_boucle', sable(), -21)
