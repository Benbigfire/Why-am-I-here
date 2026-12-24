// Vérifie le magasin sans Unreal : sa place dans les étages, son stock, et ce qu'on peut acheter.
//   g++ -O2 -std=c++17 -I../../Source/Arcanes verif.cpp ../../Source/Arcanes/ArcShopCore.cpp ../../Source/Arcanes/ArcMapCore.cpp -o verif
//   ./verif 500 0           500 tours à partir de la graine 0
//   ./verif place 12 1      place du magasin, graine 12, étage 1 : X Y
#include "ArcShopCore.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <set>
#include <algorithm>
using namespace ArcMap;

/** Cases accessibles depuis l'escalier pour un corps de rayon R. */
static std::set<int> Flood(const FMap& M, float R)
{
	const int K = N * 2; const float S = 2 * Half / K;
	auto C = [&](int a) { return FPt{ (a / K + 0.5f) * S - Half, (a % K + 0.5f) * S - Half }; };
	int Start = -1; float BestD = 1e9f;
	for (int a = 0; a < K * K; ++a) { const FPt P = C(a); const float D = std::hypot(P.X - M.Stairs.X, P.Y - M.Stairs.Y); if (D < BestD && M.Free(P.X, P.Y, R)) { BestD = D; Start = a; } }
	std::set<int> Seen{ Start }; std::vector<int> Q{ Start };
	while (!Q.empty())
	{
		const int a = Q.back(); Q.pop_back();
		for (int d : { -K, K, -1, 1 }) { const int b = a + d; if (b < 0 || b >= K * K || (std::abs(d) == 1 && b / K != a / K) || Seen.count(b)) continue; const FPt P = C(b); if (M.Free(P.X, P.Y, R)) { Seen.insert(b); Q.push_back(b); } }
	}
	return Seen;
}

int main(int Argc, char** Argv)
{
	using namespace ArcShop;
	if (Argc > 3 && !strcmp(Argv[1], "place")) { FMap M; Generate(M, atoi(Argv[2]), atoi(Argv[3])); const FPt P = FindPlace(M); printf("%.0f %.0f %.0f %.0f %.0f\n", P.X, P.Y, M.Stairs.X, M.Stairs.Y, M.Rad); return 0; }
	const int Count = Argc > 1 ? atoi(Argv[1]) : 200, First = Argc > 2 ? atoi(Argv[2]) : 0;
	int NoRoom = 0, Cut = 0, Far = 0, Blocked = 0; double Sum = 0; float Worst = 0;
	for (int s = First; s < First + Count; ++s) for (int f = 1; f <= Floors; ++f)
	{
		FMap M; Generate(M, s, f);
		const FPt P = FindPlace(M);
		if (!Fits(M, P)) { ++NoRoom; printf("pas de place : graine %d, etage %d\n", s, f); continue; }
		const float D = std::hypot(P.X - M.Stairs.X, P.Y - M.Stairs.Y);
		Sum += D; Worst = std::max(Worst, D); Far += D > 1400.f;
		const std::set<int> Was = Flood(M, 40.f); const size_t Before = Was.size();
		const FPt K = MerchantAt(); M.Posts.push_back({ P.X + K.X, P.Y + K.Y, MerchantR, 200.f });
		for (int i = 0; i < Stands; ++i) M.Posts.push_back({ P.X + StandAt(i).X, P.Y + StandAt(i).Y, StandR, 60.f });
		const std::set<int> After = Flood(M, 40.f);
		// une centaine de demi-cases disparaissent sous le magasin ; au-delà, il aurait coupé un passage
		if (Before - After.size() > 160) { ++Cut; printf("passage coupe : graine %d, etage %d (%zu cases)\n", s, f, Before - After.size()); }
		const float St = Half / N;
		auto At = [&](FPt Q) { return int((Q.X + Half) / St) * N * 2 + int((Q.Y + Half) / St); };
		auto Ok = [&](FPt Q) { return After.count(At(Q)) > 0; }; auto Had = [&](FPt Q) { return Was.count(At(Q)) > 0; };
		for (int i = 0; i < Stands; ++i) if (!Ok({ P.X + StandAt(i).X - 105.f, P.Y + StandAt(i).Y })) { ++Blocked; printf("socle hors d'atteinte : graine %d, etage %d\n", s, f); break; }
		for (FPt Q : { M.Loot, M.Chest }) if (Had(Q) && !Ok(Q)) { ++Blocked; printf("butin hors d'atteinte : graine %d, etage %d\n", s, f); }
	}
	const int T = Count * Floors;
	printf("%d etages : sans place %d, passage coupe %d, inaccessible %d ; distance a l'escalier %.1f m en moyenne, %.1f m au pire, %d a plus de 14 m\n", T, NoRoom, Cut, Blocked, Sum / std::max(1, T - NoRoom) / 100, Worst / 100, Far);

	// ----- Stock et bourse : un héros qui achète dès qu'il peut, dans la relique la plus chère qu'il peut s'offrir -----
	const std::vector<int> Prices = { 80, 80, 80, 80, 80, 80, 80, 120, 120, 120, 120, 120, 170, 170, 80 }; // même répartition que ArcRelics.cpp
	const float Fewer[] = { 0.7f, 0.75f, 0.85f, 1.f, 1.f }; // vagues allégées en bas de la tour
	for (float K : { 1.f, 0.f })
	{
		double Bought[Floors] = {}, Left[Floors] = {}, Earned[Floors] = {}; int Again = 0, None = 0;
		for (int s = 0; s < 2000; ++s)
		{
			std::vector<bool> Own(Prices.size(), false); Own.back() = true; // seul : pas de relique de groupe
			int Gold = 0; std::vector<int> Old;
			for (int f = 1; f <= Floors; ++f)
			{
				int G = CoinBoss + (s % 2 ? CoinChest : 0);
				for (int r = 1; r <= 3; ++r) { const int R = (f - 1) * 4 + r, C = int(std::min(8 + R * 4, 44) * (K > 0 ? Fewer[f - 1] : 1.f)); G += CoinRound + C * CoinKill + (r == 3 || R >= 7 ? CoinBig : 0); }
				Gold += G; Earned[f - 1] += G;
				std::vector<int> St = PickStock(Prices, Own, s, f);
				for (int I : St) Again += std::count(Old.begin(), Old.end(), I);
				Old = St; int N = 0;
				for (int k = int(St.size()) - 1; k >= 0; --k) if (Prices[St[k]] <= Gold) { Gold -= Prices[St[k]]; Own[St[k]] = true; ++N; }
				Bought[f - 1] += N; Left[f - 1] += Gold; None += N == 0;
			}
		}
		printf("%s\n", K > 0 ? "vagues allegees :" : "vagues d'avant :");
		double Tot = 0;
		for (int f = 0; f < Floors; ++f) { Tot += Bought[f] / 2000; printf("  etage %d : %.0f pieces gagnees, %.1f reliques achetees, %.0f en reste\n", f + 1, Earned[f] / 2000, Bought[f] / 2000, Left[f] / 2000); }
		printf("  %.1f reliques en une tour ; %d visites sans achat, %d reliques revues d'un etage a l'autre\n", Tot, None, Again);
	}
	return NoRoom || Cut || Blocked;
}
