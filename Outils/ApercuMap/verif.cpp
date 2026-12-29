// Vérifie la génération des étages et la marche des monstres sans Unreal, et écrit une map en JSON pour l'aperçu.
//   g++ -O2 -std=c++17 -I../../Source/Arcanes verif.cpp ../../Source/Arcanes/ArcMapCore.cpp -o verif
//   ./verif 3000 0          vérifie 3000 maps à partir de la graine 0 (plusieurs en parallèle : changer la graine)
//   ./verif json 12 1       écrit la map de graine 12, étage 1 (puis, pour essayer un autre angle de caméra : 46 0)
#include "ArcMapCore.h"
#include "ArcCouchFrame.h"
#include "ArcCasseCore.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
using namespace ArcMap;

static void Pts(const FMap& M, const char* K, const std::vector<FPt>& V) { printf("\"%s\":[", K); for (size_t i = 0; i < V.size(); ++i) printf("%s[%.1f,%.1f,%.1f]", i ? "," : "", V[i].X, V[i].Y, M.FloorAt(V[i].X, V[i].Y)); printf("],\n"); }
static void Recs(const char* K, const std::vector<FRect>& V) { printf("\"%s\":[", K); for (size_t i = 0; i < V.size(); ++i) printf("%s[%.0f,%.0f,%.0f,%.0f,%.0f]", i ? "," : "", V[i].X0, V[i].X1, V[i].Y0, V[i].Y1, V[i].Z); printf("],\n"); }

static void Json(const FMap& M, ArcCouchFrame::FAngle View)
{
	printf("{\"items\":[");
	for (size_t i = 0; i < M.Items.size(); ++i) { const FItem& I = M.Items[i]; printf("%s[\"%s\",%.1f,%.1f,%.1f,%.1f,%.3f,%.3f,%.3f,%d,%d]", i ? ",\n" : "", I.Name, I.X, I.Y, I.Z, I.Yaw, I.SX, I.SY, I.SZ, int(I.Tint), I.Room == ByPlace ? M.RoomAt(I.X, I.Y) : I.Room); }
	for (const FBreak& B : M.Breaks) printf(",\n[\"%s\",%.1f,%.1f,%.1f,%.1f,%.2f,%.2f,%.2f,0,%d]", ArcCasse::Of(B.Kind).Name, B.X, B.Y, B.Z, B.Yaw, ArcCasse::Scale, ArcCasse::Scale, ArcCasse::Scale, M.RoomAt(B.X, B.Y));
	for (const FHang& H : M.Hangs) printf(",\n[\"cage_%d\",%.1f,%.1f,%.1f,%.1f,%.3f,%.3f,%.3f,0,%d]", H.Model, H.X, H.Y, H.Z, H.Yaw, H.Scale, H.Scale, H.Scale, M.RoomAt(H.X, H.Y));
	for (const FPt& P : M.Flies) for (int i = 0; i < 3; ++i) { const ArcCasse::FBit F = ArcCasse::Fly(i, P.X + i, 0); printf(",\n[\"mouche\",%.1f,%.1f,%.1f,%.1f,1,1,1,0,%d]", P.X + F.P.X, P.Y + F.P.Y, M.FloorAt(P.X, P.Y) + F.P.Z, F.Turn, M.RoomAt(P.X, P.Y)); }
	printf("],\n\"cells\":[");
	for (int i = 0; i < N; ++i) { printf("%s\"", i ? "," : ""); for (int j = 0; j < N; ++j) putchar(" .~="[int(M.Cells[i][j])]); printf("\""); }
	printf("],\n");
	Pts(M, "metal", M.Metal); Pts(M, "fires", M.Fires); Pts(M, "candles", M.Candles); Pts(M, "oil", M.Oil); Pts(M, "spawns", M.Spawns); Pts(M, "piles", M.Piles); Pts(M, "windows", M.Windows);
	Recs("ground", M.Ground); Recs("water", M.Water); Recs("bridges", M.Bridges);
	Pts(M, "places", { M.Hero, M.Loot, M.Chest, M.Stairs, M.Boss, M.Exit });
	Pts(M, "entrees", std::vector<FPt>(M.Enter, M.Enter + Rooms));
	printf("\"gates\":["); for (int k = 0; k < Rooms - 1; ++k) printf("%s[%.1f,%.1f,%.1f,%.1f]", k ? "," : "", M.Gates[k].P.X, M.Gates[k].P.Y, M.Gates[k].Z, M.Gates[k].Yaw); printf("],\n");
	Recs("salles", std::vector<FRect>(M.Box, M.Box + Rooms));
	printf("\"toiles\":[[%.0f,%.0f,%.0f,%.0f]", M.Balcony.X, M.Balcony.Y, M.Balcony.Z, M.Balcony.Yaw); for (const FCanvas& C : M.Canvas) printf(",[%.0f,%.0f,%.0f,%.0f]", C.X, C.Y, C.Z, C.Yaw); printf("],\n");
	// la caméra du jeu dans chaque salle, sur un écran de Steam Deck : x, y, z visés et distance
	printf("\"cadres\":[");
	for (int k = 0; k < Rooms; ++k)
	{
		std::vector<ArcCouchFrame::FPoint> P;
		for (const FSpot& C : M.Shown(k, ArcCouchFrame::WallShown)) P.push_back({ C.X, C.Y, C.Z });
		const ArcCouchFrame::FFrame F = ArcCouchFrame::Fit(P.data(), int(P.size()), 1.6f, View);
		printf("%s[%.0f,%.0f,%.0f,%.0f]", k ? "," : "", F.Center.X, F.Center.Y, F.Center.Z, F.Dist);
	}
	printf("],\n");
	printf("\"angle\":[%.0f,%.0f],\n", View.Pitch, View.Yaw);
	printf("\"sortie\":[%.0f,%.0f,%.0f],\n", M.Exit.X, M.Exit.Y, M.FloorAt(M.Exit.X, M.Exit.Y));
	if (M.Kind == EKind::Forge) { Pts(M, "bassins", std::vector<FPt>(M.Vats, M.Vats + 4)); Pts(M, "enclume", { M.Anvil }); }
	printf("\"hx\":%.0f,\"hy\":%.0f,\"kind\":%d}\n", M.Hx, M.Hy, int(M.Kind));
}

/** Avance en glissant le long des obstacles, comme une capsule Unreal. */
static void Slide(const FMap& M, FPt& P, FPt D, float Step, float R)
{
	const float A0 = std::atan2(D.Y, D.X);
	for (float O : { 0.f, 0.35f, -0.35f, 0.7f, -0.7f, 1.05f, -1.05f, 1.4f, -1.4f })
	{
		const FPt Q{ P.X + std::cos(A0 + O) * Step * std::cos(O), P.Y + std::sin(A0 + O) * Step * std::cos(O) };
		if (M.Free(Q.X, Q.Y, R)) { P = Q; return; }
	}
}

/** Le torse d'un héros est-il caché à la caméra du jeu (angle de ArcCouchFrame.h) par un mur ou un pilier ? */
static bool Hidden(const FMap& M, FPt P)
{
	static const float Rise = std::tan(ArcCouchFrame::Rad(ArcCouchFrame::PitchDeg)), Cx = std::cos(ArcCouchFrame::Rad(ArcCouchFrame::YawDeg)), Cy = std::sin(ArcCouchFrame::Rad(ArcCouchFrame::YawDeg));
	const float Foot = M.FloorAt(P.X, P.Y);
	for (float T = 0; T < 320; T += 5)
	{
		// hauteurs comptées depuis le sol de la salle traversée par le regard
		const float X = P.X - T * Cx, Y = P.Y - T * Cy;
		const float Z = Foot + 120 + T * Rise - M.RoomZ(M.RoomAt(X, Y));
		for (const FPost& O : M.Posts) if (O.H > Z && std::hypot(O.X - X, O.Y - Y) < O.R) return true;
		for (const FWall& W : M.Inner)
		{
			const float Dx = W.B.X - W.A.X, Dy = W.B.Y - W.A.Y, L = Dx * Dx + Dy * Dy, K = std::min(1.f, std::max(0.f, ((X - W.A.X) * Dx + (Y - W.A.Y) * Dy) / L));
			if (W.Z + W.H > Foot + 120 + T * Rise && std::hypot(X - W.A.X - Dx * K, Y - W.A.Y - Dy * K) < W.T) return true;
		}
		for (const FRim& R : M.Rim) if (R.Room == M.RoomAt(P.X, P.Y) && R.Z + R.H > Foot + 120 + T * Rise && std::hypot(R.C.X - X, R.C.Y - Y) < 60) return true;
	}
	return false;
}

int main(int Argc, char** Argv)
{
	if (Argc > 3 && !strcmp(Argv[1], "json")) { FMap M; Generate(M, atoi(Argv[2]), atoi(Argv[3])); ArcCouchFrame::FAngle V; if (Argc > 5) { V.Pitch = float(atof(Argv[4])); V.Yaw = float(atof(Argv[5])); } Json(M, V); return 0; }
	const int Count = Argc > 1 ? atoi(Argv[1]) : 500;
	const int First = Argc > 2 ? atoi(Argv[2]) : 0;
	std::mt19937 Rg(First + 1);
	auto U = [&](float A, float B) { return A + (B - A) * (Rg() / 4294967296.f); };
	int Broken = 0, BadB = 0, Few = 0, Cages = 0, Turds = 0; int Spots = 0, Caches = 0, Walks = 0, Stuck = 0, Steps = 0, StuckOld = 0, Bad = 0; double WetK[5] = {}; double Area = 0, Wet = 0, Time = 0, MaxT = 0; size_t MaxW = 0, MaxI = 0, MaxF = 0;
	for (int s = First; s < First + Count; ++s)
	{
		FMap M; Generate(M, s, 1 + s % 5);
		for (float X = -Half + 50; X < Half; X += 100) for (float Y = -Half + 50; Y < Half; Y += 100) { Area += M.At(X, Y) != ECell::Vide; Wet += M.At(X, Y) == ECell::Eau; WetK[s % 5] += M.At(X, Y) == ECell::Eau; }
		// chaque salle de combat a ses objets à briser (sinon il manquerait des pièces), jamais sur un départ de monstre ni dans l'eau
		{ int Per[Rooms] = {}; for (const FBreak& B : M.Breaks) { const float R = ArcCasse::Of(B.Kind).R; ++Per[M.RoomAt(B.X, B.Y)]; ++Broken; if (!M.Free(B.X, B.Y, R) || M.At(B.X, B.Y) != ECell::Sol) ++BadB; for (const FPt& S : M.Spawns) BadB += std::hypot(S.X - B.X, S.Y - B.Y) < R + 100; for (int k = 0; k < Rooms; ++k) BadB += std::hypot(M.Enter[k].X - B.X, M.Enter[k].Y - B.Y) < R + 120; }
			for (int k = 0; k < Fights; ++k) { if (Per[k] < 5) { ++Few; printf("graine %d salle %d : %d objets a briser\n", s, k, Per[k]); } } Cages += int(M.Hangs.size()); Turds += int(M.Flies.size()); }
		MaxW = std::max(MaxW, M.Water.size()); MaxI = std::max(MaxI, M.Items.size()); MaxF = std::max(MaxF, M.Fires.size());
		for (float X = -Half; X < Half; X += 40) for (float Y = -Half; Y < Half; Y += 40) if (M.Free(X, Y, 34)) { ++Spots; Caches += Hidden(M, { X, Y }); }
		// marches : jamais plus de 30 cm d'un pas de 20 cm à l'autre là où l'on tient debout
		for (float X = -Half; X < Half; X += 20) for (float Y = -Half; Y < Half; Y += 20) if (M.Free(X, Y, 25))
			for (int d = 0; d < 2; ++d) if (M.Free(X + 20 * d, Y + 20 * (1 - d), 25) && std::abs(M.FloorAt(X, Y) - M.FloorAt(X + 20 * d, Y + 20 * (1 - d))) > 30) ++Steps;
		FNav Nav; Nav.Build(M);
		for (int k = 0; k < 15; ++k)
		{
			M.Only = k % 5; // tout le monde est enfermé dans la même salle
			const float R = k % 3 == 0 ? 32.f : k % 3 == 1 ? 42.f : 75.f;
			const FPt A = M.Safe({ U(-Half, Half), U(-Half, Half) }, R), B = k < 10 ? M.Safe({ U(-Half, Half), U(-Half, Half) }, 34.f) : M.Gates[M.Only].Front; // les derniers vont à la porte
			if (!M.Free(A.X, A.Y, R)) ++Bad;
			const float Reach = R > 60.f ? 255.f : 145.f; // portée des coups : gobelin, ogre
			auto Walk = [&](bool bNav)
			{
				FPt P = A; float T = 0;
				while (std::hypot(P.X - B.X, P.Y - B.Y) > Reach && T < 60.f)
				{
					const FPt Aim = bNav ? Nav.Steer(P, B, R) : B;
					Slide(M, P, { Aim.X - P.X, Aim.Y - P.Y }, 330.f / 30, R); T += 1.f / 30;
				}
				return T;
			};
			const float T = Walk(true); ++Walks; Stuck += T >= 60.f; if (T >= 60.f) printf("coince : graine %d, rayon %.0f, de (%.0f,%.0f) a (%.0f,%.0f)\n", s, R, A.X, A.Y, B.X, B.Y); Time += T; MaxT = std::max(MaxT, double(T));
			StuckOld += Walk(false) >= 60.f;
		}
	}
	printf("%d maps, %.0f m2 en moyenne dont %.0f%% d'eau\n", Count, Area / Count, 100 * Wet / Area);
	printf("eau par etage :"); for (double W : WetK) printf(" %.0f m2", W * 5 / Count); printf("\n");
	printf("departs invalides : %d\n%d trajets, coinces : %d avec contournement, %d en ligne droite ; %.1f s en moyenne, %.1f s au pire\n", Bad, Walks, Stuck, StuckOld, Time / Walks, MaxT);
	printf("marches trop hautes : %d\n", Steps);
	printf("torse du heros cache a la camera : %.2f %% des places\n", 100.0 * Caches / Spots);
	printf("au plus : %zu plans d'eau, %zu elements de decor, %zu braseros\n", MaxW, MaxI, MaxF);
	printf("objets a briser : %d, mal places : %d, salles qui en manquent : %d ; cages : %d ; nuees de mouches : %d\n", Broken, BadB, Few, Cages, Turds);
	return Stuck || Bad || Steps || BadB || Few;
}
