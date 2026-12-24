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

Un étage est une boucle de 5 salles rectangulaires (4 combats, puis le boss), chacune 80 cm plus haut que la précédente, puis la cage du
grand escalier. `verif` fait marcher des monstres enfermés dans chaque salle, puis un ogre d'une salle à l'autre, et
vérifie qu'aucune marche n'est trop haute. Dans `map.json`, ajouter `"ouverte": 0` baisse la première grille sur l'image.
