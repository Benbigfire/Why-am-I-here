# Arène des Arcanes (Unreal Engine 5)

Jeu d'action coop en vue de haut (style arène isométrique), dark fantasy, avec des éléments qui réagissent entre eux.
Tout est en C++ : l'arène, les personnages et les effets sont construits par le code avec les formes de base du moteur.
**Il n'y a aucune carte ni aucun fichier d'art à créer pour jouer.**

## Ce qu'il y a dans le jeu

- **4 classes**, chacune avec une attaque de base (clic gauche) et 4 sorts (Q W E R) :
  - **Guerrier** : Taille, Charge, Tourbillon, Marteau lancé, Cri de guerre
  - **Mage** : Trait arcanique, Éclair en chaîne, Nuage d'orage, Boule de feu, Pas de foudre
  - **Clerc** : Masse bénie, Vague, Prière de soin, Marteau sacré, Sanctuaire
  - **Archer** : Tir, Flèche de givre, Flèche explosive, Flèche d'huile, Pluie de flèches
- **Améliorations** à chaque niveau (choix entre 2, touches 1 et 2), qui changent l'effet des sorts.
- **Butin** : armes (changent l'élément de ton attaque), armures (changent tes règles : la cuirasse d'acier
  protège mais conduit la foudre et te fait couler), reliques (un sort de plus sur la touche D).
- **Éléments et statuts** qui se combinent sans être scriptés :
  mouillé + foudre = étourdi ; étourdi, gelé ou en armure dans l'eau profonde = tu coules ;
  huile + feu = explosion ; froid sur l'eau = plaque de glace sur laquelle on marche ;
  la foudre dans l'eau électrifie tout le canal ; les piliers de métal relaient la foudre ;
  le feu fait fondre la glace, la pluie éteint le feu, etc.
- **Arène des égouts engloutis** : bassin central profond, canaux, marais avec pont de bois entre deux remparts,
  chemin de ronde surélevé, salle en ruine avec flaques d'huile, jardin mort. On escalade les rebords bas automatiquement.
- **Monstres** : gobelins, squelettes archers, armures creuses (métal), feux follets (s'éteignent dans l'eau),
  ogres, et des **mutants des égouts** : le mutant toxique empoisonne l'eau, l'anguillard l'électrifie.
- **Boss** toutes les 5 manches :
  - **La Matriarche des égouts** (manche 5) : pieuvre géante au centre du bassin, elle fait jaillir ses tentacules
    dans l'eau près de vous, empoisonne les égouts et ne remonte à la surface que par moments.
    Tuer ses tentacules la blesse et la force à remonter. La foudre dans l'eau la frappe aussi.
  - **Vorgath, Fléau de Cendre** (manche 10) : dragon qui tourne dans le ciel en crachant des traînées de feu,
    et qui se pose toutes les 5 à 30 secondes. C'est au sol qu'il est vulnérable ; le geler ou l'étourdir le retient.
  - Ensuite les manches continuent sans fin et les boss reviennent plus forts.
- **Coop en ligne** jusqu'à 4 joueurs (serveur d'écoute : un joueur héberge, les autres rejoignent).
- **Manette** prise en charge.

## Commandes

| Action | Clavier / souris | Manette |
|---|---|---|
| Bouger | Clic droit (maintenir pour suivre la souris) | Stick gauche |
| Attaque de base | Clic gauche (maintenir) | RT |
| Sorts | Q W E R (A et Z marchent aussi sur un clavier AZERTY) | X Y B RB |
| Relique | D (ou F) | LB |
| Roulade | Espace | A |
| Choisir classe / amélioration | 1 2 3 4 | Croix directionnelle |
| Zoom | Molette | |
| Menu debug | F2 | Bouton Vue |

Debug : F3 mode dieu, F4 monstre au curseur, F5 niveau +1, F6 manche suivante, F7 objet au hasard,
F8 boss Matriarche, F9 boss Vorgath. Dans la console (touche ² ou `), tape `Arc_Aide` pour toutes les commandes.

## Installer et lancer (Windows)

1. Installe **Unreal Engine 5.7** depuis l'Epic Games Launcher (onglet Unreal Engine, Bibliothèque).
2. Installe **Visual Studio 2022 Community** avec la charge de travail **« Développement de jeux en C++ »**
   (coche aussi le SDK Windows proposé). C'est ce qui compile le code.
3. Récupère ce dépôt (le plus simple : **GitHub Desktop** → File → Clone repository → `Why-am-I-here`).
4. Double-clique sur **`Arcanes.uproject`**. Unreal dit que le module *Arcanes* est manquant et propose de le
   reconstruire : réponds **Oui**. La première compilation prend quelques minutes.
5. L'éditeur s'ouvre. Clique sur **Play** (▶). Choisis ta classe avec 1 2 3 4.

Si tu as une autre version d'Unreal : clic droit sur `Arcanes.uproject` → *Switch Unreal Engine version*.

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

## Organisation du code (`Source/Arcanes`)

| Fichier | Rôle |
|---|---|
| `ArcAbilities` | **Données** : classes, sorts, améliorations, objets. Ajouter du contenu = ajouter une entrée ici. |
| `ArcTypes` | Éléments, statuts, couleurs, outils d'affichage. |
| `ArcCharacterBase` | Vie, statuts, **règles des éléments**, eau (nager / couler), escalade des rebords. |
| `ArcHero` | Héros joué : caméra de haut, sorts (`ExecuteAbility`), niveaux, équipement. |
| `ArcMonster` | Table des monstres et leur IA (alerte au sol puis frappe). |
| `ArcBosses` | La Matriarche et Vorgath. |
| `ArcProjectile` | Flèches, boules de feu, marteaux, crachats. |
| `ArcZone` | Zones au sol : huile, feu, flaque, glace, poison, orage, pluie de flèches, sanctuaire, tentacules. |
| `ArcWater` | Plans d'eau reliés : électrifiés ou empoisonnés ensemble. |
| `ArcRules` | Règles du monde : chaînes de foudre, explosions d'huile, effet des éléments sur le décor. |
| `ArcArena` | Construction de l'arène et de la lumière. |
| `ArcGameMode` / `ArcGameState` | Manches, boss, butin, défaite, réseau des effets. |
| `ArcPlayerController` / `ArcHUD` | Contrôles (souris et manette) et interface. |

**Ajouter une capacité** : dans `ArcAbilities.cpp`, crée un `FArcAbility` avec une forme existante
(`Projectile`, `Melee`, `Cone`, `Nova`, `Dash`, `Chain`, `Zone`, `Heal`, `Leap`, `BackLeap`, `Blink`)
et ses paramètres (élément, dégâts, zone laissée...). Une nouvelle forme = un `case` dans `AArcHero::ExecuteAbility`.

**Ajouter une classe** : copie un bloc de classe dans `BuildClasses()` (5 capacités + 3 améliorations),
puis donne-lui une silhouette dans `AArcHero::BuildBody`.

**Ajouter un objet** : une ligne `Item(...)` dans `BuildItems()` avec ce qu'il change sur le kit du héros.
