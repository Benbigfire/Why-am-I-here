// Vérifie le cadrage du couch coop sans Unreal :
//   g++ -std=c++17 -I Source/Arcanes Outils/VerifCouch/verif.cpp -o /tmp/verif && /tmp/verif
#include "ArcCouchFrame.h"

#include <cstdio>
#include <random>

using namespace ArcCouchFrame;

static int Failures = 0;
static void Check(bool bOk, const char* What)
{
	std::printf("%s  %s\n", bOk ? "ok   " : "ECHEC", What);
	if (!bOk) ++Failures;
}

int main()
{
	std::mt19937 Rng(7);
	std::uniform_real_distribution<float> Ground(-2600.f, 2600.f), Height(0.f, 200.f);

	// 1. tous les héros restent dans la zone prévue de l'image, de 2 à 4 joueurs, sur plusieurs formats d'écran
	float WorstX = 0.f, Top = -1.f, Bottom = 1.f;
	for (float Aspect : { 16.f / 9.f, 16.f / 10.f, 21.f / 9.f })
	{
		for (int Try = 0; Try < 200000; ++Try)
		{
			const int N = 2 + Try % 3;
			FPoint P[4];
			for (int i = 0; i < N; ++i) P[i] = { Ground(Rng), Ground(Rng), Height(Rng) };
			const FFrame F = Fit(P, N, Aspect);
			for (int i = 0; i < N; ++i)
			{
				float X, Y;
				ToScreen(P[i], F, Aspect, X, Y);
				WorstX = std::fmax(WorstX, std::fabs(X));
				Top = std::fmax(Top, Y);
				Bottom = std::fmin(Bottom, Y);
			}
		}
	}
	std::printf("       plus loin du centre : %.3f en largeur, %.3f en haut, %.3f en bas\n", WorstX, Top, Bottom);
	Check(WorstX <= MarginX + 0.002f && Top <= 0.86f && Bottom >= -0.62f, "aucun héros hors de l'image ni sous les panneaux");

	// 2. distances de séparation à deux
	auto SplitAt = [](bool bSide)
	{
		for (float D = 0.f; D < 8000.f; D += 10.f)
		{
			const FPoint P[2] = { {0, 0, 90}, {bSide ? 0 : D, bSide ? D : 0, 90} };
			if (Fit(P, 2, 16.f / 9.f).Dist > SplitDist) return D;
		}
		return 0.f;
	};
	const float Side = SplitAt(true), Depth = SplitAt(false);
	std::printf("       l'écran se coupe à %.0f m côte à côte, %.0f m l'un derrière l'autre\n", Side / 100.f, Depth / 100.f);
	Check(Side > 2000.f && Depth > 1000.f, "on peut s'écarter avant que l'écran se coupe");

	// 3. un joueur qui hésite pile à la limite ne fait pas clignoter l'écran
	FSplitter S;
	int Changes = 0;
	for (int i = 0; i < 6000; ++i)
	{
		const bool bBefore = S.bSplit;
		S.Update(SplitDist + 150.f * std::sin(i * 0.2f), 1.f / 60.f);
		Changes += bBefore != S.bSplit;
	}
	Check(Changes == 1, "pas de clignotement à la limite");
	for (int i = 0; i < 60; ++i) S.Update(MinDist, 1.f / 60.f);
	Check(!S.bSplit, "l'image se recolle quand on se rejoint");

	// 4. la coupure ne change pas la taille des héros (pixels par mètre, écran de 1920)
	const float TanH = std::tan(FovDeg * 0.5f * 3.14159265f / 180.f);
	const float Before = 960.f / (SplitDist * TanH);
	for (int N = 2; N <= 4; ++N)
	{
		const float Width = N == 3 ? 320.f : 480.f;
		const float After = Width / (HeroArm * std::tan(SplitFov(N) * 0.5f * 3.14159265f / 180.f));
		std::printf("       à %d : champ %.1f degrés, taille x%.2f\n", N, SplitFov(N), After / Before);
		Check(After / Before > 0.8f && After / Before < 1.05f, "les héros gardent leur taille à la coupure");
	}

	std::printf("%d échec(s)\n", Failures);
	return Failures;
}
