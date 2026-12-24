// Joue des tours entières sans Unreal pour régler l'expérience et les vagues (Source/Arcanes/ArcBalanceCore.h).
// Les cartes, les chemins et le comportement des ennemis sont ceux du jeu ; les coups des héros sont simplifiés.
//   voir LISEZMOI.md
#include "ArcBalanceCore.h"
#include "ArcPackCore.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <random>
#include <string>
#include <thread>
#include <atomic>
#include <functional>
using namespace ArcMap;
using namespace ArcPack;

struct FKind { const char* Name; float R, Hp, Speed, Dmg, Range, Windup, Cd; bool bRanged; int MinRound; float W; };
static const FKind Kinds[] = {   // mêmes valeurs que ArcMonster.cpp, et que la table de RollKind (ArcGameMode.cpp)
	{ "gobelin", 32, 60, 470, 10, 170, .4f, 1.1f, false, 1, 10 }, { "squelette", 34, 50, 380, 12, 1500, .6f, 2.2f, true, 2, 6 },
	{ "follet", 30, 40, 420, 10, 1100, .5f, 2.f, true, 2, 4 }, { "mutant", 40, 95, 430, 12, 950, .55f, 2.f, true, 3, 5 },
	{ "anguille", 36, 85, 520, 14, 200, .4f, 1.4f, false, 3, 4 }, { "armure", 42, 170, 340, 18, 220, .6f, 1.6f, false, 4, 4 },
	{ "ogre", 75, 360, 330, 34, 300, .95f, 2.6f, false, 6, 1.5f } };

// Réglé sur les anciens étages ronds pour retrouver un essai en jeu (robot seul, le 23 décembre, manches 2, 3, 5, 6, 7 :
// 357 s, environ 3 500 points de vie perdus). Une carte d'amélioration rend un héros NewCard plus fort.
static const float HeroHit = 11.f, HeroBurst = 11.f, Dodge = 0.8f, NewCard = 0.12f;

/** La partie du 23 décembre, avant tout rééquilibrage : la référence, simulée sur les anciens étages. À 1, 2 et 4 héros. */
struct FRef { double Foes, Time, Lost, Power; }; // un étage : ennemis, secondes de combat, vie perdue (ramenée à la vie du niveau 1), force devant le boss
static const FRef Refs[3][5] = {
	{ { 49, 124, 667, 1.59 }, { 97, 250, 1889, 2.41 }, { 135, 316, 2820, 3.35 }, { 135, 322, 2779, 4.12 }, { 135, 343, 3845, 4.81 } },
	{ { 58, 99, 281, 1.62 }, { 106, 192, 816, 2.57 }, { 144, 238, 1311, 3.53 }, { 144, 243, 1305, 4.25 }, { 144, 250, 1634, 4.99 } },
	{ { 76, 90, 156, 1.77 }, { 124, 157, 401, 2.75 }, { 162, 200, 667, 3.75 }, { 162, 199, 633, 4.63 }, { 162, 211, 782, 5.39 } } };

static float Force(int Level, const ArcBalance::FTuning& T) { return ArcBalance::LevelDamage(Level, T) * std::pow(1 + NewCard, float(Level - 1)); }

struct FRow { double Foes = 0, Time = 0, Peak = 0, Near = 0, Lost = 0, Level = 0, Power = 0; };   // une manche, en moyenne
struct FFoe { FBody B; int Kind; FPt V; float Cd, Wind = 0, Hp; int Target = 0; };
struct FHero { FPt Pos, Way, Aim; float Rest = 1, Steer = 0, Hit = 0, Burst = 2; };

static float Dist(FPt A, FPt B) { return std::hypot(A.X - B.X, A.Y - B.Y); }

static int Roll(std::mt19937& G, float Round, int Floor)
{
	auto W = [&](int i) {
		const int Th = (Floor - 1) % 5; const FKind& K = Kinds[i];
		if (Round < K.MinRound || (Th != 0 && i == 4)) return 0.f;
		if (Th == 1 && i == 1) return K.W * 2.5f;
		if (Th == 2 && (i == 2 || i == 5)) return K.W * 2.f;
		if (Th == 0 && (i == 3 || i == 4)) return K.W * 1.5f;
		return K.W; };
	float Sum = 0; for (int i = 0; i < 7; ++i) Sum += W(i);
	float P = Sum * (G() / 4294967296.f);
	for (int i = 0; i < 7; ++i) if (W(i) > 0 && (P -= W(i)) <= 0) return i;
	return 0;
}

/** Un combat complet dans sa salle. Lost : vie perdue par héros. */
static void Fight(const ArcBalance::FTuning& Tu, unsigned Seed, int Round, int Heroes, FRow& Out, bool bCombat)
{
	constexpr float Dt = 1.f / 15;
	const int Floor = 1 + (Round - 1) / ArcBalance::RoundsPerFloor, Room = (Round - 1) % ArcBalance::RoundsPerFloor;
	constexpr float Base = 190.f; // vie moyenne des classes au niveau 1
	const int Level = 1 + Round - Floor; // un par salle terminée
	std::mt19937 Gk(Seed * 7 + Round);
	std::vector<int> Queue;
	const int Count = ArcBalance::FoeCount(Round, Heroes, Tu);
	for (int i = 0; i < Count; ++i) Queue.push_back(Roll(Gk, ArcBalance::Depth(Round), Floor));
	if (ArcBalance::HasOgre(Round)) Queue.push_back(6);
	Out.Foes += double(Queue.size()); Out.Level += Level; Out.Power += Force(Level, Tu);
	if (!bCombat) return; // effectifs et force seulement : instantané
	FMap M; Generate(M, Seed, Floor); M.Only = Room;
	std::vector<FPt> Spawns; for (const FPt& P : M.Spawns) if (M.RoomAt(P.X, P.Y) == Room) Spawns.push_back(P);
	auto Free = [&](FPt P, float R) { return M.Free(P.X, P.Y, R) && M.RoomAt(P.X, P.Y) == Room; }; // la grille est fermée
	FNav Nav; Nav.Build(M);
	std::mt19937 G(Seed * 13 + Round), Gh(Seed * 31 + Round);
	auto U = [](std::mt19937& R, float A, float B) { return A + (B - A) * (R() / 4294967296.f); };
	std::vector<FHero> H(Heroes);
	for (FHero& A : H) A.Pos = A.Way = A.Aim = M.Safe({ M.Enter[Room].X + U(Gh, -150, 150), M.Enter[Room].Y + U(Gh, -150, 150) }, 40);
	std::vector<std::unique_ptr<FFoe>> Foes;
	const float HpMul = ArcBalance::FoeHealth(Round, Heroes, Tu), DmgMul = ArcBalance::FoeDamage(Round), Pow = Force(Level, Tu);
	float T = 0, Spawn = .5f, PlanCd = 0; double Near = 0, NearN = 0, Lost = 0; int Peak = 0;
	for (; T < 400 && (!Queue.empty() || !Foes.empty()); T += Dt)
	{
		for (FHero& A : H)
		{
			if (Dist(A.Pos, A.Way) < 60 || A.Rest > 0)
			{
				A.Rest -= Dt;
				if (A.Rest <= 0)
				{
					// va vers la mêlée quand il n'y a plus personne autour de lui
					FPt To{ M.Prize[Room].X + U(Gh, -900, 900), M.Prize[Room].Y + U(Gh, -900, 900) }; float Bd = 1e9f; FPt Best = To;
					for (auto& F : Foes) if (Dist(F->B.Pos, A.Pos) < Bd) { Bd = Dist(F->B.Pos, A.Pos); Best = F->B.Pos; }
					A.Way = M.Safe(Bd > 700 && Bd < 1e8f ? Best : To, 40); A.Rest = 0;
				}
			}
			else
			{
				A.Steer -= Dt; if (A.Steer <= 0) { A.Aim = Nav.Steer(A.Pos, A.Way, 34); A.Steer = .1f; }
				const float L = std::max(1.f, Dist(A.Pos, A.Aim)), S = std::min(L, 540 * Dt), An = std::atan2(A.Aim.Y - A.Pos.Y, A.Aim.X - A.Pos.X);
				for (float O : { 0.f, .5f, -.5f, 1.f, -1.f, 1.4f, -1.4f })
				{
					const FPt Q{ A.Pos.X + std::cos(An + O) * S, A.Pos.Y + std::sin(An + O) * S };
					if (Free(Q, 34)) { A.Pos = Q; break; }
				}
				if (Dist(A.Pos, A.Way) < 60) A.Rest = U(Gh, 2.5f, 5.f);
			}
		}
		Spawn -= Dt;
		if (Spawn <= 0 && !Queue.empty())
		{
			Spawn = 3;
			FPt Base{};
			const int Burst = std::min({ ArcBalance::Burst(Heroes), int(Queue.size()), std::max(0, ArcBalance::MaxAlive(Round, Heroes, Tu) - int(Foes.size())) });
			for (int i = 0; i < Burst; ++i)
			{
				if (i % 3 == 0)
				{
					float Best = -1;
					for (int k = 0; k < 5; ++k)
					{
						const FPt P = Spawns[G() % Spawns.size()]; float D = 1100;
						for (FHero& A : H) D = std::min(D, Dist(P, A.Pos));
						if (D > Best) { Best = D; Base = P; }
					}
				}
				auto F = std::make_unique<FFoe>();
				F->Kind = Queue.back(); Queue.pop_back();
				const FKind& K = Kinds[F->Kind]; FBody& B = F->B;
				B.R = K.R; B.bRanged = K.bRanged; B.Keep = K.Range * (K.bRanged ? .7f : .85f); B.Yaw = U(G, -3, 3);
				B.Pos = M.Safe({ Base.X + U(G, -250, 250), Base.Y + U(G, -250, 250) }, K.R + 5);
				B.T = RollTemper(G()); if (U(G, 0, 1) < .12f) B.T.Mood = EMood::Distrait;
				F->Cd = U(G, .5f, 1.5f); F->Hp = K.Hp * HpMul;
				Foes.push_back(std::move(F));
			}
		}
		std::vector<FPt> Want(Foes.size());
		if ((PlanCd -= Dt) <= 0)
		{
			PlanCd = .13f;
			std::vector<FBody*> P; for (auto& F : Foes) { F->B.bBusy = F->Wind > 0; P.push_back(&F->B); }
			std::vector<FPrey> Prey; for (int i = 0; i < Heroes; ++i) Prey.push_back({ i, H[i].Pos });
			Plan(P, Prey, M, T, .13f);
		}
		for (size_t i = 0; i < Foes.size(); ++i) if (Foes[i]->Wind <= 0) Want[i] = Move(Foes[i]->B, M, Nav, Dt);
		for (size_t i = 0; i < Foes.size(); ++i)
		{
			FFoe& F = *Foes[i]; const FKind& K = Kinds[F.Kind];
			const float Ac = std::min(1.f, 8 * Dt), Sp = K.Speed * F.B.T.Speed;
			F.V.X += (Want[i].X * Sp - F.V.X) * Ac; F.V.Y += (Want[i].Y * Sp - F.V.Y) * Ac;
			const float S = std::hypot(F.V.X, F.V.Y) * Dt, An = std::atan2(F.V.Y, F.V.X);
			if (S > .05f) for (float O : { 0.f, .4f, -.4f, .8f, -.8f, 1.2f, -1.2f, 1.45f, -1.45f })
			{
				const FPt Q{ F.B.Pos.X + std::cos(An + O) * S * std::cos(O), F.B.Pos.Y + std::sin(An + O) * S * std::cos(O) };
				if (!Free(Q, F.B.R)) continue;
				bool bHit = false;
				for (size_t j = 0; j < Foes.size() && !bHit; ++j) if (j != i)
				{
					const float D = Dist(Q, Foes[j]->B.Pos); bHit = D < F.B.R + Foes[j]->B.R && D < Dist(F.B.Pos, Foes[j]->B.Pos);
				}
				if (!bHit) { F.B.Pos = Q; break; }
			}
			int Tg = 0; for (int h = 1; h < Heroes; ++h) if (Dist(H[h].Pos, F.B.Pos) < Dist(H[Tg].Pos, F.B.Pos)) Tg = h;
			const float D = Dist(H[Tg].Pos, F.B.Pos);
			if (F.B.T.Mood == EMood::Chasse) F.B.Yaw = std::atan2(H[Tg].Pos.Y - F.B.Pos.Y, H[Tg].Pos.X - F.B.Pos.X);
			F.Cd -= Dt;
			if (F.Wind > 0) { if ((F.Wind -= Dt) <= 0) { F.Cd = K.Cd * F.B.T.Cooldown; Struck(F.B); if (U(G, 0, 1) > Dodge && D < K.Range + 90) Lost += K.Dmg * DmgMul; } }
			else if (F.B.T.Mood == EMood::Chasse && F.Cd <= 0 && D <= K.Range + 34 && (!K.bRanged || Clear(M, F.B.Pos, H[Tg].Pos))) F.Wind = K.Windup;
		}
		// attaque de base sur le plus proche, et un sort de zone de temps en temps
		for (FHero& A : H)
		{
			A.Hit -= Dt; A.Burst -= Dt;
			int Best = -1; float Bd = 800;
			for (size_t i = 0; i < Foes.size(); ++i) if (Dist(Foes[i]->B.Pos, A.Pos) < Bd) { Bd = Dist(Foes[i]->B.Pos, A.Pos); Best = int(i); }
			if (Best < 0) continue;
			const FPt C = Foes[Best]->B.Pos;
			if (A.Hit <= 0) { A.Hit = .6f; Foes[Best]->Hp -= HeroHit * Pow; Foes[Best]->B.bHurt = true; }
			if (A.Burst <= 0) { A.Burst = 2.8f; for (auto& F : Foes) if (Dist(F->B.Pos, C) < 380) { F->Hp -= HeroBurst * 1.4f * Pow; F->B.bHurt = true; } }
		}
		for (size_t i = 0; i < Foes.size();)
		{
			if (Foes[i]->Hp > 0) { ++i; continue; }
			Foes.erase(Foes.begin() + long(i));
		}
		Peak = std::max(Peak, int(Foes.size()));
		if (!Foes.empty()) { for (FHero& A : H) for (auto& F : Foes) Near += Dist(F->B.Pos, A.Pos) < 700; NearN += Heroes; }
	}
	Out.Time += T; Out.Peak += Peak; Out.Near += Near / std::max(1., NearN); Out.Lost += Lost / Heroes * Base / ArcBalance::HeroLife(Base, Level, Tu);
}

/** Tours complètes, moyennées. Rows[1..25]. Le boss n'est pas joué : Power y est la force des héros divisée par sa vie en plus. */
static std::vector<FRow> Tower(const ArcBalance::FTuning& T, int Heroes, int Seeds, bool bCombat)
{
	const int P = ArcBalance::RoundsPerFloor, Jobs = 5 * P * Seeds;
	std::vector<FRow> Each(Jobs), Out(5 * P + 1);
	std::atomic<int> Next{ 0 };
	auto Work = [&] { for (int k; (k = Next++) < Jobs;) if (const int R = k % (5 * P) + 1; R % P) Fight(T, unsigned(k / (5 * P) + 1) * 101, R, Heroes, Each[k], bCombat); };
	if (bCombat) { std::vector<std::thread> Th; for (unsigned t = 0; t < std::max(1u, std::thread::hardware_concurrency()); ++t) Th.emplace_back(Work); for (auto& X : Th) X.join(); }
	else Work();
	for (int k = 0; k < Jobs; ++k) for (double FRow::* F : { &FRow::Foes, &FRow::Time, &FRow::Peak, &FRow::Near, &FRow::Lost, &FRow::Level, &FRow::Power }) Out[k % (5 * P) + 1].*F += Each[k].*F / Seeds;
	for (int F = 1; F <= 5; ++F) { const int L = 1 + F * (P - 1); Out[F * P].Level = L; Out[F * P].Power = Force(L, T) / ArcBalance::LateHealth(F * P, T); }
	return Out;
}

static void Print(const std::vector<FRow>& A)
{
	printf("salle  ennemis duree(s)  pic  autour  vie perdue  niveau  force\n");
	for (int R = 1; R < int(A.size()); ++R) if (R % ArcBalance::RoundsPerFloor) printf("%d-%d %9.0f %8.0f %5.0f %6.1f %10.0f %8.0f %7.2f\n", 1 + R / ArcBalance::RoundsPerFloor, R % ArcBalance::RoundsPerFloor, A[R].Foes, A[R].Time, A[R].Peak, A[R].Near, A[R].Lost, A[R].Level, A[R].Power);
}

/**
 * Pénalités (0 : parfait) par rapport à la référence. Les deux premiers étages gardent 20 à 35 % d'ennemis en moins et sont
 * plus doux ; le haut de la tour garde ses ennemis, sans coûter plus de vie qu'avant ; les boss, réglés sur la force d'avant, durent autant.
 */
static double Judge(const FRef (&A)[5], const std::vector<FRow>& B, bool bCombat, bool bSay = false)
{
	auto Over = [](double X, double Lo, double Hi) { return std::max({ 0., Lo - X, X - Hi }); };
	const int P = ArcBalance::RoundsPerFloor;
	double S = 0;
	for (int F = 0; F < 5; ++F)
	{
		auto Sum = [&](double FRow::* M) { double X = 0; for (int R = F * P + 1; R < (F + 1) * P; ++R) X += B[R].*M; return X; };
		const double Foes = Sum(&FRow::Foes) / A[F].Foes, Boss = B[(F + 1) * P].Power / A[F].Power;
		S += 20 * Over(Foes, F < 3 ? .65 : .8, F < 2 ? .8 : F == 2 ? .9 : 1.05) + 12 * Over(Boss, .95, 1.1);
		if (!bCombat) continue;
		const double Time = Sum(&FRow::Time) / A[F].Time, Lost = Sum(&FRow::Lost) / A[F].Lost;
		S += 8 * Over(Time, .6, F < 2 ? 1. : 1.15) + 4 * Over(Lost, .5, F < 2 ? .85 : 1.); // le mage tombait trop en haut
		if (bSay) printf("  etage %d : ennemis %+.0f %%, duree %+.0f %%, vie perdue %+.0f %%, force devant le boss %+.0f %%\n", F + 1, 100 * (Foes - 1), 100 * (Time - 1), 100 * (Lost - 1), 100 * (Boss - 1));
	}
	for (int R = 2; R < 5 * P; ++R) if (R % P > 1) S += .6 * Over(B[R].Foes - B[R - 1].Foes, 0, 4);
	return S;
}

struct FKnob { const char* Name; float ArcBalance::FTuning::* P; float Min, Max, Step, Grain; };
static const FKnob Knobs[] = {
	{ "RoomShare", &ArcBalance::FTuning::RoomShare, .6f, 1.f, .05f, .05f }, { "LevelDamage", &ArcBalance::FTuning::LevelDamage, 0, .06f, .01f, .01f },
	{ "LateHealth", &ArcBalance::FTuning::LateHealth, 1, 1.15f, .01f, .005f }, { "LateFrom", &ArcBalance::FTuning::LateFrom, 1, 14, 1, 1 },
	{ "AliveFirst", &ArcBalance::FTuning::AliveFirst, 8, 18, 2, 1 }, { "AliveLast", &ArcBalance::FTuning::AliveLast, 12, 20, 2, 1 } };
static void Say(const ArcBalance::FTuning& T) { for (const FKnob& K : Knobs) printf(" %s %.3g", K.Name, T.*K.P); printf("\n"); }

int main(int Argc, char** Argv)
{
	if (Argc < 2 || strcmp(Argv[1], "grimper"))
	{
		int i = 0;
		for (int H : { 1, 2, 4 }) { const auto B = Tower(ArcBalance::Game, H, 12, true); printf("\n=== %d heros\n", H); Print(B); printf("  note %.2f\n", Judge(Refs[i++], B, true, true)); }
		return 0;
	}
	// hill climb : la formule seule d'abord (instantané), depuis plusieurs départs, puis de vrais combats pour départager
	const int Party[] = { 1, 4 }, At[] = { 0, 2 };
	auto Score = [&](const ArcBalance::FTuning& T, bool bCombat, bool bSay = false) { double S = 0; for (int i = 0; i < 2; ++i) S += Judge(Refs[At[i]], Tower(T, Party[i], bCombat ? 6 : 24, bCombat), bCombat, bSay); return S; };
	std::mt19937 G(7); auto U = [&](float A, float B) { return A + (B - A) * (G() / 4294967296.f); };
	auto Vary = [&](ArcBalance::FTuning T, int Num) { for (int n = 1 + int(G() % 2); n--;) { const FKnob& K = Knobs[G() % Num]; T.*K.P = std::clamp(std::round((T.*K.P + U(-2, 2) * K.Step) / K.Grain) * K.Grain, K.Min, K.Max); } return T; };
	std::vector<std::pair<double, ArcBalance::FTuning>> Peaks; int Tried = 0, Fought = 0;
	for (int Start = 0; Start < 5; ++Start)
	{
		ArcBalance::FTuning T;
		if (Start) for (int k = 0; k < 4; ++k) T.*Knobs[k].P = U(Knobs[k].Min, Knobs[k].Max);
		double S = Score(T, false); const double S0 = S;
		for (int i = 0; i < 200; ++i) { const auto N = Vary(T, 4); const double Q = Score(N, false); ++Tried; if (Q < S) { S = Q; T = N; } }
		printf("depart %d : %.1f -> %.2f :", Start + 1, S0, S); Say(T); Peaks.push_back({ S, T });
	}
	std::sort(Peaks.begin(), Peaks.end(), [](auto& A, auto& B) { return A.first < B.first; });
	ArcBalance::FTuning Best = Peaks[0].second; double S = 1e9;
	for (int i = 0; i < 3; ++i) { const double R = Score(Peaks[i * 2].second, true); ++Fought; if (R < S) { S = R; Best = Peaks[i * 2].second; } }
	const int Extra = Argc > 2 ? atoi(Argv[2]) : 16;
	for (int i = 0; i < Extra; ++i) { const auto N = Vary(Best, 6); if (Score(N, false) > S) continue; const double R = Score(N, true); ++Fought; if (R < S) { printf("  mieux : %.2f -> %.2f\n", S, R); S = R; Best = N; } }
	printf("%d versions comparees, %d en combat. Retenue (%.2f) :", Tried, Fought, S); Say(Best); Score(Best, true, true);
	return 0;
}
