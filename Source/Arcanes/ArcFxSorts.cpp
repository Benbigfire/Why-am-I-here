// Effets des sorts ajoutés le 25 décembre : la chaîne du harpon et la vague que chevauche le clerc.
#include "ArcFx.h"
#include "ArcClay.h"

namespace ArcFxSorts
{
	/** Les pièces longues sont debout : on les couche le long de Dir. */
	FRotator Vers(const FVector& Dir) { return FRotationMatrix::MakeFromZ(Dir).Rotator(); }
}

void AArcFx::Chain(UWorld* W, const FVector& From, const FVector& To, const FLinearColor& Color)
{
	constexpr float Vie = 0.42f;
	AArcFx* F = Spawn(W, From, Vie);
	if (!F) return;
	const FVector AB = To - From;
	const float Len = FMath::Max(1.f, float(AB.Size()));
	const FVector Dir = AB / Len;
	const FVector Cote = FVector::CrossProduct(Dir, FVector::UpVector).GetSafeNormal();
	// des maillons un sur deux à plat ; ceux du bout partent en dernier et tout revient vers le lanceur
	const int32 N = FMath::Clamp(int32(Len / 42.f), 4, 30);
	for (int32 i = 0; i < N; ++i)
	{
		const float K = (i + 0.5f) / N;
		const float Delay = 0.1f * K;
		FArcFxPart& P = F->Add(TEXT("jonc"), AB * K, FVector(0.28f, 0.16f, 1.6f), i % 2 ? Color * 0.6f : Color, 0.15f, Vie - Delay, Delay);
		P.Rot = ArcFxSorts::Vers(i % 2 ? Cote : FVector::UpVector);
		P.Velocity = -Dir * Len * K * 1.3f;
		P.From = 0.8f; P.Grow = 0.1f; P.To = 0.5f;
	}
	// le crochet, au bout
	FArcFxPart& C = F->Add(TEXT("pointe"), AB, FVector(1.5f), Color, 0.3f, Vie - 0.1f, 0.1f);
	C.Rot = Dir.Rotation();
	C.Velocity = -Dir * Len * 1.3f;
	C.From = 0.9f; C.Grow = 0.1f; C.To = 0.6f;
}

void AArcFx::Surf(UWorld* W, const FVector& Feet, const FVector& Dir, float Range, float Time, float Width, const FLinearColor& Color)
{
	const float Vie = Time + 0.15f;
	AArcFx* F = Spawn(W, Feet, Vie);
	if (!F) return;
	const bool bIce = ArcClay::StyleOf(Color) == EArcStyle::Froid;
	const float Yaw = Dir.Rotation().Yaw;
	const FVector Cote = FRotator(0, Yaw + 90.f, 0).Vector();
	const FVector V = Dir * Range / Time;
	const FLinearColor Ecume(0.9f, 0.96f, 1.f);
	// le rouleau reste sous les pieds du héros pendant toute la glissade
	for (int32 i = 0; i < 2; ++i)
	{
		FArcFxPart& P = F->Add(TEXT("rouleau"), Dir * (i ? -70.f : 25.f), FVector(1.1f, Width / 100.f * (i ? 0.75f : 0.95f), i ? 0.55f : 0.75f), bIce ? Color : FLinearColor(1.f, 0.96f, 0.9f), 0.12f, Vie);
		P.Rot = FRotator(0, Yaw, 0);
		P.Velocity = V;
		P.From = 0.3f; P.Grow = 0.2f; P.To = 0.1f;
	}
	// l'écume ou les cristaux restent derrière, sur le trajet
	const int32 N = FMath::Clamp(int32(Range / 75.f * AArcFx::Density(W)), 6, 24);
	for (int32 i = 0; i < N; ++i)
	{
		const float K = (i + 0.5f) / N;
		const float S = FMath::FRandRange(0.3f, 0.55f);
		FArcFxPart& P = F->Add(bIce ? TEXT("cristaux") : i % 3 ? TEXT("fumee") : TEXT("goutte"), Dir * Range * K + Cote * Width * FMath::FRandRange(-0.7f, 0.7f) + FVector(0, 0, 12.f), FVector(S), bIce || i % 3 == 0 ? Color : Ecume, 0.15f, 0.45f, Time * K);
		P.Rot = FRotator(0, FMath::FRand() * 360.f, 0);
		P.Velocity = Cote * FMath::FRandRange(-90.f, 90.f) + FVector(0, 0, bIce ? 0.f : 160.f);
		P.Gravity = bIce ? 0.f : 500.f;
		P.Grow = 0.25f;
	}
}
