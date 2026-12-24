# Le musicien, sans Unreal

    S=../../Source/Arcanes
    g++ -O1 -std=c++17 -I$S apercu.cpp $S/ArcMonsterAnimCore.cpp $S/ArcHeroPose.cpp -o apercu
    ./apercu poses 0 > p0.json ; node ../ApercuParade/rendu.js planche <three> poses.jpg p0.json    # 0 à 6
    ./apercu film > f.json     ; node rendu.js film <three> musicien.mp4 f.json

Les gestes et les modèles sont ceux du jeu ; le mouvement des notes, de la piñata et des bonbons est refait à la main.
Demande `playwright`, `three` et `ffmpeg`.
