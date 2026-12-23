// Feu, explosions et fumée en pâte à modeler.
#include "ArcFx.h"

namespace
{
	const FLinearColor Rouge(0.75f, 0.06f, 0.02f), Orange(1.f, 0.24f, 0.02f), Jaune(1.f, 0.55f, 0.06f), Creme(1.f, 0.82f, 0.4f);
	const FLinearColor Suie(0.10f, 0.085f, 0.095f), Cendre(0.2f, 0.18f, 0.2f);
	const TCHAR* Flammes[] = { TEXT("flamme_1"), TEXT("flamme_2"), TEXT("flamme_3") };
}

void AArcFx::BurstFire(UWorld* W, const FVector& Loc, float Radius, const FLinearColor& Color, float InLife)
{
	AArcFx* F = Spawn(W, Loc, InLife);
	if (!F) return;
	const float S = Radius / 100.f;
	const int32 N = FMath::Clamp(int32(Radius / 28.f), 5, 13);
	for (int32 i = 0; i < N * 2; ++i)
	{
		const bool bIn = i >= N;
		const float A = 360.f * i / N + FMath::FRandRange(-10.f, 10.f);
		const float Pitch = bIn ? FMath::FRandRange(48.f, 75.f) : FMath::FRandRange(15.f, 42.f);
		const FVector Dir = FRotator(Pitch, A, 0.f).Vector();
		const float L = S * (bIn ? 0.75f : 1.f) * FMath::FRandRange(0.8f, 1.1f);
		FArcFxPart& P = F->Add(Flammes[i % 3], Dir * Radius * 0.08f, FVector(L * 1.1f, L * 1.1f, L), bIn ? Jaune : (i % 2 ? Rouge : Orange), bIn ? 3.f : 2.f, InLife * FMath::FRandRange(0.75f, 1.f));
		P.Rot = FRotationMatrix::MakeFromZX(Dir, FMath::VRand()).Rotator();
		P.Velocity = Dir * Radius * 0.35f;
		P.Drag = 4.f;
		P.Grow = 0.25f;
	}
	F->Add(TEXT("boule"), FVector::ZeroVector, FVector(S * 0.7f), Creme, 4.f, InLife * 0.6f).Grow = 0.3f;
	for (int32 i = 0; i < FMath::Clamp(N * 2 / 3, 3, 9); ++i)
	{
		const FVector Dir = FRotator(FMath::FRandRange(10.f, 60.f), FMath::FRand() * 360.f, 0.f).Vector();
		FArcFxPart& P = F->Add(TEXT("fumee"), Dir * Radius * 0.5f, FVector(S * FMath::FRandRange(0.28f, 0.45f)), i % 2 ? Suie : Cendre, 0.f, InLife * 1.5f, InLife * 0.18f);
		P.Velocity = Dir * Radius * 0.9f + FVector(0, 0, Radius * 0.6f);
		P.Drag = 3.f;
		P.Spin = FRotator(0, FMath::FRandRange(-90.f, 90.f), 0);
	}
	F->AddCrumbs(FMath::Clamp(int32(Radius / 28.f), 4, 14), Radius * 2.4f, FMath::Clamp(Radius / 24.f, 5.f, 15.f), Jaune, 4.f, InLife * 1.3f);
	F->AddLight(FLinearColor(1.f, 0.45f, 0.12f), Radius * 4.f, 60.f + Radius * 0.2f, FVector(0, 0, 60));
}

void AArcFx::RingFire(UWorld* W, const FVector& Loc, float Radius, const FLinearColor& Color, float InLife)
{
	AArcFx* F = Spawn(W, Loc + FVector(0, 0, 4), InLife);
	if (!F) return;
	const int32 N = FMath::Clamp(int32(Radius / 22.f), 8, 22);
	for (int32 i = 0; i < N; ++i)
	{
		const FVector Out = FRotator(0.f, 360.f * i / N, 0.f).Vector();
		const float L = FMath::Clamp(Radius / 100.f * 0.22f, 0.3f, 1.f) * FMath::FRandRange(0.8f, 1.2f);
		FArcFxPart& P = F->Add(Flammes[i % 3], Out * Radius * 0.25f, FVector(L * 1.3f, L * 1.3f, L), i % 2 ? Orange : Jaune, 2.2f, InLife);
		P.Velocity = Out * Radius * 0.75f * 5.f;
		P.Drag = 5.f;
		P.Rot = FRotationMatrix::MakeFromZX((Out + FVector(0, 0, 1.1f)).GetSafeNormal(), Out).Rotator();
	}
}

void AArcFx::BurstSmoke(UWorld* W, const FVector& Loc, float Radius, const FLinearColor& Color, float InLife)
{
	AArcFx* F = Spawn(W, Loc, InLife);
	if (!F) return;
	for (int32 i = 0; i < 8; ++i)
	{
		const FVector Dir = FRotator(FMath::FRandRange(10.f, 70.f), i * 45.f, 0.f).Vector();
		FArcFxPart& P = F->Add(TEXT("fumee"), Dir * Radius * 0.2f, FVector(Radius / 100.f * FMath::FRandRange(0.45f, 0.7f)), Color * 0.6f, 0.f, InLife * 1.6f, 0.02f * i);
		P.Velocity = Dir * Radius * 2.f;
		P.Drag = 3.5f;
	}
}

void AArcFx::ConeFire(UWorld* W, const FVector& Loc, const FVector& Dir, float Range, float AngleDeg, const FLinearColor& Color)
{
	for (int32 i = 1; i <= 4; ++i) BurstFire(W, Loc + Dir * Range * (i / 4.5f), 70.f + 40.f * i, Color, 0.5f);
}
