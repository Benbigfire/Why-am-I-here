// Une petite scène jouée avec les vraies règles (ArcChocCore) et les vraies animations : poses et places, image par image, pour film.js.
// Le vol et le mur sont simulés ici (Unreal s'en charge dans le jeu) : c'est un aperçu, pas le jeu.
// g++ -std=c++17 -O1 -I../../Source/Arcanes film.cpp ../../Source/Arcanes/ArcMonsterAnimCore.cpp -o /tmp/film && /tmp/film > /tmp/choc.json
#include "ArcChocCore.h"
#include "ArcMonsterAnimCore.h"
#include <cmath>
#include <cstdio>
#include <vector>
using namespace ArcMAnim;

struct FBody { EKind Kind; const char* Model; float R, X, Y, Windup; bool bDies; };

int main()
{
	const float WallX = -420.f, HitAt = 1.45f, BoomAt = 3.4f, End = 7.2f; // le mur est derrière eux
	const std::vector<FBody> All = {
		{EKind::Gobelin, "gobelin", 32, -60, -210, .4f, false}, {EKind::Squelette, "squelette", 34, -90, -80, .6f, false},
		{EKind::Armure, "armure", 42, -30, 80, .6f, false}, {EKind::Gobelin, "gobelin", 32, -110, 210, .4f, true}, {EKind::Ogre, "ogre", 75, -120, 420, .95f, false}};
	const float Bx = 150.f, By = -20.f;
	printf("{\"mur\":%.0f,\"boum\":[%.2f,%.0f,%.0f],\"coup\":%.2f,\"corps\":[", WallX, BoomAt, Bx, By, HitAt);
	for (size_t i = 0; i < All.size(); ++i)
	{
		const FBody& B = All[i];
		FAnimator A;
		A.Init(B.Kind, 11u + unsigned(i) * 57u);
		FInput In;
		const float Dt = 1.f / 120.f;
		float X = B.X, Y = B.Y, Z = 0.f, Vx = 0.f, Vy = 0.f, Vz = 0.f, Left = 0.f, Stag = 0.f;
		bool bAir = false, bFlung = false, bWall = false, bArmed = false, bHit = false, bBoom = false;
		printf("%s{\"model\":\"%s\",\"frames\":[", i ? "," : "", B.Model);
		for (int F = 0; F < int(End * 120.f); ++F)
		{
			const float T = F * Dt;
			if (!bArmed && T >= HitAt - B.Windup * 0.75f) { bArmed = true; A.Play(EAct::Attaque, B.Windup); }
			if (!bHit && T >= HitAt) { bHit = true; A.Hurt(.6f); Stag = (B.R >= ArcChoc::BigRadius ? ArcChoc::Big : ArcChoc::Small).Time; }
			if (!bBoom && T >= BoomAt)
			{
				bBoom = true;
				const float Dx = X - Bx, Dy = Y - By, D = std::hypot(Dx, Dy);
				const float V = ArcChoc::BlastSpeed(450.f, D) * ArcChoc::Weight(B.R);
				Vx = Dx / D * V; Vy = Dy / D * V; Vz = ArcChoc::Lift(V);
				bAir = bFlung = true;
				Left = ArcChoc::FlingMax;
				A.Hurt(1.f);
				if (B.bDies) In.bDead = true;
			}
			if (bFlung)
			{
				X += Vx * Dt; Y += Vy * Dt; Z += Vz * Dt;
				if (bAir) Vz -= 980.f * Dt;
				else
				{
					const float V = std::hypot(Vx, Vy), K = V > 1.f ? std::max(0.f, V - (V * ArcChoc::SlideFriction * 2.f + ArcChoc::SlideBrake) * Dt) / V : 0.f;
					Vx *= K; Vy *= K;
				}
				if (X < WallX + B.R)
				{
					X = WallX + B.R;
					if (bAir && !bWall && -Vx > ArcChoc::WallSpeed) { bWall = true; Vx *= -ArcChoc::WallBounce; Vy *= ArcChoc::WallSlide; Vz = ArcChoc::WallHop; A.Hurt(1.f); }
					else Vx = std::max(0.f, Vx);
				}
				if (bAir && Z <= 0.f && Vz < 0.f) { Z = Vz = 0.f; bAir = false; Left = ArcChoc::DownTime + ArcChoc::RiseTime; }
				Left -= Dt;
				if (Left <= 0.f && !B.bDies) { bFlung = false; Vx = Vy = 0.f; }
			}
			Stag -= Dt;
			In.Dt = Dt;
			In.bStunned = Stag > 0.f;
			In.bFlung = bFlung && Left > 0.f; In.bAirborne = bAir; In.FlungLeft = std::max(0.f, Left);
			In.FlyX = Vx; In.FlyY = Vy; // ils regardent vers +X
			A.Update(In);
			if (F % 4) continue;
			const FPose& P = A.GetPose();
			printf("%s{\"f\":\"%s\",\"x\":%.1f,\"y\":%.1f,\"h\":%.1f,\"p\":[", F ? "," : "", FaceName(P.Face), X, Y, Z);
			for (int I = 0; I < NbPieces; ++I)
			{
				const FPieceDelta& D = P.Pieces[I];
				printf("%s[%.2f,%.2f,%.2f,%.4f,%.4f,%.4f,%.4f,%.3f,%.3f,%.3f]", I ? "," : "", D.X, D.Y, D.Z, D.QX, D.QY, D.QZ, D.QW, D.SX, D.SY, D.SZ);
			}
			printf("]}");
		}
		printf("]}");
	}
	printf("],\"_noms\":[");
	for (int I = 0; I < NbPieces; ++I) printf("%s\"%s\"", I ? "," : "", PieceName(EPiece(I)));
	printf("]}\n");
}
