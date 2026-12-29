# Stagger et ragdoll, sans Unreal

Réglages : `Source/Arcanes/ArcChocCore.h`. Branchement : `AArcCharacterBase::ShakePosture`, `Fling` et `TickFling`.
Culbute du corps : `FAnimator::SimulateFling` et `FlingLayer` (`ArcMonsterAnimCore.cpp`).

- `verif.cpp` : les règles (personne n'est tenu en boucle, fréquence contre un boss, portée d'une explosion, corps couché puis debout).
- `salle.cpp` : aucun ennemi projeté ne sort de sa salle, même sans mur (`KeepInRoom`).
- `film.cpp` puis `film.js` : une petite scène filmée avec les vrais modèles. Le vol et le mur y sont simulés, Unreal s'en charge dans le jeu.

Les lignes de compilation sont en tête de chaque fichier. `film.js` demande `playwright`, `three` et `ffmpeg`.
Dans le jeu, la commande d'essai `element feu` fait une explosion de 3 m au point visé.
