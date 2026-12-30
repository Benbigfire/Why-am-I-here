"""Dessine des modèles du jeu dans le style « BD avec empreintes », sans Unreal : Blender (module bpy), puis le vrai encre.hlsl (../ApercuBD/encre.py).
Sert à planche.py et à vue.py. Demande bpy, numpy, pillow et OpenEXR."""
import math, os, subprocess, sys
ICI = os.path.dirname(os.path.abspath(__file__)); ART = os.path.normpath(os.path.join(ICI, '..', '..', 'Art'))
sys.path[:0] = [os.path.join(ART, 'source'), os.path.join(ICI, '..', 'ApercuBD')]
import numpy as np, bpy
from mathutils import Matrix, Vector, Euler
from lib import D, reset, lin, camera, plight
import styliser, encre
CACHE, MAT = {}, {}


def matiere(perso, sucre=False):
    if (perso, sucre) in MAT: return MAT[perso, sucre]
    m = D.materials.new('BD'); m.use_nodes = True; N, L = m.node_tree.nodes, m.node_tree.links; b = N['Principled BSDF']; b.inputs['Roughness'].default_value = .8; b.inputs['Specular IOR Level'].default_value = 0
    c = N.new('ShaderNodeVertexColor'); c.layer_name = 'Color'; L.new(c.outputs[0], b.inputs['Base Color']); L.new(c.outputs[0], b.inputs['Emission Color'])
    q = N.new('ShaderNodeMath'); q.operation = 'MULTIPLY'; q.inputs[1].default_value = 5.; z = N.new('ShaderNodeMath'); z.operation = 'SUBTRACT'; z.use_clamp = True; z.inputs[1].default_value = .012; L.new(c.outputs[1], z.inputs[0]); L.new(z.outputs[0], q.inputs[0]); L.new(q.outputs[0], b.inputs['Emission Strength'])
    t = N.new('ShaderNodeTexImage'); t.image = D.images.load(os.path.join(ART, 'bd', 'empreinte.png'), check_existing=True); t.image.colorspace_settings.name = 'Non-Color'; t.extension = 'CLIP'
    k = N.new('ShaderNodeMath'); k.operation = 'COMPARE'; k.inputs[1].default_value = 2 / 255; k.inputs[2].default_value = .003; L.new(c.outputs[1], k.inputs[0]); p = N.new('ShaderNodeMath'); p.operation = 'MULTIPLY'; L.new(t.outputs[0], p.inputs[0]); L.new(k.outputs[0], p.inputs[1])
    for nom, src in (('trace', p.outputs[0]), ('sucre', None)):
        o = N.new('ShaderNodeOutputAOV'); o.aov_name = nom
        if src: L.new(src, o.inputs['Value'])
        else: o.inputs['Value'].default_value = float(sucre)
    MAT[perso, sucre] = m; return m


def modele(nom):
    """[(morceau, parent, matrice locale, maillage)] du modèle stylé"""
    if nom in CACHE: return CACHE[nom]
    f = next((os.path.join(ART, d, nom + '.glb') for d in ('decor', 'personnages', 'butin', 'parures') if os.path.exists(os.path.join(ART, d, nom + '.glb'))), None)
    if not f: raise SystemExit('modèle absent : ' + nom)
    d = os.path.basename(os.path.dirname(f)); g = os.path.join(ART, 'bd', d, nom + '.glb')
    if not os.path.exists(g) or os.path.getmtime(g) < os.path.getmtime(f): styliser.styliser(f, g, d == 'personnages')
    a = set(D.objects); bpy.ops.import_scene.gltf(filepath=g); bpy.context.view_layer.update(); R = []; neuf = [o for o in D.objects if o not in a]
    for o in neuf:
        if o.type == 'MESH':
            at = o.data.color_attributes[0]; at.name = 'Color'
        R.append((o.name.split('.')[0], o.parent.name.split('.')[0] if o.parent else None, o.matrix_basis.copy(), o.data if o.type == 'MESH' else None))
    for o in neuf: D.objects.remove(o)
    tri, vus = [], set()
    while len(tri) < len(R):  # le parent d'abord
        for r in R:
            if r[0] not in vus and (r[1] is None or r[1] in vus or all(q[0] != r[1] for q in R)): tri.append(r); vus.add(r[0])
    R = tri
    CACHE[nom] = (R, d == 'personnages'); return CACHE[nom]


def pose(nom, x, y, z=0., yaw=0., s=1., gestes={}, visage='neutre', sucre=False, cache=()):
    """x à droite, y vers le fond, en mètres ; yaw 0 : il regarde vers la caméra (-Y). gestes : morceau -> (rotations x, y, z en degrés, décalage, échelle)"""
    R, perso = modele(nom); T = Matrix.Translation((x, y, z)) @ Euler((0, 0, math.radians(yaw))).to_matrix().to_4x4() @ Matrix.Scale(s, 4); P = {}
    for n, par, M, me in R:
        r, d, e = (gestes.get(n, ()) + ((0, 0, 0), (0, 0, 0), (1, 1, 1))[len(gestes.get(n, ())):])
        W = P.get(par, T) @ M @ Matrix.Translation(d) @ Euler([math.radians(a) for a in r]).to_matrix().to_4x4() @ Matrix.Diagonal((*e, 1)); P[n] = W
        if not me or (n.startswith('visage_') and n != 'visage_' + visage) or n in cache: continue
        o = D.objects.new(nom + '_' + n, me); bpy.context.scene.collection.objects.link(o); o.matrix_world = W; o.pass_index = int(perso)
        if not me.materials: me.materials.append(None)
        o.material_slots[0].link = 'OBJECT'; o.material_slots[0].material = matiere(perso, sucre)
    return P


def soleil(force=3.2, couleur='#ffd9a8', az=-52, el=48):
    l = D.lights.new('s', 'SUN'); l.color = lin(couleur); l.energy = force; l.angle = .03; o = D.objects.new('s', l); bpy.context.scene.collection.objects.link(o); a, e = math.radians(az), math.radians(el)
    o.rotation_euler = Vector((math.sin(a) * math.cos(e), -math.cos(a) * math.cos(e), math.sin(e))).to_track_quat('Z', 'Y').to_euler()


def rendre(sortie, oeil, pente, w=1600, h=900, spp=24, amb='#8a86b8', ambs=.8, apres=None, fov=55, **regl):
    """oeil : place de la caméra ; pente : degrés vers le bas. apres(passes) peut retoucher les passes avant le dessin."""
    p = math.radians(pente); cam = camera(oeil, (oeil[0], oeil[1] + math.cos(p), oeil[2] - math.sin(p)), fov=fov); cam.data.clip_end = 500
    s = bpy.context.scene; s.render.engine = 'CYCLES'; c = s.cycles; c.device = 'CPU'; c.samples = spp; c.use_denoising = True; c.max_bounces = 3; c.sample_clamp_indirect = 3; c.use_adaptive_sampling = True; c.adaptive_threshold = .05
    s.render.resolution_x = w; s.render.resolution_y = h; s.view_settings.view_transform = 'Raw'
    s.world = D.worlds.new('w'); s.world.use_nodes = True; bg = s.world.node_tree.nodes.get('Background') or s.world.node_tree.nodes.new('ShaderNodeBackground'); out = s.world.node_tree.nodes.get('World Output') or s.world.node_tree.nodes.new('ShaderNodeOutputWorld')
    s.world.node_tree.links.new(bg.outputs[0], out.inputs[0]); bg.inputs[0].default_value = (*lin(amb), 1); bg.inputs[1].default_value = ambs
    v = bpy.context.view_layer; v.use_pass_z = v.use_pass_normal = v.use_pass_diffuse_color = v.use_pass_object_index = v.use_pass_position = True
    for n in ('trace', 'sucre'): a = v.aovs.add(); a.name = n; a.type = 'VALUE'
    im = s.render.image_settings; im.media_type = 'MULTI_LAYER_IMAGE'; im.file_format = 'OPEN_EXR_MULTILAYER'; im.color_depth = '16'
    exr = os.path.abspath(sortie)[:-4] + '.exr'; s.render.filepath = exr; bpy.ops.render.render(write_still=True)
    if apres: apres(exr)
    encre.principal(exr, sortie, pente, **regl); os.remove(exr)
