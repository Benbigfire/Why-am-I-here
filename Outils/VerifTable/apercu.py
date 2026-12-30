"""Met en images les écrans écrits par verif.cpp : python3 apercu.py DOSSIER. Demande Pillow. La police du jeu (Roboto) est remplacée si elle manque."""
import glob, os, sys
from PIL import Image, ImageChops, ImageDraw, ImageFont
ICI = os.path.dirname(os.path.abspath(__file__)); RACINE = os.path.join(ICI, '..', '..')
POLICE = next((p for p in (os.path.join(RACINE, 'Content/Arc/Police/Titre.ttf'), '/usr/share/fonts/truetype/liberation/LiberationSans-Bold.ttf', '/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf') if os.path.exists(p)), None)
srgb = lambda v: int(255 * (12.92 * v if v <= .0031308 else 1.055 * min(v, 1) ** (1 / 2.4) - .055) + .5)
def police(px): return ImageFont.truetype(POLICE, max(8, round(px * .95))) if POLICE else ImageFont.load_default()
def image(im, nom, x, y, w, h, c):
    f = os.path.join(RACINE, 'Art/ath/T_Ath_%s.png' % nom)
    if not os.path.exists(f): return
    t = Image.open(f).convert('RGBA'); tw, th, P = t.width / 2, t.height / 2, 24
    px, py = P * w / (tw - 2 * P), P * h / (th - 2 * P); t = t.resize((max(1, round(w + 2 * px)), max(1, round(h + 2 * py))))
    t = ImageChops.multiply(t, Image.new('RGBA', t.size, tuple(srgb(v) for v in c[:3]) + (255,))); im.alpha_composite(t, (max(0, round(x - px)), max(0, round(y - py))))
def texte(im, s, x, y, px, c, align, large, bord=True):
    d = ImageDraw.Draw(im); f = police(px); w = d.textlength(s, font=f)
    if large and w > large: f = police(px * large / w); w = d.textlength(s, font=f)
    d.text((x - w * align, y), s, font=f, fill=tuple(srgb(v) for v in c[:3]), anchor='lm', stroke_width=max(1, round(px * .1)) if bord else 0, stroke_fill=(20, 14, 26))
def maille(im, pts, ox, oy, s):
    A = 2; xs = [ox + p[0] * s for p in pts]; ys = [oy - p[1] * s for p in pts]; x0, y0 = max(-4, int(min(xs)) - 2), max(-4, int(min(ys)) - 2); X1, Y1 = min(im.width + 4, max(xs)), min(im.height + 4, max(ys)); t = Image.new('RGBA', ((int(X1) - x0 + 4) * A, (int(Y1) - y0 + 4) * A)); d = ImageDraw.Draw(t)
    for i in range(0, len(pts), 3):
        q = [((xs[j] - x0) * A, (ys[j] - y0) * A) for j in range(i, i + 3)]; c = tuple(srgb(sum(pts[j][k] for j in range(i, i + 3)) / 3) for k in (2, 3, 4)); d.polygon(q, fill=c, outline=c)
    t = t.resize((t.width // A, t.height // A), Image.LANCZOS); im.alpha_composite(t.crop((max(0, -x0), max(0, -y0), t.width, t.height)), (max(0, x0), max(0, y0)))
for f in sorted(glob.glob(os.path.join(sys.argv[1], '*.txt'))):
    L = open(f, encoding='utf8').read().split('\n'); im = Image.new('RGBA', (int(float(L[0])), 1080)); i = 1
    while i < len(L) and L[i]:
        q = L[i].split('|', 10); i += 1; k = int(q[0]); x, y, w, h, r, g, b, a, al = map(float, q[1:10]); s = q[10]; c = (r, g, b, a)
        if k == 0: ImageDraw.Draw(im).rectangle((x, y, x + w, y + h), fill=tuple(srgb(v) for v in c[:3]) + (255,))
        elif k == 1: image(im, s, x, y, w, h, c)
        elif k == 2: texte(im, s, x, y, h, c, al, w)
        elif k == 3:
            tw = (78 if len(s) > 2 else 44) * h; image(im, 'touche_large' if len(s) > 2 else 'touche', x - tw / 2, y - 19 * h, tw, 38 * h, (1, 1, 1, 1)); texte(im, s, x, y, 24 * h, (.02, .015, .03), .5, tw * .8, False)
        else:
            e, n = map(int, L[i].split()); i += 1; P = [tuple(map(float, z.split())) for z in L[i:i + e + n]]; i += e + n; e and maille(im, P[:e], x, y, w); n and maille(im, P[e:], x, y, w)
    im.convert('RGB').save(f[:-4] + '.png'); print(f[:-4] + '.png')
