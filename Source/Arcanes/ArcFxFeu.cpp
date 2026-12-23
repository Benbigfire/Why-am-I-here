// Feu, explosions et fumée en pâte à modeler.
// Les pièces boum, eclair_boum, langue_1/2, mur_feu et volute portent déjà leurs couleurs : on les teinte en blanc, ou plus sombre pour refroidir.
// Leur lueur reste basse (moins de 1) : plus forte, elle efface les plis et les empreintes.
#include "ArcFx.h"
#include "ArcRules.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"

namespace
{
	const FLinearColor Vif(1.f, 1.f, 1.f), Chaud(1.f, 0.72f, 0.6f);
	const FLinearColor Orange(1.f, 0.24f, 0.02f), Jaune(1.f, 0.55f, 0.06f);
	const FLinearColor Suie(0.32f, 0.27f, 0.28f), Cendre(0.5f, 0.44f, 0.45f);
	const TCHAR* Langues[] = { TEXT("langue_1"), TEXT("langue_2") };

	float Au(float A, float B) { return FMath::FRandRange(A, B); }

	/** Hauteur du sol sous l'effet, dans le repère de l'effet. */
	float SolSous(UWorld* W, const FVector& Loc)
	{
		return FMath::Clamp(float(ArcRules::GroundPoint(W, Loc).Z - Loc.Z), -300.f, 0.f);
	}

	/** Écarte une direction de l'axe de la caméra : une langue vue par le bout n'est qu'un rond. */
	FVector DeProfil(UWorld* W, const FVector& Loc, const FVector& Dir)
	{
		const APlayerController* PC = W->GetFirstPlayerController();
		if (!PC || !PC->PlayerCameraManager) return Dir;
		const FVector Vue = (PC->PlayerCameraManager->GetCameraLocation() - Loc).GetSafeNormal();
		return (Dir - Vue * FMath::Max(0.f, float(Dir | Vue) - 0.35f)).GetSafeNormal();
	}

	/** Braises qui volent, retombent et restent posées un instant. */
	void Braises(AArcFx* F, int32 N, const FVector& Pos, const FVector& Elan, float Vitesse, float Taille, float Sol, float Delay, float PartLife)
	{
		for (int32 i = 0; i < N; ++i)
		{
			const FVector Dir = FRotator(Au(25.f, 70.f), 360.f * (i + Au(0.f, 0.8f)) / N, 0.f).Vector();
			const float S = Taille / 100.f * Au(0.6f, 1.3f);
			FArcFxPart& P = F->Add(TEXT("miette"), Pos, FVector(S), i % 3 ? Orange : Jaune, 4.f, PartLife * Au(0.7f, 1.f), Delay);
			P.Velocity = Dir * Vitesse * Au(0.55f, 1.f) + Elan;
			P.Gravity = 1500.f;
			P.Rot = FRotator(Au(0.f, 360.f), Au(0.f, 360.f), 0.f);
			P.Spin = FRotator(Au(-200.f, 200.f), Au(-200.f, 200.f), 0.f);
			P.From = 1.f;
			P.Grow = 0.4f;
			P.GlowEnd = 0.3f;
			P.FloorZ = Sol + S * 18.f;
		}
	}

	/** Bouffée de fumée qui monte en roulant et se résorbe. */
	void Bouffee(AArcFx* F, const FVector& Pos, float Taille, const FVector& Elan, const FLinearColor& C, float Delay, float PartLife)
	{
		FArcFxPart& P = F->Add(TEXT("volute"), Pos, FVector(Taille), C, 0.f, PartLife, Delay);
		P.Velocity = Elan;
		P.Drag = 2.5f;
		P.Rot = FRotator(Au(-25.f, 25.f), Au(0.f, 360.f), 0.f);
		P.Spin = FRotator(Au(-40.f, 40.f), Au(-140.f, 140.f), 0.f);
		P.From = 0.25f;
		P.Grow = 0.3f;
	}
}

void AArcFx::BurstFire(UWorld* W, const FVector& Loc, float Radius, const FLinearColor& Color, float InLife)
{
	AArcFx* F = Spawn(W, Loc, InLife);
	if (!F) return;
	const float S = Radius / 100.f;
	const float T = InLife / 0.5f;
	const float Sol = SolSous(W, Loc);
	const bool bGros = Radius >= 110.f;
	const float Fin = FMath::Pow(FMath::Clamp(180.f / Radius, 0.4f, 1.f), 0.45f); // les grandes explosions ont plus de pièces, pas des pièces géantes

	// éclair : une étoile à plat, très brève
	{
		FArcFxPart& P = F->Add(TEXT("eclair_boum"), FVector(0, 0, Radius * 0.1f), FVector(S * 1.f), Vif, 1.1f, 0.1f * T);
		P.Rot = FRotator(0.f, Au(0.f, 360.f), 0.f);
		P.From = 0.5f;
		P.Grow = 0.35f;
	}
	// boule de feu principale, puis des boules secondaires qui éclatent autour
	{
		FArcFxPart& P = F->Add(TEXT("boum"), FVector::ZeroVector, FVector(S * 1.05f * Fin), Vif, 1.1f, 0.4f * T);
		P.Velocity = FVector(0, 0, Radius * 0.7f);
		P.Rot = FRotator(0.f, Au(0.f, 360.f), 0.f);
		P.Spin = FRotator(0.f, 60.f, 0.f);
		P.From = 0.35f;
		P.Grow = 0.3f;
		P.GlowEnd = 0.25f;
	}
	const float Tour = Au(0.f, 360.f);
	const int32 NBoules = bGros ? FMath::Clamp(int32(Radius / 55.f), 2, 7) : 0;
	for (int32 i = 0; i < NBoules; ++i)
	{
		const FVector Dir = FRotator(Au(5.f, 45.f), Tour + 360.f * i / NBoules + Au(-25.f, 25.f), 0.f).Vector();
		FArcFxPart& P = F->Add(TEXT("boum"), Dir * Radius * 0.3f, FVector(S * Fin * Au(0.42f, 0.72f)), i % 2 ? Chaud : Vif, 0.95f, Au(0.28f, 0.38f) * T, (0.03f + 0.09f * i / NBoules) * T);
		P.Velocity = Dir * Radius * 1.1f;
		P.Drag = 4.f;
		P.Rot = FRotator(Au(0.f, 360.f), Au(0.f, 360.f), 0.f);
		P.GlowEnd = 0.2f;
	}
	// langues : surtout vers le haut, quelques-unes basses, toutes de tailles et de moments différents
	const int32 NLangues = FMath::Clamp(int32(Radius / 26.f), 4, 11);
	for (int32 i = 0; i < NLangues; ++i)
	{
		const bool bBasse = i % 3 == 2;
		const FVector Dir = FRotator(bBasse ? Au(5.f, 25.f) : Au(42.f, 80.f), Tour + 137.5f * i + Au(-15.f, 15.f), 0.f).Vector();
		const FVector Vers = DeProfil(W, Loc, bBasse ? Dir : (Dir + FVector(0, 0, 0.6f)).GetSafeNormal());
		const float L = S * Fin * (bBasse ? Au(0.5f, 0.75f) : Au(0.7f, 1.25f));
		FArcFxPart& P = F->Add(Langues[i % 2], Vers * Radius * 0.22f, FVector(L * 0.95f, L * 0.95f, L), i % 4 == 3 ? Chaud : Vif, 0.75f, Au(0.24f, 0.42f) * T, Au(0.f, 0.07f) * T);
		P.Rot = FRotationMatrix::MakeFromZX(Vers, FRotator(0.f, Au(0.f, 360.f), 0.f).Vector()).Rotator();
		P.Velocity = Vers * Radius * 0.8f + FVector(0, 0, Radius * 0.3f);
		P.Drag = 3.f;
		P.Grow = 0.3f;
	}
	const int32 NFumee = FMath::Clamp(int32(Radius / 45.f), 2, 7);
	for (int32 i = 0; i < NFumee; ++i)
	{
		const FVector Dir = FRotator(Au(15.f, 60.f), Tour + 360.f * i / NFumee + Au(-20.f, 20.f), 0.f).Vector();
		Bouffee(F, Dir * Radius * 0.35f, S * Fin * Au(0.24f, 0.46f), Dir * Radius * 1.1f + FVector(0, 0, Radius * 0.7f), i % 2 ? Suie : Cendre, Au(0.16f, 0.28f) * T, Au(0.45f, 0.7f) * T);
	}
	Braises(F, FMath::Clamp(int32(Radius / 28.f), 4, 13), FVector::ZeroVector, FVector::ZeroVector, 250.f + Radius * 2.f, FMath::Clamp(Radius / 13.f, 7.f, 22.f), Sol, 0.03f * T, 0.85f * T);
	F->AddLight(FLinearColor(1.f, 0.45f, 0.12f), Radius * 4.f, 60.f + Radius * 0.2f, FVector(0, 0, 60));
}

void AArcFx::RingFire(UWorld* W, const FVector& Loc, float Radius, const FLinearColor& Color, float InLife)
{
	AArcFx* F = Spawn(W, Loc, InLife);
	if (!F) return;
	// vague basse et continue : les morceaux se chevauchent et s'élargissent en s'éloignant
	const int32 N = FMath::Clamp(int32(Radius / 22.f), 7, 20);
	const float Large = 2.f * PI * Radius / N / 100.f * 1.5f;
	const float Haut = FMath::Clamp(Radius / 100.f * 0.45f, 0.35f, 1.3f);
	const float Tour = Au(0.f, 360.f);
	const float Frein = 6.f;
	for (int32 i = 0; i < N; ++i)
	{
		const float A = Tour + 360.f * i / N;
		const FVector Out = FRotator(0.f, A, 0.f).Vector();
		FArcFxPart& P = F->Add(TEXT("mur_feu"), Out * Radius * 0.2f, FVector(Haut, Large, Haut * Au(0.8f, 1.25f)), i % 3 == 2 ? Chaud : Vif, 0.75f, InLife * Au(0.92f, 1.f));
		P.Velocity = Out * Radius * 0.76f * Frein;
		P.Drag = Frein;
		P.Rot = FRotator(0.f, A, 0.f);
		P.From = 0.22f;
		P.Grow = 0.6f;
		P.To = 0.45f;
	}
	F->AddLight(FLinearColor(1.f, 0.4f, 0.1f), Radius * 2.5f, 60.f, FVector(0, 0, 220));
}

void AArcFx::BurstSmoke(UWorld* W, const FVector& Loc, float Radius, const FLinearColor& Color, float InLife)
{
	AArcFx* F = Spawn(W, Loc, InLife);
	if (!F) return;
	const float S = Radius / 100.f;
	const float Tour = Au(0.f, 360.f);
	const int32 N = FMath::Clamp(int32(Radius / 20.f), 5, 10);
	Bouffee(F, FVector::ZeroVector, S * 0.8f, FVector(0, 0, Radius * 0.8f), Color, 0.f, InLife * 1.1f);
	for (int32 i = 0; i < N; ++i)
	{
		const FVector Dir = FRotator(Au(0.f, 50.f), Tour + 360.f * i / N + Au(-12.f, 12.f), 0.f).Vector();
		Bouffee(F, Dir * Radius * 0.2f, S * Au(0.35f, 0.65f), Dir * Radius * 1.7f + FVector(0, 0, Radius * 0.4f), Color * Au(0.7f, 1.f), Au(0.f, 0.08f), InLife * Au(1.1f, 1.7f));
	}
}

void AArcFx::ConeFire(UWorld* W, const FVector& Loc, const FVector& Dir, float Range, float AngleDeg, const FLinearColor& Color)
{
	AArcFx* F = Spawn(W, Loc, 0.9f);
	if (!F) return;
	const FVector Av = Dir.GetSafeNormal2D().IsNearlyZero() ? FVector::ForwardVector : Dir.GetSafeNormal2D();
	const float Sol = SolSous(W, Loc);
	const float Demi = AngleDeg * 0.5f;
	const float Bout = FMath::Clamp(2.f * Range * FMath::Tan(FMath::DegreesToRadians(FMath::Min(Demi, 60.f))) / 3.8f, 50.f, 340.f) / 100.f; // taille d'une boule au bout
	const float Frein = 3.5f;
	constexpr int32 Vagues = 5;
	for (int32 V = 0; V < Vagues; ++V)
	{
		const float Depart = 0.075f * V;
		for (int32 i = 0; i < 3; ++i)
		{
			// boules qui roulent vers l'avant et grossissent ; les vagues alternent pour couvrir tout l'angle
			const float A = Demi * 0.78f * ((i - 1) + (V % 2 ? 0.33f : -0.17f)) + Au(-3.f, 3.f);
			const FVector D = Av.RotateAngleAxis(A, FVector::UpVector);
			const float PartLife = Au(0.36f, 0.44f);
			const float Loin = Range * (0.95f - 0.1f * V) * Au(0.88f, 1.f); // les dernières vagues meurent plus près
			const float Trajet = (1.f - FMath::Exp(-Frein * PartLife)) / Frein;
			FArcFxPart& P = F->Add(TEXT("boum"), D * 40.f, FVector(Bout * Au(0.65f, 1.f)), (V + i) % 3 == 2 ? Chaud : Vif, 0.8f, PartLife, Depart + Au(0.f, 0.03f));
			P.Velocity = D * (Loin - 40.f) / Trajet + FVector(0, 0, (Sol + Bout * 30.f) / Trajet);
			P.Drag = Frein;
			P.Rot = FRotator(Au(0.f, 360.f), Av.Rotation().Yaw, 0.f);
			P.Spin = FRotator(-260.f, 0.f, 0.f);
			P.From = 0.1f;
			P.Grow = 0.7f;
			P.GlowEnd = 0.4f;

			// langue couchée dans le sens du souffle : deux par vague, sur les bords puis au milieu
			if (i == (V % 2 ? 0 : 1)) continue;
			const FVector DL = Av.RotateAngleAxis(A + Demi * 0.4f * (i - 1) + Au(-5.f, 5.f), FVector::UpVector);
			FArcFxPart& Q = F->Add(Langues[(V + i) % 2], DL * 50.f, FVector(Bout * 0.8f, Bout * 0.8f, Bout * Au(0.9f, 1.5f)), Vif, 0.75f, PartLife * 0.9f, Depart + Au(0.f, 0.05f));
			Q.Velocity = DL * (Loin * 0.72f) / Trajet + FVector(0, 0, (Sol + Bout * 45.f) / Trajet);
			Q.Drag = Frein;
			Q.Rot = FRotationMatrix::MakeFromZX((DL + FVector(0, 0, 0.3f)).GetSafeNormal(), FVector::UpVector).Rotator();
			Q.From = 0.12f;
			Q.Grow = 0.65f;
		}
	}
	for (int32 i = 0; i < 6; ++i)
	{
		const FVector D = Av.RotateAngleAxis(Demi * Au(-0.85f, 0.85f), FVector::UpVector);
		const float K = 0.3f + 0.11f * i;
		Bouffee(F, D * Range * K + FVector(0, 0, Sol * 0.5f), Bout * (0.2f + 0.3f * K), D * Range * 0.15f + FVector(0, 0, 160.f), i % 2 ? Suie : Cendre, 0.38f + 0.04f * i, Au(0.4f, 0.55f));
	}
	Braises(F, 8, Av * Range * 0.35f, Av * Range * 0.7f, 380.f, 17.f, Sol, 0.15f, 0.8f);
	F->AddLight(FLinearColor(1.f, 0.45f, 0.12f), Range * 1.1f, 110.f, Av * Range * 0.45f + FVector(0, 0, 280));
}