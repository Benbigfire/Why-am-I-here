"""Aperçus hors d'Unreal : de vraies captures du jeu, avec les nouvelles pièces de l'ATH dessinées par-dessus aux places du code.
   python3 images.py <Roboto-Bold.ttf> <dossier des captures> <dossier de sortie>"""
import sys, math, os
import numpy as np
from PIL import Image, ImageDraw, ImageFont
ROB, CAP, OUT = sys.argv[1:4]
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
srgb = lambda c: tuple(int(round(255 * (12.92 * v if v <= .0031308 else 1.055 * v ** (1 / 2.4) - .055))) for v in c)

class Ecran:
    def __init__(s, nom, k=2, fond=None):
        im = fond or Image.open(f'{CAP}/{nom}').convert('RGBA')
        s.k = k; s.im = im.resize((im.width * k, im.height * k), Image.LANCZOS); s.W, s.H = s.im.size; s.U = s.H / 1080
    def tile(s, im, x, y, w, h, c=(1, 1, 1), a=1.):
        im = im.convert('RGBA').resize((max(1, round(w)), max(1, round(h))), Image.LANCZOS)
        A = np.asarray(im).astype(float) / 255
        L = np.where(A[..., :3] <= .04045, A[..., :3] / 12.92, ((A[..., :3] + .055) / 1.055) ** 2.4) * np.array(c)
        L = np.clip(L, 0, 1); S = np.where(L <= .0031308, L * 12.92, 1.055 * L ** (1 / 2.4) - .055)
        im = Image.fromarray((np.dstack([S, A[..., 3:] * a]) * 255).round().astype('uint8'), 'RGBA')
        t = Image.new('RGBA', s.im.size); t.paste(im, (round(x), round(y))); s.im = Image.alpha_composite(s.im, t)
    def piece(s, n, x, y, w, h, c=(1, 1, 1), a=1.):
        im = Image.open(f'{ROOT}/Art/ath/T_Ath_{n}.png'); tw, th = im.width / 2, im.height / 2
        px, py = 24 * w / (tw - 48), 24 * h / (th - 48); s.tile(im, x - px, y - py, w + 2 * px, h + 2 * py, c, a)
    def icon(s, n, cx, cy, d): s.tile(Image.open(f'{ROOT}/Art/icones/sorts/T_Sort_{n}.png'), cx - d / 2, cy - d / 2, d, d)
    def font(s, px, menu=False): return ImageFont.truetype(f'{ROOT}/Content/Arc/Police/Menu.ttf' if menu else ROB, max(6, round(px)))
    def say(s, t, x, cy, px, c, al=0., out=False, menu=False, maxw=0, a=1.):
        f = s.font(px, menu); w = f.getlength(t)
        if maxw and w > maxw: f = s.font(px * maxw / w, menu); w = f.getlength(t)
        l = Image.new('RGBA', s.im.size); o = round(px * .07) if out else 0
        ImageDraw.Draw(l).text((x - w * al, cy), t, font=f, fill=(*c, int(255 * a)), anchor='lm', stroke_width=o, stroke_fill=(20, 16, 24, int(255 * a)))
        s.im = Image.alpha_composite(s.im, l)
    def key(s, t, cx, cy):
        w = (78 if len(t) > 2 else 44) * s.U; h = 38 * s.U
        s.piece('touche_large' if len(t) > 2 else 'touche', cx - w / 2, cy - h / 2, w, h); s.say(t, cx, cy, 24 * s.U, NUIT, .5, maxw=w * .86)
    def poly(s, pts, c):
        l = Image.new('RGBA', (s.W, s.H)); ImageDraw.Draw(l).polygon(pts, fill=(*c, 255)); s.im = Image.alpha_composite(s.im, l)
    def save(s, n): s.im.convert('RGB').save(f'{OUT}/{n}', quality=92)

OS, NUIT, OR, DOUX = (0xF3, 0xE8, 0xCF), (0x2B, 0x23, 0x38), (0xFF, 0xC9, 0x4A), (0xE6, 0xDA, 0xC2)
lin = lambda c: tuple(((v / 255 + .055) / 1.055) ** 2.4 for v in c)

def combo(nom, sort, i, plaque):
    e = Ecran(nom); U = e.U; cx = e.W / 2 + (-221, -79, 71, 221)[i] * U; cy = e.H - 98 * U; r = 102 * U
    e.piece('voile', cx - r, cy - r, 2 * r, 2 * r, (1, .62, .1), .5); r = 89 * U
    e.piece('losange', cx - r, cy - r, 2 * r, 2 * r, (4.5, 3.3, 1.1)); r = 74 * U
    e.piece('losange', cx - r, cy - r, 2 * r, 2 * r, plaque); e.icon(sort, cx, cy, 100 * U); e.key('CQWE'[i], cx, cy + 72 * U)
    return e

def fleche(e, x, y, ang, foe=(.85, .2, .15)):
    U = e.U; d = (math.cos(ang), math.sin(ang)); n = (-d[1], d[0])
    def tete(g, c): e.poly([(x + d[0] * (50 + g * 1.6) * U, y + d[1] * (50 + g * 1.6) * U)] + [(x + d[0] * (24 - g) * U + k * n[0] * (19 + g) * U, y + d[1] * (24 - g) * U + k * n[1] * (19 + g) * U) for k in (1, -1)], c)
    tete(4, NUIT); tete(0, srgb(foe)); r = 33 * U; e.piece('bille', x - r, y - r, 2 * r, 2 * r, lin(NUIT)); r = 30 * U; e.piece('bille', x - r, y - r, 2 * r, 2 * r, foe)
    w = 46 * U; h = w * 70 / 92; e.piece('gobelin', x - w / 2, y - h / 2, w, h)

def conseil(e, cap, t):
    U = e.U; px = 26 * U; tw = e.font(px).getlength(t); kw = 92 * U; w = tw + kw + 54 * U; x = (e.W - w) / 2; y = e.H - 194 * U - 40 * U
    e.piece('plaque', x, y - 28 * U, w, 56 * U, a=.92); e.key(cap, x + 22 * U + kw / 2, y); e.say(t, x + 30 * U + kw, y, px, OS, out=True)

if __name__ == '__main__':
    e = combo('train_combat.png', 'chaine', 1, (.4, .36, .06)); e.save('1-sort-qui-fait-combo.jpg')
    U = e.U
    b = Ecran('camera_large.png'); fleche(b, b.W - 70 * b.U, 640 * b.U, .15); fleche(b, 70 * b.U, 500 * b.U, math.pi + .1); b.save('2-derniers-ennemis.jpg')
    c = Ecran('camera_large.png'); conseil(c, 'Espace', 'Roule juste avant le coup : il passe à travers'); c.save('3-un-conseil-a-la-fois.jpg')
    o = Ecran('camera_large.png', 2); o.im = Image.alpha_composite(o.im, Image.new('RGBA', o.im.size, (3, 5, 7, 178))); U = o.U; W = 470 * U; X = (o.W - W) / 2; Y = 390 * U
    o.say('Confort', o.W / 2, 270 * U, 92 * U, OS, .5, True, True)
    L = [('Dégâts reçus', 'Un quart de moins'), ('Sorts automatiques', 'Oui'), ('Attaque', 'Maintenir'), ('Clavier', 'W A S D'), ('Vibration', '75 %'), ('Secousses', '100 %'), ('Effet soûl', 'Normal'), ('Éclairs', 'Normaux'), ('Petits textes', 'Normaux'), ('Couleurs', 'Habituelles'), ('Repères', 'Oui'), ('Retour', '')]
    for i, (a, v) in enumerate(L):
        on = i == 3; g = 7 * U if on else 0; h = 40 * U; cy = Y + h * .48
        o.tile(Image.open(f'{ROOT}/Art/menu/T_Menu_plaque_{int(on)}.png'), X - g, Y - g * .4, W + 2 * g, h + g * .8)
        if v: o.say(a, X + W * .13, cy, 27 * U, OS, 0, True, True, W * .42); o.say(v, X + W * .87, cy, 27 * U, OR, 1, True, True, W * .31)
        else: o.say(a, o.W / 2, cy, 30 * U, OS, .5, True, True)
        Y += 43 * U
    o.say("W A S D pour bouger. Sorts : Q, E et R. Relique : F.", X + 6 * U, Y + 14 * U, 23 * U, DOUX, menu=True, maxw=W); o.save('4-page-confort.jpg')
