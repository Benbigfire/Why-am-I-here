# Animations des monstres et des boss

- `Source/Arcanes/ArcMonsterAnimCore.*` : le calcul des poses, en C++ pur, sans Unreal.
- `Source/Arcanes/ArcMonsterAnim.*` : le composant qui lit l'état du monstre, réplique les attaques et alimente `UArcModel`.
- `branchement.patch` : les appels à ajouter dans `ArcModel.cpp`, `ArcMonster.h/.cpp` et `ArcBosses.cpp` (préparé sur ue5-base 6dbdf54).
  Depuis la racine : `git apply --3way Outils/ApercuMonstres/branchement.patch`.
  Il retire aussi le demi-tour instantané du dragon après son coup de queue : l'animation fait maintenant un tour complet.

`FArcPose` ne sert plus pour les monstres : il ne dit pas quelle attaque part, ni dans combien de temps elle touche.
C'est le rôle de `UArcMonsterAnim::ServerPlay(action, secondes avant l'impact)`.

## Aperçu sans Unreal

    g++ -std=c++17 -O1 -I../../Source/Arcanes apercu.cpp ../../Source/Arcanes/ArcMonsterAnimCore.cpp -o /tmp/apercu
    /tmp/apercu > /tmp/poses.json
    node rendu.js video /tmp/poses.json <dossier Art> <dossier de three.js> apercu.mp4

Demande `playwright`, `three` et `ffmpeg`.
