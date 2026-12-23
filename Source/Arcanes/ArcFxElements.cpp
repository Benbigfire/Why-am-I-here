// Foudre, glace, eau, poison, arcane, lumière sacrée, et alertes au sol, en pâte à modeler.
#include "ArcFx.h"

void AArcFx::BurstElement(UWorld* W, const FVector& Loc, float Radius, const FLinearColor& Color, float InLife, EArcStyle Style)
{
	AArcFx* F = Spawn(W, Loc, InLife);
	if (!F) return;
	const float S = Radius / 100.f;
	const FLinearColor Clair = FMath::Lerp(Color, FLinearColor::White, 0.5f);
	const TCHAR* Bit = Style == EArcStyle::Froid ? TEXT("eclat") : Style == EArcStyle::Foudre ? TEXT("etoile") : TEXT("goutte");
	if (Style == EArcStyle::Foudre)
	{
		F->Add(Bit, FVector::ZeroVector, FVector(S), Color, 3.5f, InLife * 0.6f).Rot = FRotator(0, FMath::FRand() * 360.f, 0);
	}
	else
	{
		const int32 N = FMath::Clamp(int32(Radius / 20.f), 6, 16);
		for (int32 i = 0; i < N; ++i)
		{
			const FVector Dir = FRotator(FMath::FRandRange(15.f, 70.f), 360.f * i / N, 0.f).Vector();
			FArcFxPart& P = F->Add(Bit, Dir * Radius * 0.1f, FVector(S * FMath::FRandRange(0.35f, 0.7f)), i % 3 ? Color : Clair, 1.2f, InLife);
			P.Rot = FRotationMatrix::MakeFromZX(Dir, FMath::VRand()).Rotator();
			P.Velocity = Dir * Radius * 2.f;
			P.Drag = 5.f;
		}
	}
	F->AddCrumbs(FMath::Clamp(int32(Radius / 30.f), 3, 10), Radius * 2.5f, FMath::Clamp(Radius / 22.f, 5.f, 12.f), Clair, 1.5f, InLife);
	F->AddLight(Color, Radius * 4.f, 40.f + Radius * 0.15f);
}

void AArcFx::RingElement(UWorld* W, const FVector& Loc, float Radius, const FLinearColor& Color, float InLife, EArcStyle Style)
{
	AArcFx* F = Spawn(W, Loc + FVector(0, 0, 6), InLife);
	if (!F) return;
	FArcFxPart& P = F->Add(TEXT("anneau"), FVector::ZeroVector, FVector(Radius / 100.f, Radius / 100.f, 1.5f), Color, 1.8f, InLife);
	P.From = 0.1f;
	P.Grow = 0.8f;
	P.To = 0.9f;
	F->AddLight(Color, Radius * 2.f, 30.f, FVector(0, 0, 60));
}

void AArcFx::Beam(UWorld* W, const FVector& A, const FVector& B, const FLinearColor& Color, float InLife, bool bZigzag, float Thickness)
{
	AArcFx* F = Spawn(W, A, InLife);
	if (!F) return;
	const float Len = FVector::Dist(A, B);
	const int32 Segs = bZigzag ? FMath::Clamp(int32(Len / 120.f), 3, 14) : 1;
	FVector Prev = FVector::ZeroVector;
	for (int32 i = 1; i <= Segs; ++i)
	{
		FVector P = (B - A) * (float(i) / Segs);
		if (bZigzag && i < Segs) P += FMath::VRand() * FMath::Min(70.f, Len * 0.08f);
		const FVector D = P - Prev;
		const float T = Thickness * 1.6f / 100.f;
		FArcFxPart& Part = F->Add(TEXT("segment"), Prev, FVector(T, T, D.Size() / 100.f * 1.06f), Color, 3.5f, InLife);
		Part.Rot = FRotationMatrix::MakeFromZ(D.GetSafeNormal()).Rotator();
		Part.From = 1.f;
		Part.To = 0.9f;
		Prev = P;
	}
	F->AddLight(Color, FMath::Max(600.f, Len), 120.f, (B - A) * 0.5f);
}

void AArcFx::Telegraph(UWorld* W, const FVector& Loc, float Radius, float InLife, const FLinearColor& Color)
{
	AArcFx* F = Spawn(W, Loc + FVector(0, 0, 3), InLife);
	if (!F) return;
	const float S = Radius / 100.f;
	FArcFxPart& Rim = F->Add(TEXT("anneau"), FVector(0, 0, 3), FVector(S, S, 1.f), Color, 1.5f, InLife);
	Rim.From = 0.95f; Rim.Grow = 0.05f; Rim.To = 1.f; Rim.GlowEnd = 3.f;
	FArcFxPart& Fill = F->Add(TEXT("flaque"), FVector::ZeroVector, FVector(S, S, 0.5f), Color * 0.6f, 0.8f, InLife);
	Fill.From = 0.02f; Fill.Grow = 1.f; Fill.To = 1.f; Fill.GlowEnd = 2.f;
}

void AArcFx::TelegraphLine(UWorld* W, const FVector& A, const FVector& B, float Width, float InLife, const FLinearColor& Color)
{
	const FVector D = B - A;
	const float Len = D.Size2D();
	AArcFx* F = Spawn(W, A + FVector(0, 0, 4), InLife);
	if (!F) return;
	F->SetActorRotation(FRotator(0, D.Rotation().Yaw, 0));
	// une file de boulettes aplaties qui se posent l'une après l'autre
	const int32 N = FMath::Clamp(int32(Len / FMath::Max(60.f, Width * 0.5f)), 3, 30);
	for (int32 i = 0; i < N; ++i)
	{
		const float Delay = InLife * 0.5f * i / N;
		FArcFxPart& P = F->Add(TEXT("flaque"), FVector(Len * (i + 0.5f) / N, 0, 0), FVector(Len / N / 210.f, Width / 200.f, 0.6f), Color, 1.2f, InLife - Delay, Delay);
		P.To = 1.f; P.Grow = 0.15f; P.GlowEnd = 3.f;
	}
}

void AArcFx::Splash(UWorld* W, const FVector& Loc, float Radius, const FLinearColor& Color)
{
	AArcFx* F = Spawn(W, Loc, 0.7f);
	if (!F) return;
	for (int32 i = 0; i < 14; ++i)
	{
		const FVector Dir = FRotator(FMath::FRandRange(45.f, 75.f), i * 360.f / 14.f, 0.f).Vector();
		FArcFxPart& P = F->Add(TEXT("goutte"), Dir * 10.f, FVector(FMath::FRandRange(0.2f, 0.42f)), FMath::Lerp(Color, FLinearColor::White, FMath::FRand() * 0.5f), 0.5f, 0.7f);
		P.Velocity = Dir * (Radius * 1.5f + 350.f);
		P.Gravity = 1500.f;
		P.Rot = FRotationMatrix::MakeFromZX(Dir, FVector::RightVector).Rotator();
		P.Grow = 0.15f;
	}
	RingElement(W, Loc, Radius, Color, 0.5f, EArcStyle::Eau);
}

void AArcFx::Pillar(UWorld* W, const FVector& Loc, float Radius, const FLinearColor& Color, float InLife)
{
	AArcFx* F = Spawn(W, Loc, InLife);
	if (!F) return;
	// une spirale de boulettes qui montent
	for (int32 i = 0; i < 20; ++i)
	{
		const float A = i * 0.9f;
		FArcFxPart& P = F->Add(i % 4 ? TEXT("boule") : TEXT("croix"), FVector(FMath::Cos(A) * Radius, FMath::Sin(A) * Radius, 10.f), FVector(FMath::FRandRange(0.1f, 0.22f)), Color, 3.f, InLife * 0.6f, InLife * 0.4f * i / 20.f);
		P.Velocity = FVector(0, 0, 420.f);
		P.Drag = 0.8f;
		P.Spin = FRotator(0, 200.f, 0);
	}
	F->AddLight(Color, Radius * 8.f, 80.f, FVector(0, 0, 120));
}

void AArcFx::ConeElement(UWorld* W, const FVector& Loc, const FVector& Dir, float Range, float AngleDeg, const FLinearColor& Color, EArcStyle Style)
{
	for (int32 i = 1; i <= 4; ++i) BurstElement(W, Loc + Dir * Range * (i / 4.5f), 70.f + 40.f * i, Color, 0.5f, Style);
}
