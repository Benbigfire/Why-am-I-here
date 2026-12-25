// Vérifie sans Unreal la place des éléments de l'interface (Options, Interface) sur tous les écrans, seul et à plusieurs :
//   g++ -O2 -std=c++17 -Wall -Wextra -Wshadow -I Source/Arcanes Outils/VerifAth/verif.cpp -o /tmp/verifath && /tmp/verifath
#include "ArcAthCore.h"

#include <cstdio>
#include <random>

using namespace ArcAth;

static int Failures = 0;
static void Check(bool bOk, const char* What)
{
	std::printf("%s  %s\n", bOk ? "ok   " : "ECHEC", What);
	if (!bOk) ++Failures;
}

int main()
{
	const char* Names[] = { "héros", "sorts", "panneaux", "boss", "carte", "étage", "annonce", "journal" };
	struct FSize { const char* Name; float W, H; };
	const FSize Sizes[] = { { "Steam Deck 1280x800", 1280, 800 }, { "PC 1920x1080", 1920, 1080 }, { "large 2560x1080", 2560, 1080 }, { "4:3 1024x768", 1024, 768 } };
	std::mt19937 Rng(3);
	auto In = [&](float A, float B) { return A + (B - A) * float(Rng() % 10000) / 9999.f; };
	for (const FSize& Z : Sizes)
	{
		bool bInside = true, bStart = true, bFree = true, bApart = true, bFixed = true;
		for (int Seats = 0; Seats <= 4; ++Seats)
		{
			FScreen Sc;
			Sc.Wide = High * Z.W / Z.H;
			Sc.bCouch = Seats > 0;
			Sc.Seats = Seats > 0 ? Seats : 1;
			const auto Inside = [&](const FRect& R) { return R.X0 > -0.1f && R.Y0 > -0.1f && R.X1 < Sc.Wide + 0.1f && R.Y1 < High + 0.1f; };
			for (int p = 0; p < NumPieces; ++p)
			{
				if (!IsUsed(p, Sc.bCouch)) continue;
				for (int s = 0; s < (p == Panneaux ? Sc.Seats : 1); ++s)
				{
					const FRect B = Base(p, Sc, s);
					if (!Inside(B)) { bInside = false; std::printf("       %s sort de l'écran au départ\n", Names[p]); }
					for (int q = 0; q < NumPieces; ++q)
					{
						// le fil d'événements se range sous les effets du héros (AArcHUD::FeedTop)
						if (q == p || !IsUsed(q, Sc.bCouch) || (p == Heros && q == Journal) || (p == Journal && q == Heros)) continue;
						if (B.Touches(Base(q, Sc))) { bStart = false; std::printf("       %s touche %s au départ, %d joueur(s)\n", Names[p], Names[q], Sc.Seats); }
					}
				}
				for (int i = 0; i < 4000; ++i)
				{
					const FSet Set{ In(-3000, 3000), In(-1500, 1500), In(0.3f, 2.f) }, Kept = Settle(p, Set, Sc), Twice = Settle(p, Kept, Sc);
					bFixed &= std::fabs(Twice.Dx - Kept.Dx) + std::fabs(Twice.Dy - Kept.Dy) + std::fabs(Twice.Size - Kept.Size) < 0.01f;
					FRect Last;
					for (int s = 0; s < (p == Panneaux ? Sc.Seats : 1); ++s)
					{
						const FRect R = Place(p, Set, Sc, s).Of(Base(p, Sc, s));
						bInside &= Inside(R);
						if (s > 0) bApart &= Last.X1 < R.X0 + 0.1f;
						Last = R;
					}
				}
				// chaque élément peut atteindre les quatre bords
				for (float Size : { MinSize, 1.f })
				{
					const FRect A = Place(p, { -9999, -9999, Size }, Sc).Of(Base(p, Sc)), B = Place(p, { 9999, 9999, Size }, Sc, Sc.Seats - 1).Of(Base(p, Sc, Sc.Seats - 1));
					bFree &= std::fabs(A.X0) + std::fabs(A.Y0) + std::fabs(B.X1 - Sc.Wide) + std::fabs(B.Y1 - High) < 0.2f;
				}
			}
		}
		std::printf("%s\n", Z.Name);
		Check(bStart, "au départ, aucun élément n'en touche un autre");
		Check(bInside, "quel que soit le réglage, rien ne sort de l'écran");
		Check(bApart, "à plusieurs, les panneaux ne se chevauchent jamais");
		Check(bFree, "chaque élément va jusqu'aux quatre bords");
		Check(bFixed, "un réglage enregistré ne bouge plus quand on le relit");
	}
	const FPlace Same = Place(Boss, {}, {});
	Check(Same.S == 1.f && Same.Tx == 0.f && Same.Ty == 0.f, "sans réglage, tout est dessiné exactement à sa place de départ");
	std::printf("%d échec(s)\n", Failures);
	return Failures;
}
