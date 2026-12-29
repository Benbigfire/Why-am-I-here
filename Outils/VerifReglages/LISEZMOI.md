# Vérifier les réglages

Benjamin change le jeu sans code dans Unreal : Modifier > Paramètres du projet > Why Am I Here (`ArcReglages.h`).

    python3 Outils/VerifReglages/verif.py

Compile `ArcReglages.cpp` sans Unreal et vérifie que les valeurs de départ des pages sont exactement celles du jeu.
À relancer après toute valeur changée dans un `*Core.h` ou dans `BuildDefs` (`ArcMonster.cpp`) : il faut alors changer aussi `ArcReglages.h`.

## Les boss en pleine partie

Dans le jeu : pause (ou F2), « Régler les boss ». Mêmes réglages que les pages 04 à 09 (`ArcReglagesEnJeu`, dessin dans `ArcHUDReglages.cpp`).

- Un réglage de boss ajouté, renommé ou changé dans `ArcReglages.h` : relancer `python3 Outils/VerifReglages/table.py`, qui réécrit `ArcReglagesTable.inl`.
- Lancé depuis Unreal ou l'icône du PC, le jeu enregistre au même endroit que les pages d'Unreal, journal compris.
- Jeu empaqueté (Steam Deck) : enregistré dans les options du joueur, section `Arc.Boss`, et en texte dans `Saved/MesReglages/mes-reglages-boss.txt`.
  La touche C (X à la manette) copie ce texte. Si une nouvelle version livre une autre valeur pour un réglage, c'est la sienne qui vaut.

## Reprendre les changements de Benjamin

- `MesReglages/mes-reglages.txt` : ce qui diffère du départ, ses notes, puis un bloc « POUR CLAUDE » au format .ini.
- `MesReglages/journal.txt` : chaque changement, avec sa date, l'ancienne et la nouvelle valeur.
- Pour l'appliquer à une autre version, recopier le bloc dans `Config/DefaultGame.ini` (remplacer une clé déjà présente).
  Pour en faire le nouveau départ, écrire la valeur dans le `*Core.h` et dans `ArcReglages.h`, et retirer la clé du .ini.
- Une valeur présente dans `Config/DefaultGame.ini` l'emporte toujours sur celle du code.
