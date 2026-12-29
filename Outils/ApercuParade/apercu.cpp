// La parade en images, hors d'Unreal : vraies animations et vraie règle du bouclier, scène écrite à la main.
//   g++ -O1 -std=c++17 -I../../Source/Arcanes apercu.cpp ../../Source/Arcanes/Arc{Guard,MonsterAnim}Core.cpp ../../Source/Arcanes/ArcHeroPose.cpp -o apercu
//   ./apercu poses > p.json | ./apercu film > f.json      puis rendu.js
#include "ArcGuardCore.h"
#include "ArcHeroPose.h"
#include "ArcMonsterAnimCore.h"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>
namespace H = ArcHeroPose;
namespace M = ArcMAnim;
static const char* HeroFaces[] = { "neutre", "attaque", "touche", "mort", "content", "peur" };
static bool bFirst = true;

static void Part(int i, float X, float Y, float Z, float A, float B, float C, float W, float Sx, float Sy, float Sz) { printf("%s[%.2f,%.2f,%.2f,%.4f,%.4f,%.4f,%.4f,%.3f,%.3f,%.3f]", i ? "," : "", X, Y, Z, A, B, C, W, Sx, Sy, Sz); }
static void Put(const H::FResult& R, float X, float Y, float Yaw)
{
	printf("{\"m\":\"guerrier\",\"x\":%.1f,\"y\":%.1f,\"w\":%.1f,\"f\":\"visage_%s\",\"p\":[", X, Y, Yaw, HeroFaces[R.Face]);
	for (int i = 0; i < H::NumJoints; ++i) { const H::FPart& P = R.Parts[i]; Part(i, P.Loc.X, P.Loc.Y, P.Loc.Z, P.Rot.X, P.Rot.Y, P.Rot.Z, P.Rot.W, P.Scale.X, P.Scale.Y, P.Scale.Z); }
	printf("]}");
}
struct FFoe
{
	const char* Model; M::FAnimator A; M::FInput In; float X, Y, Yaw;
	FFoe(const char* N, M::EKind K, float Px, float Py, float W) : Model(N), X(Px), Y(Py), Yaw(W) { A.Init(K, 7); In.Dt = 1 / 30.f; for (int i = 0; i < 40; ++i) A.Update(In); }
	void Put(float Dt)
	{
		In.Dt = Dt; A.Update(In); const M::FPose& P = A.GetPose();
		printf(",{\"m\":\"%s\",\"x\":%.1f,\"y\":%.1f,\"w\":%.1f,\"f\":\"%s\",\"p\":[", Model, X, Y, Yaw, M::FaceName(P.Face));
		for (int i = 0; i < M::NbPieces; ++i) { const M::FPieceDelta& D = P.Pieces[i]; Part(i, D.X, D.Y, D.Z, D.QX, D.QY, D.QZ, D.QW, D.SX, D.SY, D.SZ); }
		printf("]}");
	}
};
static void Names() { printf("],\"heros\":[\"racine\",\"corps\",\"tete\",\"visage\",\"bras_g\",\"bras_d\",\"arme\",\"bouclier\",\"jambe_g\",\"jambe_d\"],\"noms\":["); for (int i = 0; i < M::NbPieces; ++i) printf("%s\"%s\"", i ? "," : "", M::PieceName(M::EPiece(i))); printf("]}\n"); }

int main(int Argc, char** Argv)
{
	printf("{\"frames\":[");
	H::FAnimator A; A.Reset(H::Guerrier); H::FInput In; In.MaxSpeed = 560;
	if (Argc > 1 && !strcmp(Argv[1], "poses")) // garde à l'arrêt, en marche, parade, coup bloqué
	{
		for (int k = 0; k < 4; ++k)
		{
			A.Reset(H::Guerrier); In = H::FInput(); In.MaxSpeed = 560; In.bGuard = true;
			if (k == 1) In.VelForward = 336;
			for (int i = 0; i < 40; ++i) A.Update(1 / 30.f, In);
			if (k > 1) { A.Play(k == 2 ? "parade" : "bloque"); for (int i = 0; i < (k == 2 ? 6 : 3); ++i) A.Update(1 / 60.f, In); }
			printf("%s{\"a\":[", k ? "," : ""); Put(A.Update(0.f, In), 0, 0, 0); printf("]}");
		}
		Names(); return 0;
	}
	// film : trois petites scènes de 4,4 s
	constexpr float Dt = 1 / 30.f, Len = 4.4f;
	const ArcGuard::FTuning R;
	float Rage = 100;
	for (int Scene = 0; Scene < 3; ++Scene)
	{
		A.Reset(H::Guerrier); In = H::FInput(); In.MaxSpeed = 560;
		ArcGuard::FGuard G;
		const bool bBow = Scene == 2;
		FFoe E(bBow ? "squelette" : "gobelin", bBow ? M::EKind::Squelette : M::EKind::Gobelin, bBow ? 620.f : 150.f, 0, 180);
		struct FKey { float T; bool bDown; };
		const std::vector<FKey> Keys = Scene == 0 ? std::vector<FKey>{ { .5f, true }, { 3.9f, false } } : Scene == 1 ? std::vector<FKey>{ { 1.3f, true }, { 1.65f, false } } : std::vector<FKey>{ { 1.72f, true }, { 2.15f, false } };
		std::vector<float> Swings = Scene == 0 ? std::vector<float>{ 1.f, 2.f, 3.f } : Scene == 1 ? std::vector<float>{ 1.f } : std::vector<float>{ .9f };
		const float Wind = bBow ? .6f : .4f;
		float Shot = -1, ShotV = 0, Stun = 0, Hero = 0; int Slash = 0; bool bKey = false;
		for (int f = 0; f < int(Len / Dt); ++f)
		{
			const float T = f * Dt; const char* Fx = "";
			auto At = [&](float K) { return K >= T - 1e-4f && K < T + Dt - 1e-4f; };
			for (const FKey& K : Keys) if (At(K.T)) { bKey = K.bDown; if (bKey) G.Press(T, R); else G.Release(); }
			for (float S : Swings) if (At(S)) E.A.Play(M::EAct::Attaque, Wind);
			Rage = std::fmin(100.f, Rage + 12 * Dt); Stun -= Dt;
			auto Land = [&] { const auto Res = G.Receive(T, 0, 10 / 260.f, Rage, 100, R);
				if (Res == ArcGuard::EResult::Pare) { A.Play("parade"); Fx = "pare"; } else if (Res == ArcGuard::EResult::Bloque) { A.Play("bloque"); Fx = "bloque"; } else { A.Hurt(.2f); Fx = "touche"; } return Res; };
			for (float S : Swings) if (At(S + Wind)) { if (bBow) { Shot = 580; ShotV = -1500; } else if (Land() == ArcGuard::EResult::Pare) Stun = R.Stun; }
			if (Shot > 0)
			{
				Shot += ShotV * Dt;
				if (ShotV < 0 && Shot < 75) { Land(); ShotV = 1950; Shot = 75; }
				if (ShotV > 0 && Shot > 600) { Shot = -1; E.A.Hurt(1); E.In.bDead = true; Fx = "mort"; }
			}
			E.In.bStunned = Stun > 0;
			if (Scene == 1 && (At(1.85f) || At(2.45f))) { A.Play("taille", .18f); ++Slash; }
			if (Scene == 1 && (At(2.03f) || At(2.63f))) { E.A.Hurt(1); Fx = "taille"; if (Slash == 2) E.In.bDead = true; }
			In.bGuard = G.IsHeld();
			printf("%s{\"s\":%d,\"r\":%.0f,\"k\":%d,\"fx\":\"%s\",\"fl\":[%.0f,%d],\"a\":[", bFirst ? "" : ",", Scene, Rage, int(bKey), Fx, Shot, ShotV > 0 ? 1 : -1); bFirst = false;
			Put(A.Update(Dt, In), Hero, 0, 0); E.Put(Dt); printf("]}");
		}
	}
	Names();
	return 0;
}
