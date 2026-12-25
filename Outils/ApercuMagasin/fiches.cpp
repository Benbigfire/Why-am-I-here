// La fiche d'une relique cache-t-elle un héros ? Groupes au hasard autour du magasin, filmés par la caméra commune.
//   g++ -O2 -std=c++17 -I../../Source/Arcanes fiches.cpp ../../Source/Arcanes/ArcShopCore.cpp ../../Source/Arcanes/ArcMapCore.cpp -o fiches && ./fiches
#include "ArcCouchFrame.h"
#include "ArcShopCard.h"
#include "ArcShopCore.h"
#include <cstdio>
#include <random>
using namespace ArcCouchFrame;

int main()
{
	std::mt19937 Rand(5);
	auto R = [&](float A, float B) { return std::uniform_real_distribution<float>(A, B)(Rand); };
	const float Sw = 1920, Sh = 1080, Top = Sh - 404;
	for (int Players = 2; Players <= 4; ++Players)
	{
		std::vector<ArcMap::FMap> Maps(5);
		for (int k = 0; k < 5; ++k) ArcMap::Generate(Maps[k], k, k + 1);
		int Shown = 0, Hid[3] = {}, Over = 0; double Moved = 0; // fixe, glissée, glissée et opaque malgré un héros dessous
		for (int t = 0; t < 40000; ++t)
		{
			// quelques-uns devant un socle, les autres autour
			const ArcMap::FMap& M = Maps[t % 5];
			static const std::vector<ArcMap::FPt> Shops = [&] { std::vector<ArcMap::FPt> O; for (const ArcMap::FMap& X : Maps) O.push_back(ArcShop::FindPlace(X)); return O; }();
			const ArcMap::FPt Shop = Shops[t % 5];
			std::vector<FPoint> P; std::vector<bool> Buys;
			for (int i = 0; i < Players; ++i)
			{
				const bool B = R(0, 1) < 0.6f; const ArcMap::FPt S = ArcShop::StandAt(int(R(0, 3.999f)));
				Buys.push_back(B);
				P.push_back(B ? FPoint{ S.X - R(75, 120), S.Y + R(-45, 45), 95 } : FPoint{ R(-900, 250), R(-900, 900), 95 });
			}
			for (FPoint& Q : P) { Q.X += Shop.X; Q.Y += Shop.Y; }
			// la caméra montre toute la salle du boss ; hauteurs comptées depuis son sol
			std::vector<FPoint> Room;
			for (const ArcMap::FPt& C : M.Outline(ArcMap::BossRoom)) { Room.push_back({ C.X, C.Y, 0 }); if (C.X > M.Hx - 1) Room.push_back({ C.X, C.Y, WallShown }); }
			const FFrame F = Fit(Room.data(), int(Room.size()), Sw / Sh);
			// chaque héros à l'écran, des pieds au chapeau
			std::vector<ArcShopCard::FSpan> Wide, Low;
			for (const FPoint& Q : P)
			{
				float X, Y0, Y1, Dummy;
				ToScreen({ Q.X, Q.Y, 0 }, F, Sw / Sh, X, Y0); ToScreen({ Q.X, Q.Y, 200 }, F, Sw / Sh, Dummy, Y1);
				const float Px = 55.f / (F.Dist * std::tan(FovDeg * 0.5f * 3.14159265f / 180)) * Sw / 2, Cx = (X + 1) * Sw / 2;
				Low.push_back({ (1 - Y1) * Sh / 2, (1 - Y0) * Sh / 2 });
				Wide.push_back({ Cx - Px, Cx + Px });
			}
			std::vector<ArcShopCard::FSpan> Busy;
			for (int i = 0; i < Players; ++i) if (Low[i].B > Top + 12 && Low[i].A < Top + ArcShopCard::H) Busy.push_back(Wide[i]);
			std::vector<float> At(Players); for (int i = 0; i < Players; ++i) At[i] = Sw * (i + 0.5f) / Players;
			const std::vector<float> Home = At;
			for (int Turn = 0; Turn < 3; ++Turn) for (int i = 0; i < Players; ++i) if (Buys[i])
			{
				std::vector<ArcShopCard::FSpan> Cards;
				for (int k = 0; k < Players; ++k) if (k != i && Buys[k]) Cards.push_back({ At[k] - ArcShopCard::W / 2, At[k] + ArcShopCard::W / 2 });
				At[i] = ArcShopCard::Place(Home[i], At[i], Sw, 1, Busy, Cards);
			}
			for (int i = 0; i < Players; ++i) if (Buys[i])
			{
				++Shown; Moved += std::fabs(At[i] - Home[i]);
				Hid[0] += ArcShopCard::Hidden(Home[i], ArcShopCard::W / 2, Busy) > 25;
				Hid[1] += ArcShopCard::Hidden(At[i], ArcShopCard::W / 2, Busy) > 25;
				for (int k = 0; k < i; ++k) Over += Buys[k] && std::fabs(At[i] - At[k]) < ArcShopCard::W;
			}
		}
		printf("%d joueurs : fiche fixe, un heros cache %.1f %% du temps ; elle glisse, %.1f %% (la, le fond devient transparent) ; deplacement moyen %.0f px ; fiches qui se chevauchent %d\n",
			Players, 100. * Hid[0] / Shown, 100. * Hid[1] / Shown, Moved / Shown, Over);
	}
}
