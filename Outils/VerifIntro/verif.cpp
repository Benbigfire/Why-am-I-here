// Vérifie les plans de l'intro sans Unreal : à chaque instant, quelle part de l'image est collée à l'objectif ?
//   python3 boites.py > boites.txt
//   g++ -O2 -std=c++17 -I../../Source/Arcanes verif.cpp ../../Source/Arcanes/ArcMapCore.cpp -o verif && ./verif boites.txt 40
#include "ArcIntroCore.h"
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>
using namespace ArcMap;
using ArcIntroCore::Pi;

struct FBox { float X0, X1, Y0, Y1, Z0, Z1; };
struct FSolid { float X, Y, Z, C, S; FBox B; }; // boîte tournée autour de Z
static std::map<std::string, FBox> Sizes;

static std::vector<FSolid> Solids(const FMap& M)
{
	std::vector<FSolid> Out;
	for (const FItem& I : M.Items)
	{
		if (I.Room != Always && (I.Room == ByPlace ? M.RoomAt(I.X, I.Y) : I.Room) != 0) continue; // l'intro reste dans la première salle
		const auto It = Sizes.find(I.Name);
		if (It == Sizes.end() || !strncmp(I.Name, "pave_", 5) || !strcmp(I.Name, "nuage")) continue;
		const FBox& B = It->second;
		const float A = (I.Yaw - 90) * Pi / 180; // les modèles regardent vers +Y
		Out.push_back({ I.X, I.Y, I.Z, std::cos(A), std::sin(A), { B.X0 * I.SX, B.X1 * I.SX, B.Y0 * I.SY, B.Y1 * I.SY, B.Z0 * I.SZ, B.Z1 * I.SZ } });
	}
	return Out;
}

/** Distance où un rayon touche une boîte ; 0 si l'on est dedans. */
static float Hit(const FSolid& S, const FSpot& E, const float* D)
{
	const float Px = E.X - S.X, Py = E.Y - S.Y;
	const float P[3] = { Px * S.C + Py * S.S, -Px * S.S + Py * S.C, E.Z - S.Z }, V[3] = { D[0] * S.C + D[1] * S.S, -D[0] * S.S + D[1] * S.C, D[2] };
	const float Lo[3] = { S.B.X0, S.B.Y0, S.B.Z0 }, Hi[3] = { S.B.X1, S.B.Y1, S.B.Z1 };
	float T0 = 0, T1 = 1e9f;
	for (int k = 0; k < 3; ++k)
	{
		if (std::abs(V[k]) < 1e-6f) { if (P[k] < Lo[k] || P[k] > Hi[k]) return 1e9f; continue; }
		float A = (Lo[k] - P[k]) / V[k], B = (Hi[k] - P[k]) / V[k];
		if (A > B) std::swap(A, B);
		T0 = std::max(T0, A); T1 = std::min(T1, B);
	}
	return T0 <= T1 ? T0 : 1e9f;
}

/** Part de l'image à moins de Near cm de l'objectif. */
static float Blocked(const std::vector<FSolid>& All, const FSpot& E, const FSpot& L, float Fov, float Near)
{
	float F[3] = { L.X - E.X, L.Y - E.Y, L.Z - E.Z }; const float N = std::sqrt(F[0] * F[0] + F[1] * F[1] + F[2] * F[2]); for (float& f : F) f /= N;
	const float H = std::hypot(F[0], F[1]), Rt[3] = { -F[1] / H, F[0] / H, 0 }, Up[3] = { -F[2] * F[0] / H, -F[2] * F[1] / H, H };
	std::vector<const FSolid*> Close;
	for (const FSolid& S : All) if (std::hypot(S.X - E.X, S.Y - E.Y) < Near + 260) Close.push_back(&S);
	const float T = std::tan(Fov * Pi / 360); int In = 0;
	for (int i = 0; i < 24; ++i) for (int j = 0; j < 15; ++j)
	{
		const float U = ((i + 0.5f) / 12 - 1) * T, V = (1 - (j + 0.5f) / 7.5f) * T / 1.6f;
		const float D[3] = { F[0] + Rt[0] * U + Up[0] * V, F[1] + Rt[1] * U + Up[1] * V, F[2] + Up[2] * V }, Len = std::sqrt(1 + U * U + V * V);
		for (const FSolid* S : Close) if (Hit(*S, E, D) * Len < Near) { ++In; break; }
	}
	return In / 360.f;
}

int main(int Argc, char** Argv)
{
	FILE* Fp = Argc > 1 ? fopen(Argv[1], "r") : nullptr;
	if (!Fp) { puts("il manque boites.txt (python3 boites.py > boites.txt)"); return 1; }
	char Name[64]; FBox B;
	while (fscanf(Fp, "%63s %f %f %f %f %f %f", Name, &B.X0, &B.X1, &B.Y0, &B.Y1, &B.Z0, &B.Z1) == 7) Sizes[Name] = B;
	fclose(Fp);
	const int Count = Argc > 2 ? atoi(Argv[2]) : 40;
	const float Fov[3][2] = { { 40, 34 }, { 45, 40 }, { 45, 55 } };
	int Bad[2][3] = {}, Films = 0, Tight = 0, Backs = 0; float Worst[2][3] = {};
	const int e = 1; // l'intro ne se joue qu'au premier étage
	for (int s = 0; s < Count; ++s)
	{
		FMap M; Generate(M, s, e); ++Films;
		const std::vector<FSolid> All = Solids(M);
		for (int k = 0; k < 3; ++k)
		{
			const FPt P = M.Piles[k];
			const float Z = M.RoomZ(M.RoomAt(P.X, P.Y));
			const ArcIntroCore::FPath New = ArcIntroCore::Around(M, P, ArcIntroCore::Turns[k]);
			Tight += !New.bClear;
			const float Front = ArcIntroCore::Face(M, P);
			for (const FSpot& E : { New.From, New.To }) { const float C = std::cos(std::atan2(E.Y - P.Y, E.X - P.X) - Front); if (C < 0.35f) { ++Backs; break; } }
			// l'ancien trajet : toujours le même décalage, ramené au point libre voisin
			static const float Old[3][2][3] = { { { -520, -320, 55 }, { -240, 170, 40 } }, { { 380, -380, 130 }, { -380, -300, 90 } }, { { 260, 300, 70 }, { 220, 260, 320 } } };
			FPt A = M.Safe({ P.X + Old[k][0][0], P.Y + Old[k][0][1] }, 40), C{ P.X + Old[k][1][0], P.Y + Old[k][1][1] };
			if (k < 2) C = M.Safe(C, 40);
			const FSpot From[2] = { { A.X, A.Y, Z + Old[k][0][2] }, New.From }, To[2] = { { C.X, C.Y, Z + Old[k][1][2] }, New.To };
			const FSpot Look{ P.X, P.Y, Z + 25 };
			for (int v = 0; v < 2; ++v)
			{
				float Max = 0;
				for (int i = 0; i <= 10; ++i)
				{
					const float T = i / 10.f; auto Mix = [&](const FSpot& X, const FSpot& Y) { return FSpot{ X.X + (Y.X - X.X) * T, X.Y + (Y.Y - X.Y) * T, X.Z + (Y.Z - X.Z) * T }; };
					Max = std::max(Max, Blocked(All, Mix(From[v], To[v]), Look, Fov[k][0] + (Fov[k][1] - Fov[k][0]) * T, 150));
				}
				// puis le grand zoom arrière, depuis la fin du troisième plan
				const float Cx = (M.Box[0].X0 + M.Box[0].X1) / 2, Cy = (M.Box[0].Y0 + M.Box[0].Y1) / 2;
				if (k == 2) for (int i = 0; i <= 20; ++i)
				{
					const float T = i / 20.f, U = T * T * (3 - 2 * T); auto Mix = [&](const FSpot& X, const FSpot& Y) { return FSpot{ X.X + (Y.X - X.X) * U, X.Y + (Y.Y - X.Y) * U, X.Z + (Y.Z - X.Z) * U }; };
					Max = std::max(Max, Blocked(All, Mix(To[v], { Cx - 3300, Cy, 3900 }), Mix(Look, { Cx, Cy, 0 }), 55 + 7 * U, 150));
				}
				Bad[v][k] += Max > 0.25f; Worst[v][k] = std::max(Worst[v][k], Max);
			}
		}
	}
	for (int v = 0; v < 2; ++v) for (int k = 0; k < 3; ++k)
		printf("%s, plan %d%s : image bouchee (plus du quart a moins de 1,5 m) dans %d films sur %d, au pire %.0f %%\n", v ? "nouveau" : "ancien ", k + 1, k == 2 ? " et zoom arriere" : "", Bad[v][k], Count, 100 * Worst[v][k]);
	printf("trajets serres (moins de 90 cm de libre) ou de dos : %d\n", Tight);
	printf("tas filmes de dos ou presque (plus de 70 degres) : %d sur %d\n", Backs, 3 * Count);
	return Backs + Bad[1][0] + Bad[1][1] + Bad[1][2] ? 1 : 0;
}
