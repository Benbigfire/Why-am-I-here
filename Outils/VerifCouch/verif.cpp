// Vérifie sans Unreal que la caméra ne perd jamais un héros ni une salle entière vue de loin, et la taille des héros à l'écran :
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
		float Worst = 0.f, Lost = 0.f, Far[ArcMap::Rooms] = {}, Mean[ArcMap::Rooms] = {}, Seen = 0.f, SeenLeast = 1.f; int Groups = 0;
		std::mt19937 Rng(7);
		for (int Seed = 0; Seed < 40; ++Seed)
		{
			ArcMap::FMap M;
			ArcMap::Generate(M, Seed, 1 + Seed % 5);
			for (int Room = 0; Room < ArcMap::Rooms; ++Room)
			{
				std::vector<FPoint> P;
				for (const ArcMap::FSpot& C : M.Shown(Room, WallShown)) P.push_back({ C.X, C.Y, C.Z });
				const FFrame F = Fit(P.data(), int(P.size()), Aspect);
				Far[Room] = std::fmax(Far[Room], F.Dist);
				for (const FPoint& Q : P)
				{
					float X, Y;
					ToScreen(Q, F, Aspect, X, Y);
					Worst = std::fmax(Worst, std::fmax(std::fabs(X) - MarginX, std::fmax(Y - MarginTop, -Y - MarginLow)));
				}
				// des groupes de 1 à 4 héros n'importe où dans la salle
				const ArcMap::FRect& B = M.Box[Room];
				auto In = [&](float A0, float A1) { return A0 + (A1 - A0) * (Rng() % 1000) / 999.f; };
				for (int g = 0; g < 20; ++g)
				{
					std::vector<FPoint> H;
					for (int Tries = 0; int(H.size()) < 1 + g % 4 && Tries < 500; ++Tries) { const FPoint Q{ In(B.X0, B.X1), In(B.Y0, B.Y1), M.RoomZ(Room) }; if (M.Free(Q.X, Q.Y, 34)) H.push_back({ Q.X, Q.Y, M.FloorAt(Q.X, Q.Y) }); }
					// parfois tout le monde en haut des marches, ou à cheval entre le palier et le bas
					if (Room == ArcMap::StairRoom && g % 3 == 0) for (size_t i = g % 2; i < H.size(); ++i) H[i] = { M.Exit.X + In(-1, 1) * (M.ExitX - 40), M.Exit.Y + In(-1, 1) * (M.ExitY - 40), M.FloorAt(M.Exit.X, M.Exit.Y) };
					const FFrame G = UnderBanner(Near(F, H.data(), int(H.size()), Aspect), H.data(), int(H.size()), Aspect);
					Mean[Room] += G.Dist / (40 * 20);
					float X, Y;
					for (const FPoint& Q : H) for (float Up : { 0.f, HeroHead }) { ToScreen({ Q.X, Q.Y, Q.Z + Up }, G, Aspect, X, Y); Lost = std::fmax(Lost, std::fmax(std::fabs(X) - 1.f, std::fmax(Y - BannerLow - 0.001f, -Y - 0.9f))); }
					int On = 0, All = 0;
					for (float U = 0.05f; U < 1; U += 0.1f) for (float V = 0.05f; V < 1; V += 0.1f) { const FPoint Q{ B.X0 + (B.X1 - B.X0) * U, B.Y0 + (B.Y1 - B.Y0) * V, M.RoomZ(Room) }; if (!M.Free(Q.X, Q.Y, 0)) continue; ++All; ToScreen(Q, G, Aspect, X, Y); On += std::fabs(X) < 1.f && std::fabs(Y) < 1.f; }
					if (All) { Seen += float(On) / All; SeenLeast = std::fmin(SeenLeast, float(On) / All); ++Groups; }
				}
			}
		}
		std::printf("%s : avant 20 m, héros de %.0f px\n", S.Name, Pixels(2000.f));
		for (int Room = 0; Room < ArcMap::Rooms; ++Room) std::printf("       salle %d : au plus %.1f m, héros de %.0f px ; avec le groupe %.1f m, %.0f px\n", Room + 1, Far[Room] / 100.f, Pixels(Far[Room]), Mean[Room] / 100.f, Pixels(Mean[Room]));
		std::printf("       sol de la salle à l'image : %.0f %% en moyenne, %.0f %% au moins\n", 100 * Seen / Groups, 100 * SeenLeast);
		Check(Worst < 0.002f, "vue de loin : toute la salle est à l'image, au-dessus des panneaux");
		Check(Lost <= 0.f, "vue du jeu : aucun héros ne sort de l'image ni ne passe sous le bandeau");
	}
	std::printf("%d échec(s)\n", Failures);
	return Failures;
}
