// Les essais qui ont choisi les valeurs d'ArcConfortCore.h : couleur du danger pour chaque vue, et récompense des combos.
//   g++ -O2 -std=c++17 -I Source/Arcanes Outils/VerifConfort/essais.cpp -o /tmp/essais && /tmp/essais
#include "ArcConfortCore.h"

#include <cstdio>
#include <random>
#include <string>
#include <vector>

using namespace ArcConfort;
using V3 = FRgb;

// ----- Couleurs -----

static float Lin(float V) { V /= 255.f; return V <= 0.04045f ? V / 12.92f : std::pow((V + 0.055f) / 1.055f, 2.4f); }
static V3 See(V3 C, int Eye)
{
	// Machado, Oliveira et Fernandes (2009), force 1 : protanopie, deutéranopie, tritanopie
	static const float M[3][9] = {
		{ 0.152286f, 1.052583f, -0.204868f, 0.114503f, 0.786281f, 0.099216f, -0.003882f, -0.048116f, 1.051998f },
		{ 0.367322f, 0.860646f, -0.227968f, 0.280085f, 0.672501f, 0.047413f, -0.011820f, 0.042940f, 0.968881f },
		{ 1.255528f, -0.076749f, -0.178779f, -0.078411f, 0.930809f, 0.147602f, 0.004733f, 0.691367f, 0.303900f } };
	if (Eye < 0) return C;
	const float* m = M[Eye];
	auto K = [](float V) { return std::clamp(V, 0.f, 1.f); };
	return { K(m[0] * C.R + m[1] * C.G + m[2] * C.B), K(m[3] * C.R + m[4] * C.G + m[5] * C.B), K(m[6] * C.R + m[7] * C.G + m[8] * C.B) };
}
static V3 Ok(V3 C)
{
	const float l = std::cbrt(0.4122214708f * C.R + 0.5363325363f * C.G + 0.0514459929f * C.B);
	const float m = std::cbrt(0.2119034982f * C.R + 0.6806995451f * C.G + 0.1073969566f * C.B);
	const float s = std::cbrt(0.0883024619f * C.R + 0.2817188376f * C.G + 0.6299787005f * C.B);
	return { 0.2104542553f * l + 0.7936177850f * m - 0.0040720468f * s, 1.9779984951f * l - 2.4285922050f * m + 0.4505937099f * s, 0.0259040371f * l + 0.7827717662f * m - 0.8086757660f * s };
}
/** Écart perçu (OKLab), en centièmes. */
static float Gap(V3 A, V3 B, int Eye)
{
	const V3 a = Ok(See(A, Eye)), b = Ok(See(B, Eye));
	return 100.f * std::sqrt((a.R - b.R) * (a.R - b.R) + (a.G - b.G) * (a.G - b.G) + (a.B - b.B) * (a.B - b.B));
}

struct FNamed { const char* Name; V3 C; };
static V3 Rgb(int R, int G, int B) { return { Lin(float(R)), Lin(float(G)), Lin(float(B)) }; }
// couleurs moyennes relevées dans de vraies captures du jeu, puis nos éléments (Arc::ElementColor)
static const std::vector<FNamed> Around = {
	{ "désert", Rgb(141, 70, 23) }, { "bois", Rgb(94, 53, 24) }, { "égouts", Rgb(67, 82, 70) }, { "eau des égouts", Rgb(41, 97, 79) }, { "pierre", Rgb(52, 49, 51) }, { "train", Rgb(75, 48, 32) },
	{ "feu", { 1.f, 0.32f, 0.04f } }, { "froid", { 0.35f, 0.88f, 1.f } }, { "foudre", { 1.f, 0.95f, 0.3f } }, { "eau", { 0.15f, 0.55f, 1.f } }, { "poison", { 0.42f, 1.f, 0.2f } }, { "magie", { 0.55f, 0.3f, 1.f } } };

static float Worst(V3 C, const std::vector<int>& Eyes, const char** Who = nullptr)
{
	float W = 1e9f;
	for (int E : Eyes) for (const FNamed& N : Around) { const float G = Gap(C, N.C, E); if (G < W) { W = G; if (Who) *Who = N.Name; } }
	return W;
}

static V3 Climb(V3 Start, const std::vector<int>& Eyes, std::mt19937& Rng)
{
	V3 Best = Start;
	float Score = Worst(Best, Eyes);
	std::normal_distribution<float> N(0.f, 1.f);
	for (int Run = 0; Run < 12; ++Run)
	{
		V3 At = Run == 0 ? Start : V3{ float(Rng() % 1000) / 999.f, float(Rng() % 1000) / 999.f, float(Rng() % 1000) / 999.f };
		float S = Worst(At, Eyes), Step = 0.25f;
		for (int i = 0; i < 6000; ++i)
		{
			V3 T{ std::clamp(At.R + N(Rng) * Step, 0.f, 1.f), std::clamp(At.G + N(Rng) * Step, 0.f, 1.f), std::clamp(At.B + N(Rng) * Step, 0.f, 1.f) };
			if (std::max({ T.R, T.G, T.B }) < 0.9f || Ok(T).R < 0.6f) continue; // ni terne ni sombre : elle doit sauter aux yeux
			const float Ts = Worst(T, Eyes);
			if (Ts > S) { S = Ts; At = T; }
			else Step = std::max(0.01f, Step * 0.9993f);
		}
		if (S > Score) { Score = S; Best = At; }
	}
	return Best;
}

// ----- Un combat simulé : trois sorts, des ennemis, un joueur qui combine et un qui tape au hasard -----

static bool bBasePays = false; // premier essai : vrai, et taper au hasard rapportait autant que combiner
struct FPlay { double Casts = 0, Combos = 0; };
static FPlay Fight(bool bClever, float Refund, float Delay, uint32_t Seed)
{
	std::mt19937 Rng(Seed);
	auto F = [&] { return float(Rng() % 100000) / 100000.f; };
	const EEl Kinds[] = { ElFire, ElCold, ElLightning, ElWater, ElOil, ElNone, ElNone };
	struct FS { EEl El; bool bHeavy; double Ready, Cd; } S[3];
	for (FS& X : S) X = { Kinds[Rng() % 7], F() < 0.35f, 0.0, (5.0 + 9.0 * F()) / 0.35 };
	uint32_t On = 0;
	double Until = 0, Last = -10, T = 0;
	FPlay P;
	const double Long = 240;
	const EEl Base = Kinds[Rng() % 7]; // l'arme peut porter un élément
	const bool bBaseHeavy = F() < 0.2f;
	double NextBase = 0;
	// seul un sort est récompensé, jamais l'attaque de base (une arme de glace gèle toute seule, coup après coup)
	auto Hit = [&](EEl El, bool bHeavy, bool bSpell)
	{
		const bool bCombo = IsCombo(El, bHeavy, On);
		if (bHeavy && (On & OnFrozen)) On = 0;
		uint32_t New = 0; double For = 0;
		if (El == ElFire) { New = On & (OnWet | OnFrozen) ? 0u : uint32_t(OnBurning); For = 4; On = 0; }
		else if (El == ElCold) { New = On & (OnWet | OnChilled) ? OnFrozen : OnChilled; For = New == OnFrozen ? 2.5 : 4; On &= OnFrozen; }
		else if (El == ElWater) { New = OnWet; For = 8; On &= ~uint32_t(OnBurning); }
		else if (El == ElOil) { New = OnOiled; For = 10; if (On & OnBurning) { On = 0; } }
		if (New) { On |= New; Until = T + For; }
		if (!bCombo || (!bSpell && !bBasePays)) return;
		++P.Combos;
		if (T - Last < Delay) return;
		Last = T;
		for (FS& X : S) X.Ready = AfterCombo(T, X.Ready, Refund);
	};
	for (; T < Long; T += 0.05)
	{
		if (T > Until) On = 0;
		if (F() < 0.05 / 6.0) On = 0; // cette cible tombe, on passe à la suivante
		if (T >= NextBase) { NextBase = T + 0.6; if (F() < 0.7f) Hit(Base, bBaseHeavy, false); }
		for (FS& X : S)
		{
			if (T < X.Ready) continue;
			if (bClever && !IsCombo(X.El, X.bHeavy, On))
			{
				// il garde ce sort si un autre, prêt ou presque, peut lui préparer la cible ; il lance d'abord celui qui prépare
				bool bWait = false;
				for (const FS& Y : S)
				{
					if (&Y == &X || Y.Ready > T + 2.5) continue;
					const uint32_t By = Y.El == ElFire ? uint32_t(OnBurning) : Y.El == ElCold ? uint32_t(OnChilled) : Y.El == ElWater ? uint32_t(OnWet) : Y.El == ElOil ? uint32_t(OnOiled) : 0u;
					bWait |= By && IsCombo(X.El, X.bHeavy, By) && T - X.Ready < 6.0;
				}
				if (bWait && !(X.El == ElOil)) continue; // huile et feu s'attendraient l'un l'autre : l'huile part la première
			}
			else if (!bClever && F() > 0.05f) continue; // il appuie quand il y pense
			X.Ready = T + X.Cd;
			++P.Casts;
			Hit(X.El, X.bHeavy, true);
			break;
		}
	}
	return P;
}
static double Casts(bool bClever, float Refund, float Delay)
{
	double Sum = 0;
	for (uint32_t s = 1; s <= 1500; ++s) Sum += Fight(bClever, Refund, Delay, s).Casts;
	return Sum / 1500 / 4; // par minute
}

int main()
{
	std::mt19937 Rng(7);
	const char* Eyes[] = { "vue habituelle", "rouge-vert", "bleu-jaune" };
	const int InGame[] = { Usual, RedGreen, Usual };
	const std::vector<int> Sets[] = { { -1 }, { 0, 1 }, { 2 } };
	const V3 Old = DangerOf(Usual);
	std::puts("COULEUR DU DANGER, écart avec ce qui lui ressemble le plus (plus haut = plus lisible)");
	for (int v = 0; v < 3; ++v)
	{
		const char *A = "", *B = "", *D = "";
		const float Was = Worst(Old, Sets[v], &A);
		const V3 C = Climb(Old, Sets[v], Rng);
		const float Got = Worst(C, Sets[v], &B), Kept = Worst(DangerOf(InGame[v]), Sets[v], &D);
		std::printf("  %-15s rose actuel %5.1f (%s) | meilleur trouvé %5.1f (%.2f %.2f %.2f, %s) | dans le jeu %5.1f (%s)\n", Eyes[v], Was, A, Got, C.R, C.G, C.B, B, Kept, D);
	}
	std::puts("BARRES ami / ennemi, écart");
	for (int v = 0; v < 3; ++v)
	{
		float W = 1e9f, O = 1e9f;
		for (int E : Sets[v]) { W = std::min(W, Gap(FriendOf(InGame[v]), FoeOf(InGame[v]), E)); O = std::min(O, Gap(FriendOf(Usual), FoeOf(Usual), E)); }
		std::printf("  %-15s avant %5.1f, dans le jeu %5.1f\n", Eyes[v], O, W);
	}

	std::puts("RECOMPENSE DES COMBOS, sorts lancés par minute (joueur au hasard, joueur qui combine)");
	bBasePays = true;
	{
		const double r = Casts(false, 0.f, 1.f), c = Casts(true, 0.f, 1.f);
		std::printf("  si l'attaque de base comptait : hasard %+5.1f %%, combine %+5.1f %%\n", 100 * (Casts(false, 0.3f, 1.f) / r - 1), 100 * (Casts(true, 0.3f, 1.f) / c - 1));
	}
	bBasePays = false;
	const double R0 = Casts(false, 0.f, 1.f), C0 = Casts(true, 0.f, 1.f);
	std::printf("  sans récompense : %.2f et %.2f\n", R0, C0);
	// but : celui qui combine en lance 10 % de plus (davantage rendrait le jeu trop facile), celui qui tape au hasard le moins possible
	auto Score = [&](float R, float D, double& Lazy, double& Smart)
	{
		Lazy = Casts(false, R, D) / R0 - 1; Smart = Casts(true, R, D) / C0 - 1;
		return -std::fabs(Smart - 0.10) * 2.0 - Lazy;
	};
	float R = 0.3f, D = 1.f, Sr = 0.08f, Sd = 0.6f;
	double L, S, Best = Score(R, D, L, S);
	std::printf("  départ      rend %.2f, au plus toutes les %.1f s : hasard %+5.1f %%, combine %+5.1f %%\n", R, D, 100 * L, 100 * S);
	for (int i = 0; i < 7; ++i)
	{
		bool bBetter = false;
		for (const auto& M : { std::pair<float, float>{ Sr, 0 }, { -Sr, 0 }, { 0, Sd }, { 0, -Sd }, { Sr, Sd }, { -Sr, -Sd } })
		{
			const float Tr = std::clamp(R + M.first, 0.02f, 0.6f), Td = std::clamp(D + M.second, 0.4f, 4.f);
			double Tl, Ts;
			const double T = Score(Tr, Td, Tl, Ts);
			if (T > Best) { Best = T; R = Tr; D = Td; L = Tl; S = Ts; bBetter = true; std::printf("  mieux       rend %.2f, au plus toutes les %.1f s : hasard %+5.1f %%, combine %+5.1f %%\n", R, D, 100 * L, 100 * S); }
		}
		if (!bBetter) { Sr *= 0.5f; Sd *= 0.5f; }
	}
	Score(ComboRefund, ComboDelay, L, S);
	std::printf("  dans le jeu rend %.2f, au plus toutes les %.1f s : hasard %+5.1f %%, combine %+5.1f %%\n", ComboRefund, ComboDelay, 100 * L, 100 * S);
	return 0;
}
