# Aperçu du village western

Vérifie et dessine le village (`Source/Arcanes/ArcVillageCore.h`) sans Unreal.

- `verif_village.cpp` : tire des villages et contrôle que chaque place libre se rejoint à pied, que les portes sont dégagées et que la caméra de la rue garde tout le groupe à l'image. La commande de compilation est en tête du fichier. À relancer après tout changement du plan.
- `vue.py` : rend une vue avec la caméra du jeu, `python3 vue.py sortie.png graine X Y calme|combat largeur qualité`. X = 0 et Y = 1 à 5 : l'intérieur du bâtiment 1 à 5 (saloon, shérif, pompes funèbres, banque, magasin).
- `vue.py sortie.png modeles a,b` : une planche de modèles.
- `horizon.py` : le train à quai et le lointain, pour les vues ci-dessus.

Les modèles sont dans `Art/source/village.py` (`python3 village.py nom1,nom2`), à importer avec `Art/importer_unreal.py` puis `Art/alleger.py`.
