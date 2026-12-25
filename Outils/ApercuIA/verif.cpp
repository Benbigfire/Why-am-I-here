// Fait jouer des manches entières sans Unreal, avec l'ancien comportement (tous droit sur le héros) et le nouveau
// (ArcPackCore), et compare l'entassement. Sert aussi à filmer une manche vue de dessus.
//   g++ -O2 -std=c++17 -I../../Source/Arcanes verif.cpp ../../Source/Arcanes/ArcPackCore.cpp ../../Source/Arcanes/ArcMapCore.cpp -o verif
//   ./verif 60                 60 manches de chaque façon, sur 60 maps
//   ./verif film 7 1 neuf > f.json     une manche image par image (vieux | neuf), à dessiner avec film.py
#include "ArcPackCore.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <random>
using namespace ArcMap;
using namespace ArcPack;

struct FKind { const char* Name; float R, Speed, Range, Windup, Cooldown; bool bRanged; };
static const FKind Kinds[] = {   // mêmes valeurs que ArcMonster.cpp
	{ "gobelin", 32, 470, 170, 0.4f, 1.1f, false }, { "squelette", 34, 380, 1500, 0.6f, 2.2f, true },
	{ "armure", 42, 340, 220, 0.6f, 1.6f, false }, { "follet", 30, 420, 1100, 0.5f, 2.f, true }, { "ogre", 75, 330, 300, 0.95f, 2.6f, false } };

struct FFoe { FBody B; int Kind; FPt V; float Cd, Wind = 0, SteerCd = 0, Hp; FPt Aim, From; float Stuck = 0; bool bEver = false; };
struct FStat { double Time = 0, Near = 0, Close = 0, Samples = 0, Hits = 0, Blocked = 0, Cpu = 0, Frames = 0, MaxLen = 0, Arc = 0, ArcN = 0; int Rounds = 0, Unfinished = 0, Stuck = 0, Hidden = 0, Woken = 0; };

static float Dist(FPt A, FPt B) { return std::hypot(A.X - B.X, A.Y - B.Y); }

static void Round(unsigned Seed, int Floor, bool bNew, FStat& St, bool bFilm, bool bForceHide)
{
	FMap M; Generate(M, Seed, Floor);
	// une salle par manche, fermée comme dans le jeu
	const int Room = M.Only = int(Seed / 5 % Fights);
	std::vector<FPt> Doors; for (const FPt& P : M.Spawns) if (M.RoomAt(P.X, P.Y) == Room) Doors.push_back(P);
	FNav Nav; Nav.Build(M);
	std::mt19937 Rg(Seed * 13 + 5);
	auto U = [&](float A, float B) { return A + (B - A) * (Rg() / 4294967296.f); };
	std::mt19937 Rh(Seed * 31 + 9); // le héros fait le même trajet dans les deux façons
	auto Uh = [&](float A, float B) { return A + (B - A) * (Rh() / 4294967296.f); };
	std::vector<std::unique_ptr<FFoe>> Foes;
	FPt Hero = M.Safe(M.Enter[Room], 40), Way = Hero, HAim = Hero; float Rest = 1.f, HSteer = 0, Kill = 0;
	int Queue = 24; float Spawn = 0.5f, T = 0, PlanCd = 0, Alone = 0; bool bHidden = !(bForceHide || U(0, 1) < .12f); // au plus un caché, dans une manche sur huit
	constexpr float Dt = 1.f / 30;
	if (bFilm) printf("{\"hx\":%.0f,\"hy\":%.0f,\"cut\":%.0f,\"noms\":[\"gobelin\",\"squelette\",\"armure\",\"follet\",\"ogre\"],\"f\":[", M.Hx, M.Hy, M.Cut);
	bool bFirst = true;
	for (; T < 240 && (Queue || !Foes.empty()); T += Dt)
	{
		// héros : se déplace, s'arrête pour se battre, repart
		if (Dist(Hero, Way) < 60 || Rest > 0) { Rest -= Dt; if (Rest <= 0) { Way = M.Safe({ Uh(-Half, Half), Uh(-Half, Half) }, 40); Rest = 0; } }
		else
		{
			HSteer -= Dt; if (HSteer <= 0) { HAim = Nav.Steer(Hero, Way, 34); HSteer = 0.1f; }
			const float L = std::max(1.f, Dist(Hero, HAim)), S = 520 * Dt;
			for (float O : { 0.f, .5f, -.5f, 1.f, -1.f, 1.4f, -1.4f })
			{
				const float A = std::atan2(HAim.Y - Hero.Y, HAim.X - Hero.X) + O; const FPt Q{ Hero.X + std::cos(A) * std::min(S, L), Hero.Y + std::sin(A) * std::min(S, L) };
				if (M.Free(Q.X, Q.Y, 34)) { Hero = Q; break; }
			}
			if (Dist(Hero, Way) < 60) Rest = Uh(2.5f, 5.f);
		}
		Spawn -= Dt;
		if (Spawn <= 0 && Queue)
		{
			Spawn = 3;
			FPt Base{};
			for (int i = 0, n = std::min(6, Queue); i < n; ++i, --Queue)
			{
				if (i == 0 || (bNew && i % 3 == 0)) { float Best = -1; for (int k = 0; k < 5; ++k) { const FPt P = Doors[Rg() % Doors.size()]; const float D = std::min(1100.f, Dist(P, Hero)); if (D > Best) { Best = D; Base = P; } } }
				auto F = std::make_unique<FFoe>();
				const float K = U(0, 1); F->Kind = Queue == 1 ? 4 : K < .5f ? 0 : K < .72f ? 1 : K < .85f ? 2 : 3;
				const FKind& D = Kinds[F->Kind];
				FBody& B = F->B; B.R = D.R; B.bRanged = D.bRanged; B.Keep = D.Range * (D.bRanged ? .7f : .85f); B.Yaw = U(-3, 3);
				B.Pos = M.Safe({ Base.X + U(-250, 250), Base.Y + U(-250, 250) }, D.R + 5);
				F->Cd = U(.5f, 1.5f); F->From = B.Pos; F->Hp = D.R / 20;
				if (bNew)
				{
					B.T = RollTemper(Rg());
					if (U(0, 1) < .12f) B.T.Mood = EMood::Distrait;
					else if (!bHidden && F->Kind != 4) { bHidden = true; ++St.Hidden; B.T.Mood = EMood::Cache; B.Pos = HideSpot(M, { { 0, Hero } }, D.R, Rg()); if (!M.Free(B.Pos.X, B.Pos.Y, D.R)) printf("cachette invalide\n"); }
				}
				Foes.push_back(std::move(F));
			}
		}
		const auto C0 = std::chrono::steady_clock::now();
		std::vector<FPt> Want(Foes.size());
		if (bNew)
		{
			PlanCd -= Dt;
			if (PlanCd <= 0)
			{
				PlanCd = 0.1f;
				std::vector<FBody*> P; for (auto& F : Foes) { F->B.bBusy = F->Wind > 0; P.push_back(&F->B); }
				Plan(P, { { 0, Hero } }, M, T, 0.1f);
			}
			for (size_t i = 0; i < Foes.size(); ++i) if (Foes[i]->Wind <= 0) Want[i] = Move(Foes[i]->B, M, Nav, Dt);
		}
		else for (size_t i = 0; i < Foes.size(); ++i)
		{
			FFoe& F = *Foes[i]; const float D = Dist(F.B.Pos, Hero);
			if (F.Wind > 0) continue;
			if (D > F.B.Keep)
			{
				F.SteerCd -= Dt; if (F.SteerCd <= 0 || Dist(F.Aim, F.B.Pos) < 40) { F.Aim = Nav.Steer(F.B.Pos, Hero, F.B.R); F.SteerCd = .12f; }
				const float L = std::max(1.f, Dist(F.Aim, F.B.Pos)); Want[i] = { (F.Aim.X - F.B.Pos.X) / L, (F.Aim.Y - F.B.Pos.Y) / L };
			}
			else if (F.B.bRanged && D < Kinds[F.Kind].Range * .35f) Want[i] = { -(Hero.X - F.B.Pos.X) / D * .7f, -(Hero.Y - F.B.Pos.Y) / D * .7f };
		}
		St.Cpu += std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - C0).count(); ++St.Frames;
		// déplacement : les capsules se bloquent et glissent, comme dans Unreal
		for (size_t i = 0; i < Foes.size(); ++i)
		{
			FFoe& F = *Foes[i]; const FKind& D = Kinds[F.Kind];
			const float Wl = std::hypot(Want[i].X, Want[i].Y), Ac = std::min(1.f, 8 * Dt);
			F.V.X += (Want[i].X * D.Speed * F.B.T.Speed - F.V.X) * Ac; F.V.Y += (Want[i].Y * D.Speed * F.B.T.Speed - F.V.Y) * Ac;
			const float S = std::hypot(F.V.X, F.V.Y) * Dt;
			if (S > .05f) for (float O : { 0.f, .4f, -.4f, .8f, -.8f, 1.2f, -1.2f, 1.45f, -1.45f })
			{
				const float A = std::atan2(F.V.Y, F.V.X) + O, C = S * std::cos(O); const FPt Q{ F.B.Pos.X + std::cos(A) * C, F.B.Pos.Y + std::sin(A) * C };
				if (!M.Free(Q.X, Q.Y, F.B.R)) continue;
				bool bHit = Dist(Q, Hero) < F.B.R + 34 && Dist(Q, Hero) < Dist(F.B.Pos, Hero);
				for (size_t j = 0; j < Foes.size() && !bHit; ++j) if (j != i && Dist(Q, Foes[j]->B.Pos) < F.B.R + Foes[j]->B.R && Dist(Q, Foes[j]->B.Pos) < Dist(F.B.Pos, Foes[j]->B.Pos)) bHit = true;
				if (!bHit) { F.B.Pos = Q; break; }
			}
			const bool bAware = F.B.T.Mood == EMood::Chasse; F.bEver |= bAware;
			if (bAware) F.B.Yaw = std::atan2(Hero.Y - F.B.Pos.Y, Hero.X - F.B.Pos.X); else if (Wl > .1f) F.B.Yaw = std::atan2(F.V.Y, F.V.X);
			// ne plus avancer du tout en étant loin de sa place : coincé
			if (Dist(F.B.Pos, F.From) > 50 || Wl < .3f || !bAware || Dist(F.B.Pos, bNew ? F.B.Goal : Hero) < (bNew ? 120.f : 450.f)) { F.From = F.B.Pos; F.Stuck = 0; } else F.Stuck += Dt;
			if (F.Stuck > 6)
			{
				// le même filet de sécurité que dans AArcMonster::Walk
				++St.Stuck; F.Stuck = 0; 
				if (getenv("DETAIL")) printf("    coince : graine %u, %s en (%.0f,%.0f), place (%.0f,%.0f), vise (%.0f,%.0f), heros (%.0f,%.0f), libre %d\n", Seed, D.Name, F.B.Pos.X, F.B.Pos.Y, F.B.Goal.X, F.B.Goal.Y, F.B.Aim.X, F.B.Aim.Y, Hero.X, Hero.Y, int(M.Free(F.B.Pos.X, F.B.Pos.Y, F.B.R + 6)));
				const FPt A = Nav.Steer(F.B.Pos, Hero, F.B.R); F.B.Pos = M.Safe({ F.B.Pos.X + (A.X - F.B.Pos.X) * .3f, F.B.Pos.Y + (A.Y - F.B.Pos.Y) * .3f }, F.B.R + 15);
			}
			F.Cd -= Dt;
			if (F.Wind > 0) { if ((F.Wind -= Dt) <= 0) { F.Cd = D.Cooldown * F.B.T.Cooldown; if (bNew) Struck(F.B); ++St.Hits; } }
			else if (bAware && F.Cd <= 0 && Dist(F.B.Pos, Hero) <= D.Range + 34 && (!bNew || !D.bRanged || Clear(M, F.B.Pos, Hero))) F.Wind = D.Windup;
		}
		// le héros abat le plus proche à portée
		Kill -= Dt;
		if (Kill <= 0)
		{
			int Best = -1; float Bd = 700;
			for (size_t i = 0; i < Foes.size(); ++i) if (Dist(Foes[i]->B.Pos, Hero) < Bd && Foes[i]->B.T.Mood != EMood::Cache) { Bd = Dist(Foes[i]->B.Pos, Hero); Best = int(i); }
			if (Best >= 0) { Foes[size_t(Best)]->B.bHurt = true; Kill = .55f; if (--Foes[size_t(Best)]->Hp <= 0) Foes.erase(Foes.begin() + Best); }
		}
		// il ne reste que le monstre caché : dans le jeu, il finit par venir
		bool bOnly = !Queue && !Foes.empty(); for (auto& F : Foes) bOnly &= F->B.T.Mood == EMood::Cache;
		if (bOnly && (Alone += Dt) > 40) { for (auto& F : Foes) F->B.bHurt = true; ++St.Woken; Alone = 0; }
		// mesures, dès que le combat est engagé
		if (int(T * 30) % 10 == 0)
		{
			std::vector<float> A;
			for (auto& F : Foes) if (F->B.T.Mood == EMood::Chasse && Dist(F->B.Pos, Hero) < 700)
			{
				float Best = 1e9f; int C = 0;
				for (auto& G : Foes) if (G != F) { const float D = Dist(G->B.Pos, F->B.Pos) - G->B.R - F->B.R; Best = std::min(Best, D); C += D < 60; }
				St.Near += std::min(400.f, Best); St.Close += C; St.Blocked += Best < 12; ++St.Samples;
				A.push_back(std::atan2(F->B.Pos.Y - Hero.Y, F->B.Pos.X - Hero.X));
			}
			if (A.size() >= 4 && Rest > 0) { std::sort(A.begin(), A.end()); float G = A[0] + 6.2832f - A.back(); for (size_t i = 1; i < A.size(); ++i) G = std::max(G, A[i] - A[i - 1]); St.Arc += 360 - G * 57.3; ++St.ArcN; }
		}
		if (bFilm)
		{
			printf("%s{\"h\":[%.0f,%.0f],\"m\":[", bFirst ? "" : ",\n", Hero.X, Hero.Y); bFirst = false;
			for (size_t i = 0; i < Foes.size(); ++i) { FFoe& F = *Foes[i]; printf("%s[%d,%.0f,%.0f,%.2f,%d,%d]", i ? "," : "", F.Kind, F.B.Pos.X, F.B.Pos.Y, F.B.Yaw, int(F.B.T.Mood), int(F.Wind > 0)); }
			printf("]}");
		}
	}
	if (bFilm)
	{
		printf("],\n\"w\":["); for (size_t i = 0; i < M.Inner.size(); ++i) printf("%s[%.0f,%.0f,%.0f,%.0f,%.0f]", i ? "," : "", M.Inner[i].A.X, M.Inner[i].A.Y, M.Inner[i].B.X, M.Inner[i].B.Y, M.Inner[i].T);
		printf("],\"p\":["); for (size_t i = 0; i < M.Posts.size(); ++i) printf("%s[%.0f,%.0f,%.0f]", i ? "," : "", M.Posts[i].X, M.Posts[i].Y, M.Posts[i].R);
		printf("],\"e\":["); for (size_t i = 0; i < M.Water.size(); ++i) printf("%s[%.0f,%.0f,%.0f,%.0f]", i ? "," : "", M.Water[i].X0, M.Water[i].X1, M.Water[i].Y0, M.Water[i].Y1);
		printf("]}\n");
	}
	++St.Rounds; St.Time += T; St.MaxLen = std::max(St.MaxLen, double(T)); St.Unfinished += !Foes.empty();
}

int main(int Argc, char** Argv)
{
	if (Argc > 4 && !strcmp(Argv[1], "film")) { FStat S; Round(unsigned(atoi(Argv[2])), atoi(Argv[3]), !strcmp(Argv[4], "neuf"), S, true, Argc > 5); return 0; }
	const int Count = Argc > 1 ? atoi(Argv[1]) : 40;
	int Bad = 0;
	for (int Mode = 0; Mode < 3; ++Mode)
	{
		FStat S;
		for (int i = 0; i < Count; ++i) Round(unsigned(i + 1), 1 + i % 5, Mode > 0, S, false, Mode == 2);
		printf("%-28s ecart au voisin %3.0f cm | colles %4.1f %% | voisins a moins de 60 cm %.2f | heros entoure sur %3.0f deg | coups armes %.2f/s | manche %.0f s (max %.0f) | calcul %.0f us/image\n",
			Mode == 0 ? "ancien" : Mode == 1 ? "nouveau" : "nouveau, toujours un cache", S.Near / S.Samples, 100 * S.Blocked / S.Samples, S.Close / S.Samples, S.Arc / S.ArcN, S.Hits / S.Time, S.Time / S.Rounds, S.MaxLen, S.Cpu / S.Frames);
		printf("    debloques par le filet de securite %d, caches %d dont %d sortis d'eux-memes, manches jamais finies %d / %d\n", S.Stuck, S.Hidden, S.Woken, S.Unfinished, S.Rounds);
		if (Mode) Bad += S.Unfinished;
	}
	return Bad != 0;
}
