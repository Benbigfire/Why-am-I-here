# Les cinématiques, filmées sans Unreal

`film.cpp` calcule chaque image avec le code du jeu (salle, poses, caméras, textes) ; `rendu.js` la dessine avec les modèles de `Art/`. Les commandes sont en haut de chaque fichier. Lumières et désert sont approximatifs.

- `film boss 2` : la présentation du Maître de forge. Textes : `Content/Arc/Textes/boss.txt`. Plans : `Present` dans `ArcCineCore.h`. Taille, recul et geste de chacun : `Roles` dans `ArcBossCineCore.h`.
- `film train` : les premiers cavaliers. Plans : `ArcTrainCineCore.h`.
- `film verif 60` : 60 salles par boss, aucun pilier devant la caméra, et la caméra reste dans la salle.
- Textes, durées, passer une scène : `../VerifCine/verif.cpp`.

Écrire une nouvelle cinématique dans le jeu : le mode d'emploi est en haut de `Source/Arcanes/ArcCine.h`.
