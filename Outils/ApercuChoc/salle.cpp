// Les ennemis projetés restent dans leur salle : ici aucun mur ne les arrête, seule la barrière (FMap::Holds) agit.
// g++ -std=c++17 -O2 -I../../Source/Arcanes salle.cpp ../../Source/Arcanes/ArcMapCore.cpp -o /tmp/salle && /tmp/salle
#include "ArcMapCore.h"
#include <cmath>
#include <cstdio>
#include <random>
using namespace ArcMap;

static std::mt19937 Gen(7);
static float U(float A, float B) { return std::uniform_real_distribution<float>(A, B)(Gen); }

/** Vrai si ce vol sort de la salle. Les images durent de 8 à 50 ms, la vitesse est la plus forte du jeu. */
static bool Leaves(const FMap& M, FPt P, float R, bool bGuard)
{
	const int Room = M.RoomAt(P.X, P.Y);
	const float A = U(0.f, 6.283f);
	FPt Kept = P, V{ 1100.f * std::cos(A), 1100.f * std::sin(A) };
	bool bOut = false;
	for (int i = 0; i < 60; ++i)
	{
		const float Dt = U(1 / 120.f, 1 / 20.f);
		P.X += V.X * Dt; P.Y += V.Y * Dt;
		if (bGuard && M.Holds(Room, P.X, P.Y, R)) Kept = P;
		else if (bGuard) { P = Kept; V.X *= -0.35f; V.Y *= -0.35f; }
		bOut |= M.RoomAt(P.X, P.Y) != Room || !M.Walkable(P.X, P.Y);
	}
	return bOut;
}

int main()
{
	static FMap M;
	long Flights = 0, Wrong = 0, Open = 0, Guarded = 0;
	for (int F = 0; F < Floors; ++F) for (int S = 0; S < 10; ++S)
	{
		Generate(M, 1000 + S, F);
		for (int i = 0; i < 8000; ++i)
		{
			const FPt P{ U(-Half, Half), U(-Half, Half) };
			const float R = U(30.f, 75.f);
			if (!M.Free(P.X, P.Y, R)) continue;
			++Flights;
			Wrong += !M.Holds(M.RoomAt(P.X, P.Y), P.X, P.Y, 0.f); // un endroit normal ne doit jamais être refusé
			Open += Leaves(M, P, R, false);
			Guarded += Leaves(M, P, R, true);
		}
	}
	printf("%ld vols ; endroits refusés à tort : %ld ; sortis sans barrière : %ld, avec : %ld\n", Flights, Wrong, Open, Guarded);
	return Wrong || Guarded ? 1 : 0;
}
