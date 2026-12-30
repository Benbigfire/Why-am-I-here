# Le sage animé, sans Unreal

Les mouvements sont dans `Source/Arcanes/ArcSageCore.h` (aucune dépendance à Unreal) : le film et, plus tard, le jeu utilisent les mêmes calculs. Boucle de 8 secondes.

1. `g++ -O2 -std=c++20 -shared -fPIC -I../../Source/Arcanes pont.cpp -o /tmp/sage.so`
2. `python3 film.py dossier 900 3 0:192:1` (192 images à 24 par seconde ; `VUE=pres` pour le plan rapproché). Demande `bpy`, comme `Outils/ApercuDistillerie`.
3. `ffmpeg -framerate 24 -i dossier/%03d.png -pix_fmt yuv420p sage.mp4`

Réglages : `FReglages` en haut du fichier (hauteur du vol, mollesse de la langue, boucane, couleurs, bave).
Morceaux du modèle `sage_plant` remplacés par une forme calculée : `langue` et `fumee` (à cacher dans le jeu).
