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
	int NoRoom = 0, Cut = 0, Far = 0, Blocked = 0, Slope = 0; double Sum = 0; float Worst = 0;
	for (int s = First; s < First + Count; ++s) for (int f = 1; f <= Floors; ++f)
	{
		FMap M; Generate(M, s, f);
		const FPt P = FindPlace(M);
		if (!Fits(M, P)) { ++NoRoom; printf("pas de place : graine %d, etage %d\n", s, f); continue; }
		// tout l'étal sur le même sol, celui de la salle du boss
		bool bLevel = M.FloorAt(P.X, P.Y) == M.RoomZ(BossRoom) && M.FloorAt(P.X + MerchantAt().X, P.Y) == M.RoomZ(BossRoom);
		for (int i = 0; i < Stands; ++i) for (float Dx : { 0.f, -110.f }) bLevel &= M.FloorAt(P.X + StandAt(i).X + Dx, P.Y + StandAt(i).Y) == M.RoomZ(BossRoom);
		if (!bLevel) { ++Slope; printf("sol pas plat : graine %d, etage %d\n", s, f); }
		const float D = std::hypot(P.X - M.Gates[BossRoom].P.X, P.Y - M.Gates[BossRoom].P.Y);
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
		for (FPt Q : { M.Loot, M.Chest, M.Hero, M.Enter[BossRoom], M.Boss }) if (Had(Q) && !Ok(Q)) { ++Blocked; printf("passage hors d'atteinte : graine %d, etage %d\n", s, f); }
	}
	const int T = Count * Floors;
	printf("%d etages : sans place %d, passage coupe %d, inaccessible %d, sol pas plat %d ; distance a la sortie %.1f m en moyenne, %.1f m au pire, %d a plus de 14 m\n", T, NoRoom, Cut, Blocked, Slope, Sum / std::max(1, T - NoRoom) / 100, Worst / 100, Far);

	// ----- Stock et bourse : un héros qui achète tout ce qu'il peut, en commençant par la plus chère ou par la moins chère -----
	// ./verif 1 0 petit moyen grand tirelire : essayer d'autres prix que ceux du jeu
	const int Small = Argc > 6 ? atoi(Argv[3]) : PriceSmall, Mid = Argc > 6 ? atoi(Argv[4]) : PriceMid, Big = Argc > 6 ? atoi(Argv[5]) : PriceBig, Bank = Argc > 6 ? atoi(Argv[6]) : PriceBank;
	const std::vector<int> Prices = { Small, Small, Small, Small, Small, Small, Bank, Small, Mid, Mid, Mid, Mid, Mid, Big, Big }; // même ordre que ArcRelics.cpp
	const int Coins = Fights * CoinRound + CoinBoss; // par étage, sans le coffre ; les monstres ne rapportent rien (CoinKill)
	static_assert(CoinKill == 0 && CoinBig == 0, "compter aussi les ennemis de chaque étage");
	for (int Four = 0; Four < 2; ++Four) for (int Cheap = 0; Cheap < 2; ++Cheap)
	{
		double Bought[Floors] = {}, Left[Floors] = {}; int None[Floors] = {}, Most = 0, Least = 99;
		for (int s = 0; s < 2000; ++s)
		{
			std::vector<bool> Own(Prices.size(), false);
			float Gold = 0; int All = 0;
			for (int f = 1; f <= Floors; ++f)
			{
				Gold += (Coins + (s % 2 ? CoinChest : 0)) * (Own[6] ? 1.15f : 1.f);
				std::vector<bool> Skip = Own;
				if (!Four) Skip[7] = true;    // ficelle : à plusieurs seulement
				if (f >= BankFloors) Skip[6] = true;
				std::vector<int> St = PickStock(Prices, Skip, unsigned(s), f, Small);
				if (Cheap) std::reverse(St.begin(), St.end());
				int N = 0;
				for (int k = int(St.size()) - 1; k >= 0; --k) if (Prices[St[k]] <= Gold) { Gold -= Prices[St[k]]; Own[St[k]] = true; ++N; }
				Bought[f - 1] += N; Left[f - 1] += Gold; None[f - 1] += N == 0; All += N;
			}
			Most = std::max(Most, All); Least = std::min(Least, All);
		}
		double Tot = 0;
		printf("%s, %s d'abord :", Four ? "a quatre" : "seul", Cheap ? "la moins chere" : "la plus chere");
		for (int f = 0; f < Floors; ++f) { Tot += Bought[f] / 2000; printf("  etage %d %.1f (%d %% sans achat)", f + 1, Bought[f] / 2000, None[f] / 20); }
		printf("\n  %.1f reliques par tour, de %d a %d ; %.0f pieces en reste\n", Tot, Least, Most, Left[Floors - 1] / 2000);
	}
	return NoRoom || Cut || Blocked || Slope;
}
