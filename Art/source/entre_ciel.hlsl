// Un ciel uni, vu de l'intérieur d'une boule, qui prend sa deuxième couleur par grandes taches.
// Entrées : P position dans le monde (cm), Couleur, Couleur2, Part de la deuxième (0 à 1), Force. Une instruction par ligne : voir entre_nuit.hlsl.
float N = 0.5 + 0.24 * sin(P.x * 0.00021 + P.y * 0.00043) + 0.24 * sin(P.z * 0.0005 - P.y * 0.00031 + 2.0);
return lerp(Couleur.rgb, Couleur2.rgb, step(N, Part * 1.02 - 0.01)) * Force;
