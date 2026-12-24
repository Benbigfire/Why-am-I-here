# Régler l'expérience et les vagues, sans Unreal

Les règles sont dans `Source/Arcanes/ArcBalanceCore.h` (réglages : `FTuning`). Cet outil joue des tours entières avec elles,
dans les vraies salles et avec le vrai comportement des ennemis. Les coups des héros sont simplifiés, et les boss ne sont pas joués :
on compare seulement la force des héros à leur vie. C'est une approximation du jeu, pas le jeu.

    g++ -O2 -std=c++17 -pthread -I../../Source/Arcanes equilibre.cpp ../../Source/Arcanes/ArcPackCore.cpp ../../Source/Arcanes/ArcMapCore.cpp -o equilibre

    ./equilibre             # les 20 salles à 1, 2 et 4 héros, comparées à la partie du 23 décembre (30 s)
    ./equilibre grimper 6   # hill climb : 1 000 versions par la formule, les meilleures départagées en combat (1 à 2 minutes)

Une manche = une salle : quatre salles, puis le boss. Chaque salle donne exactement un niveau à tous les héros. Les courbes sont
réglées en « profondeur » (`Depth`), qui ne dépend pas du nombre de salles par étage. Ce que cherche le hill climb est dans `Judge`.

Hypothèses : une carte rend un héros 12 % plus fort (`NewCard`, mesuré sur les améliorations de sorts en manches simulées), contre
6 % avant ; le magasin n'est pas compté.
Les valeurs des ennemis et la table des apparitions sont recopiées du jeu en haut du fichier : les tenir à jour.

Le 24 décembre, Benjamin a demandé beaucoup moins d'ennemis : `RoomShare` est passé de 0,75 à 0,45 à la main, 40 % en dessous de ce que
vise `Judge`. Ne pas reprendre le résultat de `grimper` sans abaisser d'abord ses cibles d'ennemis.
