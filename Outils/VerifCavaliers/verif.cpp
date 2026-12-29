// Vérifie sans Unreal que deux chevaux ne passent jamais au même endroit, et que le saut à bord est continu (ArcRideCore.h).
// g++ -std=c++20 -O2 -Wall -Wextra -I../../Source/Arcanes verif.cpp -o /tmp/cav && /tmp/cav
#include "ArcRideCore.h"
#include <cstdio>
#include <random>
using namespace ArcRide;
static int Bad = 0;
static void Ok(bool B, const char* What) { if (!B) ++Bad; std::printf("%s  %s\n", B ? "ok   " : "RATÉ ", What); }

struct FRunner { float Along; int Side; bool bCart; float Start; float Gone, Go; }; // Gone : l'heure où il a sauté à bord ; Go : celle où son cheval libre s'en va, -1 pas encore
struct FBox { float A0, A1, O0, O1; int Side; int Who; };

int main()
{
	std::mt19937 Rng(7);
	auto R = [&](float A, float B) { return std::uniform_real_distribution<float>(A, B)(Rng); };
	int Clash = 0, Placed = 0, Refused = 0, Moved = 0;
	float Near = 1e9f, Widest = 0.f, Inner = 1e9f, Wait = 0.f, Longest = 0.f;
	for (int Game = 0; Game < 400; ++Game)
	{
		std::vector<FRunner> All;
		float Next = 0.f;
		for (float T = 0.f; T < 60.f; T += 1.f / 30.f)
		{
			if (T >= Next) // bien plus souvent que dans le jeu
			{
				Next = T + R(0.2f, 3.f);
				const bool bCart = R(0, 1) < 0.25f;
				std::vector<FOther> Now;
				for (const FRunner& O : All) if (O.Go < 0.f || T < O.Go + (O.bCart ? PairGap : 0.f) + Vacated) Now.push_back({ O.Along, O.Side, O.bCart ? Cart : Horse, T - O.Start });
				const float Want = R(-2000, 2000);
				const FPlace P = Find(Want, R(0, 1) < 0.5f ? 1 : -1, bCart ? Cart : Horse, Now, -2600, 2600);
				if (!P.bFound) { ++Refused; continue; }
				++Placed; if (std::fabs(P.Along - Want) > 1.f) ++Moved;
				Wait = std::max(Wait, -P.Age);
				const float Start = T - P.Age;
				All.push_back({ P.Along, P.Side, bCart, Start, Start + CatchUp + (R(0, 1) < 0.4f ? R(-1.f, 6.f) : bCart ? R(8, 14) : R(7, 10)), -1.f }); // tué en route, ou au bout de sa chevauchée
			}
			for (int I = 0; I < int(All.size()); ++I) if (FRunner& O = All[I]; O.Go < 0.f && T >= O.Gone)
			{
				std::vector<FGone> Last;
				for (const FRunner& P : All) if (P.Side == O.Side && P.Go >= 0.f) Last.push_back({ P.Along + (P.bCart ? HorseAhead : 0.f), P.Go + (P.bCart ? PairGap : 0.f) });
				O.Go = float(LeaveAt(T, O.Start, O.Along + (O.bCart ? HorseAhead : 0.f), Last));
				Longest = std::max(Longest, O.Go - T);
			}
			std::vector<FBox> B;
			for (int I = 0; I < int(All.size()); ++I)
			{
				const FRunner& O = All[I];
				const FBody& Body = O.bCart ? Cart : Horse;
				if (O.Go < 0.f || (T < O.Go && !O.bCart))
				{
					const FSpot S = At(T - O.Start, Body);
					if (S.Along < -9000.f) continue;
					B.push_back({ O.Along + S.Along - Body.Rear, O.Along + S.Along + Body.Front, S.Out - Body.Side, S.Out + Body.Side, O.Side, I });
				}
				else for (int H = 0; H < (O.bCart ? 2 : 1); ++H)
				{
					const float From = O.bCart ? (H ? HorseSide : -HorseSide) : 0.f, Ahead = O.bCart ? HorseAhead : 0.f, A = T - O.Go - (H ? PairGap : 0.f);
					if (A > LeaveTime) continue;
					const FSpot G = At(T - O.Start, Body), S = Leaves(std::max(0.f, A), From);
					const float C = O.Along + G.Along + Ahead + S.Along;
					B.push_back({ C - Horse.Rear, C + Horse.Front, S.Out - Horse.Side, S.Out + Horse.Side, O.Side, I });
				}
			}
			for (size_t I = 0; I < B.size(); ++I)
			{
				Widest = std::max(Widest, B[I].O1); Inner = std::min(Inner, B[I].O0);
				for (size_t J = I + 1; J < B.size(); ++J)
				{
					if (B[I].Side != B[J].Side || B[I].Who == B[J].Who) continue;
					const float GA = std::max(B[I].A0 - B[J].A1, B[J].A0 - B[I].A1), GO = std::max(B[I].O0 - B[J].O1, B[J].O0 - B[I].O1);
					const float G = std::max(GA, GO);
					Near = std::min(Near, G);
					if (G < 0.f) { if (++Clash <= 5) std::printf("       partie %d, %.2f s : %d (%.0f, %.0f) et %d (%.0f, %.0f) se touchent de %.0f cm\n", Game, T, B[I].Who, B[I].A0, B[I].O0, B[J].Who, B[J].A0, B[J].O0, -G); }
				}
			}
		}
	}
	std::printf("       %d placés, %d déplacés pour laisser la place, %d refusés ; au plus près %.0f cm ; de %.0f à %.0f cm de l'axe ; attente au plus %.1f s pour arriver, %.1f s pour partir\n", Placed, Moved, Refused, Near, Inner, Widest, Wait, Longest);
	Ok(Clash == 0, "jamais deux chevaux au même endroit, pendant 400 minutes d'attaque");
	Ok(Inner > -310.f, "la file intérieure ne touche pas les wagons");
	for (bool bHigh : { false, true })
	{
		float Jump = 0.f; FLeap W = LeapAt(0.f, bHigh);
		for (float T = 0.f; T < Board(bHigh).End(); T += 1.f / 60.f)
		{
			const FLeap L = LeapAt(T, bHigh);
			Jump = std::max({ Jump, std::fabs(L.Reach - W.Reach), std::fabs(L.Lob - W.Lob) / 200.f, std::fabs(L.Up - W.Up), std::fabs(L.In - W.In) });
			W = L;
		}
		const FLeap E = LeapAt(Board(bHigh).End(), bHigh);
		Ok(Jump < 0.12f && E.Reach == 1.f && E.Up == 1.f && E.In == 1.f && std::fabs(E.Lob) < 0.01f, bHigh ? "agrippage : sans à-coup, et il finit à bord" : "saut de justesse : sans à-coup, et il finit à bord");
	}
	std::printf(Bad ? "%d raté(s)\n" : "Tout est bon.\n", Bad);
	return Bad;
}
