// La pâte à ramasser et à construire : couleurs, mesures, restes et ouvrages posés sur la grande carte, mouvements. Sans Unreal :
// Outils/VerifPate vérifie et dessine exactement ce que fait le jeu.
//
// - Une seule unité partout : la boule. Le sac en contient BagStart, puis BagMost.
// - Un RESTE est un paquet de pâte oublié : un coup le brise et rend ses boules, de la couleur qu'on voyait.
// - Un OUVRAGE se construit avec le tas posé à côté. Le tas contient toujours toute la pâte qu'il faut, sans toucher au sac :
//   personne ne reste bloqué.
//
// RÈGLES, car la sauvegarde s'en sert : le numéro d'un reste ou d'un ouvrage ne change jamais dans son quartier, et un numéro retiré
// ne ressert pas. Les numéros de couleur ne changent pas non plus.
#pragma once

#include <algorithm>
#include <cmath>

namespace ArcPate
{
	enum EColor : int { Grise, Orange, Bleue, Jaune, Colors };

	constexpr int BagStart = 12;
	constexpr int BagMost = 24;

	struct FRgb { float R, G, B; };
	/** Couleurs linéaires de #B9B1A6, #E8622A, #3F7FD0, #EFBD2E. */
	constexpr FRgb Tint[Colors] = { { 0.485f, 0.440f, 0.381f }, { 0.807f, 0.122f, 0.023f }, { 0.050f, 0.212f, 0.631f }, { 0.863f, 0.509f, 0.027f } };

	struct FVec { float X = 0, Y = 0, Z = 0; };
	inline FVec Mix(FVec A, FVec B, float K) { return { A.X + (B.X - A.X) * K, A.Y + (B.Y - A.Y) * K, A.Z + (B.Z - A.Z) * K }; }
	/** Hasard toujours pareil : 0 à 1. */
	inline float Rnd(int I, int K) { const float S = std::sin(I * 91.7f + K * 247.3f + 3.1f) * 43758.5453f; return S - std::floor(S); }
	inline float Smooth(float K) { K = std::clamp(K, 0.f, 1.f); return K * K * (3 - 2 * K); }

	/** Une bosse de pâte : son centre et ses trois demi-tailles, en cm. Yaw : tournée d'autant, en degrés. */
	struct FLump { FVec P; FVec R; int Color = 0; float Yaw = 0; };

	// ----- Les restes -----
	constexpr int MostLumps = 6;
	inline int LumpsOf(bool bBig) { return bBig ? 6 : 4; }
	/** La bosse I d'un reste. Colors : les boules qu'il rendra ; on voit donc exactement ce qu'on va recevoir. */
	inline FLump Reste(int I, int Seed, bool bBig, const int* Balls, int Num)
	{
		const float Big = bBig ? 1.35f : 1.f, A = I * 2.4f + 6.28f * Rnd(Seed, 1), Out = I == 0 ? 0.f : (17.f + 9.f * Rnd(Seed + I, 2)) * Big * (1.f + 0.12f * I);
		const float R = (I == 0 ? 27.f : 19.f + 6.f * Rnd(Seed + I, 3)) * Big, Flat = 0.78f + 0.12f * Rnd(Seed + I, 4);
		FLump L;
		L.P = { std::cos(A) * Out, std::sin(A) * Out, R * Flat * (I == 0 ? 1.25f : 0.8f) };
		L.R = { R, R, R * Flat };
		L.Color = Num > 0 ? Balls[I % Num] : Grise;
		return L;
	}

	// ----- Une boule qui saute, retombe, puis file dans le sac -----
	constexpr float BallR = 13.f;
	constexpr float Pause = 0.45f;     // avant de pouvoir être ramassée : on la voit d'abord
	constexpr float Pull = 330.f;      // le sac l'attire de cette distance
	constexpr float Fly = 0.32f;
	constexpr int MostLoose = 80;      // au sol en même temps
	struct FBall { FVec P, V; int Color = 0; float Age = 0; bool bStill = false; FVec From; float Flight = -1; }; // Flight : 0 à 1 vers le sac, négatif : au sol

	/** Départ de la boule I sur Num, d'un objet brisé dans le sens (Dx, Dy). */
	inline FBall Throw(FVec At, int Color, int I, int Num, float Dx, float Dy)
	{
		const float A = 6.2831853f * (I + 0.6f * Rnd(I, Color)) / std::max(1, Num), S = 90.f + 70.f * Rnd(I, 7);
		FBall B;
		B.P = At; B.Color = Color;
		B.V = { std::cos(A) * S + Dx * 90.f, std::sin(A) * S + Dy * 90.f, 260.f + 90.f * Rnd(I, 8) };
		return B;
	}
	/** Un pas de chute libre au-dessus d'un sol à la hauteur Floor. */
	inline void Fall(FBall& B, float Dt, float Floor)
	{
		B.Age += Dt;
		if (B.bStill) return;
		B.V.Z -= 1100.f * Dt;
		B.P = { B.P.X + B.V.X * Dt, B.P.Y + B.V.Y * Dt, B.P.Z + B.V.Z * Dt };
		if (B.P.Z > Floor + BallR || B.V.Z > 0) return;
		B.P.Z = Floor + BallR;
		B.V = { B.V.X * 0.45f, B.V.Y * 0.45f, -B.V.Z * 0.32f };
		if (B.V.Z < 60.f) { B.V = {}; B.bStill = true; }
	}
	/** Son vol vers To. Vrai : elle est arrivée. */
	inline bool Home(FBall& B, float Dt, FVec To)
	{
		B.Flight = std::min(1.f, B.Flight + Dt / Fly);
		B.P = Mix(B.From, To, B.Flight * B.Flight);
		B.P.Z += 70.f * std::sin(3.1415927f * B.Flight);
		return B.Flight >= 1.f;
	}

	// ----- Construire -----
	constexpr int MostBalls = 6;       // dans un tas
	constexpr int Bits = 6;            // bosses par boule
	constexpr float Reach = 260.f;     // du tas, ou d'un bout de l'ouvrage
	constexpr float Every = 0.5f;     // une boule part à chaque fois, tant qu'on maintient
	constexpr float Travel = 0.45f;    // et met ce temps à prendre sa place

	/** Un pont, de A à B, au-dessus du vide. */
	struct FWork { FVec A, B, Pile; float Half = 150.f; int Balls[MostBalls] = { Orange, Jaune, Bleue, Grise, Orange, Jaune }; int Num = 4; };

	/** La bosse J de la boule I : K = 0 dans le tas, 1 à sa place. Shy : 0 à 1, le tas gigote pour attirer l'œil. */
	inline FLump Bit(const FWork& W, int I, int J, float K, float Shy)
	{
		const float Dx = W.B.X - W.A.X, Dy = W.B.Y - W.A.Y, Len = std::max(1.f, std::hypot(Dx, Dy)), Ux = Dx / Len, Uy = Dy / Len;
		const float Part = Len / W.Num, Row = J / 3 ? 0.25f : -0.25f, Col = float(J % 3 - 1) * W.Half * 0.62f, S = (I + 0.5f + Row) * Part;
		FLump L;
		L.Color = W.Balls[I];
		L.Yaw = std::atan2(Uy, Ux) * 57.29578f; // rondes dans le tas : leur sens ne s'y voit pas
		const float Along = Part * 0.42f + 6.f * Rnd(I * 7 + J, 5), Wide = W.Half * 0.42f + 5.f * Rnd(I * 7 + J, 6);
		// le dessus des bosses affleure le tablier, jamais plus haut que 3 cm : on marche dessus, pas dedans
		const FVec Set{ W.A.X + Ux * S - Uy * Col, W.A.Y + Uy * S + Ux * Col, W.A.Z + (W.B.Z - W.A.Z) * (S / Len) - 15.f + 2.f * Rnd(I * 7 + J, 9) };
		const FVec SetR{ Along, Wide, 16.f };
		// le tas : trois boules en bas, le reste dessus
		const float A = I * 2.1f + 0.4f, Out = W.Num == 1 || I >= 3 ? 12.f * (I - 2) : 46.f, a = J * 1.05f, Hop = Shy * std::max(0.f, std::sin(Shy * 19.f + I * 1.7f)) * 6.f;
		const FVec Heap{ W.Pile.X + std::cos(A) * Out + std::cos(a) * 14.f, W.Pile.Y + std::sin(A) * Out + std::sin(a) * 14.f, W.Pile.Z + (I >= 3 ? 80.f + 20.f * (I - 3) : 31.f) + (J % 2 ? 6.f : -4.f) + Hop };
		const FVec HeapR{ 33.f, 33.f, 29.f + Hop * 0.5f };
		const float E = Smooth(K);
		L.P = Mix(Heap, Set, E);
		L.P.Z += 170.f * 4.f * E * (1.f - E) * (0.7f + 0.3f * Rnd(I * 7 + J, 10));
		L.R = Mix(HeapR, SetR, E * E);
		return L;
	}

	/** L'avancement. Relâcher avant la fin remet tout en tas : rien ne se perd. */
	struct FBuild
	{
		float K[MostBalls] = {};
		int Sent = 0;
		float Wait = 0;
		bool bHeld = false, bDone = false;

		void Finish(int Num) { for (int i = 0; i < Num; ++i) K[i] = 1; Sent = Num; bDone = true; bHeld = false; }
		/** Vrai à l'instant où l'ouvrage est fini. */
		bool Step(float Dt, int Num)
		{
			if (bDone) return false;
			Wait = std::max(0.f, Wait - Dt);
			if (bHeld && Sent < Num && Wait <= 0) { ++Sent; Wait = Every; }
			if (!bHeld && Sent < Num) { Sent = 0; Wait = 0; } // toutes parties : l'ouvrage se finit même si l'on relâche
			bool bAll = Sent >= Num;
			for (int i = 0; i < Num; ++i)
			{
				K[i] = std::clamp(K[i] + (i < Sent ? Dt : -Dt) / Travel, 0.f, 1.f);
				bAll &= K[i] >= 1;
			}
			if (bAll) Finish(Num);
			return bAll;
		}
		bool Moves(int Num) const { for (int i = 0; i < Num; ++i) if (K[i] > 0 && K[i] < 1) return true; return false; }
		float Part(int Num) const { float S = 0; for (int i = 0; i < Num; ++i) S += K[i]; return S / std::max(1, Num); }
	};

	// ----- Ce qui est posé sur la grande carte -----
	/** Quarter : le nom du quartier (ArcOuestCore.h). Num : combien de boules, 3 au plus. */
	struct FResteSpot { const char* Quarter; int Id; float X, Y; bool bBig; int Num; int Balls[3]; };
	// Une règle à deviner : la couleur dit l'endroit. Bleue près de l'eau, orange près du feu et des lampes, jaune où souffle le vent et où l'on stocke
	// le grain, grise contre la pierre. Les numéros sont dans la sauvegarde : une place peut changer, un numéro jamais.
	constexpr FResteSpot Restes[] = {
		{ "grand_place", 1, 230.f, -190.f, false, 1, { Bleue, 0, 0 } },              // le puits
		{ "grand_place", 2, -979.f, 1320.f, true, 3, { Orange, Jaune, Grise } },    // le marché
		{ "grand_place", 3, -530.f, -950.f, false, 1, { Orange, 0, 0 } },            // l'établi
		{ "grand_place", 4, 2750.f, 2000.f, false, 2, { Bleue, Grise, 0 } },         // derrière le bureau du shérif
		{ "grand_place", 5, 1950.f, -3000.f, false, 1, { Grise, 0, 0 } },            // derrière la banque
		{ "desert", 1, 8200.f, -513.f, false, 1, { Grise, 0, 0 } }, // les gros rochers, à gauche
		{ "desert", 2, 9150.f, -2000.f, false, 2, { Jaune, Jaune, 0 } }, // l'éolienne
		{ "desert", 3, 9300.f, 1050.f, true, 3, { Grise, Grise, Orange } }, // les gros rochers, à droite
		{ "desert", 4, 4900.f, -150.f, false, 1, { Grise, 0, 0 } },                  // la carcasse
		{ "desert", 5, 5300.f, 700.f, false, 2, { Jaune, Grise, 0 } },               // la carcasse, l'autre bout
		{ "campement", 1, 9600.f, -7500.f, false, 1, { Bleue, 0, 0 } }, // le château d'eau du campement
		{ "campement", 2, 6938.f, -6782.f, true, 3, { Orange, Orange, Jaune } }, // le milieu du cercle de chariots
		{ "campement", 3, 7788.f, -10193.f, false, 2, { Orange, Grise, 0 } },
		{ "ecuries", 1, 2450.f, -8900.f, false, 2, { Bleue, Bleue, 0 } },            // le château d'eau
		{ "ecuries", 2, 2811.f, -6689.f, false, 1, { Jaune, 0, 0 } },                // l'enclos
		{ "eglise", 1, 2100.f, 7100.f, false, 2, { Bleue, Jaune, 0 } },              // derrière l'église
		{ "eglise", 2, 1815.f, 9936.f, true, 3, { Grise, Grise, Jaune } },           // entre les tombes ; une quête l'attend là (quetes.txt)
		{ "faubourg", 1, -5000.f, -5000.f, false, 2, { Orange, Jaune, 0 } },         // au milieu du cul-de-sac
		{ "faubourg", 2, -9900.f, -7300.f, true, 3, { Jaune, Jaune, Bleue } },       // le potager du bas
		{ "rue_basse", 1, -5920.f, -3000.f, false, 1, { Orange, 0, 0 } },            // le stand de tir
		{ "rue_basse", 2, -7400.f, 1690.f, false, 2, { Bleue, Grise, 0 } },          // l'abreuvoir de la rue basse
		{ "entrepots", 1, -6100.f, 7420.f, false, 2, { Jaune, Orange, 0 } },         // la cour de la distillerie
		{ "entrepots", 2, -4688.f, 9864.f, true, 3, { Bleue, Bleue, Jaune } },       // le château d'eau des entrepôts
		{ "ravin", 1, 6953.f, 7559.f, false, 2, { Orange, Jaune, 0 } },              // au départ du pont
		{ "ravin", 2, 9733.f, 8911.f, true, 3, { Jaune, Bleue, Orange } },           // de l'autre côté du pont
	};

	/** Un tas à construire. Id : celui de son passage (FMap::Passages), qui donne les deux bouts et la largeur. (X, Y) : où est le tas. */
	struct FWorkSpot { const char* Quarter; int Id; float X, Y; int Num; int Balls[MostBalls]; };
	constexpr FWorkSpot Works[] = {
		{ "ravin", 1, 7850.f, 7850.f, 6, { Orange, Jaune, Bleue, Grise, Orange, Jaune } },
	};
}
