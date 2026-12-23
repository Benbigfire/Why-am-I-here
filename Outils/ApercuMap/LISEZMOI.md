# Aperçu et vérification des maps, sans Unreal

La génération est dans `Source/Arcanes/ArcMapCore.cpp`, sans aucune dépendance au moteur.

    g++ -O2 -std=c++17 -I../../Source/Arcanes verif.cpp ../../Source/Arcanes/ArcMapCore.cpp -o verif
    ./verif 400 0                 # 400 maps : tout est-il accessible, les monstres arrivent-ils à leur cible ?
    ./verif json 1 1 > map.json   # graine 1, étage 1
    pip install bpy pillow
    python3 rendu.py map.json map.png 1400 16 plan 0          # vue d'ensemble (0 égouts, 1 crypte, 2 forge, 3 galerie, 4 sommet)
    python3 rendu.py map.json jeu.png 1600 12 jeu 0 -450 -170 1750 scene.txt   # caméra du jeu

`scene.txt` place des personnages : `nom x y regarde_x regarde_y [z anneau|- échelle]`, une ligne chacun, en centimètres Unreal.
