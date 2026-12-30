# L'arbre de compétences, en images

Les petits films que montre l'arbre du jeu, faits sans Unreal. L'arbre lui-même : `Source/Arcanes/ArcArbreCore.h` (règles et textes), `ArcHeroArbre.cpp` (points, sorts), `ArcVoie.cpp` (passifs, grands pouvoirs), `ArcHUDArbre.cpp` (écran). `ecran.py` dessine la maquette acceptée, pas le jeu.

    S=../../Source/Arcanes
    g++ -O1 -std=c++17 -I$S film.cpp $S/ArcMonsterAnimCore.cpp $S/ArcHeroPose.cpp -o film && ./film > f.json
    node rendu.js film <three> <dossier> f.json [première image] [dernière]    # à lancer en plusieurs morceaux en même temps
    python3 planches.py <dossier>                                             # les planches du jeu, Art/icones/films, puis Outils/ath.ps1 -Importer
    python3 ecran.py <Roboto-Bold.ttf> <dossier des captures> <dossier> arbre.mp4

`film.cpp` place les héros et les ennemis (vrais modèles, vrais gestes). `rendu.js` ajoute les effets, refaits à la main.
`ecran.py` dessine l'arbre et le panneau autour des petits films. Demande `playwright`, `three`, `ffmpeg` et `Pillow`.

Les 28 capacités ont leur film, 48 images, 4 secondes. Pour en refaire un : sa scène dans `film.cpp` (0 à 5) ou `scenes.h` (8 à 29, effets compris), `node rendu.js planches <three> <dossier> f.json <scène>`, puis `planches.py`. Le jeu n'en charge qu'un à la fois, 2 Mo.
