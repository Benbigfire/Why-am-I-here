// Petits films des capacités de l'arbre, hors d'Unreal : vrais modèles, vrais gestes, scènes écrites à la main (30 scènes de 4 s, celles de la fin dans scenes.h).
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
// la boule de pâte : son orientation, dans le repère de three.js (x = -Y, y = Z, z = X)
struct FQ { float X = 0, Y = 0, Z = 0, W = 1; FQ operator*(const FQ& B) const { return { W * B.X + X * B.W + Y * B.Z - Z * B.Y, W * B.Y - X * B.Z + Y * B.W + Z * B.X, W * B.Z + X * B.Y - Y * B.X + Z * B.W, W * B.W - X * B.X - Y * B.Y - Z * B.Z }; } FQ Inv() const { return { -X, -Y, -Z, W }; } };
struct FBall { float X = -480, Y = 0, R = 0; FQ Q; } Ball;
static void Turned(const FQ& Q, float Cx, float Cy, float Cz) { printf("\"q\":[%.4f,%.4f,%.4f,%.4f],\"c\":[%.3f,%.3f,%.3f],", Q.X, Q.Y, Q.Z, Q.W, -Cy * .01f, Cz * .01f, Cx * .01f); }
static void Part(int i, float X, float Y, float Z, float A, float B, float C, float W, float Sx, float Sy, float Sz) { printf("%s[%.2f,%.2f,%.2f,%.4f,%.4f,%.4f,%.4f,%.3f,%.3f,%.3f]", i ? "," : "", X, Y, Z, A, B, C, W, Sx, Sy, Sz); }
static void PutHero(const char* Model, const H::FResult& R, float X, float Y, float Z, float Yaw, float K, bool bIn = false)
{
	printf("{"); if (bIn) Turned(Ball.Q, Ball.X, Ball.Y, Ball.R);
	printf("\"m\":\"%s\",\"x\":%.1f,\"y\":%.1f,\"z\":%.1f,\"w\":%.1f,\"k\":%.3f,\"v\":%.3f,\"r\":0,\"f\":\"visage_%s\",\"p\":[", Model, X, Y, Z, Yaw, K, K, HeroFaces[R.Face]);
	for (int i = 0; i < H::NumJoints; ++i) { const H::FPart& P = R.Parts[i]; Part(i, P.Loc.X, P.Loc.Y, P.Loc.Z, P.Rot.X, P.Rot.Y, P.Rot.Z, P.Rot.W, P.Scale.X, P.Scale.Y, P.Scale.Z); }
	printf("]}");
}
struct FFoe
{
	M::FAnimator A; M::FInput In; float X, Y, Yaw; const char* Model; float Z = 0, K = 1, V = 1, Roll = 0, Vx = 0, Vy = 0, Vz = 0; bool bFly = false, bFlat = false, bStuck = false; int Shock = 0; FQ At, Dir;
	FFoe(int Seed, float Px, float Py, float W, const char* Name = nullptr, M::EKind Kind = M::EKind::BanditRevolver) : X(Px), Y(Py), Yaw(W), Model(Name ? Name : Seed % 3 == 1 ? "bandit_fusil" : "bandit_revolver")
	{
		if (!Name && Seed % 3 == 1) Kind = M::EKind::BanditFusil;
		 A.Init(Kind, Seed); In.Dt = 1 / 30.f; for (int i = 0; i < 40 + 7 * Seed; ++i) A.Update(In); }
	void Stick() { bStuck = true; K = V = .84f; At = Ball.Q; const float Dx = -(Y - Ball.Y), Dz = X - Ball.X, L = std::max(1.f, std::hypot(Dx, Dz)); Dir = { Dx / L, .12f, Dz / L, 0 }; A.Hurt(1); }
	void Fling(float Fx, float Fy, float Up = 900) { if (bFlat) return; const float Dx = X - Fx, Dy = Y - Fy, L = std::max(1.f, std::hypot(Dx, Dy)); Vx = Dx / L * 430; Vy = Dy / L * 430; Vz = Up; bFly = true; A.Hurt(1); }
	void Put()
	{
		if (bFly) { X += Vx / 30; Y += Vy / 30; Z += Vz / 30; Vz -= 2100 / 30.f; Roll += 13 / 30.f; if (Z < 0) { Z = 0; bFly = false; bFlat = true; Roll = 0; } }
		if (bFlat) V += (.16f - V) * .5f, K += (1.35f - K) * .5f;
		FQ Q; if (bStuck) { Q = Ball.Q * At.Inv(); const FQ D = Q * Dir * Q.Inv(); X = Ball.X + D.Z * Ball.R; Y = Ball.Y - D.X * Ball.R; Z = Ball.R + D.Y * Ball.R; }
		In.bShocked = Shock-- > 0; if (!bFlat) A.Update(In);
		const M::FPose& P = A.GetPose();
		printf(",{"); if (bStuck) Turned(Q, X, Y, Z);
		printf("\"m\":\"%s\",\"x\":%.1f,\"y\":%.1f,\"z\":%.1f,\"w\":%.1f,\"k\":%.3f,\"v\":%.3f,\"r\":%.3f,\"f\":\"%s\",\"p\":[", Model, X, Y, Z, Yaw, K, V * (bFlat ? 1 : K), Roll, bFly || bFlat || bStuck ? "touche" : M::FaceName(P.Face));
		for (int i = 0; i < M::NbPieces; ++i) { const M::FPieceDelta& D = P.Pieces[i]; Part(i, D.X, D.Y, D.Z, D.QX, D.QY, D.QZ, D.QW, D.SX, D.SY, D.SZ); }
		printf("]}");
	}
};
static float Pop(float U) { U = std::clamp(U, 0.f, 1.f); const float C = 1.9f, W = U - 1; return 1 + (C + 1) * W * W * W + C * W * W; } // gonfle, dépasse, revient

#include "scenes.h"

int main()
{
	const H::EHero Who[] = { H::Mage, H::Mage, H::Mage, H::Mage, H::Guerrier, H::Necromancien, H::Mage, H::Archer };
	const char* Name[] = { "mage", "mage", "mage", "mage", "guerrier", "necromancien", "mage", "archer" };
	printf("{\"frames\":[");
	for (int s = 0; s < 8; ++s)
	{
		H::FAnimator A; A.Reset(Who[s]); H::FInput In; In.MaxSpeed = 590; for (int i = 0; i < 40; ++i) A.Update(1 / 30.f, In);
		std::vector<FFoe> F, Bones; float Hx = s < 2 ? -260.f : s == 4 ? -480.f : -380.f, Hy = 0, Hz = 0, K = 1;
		if (s == 0) { F.emplace_back(1, 240, -130, 180); F.emplace_back(2, 430, 110, 190); F.emplace_back(3, 620, -110, 175); }
		if (s == 1) for (int i = 0; i < 6; ++i) F.emplace_back(i, 420 + 195 * std::cos(i * 1.047f), 215 * std::sin(i * 1.047f), 180);
		if (s == 2) for (int i = 0; i < 8; ++i) F.emplace_back(i, -80 + 105 * i, (i % 2 ? 1 : -1) * (170 + 35 * (i % 3)), 180 + (i % 2 ? 50 : -50));
		if (s == 3) for (int i = 0; i < 9; ++i) F.emplace_back(i, i < 5 ? 250 + 170 * std::cos(i * 1.257f) : 620 + 70 * (i % 2), i < 5 ? 190 * std::sin(i * 1.257f) : -210 + 140 * (i - 5), 180);
		if (s == 4) for (int i = 0; i < 7; ++i) { const float X = -230.f + 112 * i; F.emplace_back(i, X, 130 * std::sin((X + 480) * .0085f) + (i % 2 ? 62 : -62), 180); }
		if (s == 5) { for (int i = 0; i < 6; ++i) F.emplace_back(i, 610 + 90 * (i % 2), -300 + 120 * i, 180); for (int i = 0; i < 5; ++i) Bones.emplace_back(i, 100 + 190 * std::cos(i * 1.257f), 230 * std::sin(i * 1.257f), 0, "squelette", M::EKind::Squelette); }
		if (s >= 6) Hx = s == 6 ? -700 : -520; float Yaw = 0; FFoe Flame(3, -610, 75, 0, "follet", M::EKind::Follet);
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
				if (f == 4) A.Play("charge", .3f);
				if (f == 12) Ball.R = 74;
				if (f >= 12 && f < 86)
				{
					const float Ox = Ball.X, Oy = Ball.Y, Go = std::min(1.f, (f - 12) / 12.f) * 13.f;
					Ball.X += Go; Ball.Y = 130 * std::sin((Ball.X + 480) * .0085f);
					const float Dx = -(Ball.Y - Oy), Dz = Ball.X - Ox, L = std::max(.01f, std::hypot(Dx, Dz)), H2 = L / Ball.R * .5f;
					Ball.Q = FQ{ Dz / L * std::sin(H2), 0, -Dx / L * std::sin(H2), std::cos(H2) } * Ball.Q;
					for (FFoe& E : F) if (!E.bStuck && std::hypot(E.X - Ball.X, E.Y - Ball.Y) < Ball.R + 40) { E.Stick(); Ball.R += 7; }
				}
				if (f == 86) { for (FFoe& E : F) if (E.bStuck) { E.bStuck = false; E.Fling(Ball.X - 1, Ball.Y, 560 + 9 * E.Z); E.Vx *= .95f; E.Vy *= .95f; E.K = E.V = 1; } Ball.R = 0; Hx = Ball.X; Hy = Ball.Y; A.Play("cri", .1f); }
				K = f < 12 ? 1 : f < 86 ? .95f : Pop((f - 84) / 8.f);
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
			if (s == 6) // il court, saute sur son nuage et file entre les maisons
			{
				const float Go = f < 18 ? 590 : 590 + 1000 * std::min(1.f, (f - 18) / 14.f), Ox = Hx, Oy = Hy;
				Hx += Go / 30; Hy = f < 18 ? 0 : 170 * std::sin((Hx + 346) * .0036f);
				Yaw = std::atan2(Hy - Oy, Hx - Ox) * 57.3f; In.VelForward = f < 18 ? 590 : 0; In.bRide = f >= 24;
				Hz = f < 16 ? 0 : f < 24 ? 62 * Pop((f - 15) / 9.f) : 62 + 7 * std::sin(f * .3f);
				In.bAirborne = f >= 16 && f < 24;
			}
			if (s == 7) // la petite flamme trotte derrière, sent quelque chose, court et saute sur place
			{
				const bool bWalk = f < 52; if (bWalk) Hx += 8; else if (f < 74 && f > 60) Hx += 8; In.VelForward = bWalk || (f < 74 && f > 60) ? 330 : 0;
				if (f == 88) A.Play("victoire");
				float Tx = Hx - 95, Ty = 75; if (f >= 36) { Tx = 330; Ty = 0; }
				const float Dx = Tx - Flame.X, Dy = Ty - Flame.Y, L = std::hypot(Dx, Dy), St = std::min(L, f < 36 ? 13.f : 24.f);
				if (L > 1) { Flame.X += Dx / L * St; Flame.Y += Dy / L * St; Flame.Yaw = std::atan2(Dy, Dx) * 57.3f; }
				Flame.Z = 45 + (f > 28 && f < 36 ? 45 * std::fabs(std::sin((f - 28) * .39f)) : 0);
				if (f > 58 && f < 86) { Flame.Yaw = 180; Flame.Z = 40 + 85 * std::fabs(std::sin((f - 58) * .34f)); }
				if (f >= 86) { Flame.X = 330 + 150 * std::min(1.f, (f - 86) / 8.f); Flame.Y = -110 * std::min(1.f, (f - 86) / 8.f); Flame.Yaw = 180; }
				Flame.In.Speed = St * 30;
			}
			const bool bIn = s == 4 && Ball.R > 0;
			printf("%s{\"s\":%d,\"i\":%d,\"r\":%.1f,\"b\":[%.1f,%.1f],\"a\":[", s || f ? "," : "", s, f, Ball.R, Ball.X, Ball.Y);
			PutHero(Name[s], A.Update(1 / 30.f, In), Hx, Hy, Hz, Yaw, K, bIn); if (s == 7) Flame.Put();
			for (FFoe& E : F) E.Put();
			if (s == 5) { if (f < 40) for (FFoe& B : Bones) B.Put(); if (f >= 34) Giant.Put(); }
			printf("]}");
		}
	}
	for (int s = 8; s < 30; ++s) Scene(s, false);
	printf("],\"heros\":[\"racine\",\"corps\",\"tete\",\"visage\",\"bras_g\",\"bras_d\",\"arme\",\"bouclier\",\"jambe_g\",\"jambe_d\"],\"noms\":[");
	for (int i = 0; i < M::NbPieces; ++i) printf("%s\"%s\"", i ? "," : "", M::PieceName(M::EPiece(i)));
	printf("]}\n");
}
