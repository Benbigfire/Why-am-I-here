"""Quatre moments de la casse, avec les vrais modèles et le vrai mouvement du jeu (./verif json).
   python3 film.py verif sortie.png          une ligne par objet : caisse, puis urne"""
import sys, os, json, subprocess, tempfile
ICI = os.path.dirname(os.path.abspath(__file__)); ART = os.path.join(ICI, '..', '..', 'Art'); sys.path.insert(0, os.path.join(ART, 'source'))
from chars import *
import casse as K
from PIL import Image, ImageDraw, ImageFont
exe, out = os.path.abspath(sys.argv[1]), sys.argv[2]; TMP = tempfile.mkdtemp(); L, H = 640, 480
HX, HY = 40., -190.   # le héros, dans le repère du jeu (X vers le haut de l'écran, Y vers la droite)
P = lambda x, y, z: (y / 100, x / 100, z / 100)
def scene(kind, nom, bout, heros, t, fichier):
    reset(); box((0, 0, -.1), (14, 14, .2), mat('#3c4448', .9), bevel=0); box((0, 1.7, 2), (14, .3, 4), mat('#394046', .95), bevel=0)
    for i in range(9): box((-5.2 + i * 1.3, .4, .0), (.02, 2.4, .012), mat('#23282b', .9), bevel=0)
    F = json.loads(subprocess.check_output([exe, 'json', str(kind), str(HX), str(HY), '130', '2'])); f = F[max(0, round(t * 30))]
    yaw = math.degrees(math.atan2(-HY, HX)); heros(P(HX, HY, 0), 78, 1.18)
    if t < 0: r = K.TOUT[nom][0](); r.root.scale = (1.25,) * 3
    else:
        for x, y, z, a, s in f['m']:
            if s > 0: r = K.TOUT[bout][0](); r.root.location = P(x, y, z); r.root.rotation_euler = (math.radians(a if z > 4.5 else 0), 0, -math.radians(a)); r.root.scale = (s,) * 3
        for i, (x, y, z, a, s) in enumerate(f['p']):
            if s > 0: r = K.TOUT['piece_or'][0](); r.root.location = P(x, y, z); r.root.rotation_euler = (math.radians(a if z > 6 else 0), 0, i * 77.); r.root.scale = (1.15 * s,) * 3
    area((-4, -4, 5), (0, 0, 0), '#ffc890', 420, 3); area((4, -2, 5), (0, 0, 0), '#9cc4ff', 240, 4); camera((-.8, -6.6, 4.6), (-.85, .1, .75), fov=34); render(fichier, L, H, 24, ambs=.35, expo=.2)
if len(sys.argv) > 3:  # une seule ligne, dans un autre processus
    k = int(sys.argv[3]); a = [(0, 'casse_caisse', 'casse_bois', guerrier), (3, 'casse_urne', 'casse_tesson', mage)][k]
    for i, t in enumerate((-1, .13, .5, .73)): scene(*a, t, '%s_%d_%d.png' % (out, k, i))
    sys.exit()
[p.wait() for p in [subprocess.Popen([sys.executable, __file__, exe, TMP + '/i', str(k)], stdout=subprocess.DEVNULL) for k in (0, 1)]]
G = Image.new('RGB', (L * 4, H * 2))
for k in (0, 1):
    for i in range(4): G.paste(Image.open('%s/i_%d_%d.png' % (TMP, k, i)), (L * i, H * k))
G.save(out)
