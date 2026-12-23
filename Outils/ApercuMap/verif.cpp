// Vérifie la génération des étages et la marche des monstres sans Unreal, et écrit une map en JSON pour l'aperçu.
//   g++ -O2 -std=c++17 -I../../Source/Arcanes verif.cpp ../../Source/Arcanes/ArcMapCore.cpp -o verif
//   ./verif 3000 0          vérifie 3000 maps à partir de la graine 0 (plusieurs en parallèle : changer la graine)
//   ./verif json 12 1       écrit la map de graine 12, étage 1
#include "ArcMapCore.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
using namespace ArcMap;

static void Pts(const char* K, const std::vector<FPt>& V) { printf("\"%s\":[", K); for (size_t i = 0; i < V.size(); ++i) printf("%s[%.1f,%.1f]", i ? "," : "", V[i].X, V[i].Y); printf("],\n"); }
static void Recs(const char* K, const std::vector<FRect>& V) { printf("\"%s\":[", K); for (size_t i = 0; i < V.size(); ++i) printf("%s[%.0f,%.0f,%.0f,%.0f]", i ? "," : "", V[i].X0, V[i].X1, V[i].Y0, V[i].Y1); printf("],\n"); }

static void Json(const FMap& M)
{
	printf("{\"items\":[");
	for (size_t i = 0; i < M.Items.size(); ++i) { const FItem& I = M.Items[i]; printf("%s[\"%s\",%.1f,%.1f,%.1f,%.1f,%.3f,%.3f,%.3f,%d]", i ? ",\n" : "", I.Name, I.X, I.Y, I.Z, I.Yaw, I.SX, I.SY, I.SZ, int(I.Tint)); }
	printf("],\n\"cells\":[");
	for (int i = 0; i < N; ++i) { printf("%s\"", i ? "," : ""); for (int j = 0; j < N; ++j) putchar(" .~="[int(M.Cells[i][j])]); printf("\""); }
	printf("],\n");
	Pts("metal", M.Metal); Pts("fires", M.Fires); Pts("candles", M.Candles); Pts("oil", M.Oil); Pts("spawns", M.Spawns); Pts("piles", M.Piles); Pts("windows", M.Windows);
	Recs("ground", M.Ground); Recs("water", M.Water); Recs("bridges", M.Bridges);
	Pts("places", { M.Hero, M.Loot, M.Chest, M.Stairs });
	printf("\"rad\":%.0f,\"kind\":%d}\n", M.Rad, int(M.Kind));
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

/** Le torse d'un héros est-il caché à la caméra (inclinée à 56 degrés, au sud) par un mur ou un pilier ? */
static bool Hidden(const FMap& M, FPt P)
{
	for (float T = 0; T < 200; T += 5)
	{
		const float X = P.X - T, Z = 120 + T * 1.48f;
		for (const FPost& O : M.Posts) if (O.H > Z && std::hypot(O.X - X, O.Y - P.Y) < O.R) return true;
		for (const FWall& W : M.Inner)
		{
			const float Dx = W.B.X - W.A.X, Dy = W.B.Y - W.A.Y, L = Dx * Dx + Dy * Dy, K = std::min(1.f, std::max(0.f, ((X - W.A.X) * Dx + (P.Y - W.A.Y) * Dy) / L));
			if (W.H > Z && std::hypot(X - W.A.X - Dx * K, P.Y - W.A.Y - Dy * K) < W.T) return true;
		}
		for (const FRim& R : M.Rim) if (R.H > Z && std::hypot(X, P.Y) > M.Rad && std::hypot(X, P.Y) < M.Rad + 84 && std::hypot(R.C.X - X, R.C.Y - P.Y) < 110) return true;
	}
	return false;
}

int main(int Argc, char** Argv)
{
	if (Argc > 3 && !strcmp(Argv[1], "json")) { FMap M; Generate(M, atoi(Argv[2]), atoi(Argv[3])); Json(M); return 0; }
	const int Count = Argc > 1 ? atoi(Argv[1]) : 500;
	const int First = Argc > 2 ? atoi(Argv[2]) : 0;
	std::mt19937 Rg(First + 1);
	auto U = [&](float A, float B) { return A + (B - A) * (Rg() / 4294967296.f); };
	int Spots = 0, Caches = 0, Walks = 0, Stuck = 0, StuckOld = 0, Bad = 0; double WetK[5] = {}; double Area = 0, Wet = 0, Time = 0, MaxT = 0; size_t MaxW = 0, MaxI = 0, MaxF = 0;
	for (int s = First; s < First + Count; ++s)
	{
		FMap M; Generate(M, s, 1 + s % 5);
		for (float X = -Half + 50; X < Half; X += 100) for (float Y = -Half + 50; Y < Half; Y += 100) { Area += M.At(X, Y) != ECell::Vide; Wet += M.At(X, Y) == ECell::Eau; WetK[s % 5] += M.At(X, Y) == ECell::Eau; }
		MaxW = std::max(MaxW, M.Water.size()); MaxI = std::max(MaxI, M.Items.size()); MaxF = std::max(MaxF, M.Fires.size());
		for (float X = -Half; X < Half; X += 40) for (float Y = -Half; Y < Half; Y += 40) if (M.Free(X, Y, 34)) { ++Spots; Caches += Hidden(M, { X, Y }); }
		FNav Nav; Nav.Build(M);
		for (int k = 0; k < 12; ++k)
		{
			const float R = k % 3 == 0 ? 32.f : k % 3 == 1 ? 42.f : 75.f;
			const FPt A = M.Safe({ U(-Half, Half), U(-Half, Half) }, R), B = M.Safe({ U(-Half, Half), U(-Half, Half) }, 34.f);
			if (!M.Free(A.X, A.Y, R)) ++Bad;
			const float Reach = R > 60.f ? 255.f : 145.f; // portée des coups : gobelin, ogre
			auto Walk = [&](bool bNav)
			{
				FPt P = A; float T = 0;
				while (std::hypot(P.X - B.X, P.Y - B.Y) > Reach && T < 40.f)
				{
					const FPt Aim = bNav ? Nav.Steer(P, B, R) : B;
					Slide(M, P, { Aim.X - P.X, Aim.Y - P.Y }, 330.f / 30, R); T += 1.f / 30;
				}
				return T;
			};
			const float T = Walk(true); ++Walks; Stuck += T >= 40.f; if (T >= 40.f) printf("coince : graine %d, rayon %.0f, de (%.0f,%.0f) a (%.0f,%.0f)\n", s, R, A.X, A.Y, B.X, B.Y); Time += T; MaxT = std::max(MaxT, double(T));
			StuckOld += Walk(false) >= 40.f;
		}
	}
	printf("%d maps, %.0f m2 en moyenne dont %.0f%% d'eau\n", Count, Area / Count, 100 * Wet / Area);
	printf("eau par etage :"); for (double W : WetK) printf(" %.0f m2", W * 5 / Count); printf("\n");
	printf("departs invalides : %d\n%d trajets, coinces : %d avec contournement, %d en ligne droite ; %.1f s en moyenne, %.1f s au pire\n", Bad, Walks, Stuck, StuckOld, Time / Walks, MaxT);
	printf("torse du heros cache a la camera : %.2f %% des places\n", 100.0 * Caches / Spots);
	printf("au plus : %zu plans d'eau, %zu elements de decor, %zu braseros\n", MaxW, MaxI, MaxF);
	return Stuck || Bad;
}
