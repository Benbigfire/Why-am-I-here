"""L'arrière-plan du train : six images qui se répètent, à superposer. Usage : python3 fond.py dossier [largeur] [qualité] [couche…]
Chaque couche est une bande de désert faite avec nos modèles, vue presque de face, dont la fin rejoint le début : tout ce qui dépasse d'un côté est aussi posé de l'autre.
Mesures en mètres du jeu, les mêmes que ArcTrain::Fonds (ArcTrainCore.h) : largeur avant répétition, haut et bas de l'image par rapport au plancher du train."""
import sys, os, math, random
ICI = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, ICI)
from lib import *; import numpy as np; from PIL import Image
sin, cos, pi = math.sin, math.cos, math.pi
# les nuages sont posés dans le jeu presque deux fois plus loin et plus grands (1160 m) : ainsi rien du décor ne passe derrière eux
COUCHES = {'nuages': (620., 50., -27.5), 'loin': (620., 9., -41.), 'lointain': (480., 30., -30.), 'mesas': (480., 5., -43.), 'vallee': (360., 6., -38.), 'pres': (230., 5., -42.)}
PENCHE = {'lointain': math.radians(20)}  # la plaine lointaine se voit de plus haut : on y lit la profondeur

def terre(m, P, y0, y1, nx, ny, z, teinte):
    """un sol de P m de long qui se répète ; z(x, y) et teinte(x, y, z) sont périodiques en x"""
    n = round(nx / 1.24); k = math.ceil(.12 * n); nx = n + 2 * k; X = [(i - k) * P / n for i in range(nx + 1)]; Y = [y0 + (y1 - y0) * (j / ny) ** 1.25 for j in range(ny + 1)]; V = [(x, y0 - .05, -60.) for x in X]; C = [teinte(x, y0, -30.) for x in X]
    for y in Y:
        for x in X: h = z(x, y); V.append((x, y, h)); C.append(teinte(x, y, h))
    N = nx + 1; F = [(j * N + i, j * N + i + 1, j * N + N + i + 1, j * N + N + i) for j in range(ny + 1) for i in range(nx)]
    me = D.meshes.new('terre'); me.from_pydata(V, [], F); me.update(); o = D.objects.new('terre', me); bpy.context.collection.objects.link(o); at = me.color_attributes.new('Color', 'FLOAT_COLOR', 'POINT'); at.data.foreach_set('color', np.array([(*c, 1.) for c in C], 'f').ravel()); me.materials.append(m)
    for p in me.polygons: p.use_smooth = True
MOD = {}
def modele(m, n):
    if n in MOD: return MOD[n]
    f = next(p for p in (os.path.join(ICI, '..', d, n + '.glb') for d in ('decor', 'monstres')) if os.path.exists(p)); av = set(D.objects); bpy.ops.import_scene.gltf(filepath=f); bpy.context.view_layer.update(); L = []
    for o in set(D.objects) - av:
        if o.type == 'MESH': o.data.materials.clear(); o.data.materials.append(m); L.append((o.data, o.matrix_world.copy()))
    for o in set(D.objects) - av: D.objects.remove(o)
    MOD[n] = L; return L
def pose(m, P, n, x, y, z, s=1.3, yaw=0., marge=22.):
    x %= P
    for d in (-P, 0, P):
        if -marge < x + d < P + marge:
            M = Matrix.Translation((x + d, y, z)) @ Matrix.Rotation(math.radians(yaw), 4, 'Z') @ Matrix.Scale(s, 4)
            for me, w in modele(m, n): o = D.objects.new(n, me); o.matrix_world = M @ w; bpy.context.collection.objects.link(o)
def onde(seed, k0, k1, P, pente=1.):
    """du bruit doux qui se répète tous les P m"""
    q = random.Random(seed); T = [(k, q.uniform(0, 2 * pi), q.uniform(0, 2 * pi), q.uniform(.02, .09), 1 / k ** pente) for k in range(k0, k1)]; tot = sum(t[4] for t in T) * .5
    return lambda x, y: sum(a * cos(2 * pi * k * x / P + f + 1.6 * sin(y * w + g)) for k, f, g, w, a in T) / tot
def mix(a, b, t): t = max(0., min(1., t)); return [a[k] * (1 - t) + b[k] * t for k in range(3)]
def lisse(a, b, x): t = max(0., min(1., (x - a) / (b - a))); return t * t * (3 - 2 * t)
BANDES = [lin(c) for c in ('#a8633f', '#8e4d33', '#b87a50', '#7a3d30', '#a35a36', '#c08a5c', '#6d3a30', '#96543a')]

def boules(q, x, y, h, l, haut, n, mat, P, plat=.35, seg=20):
    """un tas de boules de pâte à la base plate, large de l et haut de haut : nuage, buisson ou fumée"""
    T = [(q.uniform(-.5, .5), q.uniform(-.3, .3), q.random()) for _ in range(n)]
    for d in (-P, 0, P):
        if not -.15 * P < x + d < 1.15 * P: continue
        for u, v, w in T: k = 1 - (2 * abs(u)) ** 1.6; g = haut * (.28 + .3 * k); sph((x + d + u * l, y + v * l * .3, h + g * .8 + haut * .62 * k * w), (g * 1.25, g, g), mat, None, seg=seg, wob=.05)
        if plat: sph((x + d, y, h + haut * .12), (l * .58, l * .2, haut * .14), mat, None, seg=seg + 8, wob=.03)
def nuages(m, P):
    q = random.Random(8) # de gros nuages crème au ventre plat, plus petits et plus bas vers l'horizon
    for u, h, l, t in ((.04, -1.6, 34, 5.5), (.13, 14, 58, 15), (.24, 3.2, 26, 5), (.33, 27, 50, 12), (.42, -2.2, 30, 4.6), (.5, 9, 52, 13), (.62, 1.4, 34, 6.5), (.69, 24, 44, 11), (.78, -1.8, 26, 4.4), (.85, 12, 60, 15), (.95, 31, 40, 9)):
        boules(q, u * P, 0, h, l, t, 15, NUAGE, P)
def loin(m, P):
    a, b, c = onde(3, 2, 8, P), onde(5, 7, 22, P, .9), onde(9, 20, 80, P, .7); bas, haut, clair = lin('#6d4f86'), lin('#8a6296'), lin('#d08f92')
    V = ((.16, 74, 12.5), (.52, 58, 9.), (.8, 84, 11.)) # trois grosses montagnes au sommet mou, larges, pas des pointes
    def gros(x): return max(H * (1 - lisse(.1, 1., min(abs(x - u * P + d) for d in (-P, 0, P)) / L)) for u, L, H in V)
    def z(x, y): e = gros(x + 5 * b(x, 2)); r = 1 - abs(b(x, y * .5)); return -30 + (13.5 + 3.4 * max(0, a(x, y * .4)) + e * (.86 + .14 * r) + .9 * r * r + .5 * c(x, y)) * lisse(0, 34, y)
    terre(m, P, 0, 42, 620, 34, z, lambda x, y, h: mix(mix(bas, haut, (h + 26) / 16), clair, .55 * lisse(-14, -5, h + 1.4 * c(x, y))))
    a2 = onde(14, 3, 12, P); terre(m, P, -40, -2, 420, 12, lambda x, y: -18.5 + 3.4 * max(0, a2(x, y)) * lisse(-40, -18, y), lambda x, y, h: mix(lin('#92607c'), lin('#b87a7c'), (h + 19) / 4))
def mesas(m, P):
    a, b = onde(21, 2, 9, P), onde(22, 8, 30, P, .7); q = random.Random(12); eau = lin('#e8c3b4'); lit = lambda x: -20 + 7 * sin(2 * pi * x / P + 1) + 5 * sin(6 * pi * x / P)
    g = onde(25, 1, 6, P)
    def table(x, y): e = lisse(.12, .42, g(x, 2) + .1 * b(x, 2) + .012 * (y - 34)) * lisse(13, 22, y) * 3; i = math.floor(e); return min(1., (i + lisse(.35, .8, e - i)) / 3) # de longues tables de roche au fond
    def z(x, y): return -16.5 + 1.1 * a(x, y) + .3 * b(x, y) + .07 * max(-20, y) - 1.4 * max(0, 1 - abs(y - lit(x)) / 7) + 9 * table(x, y)
    def t(x, y, h):
        d = abs(y - lit(x)); f = table(x, y)
        if .02 < f < .98: return mix(BANDES[int((h + 60) / 1.15 + .4 * a(x, y)) % 8], lin('#c0604a'), .55)
        return mix(eau, mix(lin('#c07448'), lin('#e09a5c'), .5 + .5 * b(x, y * 1.4)), lisse(2.6, 5.4, d))
    terre(m, P, -46, 40, 900, 80, z, t)
    for i in range(11): # des tables, seules ou par deux, avec de grands trous
        x = i * P / 11 + q.uniform(-10, 10); s = q.uniform(.5, .88); y = q.uniform(-4, 12); n = 'desert_butte_%d' % (q.choice((1, 2, 2, 3)))
        if i % 4 != 3: pose(m, P, n, x, y, z(x, y) - .6, s, q.uniform(0, 360), 40)
    pose(m, P, 'desert_arche', .4 * P, 0, z(.4 * P, 0), .62, 20)
    for i in range(46): x, y = q.uniform(0, P), q.uniform(-30, 4); abs(y - lit(x)) > 6 and pose(m, P, 'desert_cactus_%d' % (i % 3 + 1) if i % 3 else 'desert_rocher_3', x, y, z(x, y), q.uniform(.5, .8), q.uniform(0, 360))
def lointain(m, P):
    """tout ce qu'il y a entre le hameau et les montagnes : des tables de roche au fond, des buttes et des collines devant, une rivière à sec"""
    a, b, g, h2 = onde(61, 2, 9, P), onde(62, 9, 36, P, .7), onde(63, 5, 17, P, .5), onde(64, 6, 18, P, .6); q = random.Random(31)
    lit = lambda x: -14 + 9 * sin(2 * pi * x / P + 2) + 6 * sin(6 * pi * x / P)
    def table(x, y):
        e = lisse(-.06, .2, g(x, 2) + .12 * b(x, 2) + .014 * (y - 48)) * lisse(24, 34, y) * 3; i = math.floor(e); return min(1., (i + lisse(.35, .8, e - i)) / 3)
    def bas(x, y):
        e = lisse(.2, .46, h2(x, 5) + .1 * b(x, 3)) * lisse(-6, 3, y) * lisse(26, 16, y) * 2; i = math.floor(e); return min(1., (i + lisse(.35, .8, e - i)) / 2)
    crete = onde(65, 7, 24, P, .5)
    def z(x, y): return -10 + 1.6 * a(x, y) + .4 * b(x, y) + 2.2 * max(0, crete(x, y * 2.2)) * lisse(-4, 14, y) - 1.8 * max(0, 1 - abs(y - lit(x)) / 6) + 6.5 * table(x, y) + 4 * bas(x, y)
    def t(x, y, h):
        f, k = table(x, y), bas(x, y)
        if .02 < f < .98 or .02 < k < .98: return mix(BANDES[int((h + 60) / 1.2 + .4 * a(x, y)) % 8], lin('#c45f45'), .5)
        return mix(lin('#e2b795'), mix(lin('#bd6b3f'), lin('#e29a58'), .5 + .5 * b(x, y * 1.4)), lisse(2.2, 5., abs(y - lit(x))))
    terre(m, P, -62, 62, 900, 150, z, t)
    for i in range(26): # des buttes à toutes les profondeurs, plus grosses devant
        x, y = (i + q.uniform(-.35, .35)) * P / 26, q.uniform(-34, 22); s = q.uniform(.32, .6) * (1.15 - y / 90)
        if abs(y - lit(x)) > 7 and bas(x, y) < .02: pose(m, P, 'desert_butte_%d' % (i % 3 + 1), x, y, z(x, y) - .5, s, q.uniform(0, 360), 40)
    for i in range(64): # au loin, de petites aiguilles de roche et des bosquets : jamais de grand sable nu
        x, y = (i + q.uniform(-.45, .45)) * P / 64, q.uniform(8, 56)
        if table(x, y) < .02 and bas(x, y) < .02: pose(m, P, 'desert_butte_%d' % (i % 3 + 1), x, y, z(x, y) - .4, q.uniform(.2, .42), q.uniform(0, 360), 40)
    for i in range(150):
        x, y = q.uniform(0, P), q.uniform(14, 58)
        if table(x, y) < .02: pose(m, P, 'desert_cactus_%d' % (i % 3 + 1), x, y, z(x, y) - .1, q.uniform(.5, .8), q.uniform(0, 360))
    buissons(q, P, 90, 10, 56, z, .6, 1.3)
    for u, y, s in ((.17, -12, .8), (.63, 6, .6)): pose(m, P, 'desert_arche', u * P, y, z(u * P, y) - .3, s, 25 + 40 * u)
    for i in range(150):
        x, y = q.uniform(0, P), q.uniform(-52, 26)
        if abs(y - lit(x)) > 5: pose(m, P, 'desert_cactus_%d' % (i % 3 + 1) if i % 5 < 3 else 'desert_rocher_%d' % (i % 3 + 1), x, y, z(x, y) - .1, q.uniform(.55, .9), q.uniform(0, 360))
    buissons(q, P, 60, -52, 20, z, .5, 1.1)
def buissons(q, P, n, y0, y1, Z, t0, t1):
    for _ in range(n): x, y, t = q.uniform(0, P), q.uniform(y0, y1), q.uniform(t0, t1); boules(q, x, y, Z(x, y) - .2 * t, 2.4 * t, 1.3 * t, 6, q.choice(BUISSONS), P, 0, 12)
def vallee(m, P):
    a, b = onde(31, 2, 8, P), onde(32, 9, 34, P, .7); q = random.Random(7)
    bord = lambda x: -10 + 7 * a(x, 3) + 2.5 * b(x, 1) # le bord de la falaise, qui avance et recule
    def z(x, y):
        t = lisse(0, 1, (bord(x) - y) / 9); e = t * 5; i = math.floor(e); k = min(1., (i + lisse(.4, .85, e - i)) / 5); return (-11.6 + .7 * a(x, y) + .25 * b(x, y) + .05 * max(0, y)) * (1 - k) + -29 * k
    def t(x, y, h):
        if h > -13: return mix(lin('#c9793f'), lin('#e8a355'), .5 + .5 * b(x, y * 1.2))
        return mix(BANDES[int((h + 60) / 2.1 + .4 * a(x, y)) % 8], lin('#cc6844'), .55)
    terre(m, P, -32, 34, 640, 60, z, t); Z = lambda x, y: z(x, y) - .1
    def met(n, x, y, s, yaw=0): pose(m, P, n, x, y, Z(x, y), s, yaw)
    # un petit bourg, un ranch, et presque rien d'autre
    B = .24 * P
    for n, x, y, s, r in (('western_eglise', 0, 13, .95, 14), ('gare_maison', 13, 9, .9, 82), ('western_ecurie', -14, 10, .9, 10), ('western_banque', 25, 13, .9, -14), ('western_chateau_eau', -25, 7, 1., 0), ('western_chariot', 6, 2, 1., 60), ('desert_eolienne', -20, 13, 1.25, 10), ('western_maison', 36, 10, .9, 6)): met(n, B + x, y, s, r)
    for n, x, y, s, r in (('western_ecurie', 0, 10, .85, -20), ('desert_eolienne', 13, 7, 1.05, 15), ('western_chateau_eau', -13, 9, .85, 0)): met(n, .7 * P + x, y, s, r)
    buissons(q, P, 34, 2, 20, Z, .7, 1.5)
    for k in range(7): boules(q, B + 15 + .5 * k * k * .5, 11, -5.3 + 1.05 * k, .8 + .35 * k, .9 + .3 * k, 4, FUMEE, P, 0, 14) # quelqu'un fait la soupe
    for x, n, s in ((.5, 'desert_butte_2', .95), (.9, 'desert_butte_1', .85), (.02, 'desert_butte_3', .62)): met(n, x * P, 24, s, 40)
    for i in range(26): met('desert_poteau', i * P / 26, 1.5 + 2 * sin(2 * pi * i / 13), .8, 90)
    for i in range(52):
        x, y = q.uniform(0, P), q.uniform(2, 20)
        if min(abs(x - B), abs(x - .7 * P)) > 30: met(('desert_cactus_1', 'desert_cactus_2', 'desert_cactus_3', 'desert_rocher_2', 'desert_rocher_3')[i % 5], x, y, q.uniform(.8, 1.15), q.uniform(0, 360))
def pres(m, P):
    a, b = onde(41, 2, 10, P), onde(42, 9, 40, P, .7); q = random.Random(23)
    def z(x, y): return -5.6 + 1.3 * a(x, y) + .3 * b(x, y) - 26 * lisse(-3, -16, y) - 14 * lisse(8, 22, y)
    terre(m, P, -26, 22, 640, 130, z, lambda x, y, h: mix(BANDES[int((h + 60) / 2.3 + .5 * a(x, y)) % 8], lin('#c4603e'), .12) if h < -8.5 else mix(mix(lin('#b8683a'), lin('#de9650'), .5 + .5 * b(x, y * 1.3)), lin('#8e4238'), lisse(-9, -20, h)))
    x = 0.
    while x < P - 4: # par touffes, jamais au même écart
        for k in range(q.choice((1, 1, 2, 3))): u, y = x + q.uniform(-3.5, 3.5), q.uniform(-3, 6); pose(m, P, 'desert_cactus_%d' % q.randint(1, 3), u, y, z(u, y) - .1, q.uniform(1., 1.7), q.uniform(0, 360))
        x += q.uniform(9, 27)
    for i in range(30): u, y = q.uniform(0, P), q.uniform(-6, 7); pose(m, P, 'desert_rocher_%d' % (i % 3 + 1), u, y, z(u, y) - .1, q.uniform(.6, 1.6), q.uniform(0, 360))
    buissons(q, P, 22, -4, 7, z, .7, 1.6)
    for i in range(70): u, y = q.uniform(0, P), q.uniform(-6, 5); pose(m, P, 'western_herbe', u, y, z(u, y) - .1, q.uniform(1.4, 2.6), q.uniform(0, 360))
    for u, n, s, r in ((.2, 'desert_carcasse', .9, 20), (.55, 'desert_butte_1', .42, 0), (.83, 'desert_butte_2', .4, 90)): pose(m, P, n, u * P, 4, z(u * P, 4) - .3, s, r)

# brume du soir : (couleur, part partout, part de plus au pied de la couche), et la hauteur de ce pied
BRUME = {'lointain': ('#dc9484', .05, .34, 20., 15.), 'nuages': ('#f2b89a', .12, .0, -13., 9.), 'loin': ('#c98aa0', .16, .5, -17., 6.), 'mesas': ('#dc9484', .13, .3, -16., 5.), 'vallee': ('#e09468', .05, .16, -13., 4.), 'pres': ('#7a3a48', .0, .2, -14., 8.)}
def rendre(nom, dossier, W, spp):
    global NUAGE, FUMEE, BUISSONS
    P, zh, zb = COUCHES[nom]; H = W // 8; reset(); MOD.clear(); m = D.materials.new('peint'); m.use_nodes = True; N, L = m.node_tree.nodes, m.node_tree.links; s = N['Principled BSDF']; c = N.new('ShaderNodeVertexColor'); c.layer_name = 'Color'; s.inputs['Roughness'].default_value = .85; L.new(c.outputs[0], s.inputs['Base Color'])
    def uni(c, lueur=0.): u = D.materials.new('uni'); u.use_nodes = True; b = u.node_tree.nodes['Principled BSDF']; b.inputs['Base Color'].default_value = b.inputs['Emission Color'].default_value = (*lin(c), 1); b.inputs['Emission Strength'].default_value = lueur; b.inputs['Roughness'].default_value = .9; return u
    NUAGE, FUMEE, BUISSONS = uni('#ffd9ae', .3), uni('#f0cdb8', .25), [uni(c) for c in ('#6f7038', '#7f7a3c', '#5f6a3c')]
    globals()[nom](m, P)
    for d, col, e, ang in (((.6, -.68, .46), '#ffc084', 4.8, 2.5), ((-.6, .5, .55), '#8a80ff', 1.2, 12)): l = D.lights.new('s', 'SUN'); l.color = lin(col); l.energy = e; l.angle = math.radians(ang); o = D.objects.new('s', l); bpy.context.collection.objects.link(o); o.rotation_euler = Vector(d).to_track_quat('Z', 'Y').to_euler()
    sc = bpy.context.scene; cam = D.cameras.new('c'); cam.type = 'ORTHO'; cam.ortho_scale = P; cam.clip_end = 900; o = D.objects.new('c', cam); bpy.context.collection.objects.link(o); sc.camera = o; mil = (zh + zb) / 2; PENTE = PENCHE.get(nom, math.radians(7)); o.location = (P / 2, -300 * cos(PENTE), mil + 300 * sin(PENTE)); o.rotation_euler = (pi / 2 - PENTE, 0, 0)
    sc.render.film_transparent = True; sc.render.pixel_aspect_x = 1; sc.render.pixel_aspect_y = 1; sc.render.image_settings.color_mode = 'RGBA'; p = os.path.join(dossier, 'T_Fond_%s.png' % nom)
    pw, ph = W, max(2, round(W * (zh - zb) / P)); render(p, pw, ph, spp, amb='#7060a0', ambs=.55, glare=False)
    I = np.asarray(Image.open(p).convert('RGBA').resize((W, H), Image.LANCZOS)).astype('f') / 255; h = np.linspace(zh, zb, H)[:, None, None]; col, k0, k1, pied, ep = BRUME[nom]; col = np.array([int(col[i:i + 2], 16) / 255 for i in (1, 3, 5)])
    k = k0 + k1 * np.exp(-((h - pied) / ep) ** 2); rgb = I[..., :3] * (1 - k) + col * k; a = I[..., 3:]
    plein = a[..., 0] > .5; bas = np.argmax(plein, 0) # la couleur du bord déborde dans le vide : pas de liseré quand l'image rapetisse
    for x in range(W): rgb[:bas[x], x] = rgb[min(H - 1, bas[x] + 1), x] if nom not in ('loin', 'nuages') else rgb[:bas[x], x]
    if nom in ('loin', 'nuages'): rgb[a[..., 0] < .4] = np.array([.78, .58, .66] if nom == 'loin' else [.95, .76, .66])
    if nom != 'nuages': a[int(H * .9):] = 1
    Image.fromarray((np.concatenate([rgb, a], 2).clip(0, 1) * 255).astype('u1'), 'RGBA').save(p); J = np.asarray(Image.open(p)).astype(int)
    bord, voisin = np.abs(J[:, 0] - J[:, -1]).mean(), np.abs(J[:, 1:] - J[:, :-1]).mean(); print('COUCHE', nom, W, H, 'raccord %.2f, ecart ordinaire entre deux colonnes %.2f' % (bord, voisin))
if __name__ == '__main__':
    d = sys.argv[1]; W = int(sys.argv[2]) if len(sys.argv) > 2 else 4096; spp = int(sys.argv[3]) if len(sys.argv) > 3 else 24
    for n in sys.argv[4:] or COUCHES: rendre(n, d, W, spp)
