# La parade du guerrier, sans Unreal

La règle est dans `Source/Arcanes/ArcGuardCore.*` (réglages : `FTuning`), sans dépendance au moteur. `ArcGuard.*` la relie au jeu.

    S=../../Source/Arcanes
    g++ -O3 -std=c++17 -pthread -I$S verif.cpp $S/Arc{Guard,Pack,Map}Core.cpp -o verif
    ./verif              # réglages du jeu, joués par six joueurs simulés, du débutant à l'expert
    ./verif concepts     # tenir seulement, bon moment seulement, ou les deux
    ./verif monte 3 36   # montée automatique vers de meilleurs réglages (2 minutes)

Les joueurs et les déplacements sont simulés : cela compare des versions entre elles, cela ne remplace pas une vraie partie.

    g++ -O1 -std=c++17 -I$S apercu.cpp $S/Arc{Guard,MonsterAnim}Core.cpp $S/ArcHeroPose.cpp -o apercu
    ./apercu poses > p.json ; node rendu.js planche <three> poses.jpg p.json
    ./apercu film > f.json  ; node rendu.js film <three> parade.mp4 f.json

Demande `playwright`, `three` et `ffmpeg`. Essai dans le jeu : `Outils\essai_ath.ps1 -Classes parade`.
