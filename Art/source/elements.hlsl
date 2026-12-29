// Ce que l'eau, le feu et la glace font au sol. Un seul texte pour le jeu (Art/importer_elements.py en fait M_Elements)
// et pour l'aperçu sans Unreal (Outils/ApercuElements/rendu.js le traduit en GLSL) : ce qu'on règle là se voit ici.
// Unités : centimètres et secondes. L'image du sol vient de ArcElem::FField::Paint :
//   R hauteur d'eau (0 = 9 cm sous le sol, 1 = 3 cm au-dessus), G suie (jusqu'à 0,3) puis braise, B glace, A agitation.
// L'eau est un vrai niveau, comparé au relief de chaque pavé : quand elle s'infiltre, elle ne reste que dans les joints.

//--- uv : où lire l'image. Le bord ondule un peu, sinon on verrait les cases de 50 cm.
float2 Q = P.xy + 11.0 * float2(sin(P.y * 0.046 + 2.0 * sin(P.x * 0.019)), sin(P.x * 0.041 + 1.7 + 2.0 * sin(P.y * 0.023)));
return (Q.yx + Demi) / (2.0 * Demi);

//--- couleur : P point du monde, S image du sol, Sol hauteur du sol, T secondes. Sorties : Opacite, Relief, Rugosite, Lueur.
float H = P.z - Sol;                                   // relief du pavé sous ce point
float Bas = 1.0 - smoothstep(11.0, 14.0, H);            // les tapis, mais pas sur les meubles ni sur les personnages
float Niveau = S.r * 12.0 - 9.0;
float Gel = smoothstep(0.1, 0.5, S.b);

// vagues lentes, plus fortes là où l'on marche et là où l'eau vient de tomber
float A1 = P.x * 0.050 + P.y * 0.021 + T * 1.3;
float A2 = P.y * 0.057 - P.x * 0.026 - T * 1.1;
float A3 = (P.x + P.y) * 0.110 + T * 2.6;
float Force = 0.05 + 0.30 * S.a;
float2 Pente = Force * (cos(A1) * float2(1.0, 0.42) + cos(A2) * float2(-0.45, 1.0) + 0.7 * cos(A3) * float2(1.0, 1.0));
float Fond = Niveau + 0.25 * sin(A1) * sin(A2) - min(H, H * 0.35); // profondeur d'eau ici ; les pavés bombés percent à peine
float La = smoothstep(-9.0, -8.2, Niveau);             // zéro là où il n'y a jamais eu d'eau

float Eau = smoothstep(0.0, 0.35, Fond) * (1.0 - Gel) * Bas * La;
// le bord de la flaque : là où le niveau tombe d'un coup, pas quand toute l'eau descend ensemble
float Chute = (abs(ddx(Niveau)) + abs(ddy(Niveau))) / max(0.01, length(ddx(P.xy)) + length(ddy(P.xy)));
float Bord = smoothstep(-0.9, -0.1, Niveau) * (1.0 - smoothstep(0.1, 0.8, Niveau)) * smoothstep(0.03, 0.09, Chute);
float Eclat = smoothstep(0.80, 0.97, sin(A1 * 0.9 + 1.5 * sin(A2)) * sin(A2 * 0.8 + 1.3 * sin(A1)));
float3 Clair = float3(0.016, 0.165, 0.330);
float3 Creux = float3(0.004, 0.040, 0.095);
float3 CEau = lerp(Clair, Creux, saturate(Fond / 7.0));
CEau = lerp(CEau, float3(0.34, 0.70, 0.86), saturate(Bord * 0.75 + Eclat * 0.22));
float OEau = Eau * saturate(lerp(0.68, 0.94, saturate(Fond / 7.0)) + 0.3 * Bord + 0.2 * Eclat);

// pierre encore mouillée quand l'eau s'en va
float Humide = smoothstep(-9.0, -4.0, Niveau) * (1.0 - Eau) * (1.0 - Gel) * Bas;

// glace : pâle, mate, quelques fêlures
float Fele = 1.0 - smoothstep(0.02, 0.10, abs(sin(P.x * 0.031 + 1.6 * sin(P.y * 0.027)) * sin(P.y * 0.036 + 1.4 * sin(P.x * 0.022))));
float3 CGlace = lerp(float3(0.42, 0.66, 0.80), float3(0.80, 0.93, 0.98), Fele);
float OGlace = Gel * Bas * 0.88;

// braise : le sol noircit et rougeoie dans les creux
float Braise = saturate((S.g - 0.3) * 1.8) * Bas;
float Suie = smoothstep(0.05, 0.75, S.g * 3.3 + 0.3 * step(0.02, S.g) * sin(P.x * 0.061 + 2.0 * sin(P.y * 0.043)) * sin(P.y * 0.071 + 1.7 * sin(P.x * 0.037))) * Bas;
float Veine = smoothstep(0.15, 0.95, sin(P.x * 0.090 + 1.8 * sin(P.y * 0.060 + T * 0.7)) * sin(P.y * 0.082 + 1.6 * sin(P.x * 0.055 - T * 0.5)) + 0.45 - 0.12 * H);

float3 C = float3(0.010, 0.012, 0.016);
float O = 0.38 * Humide;
O = max(O, 0.82 * Suie);
C = lerp(C, CEau, saturate(OEau * 1.4));
O = max(O, OEau);
C = lerp(C, CGlace, OGlace);
O = max(O, OGlace);
Opacite = O;
Relief = normalize(float3(-Pente * Eau, 1.0));
Rugosite = lerp(lerp(0.75, 0.42, Humide), lerp(0.13, 0.30, Gel), saturate(Eau + Gel));
Lueur = float3(1.0, 0.20, 0.020) * Braise * (0.25 + 2.2 * Veine) + float3(0.02, 0.08, 0.12) * Bord * Eau;
return C;
