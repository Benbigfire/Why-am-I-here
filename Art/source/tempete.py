"""L'image des nuages de sable : Art/tempete/T_Sable.png, qui se répète dans les deux sens.
R : volutes rondes ; G : filets de vent, allongés ; B : grandes masses douces. Demande numpy et pillow. python3 tempete.py"""
import os
import numpy as np
from PIL import Image
N = 512; ICI = os.path.dirname(os.path.abspath(__file__)); r = np.random.default_rng(12)
y, x = np.mgrid[:N, :N] / N


def boules(n, graine):
    """distance au plus proche de n points, sur un carré qui se répète : 1 au cœur d'une boule, 0 entre deux"""
    p = np.random.default_rng(graine).random((n * n, 2)); g = np.stack(np.meshgrid(np.arange(n), np.arange(n)), -1).reshape(-1, 2); p = (g + p * .9) / n; d = np.full((N, N), 9.)
    for a, b in p: u = np.abs(x - a); v = np.abs(y - b); d = np.minimum(d, np.minimum(u, 1 - u) ** 2 + np.minimum(v, 1 - v) ** 2)
    return 1 - np.clip(np.sqrt(d) * n / 1.1, 0, 1)


def lisse(bruit, sx, sy):
    f = np.fft.fft2(bruit); u = np.fft.fftfreq(N)[None]; v = np.fft.fftfreq(N)[:, None]; return np.fft.ifft2(f * np.exp(-2 * np.pi ** 2 * ((u * sx) ** 2 + (v * sy) ** 2))).real


def etale(a, bas=1, haut=99): p, q = np.percentile(a, (bas, haut)); return np.clip((a - p) / (q - p), 0, 1)


masses = etale(lisse(r.normal(size=(N, N)), 45, 38))
volutes = etale(.55 * boules(4, 1) + .3 * boules(8, 2) + .15 * boules(16, 3) + .45 * masses)
f = etale(lisse(r.normal(size=(N, N)), 42, 3.4)); groupe = etale(lisse(r.normal(size=(N, N)), 60, 22))
filets = np.clip((f * .6 + groupe * .6 - .74) / .3, 0, 1)
os.makedirs(os.path.join(ICI, '..', 'tempete'), exist_ok=True)
Image.fromarray((np.stack([volutes, filets, masses], -1) * 255 + .5).astype('u1')).save(os.path.join(ICI, '..', 'tempete', 'T_Sable.png'), optimize=True)
