# L'arbre de compétences, en images

Maquette : rien de tout ça n'est encore dans le jeu.

    S=../../Source/Arcanes
    g++ -O1 -std=c++17 -I$S film.cpp $S/ArcMonsterAnimCore.cpp $S/ArcHeroPose.cpp -o film && ./film > f.json
    node rendu.js film <three> <dossier> f.json [première image] [dernière]    # à lancer en plusieurs morceaux en même temps
    python3 ecran.py <Roboto-Bold.ttf> <dossier des captures> <dossier> arbre.mp4

`film.cpp` place les héros et les ennemis (vrais modèles, vrais gestes). `rendu.js` ajoute les effets, refaits à la main.
`ecran.py` dessine l'arbre et le panneau autour des petits films. Demande `playwright`, `three`, `ffmpeg` et `Pillow`.
