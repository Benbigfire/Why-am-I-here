// Les objets qui se brisent et donnent des pièces : leurs mesures, l'envol des morceaux et le trajet des pièces, sans Unreal.
// Se compile aussi avec g++ seul (Outils/VerifCasse) : les images d'aperçu et le jeu font exactement le même mouvement.
//
// La règle à l'écran : ce qui se brise montre une pièce d'or, ce qui ne se brise pas n'en montre jamais.
// Un seul coup suffit, de n'importe quelle attaque. Les pièces sautent par terre, puis volent vers chaque héros :
// c'est là, au-dessus de sa tête, que la somme s'affiche.
#pragma once

#include <algorithm>
#include <cmath>

namespace ArcCasse
{
	enum EKind : int { Caisse, Tonneau, Vase, Urne, Porte, Kinds }; // Porte : barrée par des planches, plate et tournée vers Yaw ; elle ouvre un passage de la grande carte

	constexpr float Scale = 1.25f; // du modèle : la salle se voit de loin (R et H en tiennent compte)

	struct FModel
	{
		const char* Name;     // modèle dans Art/decor
		float R;              // demi-largeur, en cm : on ne marche pas à travers
		float H;              // hauteur
		bool bWood;           // le bois prend feu ; la terre cuite, non
		float Tint[3];        // couleur des morceaux
		float Size = Scale;   // échelle du modèle
		int Hits = 1;         // coups pour le briser
	};
	constexpr FModel Models[Kinds] = {
		{ "casse_caisse", 57.f, 112.f, true, { 1.f, 1.f, 1.f } },
		{ "casse_tonneau", 55.f, 125.f, true, { 0.9f, 0.88f, 0.86f } },
		{ "casse_vase", 47.f, 112.f, false, { 0.9f, 0.55f, 0.36f } },
		{ "casse_urne", 44.f, 112.f, false, { 0.66f, 0.78f, 0.86f } },
		{ "western_porte_barree", 88.f, 250.f, true, { 1.f, 1.f, 1.f } },
	};
	/** Un reste de pâte (ArcPateCore.h), petit ou gros : il rend ses boules, pas de pièces. 4 est pris par les portes. Savonnerie : la porte de la
	    distillerie, qui ouvre un passage comme les autres mais tient trois coups. */
	/** Eboulis : des rochers qui ferment un passage ; seulement avec une pioche en main, ou une explosion. Filon : de l'or dans la roche ; plusieurs coups, un seul à la pioche. */
	enum { Reste = 5, Gros = 6, Savonnerie = 7, Eboulis = 8, Filon = 9 };
	constexpr FModel Others[5] = { { "", 44.f, 62.f, false, { 1.f, 1.f, 1.f } }, { "", 62.f, 84.f, false, { 1.f, 1.f, 1.f } }, { "distillerie_porte", 95.f, 255.f, true, { 0.8f, 0.62f, 0.5f }, 1.f, 3 },
		{ "mine_eboulis", 125.f, 150.f, false, { 0.62f, 0.4f, 0.3f }, 1.f, 1 }, { "mine_filon", 62.f, 120.f, false, { 0.72f, 0.5f, 0.3f }, 1.f, 3 } };
	constexpr int FilonCoins = 10;      // dans un filon, pour chaque héros
	constexpr float HitGap = 0.25f; // deux dégâts plus rapprochés ne font qu'un coup sur ce qui en demande plusieurs
	inline bool IsDoor(int Kind) { return Kind == Porte || Kind == Savonnerie || Kind == Eboulis; }
	inline const FModel& Of(int Kind) { return Kind >= Reste && Kind <= Filon ? Others[Kind - Reste] : Models[Kind < 0 || Kind >= Kinds ? 0 : Kind]; }

	constexpr int DefaultCoins = 2;     // par objet, pour chaque héros
	constexpr int Chunks = 9;           // morceaux qui volent
	constexpr int MostCoins = 12;       // pièces visibles au plus, tous héros compris
	constexpr float Land = 0.5f;        // les pièces ont fini de tomber : elles repartent vers les héros
	constexpr float Flight = 0.4f;      // durée de ce vol
	constexpr float Paid = Land + Flight; // l'argent est dans la bourse
	constexpr float Life = 1.6f;        // plus rien à voir
	constexpr float Touch = 26.f;       // une roulade, ou un ennemi qui avance, brise ce qu'il frôle d'aussi près

	struct FVec { float X = 0, Y = 0, Z = 0; };
	struct FBit { FVec P; float Turn = 0, Size = 0; }; // Turn : degrés ; Size : 0 caché

	/** Hasard toujours pareil pour un même morceau : 0 à 1. */
	inline float Rnd(int I, int K) { const float S = std::sin(I * 127.1f + K * 311.7f + 7.3f) * 43758.5453f; return S - std::floor(S); }

	/** Un morceau de l'objet, T secondes après le coup. (Dx, Dy) : d'où vers où l'on a frappé, unitaire ou nul. */
	inline FBit Chunk(int I, float T, const FModel& M, float Dx, float Dy)
	{
		const float A = 6.2831853f * (I + 0.7f * Rnd(I, 0)) / Chunks, Out = 110.f + 190.f * Rnd(I, 1), Up = 190.f + 260.f * Rnd(I, 2), G = 1300.f;
		const float Z0 = M.H * (0.2f + 0.65f * Rnd(I, 3)), Down = (Up + std::sqrt(Up * Up + 2 * G * (Z0 - 4.f))) / G, Air = std::min(T, Down);
		const float Slide = Air + 0.09f * (1.f - std::exp(-(T - Air) * 9.f));
		FBit B;
		B.P = { std::cos(A) * M.R * 0.5f + (std::cos(A) * Out + Dx * 170.f) * Slide, std::sin(A) * M.R * 0.5f + (std::sin(A) * Out + Dy * 170.f) * Slide, T >= Down ? 4.f : Z0 + Up * T - G * T * T / 2 };
		B.Turn = (300.f + 500.f * Rnd(I, 4)) * Air + 360.f * Rnd(I, 5);
		B.Size = (0.8f + 0.6f * Rnd(I, 6)) * std::clamp((Life - T) / 0.35f, 0.f, 1.f);
		return B;
	}

	/** Une pièce : elle saute, retombe, attend un rien, puis file vers (To), le torse d'un héros. Tout part du pied de l'objet. */
	inline FBit Coin(int I, float T, const FModel& M, FVec To)
	{
		FBit B;
		const float A = 6.2831853f * Rnd(I, 10), Out = 60.f + 90.f * Rnd(I, 11), Fall = 0.3f + 0.1f * Rnd(I, 12), Late = 0.07f * Rnd(I, 13);
		const float K = std::min(T / Fall, 1.f), Z0 = M.H * 0.7f;
		const FVec Rest{ std::cos(A) * Out, std::sin(A) * Out, 5.f };
		B.P = { Rest.X * K, Rest.Y * K, Z0 + (Rest.Z - Z0) * K * K + 4 * 70.f * K * (1 - K) };
		B.Turn = 900.f * std::min(T, Fall) + 500.f * std::max(0.f, T - Land);
		const float F = std::clamp((T - Land - Late) / (Flight - 0.07f), 0.f, 1.f), E = F * F * (1.6f - 0.6f * F);
		if (F > 0) B.P = { Rest.X + (To.X - Rest.X) * E, Rest.Y + (To.Y - Rest.Y) * E, Rest.Z + (To.Z - Rest.Z) * E + 4 * 60.f * F * (1 - F) };
		B.Size = F >= 1 ? 0.f : 1.f - 0.45f * E;
		return B;
	}

	/** Le petit sursaut d'un objet intact quand un voisin explose : écart d'échelle, 0 au repos. */
	inline float Wobble(float T) { return T > 0.5f ? 0.f : 0.07f * std::exp(-T * 7.f) * std::sin(T * 38.f); }

	/** Combien de pièces dans l'objet I d'une salle qui en a N et cache Total pièces. */
	inline int Share(int Total, int N, int I) { return N <= 0 ? 0 : Total / N + (I < Total % N ? 1 : 0); }

	/** Les mouches d'un étron : la mouche I, T secondes après le début. Scare : 0 tranquille, 1 dérangée par un héros. */
	inline FBit Fly(int I, float T, float Scare)
	{
		const float W = 2.3f + 1.4f * Rnd(I, 20), S = 6.28f * Rnd(I, 21), Far = (26.f + 16.f * Rnd(I, 22)) * (1.f + 1.6f * Scare);
		auto At = [&](float U) { return FVec{ Far * (std::cos(W * U + S) + 0.45f * std::sin(2.7f * W * U)), Far * (std::sin(1.3f * W * U + S) + 0.4f * std::cos(3.1f * W * U)), 42.f + 80.f * Scare + 14.f * std::sin(1.9f * W * U + S) + 5.f * std::sin(9.f * U + S) }; };
		FBit B;
		B.P = At(T);
		const FVec N = At(T + 0.03f);
		B.Turn = std::atan2(N.Y - B.P.Y, N.X - B.P.X) * 57.29578f;
		B.Size = 1.f;
		return B;
	}
}
