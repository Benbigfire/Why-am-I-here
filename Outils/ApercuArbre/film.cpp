// Petits films des capacités de l'arbre, hors d'Unreal : vrais modèles, vrais gestes, scènes écrites à la main (6 scènes de 4 s).
//   g++ -O1 -std=c++17 -I../../Source/Arcanes film.cpp ../../Source/Arcanes/ArcMonsterAnimCore.cpp ../../Source/Arcanes/ArcHeroPose.cpp -o film && ./film > f.json   puis rendu.js
#include "ArcHeroPose.h"
#include "ArcMonsterAnimCore.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>
namespace H = ArcHeroPose;
namespace M = ArcMAnim;
static const char* HeroFaces[] = { "neutre", "attaque", "touche", "mort", "content", "peur" };
constexpr int Len = 120;
static void Part(int i, float X, float Y, float Z, float A, float B, float C, float W, float Sx, float Sy, float Sz) { printf("%s[%.2f,%.2f,%.2f,%.4f,%.4f,%.4f,%.4f,%.3f,%.3f,%.3f]", i ? "," : "", X, Y, Z, A, B, C, W, Sx, Sy, Sz); }
static void PutHero(const char* Model, const H::FResult& R, float X, float Y, float Z, float Yaw, float K)
{
	printf("{\"m\":\"%s\",\"x\":%.1f,\"y\":%.1f,\"z\":%.1f,\"w\":%.1f,\"k\":%.3f,\"v\":%.3f,\"r\":0,\"f\":\"visage_%s\",\"p\":[", Model, X, Y, Z, Yaw, K, K, HeroFaces[R.Face]);
	for (int i = 0; i < H::NumJoints; ++i) { const H::FPart& P = R.Parts[i]; Part(i, P.Loc.X, P.Loc.Y, P.Loc.Z, P.Rot.X, P.Rot.Y, P.Rot.Z, P.Rot.W, P.Scale.X, P.Scale.Y, P.Scale.Z); }
	printf("]}");
}
struct FFoe
{
	M::FAnimator A; M::FInput In; float X, Y, Yaw; const char* Model; float Z = 0, K = 1, V = 1, Roll = 0, Vx = 0, Vy = 0, Vz = 0; bool bFly = false, bFlat = false; int Shock = 0;
	FFoe(int Seed, float Px, float Py, float W, const char* Name = nullptr, M::EKind Kind = M::EKind::BanditRevolver) : X(Px), Y(Py), Yaw(W), Model(Name ? Name : Seed % 3 == 1 ? "bandit_fusil" : "bandit_revolver")
	{
		if (!Name && Seed % 3 == 1) Kind = M::EKind::BanditFusil;
		 A.Init(Kind, Seed); In.Dt = 1 / 30.f; for (int i = 0; i < 40 + 7 * Seed; ++i) A.Update(In); }
	void Fling(float Fx, float Fy, float Up = 900) { if (bFlat) return; const float Dx = X - Fx, Dy = Y - Fy, L = std::max(1.f, std::hypot(Dx, Dy)); Vx = Dx / L * 430; Vy = Dy / L * 430; Vz = Up; bFly = true; A.Hurt(1); }
	void Put()
	{
		if (bFly) { X += Vx / 30; Y += Vy / 30; Z += Vz / 30; Vz -= 2100 / 30.f; Roll += 13 / 30.f; if (Z < 0) { Z = 0; bFly = false; bFlat = true; Roll = 0; } }
		if (bFlat) V += (.16f - V) * .5f, K += (1.35f - K) * .5f;
		In.bShocked = Shock-- > 0; if (!bFlat) A.Update(In);
		const M::FPose& P = A.GetPose();
		printf(",{\"m\":\"%s\",\"x\":%.1f,\"y\":%.1f,\"z\":%.1f,\"w\":%.1f,\"k\":%.3f,\"v\":%.3f,\"r\":%.3f,\"f\":\"%s\",\"p\":[", Model, X, Y, Z, Yaw, K, V * (bFlat ? 1 : K), Roll, bFly || bFlat ? "touche" : M::FaceName(P.Face));
		for (int i = 0; i < M::NbPieces; ++i) { const M::FPieceDelta& D = P.Pieces[i]; Part(i, D.X, D.Y, D.Z, D.QX, D.QY, D.QZ, D.QW, D.SX, D.SY, D.SZ); }
		printf("]}");
	}
};
static float Pop(float U) { U = std::clamp(U, 0.f, 1.f); const float C = 1.9f, W = U - 1; return 1 + (C + 1) * W * W * W + C * W * W; } // gonfle, dépasse, revient

int main()
{
	const H::EHero Who[] = { H::Mage, H::Mage, H::Mage, H::Mage, H::Guerrier, H::Necromancien };
	const char* Name[] = { "mage", "mage", "mage", "mage", "guerrier", "necromancien" };
	printf("{\"frames\":[");
	for (int s = 0; s < 6; ++s)
	{
		H::FAnimator A; A.Reset(Who[s]); H::FInput In; In.MaxSpeed = 590; for (int i = 0; i < 40; ++i) A.Update(1 / 30.f, In);
		std::vector<FFoe> F, Bones; float Hx = s < 2 ? -260.f : s == 4 ? 0.f : -380.f, Hz = 0, K = 1;
		if (s == 0) { F.emplace_back(1, 240, -130, 180); F.emplace_back(2, 430, 110, 190); F.emplace_back(3, 620, -110, 175); }
		if (s == 1) for (int i = 0; i < 6; ++i) F.emplace_back(i, 420 + 195 * std::cos(i * 1.047f), 215 * std::sin(i * 1.047f), 180);
		if (s == 2) for (int i = 0; i < 8; ++i) F.emplace_back(i, -80 + 105 * i, (i % 2 ? 1 : -1) * (170 + 35 * (i % 3)), 180 + (i % 2 ? 50 : -50));
		if (s == 3) for (int i = 0; i < 9; ++i) F.emplace_back(i, i < 5 ? 250 + 170 * std::cos(i * 1.257f) : 620 + 70 * (i % 2), i < 5 ? 190 * std::sin(i * 1.257f) : -210 + 140 * (i - 5), 180);
		if (s == 4) for (int i = 0; i < 9; ++i) { const float W = i * .698f, D = i % 2 ? 330.f : 440.f; F.emplace_back(i, D * std::cos(W), D * std::sin(W), W * 57.3f + 180); }
		if (s == 5) { for (int i = 0; i < 6; ++i) F.emplace_back(i, 610 + 90 * (i % 2), -300 + 120 * i, 180); for (int i = 0; i < 5; ++i) Bones.emplace_back(i, 100 + 190 * std::cos(i * 1.257f), 230 * std::sin(i * 1.257f), 0, "squelette", M::EKind::Squelette); }
		FFoe Giant(9, 130, 0, 0, "squelette", M::EKind::Squelette);
		for (int f = 0; f < Len; ++f)
		{
			if (s == 0 && (f == 12 || f == 68)) A.Play("chaine", .3f);
			if (s == 0) for (int i = 0; i < 3; ++i) for (int q : { 21, 77 }) if (f == q + 3 * i) { F[i].A.Hurt(.8f); F[i].Shock = 22; }
			if (s == 1 && (f == 24 || f == 78)) A.Play("chaine", .3f);
			if (s == 1) for (int q : { 33, 87 }) if (f == q) for (FFoe& E : F) { E.A.Hurt(1); E.Shock = 30; }
			if (s == 2) { if (f == 8) A.Play("orage", .5f); if (f > 34) { Hx += 8.5f; In.VelForward = 300; } for (int i = 0; i < 8; ++i) if (f == 40 + 9 * i) F[i].Fling(Hx, 0, 1000); }
			if (s == 3) { if (f == 8) A.Play("orage", .5f); for (int i = 0; i < 9; ++i) if (f == (i < 5 ? 25 : 70 + 5 * (i - 5))) F[i].Fling(250, 0, i < 5 ? 1050 : 760); }
			if (s == 4)
			{
				if (f == 6) A.Play("cri", .3f);
				K = 1 + 2.3f * Pop((f - 16) / 14.f) * (f >= 16);
				Hz = 0; for (int q : { 46, 84 }) if (f >= q && f < q + 18) { const float U = (f - q) / 18.f; Hz = 4 * 260 * U * (1 - U); }
				if (f == 46 || f == 84) A.Play("bond", .55f);
				for (int i = 0; i < 9; ++i) if (f == (i % 2 ? 64 : 102)) { if (i % 3) F[i].Fling(0, 0, 1100); else F[i].bFlat = true; }
			}
			if (s == 5)
			{
				if (f == 6) A.Play("relever", .4f);
				if (f >= 22 && f < 40) for (FFoe& B : Bones) { B.X += (130 - B.X) * .2f; B.Y -= B.Y * .2f; B.Z += 6; B.K = std::max(.05f, B.K - .035f); B.Roll += .25f; }
				Giant.K = f < 34 ? 0 : 3.2f * Pop((f - 34) / 16.f); Giant.V = 1;
				if (f == 58 || f == 94) Giant.A.Play(M::EAct::Attaque, .4f);
				if (f > 58) Giant.X += 2.2f;
				for (int i = 0; i < 6; ++i) if (f == (i < 3 ? 71 : 107)) F[i].Fling(Giant.X, 0, 1050);
			}
			printf("%s{\"s\":%d,\"i\":%d,\"a\":[", s || f ? "," : "", s, f);
			PutHero(Name[s], A.Update(1 / 30.f, In), Hx, 0, Hz, 0, K);
			for (FFoe& E : F) E.Put();
			if (s == 5) { if (f < 40) for (FFoe& B : Bones) B.Put(); if (f >= 34) Giant.Put(); }
			printf("]}");
		}
	}
	printf("],\"heros\":[\"racine\",\"corps\",\"tete\",\"visage\",\"bras_g\",\"bras_d\",\"arme\",\"bouclier\",\"jambe_g\",\"jambe_d\"],\"noms\":[");
	for (int i = 0; i < M::NbPieces; ++i) printf("%s\"%s\"", i ? "," : "", M::PieceName(M::EPiece(i)));
	printf("]}\n");
}
