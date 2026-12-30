"""Rend une vue d'un autre aperçu en EXR (image, distance), pour y poser ensuite la tempête avec tempete.py.
python3 image.py sortie.exr ApercuVillage|ApercuOuest <mêmes arguments que son vue.py>
Les vues demandent /tmp/verif_village ou /tmp/verif_ouest : voir le LISEZMOI de chaque aperçu. La caméra est écrite à côté, dans sortie.json."""
import sys, os, json, runpy
ICI = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, os.path.join(ICI, '..', '..', 'Art', 'source'))
import lib, bpy
sortie = os.path.abspath(sys.argv[1]); outil = sys.argv[2]


def rendu(path, w=1280, h=720, spp=12, amb='#8a7ab0', ambs=.75, **_):
    s = bpy.context.scene; s.render.engine = 'CYCLES'; s.cycles.samples = spp; s.cycles.use_denoising = True; s.cycles.max_bounces = 3
    s.cycles.use_adaptive_sampling = True; s.cycles.adaptive_threshold = .08
    s.render.resolution_x, s.render.resolution_y = w, h
    s.world = s.world or bpy.data.worlds.new('w'); s.world.use_nodes = True; n = s.world.node_tree
    bg = n.nodes.get('Background') or n.nodes.new('ShaderNodeBackground'); out = n.nodes.get('World Output') or n.nodes.new('ShaderNodeOutputWorld'); n.links.new(bg.outputs[0], out.inputs[0])
    bg.inputs[0].default_value = (*lib.lin(amb), 1); bg.inputs[1].default_value = ambs
    s.view_layers[0].use_pass_z = True; i = s.render.image_settings
    if hasattr(i, 'media_type'): i.media_type = 'MULTI_LAYER_IMAGE'
    i.file_format = 'OPEN_EXR_MULTILAYER'; s.render.filepath = sortie
    c = s.camera; bpy.context.view_layer.update(); m = c.matrix_world
    # Blender (x, y) = jeu (Y, X), en mètres
    jeu = lambda v: [v[1], v[0], v[2]]
    json.dump(dict(oeil=[100 * q for q in jeu(m.translation)], droite=jeu(m.col[0]), haut=jeu(m.col[1]), devant=[-q for q in jeu(m.col[2])], angle=c.data.angle, l=w, h=h), open(os.path.splitext(sortie)[0] + '.json', 'w'))
    bpy.ops.render.render(write_still=True)


lib.render = rendu
sys.argv = ['vue.py', sortie] + sys.argv[3:]
runpy.run_path(os.path.join(ICI, '..', outil, 'vue.py'), run_name='__main__')
