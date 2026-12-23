// Coups d'arme et chocs en pâte à modeler.
#include "ArcFx.h"

void AArcFx::Slash(UWorld* W, const FVector& Loc, const FVector& Dir, float Range, float AngleDeg, const FLinearColor& Color)
{
	AArcFx* F = Spawn(W, Loc, 0.26f);
	if (!F) return;
	F->SetActorRotation(FRotator(0.f, Dir.Rotation().Yaw, 0.f));
	const float S = Range / 100.f;
	const FLinearColor Clair = FMath::Lerp(Color, FLinearColor::White, 0.5f);
	FArcFxPart& A = F->Add(TEXT("croissant"), FVector::ZeroVector, FVector(S, S * AngleDeg / 110.f, S * 1.2f), Color, 1.6f, 0.24f);
	A.Rot = FRotator(0, -AngleDeg * 0.35f, 0);
	A.Spin = FRotator(0, AngleDeg * 3.f, 0);
	A.From = 0.7f; A.Grow = 0.35f; A.To = 0.8f;
	FArcFxPart& B = F->Add(TEXT("filet"), FVector(0, 0, 8), FVector(S * 1.05f, S * 1.05f * AngleDeg / 110.f, S), Clair, 3.f, 0.2f, 0.02f);
	B.Rot = FRotator(0, -AngleDeg * 0.3f, 0);
	B.Spin = FRotator(0, AngleDeg * 3.4f, 0);
	B.From = 0.7f; B.Grow = 0.35f; B.To = 0.85f;
}

void AArcFx::BurstSteel(UWorld* W, const FVector& Loc, float Radius, const FLinearColor& Color, float InLife)
{
	AArcFx* F = Spawn(W, Loc, InLife * 0.6f);
	if (!F) return;
	const float S = Radius / 100.f;
	FArcFxPart& P = F->Add(TEXT("etoile"), FVector::ZeroVector, FVector(S * 0.8f), FMath::Lerp(Color, FLinearColor::White, 0.35f), 3.f, InLife * 0.45f);
	P.Rot = FRotator(0, FMath::FRand() * 360.f, 0);
	P.Grow = 0.35f;
	F->AddCrumbs(FMath::Clamp(int32(Radius / 16.f), 4, 10), Radius * 3.5f, FMath::Clamp(Radius / 11.f, 5.f, 13.f), Color, 1.f, InLife);
}

void AArcFx::RingSteel(UWorld* W, const FVector& Loc, float Radius, const FLinearColor& Color, float InLife)
{
	AArcFx* F = Spawn(W, Loc + FVector(0, 0, 6), InLife);
	if (!F) return;
	FArcFxPart& P = F->Add(TEXT("anneau"), FVector::ZeroVector, FVector(Radius / 100.f, Radius / 100.f, 1.2f), Color, 0.8f, InLife);
	P.From = 0.15f;
	P.Grow = 0.8f;
	P.To = 0.9f;
}
