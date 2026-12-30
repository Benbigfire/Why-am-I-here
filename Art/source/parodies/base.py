"""Outils communs des parodies : charge un modele de Art/bd, le pose, rend une image Blender, puis lui applique le trait BD de Art/source/encre.hlsl."""
import math, os, sys
import bpy, bmesh
from mathutils import Vector, Matrix
ICI = os.path.dirname(os.path.abspath(__file__)); ART = os.path.normpath(os.path.join(ICI, '..', '..'))
sys.path.insert(0, os.path.join(ART, '..', 'Outils', 'ApercuBD'))
S = None


def neuf():
    global S
    bpy.ops.wm.read_factory_settings(use_empty=True); S = bpy.context.scene
    w = bpy.data.worlds.new('w'); S.world = w; w.use_nodes = True
    return S


def fond(coul, f):
    b = S.world.node_tree.nodes['Background']; b.inputs[0].default_value = (*coul, 1); b.inputs[1].default_value = f


def lin(h):
    c = [int(h[i:i + 2], 16) / 255 for i in (1, 3, 5)]
    return tuple(x / 12.92 if x <= .04045 else ((x + .055) / 1.055) ** 2.4 for x in c)


def argile():
    """la matiere des modeles : couleur par sommet, l'alpha fait la lueur"""
    m = bpy.data.materials.get('argile')
    if m: return m
    m = bpy.data.materials.new('argile'); m.use_nodes = True; n = m.node_tree.nodes; l = m.node_tree.links; b = n['Principled BSDF']; a = n.new('ShaderNodeVertexColor'); a.layer_name = 'Color'
    q = n.new('ShaderNodeMath'); q.operation = 'GREATER_THAN'; q.inputs[1].default_value = .3; l.new(a.outputs['Alpha'], q.inputs[0])
    l.new(a.outputs['Color'], b.inputs['Base Color']); l.new(a.outputs['Color'], b.inputs['Emission Color']); l.new(q.outputs[0], b.inputs['Emission Strength']); b.inputs['Roughness'].default_value = .62
    return m


def mat(h, rug=.6, lueur=0., metal=0., nom=None):
    nom = nom or 'c%s_%s_%s_%s' % (h, rug, lueur, metal); m = bpy.data.materials.get(nom)
    if m: return m
    m = bpy.data.materials.new(nom); m.use_nodes = True; b = m.node_tree.nodes['Principled BSDF']; c = (*lin(h), 1)
    b.inputs['Base Color'].default_value = c; b.inputs['Roughness'].default_value = rug; b.inputs['Metallic'].default_value = metal; b.inputs['Emission Color'].default_value = c; b.inputs['Emission Strength'].default_value = lueur
    return m


def image_mat(chemin, lueur=0.):
    m = bpy.data.materials.new('img'); m.use_nodes = True; n = m.node_tree.nodes; t = n.new('ShaderNodeTexImage'); t.image = bpy.data.images.load(chemin); b = n['Principled BSDF']; b.inputs['Roughness'].default_value = .6
    m.node_tree.links.new(t.outputs[0], b.inputs['Base Color'])
    if lueur: m.node_tree.links.new(t.outputs[0], b.inputs['Emission Color']); b.inputs['Emission Strength'].default_value = lueur
    return m


def charge(nom, visage='neutre', ou=(0, 0, 0), rz=0., ech=1., perso=True, pose=None, cache=(), doux=1):
    """pose : {morceau: (rx, ry, rz) en degres}, autour de son pivot"""
    d = next(d for d in ('personnages', 'decor', 'butin', 'parures') if os.path.exists(os.path.join(ART, 'bd', d, nom + '.glb')))
    av = set(bpy.data.objects); bpy.ops.import_scene.gltf(filepath=os.path.join(ART, 'bd', d, nom + '.glb')); O = {o.name.split('.')[0]: o for o in set(bpy.data.objects) - av}
    r = bpy.data.objects.new(nom, None); S.collection.objects.link(r)
    for k, o in O.items():
        if o.type == 'MESH':
            o.data.materials.clear(); o.data.materials.append(argile()); o.pass_index = int(perso)
            if doux:   # vu de pres : les facettes s'arrondissent
                b = bmesh.new(); b.from_mesh(o.data); bmesh.ops.remove_doubles(b, verts=b.verts, dist=2e-5); b.to_mesh(o.data); b.free(); q = o.modifiers.new('s', 'SUBSURF'); q.levels = q.render_levels = doux
                if o.data.has_custom_normals:
                    bpy.context.view_layer.objects.active = o; bpy.ops.mesh.customdata_custom_splitnormals_clear()
                o.data.polygons.foreach_set('use_smooth', [True] * len(o.data.polygons))
            if o.data.color_attributes and o.data.color_attributes[0].name != 'Color': o.data.color_attributes[0].name = 'Color'
        if o.parent is None: o.parent = r
        if (k.startswith('visage') and k != 'visage_' + visage) or k in cache:
            for q in [o] + list(o.children_recursive): q.hide_render = q.hide_viewport = True
    bpy.context.view_layer.update()
    for k, a in (pose or {}).items():
        o = O[k]; R = Matrix.Identity(3)
        for ax, v in zip('XYZ', a): R = Matrix.Rotation(math.radians(v), 3, ax) @ R
        L = o.matrix_local.copy(); o.matrix_local = Matrix.Translation(L.translation) @ R.to_4x4() @ Matrix.Translation(-L.translation) @ L
    r.location = ou; r.rotation_euler = (0, 0, math.radians(rz)); r.scale = (ech,) * 3
    bpy.context.view_layer.update(); O['racine'] = r
    return O


def maille(nom, verts, faces, m, perso=False, lisse=True, sub=0, biseau=0.):
    me = bpy.data.meshes.new(nom); me.from_pydata(verts, [], faces); me.update(); o = bpy.data.objects.new(nom, me); S.collection.objects.link(o); me.materials.append(m); o.pass_index = int(perso)
    b = bmesh.new(); b.from_mesh(me); bmesh.ops.recalc_face_normals(b, faces=b.faces); b.to_mesh(me); b.free()
    if biseau: q = o.modifiers.new('b', 'BEVEL'); q.width = biseau; q.segments = 4
    if sub: q = o.modifiers.new('s', 'SUBSURF'); q.levels = q.render_levels = sub
    if lisse: me.polygons.foreach_set('use_smooth', [True] * len(me.polygons))
    return o


def boite(c, t, m, biseau=.03, rot=(0, 0, 0), **k):
    v = [(x * t[0] / 2, y * t[1] / 2, z * t[2] / 2) for x in (-1, 1) for y in (-1, 1) for z in (-1, 1)]
    o = maille('boite', v, [(0, 1, 3, 2), (4, 6, 7, 5), (0, 4, 5, 1), (2, 3, 7, 6), (0, 2, 6, 4), (1, 5, 7, 3)], m, biseau=biseau, **k); o.location = c; o.rotation_euler = [math.radians(a) for a in rot]; return o


def boule(c, r, m, rot=(0, 0, 0), seg=40, **k):
    r = (r,) * 3 if isinstance(r, (int, float)) else r; b = bmesh.new(); bmesh.ops.create_uvsphere(b, u_segments=seg, v_segments=seg // 2, radius=1); me = bpy.data.meshes.new('boule'); b.to_mesh(me); b.free()
    o = bpy.data.objects.new('boule', me); S.collection.objects.link(o); me.materials.append(m); me.polygons.foreach_set('use_smooth', [True] * len(me.polygons)); o.location = c; o.scale = r; o.rotation_euler = [math.radians(a) for a in rot]; o.pass_index = int(k.get('perso', 0)); return o


def tour(profil, m, c=(0, 0, 0), seg=48, rot=(0, 0, 0), uv=False, **k):
    """solide de revolution ; profil = [(rayon, z)...]"""
    v = [(r * math.cos(2 * math.pi * j / seg), r * math.sin(2 * math.pi * j / seg), z) for r, z in profil for j in range(seg)]
    f = [(i * seg + j, i * seg + (j + 1) % seg, (i + 1) * seg + (j + 1) % seg, (i + 1) * seg + j) for i in range(len(profil) - 1) for j in range(seg)]
    o = maille('tour', v, f, m, **k); o.location = c; o.rotation_euler = [math.radians(a) for a in rot]; return o


def tube(pts, r, m, perso=False, bout=True):
    cu = bpy.data.curves.new('tube', 'CURVE'); cu.dimensions = '3D'; s = cu.splines.new('NURBS'); s.points.add(len(pts) - 1); s.use_endpoint_u = True; s.order_u = min(4, len(pts))
    for p, q in zip(s.points, pts): p.co = (*q, 1)
    cu.bevel_depth = r; cu.bevel_resolution = 6; cu.use_fill_caps = bout; o = bpy.data.objects.new('tube', cu); S.collection.objects.link(o); cu.materials.append(m); o.pass_index = int(perso); return o


def vise(o, cible, roulis=0.):
    o.rotation_euler = ((Vector(cible) - o.location).to_track_quat('-Z', 'Y').to_matrix() @ Matrix.Rotation(math.radians(roulis), 3, 'Z')).to_euler()


def camera(ou, cible, focale=50, roulis=0.):
    c = bpy.data.objects.new('cam', bpy.data.cameras.new('cam')); S.collection.objects.link(c); c.location = ou; c.data.lens = focale; c.data.sensor_fit = 'VERTICAL'; c.data.sensor_height = 36; c.data.clip_start = .01; vise(c, cible, roulis); S.camera = c; return c


def lampe(ou, cible, force, taille=1., coul='#ffffff', genre='AREA'):
    l = bpy.data.lights.new('l', genre); l.energy = force; l.color = lin(coul)
    if genre == 'AREA': l.size = taille
    elif genre == 'SUN': l.angle = taille
    else: l.shadow_soft_size = taille
    o = bpy.data.objects.new('l', l); S.collection.objects.link(o); o.location = ou; vise(o, cible); return o


def rend(sortie, w, h, ech=48, expo=1., encre=True, **regl):
    """w, h : taille finale. L'image est calculee une fois et demie plus grande, puis reduite."""
    if os.environ.get('MODELES'): garde(os.path.join(os.environ['MODELES'], os.path.splitext(os.path.basename(sortie))[0].replace('3b', 'armure').replace('_nu', ''))); sys.exit(0)
    S.render.engine = 'CYCLES'; S.cycles.samples = ech; S.cycles.use_denoising = True; S.cycles.max_bounces = 5; S.render.resolution_x = w * 3 // 2; S.render.resolution_y = h * 3 // 2
    v = S.view_layers[0]; v.use_pass_z = v.use_pass_normal = v.use_pass_object_index = v.use_pass_diffuse_color = True
    f = S.render.image_settings
    if hasattr(f, 'media_type'): f.media_type = 'MULTI_LAYER_IMAGE'
    f.file_format = 'OPEN_EXR_MULTILAYER'; f.color_depth = '32'; ex = os.path.splitext(sortie)[0] + '.exr'; S.render.filepath = ex; bpy.ops.render.render(write_still=True)
    import numpy as np, OpenEXR, encre as E
    vrai = OpenEXR.File
    class Avec:   # encre.py attend une passe « trace » (les empreintes) : ici, aucune
        def __init__(s, p): s.parts = vrai(p).parts; q = s.parts[0].channels; k = next(iter(q)); s.parts = [type('P', (), {'channels': {**{a: c for x in s.parts for a, c in x.channels.items()}, 'trace.X': type('C', (), {'pixels': np.zeros(q[k].pixels.shape[:2], 'f4')})()}})()]
    OpenEXR.File = Avec
    try: E.principal(ex, sortie, 0, expo, **regl)
    finally: OpenEXR.File = vrai


def motif(nom, base, lignes, rug=.8):
    """tissu : lignes = [(axe, pas, largeur, decalage, couleur)] dans le repere de l'objet"""
    m = bpy.data.materials.new(nom); m.use_nodes = True; n, l = m.node_tree.nodes, m.node_tree.links; b = n['Principled BSDF']; b.inputs['Roughness'].default_value = rug
    t = n.new('ShaderNodeTexCoord'); s = n.new('ShaderNodeSeparateXYZ'); l.new(t.outputs['Object'], s.inputs[0]); c = n.new('ShaderNodeRGB'); c.outputs[0].default_value = (*lin(base), 1); prec = c.outputs[0]

    def op(o, a, v):
        q = n.new('ShaderNodeMath'); q.operation = o; l.new(a, q.inputs[0]); q.inputs[1].default_value = v; return q.outputs[0]
    for ax, pas, larg, dec, coul in lignes:
        k = op('LESS_THAN', op('PINGPONG', op('ADD', op('MULTIPLY', s.outputs['XYZ'.index(ax)], 1 / pas), dec + 100), .5), larg / pas / 2)
        x = n.new('ShaderNodeMix'); x.data_type = 'RGBA'; l.new(k, x.inputs[0]); l.new(prec, x.inputs[6]); x.inputs[7].default_value = (*lin(coul), 1); prec = x.outputs[2]
    l.new(prec, b.inputs['Base Color']); return m


def nappe(f, m, nu=24, nv=24, epais=0., perso=False, lisse=True):
    """surface f(u, v) avec ses UV (v = 0 en haut de l'image) ; epais : lui donne une epaisseur"""
    P = [f(i / nu, j / nv) for j in range(nv + 1) for i in range(nu + 1)]
    F = [(j * (nu + 1) + i, (j + 1) * (nu + 1) + i, (j + 1) * (nu + 1) + i + 1, j * (nu + 1) + i + 1) for j in range(nv) for i in range(nu)]
    me = bpy.data.meshes.new('nappe'); me.from_pydata([tuple(p) for p in P], [], F); uv = me.uv_layers.new(name='UVMap')
    for p in me.polygons:
        for li in p.loop_indices: k = me.loops[li].vertex_index; uv.data[li].uv = ((k % (nu + 1)) / nu, 1 - (k // (nu + 1)) / nv)
    o = bpy.data.objects.new('nappe', me); S.collection.objects.link(o); me.materials.append(m); o.pass_index = int(perso)
    if lisse: me.polygons.foreach_set('use_smooth', [True] * len(me.polygons))
    if epais: q = o.modifiers.new('e', 'SOLIDIFY'); q.thickness = epais; q.offset = 0
    return o


def devant(objets, dy=-1):
    """fonction (x, z, marge) -> point pose sur la face avant des objets"""
    from mathutils.bvhtree import BVHTree
    bpy.context.view_layer.update(); B = []
    for o in objets:
        b = bmesh.new(); b.from_mesh(o.data); b.transform(o.matrix_world); B.append(BVHTree.FromBMesh(b)); b.free()

    def f(x, z, marge=.01):
        y = [h[0].y for h in (t.ray_cast(Vector((x, -50, z)), Vector((0, 1, 0))) for t in B) if h[0]]
        return Vector((x, (min(y) if y else f.dernier) - marge, z)) if (y and not setattr(f, 'dernier', min(y))) or hasattr(f, 'dernier') else Vector((x, 0, z))
    return f


def drape(quad, sur, m, marge=.02, nu=16, nv=24, **k):
    """panneau pose sur un corps ; quad = coins (x, z) : haut gauche, haut droite, bas droite, bas gauche"""
    a, b, c, d = (Vector(q) for q in quad)
    def f(u, v): p = (a.lerp(b, u)).lerp(d.lerp(c, u), v); return sur(p.x, p.y, marge)
    return nappe(f, m, nu, nv, **k)


def pixel(u, v, w, h):
    """point visible a l'endroit (u, v) de l'image, entre 0 et 1, (0, 0) en haut a gauche : (point, normale, objet)"""
    bpy.context.view_layer.update(); c = S.camera; k = 18 / c.data.lens; d = c.matrix_world.to_3x3() @ Vector(((u - .5) * 2 * k * w / h, (.5 - v) * 2 * k, -1)); d.normalize()
    ok, p, n, _, o, _ = S.ray_cast(bpy.context.evaluated_depsgraph_get(), c.matrix_world.translation, d)
    return (p, n, o) if ok else (None, None, None)


def loin(u, v, dist, w, h):
    """point a la distance dist devant la camera, dans la direction du pixel"""
    bpy.context.view_layer.update(); c = S.camera; k = 18 / c.data.lens; return c.matrix_world @ (Vector(((u - .5) * 2 * k * w / h, (.5 - v) * 2 * k, -1)) * dist)


class Groupe:
    """tout ce qui est cree dans le bloc « with » bouge ensemble : placer(ou, rotation en degres, echelle)"""
    def __enter__(s): s.avant = set(bpy.data.objects); return s
    def __exit__(s, *a):
        bpy.context.view_layer.update(); s.r = bpy.data.objects.new('groupe', None); S.collection.objects.link(s.r)
        for o in set(bpy.data.objects) - s.avant - {s.r}:
            if o.parent is None: o.parent = s.r
    def placer(s, ou, rot=(0, 0, 0), ech=1.):
        s.r.location = ou; s.r.rotation_euler = [math.radians(a) for a in rot]; s.r.scale = (ech,) * 3; bpy.context.view_layer.update()


def halo(chemin, seuil=.72, doses=((.006, .8), (.022, 1.2), (.06, 1.1))):
    """lueur autour de ce qui brille"""
    import numpy as np; from PIL import Image; from scipy.ndimage import gaussian_filter
    a = np.asarray(Image.open(chemin).convert('RGB')).astype('f4') / 255; v = np.clip(a[..., :1] - seuil, 0, 1) * a * (a[..., :1] > a[..., 2:] * 1.25)
    for s, k in doses: a = a + k * np.stack([gaussian_filter(v[..., i], a.shape[1] * s) for i in range(3)], -1)
    Image.fromarray((np.clip(a, 0, 1) * 255).astype('u1')).save(chemin)


def garde(chemin):
    """MODELES=<dossier> : au lieu de l'image, enregistre la scene (.blend, images comprises) et les objets fabriques pour elle (.glb, sans les modeles du jeu)"""
    os.makedirs(os.path.dirname(chemin), exist_ok=True); C = {n: bpy.data.collections.new(n) for n in ('objets de la parodie', 'modeles du jeu', 'camera et lampes')}
    for c in C.values(): S.collection.children.link(c)
    def racines(o):
        while o: yield o; o = o.parent
    neufs = []
    for o in list(bpy.data.objects):
        jeu = any(any(os.path.exists(os.path.join(ART, d, p.name.split('.')[0] + '.glb')) for d in ('personnages', 'decor')) for p in racines(o))
        k = 'camera et lampes' if o.type in ('CAMERA', 'LIGHT') else 'modeles du jeu' if jeu else 'objets de la parodie'
        for c in list(o.users_collection): c.objects.unlink(o)
        C[k].objects.link(o)
        if k == 'objets de la parodie': neufs.append(o)
    bpy.ops.file.pack_all(); bpy.ops.wm.save_as_mainfile(filepath=chemin + '.blend', compress=True)
    bpy.ops.object.select_all(action='DESELECT')
    for o in neufs: o.select_set(True)
    bpy.ops.export_scene.gltf(filepath=chemin + '.glb', use_selection=True, export_apply=True)
    print('GARDE', os.path.basename(chemin), len(neufs), 'objets')
