// Compare des versions de la parade sans Unreal : des joueurs simulés, du débutant à l'expert, se battent contre des vagues
// (vraies règles de la parade, vraies places des ennemis, valeurs d'ArcMonster.cpp), puis une montée vers la meilleure version.
//   g++ -O2 -std=c++17 -pthread -I../../Source/Arcanes verif.cpp ../../Source/Arcanes/Arc{Guard,Pack,Map}Core.cpp -o verif
//   ./verif            les réglages du jeu, joueur par joueur
//   ./verif concepts   trois façons de faire, chacune à ses réglages de départ
//   ./verif monte      cherche de meilleurs réglages, à partir de plusieurs départs
#include "ArcGuardCore.h"
#include "ArcPackCore.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
#include <memory>
#include <mutex>
#include <random>
#include <string>
#include <thread>
using namespace ArcMap;
using namespace ArcPack;

struct FKind { float R, Hp, Speed, Range, Windup, Cooldown, Damage, Proj, Size, AoE, Armor; bool bRanged; };
static const FKind Kinds[] = {
	{ 32, 60, 470, 170, .4f, 1.1f, 10, 0, 0, 0, 0, false }, { 34, 50, 380, 1500, .6f, 2.2f, 12, 1500, 14, 0, 0, true },
	{ 42, 170, 340, 220, .6f, 1.6f, 18, 0, 0, 0, .3f, false }, { 30, 40, 420, 1100, .5f, 2.f, 10, 1100, 26, 0, 0, true }, { 75, 360, 330, 300, .95f, 2.6f, 34, 0, 0, 330, 0, false } };

enum EStyle { Sans, Debutant, Moyen, Bon, Tortue, Marteleur, NbStyles };
static const char* StyleNames[] = { "sans parade", "debutant", "moyen", "tres bon", "tortue", "marteleur" };
struct FHuman { float Try, Late, Spread; };  // part des coups qu'il essaie de parer, avance visée, imprécision (s)
static const FHuman Humans[] = { { 0, 0, 0 }, { .55f, .13f, .13f }, { .75f, .11f, .075f }, { .92f, .10f, .04f }, { 0, 0, 0 }, { 0, 0, 0 } };

struct FFoe { FBody B; int Kind; FPt V; float Cd, Wind = 0, Hp, Stun = 0, Mark = 0; FPt Lock; int Id; };
struct FShot { FPt P, V; float Dmg, Size, Life = 3; int From; bool bMine = false; bool bSeen = false; };
struct FStat { double Taken = 0, Time = 0, Parry = 0, Block = 0, Break = 0, Through = 0, Up = 0; int N = 0;
	void Add(const FStat& O) { Taken += O.Taken; Time += O.Time; Parry += O.Parry; Block += O.Block; Break += O.Break; Through += O.Through; Up += O.Up; N += O.N; } };
static float Dist(FPt A, FPt B) { return std::hypot(A.X - B.X, A.Y - B.Y); }
static float Deg(FPt D, float Yaw) { return std::remainder(std::atan2(D.Y, D.X) - Yaw, 6.2831853f) * 57.29578f; }

// Les maps sont les mêmes pour chaque version essayée : on ne les construit qu'une fois.
struct FWorld { FMap M; FNav Nav; };
static const FWorld& Worlds(unsigned Seed)
{
	static std::map<unsigned, std::unique_ptr<FWorld>> All; static std::mutex Lock;
	std::lock_guard<std::mutex> L(Lock); auto& W = All[Seed];
	if (!W) { W = std::make_unique<FWorld>(); Generate(W->M, Seed, 1 + int(Seed % 4)); W->Nav.Build(W->M); }
	return *W;
}

static FStat Wave(unsigned Seed, EStyle Style, const ArcGuard::FTuning& R)
{
	const FWorld& World = Worlds(Seed); const FMap& M = World.M; FNav Nav = World.Nav;
	std::mt19937 Rg(Seed * 13 + 5), Rh(Seed * 77 + unsigned(Style));
	auto U = [&](std::mt19937& G, float A, float B) { return A + (B - A) * (G() / 4294967296.f); };
	std::normal_distribution<float> Gauss;
	std::vector<std::unique_ptr<FFoe>> Foes;
	std::vector<FShot> Shots;
	FPt Hero = M.Safe(M.Hero, 40), Aim = Hero;
	ArcGuard::FGuard G;
	const FHuman& Hu = Humans[Style];
	constexpr float Dt = 1.f / 60, MaxHp = 260;
	float Rage = 100, Cd = 0, Cast = 0, Stun = 0, Yaw = 0, SteerCd = 0, PlanCd = 0, Spawn = .5f, PressAt = 1e9f, DropAt = 1e9f;
	int Queue = 16, NextId = 0;
	FStat S; S.N = 1;
	auto Hit = [&](FFoe* By, FPt From, float Dmg, bool bShot) -> bool // vrai : paré
	{
		const FPt Src = By && !bShot ? By->B.Pos : From;
		switch (Style == Sans || Stun > 0 || Cast > 0 ? ArcGuard::EResult::Passe : G.Receive(S.Time, Deg({ Src.X - Hero.X, Src.Y - Hero.Y }, Yaw), Dmg / MaxHp, Rage, 100, R))
		{
		case ArcGuard::EResult::Pare: ++S.Parry; if (By && !bShot) { By->Stun = R.Stun; By->Wind = 0; By->Mark = 3; } return true;
		case ArcGuard::EResult::Bloque: ++S.Block; S.Taken += Dmg * R.Leak; return false;
		case ArcGuard::EResult::Brise: ++S.Break; S.Taken += Dmg * R.Leak; Stun = R.BreakStun; return false;
		default: ++S.Through; S.Taken += Dmg; return false;
		}
	};
	auto Plan1 = [&](float Impact) // le joueur voit venir un coup et décide quand appuyer
	{
		if (Style < Debutant || Style > Bon || U(Rh, 0, 1) > Hu.Try) return;
		const float At = float(S.Time) + std::max(.08f, Impact - Hu.Late + Hu.Spread * Gauss(Rh));
		if (At < PressAt || PressAt > 1e8f) PressAt = At;
	};
	for (; S.Time < (Style >= Tortue ? 40 : 150) && (Queue || !Foes.empty()); S.Time += Dt)
	{
		Spawn -= Dt;
		if (Spawn <= 0 && Queue)
		{
			Spawn = 3.5f; FPt Base{};
			for (int i = 0, n = std::min(4, Queue); i < n; ++i, --Queue)
			{
				if (!i) { float Best = -1; for (int k = 0; k < 5; ++k) { const FPt P = M.Spawns[Rg() % M.Spawns.size()]; const float D = std::min(1100.f, Dist(P, Hero)); if (D > Best) { Best = D; Base = P; } } }
				auto F = std::make_unique<FFoe>(); const float K = U(Rg, 0, 1);
				F->Kind = Queue == 1 ? 4 : K < .5f ? 0 : K < .72f ? 1 : K < .85f ? 2 : 3; F->Id = NextId++;
				const FKind& D = Kinds[F->Kind]; FBody& B = F->B;
				B.R = D.R; B.bRanged = D.bRanged; B.Keep = D.Range * (D.bRanged ? .7f : .85f); B.T = RollTemper(Rg()); B.bHurt = true;
				B.Pos = M.Safe({ Base.X + U(Rg, -250, 250), Base.Y + U(Rg, -250, 250) }, D.R + 5); F->Cd = U(Rg, .5f, 1.5f); F->Hp = D.Hp;
				Foes.push_back(std::move(F));
			}
		}
		// ----- héros -----
		Rage = std::min(100.f, Rage + 12 * Dt); Cd -= Dt; Stun = std::max(0.f, Stun - Dt);
		FFoe* Near = nullptr; float Nd = 1e9f; bool bThreat = false; FPt Danger{}; float Soon = 1e9f;
		for (auto& F : Foes)
		{
			const float D = Dist(F->B.Pos, Hero) - F->B.R; if (D < Nd) { Nd = D; Near = F.get(); }
			if (F->Wind > 0 && !Kinds[F->Kind].bRanged && F->Wind < Soon) { Soon = F->Wind; Danger = F->B.Pos; bThreat = true; }
		}
		for (auto& P : Shots) if (!P.bMine)
		{
			const float D = Dist(P.P, Hero), T = D / std::hypot(P.V.X, P.V.Y);
			if (T < .7f && !P.bSeen) { P.bSeen = true; Plan1(T); }
			if (T < Soon && T < .6f) { Soon = T; Danger = P.P; bThreat = true; }
		}
		const bool bCan = Stun <= 0 && Style != Sans;
		bool bWant = G.IsHeld();
		if (Style >= Debutant && Style <= Bon) { if (S.Time >= PressAt) { bWant = true; PressAt = 1e9f; DropAt = float(S.Time) + .32f; if (G.IsHeld()) G.Release(); } else if (S.Time >= DropAt) { bWant = false; DropAt = 1e9f; } }
		else if (Style == Tortue) bWant = bThreat;
		else if (Style == Marteleur) bWant = bThreat && std::fmod(S.Time, .22) < .14;
		if (!bCan) bWant = false;
		if (bWant && !G.IsHeld()) { G.Press(S.Time, R); Cast = 0; }
		else if (!bWant && G.IsHeld()) G.Release();
		const bool bUp = G.IsHeld(); S.Up += bUp * Dt;
		if (bUp && bThreat) Yaw = std::atan2(Danger.Y - Hero.Y, Danger.X - Hero.X);
		if (Near && Stun <= 0)
		{
			if (!bUp) Yaw = std::atan2(Near->B.Pos.Y - Hero.Y, Near->B.Pos.X - Hero.X);
			if (Cast > 0) { if ((Cast -= Dt) <= 0) for (size_t i = 0; i < Foes.size();) { FFoe& F = *Foes[i]; const FPt D{ F.B.Pos.X - Hero.X, F.B.Pos.Y - Hero.Y }; if (std::hypot(D.X, D.Y) - F.B.R * .5f < 300 && std::fabs(Deg(D, Yaw)) < 60) F.Hp -= 26 * (1 - Kinds[F.Kind].Armor) * (F.Mark > 0 ? 1.3f : 1.f); if (F.Hp <= 0) Foes.erase(Foes.begin() + long(i)); else ++i; } }
			else if (!bUp && Nd < 270 && Cd <= 0) { Cast = .18f; Cd = .6f; }
			else if (Nd > 200)
			{
				SteerCd -= Dt; if (SteerCd <= 0) { Aim = Nav.Steer(Hero, Near->B.Pos, 34); SteerCd = .1f; }
				const float Sp = 560 * (bUp ? R.Move : Cast > 0 ? .4f : 1.f) * Dt;
				for (float O : { 0.f, .5f, -.5f, 1.f, -1.f }) { const float A = std::atan2(Aim.Y - Hero.Y, Aim.X - Hero.X) + O; const FPt Q{ Hero.X + std::cos(A) * Sp, Hero.Y + std::sin(A) * Sp }; if (M.Free(Q.X, Q.Y, 34)) { Hero = Q; break; } }
			}
			if (Foes.empty()) continue;
		}
		// ----- ennemis -----
		PlanCd -= Dt;
		if (PlanCd <= 0) { PlanCd = .1f; std::vector<FBody*> P; for (auto& F : Foes) { F->B.bBusy = F->Wind > 0 || F->Stun > 0; P.push_back(&F->B); } Plan(P, { { 0, Hero } }, M, float(S.Time), .1f); }
		for (auto& Fp : Foes)
		{
			FFoe& F = *Fp; const FKind& D = Kinds[F.Kind]; F.Mark -= Dt;
			if (F.Stun > 0) { F.Stun -= Dt; continue; }
			F.Cd -= Dt;
			const float Hd = Dist(F.B.Pos, Hero);
			if (F.Wind > 0)
			{
				if ((F.Wind -= Dt) > 0) continue;
				F.Cd = D.Cooldown * F.B.T.Cooldown; Struck(F.B);
				if (D.bRanged) { const float A = std::atan2(Hero.Y - F.B.Pos.Y, Hero.X - F.B.Pos.X); Shots.push_back({ F.B.Pos, { std::cos(A) * D.Proj, std::sin(A) * D.Proj }, D.Damage, D.Size, 3, F.Id }); }
				else if (D.AoE > 0 ? Dist(F.Lock, Hero) < D.AoE + 17 : Hd < D.Range + 57) Hit(&F, F.B.Pos, D.Damage, false);
				continue;
			}
			const FPt W = Move(F.B, M, Nav, Dt); const float Ac = std::min(1.f, 8 * Dt);
			F.V.X += (W.X * D.Speed - F.V.X) * Ac; F.V.Y += (W.Y * D.Speed - F.V.Y) * Ac;
			const FPt Q{ F.B.Pos.X + F.V.X * Dt, F.B.Pos.Y + F.V.Y * Dt };
			bool bHit = !M.Free(Q.X, Q.Y, F.B.R) || (Dist(Q, Hero) < F.B.R + 34 && Dist(Q, Hero) < Hd);
			for (auto& O : Foes) if (O != Fp && Dist(Q, O->B.Pos) < F.B.R + O->B.R && Dist(Q, O->B.Pos) < Dist(F.B.Pos, O->B.Pos)) bHit = true;
			if (!bHit) F.B.Pos = Q;
			if (F.Cd <= 0 && Hd <= D.Range + 34 && (!D.bRanged || Clear(M, F.B.Pos, Hero)))
			{
				F.Wind = D.Windup; const float K = std::min(1.f, D.Range * .7f / std::max(1.f, Hd)); F.Lock = { F.B.Pos.X + (Hero.X - F.B.Pos.X) * K, F.B.Pos.Y + (Hero.Y - F.B.Pos.Y) * K };
				if (!D.bRanged) Plan1(D.Windup);
			}
		}
		for (size_t i = 0; i < Shots.size();)
		{
			FShot& P = Shots[i]; P.P.X += P.V.X * Dt; P.P.Y += P.V.Y * Dt; P.Life -= Dt; bool bGone = P.Life <= 0 || !M.Free(P.P.X, P.P.Y, 5);
			if (!P.bMine && Dist(P.P, Hero) < P.Size + 38)
			{
				if (Hit(nullptr, P.P, P.Dmg, true))
				{
					FFoe* To = nullptr; for (auto& F : Foes) if (F->Id == P.From) To = F.get();
					if (To) { const float A = std::atan2(To->B.Pos.Y - Hero.Y, To->B.Pos.X - Hero.X); P.V = { std::cos(A) * 2200, std::sin(A) * 2200 }; P.bMine = true; P.Life = 3; P.Dmg *= R.Reflect; } else bGone = true;
				}
				else bGone = true;
			}
			else if (P.bMine) for (size_t j = 0; j < Foes.size(); ++j) if (Dist(Foes[j]->B.Pos, P.P) < Foes[j]->B.R + P.Size) { bGone = true; Foes[j]->Hp -= P.Dmg; if (Foes[j]->Hp <= 0) Foes.erase(Foes.begin() + long(j)); break; }
			if (bGone) Shots.erase(Shots.begin() + long(i)); else ++i;
		}
	}
	return S;
}

static int Waves = 20;
struct FRun { FStat St[NbStyles]; };
static FRun Play(const ArcGuard::FTuning& R, unsigned Base = 1)
{
	static std::map<unsigned, FStat> None; // sans parade, les réglages ne changent rien
	const bool bNone = !None.count(Base * 1000 + unsigned(Waves));
	FRun Out; const int Nt = int(std::max(1u, std::thread::hardware_concurrency()));
	std::vector<FRun> Part{ size_t(Nt) }; std::vector<std::thread> Th;
	for (int t = 0; t < Nt; ++t) Th.emplace_back([&, t] { for (int i = t; i < Waves; i += Nt) for (int s = bNone ? 0 : 1; s < NbStyles; ++s) Part[size_t(t)].St[s].Add(Wave(Base + unsigned(i), EStyle(s), R)); });
	for (auto& T : Th) T.join();
	for (auto& P : Part) for (int s = 0; s < NbStyles; ++s) Out.St[s].Add(P.St[s]);
	if (bNone) None[Base * 1000 + unsigned(Waves)] = Out.St[Sans]; else Out.St[Sans] = None[Base * 1000 + unsigned(Waves)];
	return Out;
}

// Ce qu'on veut : [dégâts reçus, durée de la vague], en part du même combat sans parade.
struct FGoal { EStyle S; float Taken, Time; };
static double Hurt(const FRun& P, int S) { return S >= Tortue ? P.St[S].Taken / P.St[S].Time / (P.St[Sans].Taken / P.St[Sans].Time) : P.St[S].Taken / P.St[Sans].Taken; }
static const FGoal Goals[] = {
	{ Debutant, .65f, 1.00f },   // aide tout de suite, sans savoir bien parer
	{ Moyen, .45f, .97f },
	{ Bon, .22f, .92f },         // très fort, jamais invincible, et il gagne du temps au lieu d'en perdre
	{ Tortue, .55f, 0 },         // rester derrière son bouclier protège, moins qu'une bonne parade ; dégâts par seconde, car il ne frappe presque plus
	{ Marteleur, .90f, 0 } };// marteler la touche ne remplace pas le bon moment
static double Score(const FRun& P)
{
	double E = 0;
	for (const FGoal& G : Goals)
	{
		const double Ta = Hurt(P, G.S), Ti = G.Time > 0 ? P.St[G.S].Time / P.St[Sans].Time : 0;
		E += (Ta - G.Taken) * (Ta - G.Taken) * 4 + (Ti - G.Time) * (Ti - G.Time) * 4;
	}
	return 100 / (1 + 3 * E);
}
static void Show(const char* Name, const ArcGuard::FTuning& R, const FRun& P)
{
	printf("%s  note %.1f\n  fenetre %.2f s, arc %.0f, fuite %.2f, cout %.0f, gain %.0f, sonne %.2f s, allure %.2f, delai %.2f s\n", Name, Score(P), R.Window, R.ArcDeg, R.Leak, R.RageCost, R.ParryRage, R.Stun, R.Move, R.Retry);
	for (int s = 0; s < NbStyles; ++s) { const FStat& S = P.St[s]; printf("  %-12s degats %5.0f (%3.0f %%)  duree %4.1f s (%3.0f %%)  par vague : %4.1f pares, %4.1f bloques, %4.1f passes, %3.1f brises, bouclier %2.0f %% du temps\n", StyleNames[s], S.Taken / S.N, 100 * Hurt(P, s), S.Time / S.N, 100 * S.Time / P.St[0].Time, S.Parry / S.N, S.Block / S.N, S.Through / S.N, S.Break / S.N, 100 * S.Up / S.Time); }
	fflush(stdout);
}

int main(int Argc, char** Argv)
{
	using ArcGuard::FTuning;
	FTuning Hold; Hold.Window = 0; // tenir seulement
	FTuning Tap; Tap.Leak = 1; Tap.RageCost = 0; // le bon moment seulement
	const FTuning Both;
	const std::string Mode = Argc > 1 ? Argv[1] : "";
	if (Mode == "concepts") { Show("A. tenir le bouclier, sans parade parfaite", Hold, Play(Hold)); Show("B. parade au bon moment, sans blocage", Tap, Play(Tap)); Show("C. les deux sur la meme touche", Both, Play(Both)); return 0; }
	if (Mode != "monte") { Waves = 200; Show("Reglages du jeu (200 autres vagues)", Both, Play(Both, 5000)); return 0; }

	struct FKnob { float FTuning::*P; float Step, Lo, Hi; };
	const FKnob Knobs[] = { { &FTuning::Window, .04f, .1f, .4f }, { &FTuning::ArcDeg, 30, 120, 300 }, { &FTuning::Leak, .08f, 0, .5f }, { &FTuning::RageCost, 60, 40, 700 },
		{ &FTuning::ParryRage, 6, 0, 40 }, { &FTuning::Stun, .25f, .3f, 1.8f }, { &FTuning::Move, .12f, .2f, .9f }, { &FTuning::Retry, .12f, 0, 1.f } };
	std::mt19937 Rg(4); FTuning Best; double BestS = -1; int Tried = 0;
	const int Climbs = Argc > 2 ? atoi(Argv[2]) : 3, Steps = Argc > 3 ? atoi(Argv[3]) : 60;
	for (int c = 0; c < Climbs; ++c)
	{
		FTuning R; if (c) for (const FKnob& K : Knobs) R.*K.P = K.Lo + (K.Hi - K.Lo) * (Rg() / 4294967296.f);
		double S = Score(Play(R)); ++Tried; float Size = 1.5f; int Kept = 0; printf("depart %d : note %.1f", c + 1, S); fflush(stdout);
		for (int i = 0; i < Steps; ++i)
		{
			FTuning N = R; for (int k = 0; k < 2; ++k) { const FKnob& K = Knobs[Rg() % 8]; N.*K.P = std::clamp(N.*K.P + K.Step * Size * (Rg() / 2147483648.f - 1), K.Lo, K.Hi); }
			const double Ns = Score(Play(N)); ++Tried;
			if (Ns > S) { S = Ns; R = N; ++Kept; printf(" > %.1f", S); fflush(stdout); }
			Size = std::max(.5f, Size * .985f);
		}
		printf("  (%d gardees)\n", Kept);
		if (S > BestS) { BestS = S; Best = R; }
	}
	printf("%d versions essayees\n", Tried);
	Waves = 200; Show("Meilleure version, sur 200 autres vagues", Best, Play(Best, 5000));
	return 0;
}
