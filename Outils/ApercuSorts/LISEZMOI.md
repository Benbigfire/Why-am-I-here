# Essai des améliorations de sorts, sans Unreal

La vraie table du jeu (`ArcAbilities.cpp`, `ArcUpgrades.cpp`) est compilée ici avec un tout petit faux moteur (`faux-unreal`).
Les combats sont une version simplifiée : vue de dessus, sans murs, un seul héros. Ils servent à comparer deux versions entre elles.

    A=../../Source/Arcanes
    g++ -O2 -pthread -std=c++20 -Ifaux-unreal -I$A essai.cpp $A/ArcAbilities.cpp $A/ArcUpgrades.cpp faux-unreal/ArcTypesFaux.cpp -o essai
    ./essai                 # la table : textes assez courts, préalables, cartes proposées pendant 4000 parties
    ./essai compare 300     # 300 manches avec et sans chaque amélioration : durée, dégâts subis
    ./essai sorts 200 clerc # force de chaque sort d'une classe : temps de combat gagné avec lui (sans classe : toutes)
    ./essai degats 60       # ce que rapporte une carte de dégâts selon sa taille (ArcUpgrades::DamageStep)
    ./essai tours 60        # 18 cartes d'affilée : force gagnée selon ce que le joueur choisit
    ./essai climb 150       # hill climb : essaie les valeurs voisines, garde la plus proche de la force voulue (20)

Le hill climb propose des valeurs ; elles se reportent à la main dans `ArcUpgrades.cpp`. Les réglages essayés sont dans `Knobs()`.
Si un pouvoir change dans `ArcPerks.cpp`, il faut aussi le changer dans `essai.cpp`.

Pour voir un pouvoir dans Unreal : `.\Outils\vitrine.ps1 -Scenes echo_givre,soleil_lent -Dossier sorts -Zoom 1 -Film`.

## Lisibilité (24 décembre 2026)

Les recharges, la taille et la portée de nos sorts passent par `Source/Arcanes/ArcLisible.h` (`SpellRate`, `SpellSize`, `AreaRadius`), l'essai aussi. `SpellRate` et le rattrapage des dégâts (`ArcBalance::SpellPower`, fait par l'équilibrage) doivent rester l'inverse l'un de l'autre. L'orage et la pluie de flèches ont une vraie zone (`SkyRadius`), montrée par le nuage, son ombre et ce qui tombe. Les autres sorts posés (sanctuaire, sang, fiesta...) s'accrochent aux personnages : l'essai les suit aussi.
