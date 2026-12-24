# Régler l'expérience et les vagues, sans Unreal

Les règles sont dans `Source/Arcanes/ArcBalanceCore.h` (réglages : `FTuning`). Cet outil joue des tours entières avec elles,
sur les vraies maps et avec le vrai comportement des ennemis. Les coups des héros sont simplifiés, et les boss ne sont pas joués :
seule leur expérience compte. C'est une approximation du jeu, pas le jeu.

    g++ -O2 -std=c++17 -pthread -I../../Source/Arcanes equilibre.cpp ../../Source/Arcanes/ArcPackCore.cpp ../../Source/Arcanes/ArcMapCore.cpp -o equilibre
    ./equilibre calibrer    # doit rester proche de l'essai en jeu du 23 décembre : 357 s, environ 3 500 points de vie perdus
    ./equilibre comparer    # salles, et version à 3 manches du 24 décembre, par rapport à avant, à 1, 2 et 4 héros
    ./equilibre grimper     # hill climb : 1 000 versions en moins d'une minute, les meilleures départagées en combat

Une manche = une salle : quatre salles, puis le boss. Chaque salle donne exactement un niveau à tous les héros. Les courbes sont
réglées en « profondeur » (`Depth`), qui ne dépend pas du nombre de salles par étage. Ce que cherche le hill climb est dans `Judge`.

Hypothèses : une carte rend un héros 12 % plus fort (`NewCard`, mesuré sur les améliorations de sorts en manches simulées), contre
6 % avant (`OldCard`) ; le magasin n'est pas compté ; les combats sont simulés sur les anciens étages ronds, plus grands que les salles.
Les valeurs des ennemis et la table des apparitions sont recopiées du jeu en haut du fichier : les tenir à jour.
