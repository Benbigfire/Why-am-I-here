"""Filme deux manches vues de dessus, caméra sur le héros, l'ancien comportement à gauche et le nouveau à droite.
python3 film.py vieux.json neuf.json sortie.mp4 [debut] [duree]   (fichiers de ./verif film)"""
import json, math, subprocess, sys
from PIL import Image, ImageDraw, ImageFont
A, B, OUT = sys.argv[1:4]; T0 = float(sys.argv[4]) if len(sys.argv) > 4 else 0; DUR = float(sys.argv[5]) if len(sys.argv) > 5 else 30
P, H, TOP = 720, 860, 80
COUL = [(122, 178, 72), (228, 218, 190), (120, 142, 170), (255, 138, 48), (176, 120, 78)]
try: F = ImageFont.truetype('DejaVuSans-Bold.ttf', 30); f = ImageFont.truetype('DejaVuSans.ttf', 21); G = ImageFont.truetype('DejaVuSans-Bold.ttf', 34)
except OSError: F = f = G = ImageFont.load_default()
class Vue:
    def __init__(s, js):
        s.J = json.load(open(js)); s.k = P / 1900; s.L = int(2 * (s.J['hx'] + 1100) * s.k); s.avant = {}
        im = Image.new('RGB', (s.L, s.L), (18, 17, 22)); d = ImageDraw.Draw(im); X, Y, c = s.J['hx'], s.J['hy'], s.J['cut']
        d.polygon([s.p(*q) for q in ((X, c-Y), (X, Y-c), (X-c, Y), (c-X, Y), (-X, Y-c), (-X, c-Y), (c-X, -Y), (X-c, -Y))], fill=(52, 48, 50), outline=(92, 84, 80), width=14)
        for x0, x1, y0, y1 in s.J['e']: a, b = s.p(x1, y0), s.p(x0, y1); d.rectangle((*a, *b), fill=(24, 74, 84))
        for x0, y0, x1, y1, t in s.J['w']: d.line((*s.p(x0, y0), *s.p(x1, y1)), fill=(122, 112, 104), width=max(4, int(2*t*s.k)))
        for x, y, q in s.J['p']: a = s.p(x, y); q *= s.k; d.ellipse((a[0]-q, a[1]-q, a[0]+q, a[1]+q), fill=(122, 112, 104))
        s.fond = im
    def p(s, x, y): return s.L / 2 + y * s.k, s.L / 2 - x * s.k
    def image(s, n):
        fr = s.J['f'][min(n, len(s.J['f']) - 1)]; h = s.p(*fr['h'])
        s.cam = h if not hasattr(s, 'cam') else tuple(a + (b - a) * .12 for a, b in zip(s.cam, h))
        ox, oy = int(s.cam[0] - P / 2), int(s.cam[1] - P / 2); im = s.fond.crop((ox, oy, ox + P, oy + P)); d = ImageDraw.Draw(im)
        for k, x, y, yaw, mood, arme in fr['m']:
            a = s.p(x, y); a = (a[0] - ox, a[1] - oy); r = (32, 34, 42, 30, 75)[k] * s.k * 1.1; c = COUL[k]
            if mood: c = tuple(v // 2 + 25 for v in c)
            d.ellipse((a[0]-r, a[1]-r, a[0]+r, a[1]+r), fill=c, outline=(230, 60, 50) if arme else (15, 14, 18), width=3 if arme else 2)
            d.line((*a, a[0] + math.sin(yaw) * r, a[1] - math.cos(yaw) * r), fill=(15, 14, 18), width=3)
            if mood: d.text((a[0], a[1] - r - 14), '?' if mood == 1 else 'caché', font=f, fill=(255, 230, 130), anchor='mm')
        a = (h[0] - ox, h[1] - oy); r = 34 * s.k * 1.2
        d.ellipse((a[0]-r, a[1]-r, a[0]+r, a[1]+r), fill=(70, 170, 255), outline=(255, 255, 255), width=3)
        return im
V = [Vue(A), Vue(B)]
ff = subprocess.Popen(['ffmpeg', '-y', '-loglevel', 'error', '-f', 'rawvideo', '-pix_fmt', 'rgb24', '-s', f'{2*P}x{H}', '-r', '30', '-i', '-', '-c:v', 'libx264', '-pix_fmt', 'yuv420p', '-crf', '22', '-movflags', '+faststart', OUT], stdin=subprocess.PIPE)
base = Image.new('RGB', (2 * P, H), (18, 17, 22)); d = ImageDraw.Draw(base)
d.text((P/2, 40), 'Avant', font=G, fill=(235, 225, 205), anchor='mm'); d.text((P*1.5, 40), 'Maintenant', font=G, fill=(235, 225, 205), anchor='mm')
x = 40
for n, c in [('Héros', (70, 170, 255)), ('Gobelin', COUL[0]), ('Archer', COUL[1]), ('Armure', COUL[2]), ('Follet', COUL[3]), ('Ogre', COUL[4])]:
    d.ellipse((x, H-42, x+22, H-20), fill=c); d.text((x+30, H-31), n, font=f, fill=(220, 212, 198), anchor='lm'); x += 60 + int(d.textlength(n, font=f))
d.text((x + 10, H-31), 'Contour rouge : il attaque   ·   ? : il ne vous a pas encore vu', font=f, fill=(220, 212, 198), anchor='lm')
for n in range(int(T0 * 30), int((T0 + DUR) * 30)):
    base.paste(V[0].image(n), (0, TOP)); base.paste(V[1].image(n), (P, TOP)); ff.stdin.write(base.tobytes())
ff.stdin.close(); sys.exit(ff.wait())
