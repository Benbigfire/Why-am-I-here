// Le maître de forge filmé hors d'Unreal : vraie salle, vrai cerveau, vraie lave, vraies animations, vraie caméra.
// Les trois héros sont simulés ; la vie du boss descend selon un calendrier, pour montrer les trois phases en une minute.
//   ./film [graine] [hasard] > film.json   puis rendu.js        ./film verif 200   joue 200 combats sans image et cherche les blocages
#include "ArcBossFrame.h"
#include "ArcCouchFrame.h"
#include "ArcForgeCore.h"
#include "ArcHeroPose.h"
#include "ArcMonsterAnimCore.h"
#include "ArcVorgathCore.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>
namespace H = ArcHeroPose;
namespace A = ArcMAnim;
using namespace ArcMap;
using namespace ArcForge;

constexpr float Dt = 1.f / 30.f, Rad = 3.14159265f / 180.f, HeroSpeed = 570.f, HeroR = 34.f;
static unsigned Rng = 1;
static float Rnd() { Rng = Rng * 1664525u + 1013904223u; return float(Rng >> 8) / 16777216.f; }
static float Gap(FPt a, FPt b) { return std::hypot(a.X - b.X, a.Y - b.Y); }
static const char* HeroFaces[] = { "neutre", "attaque", "touche", "mort", "content", "peur" };

struct FPoolSim { FDrop D; float Age, Life; }; // Age < 0 : en vol
struct FHeroSim { const char* Name; H::EHero Kind; const char* Shot; const char* Strong; float Want; FPt P; H::FAnimator An; float Yaw = 0, React = 0, Cd = 1, Hurt = 9; FPt V; int Hits = 0, Burns = 0; };

struct FFight
{
	FMap& M; FNav Nav; FBrain Brain; FPt Here; float Yaw = 180, Speed = 0; std::vector<FPoolSim> Pools;
	std::vector<FHeroSim> Heroes; float Pour = -1, Erupt = -1; FStrike Th; float ThT = -1, ThWarn = 0; FPt Wave; float WaveAge = -1; bool bWaveFire = false, bFire = false; int Seen[8] = {}; float MaxQuest = 0, Quest = 0;
	std::string Fx; FPt FxAt; const char* Say = "";

	FFight(FMap& InM, unsigned Seed) : M(InM), Here(InM.Boss) { Nav.Build(M); Brain.Reset(Seed); }

	/** Danger ici, dans Ahead secondes ? */
	bool Risky(FPt P, float Later) const
	{
		if (ThT >= 0 && ThT + Later >= ThWarn - 0.05f && ThT <= ThWarn && Reaches(Th, P, HeroR + 20)) return true;
		for (const FPoolSim& Q : Pools) if (Q.Age > -0.9f && Q.Age + Later < Q.Life && Q.Age + Later > -0.1f && Gap(P, Q.D.To) < Q.D.R + HeroR) return true;
		return false;
	}

	/** Comme AArcLave::MakeRoom : la plus ancienne fige pour laisser la place. */
	void AddPool(const FPoolSim& New)
	{
		int Hot = 0; FPoolSim* Old = nullptr;
		for (FPoolSim& Q : Pools) if (Q.Age < Q.Life) { ++Hot; if (Q.Age >= 0 && (!Old || Q.Age > Old->Age)) Old = &Q; }
		if (Hot >= MaxPools && Old) Old->Life = Old->Age;
		Pools.push_back(New);
	}
	FOrder Step(float Health)
	{
		std::vector<FPt> All; for (FHeroSim& X : Heroes) All.push_back(X.P);
		const FPt Prey = *std::min_element(All.begin(), All.end(), [&](FPt a, FPt b) { return Gap(a, Here) < Gap(b, Here); });
		const FOrder O = Brain.Step(Dt, Here, Yaw, true, Rnd() < 0.985f ? Prey : All[0], Health, M);
		Yaw = O.Yaw; Speed = 0; Fx = "";
		if (O.bLeap) Here = O.Put;
		else if (O.Speed > 0)
		{
			const FPt Aim = Nav.Steer(Here, O.Goal, Body); const float L = std::max(1.f, Gap(Aim, Here));
			for (float S : { 0.f, 35.f, -35.f, 70.f, -70.f })
			{
				const float C = std::cos(S * Rad), N2 = std::sin(S * Rad), Dx = (Aim.X - Here.X) / L, Dy = (Aim.Y - Here.Y) / L; const FPt Q{ Here.X + (Dx * C - Dy * N2) * O.Speed * Dt, Here.Y + (Dx * N2 + Dy * C) * O.Speed * Dt };
				if (M.Free(Q.X, Q.Y, Body - 14)) { Speed = O.Speed; Here = Q; break; }
			}
		}
		Quest = Brain.GetMove() == EMove::VersEnclume ? Quest + Dt : 0; MaxQuest = std::max(MaxQuest, Quest);
		if (O.Start != EMove::Marche) ++Seen[int(O.Start)];
		if (IsSweep(O.Start) || O.Start == EMove::Ecrase || O.Start == EMove::Pied) { Th = Brain.GetStrike(); ThT = 0; ThWarn = O.Warn; for (FHeroSim& X : Heroes) X.React = 0.25f + 0.25f * Rnd(); }
		else if (ThT >= 0) { if (!O.bHit && Brain.GetMove() == Th.M) Th = Brain.GetStrike(); ThT += Dt; if (ThT > ThWarn + 0.1f) ThT = -1; }
		if (O.bHit)
		{
			for (FHeroSim& X : Heroes) if (Reaches(Th, X.P, HeroR)) { X.Hurt = 0; ++X.Hits; X.An.Hurt(0.9f); const float D = std::max(1.f, Gap(X.P, Here)), F = Th.M == EMove::Pied ? 1500.f : 700.f; X.V = { (X.P.X - Here.X) / D * F, (X.P.Y - Here.Y) / D * F }; }
			Fx = Th.M == EMove::Ecrase ? "ecrase" : Th.M == EMove::Pied ? "pied" : "balaie"; FxAt = Th.M == EMove::Ecrase || Th.M == EMove::Pied ? Th.At : Th.Here;
			if (Th.M == EMove::Ecrase) { Wave = Th.At; WaveAge = 0; bWaveFire = Brain.OnFire(); }
			if (Brain.OnFire()) for (const FDrop& D : Trail(M, Th)) AddPool({ D, 0, TrailLife });
		}
		if (O.Blow) { Fx = "enclume"; FxAt = M.Anvil; if (O.Change == 0) Pour = 0; }
		if (O.bIgnite) { bFire = true; Fx = "feu"; FxAt = Here; }
		if (O.bErupt) { Erupt = 0; for (const FDrop& D : Spray(M, All, Rnd)) AddPool({ D, -D.Flight, LavaLife }); }
		if (Pour >= 0) Pour += Dt;
		if (Erupt >= 0) Erupt += Dt;
		for (FPoolSim& Q : Pools) Q.Age += Dt;
		Pools.erase(std::remove_if(Pools.begin(), Pools.end(), [](const FPoolSim& Q) { return Q.Age > Q.Life + CoolTime; }), Pools.end());
		if (WaveAge >= 0)
		{
			for (FHeroSim& X : Heroes) if (WaveTouches(Wave, WaveAge, WaveAge + Dt, X.P, HeroR) && X.Hurt > 0.5f) { X.Hurt = 0; X.An.Hurt(0.5f); const float D = std::max(1.f, Gap(X.P, Wave)); X.V = { (X.P.X - Wave.X) / D * 900, (X.P.Y - Wave.Y) / D * 900 }; }
			WaveAge += Dt; if (WaveAge > WaveTime()) WaveAge = -1;
		}
		for (FHeroSim& X : Heroes)
		{
			const FPt Old = X.P; X.Hurt += Dt; X.Cd -= Dt; const float D = std::max(1.f, Gap(X.P, Here)); FPt Go{ 0, 0 };
			for (const FPoolSim& Q : Pools) if (Q.Age > 0 && Q.Age < Q.Life && Gap(X.P, Q.D.To) < Q.D.R) ++X.Burns;
			if ((X.React -= Dt) <= 0 && Risky(X.P, 1.f))
			{
				float Best = -1e9f; int K = 0;
				for (int k = 0; k < 16; ++k) { float V = Rnd() * 0.1f; for (int s = 1; s <= 4; ++s) { const FPt Q{ X.P.X + std::cos(k * 22.5f * Rad) * 130 * s, X.P.Y + std::sin(k * 22.5f * Rad) * 130 * s }; if (!M.Free(Q.X, Q.Y, HeroR) || M.RoomAt(Q.X, Q.Y) != BossRoom) { V -= 4; break; } if (!Risky(Q, 0.25f * s)) V += 1; } if (V > Best) { Best = V; K = k; } }
				Go = { std::cos(K * 22.5f * Rad), std::sin(K * 22.5f * Rad) };
			}
			else if (std::fabs(D - X.Want) > 90) { const FPt Aim = D > X.Want ? Nav.Steer(X.P, Here, HeroR) : FPt{ 2 * X.P.X - Here.X, 2 * X.P.Y - Here.Y }; const float L = std::max(1.f, Gap(Aim, X.P)); Go = { (Aim.X - X.P.X) / L, (Aim.Y - X.P.Y) / L }; }
			if (std::hypot(Go.X, Go.Y) > 0.1f) for (float S : { 0.f, 40.f, -40.f, 80.f, -80.f }) { const float C = std::cos(S * Rad), N2 = std::sin(S * Rad); const FPt Q{ X.P.X + (Go.X * C - Go.Y * N2) * HeroSpeed * Dt, X.P.Y + (Go.X * N2 + Go.Y * C) * HeroSpeed * Dt }; if (M.Free(Q.X, Q.Y, HeroR) && M.RoomAt(Q.X, Q.Y) == BossRoom) { X.P = Q; break; } }
			const FPt Thrown{ X.P.X + X.V.X * Dt, X.P.Y + X.V.Y * Dt }; if (M.Free(Thrown.X, Thrown.Y, HeroR) && M.RoomAt(Thrown.X, Thrown.Y) == BossRoom) X.P = Thrown;
			X.V = { X.V.X * 0.86f, X.V.Y * 0.86f };
			const bool bRun = std::hypot(Go.X, Go.Y) > 0.1f; const float Vx = (X.P.X - Old.X) / Dt, Vy = (X.P.Y - Old.Y) / Dt;
			X.Yaw += Turn(X.Yaw, bRun ? std::atan2(Go.Y, Go.X) / Rad : std::atan2(Here.Y - X.P.Y, Here.X - X.P.X) / Rad) * std::min(1.f, 12 * Dt);
			const float Ca = std::cos(X.Yaw * Rad), Sa = std::sin(X.Yaw * Rad); H::FInput Hi; Hi.MaxSpeed = HeroSpeed; Hi.VelForward = Vx * Ca + Vy * Sa; Hi.VelRight = Vy * Ca - Vx * Sa; Hi.Health = 0.8f;
			if (!bRun && X.Cd < 0 && (X.Want > 500 || D < 420)) { X.An.Play(Rnd() < 0.25f ? X.Strong : X.Shot, 0.18f); X.Cd = X.Want > 500 ? 0.75f : 0.6f; }
			X.An.Update(Dt, Hi);
		}
		return O;
	}
};

static A::EAct ActOf(EMove M) { return M == EMove::BalaieG ? A::EAct::ForgeBalaieG : M == EMove::BalaieD ? A::EAct::ForgeBalaieD : M == EMove::Ecrase ? A::EAct::ForgeEcrase : M == EMove::Pied ? A::EAct::ForgePied : M == EMove::Enclume ? A::EAct::ForgeEnclume : M == EMove::Colere ? A::EAct::ForgeColere : A::EAct::Aucun; }

int main(int Argc, char** Argv)
{
	auto Map = std::make_unique<FMap>(); FMap& M = *Map;
	auto Cast = [&](FFight& F) { const FPt C = M.Boss; F.Heroes.push_back({ "guerrier", H::Guerrier, "taille", "tourbillon", 300, M.Safe({ C.X - 700, C.Y - 200 }, 60) }); F.Heroes.push_back({ "mage", H::Mage, "trait", "boule_feu", 800, M.Safe({ C.X - 800, C.Y + 250 }, 60) }); F.Heroes.push_back({ "archer", H::Archer, "tir", "tir", 900, M.Safe({ C.X - 600, C.Y + 600 }, 60) }); for (FHeroSim& X : F.Heroes) { X.An.Reset(X.Kind); X.Cd = 0.6f + Rnd(); } };
	if (Argc > 2 && !strcmp(Argv[1], "verif"))
	{
		const int N = atoi(Argv[2]); int Bad = 0, Kicks = 0, Slams = 0, Sweeps = 0, Hits = 0, Drops = 0; float Worst = 0; double Lava = 0, Burn = 0; int Warned = 0, Cut = 0; float Over = -1e9f;
		for (int s = 0; s < N; ++s)
		{
			Rng = s * 977 + 5; Generate(M, s, 3); M.Only = BossRoom; FFight F(M, s + 1); Cast(F);
			for (int f = 0; f < 120 * 30; ++f)
			{
				const float Before = F.Yaw; const FOrder O = F.Step(std::max(0.05f, 1.f - f / (110.f * 30))); (void)Before;
				if (IsSweep(O.Start) || O.Start == EMove::Ecrase || O.Start == EMove::Pied)
				{
					// l'annonce ne passe jamais un mur
					const FStrike& S = F.Brain.GetStrike(); std::vector<ArcVorgath::FMark> Marks; ++Warned;
					Cut += IsSweep(S.M) ? ArcVorgath::SliceMarks(M, S.Here, S.Yaw, SweepRange, SweepHalf * 2, O.Warn, Marks) : ArcVorgath::RoundMarks(M, S.At, S.M == EMove::Pied ? KickReach : SlamRadius, O.Warn, Marks);
					for (const ArcVorgath::FMark& K : Marks) for (float L : { 0.f, 0.5f, 1.f }) if (!K.bChevron) { const FPt P{ K.X + std::cos(K.Yaw * Rad) * K.Long * L, K.Y + std::sin(K.Yaw * Rad) * K.Long * L }; Over = std::max(Over, -M.WallGap(P.X, P.Y)); }
				}
				if (!O.bLeap && (!M.Free(F.Here.X, F.Here.Y, Body - 20) || M.RoomAt(F.Here.X, F.Here.Y) != BossRoom)) { ++Bad; printf("graine %d : hors de la salle a %.1f s\n", s, f * Dt); break; }
				int Hot = 0, Live = 0; for (const FPoolSim& Q : F.Pools) { Hot += Q.Age > 0 && Q.Age < Q.Life; Live += Q.Age < Q.Life; } Drops = std::max(Drops, Live); Lava += Hot;
			}
			if (F.Brain.GetPhase() != Changes || !F.bFire || F.Seen[int(EMove::Enclume)] != 5) { ++Bad; printf("graine %d : phase %d, %d coups d'enclume\n", s, F.Brain.GetPhase(), F.Seen[int(EMove::Enclume)]); }
			Worst = std::max(Worst, F.MaxQuest); Kicks += F.Seen[int(EMove::Pied)]; Slams += F.Seen[int(EMove::Ecrase)]; Sweeps += F.Seen[int(EMove::BalaieG)] + F.Seen[int(EMove::BalaieD)];
			for (FHeroSim& X : F.Heroes) { Hits += X.Hits; Burn += X.Burns * Dt; }
		}
		printf("%d combats de 120 s, problemes : %d\npar combat : %.1f balayages, %.1f grands coups, %.1f coups de pied ; %.1f coups recus et %.1f s dans la lave pour trois heros\nmarche vers l'enclume : %.1f s au pire ; flaques : %.1f en moyenne, %d au plus\n", N, Bad, float(Sweeps) / N, float(Slams) / N, float(Kicks) / N, float(Hits) / N, Burn / N, Worst, Lava / N / 3600, Drops);
		printf("annonces : %d, dont %d coupees par un mur ; elles depassent dans un mur de %.0f cm au plus\n", Warned, Cut, Over); Bad += Over > 25;
		// La caméra : sa tête à l'image, à son enclume et ailleurs, et aucun héros perdu ni derrière la barre de vie.
		for (float Aspect : { 16.f / 9.f, 1.6f }) for (int Where = 0; Where < 2; ++Where)
		{
			using namespace ArcCouchFrame;
			int Hid[2] = {}, Lost = 0, All = 0;
			for (int s = 0; s < N; ++s)
			{
				Generate(M, s, 3); Rng = 5 + s; const FRect R = M.Box[BossRoom]; const float Z = FMap::RoomZ(BossRoom);
				std::vector<FPoint> Pts; for (const FPt& P : M.Outline(BossRoom)) { Pts.push_back({ P.X, P.Y, Z }); if (P.X > R.X1 - 1) Pts.push_back({ P.X, P.Y, Z + WallShown }); }
				const FFrame Whole = Fit(Pts.data(), int(Pts.size()), Aspect);
				auto Pick = [&](float Rr) { FPt P; do P = { R.X0 + (R.X1 - R.X0) * Rnd(), R.Y0 + (R.Y1 - R.Y0) * Rnd() }; while (!M.Free(P.X, P.Y, Rr)); return P; };
				for (int k = 0; k < 400; ++k)
				{
					const FPt B = Where ? Pick(Body) : AnvilSpot(M); FPoint Hs[4]; const int Num = 1 + k % 4;
					for (int i = 0; i < Num; ++i) { const FPt P = Pick(HeroR); Hs[i] = { P.X, P.Y, Z }; }
					const FPoint Head{ B.X, B.Y, Z + HeadTop }; const FFrame F0 = Near(Whole, Hs, Num, Aspect), F1 = ArcBossFrame::ShowHead(ArcBossFrame::OverBar(F0, Hs, Num, Aspect, ArcBossFrame::Band(Aspect).Feet), Head, Hs, Num, Aspect, ArcBossFrame::Band(Aspect)); float X, Y; ++All;
					ToScreen(Head, F0, Aspect, X, Y); Hid[0] += Y > 1;
					ToScreen(Head, F1, Aspect, X, Y); Hid[1] += Y > 1;
					for (int i = 0; i < Num; ++i) for (float Up : { 0.f, HeroHead }) { ToScreen({ Hs[i].X, Hs[i].Y, Z + Up }, F1, Aspect, X, Y); Lost += std::fabs(X) > 1 || Y > 1 || (Up <= 0 && Y < -ArcBossFrame::Band(Aspect).Feet - 0.01f); }
				}
			}
			printf("camera %.2f, %s : tete hors de l'image %.1f %% du temps avec la vue ordinaire, %.1f %% maintenant ; %d heros perdus ou derriere la barre\n", Aspect, Where ? "partout  " : "a l'enclume", 100.f * Hid[0] / All, 100.f * Hid[1] / All, Lost); Bad += Lost > 0;
		}
		return Bad > 0;
	}
	const unsigned Seed = Argc > 1 ? atoi(Argv[1]) : 2, Luck = Argc > 2 ? atoi(Argv[2]) : 1;
	Rng = Luck * 2654435761u + 1; Generate(M, Seed, 3); M.Only = BossRoom; FFight F(M, Luck); Cast(F);
	const float Floor = FMap::RoomZ(BossRoom); const FRect R = M.Box[BossRoom];
	std::vector<ArcCouchFrame::FPoint> Pts; for (const FSpot& P : M.Shown(BossRoom, ArcCouchFrame::WallShown)) Pts.push_back({ P.X, P.Y, P.Z });
	const ArcCouchFrame::FFrame Whole = ArcCouchFrame::Fit(Pts.data(), int(Pts.size()), 16.f / 9.f); ArcCouchFrame::FFrame Cam = Whole; bool bCam = false;
	A::FAnimator An; An.Init(A::EKind::Forgeron, 7); A::FInput In; In.Dt = Dt;

	printf("{\"items\":["); bool bFirst = true; auto Sep = [&] { const char* S = bFirst ? "" : ","; bFirst = false; return S; };
	for (const FItem& I : M.Items) if (I.X > R.X0 - 330 && I.X < R.X1 + 500 && I.Y > R.Y0 - 900 && I.Y < R.Y1 + 700) printf("%s[\"%s\",%.1f,%.1f,%.1f,%.1f,%.3f,%.3f,%.3f,%d]", Sep(), I.Name, I.X, I.Y, I.Z, I.Yaw, I.SX, I.SY, I.SZ, int(I.Tint));
	printf("],\"sol\":%.0f,\"enclume\":[%.0f,%.0f],\"fontaine\":[%.0f,%.0f],\"bassins\":[", Floor, M.Anvil.X, M.Anvil.Y, M.Pool.X, M.Pool.Y); bFirst = true; for (const FPt& V : M.Vats) printf("%s[%.0f,%.0f]", Sep(), V.X, V.Y);
	printf("],\"feux\":["); bFirst = true; for (const FPt& P : M.Fires) if (M.RoomAt(P.X, P.Y) == BossRoom) printf("%s[%.0f,%.0f]", Sep(), P.X, P.Y);
	printf("],\"noms\":["); for (int i = 0; i < A::NbPieces; ++i) printf("%s\"%s\"", i ? "," : "", A::PieceName(A::EPiece(i)));
	printf("],\"heros\":[\"racine\",\"corps\",\"tete\",\"visage\",\"bras_g\",\"bras_d\",\"arme\",\"bouclier\",\"jambe_g\",\"jambe_d\"],\"images\":[\n");
	const float End = 62.f; float Dead = -1;
	for (int f = 0; f < int(End / Dt); ++f)
	{
		const float T = f * Dt, Health = T < 9 ? 1 - 0.24f * T / 9 : T < 21 ? 0.74f : T < 36 ? 0.49f : T < 58.5f ? 0.24f : 0.f;
		FOrder O; if (Health > 0) O = F.Step(Health); else { if (Dead < 0) F.Pools.clear(); Dead = 0; F.Speed = 0; F.ThT = -1; F.Fx = ""; In.bDead = true; F.WaveAge = -1; if (F.Pour >= 0) F.Pour += Dt; F.Erupt = -1; H::FInput Z; for (FHeroSim& X : F.Heroes) X.An.Update(Dt, Z); }
		if (O.Start != EMove::Marche && O.Start != EMove::VersEnclume) An.Play(ActOf(O.Start), O.Warn);
		In.Speed = F.Speed; In.HealthPct = std::max(0.3f, Health); In.Boss = F.bFire ? A::EBoss::Colere : A::EBoss::Normal; An.Update(In);
		const EMove Mv = F.Brain.GetMove();
		const char* S = Health <= 0 ? "mort" : Mv == EMove::VersEnclume || Mv == EMove::Enclume ? (F.Brain.GetPhase() == 0 ? "phase1" : F.Brain.GetPhase() == 1 ? "phase2" : "phase3") : Mv == EMove::Colere ? "feu" : IsSweep(Mv) ? "balaie" : Mv == EMove::Ecrase ? (F.bFire ? "ondefeu" : "onde") : Mv == EMove::Pied ? "pied" : "";
		ArcCouchFrame::FPoint G[3]; for (int i = 0; i < 3; ++i) G[i] = { F.Heroes[i].P.X, F.Heroes[i].P.Y, Floor };
		const ArcCouchFrame::FFrame Want = ArcCouchFrame::Near(Whole, G, 3, 16.f / 9.f); const float K = bCam ? 1 - std::exp(-2.5f * Dt) : 1.f; bCam = true;
		Cam.Center.X += (Want.Center.X - Cam.Center.X) * K; Cam.Center.Y += (Want.Center.Y - Cam.Center.Y) * K; Cam.Center.Z = Want.Center.Z; Cam.Dist += (Want.Dist - Cam.Dist) * K;
		printf("%s{\"c\":[%.1f,%.1f,%.1f,%.1f],\"fx\":[\"%s\",%.0f,%.0f],\"s\":\"%s\",\"v\":[%.3f,%.3f],\"o\":[%.0f,%.0f,%.0f,%d],\"r\":%.2f,", f ? ",\n" : "", Cam.Center.X, Cam.Center.Y, Cam.Center.Z, Cam.Dist, F.Fx.c_str(), F.FxAt.X, F.FxAt.Y, S, VatLevel(F.Pour, F.Erupt), StreamWidth(F.Pour, F.Erupt), F.Wave.X, F.Wave.Y, F.WaveAge >= 0 ? WaveRadius(F.WaveAge) : -1.f, int(F.bWaveFire), Mv == EMove::Colere && !F.bFire ? 1.f : 0.f);
		printf("\"p\":["); bFirst = true;
		for (const FPoolSim& Q : F.Pools)
		{
			if (Q.Age < 0) { const float U = 1 + Q.Age / Q.D.Flight; printf("%s[2,%.0f,%.0f,%.0f,1,%.2f]", Sep(), Q.D.From.X + (Q.D.To.X - Q.D.From.X) * U, Q.D.From.Y + (Q.D.To.Y - Q.D.From.Y) * U, DropZ(U, Floor + VatZ, Floor), U); }
			else if (Q.Age < Q.Life) printf("%s[0,%.0f,%.0f,%.0f,%.3f]", Sep(), Q.D.To.X, Q.D.To.Y, Floor, Q.D.R / 100 * PoolSize(Q.Age, Q.Life));
			else printf("%s[1,%.0f,%.0f,%.0f,%.3f]", Sep(), Q.D.To.X, Q.D.To.Y, Floor, Q.D.R / 100 * 0.9f * (1 - (Q.Age - Q.Life) / CoolTime));
		}
		printf("],\"a\":[");
		for (int m = 0; m < 2; ++m) { printf("%s{\"m\":\"%s\",\"n\":%d,\"x\":%.1f,\"y\":%.1f,\"z\":%.1f,\"w\":%.2f,\"f\":\"%s\",\"p\":[", m ? "," : "", m ? "maitre_forge_feu" : "maitre_forge", int(F.bFire != (m == 1)), F.Here.X, F.Here.Y, Floor, F.Yaw, A::FaceName(An.GetPose().Face)); for (int i = 0; i < A::NbPieces; ++i) { const A::FPieceDelta& P = An.GetPose().Pieces[i]; printf("%s[%.2f,%.2f,%.2f,%.4f,%.4f,%.4f,%.4f,%.3f,%.3f,%.3f]", i ? "," : "", P.X, P.Y, P.Z, P.QX, P.QY, P.QZ, P.QW, P.SX, P.SY, P.SZ); } printf("]}"); }
		for (FHeroSim& X : F.Heroes) { H::FInput Z; const H::FResult& Q = X.An.Update(0.f, Z); printf(",{\"m\":\"%s\",\"x\":%.1f,\"y\":%.1f,\"z\":%.1f,\"w\":%.2f,\"h\":%d,\"f\":\"visage_%s\",\"p\":[", X.Name, X.P.X, X.P.Y, Floor, X.Yaw, int(X.Hurt < 0.35f), HeroFaces[Q.Face]); for (int i = 0; i < H::NumJoints; ++i) { const H::FPart& P = Q.Parts[i]; printf("%s[%.2f,%.2f,%.2f,%.4f,%.4f,%.4f,%.4f,%.3f,%.3f,%.3f]", i ? "," : "", P.Loc.X, P.Loc.Y, P.Loc.Z, P.Rot.X, P.Rot.Y, P.Rot.Z, P.Rot.W, P.Scale.X, P.Scale.Y, P.Scale.Z); } printf("]}"); }
		printf("],\"m\":["); bFirst = true; // annonces
		auto Pie = [&](FPt C, float Ra, float A0, float Wide, int N) { const float Ch = 2 * Ra * std::sin(Wide / N / 2 * Rad); for (int i = 0; i < N; ++i) { const float E = A0 + Wide * i / N, Md = E + Wide / N / 2; printf("%s[0,%.0f,%.0f,%.1f,12,%.0f]", Sep(), C.X + std::cos(E * Rad) * Ra, C.Y + std::sin(E * Rad) * Ra, Md + 90, Ch); if (Ra > 180) printf(",[2,%.0f,%.0f,%.1f,%.0f,%.0f]", C.X, C.Y, Md, Ch * 0.8f, Ra * 0.97f); } if (Wide < 359) for (float E : { A0, A0 + Wide }) printf(",[0,%.0f,%.0f,%.1f,12,%.0f]", C.X, C.Y, E, Ra); };
		if (F.ThT >= 0 && F.ThT <= F.ThWarn) { if (IsSweep(F.Th.M)) Pie(F.Th.Here, SweepRange, F.Th.Yaw - SweepHalf, 2 * SweepHalf, 11); else Pie(F.Th.At, F.Th.M == EMove::Ecrase ? SlamRadius : KickReach, 0, 360, 22); }
		for (const FPoolSim& Q : F.Pools) if (Q.Age < 0) Pie(Q.D.To, Q.D.R, 0, 360, 12);
		printf("]}");
	}
	printf("]}\n");
	fprintf(stderr, "balayages %d, grands coups %d, pieds %d, enclume %d\n", F.Seen[1] + F.Seen[2], F.Seen[3], F.Seen[4], F.Seen[6]);
	return 0;
}
