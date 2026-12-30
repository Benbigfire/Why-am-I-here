"""logo.py : le logo fixe, a plat, comme les images du jeu : creme et rouge, gros trait noir, ombre en deux tons, le I est un os"""
import math, random
from PIL import Image, ImageDraw, ImageFont, ImageFilter, ImageChops
import numpy as np
from scipy import ndimage as nd
U = 3   # dessin trois fois plus grand, reduit a la fin
CREME, CREME2, ROUGE, ROUGE2, NOIR = '#fbeecb', '#e3bd86', '#ef4b34', '#b52a2c', '#17110f'

def lettre(c, corps, rot):
    f = ImageFont.truetype('titre.ttf', corps); b = f.getbbox(c); m = Image.new('L', (b[2] - b[0] + 200, b[3] - b[1] + 200)); ImageDraw.Draw(m).text((100 - b[0], 100 - b[1]), c, 255, f, stroke_width=round(corps * .012))
    return m.rotate(rot, Image.BICUBIC), b[1]

def os_(h):
    w = round(h * .62); m = Image.new('L', (w + 200, h + 200)); d = ImageDraw.Draw(m); r = h * .165; cx = 100 + w / 2
    for y in (100 + r, 100 + h - r):
        for s in (-1, 1): d.ellipse((cx + s * r * .8 - r, y - r, cx + s * r * .8 + r, y + r), fill=255)
    P = [(cx + s * (h * .115 + h * .035 * abs(2 * k / 20 - 1) ** 2), 100 + r + (h - 2 * r) * k / 20) for s in (-1, 1) for k in (range(21) if s < 0 else range(20, -1, -1))]; d.polygon(P, 255)
    return m.rotate(-7, Image.BICUBIC)

def lignes(L, seed=4):
    """L : [(mots, corps, couleur, y du haut de ligne, decalage x)] ; rend (masque creme, masque rouge)"""
    R = random.Random(seed); W, H = 6000, 5200; A = {'c': np.zeros((H, W), 'f4'), 'r': np.zeros((H, W), 'f4')}
    for mots, corps, k, y, dx in L:
        X = 0; P = []; f = ImageFont.truetype('titre.ttf', corps); cap = f.getbbox('H')
        for c in mots:
            if c == ' ': X += corps * .2; continue
            if c == '|': m = os_(round((cap[3] - cap[1]) * 1.04)); yy = cap[1] - corps * .015
            else: m, yy = lettre(c, round(corps * R.uniform(.98, 1.05)), R.uniform(-4, 4))
            P.append((m, X, yy + R.uniform(-.018, .018) * corps)); X += m.width - 200 + corps * .035
        x0 = (W - X) / 2 + dx
        for m, x, yy in P:
            a = np.asarray(m, 'f4') / 255; i, j = round(y + yy - 100), round(x0 + x - 100); s = A[k][i:i + a.shape[0], j:j + a.shape[1]]; np.maximum(s, a, out=s)
    return A

def hexa(c): return np.array([int(c[i:i + 2], 16) for i in (1, 3, 5)], 'f4') / 255

def peint(A, large, trait=.021, halo=.0):
    """large : largeur finale en pixels"""
    T = np.maximum(A['c'], A['r']); ys, xs = np.where(T > .5); m = 260; b = (max(0, ys.min() - m), ys.max() + m, max(0, xs.min() - m), xs.max() + m); A = {k: v[b[0]:b[1], b[2]:b[3]] for k, v in A.items()}; w = xs.max() - xs.min()
    q = lambda d, r: np.clip(r - d + .5, 0, 1)
    t = trait * w; out = np.zeros((*A['c'].shape, 4), 'f4')
    def pose(c, a): a = a[..., None]; o = out[..., 3:] ; n = a + o * (1 - a); out[..., :3] = np.where(n > 0, (hexa(c) * a + out[..., :3] * o * (1 - a)) / np.maximum(n, 1e-6), 0); out[..., 3:] = n
    ronds = {k: (nd.gaussian_filter(v, w * .0028) > .5) for k, v in A.items()}   # coins doux, comme de la pate
    tout = ronds['c'] | ronds['r']; d = nd.distance_transform_edt(~tout); ombre = nd.shift(q(d, t), (t * .95, t * .35), order=0); pose(NOIR, np.maximum(ombre, q(d, t)))
    for k, c1, c2 in (('c', CREME, CREME2), ('r', ROUGE, ROUGE2)):
        M = ronds[k]; f = nd.gaussian_filter(M.astype('f4'), 1.2); s = nd.gaussian_filter(np.roll(M, (-round(w * .0115), -round(w * .007)), (0, 1)).astype('f4'), 1.2)
        pose(c2, f); pose(c1, f * s)
        di = nd.distance_transform_edt(M); h = (di > w * .0065) & (di < w * .0105) & ~np.roll(di > w * .0065, (round(w * .0045), round(w * .0045)), (0, 1)); h = nd.binary_opening(h, iterations=3); pose('#ffffff' if k == 'c' else '#ff9a7c', nd.gaussian_filter(h.astype('f4'), 1.5) * .9)
    im = Image.fromarray((np.clip(out, 0, 1) * 255).astype('u1'), 'RGBA'); im = im.crop(im.getbbox()); return im.resize((large, round(im.height * large / im.width)), Image.LANCZOS)

if __name__ == '__main__':
    C = 1000
    peint(lignes([('Why', C, 'c', 300, -60), ('Am |', round(C * .82), 'c', 1010, 40), ('Here?', C, 'r', 1590, 0)]), 1280).save('logo_haut.png')
    peint(lignes([('Why Am |', C, 'c', 300, 0), ('Here?', round(C * 1.35), 'r', 930, 0)]), 1280).save('logo_large.png')
    for n in ('haut', 'large'):
        i = Image.open(f'logo_{n}.png'); print(n, i.size); f = Image.new('RGBA', (i.width + 80, i.height + 80), '#c4703c'); f.alpha_composite(i, (40, 40)); f.convert('RGB').save(f'essai/logo_{n}.png')
