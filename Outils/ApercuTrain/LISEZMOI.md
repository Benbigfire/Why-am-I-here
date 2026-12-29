# L'attaque du train : aperçu sans Unreal

    pip install bpy pillow
    ARC_BANDITS=dossier python3 construire.py scene.blend          # environ 1 min ; dossier = celui de bandits.py s'il n'est pas dans Art/source
    python3 rendre.py scene.blend image.png 1920 20 affiche 35     # une image (vues : affiche, jeu, tete, wagons, rasante)
    python3 rendre.py scene.blend dossier 960 7 affiche 0-95       # la boucle : 96 images, 24 par seconde

Le train ne bouge pas, c'est le monde qui recule : 84 m de désert qui se répètent, 21 m/s. C'est aussi la méthode conseillée dans le jeu.
Les modèles et leur export sont dans `Art/source/train.py` (`Art/decor/train_*.glb` et `desert_*.glb`).

Repères : dessus du rail à z = 0, plancher à 1,3 m, toit à 4,6 m, bas des panneaux à 5,45 m. Un bandit debout sur le toit est frappé, un héros accroupi passe dessous.
Morceaux animables : `roue_*`, `motrice_*`, `porteuse_*` (tournent autour de l'essieu), `bielle_g/d`, `cloche`, `lanterne_*`, `mecanicien`, `volant` du coffre, `enseigne` des panneaux, et `toit` de la voiture (à effacer quand un héros est dessous).
Après un import dans Unreal, relancer `Art/alleger.py`.

## voyage.py : le train vu par la caméra du jeu
`g++ -I../../Source/Arcanes camera.cpp -o /tmp/cam`, puis `CADRE="1400 .8" python3 voyage.py image.png 8 2900 380 21` : dalle 8 du parcours (en plein virage), héros à Y = 2900 sur un toit (Z = 380), caméra inclinée de 21 degrés.
Sur le pont (dalles 15 à 19) : `CADRE="1450 .55"` et 18 degrés. Le parcours, la vue et les briques se règlent dans `ArcTrainCore.h` ; voyage.py en recopie les nombres.
