// Vérifie le petit saut sans Unreal : on se pose toujours au sec et au large, et on passe les canaux.
//   g++ -O2 -std=c++17 -I Source/Arcanes Outils/VerifSaut/verif.cpp Source/Arcanes/ArcMapCore.cpp -o /tmp/saut && /tmp/saut
#include "ArcJumpCore.h"

#include <cstdio>
#include <random>

using namespace ArcMap;

int main()
{
	std::mt19937 Rng(5);
	auto U = [&](float A, float B) { return A + (B - A) * (Rng() % 100000) / 99999.f; };
	int Bad = 0;
	for (int Floor = 1; Floor <= Floors; ++Floor)
	{
		int Jumps = 0, Rolls = 0, Canals = 0, Crossed = 0, Out = 0, Wet = 0; float Sum = 0;
		for (int Seed = 0; Seed < 25; ++Seed)
		{
			FMap M;
			Generate(M, Seed, Floor);
			for (int n = 0; n < 4000; ++n)
			{
				const FPt P{ U(-Half, Half), U(-Half, Half) };
				if (!M.Free(P.X, P.Y, 38)) continue;
				// face au canal une fois sur deux, comme un joueur ; sinon n'importe où
				const float A = n % 2 ? U(0, 6.2832f) : 1.5707963f * (Rng() % 4);
				const FPt D{ std::cos(A), std::sin(A) };
				const float R = ArcJump::Reach(M, P, D);
				const bool bWet = M.At(P.X, P.Y) == ECell::Eau;
				if (Floor == 1 && n % 2 == 0 && M.RoomAt(P.X, P.Y) < BossRoom)
				{
					bool bAhead = false;
					for (float S = 20; S <= ArcJump::Look; S += 20) bAhead |= M.At(P.X + D.X * S, P.Y + D.Y * S) == ECell::Eau;
					if (bWet) { ++Wet; Out += R > 0; }
					else if (bAhead && M.At(P.X, P.Y) == ECell::Sol) { ++Canals; Crossed += R > 0; }
				}
				if (R <= 0) { ++Rolls; continue; }
				++Jumps; Sum += R;
				const FPt E{ P.X + D.X * R, P.Y + D.Y * R };
				const bool bOk = R <= ArcJump::Longest && M.Free(E.X, E.Y, 38) && M.At(E.X, E.Y) != ECell::Eau && M.RoomAt(E.X, E.Y) == M.RoomAt(P.X, P.Y);
				if (!bOk) { ++Bad; std::printf("mal pose : graine %d, etage %d, (%.0f, %.0f)\n", Seed, Floor, P.X, P.Y); }
			}
		}
		std::printf("etage %d : %d sauts, %d roulades ; saut moyen %.0f cm\n", Floor, Jumps, Rolls, Jumps ? Sum / Jumps : 0.f);
		if (Canals) std::printf("          devant un canal, tout droit : passe %d fois sur %d ; depuis l'eau, ressort d'un bond %d fois sur %d\n", Crossed, Canals, Out, Wet);
	}
	float Z = 0, Top = 0;
	for (float Left = ArcJump::Time; Left > 0; Left -= 0.001f) { Z += ArcJump::Rise(Left) * 0.001f; Top = std::max(Top, Z); }
	std::printf("sommet %.0f cm, arrivee a %.0f cm du depart ; %d erreur(s)\n", Top, Z, Bad);
	return Bad || Top < 120 || std::abs(Z) > 3;
}
