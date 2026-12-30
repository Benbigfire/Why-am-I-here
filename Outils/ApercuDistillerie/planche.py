"""Une planche de modèles : python3 planche.py sortie.png colonnes pas largeur_de_vue nom[@angle[@visage]] ..."""
import sys; from rendu import *
S, col, pas, dist, *noms = sys.argv[1:]; col = int(col); pas = float(pas); dist = float(dist); reset(); n = len(noms); lig = -(-n // col)
me = D.meshes.new('sol'); me.from_pydata([(-60, -60, 0), (60, -60, 0), (60, 60, 0), (-60, 60, 0)], [], [(0, 1, 2, 3)]); a = me.color_attributes.new('Color', 'FLOAT_COLOR', 'CORNER'); [setattr(q, 'color', (.36, .20, .10, 0)) for q in a.data]
o = D.objects.new('sol', me); bpy.context.scene.collection.objects.link(o); me.materials.append(matiere(False))
for i, t in enumerate(noms):
    m, *r = t.split('@'); pose(m, (i % col - (col - 1) / 2) * pas, -(i // col) * pas * .9 + (lig - 1) * pas * .45, 0, float(r[0]) if r else 0, visage=r[1] if len(r) > 1 else 'neutre')
soleil(); p = math.radians(28); rendre(S, (0, -dist * math.cos(p), dist * math.sin(p) + .7), 28)
