# Régler l'expérience et les vagues, sans Unreal

Les règles sont dans `Source/Arcanes/ArcBalanceCore.h` (réglages : `FTuning`). Cet outil joue des tours entières avec elles,
dans les vraies salles et avec le vrai comportement des ennemis. Les coups des héros sont simplifiés, et les boss ne sont pas joués :
leur durée se mesure en jeu, par le robot. C'est une approximation du jeu, pas le jeu.

    g++ -O2 -std=c++17 -pthread -I../../Source/Arcanes equilibre.cpp ../../Source/Arcanes/ArcPackCore.cpp ../../Source/Arcanes/ArcMapCore.cpp -o equilibre

    ./equilibre             # les 20 salles à 1, 2 et 4 héros, comparées à la partie du 23 décembre (30 s)
    ./equilibre grimper 6   # hill climb : 1 000 versions par la formule, les meilleures départagées en combat (1 à 2 minutes)

Une manche = une salle : quatre salles, puis le boss. Chaque salle donne exactement un niveau à tous les héros. Les courbes sont
réglées en « profondeur » (`Depth`), qui ne dépend pas du nombre de salles par étage. Ce que cherche le hill climb est dans `Judge`.

Hypothèses : une carte rend un héros 3 % plus fort (`NewCard`, mesuré avec `Outils/ApercuSorts`, `./essai tours 60`), contre
6 % avant ; le magasin n'est pas compté.
Les valeurs des ennemis et la table des apparitions sont recopiées du jeu en haut du fichier : les tenir à jour.

Le 24 décembre, Benjamin a demandé beaucoup moins d'ennemis : `RoomShare` est passé de 0,75 à 0,45 à la main, 40 % en dessous de ce que
vise `Judge`. Ne pas reprendre le résultat de `grimper` sans abaisser d'abord ses cibles d'ennemis.

## Les bandits de l'Ouest

`ouest.cpp` compare un même combat (banque ou rue du village) avant et après les réglages « 8. Bandits de l'Ouest » : durée, balles qui
touchent, vie perdue. Commande en haut du fichier. Le 30 décembre, vie 135 %, dégâts 85 %, précision 50 % : de 30 à 40 s à la banque.
