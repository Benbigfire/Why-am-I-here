import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from base import *
D = os.environ.get("SORTIE", "/tmp/parodies") + "/"; os.makedirs(D, exist_ok=True)
Q = float(os.environ.get("Q", "1")); N = int(os.environ.get("N", "40"))
import math, random
S = neuf(); fond((.02, .02, .03), .6)
W = H = int(1000 * Q)
d = charge('mage', 'attaque', cache=('arme', 'bras_g', 'bras_d'), pose={'tete': (4, 0, 0)})
camera((0, -5, 1.08), (0, 0, 1.12), 150)
lampe((-.6, -3, 3.4), (0, 0, 1.3), 60, .6, '#ffe2c4'); lampe((1.6, -2.5, .6), (0, 0, 1.2), 12, .6, '#b9a2ff')
random.seed(11); jaune = mat('#ffe39a', .4, 6.)
for cote, u0, v0 in ((-1, .365, .53), (1, .635, .53)):   # l'eclair sort de l'oeil et file vers le bord
    for bras, (u1, v1, r) in enumerate(((.5 + cote * .56, .36 if cote < 0 else .72, .013), (.5 + cote * .36, .66 if cote < 0 else .45, .006))):
        n = 9 if bras == 0 else 5; pt = [loin(u0 + (u1 - u0) * t + (random.uniform(-.012, .012) if 0 < k < n else 0), v0 + (v1 - v0) * t + ((-1) ** k * random.uniform(.012, .035) if 0 < k < n else 0), 3.6, 1, 1) for k, t in ((k, k / n) for k in range(n + 1))]
        cu = tube(pt, r, jaune); cu.data.splines[0].order_u = 2
rend(D + 'mage_nu.png', W, H, N)
import numpy as np
from PIL import Image, ImageDraw, ImageFont
from scipy.ndimage import gaussian_filter
a = np.asarray(Image.open(D + 'mage_nu.png').convert('RGB')).astype('f4') / 255; vif = np.clip(a - .72, 0, 1) * (a.min(-1, keepdims=True) > .5)
y, x = np.mgrid[:H, :W]; a *= np.clip(1.15 - 1.1 * np.hypot(x / W - .5, y / H - .52) ** 1.3, .2, 1)[..., None]
for s, k in ((.006, 1.6), (.022, 2.2), (.06, 2.)): a = a + k * np.stack([gaussian_filter(vif[..., i], W * s) for i in range(3)], -1) * [1, .85, .5]
im = Image.fromarray((np.clip(a, 0, 1) * 255).astype('u1')); P = '/usr/share/fonts/opentype/inter/'; f = lambda t, n='Inter-ExtraBold.otf': ImageFont.truetype(P + n, int(t * W))
d2 = ImageDraw.Draw(im); T = dict(fill='#fbfaf5', stroke_fill='#08070c', stroke_width=max(1, W // 160))
d2.text((W * .04, W * .10), 'COFFRE', font=f(.098), anchor='lm', **T); d2.text((W * .47, W * .10), 'OU', font=f(.098), anchor='lm', **T); d2.text((W * .5, W * .915), 'TRANCHE.', font=f(.115), anchor='mm', **T)
px = W * .645
for c in 'piège !':   # ajoute a la main, de travers
    g = Image.new('RGBA', (W, W), (0, 0, 0, 0)); ImageDraw.Draw(g).text((px, W * (.105 + random.uniform(-.008, .008))), c, font=f(.105, 'Inter-MediumItalic.otf'), anchor='ls' if False else 'lm', **T); g = g.rotate(random.uniform(-9, 9), Image.BICUBIC, center=(px, W * .1)); im.paste(g, (0, 0), g); px += d2.textlength(c, font=f(.105, 'Inter-MediumItalic.otf')) * .95
im.save(D + 'mage.png')
