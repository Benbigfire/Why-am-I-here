// Vérifie les règles des éléments et mesure leur coût, avec le code du jeu et de vraies maps.
#include "ArcElementsCore.h"
#include <chrono>
#include <cstdio>
#include <cmath>
#include <memory>
#include <set>
using namespace ArcElem;

static int Bad = 0;
static void Say(const char* What, bool bOk, const char* Fmt = "", double A = 0, double B = 0)
{
	std::printf("%s  %s ", bOk ? "ok  " : "RATE", What);
	std::printf(Fmt, A, B);
	std::printf("\n");
	Bad += !bOk;
}

struct FScene
{
	std::unique_ptr<ArcMap::FMap> M = std::make_unique<ArcMap::FMap>();
	FField F;
	float X = 0, Y = 0; // un endroit sec et dégagé
	int Wood = -1;
	FScene(unsigned Seed, int Floor)
	{
		ArcMap::Generate(*M, Seed, Floor);
		F.Build(*M);
		float Best = -1;
		for (int I = 0; I < G * G && Wood < 0; ++I) if (F.Burns(I)) Wood = I;
		std::vector<int> Near; // ce qui n'est pas de la pierre nue
		for (int J = 0; J < G * G; ++J) if (F.Basin(J) || F.Burns(J)) Near.push_back(J);
		for (int I = 0; I < G * G; I += 3)
		{
			const float PX = FField::CX(I), PY = FField::CY(I);
			if (F.Basin(I) || M->WallGap(PX, PY) < 250) continue;
			float D = 1e9f;
			for (int J : Near) D = std::min(D, std::hypot(FField::CX(J) - PX, FField::CY(J) - PY));
			D = std::min(D, M->WallGap(PX, PY));
			if (D > Best) { Best = D; X = PX; Y = PY; }
		}
	}
	void Run(float S) { for (float T = 0; T < S - 0.01f; T += 0.1f) F.Advance(0.1001f); }
	int Count(bool (FField::*Fn)(int) const) const { int N = 0; for (int I = 0; I < G * G; ++I) N += (F.*Fn)(I); return N; }
};

int main()
{
	FScene S(3, 4); // la galerie : tapis, tables, bibliothèques
	FField& F = S.F;
	Say("la galerie a de quoi brûler", S.Wood >= 0, "(%.0f cases)", S.Count(&FField::Burns));

	F.Spill(S.X, S.Y, 180, 1); S.Run(0.5f);
	const int W0 = S.Count(&FField::Wet); S.Run(4);
	const int W1 = S.Count(&FField::Wet); S.Run(24.5f);
	const int W2 = S.Count(&FField::Wet); S.Run(7);
	Say("l'eau s'étale", W1 > W0 && W1 < W0 * 2.2, "(%.0f puis %.0f cases)", W0, W1);
	Say("l'eau est encore là à 29 s", W2 > W1 * 0.9, "(%.0f cases)", W2);
	Say("l'eau a disparu à 36 s", S.Count(&FField::Wet) == 0 && F.NumWet == 0);

	F.Clear(); F.Ignite(S.X, S.Y, 200, 1);
	const int H0 = S.Count(&FField::Burning); S.Run(1);
	const int H1 = S.Count(&FField::Burning); S.Run(2);
	Say("le feu ne tient pas sur la pierre", H0 > 20 && H1 > 20 && S.Count(&FField::Burning) == 0, "(%.0f cases, éteint avant 3 s)", H0);
	const float WX = FField::CX(S.Wood), WY = FField::CY(S.Wood);
	F.Clear(); F.Ignite(WX, WY, 30, 1); S.Run(12);
	const int B = S.Count(&FField::Burning);
	Say("le feu tient sur le bois et le tissu, et s'y étend", B >= 4, "(%.0f cases après 12 s)", B);
	S.Run(60);
	Say("il finit par s'éteindre", S.Count(&FField::Burning) == 0);

	F.Clear(); F.Ignite(WX, WY, 40, 1); S.Run(6);
	const int A0 = S.Count(&FField::Burning);
	F.Spill(WX, WY, 260, 1);
	const int A1 = S.Count(&FField::Burning); S.Run(0.5f);
	const int A2 = S.Count(&FField::Burning); S.Run(2.5f);
	Say("l'eau éteint le feu peu à peu", A0 > 0 && A1 == A0 && A2 > 0 && S.Count(&FField::Burning) == 0, "(%.0f, puis %.0f, puis 0)", A1, A2);
	Say("elle s'évapore en même temps", !F.TakePuffs().empty());

	F.Clear(); F.Spill(S.X, S.Y, 200, 1); S.Run(1);
	Say("le feu ne prend pas sur l'eau", F.Ignite(S.X, S.Y, 100, 1) == 0 && !F.Burning(FField::At(S.X, S.Y)));
	F.Clear(); F.Spill(S.X, S.Y, 200, 1); S.Run(1); F.Freeze(S.X, S.Y, 300);
	Say("le froid prend l'eau en glace, qui ne conduit pas", F.Iced(FField::At(S.X, S.Y)) && F.Current(S.X, S.Y, 100, 1).empty());
	S.Run(10);
	Say("la glace redevient de l'eau", F.Wet(FField::At(S.X, S.Y)));

	F.Clear();
	Say("pas de courant sur la pierre sèche", F.Current(S.X, S.Y, 100, 1).empty());
	F.Spill(S.X, S.Y, 200, 1); S.Run(1);
	const auto P = F.Current(S.X, S.Y, 100, 5);
	std::set<int> In; for (const FNode& N : P) In.insert(N.Cell);
	bool bOrder = true; int Outside = 0;
	for (const FNode& N : P) { if (N.From >= 0 && P[N.From].At > N.At) bOrder = false; if (!F.Wet(N.Cell)) ++Outside; }
	Say("le courant court dans toute la flaque et pas ailleurs", int(In.size()) == S.Count(&FField::Wet) && bOrder && !Outside, "(%.0f cases, %.2f s)", double(In.size()), P.empty() ? 0 : P.back().At);

	F.Clear(); F.Spill(S.X, S.Y, 150, 1); S.Run(1);
	auto Mean = [&] { double M = 0, N = 0; for (int I = 0; I < G * G; ++I) if (F.Wet(I)) { M += FField::CX(I); ++N; } return N ? M / N : 0; };
	const double M0 = Mean(); F.Blow({ S.X - 300, S.Y, 1, 0, 700, 0.3f, 0.8f, 0 }); S.Run(1);
	Say("le vent pousse l'eau", Mean() > M0 + 40, "(%.0f cm)", Mean() - M0);
	F.Clear(); F.Ignite(S.X, S.Y, 150, 1); F.Blow({ S.X - 300, S.Y, 1, 0, 700, 0.3f, 0.8f, 0 }); S.Run(0.7f);
	Say("le vent souffle le feu sur la pierre", S.Count(&FField::Burning) == 0);
	F.Clear(); F.Ignite(WX, WY, 30, 1); S.Run(1.5f); const int V0 = S.Count(&FField::Burning);
	for (int K = 0; K < 3; ++K) { F.Blow({ WX, WY, 0, 0, 500, 0, 0.8f, 1 }); S.Run(0.8f); }
	const int V1 = S.Count(&FField::Burning);
	F.Clear(); F.Ignite(WX, WY, 30, 1); S.Run(3.9f);
	Say("le vent attise le feu sur le bois", V1 > S.Count(&FField::Burning), "(%.0f cases contre %.0f sans vent)", V1, S.Count(&FField::Burning)); (void)V0;

	// l'eau ne doit jamais quitter le sol, ni passer d'une salle à l'autre
	int Leaks = 0, Maps = 0;
	for (unsigned Seed = 1; Seed <= 12; ++Seed) for (int Fl = 1; Fl <= 5; ++Fl)
	{
		FScene T(Seed, Fl); ++Maps;
		T.F.Spill(T.X, T.Y, 600, 1); T.Run(6);
		for (int I = 0; I < G * G; ++I) if (T.F.Wet(I) && (!T.M->Walkable(FField::CX(I), FField::CY(I)) || std::fabs(T.F.Floor(I) - T.F.Floor(FField::At(T.X, T.Y))) > 1)) ++Leaks;
	}
	Say("l'eau reste dans sa salle", Leaks == 0, "(%.0f maps, %.0f fuites)", Maps, Leaks);

	// le pire : quatre joueurs qui inondent (rayon 140, un sort d'eau après réduction) et brûlent sans arrêt pendant une minute
	F.Clear(); int Peak = 0, Hot = 0; double Us = 0, Worst = 0, Img = 0; std::vector<std::uint8_t> T; unsigned Rnd = 1;
	auto R = [&] { Rnd = Rnd * 1103515245u + 12345u; return float((Rnd >> 16) & 0x7fff) / 32767.f * 2 - 1; };
	for (int K = 0; K < 600; ++K)
	{
		if (K % 12 == 0) F.Spill(S.X + R() * 900, S.Y + R() * 900, 140, 1);
		if (K % 15 == 7) F.Ignite(S.X + R() * 900, S.Y + R() * 900, 180, 1);
		const auto A = std::chrono::steady_clock::now(); F.Advance(0.1001f); const auto B2 = std::chrono::steady_clock::now(); F.Paint(T); const auto C = std::chrono::steady_clock::now();
		const double U = std::chrono::duration<double, std::micro>(B2 - A).count(); Us += U; Worst = std::max(Worst, U); Img += std::chrono::duration<double, std::micro>(C - B2).count();
		Peak = std::max(Peak, F.NumWet); Hot = std::max(Hot, F.NumHot);
	}
	Say("la surface mouillée reste bornée", Peak < WetCalm * 2, "(%.0f m² au plus, %.0f m² de feu)", Peak / 4., Hot / 4.);
	std::printf("coût, 10 fois par seconde : calcul %.0f µs (pire %.0f), image %.0f µs\n", Us / 600, Worst, Img / 600);
	const auto A = std::chrono::steady_clock::now(); size_t Nodes = 0; for (int K = 0; K < 50; ++K) Nodes = std::max(Nodes, F.Current(S.X, S.Y, 1500, K).size());
	std::printf("un courant dans %zu cases : %.0f µs\n", Nodes, std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - A).count() / 50);
	std::printf(Bad ? "%d RATE\n" : "tout est bon\n", Bad);
	return Bad != 0;
}
