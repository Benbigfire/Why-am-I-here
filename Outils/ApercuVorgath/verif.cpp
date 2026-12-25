// Joue Vorgath au sol contre des joueurs simulés, dans de vraies salles du sommet, sans Unreal.
//   ./verif [salles]     attaques reçues selon la façon de jouer, avant et maintenant ; déplacement ; blocages
#include "ArcBossFrame.h"
#include "joueurs.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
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
			Th = { Start, GroundBreath(M, Here, Yaw, Start, 0), Here, Yaw, 0, false, bOld }; React = 0.35f + 0.15f * Rnd();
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
	std::vector<std::unique_ptr<FMap>> Maps;
	for (int k = 0; k < Count; ++k) { Maps.push_back(std::make_unique<FMap>()); Generate(*Maps.back(), 100 + k, 5); }

	// Souffles tirés au hasard dans toutes les salles : rien ne sort de la salle, rien ne touche hors de l'annonce ni avant le jet.
	int Shots = 0, Miss = 0, Out = 0, Early = 0, Leak = 0, Fires = 0; float Least = 1e9f;
	auto Inside = [](const FMap& M, FPt P, float Over) { return M.RoomAt(P.X, P.Y) == BossRoom && M.WallGap(P.X, P.Y) > -Over; };
	for (const auto& MP : Maps)
	{
		const FMap& M = *MP; const FRect R = M.Box[BossRoom]; Rng = 77;
		auto Pick = [&](float Rr) { FPt P; do P = { R.X0 + (R.X1 - R.X0) * Rnd(), R.Y0 + (R.Y1 - R.Y0) * Rnd() }; while (!M.Free(P.X, P.Y, Rr)); return P; };
		for (int k = 0; k < 40; ++k)
		{
			const bool bSky = k % 2; const FPt Hero = Pick(HeroR), Here = bSky ? FPt{ Hero.X + 1800 * Rnd() - 900, Hero.Y + 1800 * Rnd() - 900 } : Pick(Body);
			const FBreath B = bSky ? SkyBreath(M, Here, Rnd() * 360, Hero, 0) : GroundBreath(M, Here, Rnd() * 360, k % 4 ? EMove::BalaieD : EMove::BalaieG, 0);
			++Shots; if (bSky) Least = std::min(Least, Gap(B.A, B.B));
			std::vector<FMark> Mk; Marks(B, Mk);
			for (const FMark& X : Mk) if (!X.bChevron) for (float L : { 0.f, 0.5f, 1.f }) Leak += !Inside(M, { X.X + std::cos(X.Yaw * Rad) * X.Long * L, X.Y + std::sin(X.Yaw * Rad) * X.Long * L }, 25.f);
			std::vector<FEmber> Em; Embers(B, M, Em); for (const FEmber& E : Em) Fires += M.WallGap(E.P.X, E.P.Y) < E.R - 1 || !Inside(M, E.P, 0);
			const float Long = Gap(B.A, B.B), Ux = bSky ? (B.B.X - B.A.X) / Long : 0, Uy = bSky ? (B.B.Y - B.A.Y) / Long : 0;
			for (float X = R.X0 - 500; X < R.X1 + 500; X += 70) for (float Y = R.Y0 - 500; Y < R.Y1 + 500; Y += 70)
			{
				const FPt P{ X, Y }; float When = -1;
				for (float T = 0; T < B.Sweep(); T += Dt) if (B.Touches(T, T + Dt, P, 0.f)) { When = T; break; }
				const bool bRoom = Inside(M, P, 0);
				Leak += When >= 0 && !Inside(M, P, 25.f);
				if (!bRoom) continue;
				bool bIn, bOut;
				if (bSky)
				{
					const float A = (X - B.A.X) * Ux + (Y - B.A.Y) * Uy, K = A / Long, S = (Y - B.A.Y) * Ux - (X - B.A.X) * Uy;
					bIn = A > 10 && A < Long - 10 && std::fabs(S) < B.SideAt(K, S) - 10; bOut = A < -5 || A > Long + 5 || std::fabs(S) > SkyWidth / 2 + 5;
					const FPt E = B.End(When); if (When >= 0 && (E.X - B.A.X) * Ux + (E.Y - B.A.Y) * Uy < A - SkyWidth / 2 - 60) ++Early;
				}
				else
				{
					const float D = Gap(P, Here), Off = Turn(B.Yaw, std::atan2(Y - Here.Y, X - Here.X) / Rad);
					bIn = D > BreathNear + 50 && std::fabs(Off) < BreathAngle / 2 - 0.5f && D < B.ReachAt(B.Yaw + Off) - 40; bOut = D > 600 && std::fabs(Off) > BreathAngle / 2 + 3.5f;
					const FPt E = B.End(When + Dt), F{ E.X - Here.X, E.Y - Here.Y }; const float L = std::hypot(F.X, F.Y);
					if (When >= 0 && std::fabs(F.X * (Y - Here.Y) - F.Y * (X - Here.X)) / L > 265) ++Early; // JetFar + 70
				}
				Miss += bIn && When < 0; Out += bOut && When >= 0;
			}
		}
	}
	printf("jet : %d souffles ; %d points de la zone oubliés, %d touchés dehors, %d touchés avant son passage ; %d fuites dans une autre salle, %d feux au sol trop près d'un mur ; bande du ciel la plus courte %.0f\n", Shots, Miss, Out, Early, Leak, Fires, Least);
	Bad += Miss || Out || Early || Leak || Fires;

	// Coups au contact : l'annonce reste dans la salle et montre bien tout ce que le coup touche.
	int Hits = 0, Past = 0, Hole = 0, Walls = 0;
	for (const auto& MP : Maps)
	{
		const FMap& M = *MP; const FRect R = M.Box[BossRoom]; Rng = 31;
		for (int k = 0; k < 60; ++k)
		{
			FPt Here; do Here = { R.X0 + (R.X1 - R.X0) * Rnd(), R.Y0 + (R.Y1 - R.Y0) * Rnd() }; while (!M.Free(Here.X, Here.Y, Body));
			const EMove Mv = k % 4 == 0 ? EMove::Morsure : k % 4 == 1 ? EMove::GriffeG : k % 4 == 2 ? EMove::GriffeD : EMove::Queue; const float Yaw = Rnd() * 360;
			std::vector<FMark> Mk; Walls += StrikeMarks(M, Mv, Here, Yaw, Mk); ++Hits;
			for (const FMark& X : Mk) for (float L : { 0.f, 0.5f, 1.f }) { const float S = X.bChevron ? 0 : L; Past += !Inside(M, { X.X + std::cos(X.Yaw * Rad) * X.Long * S, X.Y + std::sin(X.Yaw * Rad) * X.Long * S }, 25.f); }
			for (float X = Here.X - 750; X < Here.X + 750; X += 50) for (float Y = Here.Y - 750; Y < Here.Y + 750; Y += 50)
			{
				if (!Reaches(Mv, Here, Yaw, { X, Y }, -60.f) || !M.LineFree(Here, { X, Y }, 20.f) || !Inside(M, { X, Y }, -20.f) || Gap(Here, { X, Y }) < 60) continue;
				// dans le contour : sur son rayon, un bord passe plus loin que lui
				const float Way = std::atan2(Y - Here.Y, X - Here.X), D = Gap(Here, { X, Y }); bool bOut = false;
				for (const FMark& K : Mk)
				{
					if (K.bChevron || K.bDark) continue;
					const float Ux = std::cos(Way), Uy = std::sin(Way), Vx = std::cos(K.Yaw * Rad), Vy = std::sin(K.Yaw * Rad), Det = Ux * Vy - Uy * Vx;
					if (std::fabs(Det) < 1e-3f) continue;
					const float Px = K.X - Here.X, Py = K.Y - Here.Y, T = (Px * Vy - Py * Vx) / Det, L = (Px * Uy - Py * Ux) / Det;
					bOut |= T > D - 15 && L > -3 && L < K.Long + 3;
				}
				Hole += !bOut;
			}
		}
	}
	printf("coups au contact : %d annonces, dont %d coupées par un mur ; %d morceaux dans une autre salle, %d points touchés hors de l'annonce\n", Hits, Walls, Past, Hole);
	Bad += Past || Hole;

	// Il ne reste jamais planté : héros immobile n'importe où, dragon posé n'importe où, tout le temps d'un passage au sol.
	int Tries = 0; float Idle = 0;
	for (const auto& MP : Maps)
	{
		FMap& M = *MP; const FRect R = M.Box[BossRoom]; Rng = 13;
		auto Pick = [&](float Rr) { FPt P; do P = { R.X0 + (R.X1 - R.X0) * Rnd(), R.Y0 + (R.Y1 - R.Y0) * Rnd() }; while (!M.Free(P.X, P.Y, Rr)); return P; };
		for (int k = 0; k < 60; ++k, ++Tries)
		{
			const FPt Hero = Pick(HeroR); FPt Here = Landing(M, Pick(HeroR)); float Yaw = Rnd() * 360, Still = 0; FBrain Brain; Brain.Land(Next());
			for (float T = 0; T < GroundTime; T += Dt)
			{
				const bool bBusy = Brain.IsBusy(); const FPt Was = Here; const float Old = Yaw;
				const FOrder O = Brain.Step(Dt, Here, Yaw, Hero, { Hero }, 1.f, 1.f, M); Yaw = O.Yaw;
				const FPt Q{ Here.X + O.Dir.X * O.Speed * Dt, Here.Y + O.Dir.Y * O.Speed * Dt };
				for (const FPt& X : { Q, FPt{ Q.X, Here.Y }, FPt{ Here.X, Q.Y } }) if (M.Free(X.X, X.Y, Body - 12.f)) { Here = X; break; }
				Still = bBusy || O.Start != EMove::Rien || Gap(Was, Here) > 20 * Dt || std::fabs(Turn(Old, Yaw)) > 8 * Dt ? 0 : Still + Dt;
				Idle = std::max(Idle, Still);
			}
		}
	}
	printf("immobile sans raison : %.1f s au pire, sur %d passages au sol\n", Idle, Tries);
	Bad += Idle > 3.f;

	// Boules de feu contre un mur : jusqu'où elles montent.
	float Top = 0;
	for (const auto& MP : Maps)
	{
		const FMap& M = *MP; const FRect R = M.Box[BossRoom]; Rng = 9; std::vector<FPuff> Pf;
		for (int k = 0; k < 20; ++k)
		{
			FPt Here; do Here = { R.X0 + (R.X1 - R.X0) * Rnd(), R.Y0 + (R.Y1 - R.Y0) * Rnd() }; while (!M.Free(Here.X, Here.Y, Body));
			const FBreath B = GroundBreath(M, Here, Rnd() * 360, EMove::BalaieD, 0);
			for (float T = 0; T < B.Sweep() + JetFly + JetFade; T += 0.05f)
			{
				const FPt E = B.End(T); const float L = Gap(E, Here); if (L < 560) continue;
				Jet(B, T, Here.X + (E.X - Here.X) / L * 440, Here.Y + (E.Y - Here.Y) / L * 440, 330, Pf);
				for (const FPuff& P : Pf) if (P.Kind != EPuff::Fumee && !IsAlong(P.Kind) && M.WallGap(P.X, P.Y) < P.Size * 51) Top = std::max(Top, P.Z + P.Size * 51);
			}
		}
	}
	printf("boules de feu contre un mur : au plus %.0f cm de haut\n", Top);

	// La caméra se lève et redescend sans à-coup : vitesse d'une image à l'autre, pour 10 m d'écart, avec l'adoucissement d'ArcRoomView.
	for (int Eased = 0; Eased < 2; ++Eased)
	{
		ArcBossFrame::FLift Lift; float Cam = 0, Old = 0, Jerk[2] = {}, Fast = 0; const float H = 1.f / 60;
		for (int i = 0; i < 900; ++i)
		{
			const bool bUp = i > 60 && i < 460; Lift.Step(bUp, H);
			const float Was = Cam; Cam += ((Eased ? Lift.Way : float(bUp)) * 1000 - Cam) * std::min(1.f, H * 3.5f);
			const float V = (Cam - Was) / H; Jerk[i >= 460] = std::max(Jerk[i >= 460], std::fabs(V - Old)); Fast = std::max(Fast, std::fabs(V)); Old = V;
		}
		printf("caméra %s : à-coup au plus de %.0f cm/s en une image quand il se pose, %.0f quand il s'envole ; au plus vite %.0f cm/s\n", Eased ? "maintenant" : "avant     ", Jerk[0], Jerk[1], Fast);
		if (Eased) Bad += Jerk[0] > 150 || Jerk[1] > 100;
	}

	// La tête de Vorgath à l'image, et aucun héros perdu ni derrière sa barre de vie, où qu'ils soient dans la salle.
	for (float Aspect : { 16.f / 9.f, 1.6f })
	{
		using namespace ArcCouchFrame;
		int Hid[2] = {}, Lost = 0, All = 0; float Back = 1, Mean = 0;
		for (const auto& MP : Maps)
		{
			const FMap& M = *MP; const FRect R = M.Box[BossRoom]; const float Z = FMap::RoomZ(BossRoom); Rng = 5;
			std::vector<FPoint> Pts; for (const FPt& P : M.Outline(BossRoom)) { Pts.push_back({ P.X, P.Y, Z }); if (P.X > R.X1 - 1) Pts.push_back({ P.X, P.Y, Z + WallShown }); }
			const FFrame Whole = Fit(Pts.data(), int(Pts.size()), Aspect);
			auto Pick = [&](float Rr) { FPt P; do P = { R.X0 + (R.X1 - R.X0) * Rnd(), R.Y0 + (R.Y1 - R.Y0) * Rnd() }; while (!M.Free(P.X, P.Y, Rr)); return P; };
			for (int k = 0; k < 400; ++k)
			{
				const FPt D = Pick(Body); const float Yaw = Rnd() * 360; FPoint H[4]; const int N = 1 + k % 4;
				for (int i = 0; i < N; ++i) { const FPt P = Pick(HeroR); H[i] = { P.X, P.Y, Z }; }
				const FPoint Head{ D.X + std::cos(Yaw * ::Rad) * HeadAhead, D.Y + std::sin(Yaw * ::Rad) * HeadAhead, Z + HeadTop };
				const FFrame F0 = Near(Whole, H, N, Aspect), F1 = ArcBossFrame::ShowHead(ArcBossFrame::OverBar(F0, H, N, Aspect, ArcBossFrame::Band(Aspect).Feet), Head, H, N, Aspect, ArcBossFrame::Band(Aspect)); float X, Y; ++All;
				ToScreen(Head, F0, Aspect, X, Y); Hid[0] += Y > 1;
				ToScreen(Head, F1, Aspect, X, Y); Hid[1] += Y > 1;
				for (int i = 0; i < N; ++i) for (float Up : { 0.f, HeroHead }) { ToScreen({ H[i].X, H[i].Y, Z + Up }, F1, Aspect, X, Y); Lost += std::fabs(X) > 1 || Y > 1 || (Up <= 0 && Y < -ArcBossFrame::Band(Aspect).Feet - 0.01f); }
				Back = std::max(Back, F1.Dist / F0.Dist); Mean += F1.Dist / F0.Dist;
			}
		}
		printf("caméra %.2f : tête hors de l'image %.1f %% du temps avec la vue ordinaire, %.1f %% maintenant ; %d héros perdus ou derrière la barre ; recul %.0f %% en moyenne, %.0f %% au plus\n", Aspect, 100.f * Hid[0] / All, 100.f * Hid[1] / All, Lost, 100 * Mean / All - 100, 100 * Back - 100);
		Bad += Lost > 0;
	}
	return Bad;
}
