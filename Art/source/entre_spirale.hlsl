// La spirale : quatorze bandes de pâte enroulées dans un tunnel, sans lumière ni ombre du jeu.
// Entrées : U (tour de 0 à 1, profondeur de 0 à 1 : TunnelWall dans ArcEntremondeCore.h), Temps en secondes, Force. Une instruction par ligne : voir entre_nuit.hlsl.
float Z = pow(saturate(U.y), 1.5) * 95.0 - 6.0;
float B = 14.0 * U.x + 0.27 * Z + 0.35 * sin(0.5 * Z) + 0.55 * Temps;
float L = abs(DDX(B)) + abs(DDY(B));
float F = frac(B);
float I = floor(B) - 7.0 * floor(floor(B) / 7.0);
float3 C = float3(0.0, 0.0, 0.0);
C = C + float3(1.0000, 0.1441, 0.0467) * step(abs(I - 0.0), 0.5);
C = C + float3(1.0000, 0.6445, 0.0497) * step(abs(I - 1.0), 0.5);
C = C + float3(1.0000, 0.0782, 0.2582) * step(abs(I - 2.0), 0.5);
C = C + float3(0.1981, 0.0497, 0.7758) * step(abs(I - 3.0), 0.5);
C = C + float3(0.0137, 0.4621, 0.3916) * step(abs(I - 4.0), 0.5);
C = C + float3(1.0000, 0.8714, 0.6308) * step(abs(I - 5.0), 0.5);
C = C + float3(0.0423, 0.1590, 0.8714) * step(abs(I - 6.0), 0.5);
C = C * (0.78 + 0.3 * sqrt(saturate(1.0 - (2.0 * F - 1.0) * (2.0 * F - 1.0))));
float Trait = (1.0 - smoothstep(L * 0.7, L * 1.7, min(F, 1.0 - F))) * (1.0 - smoothstep(0.15, 0.5, L));
C = C * (1.0 - 0.8 * Trait);
return C * Force;
