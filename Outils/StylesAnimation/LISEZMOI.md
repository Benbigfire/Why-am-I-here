# Styles d'animation des héros

Arène d'essai dans le navigateur : elle fait tourner le vrai code du jeu (`Source/Arcanes/ArcHeroPose.cpp`) et compare
quatre styles, `Actuel`, `Moelleux`, `Nerveux` et `Comedien`.

- Réglages des styles et gestes du saut : `Source/Arcanes/ArcHeroStyle.inl`.
- Construire la page : `./construire.sh dossier` (demande `emcc`, d'Emscripten). Ouvrir ensuite `dossier` avec un serveur web.
- Le jeu utilise `Comedien` (choix de Benjamin). Réglage en jeu : `arc.StyleHeros` 0 à 3, dans `ArcHeroAnim.cpp`, qui gère aussi les réactions au monde.
