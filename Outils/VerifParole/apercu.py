"""Dessine la bulle d'un habitant, ou la touche « Parler », sur une image de ApercuOuest/vue.py. Mêmes mesures que ArcHUDParole.cpp.
python3 apercu.py vue.png sortie.png X Y habitant [manette|clavier] [« la phrase »]     X, Y : le héros, comme pour vue.py ; sans phrase : la touche
Police : ARC_POLICE=fichier.ttf (dans Unreal, c'est Roboto)."""
import sys, os, json, math, subprocess
from PIL import Image, ImageDraw, ImageFont
ICI = os.path.dirname(os.path.abspath(__file__)); ATH = os.path.join(ICI, '..', '..', 'Art', 'ath')
vue, sortie, hx, hy, qui = sys.argv[1:6]; hx, hy = float(hx), float(hy); PAD = (sys.argv[6:7] or ['manette'])[0] == 'manette'; phrase = ' '.join(sys.argv[7:])
J = json.loads(subprocess.run(['/tmp/verif_ouest', 'json', str(hx), str(hy), 'calme', '0'], capture_output=True, text=True).stdout)
_, _, wx, wy, _ = next(g for g in J['gens'] if g[0] == qui)
im = Image.open(vue).convert('RGBA'); CW, CH = im.size; U = CH / 1080; d = None
POL = os.environ.get('ARC_POLICE', '/usr/share/fonts/truetype/liberation/LiberationSans-Bold.ttf')
def ecran(x, y, z):
    e = J['oeil']; a = math.radians(J['angle']); dx, dy, dz = x - e[0], y - e[1], z - e[2]
    f = dx * math.cos(a) - dz * math.sin(a); h = dx * math.sin(a) + dz * math.cos(a); k = CW / 2 / math.tan(math.radians(27.5)) / f
    return CW / 2 + dy * k, CH / 2 - h * k
def piece(n, x, y, w, h):
    global im
    t = Image.open(f'{ATH}/T_Ath_{n}.png').convert('RGBA'); P = 24; tw, th = t.width / 2, t.height / 2; px, py = P * w / (tw - 2 * P), P * h / (th - 2 * P)
    t = t.resize((max(1, round(w + 2 * px)), max(1, round(h + 2 * py))), Image.LANCZOS); c = Image.new('RGBA', im.size); c.paste(t, (round(x - px), round(y - py))); im = Image.alpha_composite(im, c)
def dit(s, x, cy, px, coul, al=0., bord=False):
    f = ImageFont.truetype(POL, max(6, round(px * .92))); D = ImageDraw.Draw(im); w = D.textlength(s, font=f)
    D.text((x - w * al, cy), s, font=f, fill=coul, anchor='lm', stroke_width=max(1, round(px * .1)) if bord else 0, stroke_fill='#0a0610')
def touche(cx, cy, e=1.):
    w, h = (44 if PAD else 78) * e * U, 38 * e * U; piece('touche' if PAD else 'touche_large', cx - w / 2, cy - h / 2, w, h); dit('A' if PAD else 'Espace', cx, cy, (24 if PAD else 19) * e * U, NUIT, .5)
OS, NUIT = '#F3E8CF', '#2B2338'; NOM = {'barman': 'Le barman', 'sherif': 'Le shérif', 'mineur': 'Le mineur'}.get(qui, qui)
tx, ty = ecran(wx, wy, 225)
if not phrase:
    kw, gap, tw = (44 if PAD else 78) * U, 10 * U, 78 * U; x, y = tx - (kw + gap + tw) / 2, ty - 14 * U
    dit(NOM, tx, y - 38 * U, 26 * U, OS, .5, True); touche(x + kw / 2, y); dit('Parler', x + kw + gap, y, 25 * U, OS, 0, True)
else:
    px, pad, tail = 28 * U, 26 * U, 30 * U; pas = px * 1.25; f = ImageFont.truetype(POL, round(px * .92)); L = []; mes = ImageDraw.Draw(im).textlength
    for m in phrase.split(' '):
        if L and mes(L[-1] + ' ' + m, font=f) <= 470 * U: L[-1] += ' ' + m
        else: L.append(m)
    w = max(max(mes(l, font=f) for l in L), 230 * U) + 2 * pad; h = len(L) * pas + 2 * pad + 12 * U
    pied, tete, cote = ecran(hx, hy, 0), ecran(hx, hy, 210), ecran(hx, hy + 60, 0); demi = abs(cote[0] - pied[0])
    x = min(max(tx - w / 2, 24 * U), CW - w - 24 * U); haut = max(90 * U, ty - tail - h)
    sol = ecran(wx - 40, wy, 0)[1]
    sous = pied[1] < sol - 20 * U and pied[0] + demi > x and pied[0] - demi < x + w and pied[1] > haut and tete[1] < ty
    y = sol + tail if sous else haut
    tip = min(max(tx, x + 60 * U), x + w - 60 * U); bord = y + 6 * U if sous else y + h - 6 * U
    piece('losange', tip - tail, bord - tail, 2 * tail, 2 * tail); piece('fiche_bord', x, y, w, h)
    for i, l in enumerate(L): dit(l, x + pad, y + pad + 8 * U + (i + .5) * pas, px, NUIT)
    nw = min(w - 40 * U, len(NOM) * 13 * U + 44 * U); piece('plaque', x + 18 * U, y - 20 * U, nw, 40 * U); dit(NOM, x + 18 * U + nw / 2, y, 23 * U, OS, .5)
    touche(x + w - (26 if PAD else 44) * U, y + h - 2 * U, .85)
im.convert('RGB').save(sortie)
