// La tempête de sable, dessinée sur l'image juste après le trait de la BD et avant les sorts : les sorts et les annonces de danger restent nets par-dessus.
// Entrées : C image, P position dans le monde, Oeil caméra, Nuages image qui se répète (R volutes, G filets de vent, B grandes masses),
// Vent direction au sol (unitaire), Glisse de combien les trois couches ont avancé (entre 0 et 1), Sable couleur éclairée du sable,
// Force de 0 à 1, Debut distance où le sable commence, Fin distance où l'on ne voit plus rien, Plein opacité tout au fond, Ras opacité des filets, Sol hauteur des pieds du héros,
// Piece la pièce où est le héros (milieu x, y et angle en radians), Demi ses demi-côtés, puis 1 s'il est dedans, 0 sinon.
// Le même texte sert à Unreal (Art/importer_tempete.py) et à l'aperçu (Outils/ApercuTempete) : une instruction par ligne, pas de fonction.
float3 R = P - Oeil;
float L = max(length(R), 1.0);
float3 V = R / L;
float2 W = Vent.xy;
float2 X = float2(-Vent.y, Vent.x);
// deux tranches d'air, l'une devant l'autre : c'est leur glissement l'une sur l'autre qui donne la profondeur
float3 Qa = Oeil + V * min(L, lerp(Debut, Fin, 0.3));
float3 Qb = Oeil + V * min(L, Fin);
float2 Ua = float2(dot(Qa.xy, W), dot(Qa.xy, X) * 0.7 + Qa.z) / 2600.0 - float2(Glisse.x, 0.0);
float2 Ub = float2(dot(Qb.xy, W), dot(Qb.xy, X) * 0.7 + Qb.z) / 5200.0 - float2(Glisse.y, 0.0);
float3 Na = Texture2DSampleLevel(Nuages, NuagesSampler, Ua, 0.0).rgb;
float3 Nb = Texture2DSampleLevel(Nuages, NuagesSampler, Ub + Na.b * 0.05, 0.0).rgb;
// le bord du sable suit les volutes : pas de ligne droite entre ce qu'on voit et ce qu'on ne voit plus
float Large = Fin - Debut;
float Voile = smoothstep(Debut, Fin, L + (Na.r - 0.5) * Large * 0.7 + (Nb.b - 0.5) * Large * 0.5);
float Alpha = Voile * Plein * Force;
// trois tons francs, comme de la pâte découpée, avec un creux plus sombre entre deux volutes
float H = Nb.r * 0.65 + Na.r * 0.35;
float Clair = smoothstep(0.60, 0.64, H);
float Creux = 1.0 - smoothstep(0.38, 0.43, H);
float3 Pate = Sable * (0.82 + 0.26 * Clair - 0.2 * Creux);
// des nappes et des filets de sable filent au ras du sol ; ni sur les personnages ni sur les murs, où ils rayeraient tout
float2 Ug = float2(dot(P.xy, W) / 1500.0, dot(P.xy, X) / 760.0 + Na.b * 0.12) - float2(Glisse.z, 0.0);
float Filet = Texture2DSampleLevel(Nuages, NuagesSampler, Ug, 0.0).g;
float Nappe = smoothstep(0.52, 0.8, Na.r) * smoothstep(0.35, 0.7, Nb.b) * 1.2;
float Bas = max(Filet, Nappe) * Ras * (1.0 - smoothstep(Sol + 14.0, Sol + 40.0, P.z)) * (1.0 - smoothstep(Fin, Fin * 1.5, L));
// tout prend la couleur du soleil derrière le sable
float3 Chaud = C.rgb * lerp(float3(1.0, 1.0, 1.0), float3(1.04, 0.86, 0.66), Force * 0.75);
float3 Pres = lerp(Chaud, Sable * 1.12, Bas);
// une pièce sans toit, vue d'en haut : le sable souffle autour, jamais dedans
float2 Ici = P.xy - Piece.xy;
float2 Long = float2(cos(Piece.z), sin(Piece.z));
float2 Au = float2(abs(dot(Ici, Long)), abs(dot(Ici, float2(-Long.y, Long.x))));
float Dedans = step(Au.x, Demi.x) * step(Au.y, Demi.y) * Demi.z;
return lerp(lerp(Pres, Pate, Alpha), C.rgb, Dedans);
