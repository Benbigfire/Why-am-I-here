// La nuit liquide : une rivière de pâte vue comme un marbre qui coule, sans lumière ni ombre du jeu.
// Entrées : P position dans le monde (cm), Temps en secondes, Force de la lumière. Une instruction par ligne, pas de fonction : le même texte sert à Unreal (importer_bd.py)
// et au contrôle sans Unreal (Outils/ApercuEntremonde/image.py). Les couleurs sont linéaires.
float2 Q = float2(P.y, P.x) * 0.01;
float2 D = Q;
float A = 0.0;
// huit tourbillons, qui dérivent et respirent
float2 O0 = float2(-5 + 0.5 * sin(Temps * 0.3927 + 0.0), 2.5 + 0.4 * sin(Temps * 0.4833 + 0.0));
D = Q - O0;
A = 6.2832 * (0.9 + 0.30 * sin(Temps * 0.170)) * exp(-dot(D, D) / 17.64);
Q = O0 + float2(D.x * cos(A) - D.y * sin(A), D.x * sin(A) + D.y * cos(A));
float2 O1 = float2(6.5 + 0.5 * sin(Temps * 0.3927 + 1.0), -1.5 + 0.4 * sin(Temps * 0.4833 + 2.0));
D = Q - O1;
A = 6.2832 * (-0.8 + -0.30 * sin(Temps * 0.161)) * exp(-dot(D, D) / 12.96);
Q = O1 + float2(D.x * cos(A) - D.y * sin(A), D.x * sin(A) + D.y * cos(A));
float2 O2 = float2(1.5 + 0.5 * sin(Temps * 0.3927 + 2.0), 6.5 + 0.4 * sin(Temps * 0.4833 + 4.0));
D = Q - O2;
A = 6.2832 * (0.7 + 0.30 * sin(Temps * 0.152)) * exp(-dot(D, D) / 11.56);
Q = O2 + float2(D.x * cos(A) - D.y * sin(A), D.x * sin(A) + D.y * cos(A));
float2 O3 = float2(-9 + 0.5 * sin(Temps * 0.3927 + 3.0), -5.5 + 0.4 * sin(Temps * 0.4833 + 6.0));
D = Q - O3;
A = 6.2832 * (-0.7 + -0.30 * sin(Temps * 0.143)) * exp(-dot(D, D) / 10.24);
Q = O3 + float2(D.x * cos(A) - D.y * sin(A), D.x * sin(A) + D.y * cos(A));
float2 O4 = float2(12 + 0.5 * sin(Temps * 0.3927 + 4.0), 6 + 0.4 * sin(Temps * 0.4833 + 8.0));
D = Q - O4;
A = 6.2832 * (0.8 + 0.30 * sin(Temps * 0.134)) * exp(-dot(D, D) / 12.96);
Q = O4 + float2(D.x * cos(A) - D.y * sin(A), D.x * sin(A) + D.y * cos(A));
float2 O5 = float2(-16 + 0.5 * sin(Temps * 0.2027 + 1.0), 20 + 0.4 * sin(Temps * 0.2327 + 3.0));
D = Q - O5;
A = 6.2832 * (0.8 + 0.30 * sin(Temps * 0.125)) * exp(-dot(D, D) / 64.00);
Q = O5 + float2(D.x * cos(A) - D.y * sin(A), D.x * sin(A) + D.y * cos(A));
float2 O6 = float2(17 + 0.5 * sin(Temps * 0.1904 + 2.0), 24 + 0.4 * sin(Temps * 0.2167 + 1.0));
D = Q - O6;
A = 6.2832 * (-0.8 + -0.30 * sin(Temps * 0.116)) * exp(-dot(D, D) / 81.00);
Q = O6 + float2(D.x * cos(A) - D.y * sin(A), D.x * sin(A) + D.y * cos(A));
float2 O7 = float2(0 + 0.5 * sin(Temps * 0.1698 + 0.0), 42 + 0.4 * sin(Temps * 0.1795 + 2.0));
D = Q - O7;
A = 6.2832 * (0.7 + 0.30 * sin(Temps * 0.107)) * exp(-dot(D, D) / 144.00);
Q = O7 + float2(D.x * cos(A) - D.y * sin(A), D.x * sin(A) + D.y * cos(A));
// les bandes
float B = Q.y * 1.1 + 0.9 * sin(Q.x * 0.35 - 0.35 * Temps) + 0.22 * Temps;
float L = abs(DDX(B)) + abs(DDY(B));
float F = frac(B);
float I = floor(B) - 16.0 * floor(floor(B) / 16.0);
float3 C = float3(0.0, 0.0, 0.0);
C = C + float3(0.0116, 0.0103, 0.0685) * step(abs(I - 0.0), 0.5);
C = C + float3(0.0242, 0.0176, 0.1620) * step(abs(I - 1.0), 0.5);
C = C + float3(0.0116, 0.0103, 0.0685) * step(abs(I - 2.0), 0.5);
C = C + float3(0.0561, 0.0296, 0.3231) * step(abs(I - 3.0), 0.5);
C = C + float3(0.0116, 0.0103, 0.0685) * step(abs(I - 4.0), 0.5);
C = C + float3(0.0086, 0.1221, 0.2086) * step(abs(I - 5.0), 0.5);
C = C + float3(0.0242, 0.0176, 0.1620) * step(abs(I - 6.0), 0.5);
C = C + float3(0.0534, 1.1181, 0.9462) * step(abs(I - 7.0), 0.5);
C = C + float3(0.0116, 0.0103, 0.0685) * step(abs(I - 8.0), 0.5);
C = C + float3(0.2238, 0.0520, 0.6062) * step(abs(I - 9.0), 0.5);
C = C + float3(0.0242, 0.0176, 0.1620) * step(abs(I - 10.0), 0.5);
C = C + float3(1.4000, 0.1602, 0.6079) * step(abs(I - 11.0), 0.5);
C = C + float3(0.0116, 0.0103, 0.0685) * step(abs(I - 12.0), 0.5);
C = C + float3(0.0284, 0.0782, 0.5271) * step(abs(I - 13.0), 0.5);
C = C + float3(0.0242, 0.0176, 0.1620) * step(abs(I - 14.0), 0.5);
C = C + float3(1.5000, 1.0192, 0.1533) * step(abs(I - 15.0), 0.5);
// chaque bande est un boudin : plus claire au milieu ; un trait sombre entre deux
C = C * (0.74 + 0.36 * sqrt(saturate(1.0 - (2.0 * F - 1.0) * (2.0 * F - 1.0))));
float Trait = (1.0 - smoothstep(L * 0.7, L * 1.7, min(F, 1.0 - F))) * (1.0 - smoothstep(0.12, 0.4, L));
C = C * (1.0 - 0.8 * Trait);
// trop fines pour l'écran : leur couleur moyenne
C = lerp(C, float3(0.0500, 0.0390, 0.1900), smoothstep(0.35, 1.1, L));
return C * Force;
