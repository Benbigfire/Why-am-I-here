// Vérifie sans Unreal que la caméra ne perd jamais un héros ni une salle entière vue de loin, et la taille des héros à l'écran :
//   g++ -O2 -std=c++17 -I Source/Arcanes Outils/VerifCouch/verif.cpp Source/Arcanes/ArcMapCore.cpp -o /tmp/verif && /tmp/verif
#include "ArcBossFrame.h"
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
		float Worst = 0.f, Lost = 0.f, Side = 0.f, Back = 0.f, Far[ArcMap::Rooms] = {}, Mean[ArcMap::Rooms] = {}, Seen = 0.f, SeenLeast = 1.f; int Groups = 0;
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
				const ArcMap::FRect& B = M.Box[Room];
				// collés aux deux coins de devant, puis aux quatre : corps et arme à l'image, sans trop reculer
				std::vector<FPoint> Corners;
				for (int c = 0; c < 4; ++c)
				{
					float Best = 1e9f; FPoint At{ 0, 0, 0 };
					for (float U = 0; U < 700; U += 20) for (float V = 0; V < 700 && U + V < Best; V += 20)
					{
						const float X = c / 2 ? B.X1 - U : B.X0 + U, Y = c % 2 ? B.Y1 - V : B.Y0 + V;
						if (M.Free(X, Y, 34)) { Best = U + V; At = { X, Y, M.FloorAt(X, Y) }; }
					}
					Corners.push_back(At);
					if (c != 1 && c != 3) continue;
					const FFrame G = UnderBanner(Near(F, Corners.data(), c + 1, Aspect), Corners.data(), c + 1, Aspect);
					if (c == 1) Back = std::fmax(Back, G.Dist / F.Dist - 1.f);
					for (const FPoint& Q : Corners) for (float Up : { 0.f, HeroHead }) for (float W : { -HeroSide, HeroSide }) { float X, Y; ToScreen({ Q.X, Q.Y + W, Q.Z + Up }, G, Aspect, X, Y); Side = std::fmax(Side, std::fabs(X)); }
				}
				// des groupes de 1 à 4 héros n'importe où dans la salle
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
		std::printf("       deux héros collés aux coins de devant : recul de %.0f %% au plus sur la vue de toute la salle\n", 100 * Back);
		Check(Side < 1.f, "héros collés aux coins : aucun n'est coupé par un côté de l'image");
		Check(Lost <= 0.f, "vue du jeu : aucun héros ne sort de l'image ni ne passe sous le bandeau");
	}
	// Contre un boss, sa barre de vie est juste au-dessus des sorts : personne derrière elle, et la tête du boss à l'image.
	// Puis avec une barre que le joueur a agrandie, et une autre qu'il a mise en haut (Options, Interface) : moins de tirages.
	const ArcAth::FSet Choices[] = { {}, { 0, 0, 1.6f }, { 0, -780, 1.2f } };
	const char* ChoiceNames[] = { "barre par défaut", "barre agrandie", "barre en haut" };
	struct FBoss { const char* Name; float Ahead, Top; };
	const FBoss Bosses[] = { { "Micacaël", 0, 340 }, { "maître de forge", 0, 385 }, { "toiles du peintre", 0, 360 }, { "Matriarche", 0, 540 }, { "Vorgath au sol", 300, 580 } };
	for (int c = 0; c < 3; ++c) for (const FScreen& S : Screens)
	{
		const float Aspect = S.W / S.H;
		ArcAth::Layout().Of[ArcAth::Boss] = Choices[c];
		const ArcAth::FBand Free = ArcBossFrame::Band(Aspect);
		std::mt19937 Rng(11);
		auto In = [&](float A0, float A1) { return A0 + (A1 - A0) * (Rng() % 1000) / 999.f; };
		float Lost = 0.f, Low = 1.f;
		std::printf("%s, salle du boss, %s : pieds au-dessus de %.2f, tête sous %.2f\n", S.Name, ChoiceNames[c], -Free.Feet, Free.Head);
		for (const FBoss& B : Bosses)
		{
			int Cut = 0, CutBefore = 0, All = 0; float Bar = 0.f, Mean = 0.f, Most = 1.f;
			for (int Seed = 0; Seed < (c ? 5 : 20); ++Seed)
			{
				ArcMap::FMap M;
				ArcMap::Generate(M, Seed, 1 + Seed % 5);
				const ArcMap::FRect& R = M.Box[ArcMap::BossRoom];
				std::vector<FPoint> P;
				for (const ArcMap::FSpot& C : M.Shown(ArcMap::BossRoom, WallShown)) P.push_back({ C.X, C.Y, C.Z });
				const FFrame F = Fit(P.data(), int(P.size()), Aspect);
				for (int g = 0; g < 40; ++g)
				{
					std::vector<FPoint> H;
					FPoint Boss{ 0, 0, 0 };
					for (int Tries = 0; int(H.size()) < 1 + g % 4 && Tries < 500; ++Tries) { const FPoint Q{ In(R.X0, R.X1), In(R.Y0, R.Y1), 0 }; if (M.Free(Q.X, Q.Y, 34)) H.push_back({ Q.X, Q.Y, M.FloorAt(Q.X, Q.Y) }); }
					for (int Tries = 0; Tries < 500; ++Tries) { Boss = { In(R.X0, R.X1), In(R.Y0, R.Y1), 0 }; if (M.Free(Boss.X, Boss.Y, 150)) break; }
					const float Yaw = In(0, 6.283f);
					const FPoint Head{ Boss.X + std::cos(Yaw) * B.Ahead, Boss.Y + std::sin(Yaw) * B.Ahead, M.FloorAt(Boss.X, Boss.Y) + B.Top };
					const FFrame F0 = UnderBanner(Near(F, H.data(), int(H.size()), Aspect), H.data(), int(H.size()), Aspect);
					const FFrame F1 = ArcBossFrame::OverBar(F0, H.data(), int(H.size()), Aspect, Free.Feet);
					const FFrame F2 = ArcBossFrame::ShowHead(F1, Head, H.data(), int(H.size()), Aspect, Free);
					float X, Y;
					++All;
					ToScreen(Head, F0, Aspect, X, Y); CutBefore += Y > 1.f;
					ToScreen(Head, F2, Aspect, X, Y); Cut += Y > 1.f;
					for (float K : { 0.f, 0.3f, 0.7f, 1.f })
					{
						const FFrame G = ArcBossFrame::Mix(F1, F2, K);
						for (const FPoint& Q : H) for (float Up : { 0.f, HeroHead })
						{
							ToScreen({ Q.X, Q.Y, Q.Z + Up }, G, Aspect, X, Y);
							Lost = std::fmax(Lost, std::fmax(std::fabs(X), std::fabs(Y)) - 1.f);
							if (Up <= 0.f) Low = std::fmin(Low, Y);
						}
					}
					Bar += F1.Dist / F0.Dist; Mean += F2.Dist / F0.Dist; Most = std::fmax(Most, F2.Dist / F0.Dist);
				}
			}
			std::printf("       %-18s tête hors de l'image %.1f %% du temps (%.1f %% avec la vue ordinaire) ; recul %.0f %% pour la barre, %.0f %% avec la tête, %.0f %% au plus\n", B.Name, 100.f * Cut / All, 100.f * CutBefore / All, 100 * Bar / All - 100, 100 * Mean / All - 100, 100 * Most - 100);
		}
		std::printf("       pieds les plus bas : %.2f\n", Low);
		Check(Low > -Free.Feet - 0.01f, "contre un boss : aucun héros derrière sa barre de vie");
		Check(Lost <= 0.f, "contre un boss : aucun héros ne sort de l'image");
	}
	std::printf("%d échec(s)\n", Failures);
	return Failures;
}
