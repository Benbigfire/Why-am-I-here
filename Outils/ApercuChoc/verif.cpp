// Règles du stagger et du ragdoll, sans Unreal.
// g++ -std=c++17 -O1 -I../../Source/Arcanes verif.cpp ../../Source/Arcanes/ArcMonsterAnimCore.cpp -o /tmp/choc && /tmp/choc
#include "ArcChocCore.h"
#include "ArcBalanceCore.h"
#include "ArcMonsterAnimCore.h"
#include <cmath>
#include <cstdio>
using namespace ArcChoc;

static int Bad = 0;
static void Check(bool b, const char* What) { printf("%s  %s\n", b ? "ok " : "NON", What); if (!b) ++Bad; }

struct FRun { int Staggers = 0; float Stopped = 0.f, Shortest = 1e9f; };

/** Comme AArcCharacterBase::ShakePosture : des coups réguliers pendant Length secondes. */
static FRun Play(const FRule& R, float Every, float Share, bool bHeavy, float ArmingPart, float Length)
{
	FPosture P;
	FRun Out;
	double Steady = 0.0, Last = -1.0;
	int i = 0;
	for (double T = 0.0; T < Length; T += Every, ++i)
	{
		const bool bArming = std::fmod(i * 0.618, 1.0) < ArmingPart;
		if (!P.Hit(T, Share, bHeavy, bArming, R) || T < Steady) continue;
		P.Empty();
		Steady = T + R.Time + R.Steady;
		if (Last >= 0.0) Out.Shortest = std::min(Out.Shortest, float(T - Last));
		Last = T;
		++Out.Staggers;
		Out.Stopped += R.Time;
	}
	return Out;
}

int main()
{
	Check(Boss.Steady == ArcBalance::BossSteady, "boss : même répit que l'étourdissement");
	FRun R = Play(Small, 0.1f, 0.05f, false, 0.f, 60.f);
	printf("     petit ennemi, 10 coups/s : arrêté %.0f %% du temps\n", R.Stopped / 0.6f);
	Check(R.Stopped < 0.35f * 60.f && R.Staggers > 20, "un petit ennemi est arrêté souvent, jamais tenu en boucle");
	{ FPosture P; Check(P.Hit(0, 0.001f, false, false, Small), "un seul petit coup suffit contre un petit"); }
	{ FPosture P; Check(!P.Hit(0, 0.05f, false, false, Big) && P.Hit(0.5, 0.05f, true, false, Big), "un gros résiste à un petit coup, pas au coup lourd qui suit"); }
	{ FPosture P; Check(!P.Hit(0, 0.02f, false, false, Hero), "un héros ne bronche pas pour une égratignure"); }
	R = Play(Hero, 0.2f, 0.06f, false, 0.f, 60.f);
	printf("     héros encerclé, 5 coups/s : arrêté %.0f %% du temps\n", R.Stopped / 0.6f);
	Check(R.Stopped < 0.12f * 60.f, "un héros encerclé garde la main");

	// Boss : combat de 4 min 30 s, un coup toutes les 0,55 s, un quart pendant qu'il arme
	const float Fight = 270.f;
	R = Play(Boss, 0.55f, 0.55f / Fight, false, 0.25f, Fight);
	printf("     boss seul contre un héros : %d fois en %.0f s, écart minimal %.0f s\n", R.Staggers, Fight, R.Shortest);
	Check(R.Staggers >= 4 && R.Staggers <= 12, "boss : quelques fois par combat");
	R = Play(Boss, 0.1f, 0.01f, true, 1.f, 60.f);
	Check(R.Shortest >= Boss.Time + Boss.Steady - 0.01f, "boss : jamais deux fois en moins de 8,6 s, même à quatre");
	{ FPosture P; P.Hit(0, 0.1f, false, false, Boss); Check(P.Left(12.0, Boss) < 0.001f, "boss : la jauge se vide si on le laisse souffler"); }

	Check(BlastSpeed(130.f, 0.f) == 0.f, "un petit éclat ne soulève personne");
	const float V = BlastSpeed(220.f, 60.f) * Weight(32.f), Air = 2.f * Lift(V) / 980.f;
	printf("     gobelin, explosion de 2,2 m : %.0f cm/s, %.1f m en l'air pendant %.2f s\n", V, V * Air / 100.f, Air);
	Check(V > WallSpeed && Air < FlingMax, "il atteint un mur avec assez de vitesse");
	Check(Lift(1100.f) * Lift(1100.f) / 1960.f < 100.f, "jamais plus d'un mètre de haut : il ne passe pas les murs");

	// Culbute : à plat une fois retombé, debout à la fin, rien d'infini
	for (int K = 0; K < 7; ++K)
	{
		using namespace ArcMAnim;
		FAnimator A;
		A.Init(EKind(K), 7u + K * 31u);
		FInput In;
		In.Dt = 1.f / 60.f;
		float LieUp = 0.f, EndUp = 0.f;
		bool bFinite = true;
		for (int F = 0; F < 240; ++F)
		{
			const float T = F / 60.f - 1.f;
			In.bFlung = T >= 0.f && T < 1.7f;
			In.bAirborne = T >= 0.f && T < 0.8f;
			In.FlungLeft = T < 0.8f ? 3.f : std::max(0.f, 1.7f - T);
			In.FlyX = In.bAirborne ? -800.f : 0.f;
			A.Update(In);
			const FPieceDelta& R0 = A.GetPose().Pieces[0];
			const float Up = 1.f - 2.f * (R0.QX * R0.QX + R0.QY * R0.QY);
			for (const FPieceDelta& D : A.GetPose().Pieces) bFinite &= std::isfinite(D.X + D.Y + D.Z + D.QX + D.QW + D.SZ);
			if (std::fabs(T - 1.3f) < 0.001f) LieUp = Up;
			if (F == 239) EndUp = Up;
		}
		char What[80];
		snprintf(What, sizeof What, "espèce %d : couché au sol (%.2f), debout ensuite (%.2f)", K, LieUp, EndUp);
		Check(bFinite && std::fabs(LieUp) < 0.2f && EndUp > 0.9f, What);
	}
	return Bad;
}
