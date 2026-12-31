# Confort et récompenses de combat

Règles et valeurs : `Source/Arcanes/ArcConfortCore.h` (sans Unreal). Côté jeu : `ArcConfort.cpp` (réglages, vibration), `ArcHUDConfort.cpp` (vie basse, flèches, conseils, explications des options), `ArcMenu.cpp` (page Confort), `ArcRoster.cpp` (liste des personnages, au lieu de parcourir tout le niveau).

- `essais.cpp` compare les valeurs possibles, `resultats.txt` garde ses résultats. Ce sont des simulations, pas des parties.
- `verif.cpp` contrôle les règles : `g++ -std=c++17 -I Source/Arcanes Outils/VerifConfort/verif.cpp -o /tmp/vc && /tmp/vc`
- `images.py` dessine les nouvelles pièces sur de vraies captures, aux places du code. Ce n'est pas une capture du jeu.

Les réglages sont gardés dans GameUserSettings.ini, section `Arc.Confort`. Pour revoir les conseils du début : remettre `Repères` à Oui.

À regarder dans Unreal : images par seconde avant et après, texte très grand sur les cartes et la fiche, les douze lignes de la page Confort, vibration, trois claviers, combo et esquive parfaite.
