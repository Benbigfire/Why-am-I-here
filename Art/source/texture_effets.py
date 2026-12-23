# Texture repetable de pate a modeler malaxee pour les effets : Art/argile_fx_n.png (normale OpenGL) et Art/argile_fx_c.png.
# argile_fx_c : R = marbrure (melange de deux pates), G = creux (sombre au fond des plis), B = rugosite.
# Usage : blender -b --factory-startup -P Art/source/texture_effets.py
import os
import bpy
import numpy as np

N = 1024
R = np.random.default_rng(7)
ART = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
Y, X = np.mgrid[0:N, 0:N] / N


def bruit(f0, f1, pente=1.):
    """Bruit repetable entre deux frequences, ramene a moyenne 0 et ecart 1."""
    f = np.hypot(np.fft.fftfreq(N)[:, None] * N, np.fft.fftfreq(N)[None, :] * N)
    s = np.fft.fft2(R.standard_normal((N, N))) * np.where((f >= f0) & (f <= f1), 1 / np.maximum(f, 1) ** pente, 0)
    b = np.fft.ifft2(s).real
    return (b - b.mean()) / b.std()


def lisse(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


# relief : bosses, coups de pouce avec empreintes, plis, fissures, grain
h = .7 * bruit(2, 6) + .16 * bruit(8, 26)
trace = np.zeros((N, N))
for _ in range(26):
    cx, cy, a = R.random(), R.random(), R.random() * np.pi
    r = R.uniform(.055, .1)
    dx, dy = (X - cx + .5) % 1 - .5, (Y - cy + .5) % 1 - .5
    u, v = (dx * np.cos(a) + dy * np.sin(a)) / (r * 1.45), (-dx * np.sin(a) + dy * np.cos(a)) / r
    d = np.hypot(u, v)
    m = 1 - lisse(.55, 1, d)
    boucle = np.hypot(u * 1.1, v + .35 + .25 * u * u)
    h = h * (1 - .75 * m) - .75 * m + .3 * np.exp(-((d - 1.05) / .13) ** 2)  # creux, et bourrelet pousse autour
    trace = trace * (1 - m) + m * np.sin(boucle * r * 2 * np.pi * 105)
h += .17 * trace
q = bruit(3, 14, 1.3)
pli = np.exp(-(q / .05) ** 2) * lisse(-.3, .6, bruit(2, 6))
q = bruit(5, 40, 1.4)
fissure = np.exp(-(q / .035) ** 2) * lisse(.5, 1.1, bruit(2, 7))
trous = lisse(2.1, 2.9, bruit(40, 120, 0))
h += -.6 * pli - .75 * fissure - .35 * trous + .035 * bruit(90, 300, 0)

K = N / 512 * 2.6
gx = (np.roll(h, -1, 1) - np.roll(h, 1, 1)) * K
gy = (np.roll(h, -1, 0) - np.roll(h, 1, 0)) * K  # les lignes vont du bas vers le haut, comme V en OpenGL
n = np.dstack((-gx, -gy, np.ones_like(h)))
n /= np.linalg.norm(n, axis=2, keepdims=True)

# deux pates mal melangees : bandes etirees et tordues
w1, w2 = bruit(1, 4, 1.5), bruit(2, 9, 1.4)
bande = np.sin(2 * np.pi * (3 * X + 2 * Y) + 2.1 * w1 + 1. * w2)
marbre = np.clip(lisse(-1.1, .9, bande + .3 * bruit(6, 60, 1.)), 0, 1)
creux = np.clip(1 - .75 * pli - .85 * fissure - .5 * trous - .22 * lisse(.1, -1, trace) + .1 * np.clip(h, -1.5, 1), 0, 1)
rug = np.clip(.62 + .1 * bruit(4, 30) + .25 * (1 - creux) - .12 * (trace > .3), 0, 1)


def ecrire(nom, rvb):
    im = bpy.data.images.new(nom, N, N, alpha=False)
    im.colorspace_settings.name = 'Non-Color'
    im.pixels.foreach_set(np.dstack((rvb, np.ones((N, N)))).astype(np.float32).ravel())
    im.filepath_raw = os.path.join(ART, nom + '.png')
    im.file_format = 'PNG'
    im.save()


ecrire('argile_fx_n', n * .5 + .5)
ecrire('argile_fx_c', np.dstack((marbre, creux, rug)))
print('TEXTURE OK')
