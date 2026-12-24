// Vérifie sans Unreal que la caméra montre chaque salle en entier, et la taille des héros à l'écran :
//   g++ -O2 -std=c++17 -I Source/Arcanes Outils/VerifCouch/verif.cpp Source/Arcanes/ArcMapCore.cpp -o /tmp/verif && /tmp/verif
#include "ArcCouchFrame.h"
#include "ArcMapCore.h"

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
	struct FScreen { const char* Name; float W, H; };
	const FScreen Screens[] = { { "Steam Deck 1280x800", 1280, 800 }, { "PC 1920x1080", 1920, 1080 }, { "large 2560x1080", 2560, 1080 } };
	constexpr float HeroTall = 184.f;
	for (const FScreen& S : Screens)
	{
		const float Aspect = S.W / S.H, TanH = std::tan(Rad(FovDeg) * 0.5f);
		// un héros debout, vu d'en haut : sa hauteur se tasse
		auto Pixels = [&](float Dist) { return HeroTall * std::cos(Rad(PitchDeg)) / (Dist * TanH) * S.W * 0.5f; };
		float Worst = 0.f, Far[ArcMap::Rooms] = {};
		for (int Seed = 0; Seed < 40; ++Seed)
		{
			ArcMap::FMap M;
			ArcMap::Generate(M, Seed, 1 + Seed % 5);
			for (int Room = 0; Room < ArcMap::Rooms; ++Room)
			{
				std::vector<FPoint> P;
				for (const ArcMap::FPt& C : M.Outline(Room)) { P.push_back({ C.X, C.Y, M.RoomZ(Room) }); if (C.X > M.Box[Room].X1 - 1) P.push_back({ C.X, C.Y, M.RoomZ(Room) + WallShown }); }
				const FFrame F = Fit(P.data(), int(P.size()), Aspect);
				Far[Room] = std::fmax(Far[Room], F.Dist);
				for (const FPoint& Q : P)
				{
					float X, Y;
					ToScreen(Q, F, Aspect, X, Y);
					Worst = std::fmax(Worst, std::fmax(std::fabs(X) - MarginX, std::fmax(Y - MarginTop, -Y - MarginLow)));
				}
			}
		}
		std::printf("%s : avant 20 m, héros de %.0f px\n", S.Name, Pixels(2000.f));
		for (int Room = 0; Room < ArcMap::Rooms; ++Room) std::printf("       salle %d : au plus %.1f m, héros de %.0f px\n", Room + 1, Far[Room] / 100.f, Pixels(Far[Room]));
		Check(Worst < 0.002f, "toute la salle est à l'image, au-dessus des panneaux");
	}
	std::printf("%d échec(s)\n", Failures);
	return Failures;
}
