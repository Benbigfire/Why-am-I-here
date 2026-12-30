"""Dessine le téléphone comme le jeu, sans Unreal, en 1280 x 800 : python3 apercu.py sortie.png [manette|clavier] [distance défilée] [fond.png] [degré du noir, 0 à 5]
Il faut /tmp/verif_tel (voir verif.cpp). Police : ARC_POLICE=fichier.ttf (dans Unreal, c'est Roboto Bold)."""
import os, subprocess, sys
from PIL import Image, ImageDraw, ImageFont
R = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'); sortie, mode, loin, *fond = (sys.argv[1:] + ['manette', '0'][len(sys.argv) - 2:])[:5]; noir = fond[1:]
POL = os.environ.get('ARC_POLICE', '/usr/share/fonts/truetype/liberation/LiberationSans-Bold.ttf'); W, H = 1280, 800; K = H / 1080
im = Image.open(fond[0]).convert('RGBA').resize((W, H)) if fond else Image.new('RGBA', (W, H), '#8a5a3c')
def carre(x, y, w, h, c):
    global im
    q = Image.new('RGBA', im.size); ImageDraw.Draw(q).rectangle((round(x), round(y), round(x + w) - 1, round(y + h) - 1), fill=c); im = Image.alpha_composite(im, q)
def image(f, x, y, w, h, v0=0, v1=1):
    global im
    t = Image.open(f).convert('RGBA'); t = t.crop((0, round(v0 * t.height), t.width, max(round(v0 * t.height) + 1, round(v1 * t.height)))).resize((max(1, round(w)), max(1, round(h))), Image.BILINEAR); q = Image.new('RGBA', im.size); q.paste(t, (round(x), round(y))); im = Image.alpha_composite(im, q)
def dit(s, x, y, px, c, al, bord): f = ImageFont.truetype(POL, round(px * .96)); d = ImageDraw.Draw(im); d.text((x - d.textlength(s, font=f) * al, y), s, font=f, fill=c, anchor='lm', stroke_width=max(1, round(px * .1)) if bord else 0, stroke_fill='#0a0610')
for l in subprocess.run(['/tmp/verif_tel', 'dessin', R + '/Content/Arc/Textes/telephone.txt', mode, loin, *noir], capture_output=True, text=True).stdout.splitlines():
    q, x, y, w, h, r, g, b, a, v0, v1, al, bord, s = l.split('\t'); x, y, w, h = (float(v) * K for v in (x, y, w, h)); c = tuple(round(float(v) * 255) for v in (r, g, b, a))
    if q == '0': carre(x, y, w, h, c)
    elif q == '1': image(f'{R}/Content/Arc/Telephone/{s}', x, y, w, h, float(v0), float(v1))
    elif q == '2': dit(s, x, y, h, c, float(al), bord == '1')
    else: lw = (44 if len(s) < 3 else 78) * K; image(f'{R}/Art/ath/T_Ath_touche{"_large" if len(s) > 2 else ""}.png', x - lw * .78, y - 38 * K * .78, lw * 1.56, 38 * K * 1.56); dit(s, x, y, 21 * K, '#2b2338', .5, False)
im.convert('RGB').save(sortie)
