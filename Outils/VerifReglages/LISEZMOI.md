# Vérifier les réglages

Benjamin change le jeu sans code dans Unreal : Modifier > Paramètres du projet > Why Am I Here (`ArcReglages.h`).

    python3 Outils/VerifReglages/verif.py

Compile `ArcReglages.cpp` sans Unreal et vérifie que les valeurs de départ des pages sont exactement celles du jeu.
À relancer après toute valeur changée dans un `*Core.h` ou dans `BuildDefs` (`ArcMonster.cpp`) : il faut alors changer aussi `ArcReglages.h`.

## Reprendre les changements de Benjamin

- `MesReglages/mes-reglages.txt` : ce qui diffère du départ, ses notes, puis un bloc « POUR CLAUDE » au format .ini.
- `MesReglages/journal.txt` : chaque changement, avec sa date, l'ancienne et la nouvelle valeur.
- Pour l'appliquer à une autre version, recopier le bloc dans `Config/DefaultGame.ini` (remplacer une clé déjà présente).
  Pour en faire le nouveau départ, écrire la valeur dans le `*Core.h` et dans `ArcReglages.h`, et retirer la clé du .ini.
- Une valeur présente dans `Config/DefaultGame.ini` l'emporte toujours sur celle du code.
