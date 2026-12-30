"""Les neuf parodies dans leurs cadres, accrochees au mur du donjon (image de presentation)."""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from base import *
D = os.environ.get("SORTIE", "/tmp/parodies") + "/"; Q = float(os.environ.get("Q", "1")); N = int(os.environ.get("N", "32"))
S = neuf(); fond((.25, .3, .5), .5)
for i in range(5):
    for j in range(4): charge('mur', ou=((i - 2) * 2.0, .32, j * 2.4 - .1), perso=False, doux=0)
for k, n in enumerate(range(7, 16)):
    av = set(bpy.data.objects); bpy.ops.import_scene.gltf(filepath=os.path.join(ART, 'decor', 'tableau_%d.glb' % n))
    r = bpy.data.objects.new('t', None); S.collection.objects.link(r)
    for o in set(bpy.data.objects) - av - {r}:
        o.parent = r; o.data.materials.clear()
        if o.name.startswith('photo'): o.data.materials.append(image_mat(os.path.join(ART, 'parodies', 'photo_%d.png' % n), .35))
        else: o.data.color_attributes[0].name = 'Color'; o.data.materials.append(argile())
    r.location = ((k % 3 - 1) * 1.95, -.35, 4.95 - (k // 3) * 1.72)
camera((0, -9, 3.3), (0, 0, 3.3), 57)
lampe((-2, -7, 7), (0, 0, 3.3), 650, 1, '#ffe0b8'); lampe((4, -6, 1), (0, 0, 3.3), 200, 1.5, '#a9c0ff')
rend(D + 'mur.png', int(1500 * Q), int(1330 * Q), N)
