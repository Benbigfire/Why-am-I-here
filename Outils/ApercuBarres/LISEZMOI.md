# Barres de vie des boss

- `Art/barres_boss/source/barres.py` : dessine les images dans Blender (`pip install bpy pillow`, puis `python barres.py vorgath`, `--brouillon` pour aller vite).
- `Art/barres_boss/source/places.py` : écrit la place de chaque image dans `Source/Arcanes/ArcBossBarData.inl`. À relancer après `barres.py`.
- `Source/Arcanes/ArcBossBarCore.*` : les mouvements, en C++ pur. `ArcHUDBoss.cpp` les dessine dans le jeu.
- `Outils/ath.ps1 -Importer` importe les images dans `/Game/Arc/Boss`. Sans elles, le jeu garde l'ancienne barre rouge.

## Aperçu sans Unreal

    g++ -std=c++17 -O1 -ISource/Arcanes Outils/ApercuBarres/apercu.cpp Source/Arcanes/ArcBossBarCore.cpp -o /tmp/apercu_barres
    python Outils/ApercuBarres/apercu.py 1 fond.png apercu.mp4      (1 Matriarche, 2 Micacaël, 3 forge, 4 Conservateur, 5 Vorgath)

Dans le jeu : `Arc_Boss pieuvre/micacael/forge/conservateur/dragon`, ou `Outils\essai_ath.ps1 -Classes boss` pour des photos automatiques.
