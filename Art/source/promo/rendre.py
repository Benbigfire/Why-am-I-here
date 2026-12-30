"""python3 rendre.py piste format dossier images=N depart=i pas=p [ech=1.] [q=8] [seule=t]   : rend des images de la boucle (reprend ou il en etait)"""
import sys, os, time
from scenes import *
import numpy as np, OpenEXR, encre



ARMES = ('arme', 'tromblon_dos', 'tromblon_main', 'revolver_g', 'revolver_etui')


def resserrer(a, b, plus=1.08):
    """l'arrondi rapetisse chaque morceau, ce qui ouvre des espaces entre eux : on leur rend leur taille, et un peu plus pour qu'ils se touchent"""
    from scipy.sparse import coo_matrix; from scipy.sparse.csgraph import connected_components
    n = len(b.vertices); V = np.empty(n * 3, 'f4'); b.vertices.foreach_get('co', V); V = V.reshape(-1, 3); E = np.empty(len(b.edges) * 2, 'i4'); b.edges.foreach_get('vertices', E); E = E.reshape(-1, 2)
    A = np.empty(len(a.vertices) * 3, 'f4'); a.vertices.foreach_get('co', A); A = A.reshape(-1, 3); k, L = connected_components(coo_matrix((np.ones(len(E)), (E[:, 0], E[:, 1])), (n, n)), directed=False)
    for i in range(k):
        s = L == i; o = s[:len(A)]
        if o.sum() < 4: continue
        c = A[o].mean(0); U = np.linalg.svd(A[o] - c, full_matrices=False)[2]; p, q = (A[o] - c) @ U.T, (V[s] - c) @ U.T; p0, p1, q0, q1 = p.min(0), p.max(0), q.min(0), q.max(0)
        f = np.clip((p1 - p0) / np.maximum(q1 - q0, 1e-6), 1, 1.8) * plus; V[s] = c + (((q - (q0 + q1) / 2) * f + (p0 + p1) / 2) @ U)
    b.vertices.foreach_set('co', V.ravel()); b.update()


def cuire():
    """applique une fois pour toutes les modificateurs : sinon Blender les recalcule a chaque image (25 s de perdues)"""
    for o in [o for o in bpy.data.objects if o.name.startswith('visage_mort')]:   # jamais montre ici
        for c in list(o.children_recursive) + [o]: bpy.data.objects.remove(c)
    L = [o for o in bpy.data.objects if o.type == 'MESH' and o.modifiers]; V = {o: o.hide_viewport for o in L}
    for o in L: o.hide_viewport = True
    for i in range(0, len(L), 40):   # par petits paquets, sinon les calculs intermediaires de Blender prennent 12 Go
        P = L[i:i + 40]
        for o in P: o.hide_viewport = False
        bpy.context.view_layer.update(); d = bpy.context.evaluated_depsgraph_get(); M = [bpy.data.meshes.new_from_object(o.evaluated_get(d), preserve_all_data_layers=True, depsgraph=d) for o in P]
        for o, m in zip(P, M):
            if o.name.split('.')[0] in ARMES: resserrer(o.data, m)
        for o, m in zip(P, M): o.modifiers.clear(); o.data = m; o.hide_viewport = True
        bpy.context.view_layer.update()
    for o, h in V.items(): o.hide_viewport = h
    for m in [m for m in bpy.data.meshes if not m.users]: bpy.data.meshes.remove(m)


def rendu(sortie, w, h, ech, expo, sur=1.5, bonds=3):
    """comme base.rend, mais la finesse (sur) et les rebonds se reglent : les films coutent bien moins cher"""
    S = B.S; S.render.engine = 'CYCLES'; C = S.cycles; C.samples = ech; C.use_adaptive_sampling = False; C.use_denoising = True; C.denoising_prefilter = 'FAST'; C.max_bounces = bonds; C.diffuse_bounces = C.glossy_bounces = min(2, bonds); C.caustics_reflective = C.caustics_refractive = False; C.sample_clamp_indirect = 2
    S.render.resolution_x, S.render.resolution_y = round(w * sur), round(h * sur); v = S.view_layers[0]; v.use_pass_z = v.use_pass_normal = v.use_pass_object_index = v.use_pass_diffuse_color = True; f = S.render.image_settings
    if hasattr(f, 'media_type'): f.media_type = 'MULTI_LAYER_IMAGE'
    f.file_format = 'OPEN_EXR_MULTILAYER'; f.color_depth = '32'; f.exr_codec = 'NONE'; ex = sortie[:-4] + '.exr'; S.render.filepath = ex; bpy.ops.render.render(write_still=True); vrai = OpenEXR.File; im = encre.Image

    class Avec:
        def __init__(s, p): s.parts = vrai(p).parts; q = s.parts[0].channels; k = next(iter(q)); s.parts = [type('P', (), {'channels': {**{a: c for x in s.parts for a, c in x.channels.items()}, 'trace.X': type('C', (), {'pixels': np.zeros(q[k].pixels.shape[:2], 'f4')})()}})()]

    class Fin:   # encre.py reduit toujours d'un tiers : ici on arrive juste a la taille voulue
        LANCZOS = Image.LANCZOS
        @staticmethod
        def fromarray(a): a = a.copy(); b = 3; a[:b], a[-b:] = a[b], a[-b - 1]; a[:, :b], a[:, -b:] = a[:, b:b + 1], a[:, -b - 1:-b]; i = Image.fromarray(a); return type('I', (), {'resize': lambda s, t, r: i.resize((w, h), r)})()
    OpenEXR.File, encre.Image = Avec, Fin
    try: encre.principal(ex, sortie, 0, expo)
    finally: OpenEXR.File, encre.Image = vrai, im
a = [x for x in sys.argv[1:] if '=' not in x]; k = dict(x.split('=') for x in sys.argv[1:] if '=' in x); piste, f, dos = a; os.makedirs(dos, exist_ok=True)
e = float(k.get('ech', 1)); W, H = (round(x * e / 2) * 2 for x in TAILLES[f]); neuf(); B.S.view_settings.view_transform = 'Standard'; B.S.render.use_persistent_data = True; B.S.render.threads_mode = 'FIXED' if 'fils' in k else 'AUTO'; B.S.render.threads = int(k.get('fils', 4))
moment, expo = SCENES[piste](f); cuire(); N = int(k.get('images', 48))
for i in ([None] if 'seule' in k else range(int(k.get('depart', 0)), N, int(k.get('pas', 1)))):
    t = float(k['seule']) if i is None else i / N; q = os.path.join(dos, '%s_%s.png' % (piste, f) if i is None else '%03d.png' % i)
    if i is not None and os.path.exists(q): continue
    d = time.time(); moment(t); bpy.context.view_layer.update(); c = B.S.camera; tmp = q[:-4] + '.part.png'; rendu(tmp, W, H, int(k.get('q', 8)), expo, float(k.get('sur', 1.5)), int(k.get('bonds', 3))); os.remove(tmp[:-4] + '.exr'); os.replace(tmp, q); print(q, '%.1f s' % (time.time() - d), flush=True)
