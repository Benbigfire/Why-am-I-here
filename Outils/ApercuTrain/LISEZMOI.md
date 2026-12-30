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
    g++ -I../../Source/Arcanes camera.cpp -o /tmp/cam ; g++ -std=c++17 -I../../Source/Arcanes mesures.cpp ../../Source/Arcanes/ArcMapCore.cpp ../../Source/Arcanes/ArcShopCore.cpp -o /tmp/mesures
    CADRE="1400 .8" python3 voyage.py image.png 25 0 380 16 1280 12     # dalle 25 du parcours, héros à Y = 0 sur un toit (Z = 380), caméra à 16 degrés, 1280 px, 12 rayons
    LOIN=1 python3 voyage.py image.png 2.5 -7081 0 21 1280 12           # le plan d'ouverture ; LOIN="x y z lacet inclinaison" : un œil au choix
    GARE=-2000 ...                                                      # avec une gare, le milieu du quai à Y = -2000
Sur le pont (dalles 44 à 48) : `CADRE="1450 .55"`. Partout, 16 degrés. Le parcours, la vue et les briques se règlent dans `ArcTrainCore.h` ; mesures.cpp les donne à voyage.py.

## La vallée derrière le train
Cinq images qui se répètent (`Art/fond/T_Fond_*.png`), superposées, chacune à sa vitesse. Places et vitesses : `ArcTrain::Fonds` dans `ArcTrainCore.h` ; elles doivent garder la même longueur, le même haut et le même bas que `COUCHES` dans `Art/source/fond.py`.

    python3 ../../Art/source/fond.py ../../Art/fond 4096 24            # les refaire (environ 30 s) ; ajouter un nom (nuages, loin, mesas, vallee, pres) pour une seule
    g++ -O2 -std=c++17 -I../../Source/Arcanes fonds.cpp -o /tmp/fonds && /tmp/fonds   # aucun saut, poussière sous le plancher
    PORTEE=legere python3 voyage.py …                                 # la petite machine (moins de dalles, brume plus proche) ; PORTEE=avant : l'ancien rendu ; HAUT=.625 : 1280 x 800 ; FOV=78
    PORTE=1 python3 voyage.py …                                       # la petite porte du wagon-prison ouverte
Dans Unreal : `Art/importer_fonds.py` (matières `M_Fond` et `M_Ciel`, et les cinq images), puis les dalles `desert_*` à réimporter. `arc.TrainFlou 0` enlève le flou de vitesse.
Le ciel et son gros soleil se calculent d'après la direction du regard : couleurs dans `Art/source/ciel.py`, place du soleil dans `ArcTrain::SunSide`, `SunUp`, `SunSize`. voyage.py s'en sert aussi.
Avec le trait et les tons du jeu : `BD=.35` (exposition, à peu près celle du jeu ; demande OpenEXR). `BANDIT="2.4 2.9 1.5 .4"` : manteaux éclaircis comme `AArcBandit::Lighten` (revolver, fusil, dynamite, lueur).
