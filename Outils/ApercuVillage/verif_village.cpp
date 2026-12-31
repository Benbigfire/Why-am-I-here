// Vérifie le village western sans Unreal, sur beaucoup de tirages, et l'écrit en JSON pour l'aperçu.
//   g++ -O2 -std=c++17 -I../../Source/Arcanes verif_village.cpp ../../Source/Arcanes/ArcMapCore.cpp ../../Source/Arcanes/ArcShopCore.cpp -o /tmp/verif_village
//   /tmp/verif_village 2000        vérifie 2000 villages
//   /tmp/verif_village json 7 X Y [Z] calme|combat   écrit celui de graine 7, avec la caméra du jeu pour un héros en X, Y
#include "ArcMapCore.h"
#include "ArcVillageCore.h"
#include "ArcBagarreCore.h"
#include "ArcVillageView.h"
#include "ArcTroupeCore.h"
#include "ArcFuiteCore.h"
#include "ArcCouchFrame.h"
#include "ArcShopCore.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
using namespace ArcMap;
static int Bad = 0;
static float FuiteMax = 0, FuiteFrom = 0;
static void Check(bool bOk, int Seed, const char* What) { if (!bOk && ++Bad < 40) printf("FAUTE graine %d : %s\n", Seed, What); }

static float Dist2(FPt A, FPt B) { return std::hypot(A.X - B.X, A.Y - B.Y); }
static float Walk(const FMap& M, FNav& Nav, FPt P, FPt To, float R)
{
	float Long = 0;
	for (int k = 0; k < 3000; ++k)
	{
		if (std::hypot(P.X - To.X, P.Y - To.Y) < 70) return Long;
		const FPt A = Nav.Steer(P, To, R);
		const float A0 = std::atan2(A.Y - P.Y, A.X - P.X);
		bool bMoved = false;
		for (float O : { 0.f, 0.35f, -0.35f, 0.7f, -0.7f, 1.05f, -1.05f, 1.4f, -1.4f })
		{
			const FPt Q{ P.X + std::cos(A0 + O) * 12 * std::cos(O), P.Y + std::sin(A0 + O) * 12 * std::cos(O) };
			if (!M.Free(Q.X, Q.Y, R)) continue;
			P = Q; Long += 12; bMoved = true; break;
		}
		if (!bMoved) return -1;
	}
	return -1;
}

static void Json(const FMap& M, FPt H, bool bCalm)
{
	printf("{\"items\":[");
	for (size_t i = 0; i < M.Items.size(); ++i) { const FItem& I = M.Items[i]; printf("%s[\"%s\",%.1f,%.1f,%.1f,%.1f,%.3f,%.3f,%.3f,%d]", i ? ",\n" : "", I.Name, I.X, I.Y, I.Z, I.Yaw, I.SX, I.SY, I.SZ, I.Room); }
	for (const FGuest& G : M.Guests) printf(",\n[\"%s\",%.1f,%.1f,%.1f,%.1f,1,1,1,%d]", G.Model, bCalm ? G.Out.X : G.P.X, bCalm ? G.Out.Y : G.P.Y, G.bLow ? GuestStep - (bCalm ? 0 : GuestDuck) : 0.f, G.Yaw, G.Room);
	// la mise en scène : TROUPE=occupes (par défaut), vus ou surpris ; TEMPS : la seconde
	const char* Mode = std::getenv("TROUPE"); const float Now = std::getenv("TEMPS") ? float(atof(std::getenv("TEMPS"))) : 2.f;
	printf("],\n\"troupe\":[");
	for (size_t i = 0; i < M.Cast.size(); ++i)
	{
		const FActor& A = M.Cast[i]; const float Golden = float(i) * 0.618f;
		ArcTroupe::FSense Me; float Gaze = std::atan2(H.Y - A.P.Y, H.X - A.P.X) * 57.29578f - A.Yaw; while (Gaze > 180) Gaze -= 360; while (Gaze < -180) Gaze += 360;
		Me.Gaze = Gaze; if (Mode && !strcmp(Mode, "vus")) Me.Stare = 1; if (Mode && !strcmp(Mode, "surpris")) { Me.Stare = 1; Me.Shock = 0.22f + 0.3f * std::fmod(float(i) * 0.377f, 1.f); }
		const ArcTroupe::FShow S = ArcTroupe::Show(A.Act, Now + 9 * (Golden - std::floor(Golden)), A.Z > 0, Me);
		printf("%s[\"%s\",%.1f,%.1f,%.1f,%.1f,%d,%d,%d,%d,{", i ? ",\n" : "", A.Model, A.P.X, A.P.Y, A.Z + S.Up, A.Yaw + S.Turn, A.Room, int(A.Act), S.Face, A.Foe);
		int k = 0; for (const ArcTroupe::FPart* P : { &S.Body, &S.Head, &S.Left, &S.Right, &S.Hat, &S.FootL, &S.FootR }) printf("%s\"%s\":[%.1f,%.1f,%.1f,%.1f,%.1f,%.1f]", k++ ? "," : "", P->Name, P->Pitch, P->Yaw, P->Roll, P->F, P->S, P->U);
		printf("}]");
	}
	// la fuite des habitants : TEMPS, en secondes depuis le début de la scène d'arrivée
	if (M.RoomAt(H.X, H.Y) == 0 && std::getenv("FUITE"))
	{
		const auto Runners = ArcFuite::Plan(M); const float T = Now; bool bFirst = M.Cast.empty();
		for (const auto& R : Runners)
		{
			const ArcFuite::FWhere W = ArcFuite::Where(R, T); if (!W.bShown) continue;
			const ArcTroupe::FShow S = ArcFuite::Show(R, W, T);
			printf("%s[\"%s\",%.1f,%.1f,%.1f,%.1f,0,0,%d,-1,{", bFirst ? "" : ",\n", R.Model, W.P.X, W.P.Y, S.Up, W.Yaw + S.Turn, S.Face); bFirst = false;
			int k = 0; for (const ArcTroupe::FPart* P : { &S.Body, &S.Head, &S.Left, &S.Right, &S.Hat, &S.FootL, &S.FootR }) printf("%s\"%s\":[%.1f,%.1f,%.1f,%.1f,%.1f,%.1f]", k++ ? "," : "", P->Name, P->Pitch, P->Yaw, P->Roll, P->F, P->S, P->U);
			printf("}]");
		}
	}
	printf("],\n\"bricoles\":[");
	{ int k = 0; for (const ArcBagarre::FSpot& B : ArcBagarre::Gather(M.Items, ArcVillage::Saloon)) printf("%s[\"%s\",%.1f,%.1f,%.1f,%.1f,%.1f,%d]", k++ ? "," : "", ArcBagarre::Of(B.Kind).Model, B.P.X, B.P.Y, B.Z, B.Yaw, B.Lean, B.Tint); }
	printf("],\n\"coffres\":["); for (size_t i = 0; i < M.Safes.size(); ++i) printf("%s[%.0f,%.0f]", i ? "," : "", M.Safes[i].X, M.Safes[i].Y);
	printf("],\n\"plans\":[");
	{ int k = 0; for (const ArcVillage::FShot& S : M.RoomAt(H.X, H.Y) > 0 ? ArcVillage::Shots(M, M.RoomAt(H.X, H.Y)) : ArcFuite::Shots(M)) { printf("%s[%.2f", k++ ? "," : "", S.Time); for (const float* P : { S.From, S.To, S.LookFrom, S.LookTo }) printf(",%.0f,%.0f,%.0f", P[0], P[1], P[2]); printf(",%.0f,%.0f]", S.Fov0, S.Fov1); } }
	printf("],\n\"posts\":["); for (size_t i = 0; i < M.Posts.size(); ++i) printf("%s[%.0f,%.0f,%.0f,%.0f]", i ? "," : "", M.Posts[i].X, M.Posts[i].Y, M.Posts[i].R, M.Posts[i].H);
	printf("],\n\"murs\":["); for (size_t i = 0; i < M.Inner.size(); ++i) { const FWall& W = M.Inner[i]; printf("%s[%.0f,%.0f,%.0f,%.0f,%.0f,%.0f]", i ? "," : "", W.A.X, W.A.Y, W.B.X, W.B.Y, W.T, W.H); }
	printf("],\n\"spawns\":["); for (size_t i = 0; i < M.Spawns.size(); ++i) printf("%s[%.0f,%.0f]", i ? "," : "", M.Spawns[i].X, M.Spawns[i].Y);
	printf("],\n\"milieux\":["); for (int k = 1; k < Rooms; ++k) printf("%s[%.0f,%.0f]", k > 1 ? "," : "", (M.Box[k].X0 + M.Box[k].X1) / 2, (M.Box[k].Y0 + M.Box[k].Y1) / 2);
	printf("],\n\"grilles\":["); for (int k = 0; k < ArcVillage::Cells; ++k) { const FPt P = ArcVillage::CellSpot(M, k); printf("%s[%.0f,%.0f,%d]", k ? "," : "", P.X, P.Y, bCalm); }
	printf("],\n\"portes\":["); for (int k = 0; k < 5; ++k) printf("%s[%.0f,%.0f,%.0f]", k ? "," : "", M.Gates[k].P.X, M.Gates[k].P.Y, M.Gates[k].Yaw);
	const int Room = M.RoomAt(H.X, H.Y);
	ArcCouchFrame::FAngle View; ArcCouchFrame::FFrame F; const ArcCouchFrame::FPoint Me{ H.X, H.Y, 0 };
	if (Room == 0) F = ArcVillage::StreetFrame(&Me, 1, 16.f / 9, bCalm ? 0.f : 1.f, View);
	else
	{
		std::vector<ArcCouchFrame::FPoint> P; for (const FSpot& C : M.Shown(Room, ArcCouchFrame::WallShown)) P.push_back({ C.X, C.Y, C.Z });
		F = ArcCouchFrame::UnderBanner(ArcCouchFrame::Near(ArcCouchFrame::Fit(P.data(), int(P.size()), 16.f / 9), &Me, 1, 16.f / 9), &Me, 1, 16.f / 9);
	}
	const float A = ArcCouchFrame::Rad(View.Pitch);
	printf("],\n\"salle\":%d,\"coffre\":[%.0f,%.0f],\"angle\":%.1f,\"oeil\":[%.1f,%.1f,%.1f]}\n", Room, M.Vault.P.X, M.Vault.P.Y, View.Pitch, F.Center.X - std::cos(A) * F.Dist, F.Center.Y, F.Center.Z + std::sin(A) * F.Dist);
}

int main(int C, char** V)
{
	if (C > 4 && !strcmp(V[1], "json"))
	{
		FMap M; Generate(M, atoi(V[2]), VillageFloor);
		FPt H{ float(atof(V[3])), float(atof(V[4])) };
		if (H.X > -10 && H.X < 10 && H.Y > 0 && H.Y < 6) { const int R = int(H.Y); H = { (M.Enter[R].X + (M.Box[R].X0 + M.Box[R].X1) / 2) / 2, (M.Enter[R].Y * 2 + (M.Box[R].Y0 + M.Box[R].Y1) / 2) / 3 }; }
		Json(M, H, C <= 5 || strcmp(V[5], "combat")); return 0;
	}
	// la caméra de la rue : tous les héros à l'image, même dispersés, et jamais derrière une façade
	for (float X = ArcVillage::South + 200; X < ArcVillage::Platform; X += 300) for (float D = 0; D < 2100; D += 300) for (int k = 0; k < 8; ++k)
	{
		const float Y = k & 1 ? 1000.f : 0.f; const ArcCouchFrame::FPoint H[2] = { { X, k & 2 ? -Y : Y, 0 }, { std::fmin(X + D, ArcVillage::Platform - 60), Y, 0 } };
		ArcCouchFrame::FAngle V; const ArcCouchFrame::FFrame F = ArcVillage::StreetFrame(H, 2, 1.6f, k & 4 ? 1.f : 0.f, V);
		for (const ArcCouchFrame::FPoint& P : H) { float SX, SY; ArcCouchFrame::ToScreen(P, F, 1.6f, SX, SY, V); Check(std::fabs(SX) < 1 && std::fabs(SY) < 1, -1, "un heros sort de l'image dans la rue"); }
		Check(std::fabs(F.Center.Y) < ArcVillage::Wide - 60, -1, "la camera entre dans une facade");
	}
	const int Count = C > 1 ? atoi(V[1]) : 300;
	int Walks = 0, Stuck = 0; std::map<std::string, int> Plans; size_t MostItems = 0; float Clear = 1e9f;
	for (int s = 0; s < Count; ++s)
	{
		FMap M; Generate(M, s, VillageFloor);
		std::string Key; for (auto& Sd : M.Lots) for (int L : Sd) Key += char('0' + L);
		++Plans[Key]; MostItems = std::max(MostItems, M.Items.size());
		{	// la chambre forte : fermée, personne n'y va ; ouverte, on rejoint chaque petit coffre
			const FPt In{ M.Vault.P.X + 230, M.Vault.P.Y };
			Check(!M.Free(In.X, In.Y, 10), s, "la chambre forte fermee laisse passer");
			M.Unseal(); Check(M.Free(In.X, In.Y, 60) && M.Free(M.Vault.P.X, M.Vault.P.Y, 78), s, "on n'entre pas dans la chambre forte ouverte");
			for (float D = -440; D <= 440; D += 20) Check(!M.Free(M.Vault.P.X + 440, M.Vault.P.Y + D, 20), s, "un recoin a cote ou derriere les petits coffres");
			for (const FWall& W : M.Inner) if (std::fabs(W.A.X - M.Vault.P.X - 460) < 1 && W.A.X == W.B.X) Check(W.H < ShotH, s, "le mur des petits coffres se grimpe");
			for (const FPt& P : M.Safes)
			{
				Check(M.Free(P.X - 160, P.Y, 45), s, "petit coffre inaccessible");
				for (int i = -1; i <= 1; ++i) for (int j = -1; j <= 1; ++j) // la barrière est une boîte : elle s'arrête net aux deux bouts du mur
				{
					bool bIn = false;
					for (const FWall& W : M.Inner) bIn |= W.A.X == W.B.X && std::fabs(P.X + 46 * i - W.A.X) < W.T && P.Y + 67 * j > std::fmin(W.A.Y, W.B.Y) && P.Y + 67 * j < std::fmax(W.A.Y, W.B.Y);
					Check(bIn, s, "un petit coffre depasse de sa barriere : on peut monter dessus");
				}
			}
			ArcVillage::FPlanner Again(M, 1); Check(Again.Linked(), s, "un recoin sans issue");
		}
		{	// à la banque, chacun a sa place : ni dans un meuble, ni dans son voisin, ni dans la camera
			std::vector<FPt> Men; for (const FActor& A : M.Cast) if (A.Room == ArcVillage::Bank) Men.push_back(A.P);
			for (size_t i = 0; i < Men.size(); ++i)
			{
				Check(M.Free(Men[i].X, Men[i].Y, 48), s, "un bandit de la banque est dans un meuble");
				for (size_t j = 0; j < i; ++j) Check(Dist2(Men[i], Men[j]) > 105, s, "deux bandits l'un dans l'autre");
				for (const auto& Sh : ArcVillage::Shots(M, ArcVillage::Bank)) for (float K = 0; K <= 1; K += 0.1f)
				{
					const FPt Eye{ Sh.From[0] + (Sh.To[0] - Sh.From[0]) * K, Sh.From[1] + (Sh.To[1] - Sh.From[1]) * K };
					Check(Dist2(Men[i], Eye) > 130, s, "la camera est dans un bandit");
				}
			}
		}
		for (int k = 0; k < Rooms; ++k)
		{
			int N = 0; for (const FPt& P : M.Spawns) if (M.RoomAt(P.X, P.Y) == k) { ++N; Check(M.Free(P.X, P.Y, 80), s, "arrivee d'un ennemi dans un meuble"); }
			Check(N >= 8, s, "trop peu d'arrivees");
			for (int i = 0; i < 4; ++i) { const FPt P{ M.Enter[k].X + (i / 2 ? 100 : -100), M.Enter[k].Y + (i % 2 ? 100 : -100) }; Check(M.Free(P.X, P.Y, 36) && M.RoomAt(P.X, P.Y) == k, s, "un heros arrive dans un mur ou un meuble"); }
			if (!k) continue;
			const FGate& G = M.Gates[k - 1];
			Check(M.RoomAt(G.Front.X, G.Front.Y) == 0 && M.Free(G.Front.X, G.Front.Y, 100), s, "porte encombree dans la rue");
			const FPt T = ArcVillage::Threshold(M, k); Check(M.RoomAt(T.X, T.Y) == k && M.Free(T.X, T.Y, 80), s, "porte encombree dedans");
			Check(std::fabs(T.X - G.P.X) < 1, s, "on ne ressort pas par ou l'on est entre");
			for (const FPost& P : M.Posts) Clear = std::min(Clear, std::hypot(P.X - G.Front.X, P.Y - G.Front.Y) - P.R);
		}
		Check(M.Free(M.Exit.X, M.Exit.Y, 200), s, "quai encombre");
		Check(M.Free(M.Vault.P.X - 170, M.Vault.P.Y, 40), s, "coffre inaccessible");
		const FPt Shop = ArcShop::FindPlace(M);
		Check(M.RoomAt(Shop.X, Shop.Y) == ArcVillage::Store && ArcShop::Fits(M, Shop), s, "pas de place pour le marchand");
		if (s % 4) continue;
		{	// la fuite : tout le monde trouve son chemin, personne ne traverse les héros, et la rue est vide à temps
			const auto Runners = ArcFuite::Plan(M); float From = 0; int Cries = 0; float Last = 0;
			Check(Runners.size() == 9, s, "fuite : un habitant ne trouve pas son chemin"); if (Runners.size() < 9) for (const auto& R : Runners) printf("   %s\n", R.Model);
			for (const auto& R : Runners)
			{
				Cries += R.bCries; Last = std::max(Last, R.End()); From = std::min(From, R.Wait); if (R.Pace > 760) Check(false, s, "fuite : il court trop vite");
				if (!R.bCries) for (float T = R.Wait; T < R.End(); T += 0.05f) { const auto W = ArcFuite::Where(R, T); if (std::hypot(W.P.X - M.Hero.X, W.P.Y - M.Hero.Y) < 190) { Check(false, s, "fuite : il passe à travers les héros"); break; } }
			}
			float Start = 0; bool bHit = false; // personne ne passe dans la caméra
			for (const auto& Sh : ArcFuite::Shots(M))
			{
				for (float K = 0; K < 1; K += 0.02f) for (const auto& R : Runners)
				{
					const auto W = ArcFuite::Where(R, Start + K * Sh.Time);
					bHit |= W.bShown && Sh.To[2] < 260 && std::hypot(W.P.X - Sh.From[0] - (Sh.To[0] - Sh.From[0]) * K, W.P.Y - Sh.From[1] - (Sh.To[1] - Sh.From[1]) * K) < 125;
				}
				Start += Sh.Time;
			}
			Check(!bHit, s, "fuite : quelqu'un traverse la camera");
			Check(Cries == 1, s, "fuite : personne ne crie"); Check(Last < 19, s, "fuite : trop longue");
			FuiteMax = std::max(FuiteMax, Last); FuiteFrom = std::min(FuiteFrom, From);
		}
		FNav Nav; Nav.Build(M); ArcVillage::FRng R(s + 1);
		for (int k = 0; k < 24; ++k)
		{
			M.Only = k % Rooms; const float Rad = k % 3 == 0 ? 32.f : k % 3 == 1 ? 42.f : 75.f; const FRect& B = M.Box[M.Only];
			const FPt A = M.Safe({ R.R(B.X0, B.X1), R.R(B.Y0, B.Y1) }, Rad), Z = M.Safe({ R.R(B.X0, B.X1), R.R(B.Y0, B.Y1) }, Rad);
			++Walks; if (Walk(M, Nav, A, Z, Rad) < 0) { ++Stuck; if (Stuck < 10) printf("coince graine %d salle %d rayon %.0f (%.0f,%.0f)->(%.0f,%.0f)\n", s, M.Only, Rad, A.X, A.Y, Z.X, Z.Y); }
		}
	}
	printf("%d villages, %zu plans de rue differents, au plus %zu elements, %.0f cm libres devant les portes\n%d trajets, %d coinces ; %d fautes\n", Count, Plans.size(), MostItems, Clear, Walks, Stuck, Bad);
	return Bad || Stuck;
}
