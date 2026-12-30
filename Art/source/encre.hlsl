// Le style « BD avec empreintes » : tons francs, ombres hachurées et trait noir, dessinés sur l'image avant les effets lumineux.
// Entrées : C image, A couleur des matières, N normale, S marque (voir plus bas), D distance, P position dans le monde, T taille de l'image (pixels),
// Z = distances à gauche, droite, haut, bas ; N1 à N4 et A1 à A4 = les mêmes voisins ; M1 à M4 et W1 à W4 = la marque plus loin tout autour.
// La marque est le « Specular » de M_Argile : 0,5 décor, 0,65 personnage, et 0,05 de plus dans une empreinte.
// Le même texte sert à Unreal (importer_bd.py) et au contrôle sans Unreal (Outils/ApercuBD) : une instruction par ligne, pas de fonction.
float3 Lu = float3(0.21, 0.72, 0.07);
float Clair = dot(A.rgb, Lu);
float Lg = log2(max(dot(C.rgb, Lu) / max(Clair, 0.01), 0.0001)) + Expo;
float Perso = step(0.6, S);
float Trace = step(0.525, S) * (1.0 - Perso) + step(0.675, S);
// ce qui brille, le ciel et le lointain restent comme ils sont
float Garde = max(smoothstep(Lueur, Lueur + 1.5, Lg), 1.0 - smoothstep(0.004, 0.02, Clair));
float Loin1 = smoothstep(Loin, Loin * 2.0, D);
// la lumière avance par marches ; les ombres remontent un peu
float Doux = lerp(0.2, 0.06, Perso);
float Q = Lg / Pas;
float Marche = (floor(Q) + smoothstep(0.5 - Doux, 0.5 + Doux, frac(Q))) * Pas * Contraste + Clarte;
float Ton = clamp(exp2(Marche - Lg), 0.3, 3.0);
float Jour = smoothstep(Ombre - 0.4, Ombre + 0.4, Lg);
float3 Teinte = lerp(float3(1.0, 1.0, 1.0), lerp(float3(0.90, 1.0, 1.45), float3(1.0, 1.0, 1.0), Jour), Froid);
// hachures attachées au monde, dans l'ombre du décor seulement ; elles s'effacent quand elles deviennent trop fines pour l'écran
float Rayure = abs(frac((P.x + P.y + P.z) / Hachure) - 0.5) * 2.0;
float Serre = smoothstep(3.0, 5.5, Hachure * T.x / max(D, 1.0));
float Hach = smoothstep(0.55, 0.8, Rayure) * (1.0 - smoothstep(Ombre - 1.0, Ombre, Lg)) * (1.0 - Perso) * Serre * 0.5;
// couleur franche : celle de la matière, sous une lumière dont la teinte est adoucie ; sans cela, reflets et brume la délavent
float3 Lampe = lerp(float3(1.0, 1.0, 1.0), clamp(C.rgb / max(A.rgb, 0.01) / max(dot(C.rgb, Lu) / max(Clair, 0.01), 0.0001), 0.0, 3.0), 0.55);
float3 Brut = A.rgb * Lampe * exp2(Lg - Expo);
float3 Peint = lerp(C.rgb, Brut, Franc) * Ton * Teinte * (1.0 - Hach);
float3 Dessin = lerp(Peint, C.rgb, max(Garde, Loin1));
// le trait : ruptures de distance, d'orientation et de couleur, et contour plus épais autour des personnages
float Lz = log(max(D, 1.0));
float4 Vz = log(max(Z, 1.0));
float Rz = max(abs(Vz.x + Vz.y - 2.0 * Lz), abs(Vz.z + Vz.w - 2.0 * Lz));
float Rn = max(1.0 - dot(N1, N2), 1.0 - dot(N3, N4));
float3 Ca = abs(sqrt(A1) - sqrt(A2));
float3 Cb = abs(sqrt(A3) - sqrt(A4));
float Ra = max(Ca.x + Ca.y + Ca.z, Cb.x + Cb.y + Cb.z);
float Bord = max(max(max(M1, M2), max(M3, M4)), max(max(W1, W2), max(W3, W4)));
float Silh = step(0.6, Bord) * (1.0 - Perso);
float Tz = smoothstep(0.02, 0.04, Rz) * lerp(0.85, 1.0, Perso);
float Tn = smoothstep(0.55, 0.82, Rn) * lerp(0.6, 0.9, Perso);
float Ta = smoothstep(0.24, 0.38, Ra) * lerp(0.35, 0.8, Perso) * (1.0 - Trace);
float Trait = max(Silh, max(Tz, max(Tn, Ta)) * (1.0 - Garde)) * Encre * (1.0 - Loin1);
return lerp(Dessin, float3(0.004, 0.003, 0.008), saturate(Trait));
