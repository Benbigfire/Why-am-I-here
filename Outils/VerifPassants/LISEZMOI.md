# Passants, vautours et petites bêtes de la grande carte

`verif.cpp` fait vivre tout ce monde sur la vraie carte, sans Unreal, avec le code du jeu (`Source/Arcanes/ArcPassantCore.h`) : personne dans un mur ni sous le sol, chacun se relève après un coup, les vautours savent se poser. La commande de compilation est en tête du fichier. À relancer après un changement de la carte ou des réglages.

- Banque des habitants : tableau `ArcPassant::Bank`. Un nom de code ne change jamais, les quêtes s'en servent. Les huit premiers sont les passants.
- Nombre de passants dans un quartier : `FQuarter::Crowd`.
- Modèles : `Art/source/ouest.py` (habitants) et `Art/source/train.py` (`faune_*`).
- Dans Unreal : `.\Outils\essai_ath.ps1 -Classes ouest`.
- Chemins : `ArcCheminCore.h`. Ils suivent tout seuls les rues du plan (`P.Street`) ; un sentier jusqu'à chaque porte évite qu'on coupe à travers le sable.
- Places à l'église et au cimetière : `I.Place(...)` dans un intérieur ; une par « tombe » du plan, sans rien ajouter. `ArcPassant::Vacant` garde toujours quelqu'un à chaque endroit.
