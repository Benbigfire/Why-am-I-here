# Essai du comportement des ennemis, sans Unreal

Le comportement de groupe est dans `Source/Arcanes/ArcPackCore.cpp`, sans aucune dépendance au moteur.
Les déplacements et les collisions sont simulés ici : c'est une approximation du jeu, pas le jeu.

    g++ -O2 -std=c++17 -I../../Source/Arcanes verif.cpp ../../Source/Arcanes/ArcPackCore.cpp ../../Source/Arcanes/ArcMapCore.cpp -o verif
    ./verif 60                           # 60 manches avec l'ancien et le nouveau comportement : entassement, blocages, coût
    ./verif film 5 5 vieux > v.json      # une manche image par image (graine, étage) ; un mot de plus force un monstre caché
    ./verif film 5 5 neuf > n.json
    python3 film.py v.json n.json film.mp4 3 27    # les deux côte à côte (pillow et ffmpeg)

Réglages : en haut de `ArcPackCore.cpp` (places au contact, distance du second rang, vue des distraits) et `RollTemper`
(vitesse, agressivité). La fréquence des distraits et du monstre caché est dans `ArcGameMode.cpp`.
