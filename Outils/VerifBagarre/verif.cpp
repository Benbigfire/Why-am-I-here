// Vérifie sans Unreal l'état soûl (ArcSoulCore.h) et ce qu'on attrape au saloon (ArcBagarreCore.h).
// g++ -std=c++20 -Wall -Wextra -I../../Source/Arcanes verif.cpp ../../Source/Arcanes/ArcMapCore.cpp -o /tmp/bagarre && /tmp/bagarre
#include "ArcSoulCore.h"
#include "ArcBagarreCore.h"
#include "ArcVillageCore.h"
#include <algorithm>
#include <cstdio>
#include <random>
static int Bad = 0;
static void Ok(bool B, const char* What) { if (!B) ++Bad; std::printf("%s  %s\n", B ? "ok   " : "RATÉ ", What); }

static void Soul()
{
	using namespace ArcSoul;
	// 1080p, caméra à 20 m : environ 1,35 pixel par cm
	const float Px = 1.35f, Dt = 1.f / 60.f;
	float W = 0.f, Most = 0.f, Fast = 0.f, Jerk = 0.f, Vx = 0.f, Vy = 0.f;
	FSway Was;
	for (int I = 0; I < 60 * 40; ++I)
	{
		W = Fade(W, I > 60 && I < 60 * 30, Dt);
		const FSway S = SwayAt(1000.0 + I * Dt, W);
		const float Nx = (S.X - Was.X) / Dt, Ny = (S.Y - Was.Y) / Dt;
		if (I) { Fast = std::max(Fast, std::hypot(Nx, Ny)); Jerk = std::max(Jerk, std::hypot(Nx - Vx, Ny - Vy)); }
		Vx = Nx; Vy = Ny; Was = S;
		Most = std::max(Most, std::hypot(S.X, S.Y));
	}
	std::printf("       image : au plus %.0f pixels, %.0f pixels/s\n", Most * Px, Fast * Px);
	Ok(Most * Px < 20.f, "l'image se déplace de moins de 20 pixels");
	Ok(Fast * Px < 45.f, "et lentement");
	Ok(Jerk * Px < 12.f, "sans à-coup, au début et à la fin aussi");
	Ok(W == 0.f && Was.X == 0.f, "sobre : l'image ne bouge plus du tout");
	Ok(ScreenChoice(0) == 1.f && ScreenChoice(1) < 0.5f && ScreenChoice(2) == 0.f, "option : normal, léger, coupé");
	std::mt19937 R(3); std::uniform_real_distribution<float> U(0.f, 1.f);
	int N = 0, Zero = 0;
	for (int I = 0; I < 20000; ++I) { N += Misses(U(R), 1.f); Zero += Misses(U(R), 0.f); }
	std::printf("       coups ratés par un ennemi soûl : %.0f %%\n", N / 200.f);
	Ok(N > 8000 && N < 10000 && Zero == 0, "il rate un peu moins d'un coup sur deux ; jamais avec DrunkClumsy 0");
	float V = 0.f, Mean = 0.f;
	for (int I = 0; I < 6000; ++I) { const float A = VeerAt(I * 0.02, 2.f, 1.f); V = std::max(V, std::fabs(A)); Mean += A / 6000; }
	Ok(V <= Veer && V > 20.f && std::fabs(Mean) < 3.f, "il zigzague, mais arrive quand même");
}

static void Saloon()
{
	using namespace ArcBagarre;
	int Seeds = 0, Few = 0, Hidden = 0, Off = 0, Far = 0, Out = 0, Shots = 0, Banked = 0, Bad2 = 0, NoCue = 0;
	float Long = 0.f, Short = 1e9f;
	std::mt19937 R(5); std::uniform_real_distribution<float> U(0.f, 1.f);
	for (; Seeds < 200; ++Seeds)
	{
		ArcMap::FMap M; ArcMap::Generate(M, Seeds, ArcMap::VillageFloor);
		M.Only = ArcVillage::Saloon;
		auto Free = [&](float X, float Y) { return M.Free(X, Y, 14.f); };
		int N[Kinds] = {};
		for (const FSpot& S : Gather(M.Items, ArcVillage::Saloon))
		{
			++N[S.Kind];
			// un héros (rayon 36) peut s'en approcher assez pour le prendre
			float Near = 1e9f;
			for (int a = 0; a < 24; ++a) for (float D = 20.f; D < Reach; D += 10.f) { const FPt P = Turn(S.P, a * 15.f, D, 0.f); if (M.Free(P.X, P.Y, 36.f)) { Near = std::min(Near, D); break; } }
			if (Near >= Reach) ++Far;
			if (M.RoomAt(S.P.X, S.P.Y) != ArcVillage::Saloon) ++Out;
			if (S.Kind == Baguette && S.Z < 10.f && !M.Free(S.P.X, S.P.Y, 1.f)) ++Hidden;
			if (S.Kind != Boule) continue;
			const FPt B{ M.Billard.P.X, M.Billard.P.Y };
			if (std::fabs(S.P.X - B.X) > FeltY || std::fabs(S.P.Y - B.Y) > FeltX) ++Off; // sa longueur suit Y
			// tirée dans une direction au hasard, avec ses rebonds
			for (int k = 0; k < 8; ++k)
			{
				++Shots;
				FPt P = S.P, D = Turn({}, 360.f * U(R), 1.f, 0.f); float L = 0.f;
				for (int b = 0; b <= ShotBanks; ++b)
				{
					const FStep T = Roll(P, D, ShotRange, Free);
					L += Dist(P, T.To); P = T.To; D = T.Dir;
					if (!Free(P.X, P.Y)) { ++Bad2; break; }
					if (!T.bWall) break;
					Banked += b == 0;
				}
				Long = std::max(Long, L); Short = std::min(Short, L);
			}
		}
		if (N[Boule] != 6 || N[Baguette] != 3) ++NoCue;
		if (N[Bouteille] < 3 || N[Verre] < 3) ++Few;
		if (Seeds == 0) std::printf("       un saloon : %d bouteilles, %d chopes, %d baguettes, %d boules\n", N[0], N[1], N[2], N[3]);
	}
	std::printf("       %d boules tirées : de %.0f à %.0f cm, %.0f %% touchent un mur\n", Shots, Short, Long, 100.f * Banked / Shots);
	std::printf("       hors de portée %d, hors de la salle %d, dans un meuble %d, hors du tapis %d, sans billard %d, trop peu %d, boule coincée %d\n", Far, Out, Hidden, Off, NoCue, Few, Bad2);
	Ok(!NoCue, "chaque saloon a son billard : six boules, trois baguettes");
	Ok(!Few, "et au moins trois bouteilles et trois chopes");
	Ok(!Far && !Out, "tout se ramasse sans être gêné par un meuble");
	Ok(!Hidden, "les baguettes appuyées ne sont pas dans la table");
	Ok(!Off, "les boules sont sur le tapis");
	Ok(!Bad2 && Short > 60.f, "une boule tirée sort toujours de la table, et ne finit jamais dans un mur");
	// le rebond : un mur droit
	const FStep W = Roll({ 0, 0 }, { 1, 0.5f }, 900.f, [](float X, float) { return X < 300.f; });
	Ok(W.bWall && W.Dir.X < 0.f && W.Dir.Y > 0.f, "sur un mur droit, elle repart comme une balle");
	bool bLow = false, bLeft = false;
	for (int i = 0; i < Shards; ++i) { for (float T = 0.f; T <= Life; T += 0.01f) bLow |= Shard(i, T, 120.f, 1.f, 0.f).P.Z < 2.9f; bLeft |= Shard(i, Life, 120.f, 1.f, 0.f).Size > 0.f; }
	Ok(!bLow && !bLeft, "les morceaux retombent sur le plancher, puis disparaissent");
}

int main()
{
	Soul();
	Saloon();
	std::printf(Bad ? "%d RATÉ(S)\n" : "Tout est bon.\n", Bad);
	return Bad;
}
