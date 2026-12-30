# Aperçu de la grande carte de l'Ouest

Vérifie et dessine la grande carte (`Source/Arcanes/ArcOuestCore.h`) sans Unreal. À relancer après tout changement du plan.

    S=../../Source/Arcanes
    g++ -O2 -std=c++20 -Wall -Wextra -Wshadow -I$S verif_ouest.cpp $S/ArcMapCore.cpp $S/ArcElementsCore.cpp -o /tmp/verif_ouest
    /tmp/verif_ouest

- `verif_ouest.cpp` contrôle que chaque place libre se rejoint à pied, que les ennemis arrivent à leur cible, que les caisses et les camps sont bien posés, et qu'un quartier est toujours chargé avant d'entrer dans l'image.
- `vue.py` (Blender, module `bpy`) dessine ce que voit le joueur, `python3 vue.py sortie.png X Y calme|combat largeur qualité`, avec `0` ou `1` à la fin pour la caméra solo proche ou large, ou toute la carte, `python3 vue.py sortie.png haut largeur qualité`. Il se sert de `/tmp/verif_ouest`.

La caméra solo (`ArcSoloCore.h`) est vérifiée ici aussi : héros toujours à l'image, pas d'à-coup, jamais de vue au-delà de ce qui est chargé, même mouvement à 30 et à 120 images par seconde. Dans le jeu : menu Debug « Caméra solo », ou `arc.CameraSolo 0|1|2`.

Règles du plan, à cause de la sauvegarde : le nom d'un quartier et le numéro d'une caisse ou d'un camp ne changent jamais, et un numéro retiré ne ressert pas.

Dans Unreal : `.\Outils\essai_ath.ps1 -Classes ouest`.
