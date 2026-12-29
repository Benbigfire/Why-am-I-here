# Vorgath au sol et son souffle, sans Unreal

Les décisions du dragon, la forme de ses attaques et le jet de feu sont dans `Source/Arcanes/ArcVorgathCore.cpp`, sans aucune
dépendance au moteur. Les joueurs sont simulés (`joueurs.h`) : c'est une approximation du jeu, pas le jeu.

    S=../../Source/Arcanes
    g++ -O2 -std=c++17 -pthread -I$S verif.cpp $S/ArcVorgathCore.cpp $S/ArcMapCore.cpp -o verif
    ./verif 20        # 20 salles : attaques reçues selon la façon de jouer, avant et maintenant ; blocages ; justesse du jet

    g++ -O2 -std=c++17 -I$S film.cpp $S/Arc{VorgathCore,MapCore,MonsterAnimCore,HeroPose,ElementsCore}.cpp -o film
    ./film 104 4 > film.json                              # graine de la salle, hasard du combat
    node rendu.js <dossier de three> film.json film vorgath.mp4          # tout le film ; ajouter « 0 280 » pour une tranche
    node rendu.js <dossier de three> film.json image essai 400,549       # quelques images : essai-400.jpg, essai-549.jpg

Le rendu demande three (`npm i three`), playwright avec Chromium, et ffmpeg.

`verif` échoue si le jet oublie un point de la zone annoncée, touche dehors ou avant de passer, si l'annonce ou le feu passe
dans la salle voisine, si Vorgath reste planté plus de 3 secondes au sol, ou si la caméra perd un héros, ou le cache derrière la barre de vie, en montrant la tête du dragon (`Source/Arcanes/ArcBossFrame.h`).
Un mot de plus à `film` garde l'ancienne caméra, pour comparer.

Réglages : en haut de `ArcVorgathCore.h` (temps au sol, vitesses, portées, alertes). Les dégâts sont dans `ArcBossCore.h`
(`Strike` et `TickBreath`). Une alerte changée ici suit toute seule dans l'animation et dans l'annonce au sol.
