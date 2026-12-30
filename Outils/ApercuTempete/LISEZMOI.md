# Aperçu des tempêtes de sable

    g++ -O2 -std=c++17 -Wall -Wextra -I../../Source/Arcanes verif_tempete.cpp -o /tmp/verif_tempete && /tmp/verif_tempete

- `verif_tempete.cpp` : contrôle l'horaire, la montée, les rafales, et qu'un ennemi proche se voit toujours (`Source/Arcanes/ArcTempeteCore.h`). À relancer après tout changement des nombres.
- `image.py` : rend une vue du village ou de la grande carte en EXR, avec la distance. Exemple : `python3 image.py rue.exr ApercuVillage 7 -1500 0 calme 1280 10`.
- `video.py` : y pose la tempête, les grains et le son. Exemple : `python3 video.py grosse.mp4 rue.exr 2 27 0 2650`. Environ 4 images par seconde de calcul.
- `shader.py` : exécute le texte de `Art/source/tempete.hlsl`, le même que dans Unreal.

Demande bpy, OpenEXR, numpy, scipy, soundfile, pillow et ffmpeg.

Dans Unreal : importer avec `Art/importer_tempete.py` (brouillard) et `Art/importer_sons.py` (sons). Dans le jeu : menu Debug, « Tempête de sable », ou console `Arc_Tempete moderee`, `Arc_Tempete grosse`, `Arc_Tempete stop`.
