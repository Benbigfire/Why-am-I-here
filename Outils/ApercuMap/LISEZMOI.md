# Aperçu et vérification des maps, sans Unreal

La génération est dans `Source/Arcanes/ArcMapCore.cpp`, sans aucune dépendance au moteur.

    g++ -O2 -std=c++17 -I../../Source/Arcanes verif.cpp ../../Source/Arcanes/ArcMapCore.cpp -o verif
    ./verif 400 0                 # 400 maps : tout est-il accessible, les monstres arrivent-ils à leur cible ?
    ./verif json 1 1 > map.json   # graine 1, étage 1
    pip install bpy pillow
    python3 rendu.py map.json map.png 1400 16 plan 0          # vue d'ensemble (0 égouts, 1 crypte, 2 forge, 3 galerie, 4 sommet)
    python3 rendu.py map.json jeu.png 1600 12 jeu 0 -450 -170 1750 scene.txt   # caméra du jeu
    python3 rendu.py map.json salle.png 1280 24 salle 0 1 0 0 scene.txt        # une salle entière (ici la 2e, numéro 1), comme en jeu sur la Steam Deck

`scene.txt` place des personnages : `nom x y regarde_x regarde_y [z anneau|- échelle]`, une ligne chacun, en centimètres Unreal.

Un étage est une suite de salles rectangulaires fermées (4 combats, le boss, puis le marchand et le grand escalier), qu'on
quitte par une petite porte. `verif` fait marcher des monstres dans chaque salle, puis jusqu'à sa porte, et vérifie qu'aucune
marche n'est trop haute. Dans `map.json`, ajouter `"ouverte": 0` ouvre la porte de la première salle sur l'image.
La vue `salle` ne montre que cette salle, comme en jeu ; les autres vues montrent tout l'étage.
