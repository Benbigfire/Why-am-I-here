"""Boîte à outils des sons : lire un son source, le transformer, le mélanger, l'écrire.
Tout est en mono 32 kHz (tableaux numpy). Demande numpy, scipy, soundfile et ffmpeg."""
import functools, os, subprocess
import numpy as np, soundfile as sf
from scipy.signal import butter, fftconvolve, resample_poly, sosfilt
from fractions import Fraction

SR = 32000
ICI = os.path.dirname(os.path.abspath(__file__)); BRUT = os.path.join(ICI, 'brut'); SORTIE = os.path.join(ICI, '..')


@functools.lru_cache(None)
def _lit(nom):
    for ext in ('.mp3', '.flac', '.wav', '.ogg'):
        f = os.path.join(BRUT, nom + ext)
        if os.path.exists(f): break
    else: raise FileNotFoundError(nom)
    x = np.frombuffer(subprocess.run(['ffmpeg', '-v', 'error', '-i', f, '-ac', '1', '-ar', str(SR), '-f', 'f32le', '-'], capture_output=True, check=True).stdout, np.float32).astype(np.float64)
    x = x - x.mean(); on = np.flatnonzero(np.abs(x) > .02 * np.abs(x).max()); x = x[max(0, on[0] - 64):on[-1] + 64]
    return x / np.abs(x).max()


def lit(nom, a=0., b=None): x = _lit(nom).copy(); return bords(x[int(a * SR):None if b is None else int(b * SR)])
def bords(x, a=.002, b=.02):
    x = np.array(x, float); n = min(int(a * SR), len(x) // 2); m = min(int(b * SR), len(x) // 2)
    if n: x[:n] *= np.linspace(0, 1, n)
    if m: x[-m:] *= np.linspace(1, 0, m)
    return x


def ton(x, k):
    """k > 1 : plus aigu et plus court ; k < 1 : plus grave et plus long (comme une bande)"""
    f = Fraction(1 / k).limit_denominator(40); return resample_poly(x, f.numerator, f.denominator)


def temps(x, d): return np.arange(int(d * SR)) / SR if x is None else np.arange(len(x)) / SR
def bas(x, hz, o=2): return sosfilt(butter(o, hz, 'low', fs=SR, output='sos'), x)
def haut(x, hz, o=2): return sosfilt(butter(o, hz, 'high', fs=SR, output='sos'), x)
def bande(x, a, b, o=2): return sosfilt(butter(o, (a, b), 'band', fs=SR, output='sos'), x)
def sature(x, k): return np.tanh(x * k) / np.tanh(k)
def pic(x): return x / max(1e-9, np.abs(x).max())


def mix(*pistes):
    """pistes = (son, volume, début en s)"""
    n = max(len(p[0]) + int((p[2] if len(p) > 2 else 0) * SR) for p in pistes); y = np.zeros(n)
    for p in pistes:
        i = int((p[2] if len(p) > 2 else 0) * SR); y[i:i + len(p[0])] += p[0] * p[1]
    return y


def env(x, points):
    """enveloppe par points (temps en s, volume)"""
    return x * np.interp(np.arange(len(x)) / SR, *zip(*points))


def salle(x, duree=.7, force=.2, sourd=3200, graine=0):
    """une salle de pierre : la queue du son s'éteint dans le noir"""
    r = np.random.default_rng(graine); n = int(duree * SR); t = np.arange(n) / SR
    ir = r.normal(0, 1, n) * np.exp(-6.2 * t / duree); ir[:int(.012 * SR)] = 0; ir = bas(ir, sourd); ir /= np.sqrt((ir ** 2).sum())
    return mix((x, 1), (fftconvolve(x, ir), force))


def bruit(d, graine=0): return np.random.default_rng(graine).normal(0, .3, int(d * SR))
def sinus(d, f, forme=None):
    """f : fréquence fixe ou fonction du temps"""
    t = np.arange(int(d * SR)) / SR; hz = f(t) if callable(f) else np.full(len(t), float(f)); return np.sin(2 * np.pi * np.cumsum(hz) / SR)


def balaye(d, f0, f1, q=1.2, graine=0, bosse=.4):
    """un souffle dont la hauteur glisse : lames, ailes, vent. bosse = moment le plus fort (0 à 1)"""
    x = bruit(d, graine); n = len(x); L = 512; y = np.zeros(n + L); w = np.hanning(L)
    fr = np.fft.rfftfreq(L, 1 / SR)
    for i in range(0, n - L, L // 2):
        c = f0 * (f1 / f0) ** (i / n); g = np.exp(-.5 * (np.log2(np.maximum(fr, 1) / c) / (.55 / q)) ** 2); y[i:i + L] += np.fft.irfft(np.fft.rfft(x[i:i + L] * w) * g, L)
    t = np.linspace(0, 1, n); e = np.where(t < bosse, t / bosse, (1 - t) / (1 - bosse)) ** 1.6; return pic(y[:n] * e)


def tremble(x, hz, force, graine=0):
    """gorge qui roule : la hauteur et le volume tremblent"""
    n = len(x); r = np.random.default_rng(graine); m = bas(r.normal(0, 1, n), hz); m = pic(m); t = np.arange(n) + np.cumsum(m) * force * .5
    return np.interp(np.clip(t, 0, n - 1), np.arange(n), x) * (1 + .35 * m * min(1, force * 6))


def ecrit(nom, x, niveau=-17., crete=.95):
    """même force à l'oreille pour tous : on mesure la partie qui sonne, puis on arrondit les crêtes"""
    x = haut(bords(x, .001, .03), 35); seuil = .06 * np.abs(x).max(); L = 640; e = np.sqrt(np.convolve(haut(x, 120) ** 2, np.ones(L) / L, 'same')); on = e > seuil * .5
    r = np.sqrt((haut(x, 120)[on] ** 2).mean()) if on.any() else 1; x = x * 10 ** (niveau / 20) / r
    if np.abs(x).max() > crete * .8: x = np.where(np.abs(x) > .6, np.sign(x) * (.6 + .35 * np.tanh((np.abs(x) - .6) / .35)), x)
    fin = np.flatnonzero(np.abs(x) > .0015); x = bords(x[:fin[-1] + 1] if len(fin) else x, .001, .02)
    sf.write(os.path.join(SORTIE, nom + '.ogg'), x.astype(np.float32), SR, format='OGG', subtype='VORBIS'); return x
