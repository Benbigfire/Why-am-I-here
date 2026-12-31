"""Le sage animé, dans le style du jeu, sans Unreal ; les mouvements viennent de ArcSageCore.h (pont.cpp).
python3 film.py dossier largeur qualité image[,image...] | début:fin:pas   (images à 24 par seconde, boucle de 192)
VUE=pres : plan rapproché ; FILS=2 : nombre de fils de calcul, pour lancer deux rendus à la fois. Les images déjà faites sont gardées."""
import sys, os, ctypes, time; sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'ApercuDistillerie')); from rendu import *; import random
S, W, Q, L = sys.argv[1], int(sys.argv[2]), int(sys.argv[3]), sys.argv[4]; L = range(*map(int, L.split(':'))) if ':' in L else [int(a) for a in L.split(',')]; os.makedirs(S, exist_ok=True)
so = ctypes.CDLL('/tmp/sage.so'); f = ctypes.c_float; AT = ctypes.CFUNCTYPE(None, f, ctypes.c_int, ctypes.POINTER(f))
def pose_(t): o = (f * 20)(); so.pose(f(t), o); return list(o)
reset(); R = random.Random(5); rx = lambda a, x: Matrix.Rotation(math.radians(a), 4, x)
me = D.meshes.new('sol'); me.from_pydata([(-80, -80, 0), (80, -80, 0), (80, 80, 0), (-80, 80, 0)], [], [(0, 1, 2, 3)]); a = me.color_attributes.new('Color', 'FLOAT_COLOR', 'CORNER'); [setattr(x, 'color', (.40, .155, .06, 0)) for x in a.data]
o = D.objects.new('sol', me); bpy.context.scene.collection.objects.link(o); me.materials.append(matiere(False))
for x, y, k, z in ((-3.3, 3.2, 'desert_cactus_2', 0), (3.6, 3.6, 'desert_cactus_1', -14), (2.5, 1.5, 'desert_rocher_2', 20), (-2.6, 1.2, 'desert_cactus_3', 0), (-6.5, 9, 'desert_cactus_1', 20), (1.2, 8, 'desert_cactus_2', 0), (6.5, 11, 'desert_butte_1', 0), (-9, 24, 'desert_butte_3', 40), (9, 30, 'desert_butte_1', 70)): pose(k, x, y, 0, z)
for i in range(26):
    x, y = R.uniform(-5, 5), R.uniform(-1.6, 6)
    if math.hypot(x, y) > 1.5: pose(R.choice(['western_herbe', 'western_herbe', 'desert_rocher_1']), x, y, 0, R.uniform(0, 360), R.uniform(.7, 1.2))
MO, _ = modele('sage_plant'); OB = {}
for n, par, M, me in MO:
    if me and n not in ('langue', 'fumee') and (not n.startswith('visage_') or n in ('visage_neutre', 'visage_content')):
        o = D.objects.new(n, me); bpy.context.scene.collection.objects.link(o); o.pass_index = 1; me.materials.clear() if 0 else (me.materials or me.materials.append(None)); o.material_slots[0].link = 'OBJECT'; o.material_slots[0].material = matiere(True); OB[n] = o
def places(t):
    p = pose_(t); G = {}
    X = dict(corps=Matrix.Translation((0, 0, p[0])) @ rx(p[5], 'Z') @ rx(p[4], 'Y') @ rx(p[3], 'X') @ Matrix.Diagonal((p[1], p[1], p[2], 1)), tete=rx(p[8], 'Z') @ rx(p[7], 'Y') @ rx(p[6], 'X'), bras_g=rx(-p[9], 'Y') @ rx(p[11], 'X'), bras_d=rx(p[10], 'Y') @ rx(p[11], 'X'))
    for i, n in enumerate(('feuille_haut', 'feuille_g', 'feuille_d')): X[n] = rx(p[13 + 2 * i], 'Y') @ rx(p[12 + 2 * i], 'X')
    for n, par, M, me in MO: G[n] = G.get(par, Matrix()) @ M @ X.get(n, Matrix())
    return G, p
MEMO = {}
def at(t, k, o):
    c = (round(t % 8, 4), k)
    if c not in MEMO:
        G, _ = places(t)
        if k == 2: q = (f * 3)(); so.pointe(f(t), q); v = G['langue'] @ Vector(q)
        elif k == 1: v = G['langue'] @ Vector((-.17, -.10, .035))
        else: v = G['fumee'].translation
        MEMO[c] = tuple(v)
    o[0], o[1], o[2] = MEMO[c]
AT_ = AT(at); soleil(az=-48); braise = plight((0, 0, 0), '#ff8a3a', 1, .05)
fx = matiere(False).copy(); fx.name = 'FX'; FXO = {}
def forme(t, k):
    n = (ctypes.c_int * 2)(); so.forme(f(t), k, AT_, n); a = FXO.pop(k, None)
    if a: m = a.data; D.objects.remove(a); D.meshes.remove(m)
    if not n[0]: return None
    P = np.empty((n[0], 3), 'f4'); C = np.empty((n[0], 4), 'f4'); F = np.empty((n[1], 4), 'i4'); q = lambda x, ty: x.ctypes.data_as(ctypes.POINTER(ty)); so.prendre(q(P, f), q(C, f), q(F, ctypes.c_int)); assert np.isfinite(P).all()
    m = D.meshes.new('fx'); m.from_pydata(P.tolist(), [], F.tolist()); a = m.color_attributes.new('Color', 'FLOAT_COLOR', 'POINT'); a.data.foreach_set('color', C.ravel()); m.polygons.foreach_set('use_smooth', [True] * n[1]); m.update()
    import bmesh; b = bmesh.new(); b.from_mesh(m); bmesh.ops.holes_fill(b, edges=[e for e in b.edges if e.is_boundary]); bmesh.ops.recalc_face_normals(b, faces=b.faces); b.to_mesh(m); b.free()
    o = D.objects.new('fx%d' % k, m); bpy.context.scene.collection.objects.link(o); m.materials.append(matiere(False)); o.pass_index = int(k == 0); FXO[k] = o; return o
VUE = ((.05, -3.75, 2.02), 9) if os.environ.get('VUE') == 'pres' else ((0, -6.3, 2.55), 11) # l'oeil, la pente
pret = False; bpy.context.scene.render.threads_mode = 'FIXED'; bpy.context.scene.render.threads = int(os.environ.get('FILS', '4'))
for i in L:
    t0 = time.time(); t = i / 24.; G, p = places(t); s = '%s/%03d.png' % (S, i)
    if os.path.exists(s): continue
    for n, o in OB.items(): o.matrix_world = G[n]; o.hide_render = n == ('visage_neutre' if p[19] else 'visage_content')
    for k in range(5):
        o = forme(t, k)
        if o and k == 0: o.matrix_world = G['langue']
        if o and k == 3: o.matrix_world = Matrix.Translation((0, 0, p[0] + .72)) @ rx(9, 'X') @ rx(-7, 'Y')
    braise.location = G['fumee'].translation + Vector((0, -.06, 0)); braise.data.energy = 5 * p[18]
    if not pret: rendre(s, *VUE, W, W, Q, fov=34, amb='#8f86bd'); pret = True
    else:
        exr = s[:-4] + '.exr'; bpy.context.scene.render.filepath = os.path.abspath(exr); bpy.ops.render.render(write_still=True); encre.principal(exr, s, VUE[1]); os.remove(exr)
    print('image', i, round(time.time() - t0, 1), flush=True)
