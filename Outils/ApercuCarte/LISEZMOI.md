# La carte, sans Unreal

`carte.cpp` vérifie la carte du jeu (`Source/Arcanes/ArcCarteCore.cpp`) et prépare ses pages ; `page.js` les dessine en PNG, comme dans le jeu.
Depuis la racine du dépôt :

    S=Source/Arcanes; mkdir -p /tmp/carte
    g++ -O2 -std=c++20 -Wall -Wextra -Wshadow -I$S Outils/ApercuCarte/carte.cpp $S/ArcCarteCore.cpp $S/ArcMapCore.cpp $S/ArcElementsCore.cpp -o /tmp/apercu_carte
    /tmp/apercu_carte /tmp/carte
    node Outils/ApercuCarte/page.js /tmp/carte <Roboto-Bold.woff2>      # demande playwright

À relancer quand le plan de la ville change (ArcVilleCore.h) : chaque lieu doit garder son nom, sur la carte ou dans la liste.

## Ajouter un lieu

- Un bâtiment (`P.House`) ou un décor connu (puits, château d'eau, éolienne...) arrive seul, avec l'icône de son genre (`HouseKinds`, `ItemKinds`).
- `P.Icone("id", "campement")` : donne une icône à un `P.Lieu`, ou change celle d'un `P.House`.
- `P.Secret("id")` : absent de la carte jusqu'à ce que le héros soit à moins de 4,5 m.
- Une icône neuve : une ligne dans `Art/icones/source/carte.py`, puis `python3 Art/icones/source/carte.py <nom>` (bpy et pillow), puis `Outils/ath.ps1 -Importer` sur le PC.
