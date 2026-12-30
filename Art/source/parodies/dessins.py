"""Les images dessinees : etiquettes du plateau et foret derriere la vitre."""
from PIL import Image, ImageDraw, ImageFont, ImageFilter
import random, sys
D = sys.argv[1]; P = '/usr/share/fonts/opentype/inter/'
def F(t, n='InterDisplay-BlackItalic.otf'):
    try: return ImageFont.truetype(P + n, t)
    except OSError: return ImageFont.truetype(P + 'Inter-BlackItalic.otf', t)
def mot(im, t, xy, taille, coul, rot=0, bord=None, e=0):
    c = Image.new('RGBA', im.size, (0, 0, 0, 0)); ImageDraw.Draw(c).text(xy, t, font=F(taille), fill=coul, anchor='mm', stroke_width=e, stroke_fill=bord); im.paste(Image.alpha_composite(im.convert('RGBA'), c.rotate(rot, Image.BICUBIC, center=xy)).convert('RGB'))
def crane(d, x, y, r, b, n):
    d.ellipse((x - r, y - r, x + r, y + r * .75), fill=b); d.rounded_rectangle((x - r * .55, y + r * .3, x + r * .55, y + r * 1.1), r * .2, fill=b)
    for s in (-1, 1): d.ellipse((x + s * r * .42 - r * .27, y - r * .25, x + s * r * .42 + r * .27, y + r * .33), fill=n)
    for k in (-.25, 0, .25): d.line((x + k * r, y + r * .75, x + k * r, y + r * 1.1), fill=n, width=max(2, int(r * .08)))
# gobelet : l'image fait la moitie avant du verre
im = Image.new('RGB', (900, 1200), '#c01c4c'); d = ImageDraw.Draw(im)
crane(d, 250, 230, 125, '#fff4e6', '#c01c4c'); mot(im, 'GOBELIN', (440, 600), 190, '#ffffff', 58); mot(im, 'cola', (480, 1010), 260, '#ffffff', 6); im.save(D + '/cola.png')
im = Image.new('RGB', (1000, 1000), '#fbf8f0'); d = ImageDraw.Draw(im)   # burger
d.arc((60, 90, 940, 910), 60, 330, fill='#1f55a8', width=70); d.pieslice((190, 170, 810, 700), 180, 360, fill='#f3a126'); d.pieslice((190, 420, 810, 860), 0, 180, fill='#f3a126')
d.rectangle((150, 425, 850, 645), fill='#fbf8f0'); mot(im, 'OGRE', (500, 465), 215, '#df3a1e', 6); mot(im, 'Burger', (520, 635), 170, '#df3a1e', 6); im.save(D + '/burger.png')
im = Image.new('RGB', (800, 560), '#f08a54'); d = ImageDraw.Draw(im); d.ellipse((230, 60, 570, 400), fill='#f7b23c'); d.arc((130, 30, 670, 530), 100, 260, fill='#6a2f9a', width=26)
mot(im, 'PIEUVRE', (400, 215), 135, '#8c1c50', 4); mot(im, 'en filet', (400, 350), 105, '#8c1c50', 4); im.save(D + '/filet.png')
im = Image.new('RGB', (800, 800), '#f7f3e8'); d = ImageDraw.Draw(im); mot(im, 'Eau', (400, 210), 230, '#2558b8', 4); d.ellipse((270, 335, 540, 385), fill='#5cc94a'); mot(im, "d'égout", (400, 510), 185, '#2558b8', 4); im.save(D + '/eau.png')
im = Image.new('RGB', (1000, 620), '#d3286e'); mot(im, 'Doigts de', (500, 150), 140, '#ffffff', 8); mot(im, 'squelette', (500, 290), 150, '#ffffff', 8); mot(im, 'FRITS', (520, 470), 210, '#f8c93e', 8); im.save(D + '/frites.png')
im = Image.new('RGB', (900, 260), '#f4f2ea'); d = ImageDraw.Draw(im); d.polygon([(60, 90), (700, 90), (700, 40), (860, 135), (700, 230), (700, 180), (60, 180)], fill='#17623e'); mot(im, 'MÂCHE-OS', (375, 135), 92, '#ffffff'); im.save(D + '/gomme.png')
im = Image.new('RGB', (400, 480), '#26272b'); d = ImageDraw.Draw(im); crane(d, 200, 130, 80, '#f6f2e8', '#26272b'); mot(im, 'WHY AM I', (200, 300), 74, '#ffffff'); mot(im, 'HERE', (200, 380), 96, '#ffffff'); im.save(D + '/ecusson.png')
random.seed(5); im = Image.new('RGB', (1200, 700), '#dfe8df'); d = ImageDraw.Draw(im)   # foret floue
for i in range(420):
    y = random.uniform(40, 700); x = random.uniform(-60, 1260); r = random.uniform(20, 75); d.ellipse((x - r, y - r, x + r, y + r), fill=random.choice(['#8fae7c', '#a9c08a', '#c9d6b8', '#6f8f66', '#d9dfc4', '#b8c9a4'] if y < 480 else ['#c8c596', '#d8d3a8', '#b9b783', '#e2dcb8']))
for i in range(16): x = random.uniform(0, 1200); d.line((x, 520, x + random.uniform(-50, 50), 0), fill='#7a7466', width=random.randint(8, 18))
im.filter(ImageFilter.GaussianBlur(9)).save(D + '/foret.png')
im = Image.new('RGB', (1600, 1000)); d = ImageDraw.Draw(im)   # ciel raye
for y in range(1000): t = y / 1000; d.line((0, y, 1600, y), fill=tuple(int(a + (b - a) * t) for a, b in zip((22, 88, 196), (120, 186, 236))))
c = Image.new('L', im.size, 0); q = ImageDraw.Draw(c)
for a, b, e in (((-50, 260), (760, 640), 46), ((180, 0), (720, 420), 34), ((0, 60), (560, 420), 18), ((960, 0), (1120, 620), 40), ((1330, 0), (1420, 700), 34), ((1440, 0), (1260, 560), 30), ((-50, 700), (620, 660), 60), ((-50, 520), (420, 760), 26)):
    for k in range(90): t = k / 89; x, y = a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t; r = e * random.uniform(.35, .62); q.ellipse((x - r, y - r, x + r, y + r), fill=random.randint(170, 245))
im.paste(Image.new('RGB', im.size, '#f4f8fc'), (0, 0), c.filter(ImageFilter.GaussianBlur(4))); im.save(D + '/ciel.png')
im = Image.new('RGB', (1400, 900)); d = ImageDraw.Draw(im)   # desert flou, derriere la trappe
for y in range(900): t = y / 900; a, b, k = ((150, 178, 205), (222, 214, 196), t / .5) if t < .5 else ((206, 160, 104), (150, 104, 62), (t - .5) / .5); d.line((0, y, 1400, y), fill=tuple(int(p + (q - p) * k) for p, q in zip(a, b)))
d.polygon([(0, 450), (0, 330), (160, 320), (210, 450)], fill='#b98a62'); d.polygon([(1100, 450), (1150, 300), (1400, 290), (1400, 450)], fill='#b98a62')
im.filter(ImageFilter.GaussianBlur(10)).save(D + '/desert.png')
