// La page blanche : 1 où la couleur est arrivée, 0 où tout est encore blanc. Un rond qui grandit, au bord irrégulier.
// Entrées : P position dans le monde (cm), Centre, Rayon en mètres. Une instruction par ligne : voir entre_nuit.hlsl.
float3 Q = P * 0.01;
float N = 0.5 + 0.5 * sin(Q.x * 1.1 + 1.3 * sin(Q.y * 0.7)) * sin(Q.y * 1.0 + 1.7 + 0.9 * sin(Q.x * 0.6) + Q.z * 0.9);
float2 D = Q.xy - Centre.xy * 0.01;
return step(sqrt(dot(D, D)) * (0.9 * N + 0.55), Rayon);
