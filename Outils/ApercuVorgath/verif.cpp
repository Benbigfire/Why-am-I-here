// Joue Vorgath au sol contre des joueurs simulés, dans de vraies salles du sommet, sans Unreal.
//   ./verif [salles]     attaques reçues selon la façon de jouer, avant et maintenant ; déplacement ; blocages
#include "joueurs.h"
#include <cstdio>
#include <cstdlib>
#include <thread>
#include <vector>
static thread_local unsigned Rng = 1;
static unsigned Next() { Rng = Rng * 1664525u + 1013904223u; return Rng >> 8; }
static float Rnd() { return float(Next()) / 16777216.f; }

enum EPlay { Coin, Distance, Contact, NbPlay };
static const char* Names[] = { "reste dans son coin", "tire de loin, esquive", "au contact, esquive" };

struct FScore { int Thrown = 0, Struck = 0, Breath = 0, BreathHit = 0; float Time = 0, Walk = 0, Near = 0, Rest = 0, Stuck = 0, Worst = 0; int Moves[7] = {}; };

static void Play(const FMap& M, EPlay How, bool bOld, FScore& S, unsigned Seed)
{
	Rng = Seed * 2654435761u + 1u;
	const FRect R = M.Box[BossRoom];
	auto Pick = [&](float Rr) { FPt P; do P = { R.X0 + (R.X1 - R.X0) * Rnd(), R.Y0 + (R.Y1 - R.Y0) * Rnd() }; while (!M.Free(P.X, P.Y, Rr)); return P; };
	FPt Hero = How == Coin ? M.Safe({ Seed & 1 ? R.X0 + 60 : R.X1 - 60, Seed & 2 ? R.Y0 + 60 : R.Y1 - 60 }, 60.f) : Pick(HeroR);
	FPt Here = M.Safe({ Hero.X + Rnd() * 1200 - 600, Hero.Y + Rnd() * 1200 - 600 }, 230.f);
	float Yaw = Rnd() * 360, OldCd = 2; int OldIndex = int(Next() % 3);
	FBrain Brain; Brain.Land(Seed); FThreat Th; float React = 0, Still = 0, StuckT = 0; FPt From = Here;
	for (float T = 0; T < (bOld ? 14.f : GroundTime); T += Dt)
	{
		S.Time += Dt;
		EMove Start = EMove::Rien;
		if (bOld)
		{
			// l'ancien combat : planté là où il s'est posé, morsure, queue, souffle en ligne
			Yaw += Turn(Yaw, std::atan2(Hero.Y - Here.Y, Hero.X - Here.X) / Rad) * std::min(1.f, 2 * Dt);
			if ((OldCd -= Dt) <= 0) { OldCd = 2.8f; const int W = OldIndex++ % 3; Start = W == 0 ? EMove::Morsure : W == 1 ? EMove::Queue : EMove::BalaieD; }
		}
		else
		{
			const FOrder O = Brain.Step(Dt, Here, Yaw, Hero, { Hero }, 1.f, 1.f, M);
			Yaw = O.Yaw; Start = O.Start;
			const FPt Q{ Here.X + O.Dir.X * O.Speed * Dt, Here.Y + O.Dir.Y * O.Speed * Dt };
			const FPt Tries[] = { Q, { Q.X, Here.Y }, { Here.X, Q.Y } }; // il glisse le long des obstacles
			for (const FPt& X : Tries) if (M.Free(X.X, X.Y, Body - 12.f)) { S.Walk += Gap(X, Here); Here = X; break; }
			if (O.Speed > 100) { StuckT += Dt; if (Gap(From, Here) > 60) { From = Here; StuckT = 0; } S.Worst = std::max(S.Worst, StuckT); } else { From = Here; StuckT = 0; }
		}
		if (Gap(Here, Hero) < 760) S.Near += Dt;
		if (Start != EMove::Rien)
		{
			Th = { Start, GroundBreath(Here, Yaw, Start, 0), Here, Yaw, 0, false, bOld }; React = 0.35f + 0.15f * Rnd();
			++S.Thrown; ++S.Moves[int(Start)]; if (IsBreath(Start)) ++S.Breath;
		}
		if (Th.M != EMove::Rien)
		{
			const float A = Th.T, B = Th.T += Dt, W = WarnOf(Th.M); bool bHit = false;
			if (Th.bOld && IsBreath(Th.M)) { if (A < 1 && B >= 1) { const float C = std::cos(Th.Yaw * Rad), Sn = std::sin(Th.Yaw * Rad), X = (Hero.X - Th.At.X) * C + (Hero.Y - Th.At.Y) * Sn, Y = (Hero.Y - Th.At.Y) * C - (Hero.X - Th.At.X) * Sn; bHit = X > 0 && X < 1660 && std::fabs(Y) < 230; } }
			else if (IsBreath(Th.M)) bHit = !Th.bHit && B > W && Th.B.Touches(std::max(0.f, A - W), B - W, Hero, HeroR);
			else bHit = A < W && B >= W && Reaches(Th.M, Th.At, Th.Yaw, Hero, HeroR);
			if (bHit) { Th.bHit = true; ++S.Struck; if (IsBreath(Th.M)) ++S.BreathHit; }
			if (B > W + (IsBreath(Th.M) ? ArcMAnim::BreathTime : 0)) Th.M = EMove::Rien;
		}
		if (How == Coin) continue;
		// le joueur : il voit l'annonce, met un temps à réagir, puis prend la meilleure sortie
		FPt Go{ 0, 0 };
		if (Th.M != EMove::Rien && (React -= Dt) <= 0)
		{
			const int Dir = Escape(M, Th, Hero, Rnd);
			if (Dir >= 0) Go = { std::cos(Dir * 22.5f * Rad), std::sin(Dir * 22.5f * Rad) };
		}
		else if ((Still -= Dt) < 0)
		{
			const float D = Gap(Here, Hero), Want = How == Contact ? 330.f : 900.f, K = (D - Want) / std::max(1.f, D);
			if (std::fabs(D - Want) > 60) { const float Sg = K > 0 ? 1.f : -1.f; Go = { (Here.X - Hero.X) / D * Sg, (Here.Y - Hero.Y) / D * Sg }; }
		}
		Hero = Run(M, Hero, Go, HeroSpeed);
	}
}

int main(int Argc, char** Argv)
{
	const int Count = Argc > 1 ? atoi(Argv[1]) : 60;
	int Bad = 0;
	FScore Scores[2][NbPlay];
	std::vector<std::thread> Runs;
	for (int Old = 0; Old < 2; ++Old) for (int H = 0; H < NbPlay; ++H) Runs.emplace_back([&Scores, Count, Old, H]
	{
		FScore& S = Scores[Old][H];
		for (int k = 0; k < Count; ++k) { FMap M; Generate(M, 100 + k, 5); M.Only = BossRoom; for (int j = 0; j < 4; ++j) Play(M, EPlay(H), Old, S, k * 4 + j); }
	});
	for (std::thread& R : Runs) R.join();
	for (int Old = 1; Old >= 0; --Old) for (int H = 0; H < NbPlay; ++H)
	{
		const FScore& S = Scores[Old][H];
		printf("%s  %-22s : %4.1f coups lancés par minute, %4.1f reçus (%3.0f %%) ; souffles reçus %3.0f %% ; %4.1f m par minute ; à portée %3.0f %% du temps", Old ? "avant     " : "maintenant", Names[H],
			S.Thrown * 60 / S.Time, S.Struck * 60 / S.Time, 100.f * S.Struck / std::max(1, S.Thrown), 100.f * S.BreathHit / std::max(1, S.Breath), S.Walk * .6f / S.Time, 100 * S.Near / S.Time);
		if (!Old) { printf(" ; coincé au pire %.1f s ; morsure %d, griffes %d, queue %d, souffle %d", S.Worst, S.Moves[1], S.Moves[2] + S.Moves[3], S.Moves[4], S.Breath); Bad += S.Worst > 2.f; }
		printf("\n");
	}
	// le jet ne touche que là où il passe, et couvre bien toute la zone annoncée
	const FBreath B = GroundBreath({ 0, 0 }, 0, EMove::BalaieD, 0);
	int Miss = 0, Out = 0, Early = 0;
	for (float A = -80; A <= 80; A += 2) for (float D = 200; D < 1500; D += 50)
	{
		const FPt P{ std::cos(A * Rad) * D, std::sin(A * Rad) * D }; float When = -1;
		for (float T = 0; T < B.Sweep(); T += Dt) if (B.Touches(T, T + Dt, P, 0.f)) { When = T; break; }
		const bool bIn = std::fabs(A) < BreathAngle / 2 && D < BreathRange;
		if (bIn && When < 0) ++Miss;
		if (std::fabs(A) > BreathAngle / 2 + 2 && D > 600 && When >= 0) ++Out;
		if (bIn && A > 20 && When >= 0 && When < 0.5f) ++Early;
	}
	printf("jet : %d points de la zone oubliés, %d touchés dehors, %d touchés avant son passage\n", Miss, Out, Early);
	return Bad || Miss || Out || Early;
}
