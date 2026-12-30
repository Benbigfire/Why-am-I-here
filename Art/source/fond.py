"""L'arrière-plan du train : quatre images qui se répètent, à superposer. Usage : python3 fond.py dossier [largeur] [qualité] [couche…]
Chaque couche est une bande de désert faite avec nos modèles, vue presque de face, dont la fin rejoint le début : tout ce qui dépasse d'un côté est aussi posé de l'autre.
Mesures en mètres du jeu, les mêmes que ArcTrain::Fonds (ArcTrainCore.h) : largeur avant répétition, haut et bas de l'image par rapport au plancher du train."""
import sys, os, math, random
ICI = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, ICI)
from lib import *; import numpy as np; from PIL import Image
sin, cos, pi = math.sin, math.cos, math.pi
COUCHES = {'loin': (620., 9., -41.), 'mesas': (480., 5., -43.), 'vallee': (360., 6., -38.), 'pres': (230., 5., -42.)}
PENCHE = math.radians(7)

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

def loin(m, P):
    a, b, c = onde(3, 2, 9, P), onde(5, 7, 24, P, .8), onde(9, 20, 70, P, .6); bas, haut, neige = lin('#7a4a5c'), lin('#a5606a'), lin('#f0cdb0')
    def z(x, y):
        r = 1 - abs(a(x, y * .4)); r2 = 1 - abs(b(x, y)); cime = -13 + 10.5 * r * r + 6 * r2 * r2 * r + 1.1 * c(x, y); return -30 + (cime + 30) * lisse(0, 34, y)
    terre(m, P, 0, 42, 620, 34, z, lambda x, y, h: mix(mix(bas, haut, (h + 28) / 24), neige, lisse(-1.4, .4, h + .9 * c(x, y)) * .85))
    a2 = onde(14, 3, 12, P); terre(m, P, -40, -2, 420, 12, lambda x, y: -15.5 + 3.4 * max(0, a2(x, y)) * lisse(-40, -18, y), lambda x, y, h: mix(lin('#96574c'), lin('#b9745a'), (h + 16) / 4))
    q = random.Random(4) # quelques nuages de pâte, longs et plats
    for i in range(7):
        x, h, s = (i + q.uniform(.1, .8)) * P / 7, q.uniform(1.6, 5.4), q.uniform(.7, 1.3)
        for d in (-P, 0, P):
            for k in range(6):
                if -40 < x + d < P + 40: sph((x + d + (k - 2.5) * 5.2 * s, 70, h + .5 * sin(k * 2.1 + i)), ((5.6 - abs(k - 2.5)) * s, 2., (1.15 - .22 * abs(k - 2.5)) * s), NUAGE, None, seg=20, wob=.05)
def mesas(m, P):
    a, b = onde(21, 2, 9, P), onde(22, 8, 30, P, .7); q = random.Random(12); eau = lin('#3f7a80'); lit = lambda x: -20 + 7 * sin(2 * pi * x / P + 1) + 5 * sin(6 * pi * x / P)
    g = onde(25, 1, 6, P)
    def table(x, y): e = lisse(.12, .42, g(x, 2) + .1 * b(x, 2) + .012 * (y - 34)) * lisse(13, 22, y) * 3; i = math.floor(e); return min(1., (i + lisse(.35, .8, e - i)) / 3) # de longues tables de roche au fond
    def z(x, y): return -12.5 + 1.1 * a(x, y) + .3 * b(x, y) + .07 * max(-20, y) - 1.4 * max(0, 1 - abs(y - lit(x)) / 7) + 7.5 * table(x, y)
    def t(x, y, h):
        d = abs(y - lit(x)); f = table(x, y)
        if .02 < f < .98: return mix(BANDES[int((h + 60) / 1.15 + .4 * a(x, y)) % 8], lin('#9a5a48'), .35)
        return mix(eau, mix(lin('#a0603f'), lin('#c07a4c'), .5 + .5 * b(x, y * 1.4)), lisse(2.6, 5.4, d))
    terre(m, P, -46, 40, 900, 80, z, t)
    for i in range(11): # des tables, seules ou par deux, avec de grands trous
        x = i * P / 11 + q.uniform(-10, 10); s = q.uniform(.5, .88); y = q.uniform(-4, 12); n = 'desert_butte_%d' % (q.choice((1, 2, 2, 3)))
        if i % 4 != 3: pose(m, P, n, x, y, z(x, y) - .6, s, q.uniform(0, 360), 40)
    pose(m, P, 'desert_arche', .4 * P, 0, z(.4 * P, 0), .62, 20)
    for i in range(46): x, y = q.uniform(0, P), q.uniform(-30, 4); abs(y - lit(x)) > 6 and pose(m, P, 'desert_cactus_%d' % (i % 3 + 1) if i % 3 else 'desert_rocher_3', x, y, z(x, y), q.uniform(.5, .8), q.uniform(0, 360))
def vallee(m, P):
    a, b = onde(31, 2, 8, P), onde(32, 9, 34, P, .7); q = random.Random(7)
    bord = lambda x: -10 + 7 * a(x, 3) + 2.5 * b(x, 1) # le bord de la falaise, qui avance et recule
    def z(x, y):
        t = lisse(0, 1, (bord(x) - y) / 9); e = t * 5; i = math.floor(e); k = min(1., (i + lisse(.4, .85, e - i)) / 5); return (-9.2 + .7 * a(x, y) + .25 * b(x, y) + .05 * max(0, y)) * (1 - k) + -27 * k
    def t(x, y, h):
        if h > -10.6: return mix(lin('#a35f3c'), lin('#c27a48'), .5 + .5 * b(x, y * 1.2))
        return BANDES[int((h + 60) / 2.1 + .4 * a(x, y)) % 8]
    terre(m, P, -32, 34, 640, 60, z, t); Z = lambda x, y: z(x, y) - .1
    def met(n, x, y, s, yaw=0): pose(m, P, n, x, y, Z(x, y), s, yaw)
    # un petit bourg, un ranch, et presque rien d'autre
    B = .24 * P
    for n, x, y, s, r in (('western_eglise', 0, 13, .95, 14), ('gare_maison', 13, 9, .9, -8), ('western_ecurie', -14, 10, .9, 10), ('western_banque', 25, 13, .9, -14), ('western_chateau_eau', -25, 7, 1., 0), ('western_chariot', 6, 2, 1., 60)): met(n, B + x, y, s, r)
    for n, x, y, s, r in (('western_ecurie', 0, 10, .85, -20), ('desert_eolienne', 13, 7, 1.05, 15), ('western_chateau_eau', -13, 9, .85, 0)): met(n, .7 * P + x, y, s, r)
    for x, n, s in ((.5, 'desert_butte_2', .95), (.9, 'desert_butte_1', .85), (.02, 'desert_butte_3', .62)): met(n, x * P, 24, s, 40)
    for i in range(26): met('desert_poteau', i * P / 26, 1.5 + 2 * sin(2 * pi * i / 13), .8, 90)
    for i in range(52):
        x, y = q.uniform(0, P), q.uniform(2, 20)
        if min(abs(x - B), abs(x - .7 * P)) > 30: met(('desert_cactus_1', 'desert_cactus_2', 'desert_cactus_3', 'desert_rocher_2', 'desert_rocher_3')[i % 5], x, y, q.uniform(.8, 1.15), q.uniform(0, 360))
def pres(m, P):
    a, b = onde(41, 2, 10, P), onde(42, 9, 40, P, .7); q = random.Random(23)
    def z(x, y): return -5.6 + 1.3 * a(x, y) + .3 * b(x, y) - 26 * lisse(-3, -16, y) - 14 * lisse(8, 22, y)
    terre(m, P, -26, 22, 560, 40, z, lambda x, y, h: mix(mix(lin('#8e4d33'), lin('#b46a40'), .5 + .5 * b(x, y * 1.3)), lin('#6d3a30'), lisse(-9, -20, h)))
    x = 0.
    while x < P - 4: # par touffes, jamais au même écart
        for k in range(q.choice((1, 1, 2, 3))): u, y = x + q.uniform(-3.5, 3.5), q.uniform(-3, 6); pose(m, P, 'desert_cactus_%d' % q.randint(1, 3), u, y, z(u, y) - .1, q.uniform(1., 1.7), q.uniform(0, 360))
        x += q.uniform(9, 27)
    for i in range(30): u, y = q.uniform(0, P), q.uniform(-6, 7); pose(m, P, 'desert_rocher_%d' % (i % 3 + 1), u, y, z(u, y) - .1, q.uniform(.6, 1.6), q.uniform(0, 360))
    for u, n, s, r in ((.2, 'desert_carcasse', .9, 20), (.55, 'desert_butte_1', .42, 0), (.83, 'desert_butte_2', .4, 90)): pose(m, P, n, u * P, 4, z(u * P, 4) - .3, s, r)

# brume du soir : (couleur, part partout, part de plus au pied de la couche), et la hauteur de ce pied
BRUME = {'loin': ('#c97a78', .42, .45, -13., 9.), 'mesas': ('#cc8070', .24, .3, -13., 6.), 'vallee': ('#c07060', .1, .2, -11., 5.), 'pres': ('#7a3a38', .0, .2, -14., 8.)}
def rendre(nom, dossier, W, spp):
    global NUAGE
    P, zh, zb = COUCHES[nom]; H = W // 8; reset(); MOD.clear(); m = D.materials.new('peint'); m.use_nodes = True; N, L = m.node_tree.nodes, m.node_tree.links; s = N['Principled BSDF']; c = N.new('ShaderNodeVertexColor'); c.layer_name = 'Color'; s.inputs['Roughness'].default_value = .85; L.new(c.outputs[0], s.inputs['Base Color'])
    NUAGE = D.materials.new('nuage'); NUAGE.use_nodes = True; NUAGE.node_tree.nodes['Principled BSDF'].inputs['Base Color'].default_value = (*lin('#f2b48c'), 1)
    globals()[nom](m, P)
    for d, col, e, ang in (((-.55, -.72, .46), '#ffb070', 4.6, 2.5), ((.6, .5, .55), '#7a78ff', 1.3, 12)): l = D.lights.new('s', 'SUN'); l.color = lin(col); l.energy = e; l.angle = math.radians(ang); o = D.objects.new('s', l); bpy.context.collection.objects.link(o); o.rotation_euler = Vector(d).to_track_quat('Z', 'Y').to_euler()
    sc = bpy.context.scene; cam = D.cameras.new('c'); cam.type = 'ORTHO'; cam.ortho_scale = P; cam.clip_end = 900; o = D.objects.new('c', cam); bpy.context.collection.objects.link(o); sc.camera = o; mil = (zh + zb) / 2; o.location = (P / 2, -300 * cos(PENCHE), mil + 300 * sin(PENCHE)); o.rotation_euler = (pi / 2 - PENCHE, 0, 0)
    sc.render.film_transparent = True; sc.render.pixel_aspect_x = 1; sc.render.pixel_aspect_y = 1; sc.render.image_settings.color_mode = 'RGBA'; p = os.path.join(dossier, 'T_Fond_%s.png' % nom)
    pw, ph = W, max(2, round(W * (zh - zb) / P)); render(p, pw, ph, spp, amb='#7060a0', ambs=.55, glare=False)
    I = np.asarray(Image.open(p).convert('RGBA').resize((W, H), Image.LANCZOS)).astype('f') / 255; h = np.linspace(zh, zb, H)[:, None, None]; col, k0, k1, pied, ep = BRUME[nom]; col = np.array([int(col[i:i + 2], 16) / 255 for i in (1, 3, 5)])
    k = k0 + k1 * np.exp(-((h - pied) / ep) ** 2); rgb = I[..., :3] * (1 - k) + col * k; a = I[..., 3:]
    plein = a[..., 0] > .5; bas = np.argmax(plein, 0) # la couleur du bord déborde dans le vide : pas de liseré quand l'image rapetisse
    for x in range(W): rgb[:bas[x], x] = rgb[min(H - 1, bas[x] + 1), x] if nom != 'loin' else rgb[:bas[x], x]
    if nom == 'loin': vide = a[..., 0] < .4; rgb[vide] = np.array([.86, .6, .5])
    a[int(H * .9):] = 1; Image.fromarray((np.concatenate([rgb, a], 2).clip(0, 1) * 255).astype('u1'), 'RGBA').save(p); J = np.asarray(Image.open(p)).astype(int)
    bord, voisin = np.abs(J[:, 0] - J[:, -1]).mean(), np.abs(J[:, 1:] - J[:, :-1]).mean(); print('COUCHE', nom, W, H, 'raccord %.2f, ecart ordinaire entre deux colonnes %.2f' % (bord, voisin))
if __name__ == '__main__':
    d = sys.argv[1]; W = int(sys.argv[2]) if len(sys.argv) > 2 else 4096; spp = int(sys.argv[3]) if len(sys.argv) > 3 else 24
    for n in sys.argv[4:] or COUCHES: rendre(n, d, W, spp)
