# Le pistolero, sans Unreal

    S=../../Source/Arcanes
    g++ -O1 -std=c++20 -I$S apercu.cpp $S/ArcHeroPose.cpp -o /tmp/apercu
    for i in 0 1 2 3 4 5 6; do /tmp/apercu $i > /tmp/p$i.json; done
    node ../ApercuParade/rendu.js planche <dossier de three> /tmp/gestes.jpg /tmp/p?.json

Les gestes et le modèle sont ceux du jeu ; les couleurs et la lumière ne le sont pas.
