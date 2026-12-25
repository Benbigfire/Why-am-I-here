# Aperçu et vérification des éléments au sol, sans Unreal

L'eau, le feu, le courant et le vent sont calculés dans `Source/Arcanes/ArcElementsCore.cpp`, sans dépendance au moteur.
`AArcElements` (ArcElements.cpp) rejoue ce calcul chez chaque joueur, applique les dégâts sur le serveur et dessine.

    C="../../Source/Arcanes/ArcElementsCore.cpp ../../Source/Arcanes/ArcMapCore.cpp"
    g++ -O2 -std=c++17 -I../../Source/Arcanes verif.cpp $C -o verif && ./verif      # les règles et le coût
    g++ -O2 -std=c++17 -I../../Source/Arcanes scenes.cpp $C -o scenes
    ./scenes eau /tmp/sc                                                           # eau, feu, eau-feu, courant, vent
    node rendu.js <three.js> /tmp/sc eau /tmp/eau image 20,60,150                   # images fixes
    node rendu.js <three.js> /tmp/sc eau /tmp/eau.mp4 film                          # vidéo

`rendu.js` prend les modèles de `Art/` et le shader du jeu, `Art/source/elements.hlsl` : ce qu'on règle là se voit ici.
Les lumières et les personnages, eux, sont approximatifs.

Dans Unreal : lancer `Art/importer_elements.py` (crée M_Elements), puis `Outils/vitrine.ps1 -Scenes eau,feu,courant,vent`.
Sans ce matériau, le jeu pose de simples flaques en pâte et le signale dans le journal.

Réglages : les constantes en haut de `ArcElementsCore.h` (durées, surface d'eau, vitesse du courant).
