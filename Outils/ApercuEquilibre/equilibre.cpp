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

struct FKind { const char* Name; float R, Hp, Speed, Dmg, Range, Windup, Cd; bool bRanged; int XP; int MinRound; float W; };
static const FKind Kinds[] = {   // mêmes valeurs que ArcMonster.cpp, et que la table de RollKind dans ArcGameMode.cpp
	{ "gobelin", 32, 60, 470, 10, 170, .4f, 1.1f, false, 10, 1, 10 }, { "squelette", 34, 50, 380, 12, 1500, .6f, 2.2f, true, 12, 2, 6 },
	{ "follet", 30, 40, 420, 10, 1100, .5f, 2.f, true, 14, 2, 4 }, { "mutant", 40, 95, 430, 12, 950, .55f, 2.f, true, 16, 3, 5 },
	{ "anguille", 36, 85, 520, 14, 200, .4f, 1.4f, false, 16, 3, 4 }, { "armure", 42, 170, 340, 18, 220, .6f, 1.6f, false, 22, 4, 4 },
	{ "ogre", 75, 360, 330, 34, 300, .95f, 2.6f, false, 45, 6, 1.5f } };
static const int BossXP[] = { 200, 200, 45, 45, 400 };

// Réglé pour retrouver l'essai du 23 décembre en jeu (robot seul, manches 2, 3, 5, 6, 7 : 357 s, environ 3 500 points de vie perdus)
static float HeroHit = 11.f, HeroBurst = 11.f, Dodge = 0.8f, OldCard = 0.06f, NewCard = 0.12f; // force gagnée par carte : avant, et avec les vraies améliorations de sorts

enum class ESet { Avant, Manches, Salles };
struct FRules
{
	ESet Set = ESet::Salles;   // Avant : règles d'origine ; Manches : version du 24 décembre, trois manches par étage ; Salles : ArcBalanceCore.h
	ArcBalance::FTuning T;
	int PerFloor() const { return Set == ESet::Salles ? ArcBalance::RoundsPerFloor : 4; }
	float Alone(int R) const { return ArcBalance::FoesAlone(float(R), T); }
	int Count(int R, int H) const
	{
		if (Set == ESet::Avant) return std::min(8 + R * 4, 44) + 3 * (H - 1);
		if (Set == ESet::Salles) return ArcBalance::FoeCount(R, H, T);
		return int(std::lround(Alone(R) + (1.75f + 2.f * ArcBalance::Climb(float(R))) * (H - 1)));
	}
	bool Ogre(int R) const { return Set == ESet::Salles ? ArcBalance::HasOgre(R) : R % 4 == 3 || R >= 7; }
	float XP(int B, int R, int H) const { return Set == ESet::Avant ? float(B) : Set == ESet::Manches ? std::round(B * Alone(R) / Count(R, H)) : 0.f; } // Salles : un niveau à la fin de chaque salle
	int Need(int L) const { return Set == ESet::Avant ? 50 + 35 * (L - 1) : 110 + 80 * (L - 1); }
	float Damage(int L) const { return Set == ESet::Avant ? (1.f + .05f * (L - 1)) * (1 + OldCard * (L - 1)) : (Set == ESet::Manches ? 1.f + .05f * (L - 1) : ArcBalance::LevelDamage(L, T)) * std::pow(1 + NewCard, float(L - 1)); }
	float Health(int R, int H) const { return Set == ESet::Salles ? ArcBalance::FoeHealth(R, H, T) : (1 + .16f * (R - 1)) * (1 + .3f * (H - 1)); }
	float Hurt(int R) const { return Set == ESet::Salles ? ArcBalance::FoeDamage(R) : 1 + .06f * (R - 1); }
	int Burst(int H) const { return Set == ESet::Salles ? ArcBalance::Burst(H) : 5 + H; }
	int Cap(int R, int H) const { return Set == ESet::Salles ? ArcBalance::MaxAlive(R, H) : 40; }
	float Late(int R) const { return Set == ESet::Salles ? ArcBalance::LateHealth(R, T) : 1.f; }
};

struct FRow { double Foes = 0, Time = 0, Peak = 0, Near = 0, Lost = 0, Levels = 0, Level = 0, Power = 0; };   // une manche, en moyenne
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

/** Un combat complet. Lost : vie perdue par héros. */
static void Fight(const FRules& Ru, unsigned Seed, int Round, int Heroes, int& Level, float& XP, FRow& Out, bool bCombat)
{
	constexpr float Dt = 1.f / 15;
	const int Floor = 1 + (Round - 1) / Ru.PerFloor();
	std::mt19937 Gk(Seed * 7 + Round);
	std::vector<int> Queue;
	const int Count = Ru.Count(Round, Heroes);
	for (int i = 0; i < Count; ++i) Queue.push_back(Roll(Gk, Ru.Set == ESet::Salles ? ArcBalance::Depth(Round) : float(Round), Floor));
	if (Ru.Ogre(Round)) Queue.push_back(6);
	const int Total = int(Queue.size()), StartLevel = Level;
	auto Gain = [&](int Kind) { XP += Ru.XP(Kinds[Kind].XP, Round, Heroes); while (Ru.Set != ESet::Salles && XP >= Ru.Need(Level)) { XP -= Ru.Need(Level); ++Level; } };
	auto Done = [&] { Level += Ru.Set == ESet::Salles; Out.Foes += Total; Out.Levels += Level - StartLevel; Out.Level += Level; Out.Power += Ru.Damage(Level); };
	if (!bCombat) { for (int K : Queue) Gain(K); Done(); return; } // niveaux et effectifs seulement : instantané
	FMap M; Generate(M, Seed, Floor);
	FNav Nav; Nav.Build(M);
	std::mt19937 G(Seed * 13 + Round), Gh(Seed * 31 + Round);
	auto U = [](std::mt19937& R, float A, float B) { return A + (B - A) * (R() / 4294967296.f); };
	std::vector<FHero> H(Heroes);
	for (FHero& A : H) A.Pos = A.Way = A.Aim = M.Safe({ M.Hero.X + U(Gh, -150, 150), M.Hero.Y + U(Gh, -150, 150) }, 40);
	std::vector<std::unique_ptr<FFoe>> Foes;
	const float HpMul = Ru.Health(Round, Heroes), DmgMul = Ru.Hurt(Round);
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
					FPt To{ U(Gh, -1500, 1500), U(Gh, -1500, 1500) }; float Bd = 1e9f; FPt Best = To;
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
					if (M.Free(Q.X, Q.Y, 34)) { A.Pos = Q; break; }
				}
				if (Dist(A.Pos, A.Way) < 60) A.Rest = U(Gh, 2.5f, 5.f);
			}
		}
		Spawn -= Dt;
		if (Spawn <= 0 && !Queue.empty())
		{
			Spawn = 3;
			FPt Base{};
			const int Burst = std::min({ Ru.Burst(Heroes), int(Queue.size()), std::max(0, Ru.Cap(Round, Heroes) - int(Foes.size())) });
			for (int i = 0; i < Burst; ++i)
			{
				if (i % 3 == 0)
				{
					float Best = -1;
					for (int k = 0; k < 5; ++k)
					{
						const FPt P = M.Spawns[G() % M.Spawns.size()]; float D = 1100;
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
				if (!M.Free(Q.X, Q.Y, F.B.R)) continue;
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
		const float Pow = Ru.Damage(Level);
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
			Gain(Foes[i]->Kind);
			Foes.erase(Foes.begin() + long(i));
		}
		Peak = std::max(Peak, int(Foes.size()));
		if (!Foes.empty()) { for (FHero& A : H) for (auto& F : Foes) Near += Dist(F->B.Pos, A.Pos) < 700; NearN += Heroes; }
	}
	Done(); Out.Time += T; Out.Peak += Peak; Out.Near += Near / std::max(1., NearN); Out.Lost += Lost / Heroes;
}

/** Tours complètes, moyennées. Rows[1..5 étages x manches]. Le boss n'est pas joué ; Power y est la force des héros divisée par sa vie en plus. */
static std::vector<FRow> Tower(const FRules& Ru, int Heroes, int Seeds, bool bCombat)
{
	const int P = Ru.PerFloor(), Rounds = 5 * P;
	std::vector<std::vector<FRow>> Each(Seeds, std::vector<FRow>(Rounds + 1));
	std::atomic<int> Next{ 0 };
	std::vector<std::thread> Th;
	for (unsigned t = 0; t < std::max(1u, std::thread::hardware_concurrency()); ++t) Th.emplace_back([&] {
		for (int s; (s = Next++) < Seeds;)
		{
			int Level = 1; float XP = 0;
			for (int R = 1; R <= Rounds; ++R)
			{
				FRow& O = Each[s][R];
				if (R % P) { Fight(Ru, unsigned(s + 1) * 101, R, Heroes, Level, XP, O, bCombat); continue; }
				const int From = Level; O.Power = Ru.Damage(Level) / Ru.Late(R); O.Foes = 5 + Heroes;
				if (Ru.Set != ESet::Salles)
				{
					XP += (4 + Heroes) * Ru.XP(10, R, Heroes) + Ru.XP(Ru.Set == ESet::Avant && R == 4 ? 300 : BossXP[R / P - 1], R, Heroes);
					while (XP >= Ru.Need(Level)) { XP -= Ru.Need(Level); ++Level; }
				}
				O.Levels = Level - From; O.Level = Level;
			}
		} });
	for (auto& X : Th) X.join();
	std::vector<FRow> Out(Rounds + 1);
	for (int R = 1; R <= Rounds; ++R) for (auto& E : Each) for (double FRow::* F : { &FRow::Foes, &FRow::Time, &FRow::Peak, &FRow::Near, &FRow::Lost, &FRow::Levels, &FRow::Level, &FRow::Power }) Out[R].*F += E[R].*F / Seeds;
	return Out;
}

static double Sum(const std::vector<FRow>& A, int Floor, double FRow::* F) { const int P = int(A.size() - 1) / 5; double S = 0; for (int R = Floor * P + 1; R < (Floor + 1) * P; ++R) S += A[R].*F; return S; }

static void Print(const std::vector<FRow>& A)
{
	const int P = int(A.size() - 1) / 5;
	printf("manche ennemis duree(s)  pic  autour  vie perdue  niveaux  niveau  puissance\n");
	for (int R = 1; R <= 5 * P; ++R) printf("%4d%s %7.0f %8.0f %5.0f %6.1f %10.0f %9.1f %7.1f %9.2f\n", R, R % P ? "  " : " B", A[R].Foes, A[R].Time, A[R].Peak, A[R].Near, A[R].Lost, A[R].Levels, A[R].Level, A[R].Power);
}

/**
 * Pénalités (0 : parfait), par rapport à la partie du 23 décembre (A). Les deux premiers étages gardent 20 à 35 % d'ennemis
 * en moins et sont plus doux ; le haut de la tour reste aussi dur ; les boss, réglés sur la force d'avant, durent autant.
 */
static double Judge(const std::vector<FRow>& A, const std::vector<FRow>& B, bool bCombat, bool bSay = false)
{
	auto Over = [](double X, double Lo, double Hi) { return std::max({ 0., Lo - X, X - Hi }); };
	const int Pa = int(A.size() - 1) / 5, Pb = int(B.size() - 1) / 5;
	double S = 0;
	for (int F = 0; F < 5; ++F)
	{
		const double Foes = Sum(B, F, &FRow::Foes) / Sum(A, F, &FRow::Foes), Boss = B[(F + 1) * Pb].Power / A[(F + 1) * Pa].Power;
		S += 20 * Over(Foes, F < 2 ? .65 : F == 2 ? .65 : .8, F < 2 ? .8 : F == 2 ? .9 : 1.05) + 12 * Over(Boss, .95, 1.1);
		if (!bCombat) continue;
		const double Time = Sum(B, F, &FRow::Time) / Sum(A, F, &FRow::Time), Lost = Sum(B, F, &FRow::Lost) / Sum(A, F, &FRow::Lost);
		S += 8 * Over(Time, .6, F < 2 ? 1. : 1.15) + 4 * Over(Lost, F < 2 ? .5 : .75, F < 2 ? .85 : 1.05);
		if (bSay) printf("  etage %d : ennemis %+.0f %%, duree %+.0f %%, vie perdue %+.0f %%, force devant le boss %+.0f %%\n", F + 1, 100 * (Foes - 1), 100 * (Time - 1), 100 * (Lost - 1), 100 * (Boss - 1));
	}
	for (size_t R = 2; R < B.size(); ++R) if (R % Pb > 1) S += .6 * Over(B[R].Foes - B[R - 1].Foes, 0, 4);
	return S;
}

struct FKnob { const char* Name; float ArcBalance::FTuning::* P; float Min, Max, Step, Grain; };
static const FKnob Knobs[] = {
	{ "RoomShare", &ArcBalance::FTuning::RoomShare, .6f, 1.f, .05f, .05f }, { "LevelDamage", &ArcBalance::FTuning::LevelDamage, 0, .06f, .01f, .01f },
	{ "LateHealth", &ArcBalance::FTuning::LateHealth, 1, 1.15f, .01f, .005f }, { "LateFrom", &ArcBalance::FTuning::LateFrom, 1, 14, 1, 1 } };
static void Say(const ArcBalance::FTuning& T) { for (const FKnob& K : Knobs) printf(" %s %.3g", K.Name, T.*K.P); printf("\n"); }

int main(int Argc, char** Argv)
{
	const std::string Mode = Argc > 1 ? Argv[1] : "comparer";
	FRules Old, Mid; Old.Set = ESet::Avant; Mid.Set = ESet::Manches;
	if (Mode == "calibrer")
	{
		const auto A = Tower(Old, 1, 24, true); double T = 0, L = 0;
		for (int R : { 2, 3, 5, 6, 7 }) { T += A[R].Time; L += A[R].Lost; }
		printf("manches 2, 3, 5, 6, 7, un heros : %.0f s, %.0f points de vie perdus\n", T, L);
		return 0;
	}
	if (Mode == "comparer")
	{
		for (int H : { 1, 2, 4 })
		{
			const auto A = Tower(Old, H, 8, true), M = Tower(Mid, H, 8, true), B = Tower(FRules(), H, 8, true);
			printf("\n=== %d heros, salles\n", H); Print(B);
			printf("--- 3 manches par etage, par rapport a avant : %.2f\n", Judge(A, M, true, true)); printf("--- salles, par rapport a avant : %.2f\n", Judge(A, B, true, true));
		}
		return 0;
	}
	// hill climb : la formule seule d'abord (instantané), depuis plusieurs départs, puis de vrais combats pour départager
	const int Party[] = { 1, 4 };
	std::vector<std::vector<FRow>> Fast, Full;
	for (int H : Party) { Fast.push_back(Tower(Old, H, 24, false)); Full.push_back(Tower(Old, H, 4, true)); }
	auto Score = [&](const ArcBalance::FTuning& T, bool bCombat, bool bSay = false) { FRules R; R.T = T; double S = 0; for (int i = 0; i < 2; ++i) S += Judge(bCombat ? Full[i] : Fast[i], Tower(R, Party[i], bCombat ? 4 : 24, bCombat), bCombat, bSay); return S; };
	std::mt19937 G(7); auto U = [&](float A, float B) { return A + (B - A) * (G() / 4294967296.f); };
	auto Vary = [&](ArcBalance::FTuning T) { for (int n = 1 + int(G() % 2); n--;) { const FKnob& K = Knobs[G() % 4]; T.*K.P = std::clamp(std::round((T.*K.P + U(-2, 2) * K.Step) / K.Grain) * K.Grain, K.Min, K.Max); } return T; };
	std::vector<std::pair<double, ArcBalance::FTuning>> Peaks; int Tried = 0, Fought = 0;
	for (int Start = 0; Start < 5; ++Start)
	{
		ArcBalance::FTuning T;
		if (Start) for (const FKnob& K : Knobs) T.*K.P = U(K.Min, K.Max);
		double S = Score(T, false); const double S0 = S;
		for (int i = 0; i < 200; ++i) { const auto N = Vary(T); const double Q = Score(N, false); ++Tried; if (Q < S) { S = Q; T = N; } }
		printf("depart %d : %.1f -> %.2f :", Start + 1, S0, S); Say(T); Peaks.push_back({ S, T });
	}
	ArcBalance::FTuning Best; double S = 1e9;
	for (auto& P : Peaks) { const double R = Score(P.second, true); ++Fought; if (R < S) { S = R; Best = P.second; } }
	for (int i = 0; i < 12; ++i) { const auto N = Vary(Best); const double R = Score(N, true); ++Fought; if (R < S) { printf("  mieux : %.2f -> %.2f\n", S, R); S = R; Best = N; } }
	printf("%d versions comparees, %d en combat. Retenue (%.2f) :", Tried, Fought, S); Say(Best); Score(Best, true, true);
	return 0;
}
