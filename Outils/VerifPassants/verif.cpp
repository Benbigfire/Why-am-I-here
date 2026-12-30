// Vérifie la vie de la grande carte (ArcPassantCore.h) sans Unreal : passants, vautours, bousiers et lézards, sur la vraie carte.
//   S=../../Source/Arcanes; g++ -O2 -std=c++20 -Wall -Wextra -I$S verif.cpp $S/ArcMapCore.cpp $S/ArcElementsCore.cpp -o /tmp/verif_passants && /tmp/verif_passants
//   /tmp/verif_passants vol      le vol d'un passant frappé, une ligne par image
#include "ArcPassantCore.h"
#include "ArcOuestCore.h"
#include <cstdio>
#include <cstdlib>
#include <vector>
using namespace ArcPassant;
static int Bad = 0;
static void Check(bool b, const char* What) { if (!b && ++Bad < 30) printf("FAUTE %s\n", What); }

int main(int C, char** V)
{
	static FMap M; ArcMap::Generate(M, 1, ArcMap::OuestFloor);
	static FTown Town; Town.Update(M);
	if (C > 1 && !std::strcmp(V[1], "vol"))
	{
		FWalker W; W.Place(Town, M.Quarters[0].In.X, M.Quarters[0].In.Y); W.Fling(Town, 1, 0);
		for (int k = 0; k < 150; ++k) { printf("%d %.0f %.0f %.0f %.2f\n", int(W.Mood), W.X - M.Quarters[0].In.X, W.Z, W.Tumble, W.Limp); W.Step(Town, 1 / 30.f, -1e4f, 0, false); }
		return 0;
	}
	for (int i = 0; i < NumKinds; ++i) for (int j = 0; j < i; ++j) Check(std::strcmp(Bank[i].Id, Bank[j].Id) && (i >= Strollers || std::strcmp(Bank[i].Model, Bank[j].Model)), "deux habitants du meme nom");
	for (int i = 0; i < Strollers; ++i) Check(!Bank[i].bUnique && Bank[i].Pace > 0, "un personnage unique se promene");
	for (const ArcMap::FFolk& F : M.Folks) Check(Find(F.Id) && !std::strcmp(Find(F.Id)->Model, F.Model), "un habitant pose n'est pas dans la banque");

	// ----- Les chemins et les places -----
	{
		int Pray = 0, Grave = 0, Shut = 0, Visits = 0, Closed = 0;
		for (const ArcMap::FPlace& P : M.Places)
		{
			(P.Kind == ArcMap::EPlace::Tombe ? Grave : Pray)++;
			if (ArcChemin::NearCamp(M, P.From.X, P.From.Y)) printf("  pres d'un camp : %s, %.0f %.0f\n", M.Quarters[P.Quarter].Id, P.From.X, P.From.Y);
			if (!M.Free(P.From.X, P.From.Y, Body) || [&]{ std::vector<FPt> Way; int Best = -1; float D = 1e9f; for (int I : Town.Paths.GetRoads()) { const FPt C = Town.Paths.Center(I); const float A = std::hypot(C.X - P.From.X, C.Y - P.From.Y); if (A < D) { D = A; Best = I; } } return Best < 0 || !Town.Paths.Find(M, Town.Paths.Center(Best), P.From, Body, Way); }()) { ++Shut; printf("  place fermee : %s, %.0f %.0f\n", M.Quarters[P.Quarter].Id, P.From.X, P.From.Y); }
		}
		std::vector<FPt> Way; double Cells = 0; int Asked = 0;
		for (int k = 0; k < int(M.Houses.size()); ++k)
		{
			if (!Town.Visits(k)) continue;
			++Visits; const ArcMap::FHouse& H = M.Houses[k];
			// de sa porte jusqu'a la rue la plus proche
			int Best = -1; float D = 1e9f; for (int I : Town.Paths.GetRoads()) { const FPt P = Town.Paths.Center(I); const float A = std::hypot(P.X - H.Door.X, P.Y - H.Door.Y); if (A < D) { D = A; Best = I; } }
			const FPt In = ArcOuest::At(H, 0, H.Deep * 0.5f); FPt To = In; bool bWent = false;
			for (int t = 0; t < 60 && !bWent && Best >= 0; ++t)
			{
				if (Town.Paths.IsOpen(To.X, To.Y)) bWent = Town.Paths.Find(M, Town.Paths.Center(Best), To, Body, Way);
				To = ArcOuest::At(H, ((t * 37) % 80 - 40) / 100.f * H.Wide, (15 + (t * 23) % 70) / 100.f * H.Deep);
			}
			++Asked;
			if (!bWent) { ++Closed; printf("  on n'entre pas : %s (%s)\n", H.Id, H.Front); }
			Cells += D;
		}
		printf("plan : %d rues, %d prieres, %d tombes (%d fermees), %d batiments a visiter dont %d inaccessibles, rue a %.0f cm de la porte en moyenne\n", int(Town.Paths.GetRoads().size()), Pray, Grave, Shut, Visits, Closed, Cells / std::max(1, Asked));
		Check(!Shut && Pray >= 4 && Grave >= 3, "des places manquent ou sont fermees"); Check(Closed <= Visits / 8, "trop de batiments inaccessibles");
	}
	double OnWay = 0, OffWay = 0, InHouse = 0, AtPray = 0, AtGrave = 0, Fled = 0; int Laid = 0, Homes = 0;
	double Walk = 0, Rest = 0, Chat = 0, Far1 = 0, Time = 0; int Flights = 0, Places = 0, Tries = 0, Greets = 0; float FlyMost = 0, FlyLeast = 1e9f, FlySum = 0;
	constexpr int Runs = 24; int Church = 0; for (int k = 0; k < int(M.Quarters.size()); ++k) if (!std::strcmp(M.Quarters[k].Id, "eglise")) Church = k;
	for (int Run = 0; Run < Runs + 2; ++Run)
	{
		const float Dt = Run % 3 == 0 ? 1 / 20.f : Run % 3 == 1 ? 1 / 60.f : 1 / 120.f;
		const ArcMap::FQuarter& Q = M.Quarters[Run % 4 == 3 ? 2 : Run % 4 == 2 || Run >= Runs ? Church : 0];
		float HX = Q.In.X, HY = Q.In.Y; FRng R(Run + 5); float Ang = R.R(-3, 3);
		std::vector<FWalker> W(Q.Crowd);
		for (size_t i = 0; i < W.size(); ++i)
		{
			W[i].Rng = FRng(Run * 31 + unsigned(i) * 7 + 3); W[i].Pace = Bank[i].Pace;
			FPt P; int k = 0; while (!Somewhere(Town, R, HX, HY, 400, 3000, P, k > 300) && ++k < 600) {}
			Check(k < 600, "aucune place de depart"); W[i].Drop(&Town); W[i].Place(Town, P.X, P.Y);
		}
		std::vector<FPt> From(W.size()); std::vector<float> Air(W.size(), -1.f);
		for (float T = 0; T < (Run < Runs ? 90 : 300); T += Dt)
		{
			Town.Budget = 1;
			// le heros se promene lui aussi
			const float NX = HX + std::cos(Ang) * 380 * Dt, NY = HY + std::sin(Ang) * 380 * Dt;
			if (Run >= Runs) {} // il reste devant l'eglise, longtemps
			else if (M.Free(NX, NY, 45) && CrowdAt(M, NX, NY) > 0) { HX = NX; HY = NY; } else Ang += 2.1f;
			const bool bDanger = Run < Runs && T > 60 && T < 68;
			for (size_t i = 0; i < W.size(); ++i)
			{
				FWalker& A = W[i];
				const float X0 = A.X, Y0 = A.Y; const EMood Was = A.Mood; const bool bFlowers = A.HasFlowers(), bM = A.bMourned;
				A.Step(Town, Dt, HX, HY, bDanger);
				Time += Dt;
				if (A.Mood == EMood::Stroll) Walk += Dt; else if (A.Mood == EMood::Rest) (A.Chat > 0 ? Chat : Rest) += Dt;
				if (A.Greeted == 0) ++Greets;
				if (bFlowers && !A.HasFlowers() && A.Mood == EMood::Busy) ++Laid;
				if (bM && !A.bMourned && A.Errand == EErrand::Maison) ++Homes;
				const bool bIn = ArcChemin::HouseAt(M, A.X, A.Y) >= 0;
				if (A.Mood == EMood::Stroll) (bIn ? InHouse : ArcChemin::OnRoad(M, A.X, A.Y) ? OnWay : OffWay) += Dt;
				if (A.Mood == EMood::Flee) Fled += Dt;
				if (A.Mood == EMood::Busy) (A.Errand == EErrand::Priere ? AtPray : AtGrave) += Dt;
				Check(A.AtPlace() == false || A.Spot >= 0, "a sa place sans place");
				Check(A.AtPlace() || M.Free(A.X, A.Y, Body - 1), "un passant est dans un mur");
				Check(A.Z >= M.FloorAt(A.X, A.Y) - 1 && A.Z < M.FloorAt(A.X, A.Y) + 400, "un passant est sous le sol ou trop haut");
				Check(std::hypot(A.X - X0, A.Y - Y0) < 900 * Dt + 1, "un passant a saute d'un coup");
				if (A.OnFeet()) Check(A.Tumble == 0 && A.Limp == 0, "debout, mais de travers");
				if (Air[i] >= 0) { Air[i] += Dt; Check(Air[i] < 4.5f, "un passant ne se releve pas"); if (A.OnFeet() || A.AtPlace()) Air[i] = -1; }
				if (Was == EMood::Fly && A.Mood == EMood::Down) { const float D = std::hypot(A.X - From[i].X, A.Y - From[i].Y); FlyMost = std::fmax(FlyMost, D); FlyLeast = std::fmin(FlyLeast, D); FlySum += D; ++Flights; }
				if (Run < Runs && Air[i] < 0 && R.F() < 0.03f * Dt) { From[i] = { A.X, A.Y }; if (A.Fling(Town, R.R(-1, 1), R.R(-1, 1))) Air[i] = 0; }
				const float D = std::hypot(A.X - HX, A.Y - HY);
				if (D > Far) { ++Tries; FPt P; const int Seat = Vacant(Town, R, HX, HY); if (Seat >= 0) { ++Places; A.Seat(Town, Seat); } else if (Somewhere(Town, R, HX, HY, NewNear, NewFar, P)) { ++Places; A.Place(Town, P.X, P.Y); } else Far1 += Dt; }
				for (size_t j = 0; j < i; ++j) if (R.F() < 0.5f * Dt) FWalker::Meet(A, W[j]);
			}
		}
		for (FWalker& A : W) A.Drop(&Town);
	}
	int Held = 0; for (int T : Town.Taken) Held += T;
	const double Feet = OnWay + OffWay + InHouse;
	printf("trajets : %.0f %% sur un chemin, %.0f %% dans une maison, %.0f %% ailleurs ; prie %.1f %%, au cimetiere %.1f %% ; %d bouquets, %d rentrent chez eux\n", 100 * OnWay / Feet, 100 * InHouse / Feet, 100 * OffWay / Feet, 100 * AtPray / Time, 100 * AtGrave / Time, Laid, Homes);
	Check((OnWay + InHouse) / Feet > 0.6, "ils marchent trop hors des chemins"); Check(AtPray > 0 && Laid > 8 && Homes > 4, "ils ne prient pas, ou ne fleurissent pas les tombes"); Check(Held == 0, "des places restent prises");
	printf("passants : marche %.0f %%, pause %.0f %%, bavarde %.0f %% ; %d vols de %.0f a %.0f cm, %.0f en moyenne ; %d saluts ; %d/%d places trouvees\n", 100 * Walk / Time, 100 * Rest / Time, 100 * Chat / Time, Flights, FlyLeast, FlyMost, FlySum / std::max(1, Flights), Greets, Places, Tries);
	Check(Flights > 50 && FlySum / Flights > 150, "les vols sont trop courts");

	// ----- Les vautours : ils se posent, s'envolent a l'approche, et reviennent -----
	int Lands = 0, Leaves = 0; float High = 0, Low = 1e9f;
	for (int Run = 0; Run < 12; ++Run)
	{
		const float Dt = Run % 2 ? 1 / 60.f : 1 / 20.f; const ArcMap::FQuarter& Q = M.Quarters[Run % 3];
		FRng R(Run + 77); FVulture B; B.Rng = FRng(Run + 1); float HX = Q.In.X, HY = Q.In.Y;
		std::vector<FPt> P; Perches(M, HX, HY, 700, 3000, [&](const FPt& A) { P.push_back(A); });
		Check(P.size() > 3, "pas de perchoir"); if (P.empty()) continue;
		B.Settle(P[size_t(R.F() * P.size())]);
		float Land = 0;
		for (float T = 0; T < 90; T += Dt)
		{
			if (B.bPerched && B.T > 6) { HX = B.X - 300; HY = B.Y; } // le heros arrive a cote
			const bool bWas = B.bPerched, bCame = B.bLanding; const float X0 = B.X, Y0 = B.Y, Z0 = B.Z;
			if (B.WantsPerch()) { P.clear(); Perches(M, HX, HY, 900, 2600, [&](const FPt& A) { P.push_back(A); }); if (!P.empty()) B.Land(P[size_t(R.F() * P.size())]); }
			B.Step(M, Dt, HX, HY, Run % 3);
			Land = B.bLanding ? Land + Dt : 0; Check(Land < 25, "un vautour n'arrive pas a se poser");
			if (bCame && B.bPerched) ++Lands;
			if (bWas && !B.bPerched) ++Leaves;
			Check(std::hypot(std::hypot(B.X - X0, B.Y - Y0), B.Z - Z0) < 1100 * Dt + 40, "un vautour a saute d'un coup");
			if (!B.bPerched && !B.bLanding && B.T > 5) { High = std::fmax(High, B.Z); Low = std::fmin(Low, B.Z); }
			Check(B.Z > 20, "un vautour est sous terre");
		}
	}
	printf("vautours : %d atterrissages, %d envols, vol entre %.0f et %.0f cm\n", Lands, Leaves, Low, High);
	Check(Lands > 10 && Leaves > 10, "les vautours ne bougent pas");

	// ----- Les petites betes -----
	int Hidden = 0; double Alive = 0, All = 0;
	for (int Run = 0; Run < 40; ++Run)
	{
		FCritter B; B.Rng = FRng(Run + 9); B.bLizard = Run % 3 == 0; FRng R(Run); float HX = 2100, HY = 200; const float Dt = Run % 2 ? 1 / 60.f : 1 / 20.f;
		for (float T = 0; T < 60; T += Dt)
		{
			if (B.bGone) { const float X = HX + R.R(-1200, 1200), Y = HY + R.R(-1200, 1200); if (M.Free(X, Y, 40) && std::hypot(X - HX, Y - HY) > 400) B.Place(X, Y); }
			if (B.T > 15 && !B.bGone) { HX = B.X + 100; HY = B.Y; }
			const bool bWas = B.bGone; B.Step(M, Dt, HX, HY); All += Dt; if (!B.bGone) Alive += Dt; if (!bWas && B.bGone) ++Hidden;
			if (!B.bGone) Check(M.Free(B.X, B.Y, 15), "une bete est dans un mur");
		}
	}
	printf("betes : visibles %.0f %% du temps, %d cachees a l'approche\n", 100 * Alive / All, Hidden);
	Check(Hidden > 40, "les betes ne fuient pas");
	printf(Bad ? "%d fautes\n" : "tout est bon\n", Bad);
	return Bad != 0;
}
