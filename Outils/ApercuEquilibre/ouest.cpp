// Les bandits de l'Ouest avant et après un réglage : durée du combat, tirs qui touchent, vie perdue. Dans la vraie banque et la vraie
// rue du village, avec le vrai comportement des ennemis et de vraies balles ; le héros est simplifié : il bouge sans arrêt, tire, et
// change parfois de direction quand il voit partir un coup. Dynamite non comptée. C'est une comparaison, pas une prévision.
//   g++ -O2 -std=c++17 -pthread -I../../Source/Arcanes ouest.cpp ../../Source/Arcanes/ArcPackCore.cpp ../../Source/Arcanes/ArcMapCore.cpp -o /tmp/ouest && /tmp/ouest 60
#include "ArcBalanceCore.h"
#include "ArcJeuCore.h"
#include "ArcPackCore.h"
#include "ArcVillageCore.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <random>
#include <thread>
using namespace ArcMap; using namespace ArcPack;
struct FKind { float R, Hp, Speed, Dmg, Range, Windup, Cd, Bullet, Life; };
static const FKind Kinds[] = { { 38, 70, 400, 8, 1200, .6f, 2.4f, 1500, 1.6f }, { 40, 110, 360, 7, 620, .85f, 3.f, 1400, .5f } }; // comme ArcMonster.cpp
struct FFoe { FBody B; int Kind; FPt V; float Cd, Wind = 0, Hp, Next = -1; };
struct FShot { FPt P, V; float Left, Dmg; };
struct FSet { const char* Name; float Life, Damage, Aim; };
struct FSum { double Time = 0, Shots = 0, Hits = 0, Lost = 0, Fell = 0; };
static float Dist(FPt A, FPt B) { return std::hypot(A.X - B.X, A.Y - B.Y); }

static void Fight(const FSet& S, unsigned Seed, int Round, int Room, int Count, float See, FSum& Out)
{
	constexpr float Dt = 1.f / 30, Base = 190.f;
	const int Level = 1 + Round - (1 + (Round - 1) / ArcBalance::RoundsPerFloor);
	const float Pow = ArcBalance::LevelDamage(Level, ArcBalance::Game) * std::pow(1.03f, float(Level - 1)), Most = ArcBalance::HeroLife(Base, Level, ArcBalance::Game);
	const float HpMul = ArcBalance::FoeHealth(Round, 1) * S.Life, Hurt = ArcBalance::FoeDamage(Round) * S.Damage;
	FMap M; Generate(M, Seed, VillageFloor); M.Only = Room;
	std::vector<FPt> Doors; for (const FPt& P : M.Spawns) if (M.RoomAt(P.X, P.Y) == Room && Dist(P, M.Enter[Room]) < 2600) Doors.push_back(P);
	FNav Nav; Nav.Build(M);
	std::mt19937 G(Seed * 13 + Round), Gh(Seed * 31 + Round);
	auto U = [](std::mt19937& R, float A, float B) { return A + (B - A) * (R() / 4294967296.f); };
	auto Free = [&](FPt P, float R) { return M.Free(P.X, P.Y, R) && M.RoomAt(P.X, P.Y) == Room; };
	FPt Hero = M.Safe(M.Enter[Room], 40), Run{}; float Turn = 0, Angle = 0, Hit = 0, Burst = 2, Lost = 0, T = 0, Spawn = .3f, PlanCd = 0;
	std::vector<std::unique_ptr<FFoe>> Foes; std::vector<FShot> Air; int Left = Count;
	for (; T < 300 && (Left || !Foes.empty()); T += Dt)
	{
		if ((Turn -= Dt) <= 0) // il tourne autour du plus proche, à bonne distance
		{
			Turn = U(Gh, .5f, 1.4f); Angle = U(Gh, -3.14f, 3.14f); float Near = 1e9f;
			for (auto& F : Foes) if (Dist(F->B.Pos, Hero) < Near) { Near = Dist(F->B.Pos, Hero); const float To = std::atan2(F->B.Pos.Y - Hero.Y, F->B.Pos.X - Hero.X); Angle = To + (Near > 650 ? U(Gh, -.6f, .6f) : (Gh() & 1 ? 1.57f : -1.57f) + U(Gh, -.5f, .5f)); }
		}
		Run = {}; for (float O : { 0.f, .5f, -.5f, 1.f, -1.f, 1.6f, -1.6f, 2.4f, 3.1f })
		{
			const FPt V{ std::cos(Angle + O) * 500, std::sin(Angle + O) * 500 }, Q{ Hero.X + V.X * Dt, Hero.Y + V.Y * Dt };
			if (Free(Q, 36)) { Hero = Q; Run = V; Angle += O; break; }
		}
		if ((Spawn -= Dt) <= 0 && Left)
		{
			Spawn = 3;
			for (int i = 0; i < std::min(Left, 5); ++i)
			{
				auto F = std::make_unique<FFoe>(); F->Kind = U(G, 0, 1) < .3f; const FKind& K = Kinds[F->Kind]; FBody& B = F->B;
				B.R = K.R; B.bRanged = true; B.Keep = K.Range * .7f; B.Pos = M.Safe(Doors[G() % Doors.size()], K.R + 5); B.T = RollTemper(G());
				F->Cd = U(G, .5f, 1.5f); F->Hp = K.Hp * HpMul; Foes.push_back(std::move(F));
			}
			Left -= std::min(Left, 5);
		}
		if ((PlanCd -= Dt) <= 0) { PlanCd = .13f; std::vector<FBody*> P; for (auto& F : Foes) { F->B.bBusy = F->Wind > 0; P.push_back(&F->B); } Plan(P, { { 0, Hero } }, M, T, .13f); }
		for (auto& Each : Foes)
		{
			FFoe& F = *Each; const FKind& K = Kinds[F.Kind]; const FPt W = F.Wind > 0 ? FPt{} : Move(F.B, M, Nav, Dt); const float Ac = std::min(1.f, 8 * Dt);
			F.V.X += (W.X * K.Speed - F.V.X) * Ac; F.V.Y += (W.Y * K.Speed - F.V.Y) * Ac;
			const FPt Q{ F.B.Pos.X + F.V.X * Dt, F.B.Pos.Y + F.V.Y * Dt }; if (Free(Q, F.B.R)) F.B.Pos = Q;
			F.B.Yaw = std::atan2(Hero.Y - F.B.Pos.Y, Hero.X - F.B.Pos.X); const float D = Dist(Hero, F.B.Pos);
			auto Shoot = [&](float Deg)
			{
				const float L = ArcJeu::Lead(D, K.Bullet, S.Aim), A = std::atan2(Hero.Y + Run.Y * L - F.B.Pos.Y, Hero.X + Run.X * L - F.B.Pos.X) + Deg / 57.3f;
				Air.push_back({ { F.B.Pos.X + std::cos(A) * 83, F.B.Pos.Y + std::sin(A) * 83 }, { std::cos(A) * K.Bullet, std::sin(A) * K.Bullet }, K.Life, K.Dmg * Hurt }); ++Out.Shots;
				if (U(Gh, 0, 1) < See) Turn = std::min(Turn, .22f); // il a vu partir le coup : le temps de réagir, il change de direction
			};
			if (F.Next > 0 && (F.Next -= Dt) <= 0) Shoot(3);
			F.Cd -= Dt;
			if (F.Wind > 0) { if ((F.Wind -= Dt) <= 0) { F.Cd = K.Cd * F.B.T.Cooldown; Struck(F.B); if (F.Kind) for (int i = -2; i <= 2; ++i) Shoot(i * 8.f + U(G, -2, 2)); else { Shoot(-3); F.Next = .2f; } } }
			else if (F.Cd <= 0 && D <= K.Range && Clear(M, F.B.Pos, Hero)) F.Wind = K.Windup;
		}
		for (size_t i = 0; i < Air.size();)
		{
			FShot& B = Air[i]; B.P.X += B.V.X * Dt; B.P.Y += B.V.Y * Dt; B.Left -= Dt; const bool bHit = Dist(B.P, Hero) < 34 + 14 + 12;
			if (bHit) { ++Out.Hits; Lost += B.Dmg; }
			if (bHit || B.Left <= 0 || !M.Free(B.P.X, B.P.Y, 1)) { Air[i] = Air.back(); Air.pop_back(); } else ++i;
		}
		Hit -= Dt; Burst -= Dt; int Best = -1; float Bd = 900;
		for (size_t i = 0; i < Foes.size(); ++i) if (Dist(Foes[i]->B.Pos, Hero) < Bd) { Bd = Dist(Foes[i]->B.Pos, Hero); Best = int(i); }
		if (Best >= 0) // les mêmes coups que dans equilibre.cpp
		{
			const FPt C = Foes[Best]->B.Pos;
			if (Hit <= 0) { Hit = .6f; Foes[Best]->Hp -= 11 * Pow; Foes[Best]->B.bHurt = true; }
			if (Burst <= 0) { Burst = 2.8f; for (auto& F : Foes) if (Dist(F->B.Pos, C) < 380) { F->Hp -= 15.4f * Pow; F->B.bHurt = true; } }
		}
		for (size_t i = 0; i < Foes.size();) if (Foes[i]->Hp > 0) ++i; else Foes.erase(Foes.begin() + long(i));
	}
	Out.Time += T; Out.Lost += 100 * Lost / Most; Out.Fell += Lost > Most;
}

int main(int C, char** V)
{
	const int N = C > 1 ? atoi(V[1]) : 40; using namespace ArcJeu;
	const FSet Sets[] = { { "avant", 1, 1, 0 }, { "apres", WestLife, WestDamage, WestAim }, { "vie seule", WestLife, 1, 0 }, { "precision 100 %", WestLife, WestDamage, 1 } };
	struct FCase { const char* Name; int Room, Count, Round; float See; } Cases[] = { { "banque, manche 6", ArcVillage::Bank, 9, 6, .5f }, { "rue, manche 6", 0, 10, 6, .5f }, { "banque, manche 16", ArcVillage::Bank, 9, 16, .5f }, { "banque, manche 6, il esquive tout", ArcVillage::Bank, 9, 6, 1.f }, { "banque, manche 6, il n'esquive rien", ArcVillage::Bank, 9, 6, 0.f } };
	constexpr int Ns = 4, Nc = 5; std::vector<FSum> Sum(size_t(Ns * Nc)); std::vector<std::thread> Th;
	for (int k = 0; k < Nc; ++k) for (int s = 0; s < Ns; ++s) Th.emplace_back([&, k, s] { for (int i = 0; i < N; ++i) Fight(Sets[s], unsigned(i + 1) * 101, Cases[k].Round, Cases[k].Room, Cases[k].Count, Cases[k].See, Sum[size_t(k * Ns + s)]); });
	for (auto& T : Th) T.join();
	for (int k = 0; k < Nc; ++k) { printf("%s (%d bandits)\n", Cases[k].Name, Cases[k].Count); for (int s = 0; s < Ns; ++s) { const FSum& A = Sum[size_t(k * Ns + s)]; printf("  %-16s %5.0f s   %4.1f %% des balles touchent   %4.0f %% de la vie perdue\n", Sets[s].Name, A.Time / N, 100 * A.Hits / A.Shots, A.Lost / N); } }
}
