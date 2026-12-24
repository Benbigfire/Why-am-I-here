# Le maître de forge et sa lave, sans Unreal

Ses décisions, la forme de ses attaques, ses trois changements de phase et la lave sont dans `Source/Arcanes/ArcForgeCore.cpp`,
sans aucune dépendance au moteur. Les trois héros sont simulés : c'est une approximation du jeu, pas le jeu.

    S=../../Source/Arcanes
    g++ -O2 -std=c++17 -I$S film.cpp $S/Arc{ForgeCore,MapCore,MonsterAnimCore,HeroPose,VorgathCore}.cpp -o film
    ./film verif 12       # 12 combats de 2 minutes : attaques, coups reçus, temps dans la lave, blocages,
                          # annonces coupées aux murs, tête du boss à l'image, héros au-dessus de sa barre de vie
    ./film 2 2 > film.json                                               # graine de la salle, hasard du combat
    node rendu.js <dossier de three> film.json film forge.mp4            # tout le film ; ajouter « 0 465 » pour une tranche
    node rendu.js <dossier de three> film.json image essai 400,1200      # quelques images : essai-400.jpg, essai-1200.jpg

Le rendu demande three (`npm i three`), playwright avec Chromium, et ffmpeg.

Réglages : phases, rythme, portées et lave en haut de `ArcForgeCore.h` ; dégâts des coups en haut de `ArcForgeron.cpp` ;
dégâts de la lave et de l'onde en haut de `ArcLave.cpp`. Une alerte changée suit toute seule dans l'animation et au sol.

Modèles : `Art/source/forge.py` (`python forge.py maitre_forge,maitre_forge_feu`), puis `Art/source/manifest.py` et `Art/generer_pivots.py`.
