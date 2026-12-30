# Vérifier la table de fabrication sans Unreal

```
g++ -O2 -std=c++20 -I../../Source/Arcanes verif.cpp ../../Source/Arcanes/ArcTableCore.cpp ../../Source/Arcanes/ArcTableEcran.cpp -o /tmp/verif_table
mkdir -p /tmp/ecrans && /tmp/verif_table /tmp/ecrans && python3 apercu.py /tmp/ecrans
```

Contrôle les formes reconnues, les chiffres, le maillage, les gestes à la souris et à la manette, puis dessine l'écran en PNG.
Dans Unreal : `.\Outils\essai_ath.ps1 -Classes table`. Pour changer une forme ou un chiffre : `ArcTableCore.cpp`.
