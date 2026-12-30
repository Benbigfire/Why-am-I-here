# Aperçu de la distillerie et du bonbon magique

Sans Unreal, avec le même plan, les mêmes mouvements et le même `sucre.hlsl` que le jeu.

    S=../../Source/Arcanes
    g++ -O2 -std=c++20 -I$S verif.cpp $S/ArcMapCore.cpp -o /tmp/verif_distillerie && /tmp/verif_distillerie
    python3 vue.py sortie.png dehors|dedans|libre|etoile [largeur] [qualité]
    python3 planche.py sortie.png colonnes écart recul modèle[@angle[@visage]] ...

- `verif.cpp` : meubles, chemins de la rue aux bonbons, numéros de la sauvegarde, et aucun clignotement (moins d'un éclat par seconde en un point du héros).
- `vue.py`, `planche.py` : demandent `bpy`, `numpy`, `pillow` et `OpenEXR`.

Poser une distillerie ailleurs : `ArcDistillerie::Lay`, mode d'emploi en haut de `ArcDistillerieCore.h`.

Dans Unreal, une fois les modèles importés : `Art/importer_sucre.py` crée la matière `M_Sucre`, puis `.\Outils\essai_ath.ps1 -Classes distillerie`. Menu Debug : « La distillerie », « Bonbon magique ».
