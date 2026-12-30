// La couleur du héros qui a mangé un bonbon magique : six couleurs en spirale, comme un sucre d'orge, qui glissent lentement vers le haut.
// Lu par Art/importer_sucre.py (matière M_Sucre) et par Outils/ApercuDistillerie (même texte compilé hors d'Unreal).
// P : le point, par rapport au milieu du héros, en cm ; V : la couleur du modèle ; T : secondes ; F : force, 0 à 1.
// Un point change de couleur 1,2 fois par seconde au plus : pas de clignotement. Ne pas dépasser 3.
float K = frac(P.z / 95.0 + atan2(P.y, P.x) / 6.2831853 - T * 0.2) * 6.0;
float3 C[6] = { float3(0.80, 0.06, 0.14), float3(0.95, 0.30, 0.04), float3(0.90, 0.62, 0.06), float3(0.15, 0.55, 0.12), float3(0.04, 0.50, 0.50), float3(0.35, 0.14, 0.80) };
int I = int(K) % 6;
float3 Bonbon = lerp(C[I], C[(I + 1) % 6], smoothstep(0.80, 1.0, frac(K)));
float L = dot(V, float3(0.30, 0.59, 0.11));
Bonbon = Bonbon * lerp(0.62, 1.2, saturate(L * 1.8));
Bonbon = Bonbon * lerp(0.08, 1.0, smoothstep(0.004, 0.018, L));
Bonbon = lerp(Bonbon, V, 0.85 * smoothstep(0.80, 0.92, min(V.x, min(V.y, V.z))));
return lerp(V, Bonbon, F);
