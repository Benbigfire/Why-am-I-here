# Régler l'expérience et les vagues, sans Unreal

Les règles sont dans `Source/Arcanes/ArcBalanceCore.h` (réglages : `FTuning`). Cet outil joue des tours entières avec elles,
sur les vraies maps et avec le vrai comportement des ennemis. Les coups des héros sont simplifiés, et les boss ne sont pas joués :
seule leur expérience compte. C'est une approximation du jeu, pas le jeu.

    g++ -O2 -std=c++17 -pthread -I../../Source/Arcanes equilibre.cpp ../../Source/Arcanes/ArcPackCore.cpp ../../Source/Arcanes/ArcMapCore.cpp -o equilibre
    ./equilibre calibrer    # doit rester proche de l'essai en jeu du 23 décembre : 357 s, environ 3 500 points de vie perdus
    ./equilibre comparer    # avant et maintenant, manche par manche, à 1, 2 et 4 héros
    ./equilibre grimper     # hill climb : 3 000 versions en moins d'une minute, les meilleures départagées en combat

Ce que cherche le hill climb est écrit dans `Judge` : 20 à 30 % d'ennemis en moins aux deux premiers étages, montée sans grosse
marche, jamais plus d'un niveau par manche, héros aussi forts qu'avant devant chaque boss, combats ni plus longs ni plus durs.

Hypothèse : une carte rend un héros 12 % plus fort (`NewCard`, mesuré sur les améliorations de sorts en manches simulées), contre
6 % avant (`OldCard`). `./equilibre niveaux` compare les dégâts par niveau : 5 % garde à peu près la force d'avant devant les boss.
Le magasin n'est pas compté.
Les valeurs des ennemis et la table des apparitions sont recopiées du jeu en haut du fichier : les tenir à jour.
