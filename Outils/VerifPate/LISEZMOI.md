# Vérification de la pâte

Contrôle `Source/Arcanes/ArcPateCore.h` sans Unreal : places des restes sur la grande carte, couleurs visibles, boules qui tombent et filent dans le sac, tas qui devient un pont.

    S=../../Source/Arcanes
    g++ -O2 -std=c++20 -Wall -Wextra -I$S verif.cpp $S/ArcMapCore.cpp $S/ArcElementsCore.cpp -o /tmp/verif_pate
    /tmp/verif_pate            # ou /tmp/verif_pate /tmp/p : écrit aussi /tmp/p_pont.ppm et /tmp/p_restes.ppm

À relancer après tout changement du plan de la carte. Dans Unreal : `.\Outils\essai_ath.ps1 -Classes pate`.
