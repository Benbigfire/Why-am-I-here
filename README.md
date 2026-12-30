# Why Am I Here (Unreal Engine 5)

*Vous vous réveillez au fond d'un donjon, entourés de crânes. Aucun souvenir d'être arrivés ici.
D'autres sont venus avant vous. Aucun n'est reparti.*

Jeu d'action coop en vue de haut (style arène isométrique), dark fantasy, avec des éléments qui réagissent entre eux.
Tout est en C++ : l'arène, les personnages et les effets sont construits par le code avec les formes de base du moteur.
**Il n'y a aucune carte ni aucun fichier d'art à créer pour jouer.**

## Ce qu'il y a dans le jeu

- **Menu principal** : solo, même écran, en ligne (héberger ou rejoindre avec une adresse), options (son, musique, bruits de pas, image par image, graphismes,
  plein écran) et quitter, à la souris, au clavier ou à la manette. Les héros autour du feu s'éveillent selon le nombre
  de joueurs. Lancer avec `-ArcSansMenu` pour aller droit au jeu.
- **Menu pause** (Start ou Échap) : reprendre, options ou retour au menu principal. Quand tout le groupe est tombé, l'écran
  « Tu as échoué » propose de recommencer ou de revenir au menu. En ligne, la pause n'arrête pas la partie des autres.
- **Sauvegarde automatique** (en solo) : au début de chaque étage de la tour. « Continuer » au menu principal, ou « Reprendre à l'étage »
  après une défaite, ramène au début de cet étage avec la même map, la classe, le niveau, les sorts, les objets, les reliques,
  les pièces et le score. Une nouvelle partie solo remplace l'ancienne, après confirmation. À plusieurs, rien n'est gardé.
- **Cinématique d'ouverture** : gros plans sur les crânes de ceux venus avant vous, le bassin noir, un grand zoom
  arrière sur le donjon, puis la caméra redescend sur vos héros étendus au sol qui se relèvent. Espace, Échap ou A
  pour la passer ; `Arc_Intro` dans la console pour la revoir.
- **Une tour de cinq étages** : on se réveille au fond et on monte. Égouts engloutis (la pieuvre), Crypte gelée (Micacaël),
  Forge noyée, Galerie des portraits (un gardien chacun), puis le Sommet à ciel ouvert, où attend le dragon. Un étage dure
  3 manches plus son boss. Le boss vaincu, un **escalier** s'ouvre : tout le groupe doit s'y tenir pour monter.
  Chaque étage a sa forme, son décor, ses monstres favoris, et cache un **coffre au trésor**.
- **Carte au trésor** (en haut à droite, M ou Tab pour l'agrandir) : un parchemin aux bords brûlés qui se dessine
  à mesure que le groupe explore, avec un **X rouge** sur le coffre, un chemin en pointillés jusqu'à lui,
  puis jusqu'à l'escalier une fois le boss vaincu.
- **Ambiance sonore** : une musique par étage et une autre pour son boss, un son pour chaque attaque (héros, ennemis, boss),
  des voix (le peintre baragouine, Micacaël demande « Merde ou Noupila ? »), des bruits lointains et rares, propres à l'étage.
  Chaque son a plusieurs prises, tirées comme des cartes : jamais la même deux fois de suite. Quatre styles de bruits de pas au
  choix dans les options. Sources et licences : `Art/sons/LICENCES.md`. À importer une fois dans Unreal avec
  `Art/importer_sons.py` et `Art/importer_musique.py` ; sans import, le jeu garde ses sons fabriqués par le code.

- **4 classes**, chacune avec une attaque de base (clic gauche) et **3 sorts au plus** (Q W E) :
  2 au départ, le 3e au niveau 5. L'attaque de base garde sa forme, seul son élément peut changer. Sorts possibles :
  - **Guerrier** : Taille, Charge, Tourbillon, Marteau lancé, Cri de guerre
  - **Mage** : Trait arcanique, Éclair en chaîne, Nuage d'orage, Boule de feu, Pas de foudre
  - **Clerc** : Masse bénie, Vague, Prière de soin, Marteau sacré, Sanctuaire
  - **Archer** : Tir, Flèche de givre, Flèche explosive, Flèche d'huile, Pluie de flèches
- **Chacun son héros** : à plusieurs, sur le même écran ou en ligne, une classe prise se verrouille pour les autres, avec le nom
  du joueur. Elle se libère s'il part ; sur le même écran, B ou E la rend tant que tout le monde n'a pas choisi.
- **51 améliorations et variantes**, environ 3 par sort. Une amélioration ajoute un pouvoir et se cumule (la salve se répète
  ailleurs, le marteau revient, un ennemi tué explose) ; une variante change le sort (boule de feu : Soleil lent), une seule par sort.
- **Choix de capacité** à chaque niveau, proposé à la fin de la manche : 3 grandes cartes (clic ou touches 1, 2, 3), le jeu est en pause pour tout le groupe.
  Une carte change la façon de jouer (variante, amélioration, sort à échanger, élément) ; les deux autres ajoutent 10 % de dégâts
  à un seul sort, autant de fois qu'on veut (`ArcUpgrades::DamageStep`).
  En coop, le choix se fait tout seul après 45 secondes.
- **Butin** : armes (changent l'élément de ton attaque), armures (changent tes règles : la cuirasse d'acier
  protège mais conduit la foudre et te fait couler), reliques (un sort de plus sur la touche D).
- **Éléments et statuts** qui se combinent sans être scriptés :
  mouillé + foudre = étourdi ; l'eau est toujours à portée de sort ;
  huile + feu = explosion ; froid sur l'eau = plaque de glace sur laquelle on marche ;
  la foudre est un courant : elle court dans l'eau depuis le point frappé et touche ceux qu'elle atteint ; les piliers de métal relaient la foudre ;
  le feu fait fondre la glace, etc.
- **Éléments réels au sol** : l'eau versée s'étale, reste 30 s, puis descend entre les pierres. Le feu tient longtemps sur le bois
  et le tissu, à peine sur la pierre. Le poison ne prend pas sur l'eau. Le vent pousse l'eau, souffle les flammes de la pierre et attise celles du bois.
- **L'eau éteint le feu**, partout : vague, pluie, flaque ou tir d'eau éteignent le sol en feu (celui du dragon aussi)
  et les alliés qui brûlent ; le feu ne prend pas sur l'eau. Un ennemi de feu mouillé ou poussé dans l'eau s'éteint,
  perd au moins 80 % de sa vie (15 % pour un boss) et ne peut plus lancer de feu tant qu'il n'a pas séché.
- **Une map tirée au sort à chaque étage et à chaque partie** : cloisons, passages, fontaines et
  décor des murs (portes, tableaux, bannières, grillages sur le dehors sauf au fond de la tour) changent à chaque fois.
  Environ 1 150 m² par étage, tout est plat, on a pied partout dans l'eau, et tout point peut être rejoint à pied.
- **Monstres** : gobelins, squelettes archers, armures creuses (métal), feux follets (volent à portée d'épée, s'éteignent dans l'eau),
  ogres, et des **mutants des égouts** : le mutant toxique et l'anguillard, qui lance un courant dans l'eau.
- **Boss** à la fin de chaque étage (4e manche) :
  - **La Matriarche des égouts** (étage 1) : pieuvre géante au centre du bassin, elle fait jaillir ses tentacules
    dans l'eau près de vous, crache une encre toxique sur le sol sec (l'eau en protège) et ne remonte à la surface que par moments.
    Tuer ses tentacules la blesse et la force à remonter. La foudre dans l'eau la frappe aussi.
  - **Micacaël** (étage 2) : mi-homme, mi-merde. « Merde ! » lance des bombes puantes (80 %), « Noupila ! » des pots de
    chocolat qui soignent (20 %). Il cogne, et son cri étourdit ceux qui restent dans le cercle. À la moitié de sa vie, il
    devient un caca ailé et furieux : tout va plus vite, et il tourbillonne. Après, la tête lui tourne : c'est le moment de frapper.
  - **Vorgath, Fléau de Cendre** (étage 5, au sommet) : dragon qui tourne dans le ciel en crachant des traînées de feu,
    et qui se pose toutes les 5 à 30 secondes. C'est au sol qu'il est vulnérable ; le geler ou l'étourdir le retient.
  - Ensuite les manches continuent sans fin et les boss reviennent plus forts.
- **Un magasin entre les étages** : le maître de l'étage battu, un marchand escargot s'installe dans sa salle avec quatre
  reliques. Elles n'ajoutent ni sort ni bouton : elles changent la façon de jouer (une roulade qui laisse des flaques, un
  couvercle qui bloque un coup, un cœur de rechange...). Tout le groupe gagne les mêmes pièces en se battant et chacun achète
  pour lui : on s'arrête devant une relique et on maintient A (ou Espace).
- **Couch coop** jusqu'à 4 joueurs sur le même PC, une manette chacun (un seul peut prendre le clavier et la souris).
  Tout le monde partage la même image, la caméra recule pour garder le groupe ; quand il se sépare trop, l'écran se coupe,
  puis se recolle dès qu'on se rejoint.
- **Coop en ligne** jusqu'à 4 joueurs (serveur d'écoute : un joueur héberge, les autres rejoignent).
- **Manette** : le héros vise tout seul l'ennemi le plus pertinent (un cercle le montre). On bouge, on maintient RT pour
  attaquer et on appuie sur un bouton par sort. Le stick droit permet toujours de viser soi-même.
  Option **Sorts automatiques** (menu Options, ou flèche du haut en jeu, pour chaque joueur) : le héros attaque et
  lance aussi ses sorts, il ne reste qu'à bouger et à rouler.
  Les boutons affichés sont ceux de la manette de chaque joueur, **Xbox ou PlayStation** (croix, rond, carré, triangle, L1, R2).
  Une manette PlayStation doit passer par Steam, qui dit au jeu laquelle c'est. Si la détection se trompe : menu Options,
  « Boutons de manette », ou Y / triangle sur l'écran « Qui joue ? » pour sa seule manette.

## Commandes

Sur PlayStation : A = croix, B = rond, X = carré, Y = triangle, LB = L1, LT = L2, RB = R1, RT = R2, Start = Options, Vue = Create (ou Share).

| Action | Clavier / souris | Manette |
|---|---|---|
| Bouger | Clic droit (maintenir pour suivre la souris) | Stick gauche |
| Attaque de base | Clic gauche (maintenir) | RT ou RB (maintenir) |
| Sorts | Q W E (A et Z marchent aussi sur un clavier AZERTY) | X Y B |
| Bouclier du guerrier (tenir : bloquer, juste avant le coup : parer) | S, clic molette ou bouton latéral de la souris | LT |
| Relique | D (ou F) | LB (LT aussi, sauf pour le guerrier) |
| Roulade | Espace | A |
| Viser | Souris | Automatique, ou stick droit |
| Sorts automatiques, oui ou non | | Flèche du haut |
| Choisir un héros ou une carte | Clic, ou 1 2 3 4 | Stick gauche ou flèches, puis A |
| Zoom | Molette | |
| Pause (reprendre, options, menu principal) | Échap | Start (bouton Menu) |
| Carte (grande / petite) | M ou Tab | Flèche du bas |
| Passer la cinématique | Espace, Échap ou Entrée | A ou Start |
| Couch coop : qui joue ? | J | Bouton Vue |
| Rejoindre une partie en cours | | Start, sur une manette libre |
| Menu debug (aller à un boss, stuff au hasard, héros, salle suivante...) | F2 | Start, puis Debug |

Le menu debug agit sur tout le groupe ; pour une sortie publique, `UArcMenu::bWithDebug` à `false` l'enlève.
Raccourcis : F3 mode dieu, F4 monstre au curseur, F5 niveau +1, F6 manche suivante, F7 objet au hasard,
F8 boss Matriarche, F9 boss Vorgath, F12 boss Micacaël, F10 étage suivant. `Arc_Magasin` dans la console ouvre le magasin, avec 1000 pièces. Sans deuxième manette, `Arc_CouchTest` ajoute un joueur qui se promène et se bat seul,
pour voir l'écran se couper et se recoller. Dans la console (touche ² ou `), tape `Arc_Aide` pour toutes les commandes.

## Installer et lancer (Windows)

1. Installe **Unreal Engine 5.9** depuis l'Epic Games Launcher (onglet Unreal Engine, Bibliothèque).
2. Installe **Visual Studio** (Community suffit), version **2022 17.14 ou plus récente**, ou **2026**.
   Dans l'installateur, coche :
   - les charges de travail **« Développement Desktop en C++ »** et **« Développement de jeux en C++ »** ;
   - dans le détail de « Développement de jeux en C++ » : **Programme d'installation Unreal Engine** et un
     **SDK Windows 10 ou 11** (10.0.22621 ou plus récent, 10.0.26100 conseillé) ;
   - avec **Visual Studio 2026 version 18.10 ou plus récente** : dans *Composants individuels*, ajoute aussi
     l'outil **MSVC v14.50 (LTSC)**. L'outil 14.51 n'est pas pris en charge par Unreal 5.9.
   C'est ce qui compile le code.
3. Récupère ce dépôt (le plus simple : **GitHub Desktop** → File → Clone repository → `Why-am-I-here`).
4. Double-clique sur **`Arcanes.uproject`**. Unreal dit que le module *Arcanes* est manquant et propose de le
   reconstruire : réponds **Oui**. La première compilation prend quelques minutes.
5. L'éditeur s'ouvre. Clique sur **Play** (▶). Choisis ta classe avec 1 2 3 4.

Le projet est réglé pour Unreal 5.9. Si tu as une autre version : clic droit sur `Arcanes.uproject` → *Switch Unreal Engine version*.

Si la compilation échoue, ouvre `Saved/Logs/` (ou la fenêtre de sortie) et envoie-moi le message d'erreur :
le code a été écrit sans pouvoir lancer Unreal de mon côté, donc une petite correction au premier essai est possible.

### Optionnel mais recommandé : le matériau lumineux (2 minutes)

Sans ce matériau, tout fonctionne mais les sorts ne « brillent » pas. Avec, les boules de feu, éclairs et flèches
élémentaires deviennent lumineux.

1. Dans le *Content Browser*, crée un dossier **`Arc`** dans *Content*.
2. Clic droit dedans → **Material** → nomme-le **`M_Arc`** et ouvre-le.
3. Clic droit dans le graphe → **VectorParameter**, nomme-le **`Color`** (valeur par défaut blanche) → relie-le à **Base Color**.
4. Clic droit → **ScalarParameter**, nomme-le **`Glow`** (valeur 0).
5. Ajoute un nœud **Multiply** : `Color` × `Glow` → relie le résultat à **Emissive Color**.
6. Sauvegarde. Le jeu le détecte tout seul au prochain Play.

## Jouer avec tes amis

**Tester à plusieurs dans l'éditeur** : à côté du bouton Play, ouvre le menu ⋮ → *Number of Players* : 2,
*Net Mode* : *Play As Listen Server*.

**Créer le jeu à envoyer** : menu *Platforms* → *Windows* → *Package Project*, choisis un dossier.
Zippe le dossier `Windows` obtenu et envoie-le à tes amis (ils n'ont besoin ni d'Unreal ni d'un compte).

**Se connecter** :
1. L'hôte lance le jeu, ouvre la console (touche ² ou `) et tape `Arc_Heberger`.
2. Les amis lancent le jeu, ouvrent la console et tapent `Arc_Rejoindre 192.168.x.x` (l'adresse IP de l'hôte).
3. Par Internet, le plus simple est un réseau privé virtuel gratuit comme **Radmin VPN**, **ZeroTier** ou **Tailscale** :
   tout le monde rejoint le même réseau, puis on utilise l'adresse donnée par ce logiciel.
   Sinon, l'hôte doit ouvrir le port **UDP 7777** sur sa box.

## Images de l'ATH et icônes

Les images sont dans `Art/ath` et `Art/icones`. Pour les mettre dans le jeu (`/Game/Arc/ATH` et `/Game/Arc/Icones`) :
`Outils\ath.ps1 -Importer`. Pour vérifier l'ATH et les cartes : `Outils\essai_ath.ps1 -Classes archer` ou `-Coop`.

## Organisation du code (`Source/Arcanes`)

| Fichier | Rôle |
|---|---|
| `ArcAbilities` | **Données** : classes, sorts, améliorations, objets. Ajouter du contenu = ajouter une entrée ici. |
| `ArcUpgrades` | **Données** : améliorations et variantes, et tirage des trois cartes. |
| `ArcPerkData` / `ArcPerks` | Pouvoirs que les améliorations ajoutent aux sorts, et ce qu'ils font en combat. |
| `ArcTypes` | Éléments, statuts, couleurs, outils d'affichage. |
| `ArcCharacterBase` | Vie, statuts, **règles des éléments**, eau (nager / couler), escalade des rebords. |
| `ArcHero` | Héros joué : caméra de haut, sorts (`ExecuteAbility`), niveaux, équipement. |
| `ArcMonster` | Table des monstres et leurs coups (alerte au sol puis frappe). |
| `ArcPackCore` / `ArcPack` | Comportement de groupe : rangs autour des héros, contournement, distraits, monstre caché, caractère de chacun. Sans Unreal, mesuré par `Outils/ApercuIA`. |
| `ArcBosses` | La Matriarche et Vorgath. |
| `ArcMicacael` | Micacaël, ses deux phases, ses bombes puantes et ses pots de chocolat. |
| `ArcPeintre` / `ArcPeintures` / `ArcGalerie` | Le peintre de l'étage 4 : le déroulement du combat ; le cavalier, le Cri et la copie ; le balcon, les toiles et la caméra qui suit le jet. |
| `ArcProjectile` | Flèches, boules de feu, marteaux, crachats. |
| `ArcElements` | Eau, feu, glace, courant et vent au sol : grille légère de `ArcElementsCore`, rejouée chez chaque joueur (`Outils/ApercuElements`). |
| `ArcZone` | Zones au sol : huile, glace des bassins, poison, orage, pluie de flèches, sanctuaire, tentacules. |
| `ArcWater` | Plans d'eau des bassins : on y nage ou on y coule. |
| `ArcRules` | Règles du monde : chaînes de foudre, explosions d'huile, effet des éléments sur le décor. |
| `ArcArena` | Pose dans le monde le plan de `ArcMapCore` : collisions, décor, eau, lumière ; ambiance de chaque étage. |
| `ArcMapCore` | Génération des maps et chemins des monstres, sans Unreal (vérifiable avec `Outils/ApercuMap`). |
| `ArcIntro` | Cinématique d'ouverture (plans de caméra, sous-titres, réveil des héros). |
| `ArcSound` / `ArcSons` | Jouer un son par son nom (table `ArcSonsTable.inl`), bruits de pas ; sons fabriqués par le code en secours. |
| `ArcVoix` | Qui fait quel bruit : attaques des héros, des monstres et des boss, pas lourds, voix, morts. |
| `ArcAmbiance` | Musique de l'étage et du boss, bruits lointains, réverbération. |
| `ArcStairs` | Escalier vers l'étage suivant. |
| `ArcShop` / `ArcHUDShop` | Le marchand et son étal entre deux étages ; les prix, les fiches et la bourse à l'écran. |
| `ArcShopCore` | Place du magasin, stock, prix et pièces gagnées, sans Unreal (vérifiable avec `Outils/ApercuMagasin`). |
| `ArcRelics` | **Données** : les reliques du marchand et leurs effets. |
| `ArcGameMode` / `ArcGameState` | Manches, boss, étages, trésor, butin, défaite, réseau des effets et des sons. |
| `ArcSave` | La partie sauvegardée : ce qui est gardé, le fichier, son numéro de version et sa copie de secours. |
| `ArcCouch` / `ArcCouchFrame` / `ArcHUDCouch` | Couch coop : qui joue avec quelle manette, caméra de groupe et écran coupé, panneaux des joueurs. Cadrage vérifié sans Unreal : `Outils/VerifCouch`. |
| `ArcPad` / `ArcPadCore` | Boutons à l'écran selon la manette (Xbox ou PlayStation), lue auprès de Windows et de Steam. Lecture vérifiée sans Unreal : `Outils/VerifManette`. Essai : `arc.Boutons 2` (PlayStation) ou `3` (une place sur deux). |
| `ArcSage` / `ArcSageQueteCore` | La quête du sage caché : moitiés à trouver, à assembler sur le tapis, trois socles, la tête de pierre qui s'ouvre, l'antre. Phrases : `[sage]` dans `quetes.txt` et `dialogues.txt`. Vérifiée sans Unreal : `Outils/VerifSage`. Essai : `essai_ath.ps1 -Classes sage`. |
| `ArcPlayerController` / `ArcHUD` | Contrôles (souris et manette) et interface (dont la carte au trésor). |

**Ajouter une capacité** : dans `ArcAbilities.cpp`, crée un `FArcAbility` avec une forme existante
(`Projectile`, `Melee`, `Cone`, `Nova`, `Dash`, `Chain`, `Zone`, `Heal`, `Leap`, `BackLeap`, `Blink`)
et ses paramètres (élément, dégâts, zone laissée...). Une nouvelle forme = un `case` dans `AArcHero::ExecuteAbility`.

**Ajouter une classe** : copie un bloc de classe dans `BuildClasses()` (attaque de base, sorts, deux sorts de départ) et ajoute ses améliorations dans `ArcUpgrades.cpp`,
puis donne-lui une silhouette dans `AArcHero::BuildBody`.

**Ajouter un objet** : une ligne `Item(...)` dans `BuildItems()` avec ce qu'il change sur le kit du héros.
