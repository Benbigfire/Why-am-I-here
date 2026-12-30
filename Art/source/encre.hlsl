// Le style « BD avec empreintes » : tons francs, ombres hachurées et trait noir, dessinés sur l'image avant les effets lumineux.
// Entrées : C image, A couleur des matières, N normale, S marque (voir plus bas), D distance, P position dans le monde, T taille de l'image (pixels),
// Z = distances à gauche, droite, haut, bas ; N1, A1 à droite et N2, A2 en bas ; W1 à W4 = la marque plus loin, aux quatre coins.
// La marque est le « Specular » de M_ArgileBD : 0,5 décor, 0,65 personnage, et 0,05 de plus dans une empreinte.
// Le même texte sert à Unreal (importer_bd.py) et au contrôle sans Unreal (Outils/ApercuBD) : une instruction par ligne, pas de fonction.
float3 Lu = float3(0.21, 0.72, 0.07);
float Clair = dot(A.rgb, Lu);
float Lum = log2(max(dot(C.rgb, Lu) / max(Clair, 0.01), 0.0001));
// une ombre reste lisible : sous Creux, la lumière descend trois fois moins vite
float Lg = max(Lum, lerp(Creux, Lum, 0.3)) + Expo;
float Perso = step(0.6, S);
float Trace = step(0.525, S) * (1.0 - Perso) + step(0.675, S);
// ce qui brille, le ciel et le lointain restent comme ils sont
float Garde = max(smoothstep(Lueur, Lueur + 1.5, Lg), 1.0 - smoothstep(0.001, 0.005, Clair));
float Loin1 = smoothstep(Loin, Loin * 2.0, D);
// la lumière avance par marches ; les ombres remontent un peu
float Doux = lerp(0.2, 0.06, Perso);
float Q = Lg / Pas;
float Marche = (floor(Q) + smoothstep(0.5 - Doux, 0.5 + Doux, frac(Q))) * Pas * Contraste + Clarte;
float Ton = exp2(min(Marche, 1.0));
float Jour = smoothstep(Ombre - 0.4, Ombre + 0.4, Lg);
float3 Teinte = lerp(float3(1.0, 1.0, 1.0), lerp(float3(0.90, 1.0, 1.45), float3(1.0, 1.0, 1.0), Jour), Froid);
// hachures attachées au monde, dans l'ombre du décor seulement ; elles s'effacent dans le noir complet, et quand elles deviennent trop fines pour l'écran
float Rayure = abs(frac((P.x + P.y + P.z) / Hachure) - 0.5) * 2.0;
float Serre = smoothstep(3.0, 5.5, Hachure * T.x / max(D, 1.0));
float Hach = smoothstep(0.55, 0.8, Rayure) * (1.0 - smoothstep(Ombre - 1.0, Ombre, Lg)) * (1.0 - Perso) * Serre * smoothstep(-6.5, -4.5, Lum) * Rayures;
// couleur franche : celle de la matière, sous une lumière dont la teinte est adoucie ; sans cela, reflets et brume la délavent
float3 Lampe = lerp(float3(1.0, 1.0, 1.0), clamp(C.rgb / max(A.rgb, 0.01) / exp2(Lum), 0.0, 3.0), 0.55 * smoothstep(-7.0, -4.0, Lum));
float3 Peint = A.rgb * Lampe * Ton * Teinte * (1.0 - Hach);
float3 Dessin = lerp(Peint, C.rgb, max(Garde, Loin1));
// le trait : ruptures de distance, d'orientation et de couleur, et contour plus épais autour des personnages
float Lz = log(max(D, 1.0));
float4 Vz = log(max(Z, 1.0));
float Rz = max(abs(Vz.x + Vz.y - 2.0 * Lz), abs(Vz.z + Vz.w - 2.0 * Lz));
float Rn = max(1.0 - dot(N, N1), 1.0 - dot(N, N2));
float3 Ca = abs(sqrt(A) - sqrt(A1));
float3 Cb = abs(sqrt(A) - sqrt(A2));
float Ra = max(Ca.x + Ca.y + Ca.z, Cb.x + Cb.y + Cb.z);
float Silh = saturate((step(0.6, W1) + step(0.6, W2) + step(0.6, W3) + step(0.6, W4)) * 0.6) * (1.0 - Perso);
float Bas = lerp(0.035, 0.02, Perso);
float Tz = smoothstep(Bas, Bas * 2.0, Rz) * lerp(0.85, 1.0, Perso);
float Tn = smoothstep(0.4, 0.7, Rn) * lerp(0.6, 0.9, Perso);
float Ta = smoothstep(0.2, 0.34, Ra) * lerp(0.35, 0.8, Perso) * (1.0 - Trace);
float Trait = max(Silh, max(Tz, max(Tn, Ta)) * (1.0 - Garde)) * Encre * (1.0 - Loin1);
return lerp(Dessin, float3(0.004, 0.003, 0.008), saturate(Trait));
