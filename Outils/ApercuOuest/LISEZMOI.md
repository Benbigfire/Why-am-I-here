# Aperçu de la grande carte de l'Ouest

Vérifie et dessine la grande carte (mesures et outils : `Source/Arcanes/ArcOuestCore.h` ; la ville : `ArcVilleCore.h` ; les intérieurs : `ArcInterieursCore.h`) sans Unreal. À relancer après tout changement du plan.

    S=../../Source/Arcanes
    g++ -O2 -std=c++20 -Wall -Wextra -Wshadow -I$S verif_ouest.cpp $S/ArcMapCore.cpp $S/ArcElementsCore.cpp -o /tmp/verif_ouest
    /tmp/verif_ouest plan & /tmp/verif_ouest camera & wait

- `verif_ouest.cpp` contrôle que chaque place libre se rejoint à pied, que les ennemis arrivent à leur cible, que les caisses et les camps sont bien posés, que chaque bâtiment a une entrée libre et ne touche pas le voisin, que le terrain n'est jamais trop raide, et qu'un quartier est toujours chargé avant d'entrer dans l'image.
- `vue.py` (Blender, module `bpy`) dessine ce que voit le joueur, `python3 vue.py sortie.png X Y calme|combat largeur qualité`, avec `0` ou `1` à la fin pour la caméra solo proche ou large, ou toute la carte, `python3 vue.py sortie.png haut largeur qualité`. Il se sert de `/tmp/verif_ouest`.
- `toits.py [nom ...]` (numpy) mesure quelle part de l'écran un bâtiment couvre quand le héros est derrière lui, et si c'est sur un chemin. Un bâtiment posé plus bas que le chemin (X plus petit) le cache : le poser au-dessus. Dix secondes pour toute la ville.
- `portes.py` (numpy) mesure la même chose devant chaque porte, à l'arrêt et en marche : une voisine trop avancée remplit l'écran. Seules les portes à revoir sont dites.

La caméra solo (`ArcSoloCore.h`) est vérifiée ici aussi : héros toujours à l'image, pas d'à-coup, jamais de vue au-delà de ce qui est chargé, même mouvement à 30 et à 120 images par seconde. Dans le jeu : menu Debug « Caméra solo », ou `arc.CameraSolo 0|1|2`.

Règles du plan, à cause de la sauvegarde : le nom d'un quartier et le numéro d'une caisse, d'une porte, d'un pont ou d'un camp ne changent jamais, et un numéro retiré ne ressert pas.

## Ajouter un bâtiment où l'on entre

Une ligne dans `ArcVilleCore.h`, dans la fonction de son quartier : `P.House("nom", Home, X, Y, angle, porte, Interieur);`. X, Y : le milieu de la façade, mesuré depuis le milieu du quartier ; angle : 180 regarde la caméra (rester entre 90 et 270) ; porte : 0 si elle est ouverte, sinon un numéro neuf de ce quartier et elle est barrée, à briser. L'intérieur est une fonction de `ArcInterieursCore.h` : `inline void MonLieu(FInside& I) { I.Against(WallBack, 0, "western_etagere", 160, 40, 200); I.Folk(...); I.Foes(...); I.Crate(...); }`. Sans intérieur donné, celui du genre de bâtiment sert.

Dans Unreal : `.\Outils\essai_ath.ps1 -Classes ouest`.
