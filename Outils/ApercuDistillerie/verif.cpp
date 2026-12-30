// Vérifie la distillerie et le bonbon magique sans Unreal, et colore l'aperçu avec le vrai sucre.hlsl.
//   g++ -O2 -std=c++20 -I../../Source/Arcanes verif.cpp ../../Source/Arcanes/ArcMapCore.cpp -o /tmp/verif_distillerie
//   /tmp/verif_distillerie               vérifie tout
//   /tmp/verif_distillerie json          le plan de la distillerie, pour vue.py
//   /tmp/verif_distillerie sucre T F < points (6 float32 : place en cm, couleur) > couleurs (3 float32)
#include "ArcBonbonCore.h"
#include "ArcDistillerieCore.h"
#include "ArcMapCore.h"
#include "ArcOuestCore.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
using namespace ArcMap;

namespace Hlsl
{
	struct float3 { float x, y, z; float3(float A = 0, float B = 0, float C = 0) : x(A), y(B), z(C) {} };
	struct FColor { float x, y, z; };
	static float3 operator*(float3 A, float B) { return { A.x * B, A.y * B, A.z * B }; }
	static float dot(float3 A, float3 B) { return A.x * B.x + A.y * B.y + A.z * B.z; }
	static float saturate(float A) { return A < 0 ? 0 : A > 1 ? 1 : A; }
	static float frac(float A) { return A - std::floor(A); }
	static float lerp(float A, float B, float T) { return A + (B - A) * T; }
	static float3 lerp(float3 A, float3 B, float T) { return { lerp(A.x, B.x, T), lerp(A.y, B.y, T), lerp(A.z, B.z, T) }; }
	static float smoothstep(float A, float B, float X) { const float K = saturate((X - A) / (B - A)); return K * K * (3 - 2 * K); }
	using std::atan2; using std::min;
	static float3 Sucre(float3 P, float3 V, float T, float F)
	{
#include "../../Art/source/sucre.hlsl"
	}
}

static int Bad = 0;
static void Check(bool bOk, const char* What) { if (!bOk) { ++Bad; printf("FAUTE : %s\n", What); } }

int main(int C, char** A)
{
	if (C > 3 && !strcmp(A[1], "sucre"))
	{
		float In[6];
		while (fread(In, 4, 6, stdin) == 6) { const Hlsl::float3 R = Hlsl::Sucre({ In[0], In[1], In[2] }, { In[3], In[4], In[5] }, float(atof(A[2])), float(atof(A[3]))); const float Out[3] = { R.x, R.y, R.z }; fwrite(Out, 4, 3, stdout); }
		return 0;
	}
	FMap M; Generate(M, 1, OuestFloor);
	Check(M.Distils.size() == 1, "une distillerie sur la carte");
	const FDistil D = M.Distils[0]; const FHouse& Home = M.Houses[D.House];
	if (Home.Passage < 0) { printf("FAUTE : pas de porte\n"); return 1; }
	M.Passages[Home.Passage].bOpen = true; // la porte est brisée
	auto At = [&](ArcDistillerie::FSpot S) { return ArcOuest::At(Home, S.V, S.U); };
	if (C > 1 && !strcmp(A[1], "json"))
	{
		printf("{\"seuil\":[%.0f,%.0f],\"fixes\":[", D.P.X, D.P.Y);
		bool bFirst = true;
		for (const FItem& I : Home.Items) { float V, U; ArcOuest::Local(Home, I.X, I.Y, V, U); printf("%s[\"%s\",%.1f,%.1f,%.1f,%.1f,%.3f,%.3f,%.3f]", bFirst ? "" : ",", I.Name, U, V, I.Z - Home.Z, I.Yaw - Home.Yaw + 180, I.SX, I.SY, I.SZ); bFirst = false; }
		printf("],\"mobiles\":[");
		struct { const char* Name; ArcDistillerie::FSpot S; } Moving[] = { { "distillerie_chaudron", ArcDistillerie::Cauldron }, { "sorcier_bonbon", ArcDistillerie::Hostage }, { "distillerie_alambic", ArcDistillerie::Still }, { "distillerie_presse", ArcDistillerie::Press }, { "distillerie_guirlande", ArcDistillerie::Garland }, { "distillerie_boulet", ArcDistillerie::Ball } };
		for (const auto& K : Moving) printf("%s[\"%s\",%.0f,%.0f,%.0f]", &K == Moving ? "" : ",", K.Name, K.S.U, K.S.V, K.S.Yaw);
		printf("],\"bonbons\":["); for (int i = 0; i < ArcDistillerie::Floor; ++i) printf("%s[%.0f,%.0f]", i ? "," : "", ArcDistillerie::Sweet[i].U, ArcDistillerie::Sweet[i].V);
		printf("]}\n");
		return 0;
	}

	// ----- La pièce -----
	const FCamp* Camp = nullptr; const FStash* Door = nullptr;
	for (const FCamp& K : M.Camps) if (K.Quarter == D.Quarter && K.Id == D.Camp) Camp = &K;
	for (const FStash& S : M.Stashes) if (S.Quarter == D.Quarter && S.Id == D.Door) Door = &S;
	Check(Camp && Door && Camp->Door == D.Door, "la porte et ses bandits");
	for (const FStash& S : M.Stashes) if (S.Quarter == D.Quarter) Check(S.Id <= D.Door || S.Id > D.Door + ArcDistillerie::Sweets, "numero d'un bonbon deja pris");
	for (const auto& S : ArcDistillerie::Sweet) { const FPt P = At(S); Check(M.Free(P.X, P.Y, 48), "bonbon dans un meuble"); }
	if (Camp) { const FPt K = Camp->P; int Room = 0; for (int i = 0; i < 4; ++i) { const float T = i * 1.5708f; Room += M.Free(K.X + 190 * std::cos(T), K.Y + 190 * std::sin(T), 45); } Check(Room == 4, "les quatre bandits tiennent autour de leur place"); }
	// la place du sorcier n'est qu'à lui, et l'on arrive assez près pour lui parler (2,8 m)
	{ const FPt H = At(ArcDistillerie::Hostage); int Near = 0; for (int i = 0; i < 36; ++i) { const float T = i * 0.17453f; Near += M.Free(H.X + 150 * std::cos(T), H.Y + 150 * std::sin(T), 45); } Check(Near >= 5, "on ne peut pas approcher le sorcier"); }
	// de la rue à chaque bonbon, à pied, pour un héros et pour un bandit
	FNav Nav;
	for (float R : { 34.f, 42.f, 45.f }) for (int k = 0; k < ArcDistillerie::Sweets; ++k) for (float V : { -900.f, -300.f, 0.f, 700.f })
	{
		FPt P = ArcOuest::At(Home, V, -700); const FPt To = At(ArcDistillerie::Sweet[k]); P = M.Safe(P, R);
		M.MidX = std::round(P.X / Cell) * Cell; M.MidY = std::round(P.Y / Cell) * Cell; // comme AArcArena::Follow
		 Nav.Build(M);
		bool bThere = false;
		for (int i = 0; i < 400 && !bThere; ++i)
		{
			const FPt G = Nav.Steer(P, To, R); const float A0 = std::atan2(G.Y - P.Y, G.X - P.X); bool bMoved = false;
			for (float T : { 0.f, 0.35f, -0.35f, 0.7f, -0.7f, 1.05f, -1.05f, 1.4f, -1.4f }) { const FPt Q{ P.X + std::cos(A0 + T) * 12 * std::cos(T), P.Y + std::sin(A0 + T) * 12 * std::cos(T) }; if (M.Free(Q.X, Q.Y, R)) { P = Q; bMoved = true; break; } }
			if (!bMoved) break;
			bThere = std::hypot(P.X - To.X, P.Y - To.Y) < 70;
		}
		float SV, SU; ArcOuest::Local(Home, P.X, P.Y, SV, SU);
		if (!bThere) printf("coince : rayon %.0f, depart %.0f, bonbon %d, arrete en U %.0f V %.0f\n", R, V, k, SU, SV);
		Check(bThere, "le chemin de la rue au bonbon");
	}

	// ----- Rien ne clignote : à un point fixe du héros, combien de changements nets de clarté par seconde ? -----
	float Worst = 0;
	for (float V : { 0.05f, 0.3f, 0.7f, 1.f }) for (float Z = -90; Z < 90; Z += 13) for (float Y = -30; Y <= 30; Y += 20)
	{
		int Flips = 0; float Turn = 0, Last = 0; bool bUp = true;
		for (float T = 0; T < 20; T += 1 / 60.f)
		{
			const float L = Hlsl::dot(Hlsl::Sucre({ 25, Y, Z }, { V, V, V }, T, 1), { 0.2126f, 0.7152f, 0.0722f });
			if (T == 0) Turn = L;
			if (bUp ? L > Turn : L < Turn) Turn = L;
			else if (std::fabs(L - Turn) > 0.1f) { bUp = !bUp; Turn = L; ++Flips; }
			Check(T == 0 || std::fabs(L - Last) < 0.12f, "la couleur saute d'une image a l'autre"); Last = L;
		}
		Worst = std::max(Worst, Flips / 2 / 20.f);
	}
	printf("eclats par seconde en un point du heros : %.2f au plus (limite d'accessibilite : 3)\n", Worst);
	Check(Worst < 1.f, "trop d'eclats");
	Check(ArcBonbon::Force(0) == 0 && ArcBonbon::Force(1) == 1 && ArcBonbon::Force(ArcBonbon::Seconds) < 1e-4f, "le fondu");
	for (int i = 0; i < ArcBonbon::Colors; ++i) { float H[3]; ArcBonbon::Hue(float(i) / ArcBonbon::Colors + 1e-5f, H); Check(std::fabs(H[0] - ArcBonbon::Candy[i][0]) < 0.01f, "les couleurs dans l'ordre"); }
	{ const Hlsl::float3 V(0.4f, 0.2f, 0.1f), R = Hlsl::Sucre({ 10, 10, 10 }, V, 3, 0); Check(R.x == V.x && R.y == V.y && R.z == V.z, "sans force, le heros garde ses couleurs"); }
	for (int i = 0; i < ArcBonbon::Crumbs; ++i) for (float T = 0; T < ArcBonbon::CrumbLife; T += 0.05f) { const auto B = ArcBonbon::Crumb(i, T); Check(B.Size >= 0 && B.Z >= 5 && std::hypot(B.X, B.Y) < 140, "une miette s'egare"); }
	for (float T = 0; T < 40; T += 0.02f) for (int i = 0; i < ArcDistillerie::Puffs; ++i) { const auto P = ArcDistillerie::Puff(i, T); Check(P.Size >= 0 && P.Size < 1.4f && P.Z > 900, "un nuage s'egare"); }
	Check(ArcDistillerie::Hop(ArcDistillerie::Joy) < 0.01f, "les gestes finissent au sol");
	printf("%d fautes\n", Bad);
	return Bad != 0;
}
