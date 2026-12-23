#include "ArcFx.h"
#include "ArcTypes.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/World.h"

AArcFx::AArcFx()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = false;
	SetCanBeDamaged(false);
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;
}

AArcFx* AArcFx::Spawn(UWorld* W, const FVector& Loc, EArcFxKind InKind, const FLinearColor& InColor, float InLife)
{
	if (!W || W->GetNetMode() == NM_DedicatedServer) return nullptr;
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AArcFx* F = W->SpawnActor<AArcFx>(AArcFx::StaticClass(), FTransform(Loc), P);
	if (F)
	{
		F->Kind = InKind;
		F->Color = InColor;
		F->Life = FMath::Max(0.05f, InLife);
	}
	return F;
}

UStaticMeshComponent* AArcFx::AddMesh(const TCHAR* Shape, const FVector& RelLoc, const FRotator& Rot, const FVector& Scale, float Glow)
{
	UStaticMeshComponent* C = Arc::AddPart(this, Root, Shape, RelLoc, Scale, Rot, Color, Glow);
	C->SetCastShadow(false);
	FArcFxPart P;
	P.Comp = C;
	P.StartScale = Scale;
	P.EndScale = Scale;
	Parts.Add(P);
	return C;
}

void AArcFx::AddLight(float Radius, float Intensity)
{
	Light = NewObject<UPointLightComponent>(this);
	Light->SetupAttachment(Root);
	Light->SetIntensityUnits(ELightUnits::Candelas);
	Light->SetIntensity(Intensity);
	Light->SetAttenuationRadius(Radius);
	Light->SetLightColor(Color);
	Light->SetCastShadows(false);
	Light->RegisterComponent();
	LightPeak = Intensity;
}

void AArcFx::AddSparks(int32 N, float Speed, float Size)
{
	for (int32 i = 0; i < N; ++i)
	{
		const FVector Dir = FMath::VRand() * FVector(1, 1, 0.6f) + FVector(0, 0, 0.5f);
		const FLinearColor C = FMath::RandBool() ? Color : FLinearColor::LerpUsingHSV(Color, FLinearColor::White, 0.5f);
		UStaticMeshComponent* M = Arc::AddPart(this, Root, TEXT("Cube"), FVector::ZeroVector, FVector(Size / 100.f), FRotator(FMath::FRand() * 360, FMath::FRand() * 360, 0), C, 8.f);
		M->SetCastShadow(false);
		FArcFxPart P;
		P.Comp = M;
		P.Velocity = Dir.GetSafeNormal() * Speed * FMath::FRandRange(0.4f, 1.1f);
		P.StartScale = FVector(Size / 100.f);
		P.EndScale = FVector(0.01f);
		P.Gravity = 900.f;
		Parts.Add(P);
	}
}

void AArcFx::Burst(UWorld* W, const FVector& Loc, float Radius, const FLinearColor& InColor, float InLife)
{
	AArcFx* F = Spawn(W, Loc, EArcFxKind::Burst, InColor, InLife);
	if (!F) return;
	const float S = Radius / 50.f;
	UStaticMeshComponent* Core = F->AddMesh(TEXT("Sphere"), FVector::ZeroVector, FRotator::ZeroRotator, FVector(S * 0.2f), 12.f);
	F->Parts.Last().EndScale = FVector(S);
	(void)Core;
	// une seconde coquille plus claire, plus petite
	F->Color = FLinearColor::LerpUsingHSV(InColor, FLinearColor::White, 0.6f);
	F->AddMesh(TEXT("Sphere"), FVector::ZeroVector, FRotator::ZeroRotator, FVector(S * 0.1f), 20.f);
	F->Parts.Last().EndScale = FVector(S * 0.55f);
	F->Color = InColor;
	F->AddSparks(FMath::Clamp(int32(Radius / 25.f), 6, 22), Radius * 2.5f, FMath::Clamp(Radius / 20.f, 6.f, 18.f));
	F->AddLight(Radius * 4.f, 60.f + Radius * 0.2f);
}

void AArcFx::Ring(UWorld* W, const FVector& Loc, float Radius, const FLinearColor& InColor, float InLife)
{
	AArcFx* F = Spawn(W, Loc + FVector(0, 0, 6), EArcFxKind::Ring, InColor, InLife);
	if (!F) return;
	const float S = Radius / 50.f;
	F->AddMesh(TEXT("Cylinder"), FVector::ZeroVector, FRotator::ZeroRotator, FVector(0.1f, 0.1f, 0.04f), 10.f);
	F->Parts.Last().EndScale = FVector(S, S, 0.01f);
	F->AddLight(Radius * 2.f, 30.f);
}

void AArcFx::Beam(UWorld* W, const FVector& A, const FVector& B, const FLinearColor& InColor, float InLife, bool bZigzag, float Thickness)
{
	AArcFx* F = Spawn(W, A, EArcFxKind::Beam, InColor, InLife);
	if (!F) return;
	const float Len = FVector::Dist(A, B);
	const int32 Segs = bZigzag ? FMath::Clamp(int32(Len / 120.f), 3, 14) : 1;
	FVector Prev = A;
	for (int32 i = 1; i <= Segs; ++i)
	{
		FVector P = FMath::Lerp(A, B, float(i) / Segs);
		if (bZigzag && i < Segs) P += FMath::VRand() * FMath::Min(70.f, Len * 0.08f);
		const FVector Mid = (Prev + P) * 0.5f - A;
		const FVector Dir = (P - Prev);
		const float SegLen = Dir.Size();
		const FRotator Rot = FRotationMatrix::MakeFromZ(Dir.GetSafeNormal()).Rotator();
		const float T = Thickness / 100.f;
		F->AddMesh(TEXT("Cylinder"), Mid, Rot, FVector(T, T, SegLen / 100.f), 25.f);
		F->Parts.Last().EndScale = FVector(0.005f, 0.005f, SegLen / 100.f);
		Prev = P;
	}
	F->SetActorLocation(A);
	F->AddLight(FMath::Max(600.f, Len), 120.f);
	if (F->Light) F->Light->SetRelativeLocation((B - A) * 0.5f);
}

void AArcFx::Telegraph(UWorld* W, const FVector& Loc, float Radius, float InLife, const FLinearColor& InColor)
{
	AArcFx* F = Spawn(W, Loc + FVector(0, 0, 4), EArcFxKind::Telegraph, InColor, InLife);
	if (!F) return;
	const float S = Radius / 50.f;
	F->Color = InColor * 0.35f;
	F->AddMesh(TEXT("Cylinder"), FVector::ZeroVector, FRotator::ZeroRotator, FVector(S, S, 0.02f), 1.f);
	F->Color = InColor;
	F->AddMesh(TEXT("Cylinder"), FVector(0, 0, 2), FRotator::ZeroRotator, FVector(0.01f, 0.01f, 0.025f), 6.f);
	F->Parts.Last().EndScale = FVector(S, S, 0.025f);
	F->FillIndex = F->Parts.Num() - 1;
}

void AArcFx::TelegraphLine(UWorld* W, const FVector& A, const FVector& B, float Width, float InLife, const FLinearColor& InColor)
{
	const FVector Mid = (A + B) * 0.5f;
	AArcFx* F = Spawn(W, Mid + FVector(0, 0, 4), EArcFxKind::TelegraphLine, InColor, InLife);
	if (!F) return;
	const FVector D = (B - A);
	const float Len = D.Size2D();
	F->SetActorRotation(FRotator(0, D.Rotation().Yaw, 0));
	F->Color = InColor * 0.35f;
	F->AddMesh(TEXT("Cube"), FVector::ZeroVector, FRotator::ZeroRotator, FVector(Len / 100.f, Width / 100.f, 0.02f), 1.f);
	F->Color = InColor;
	F->AddMesh(TEXT("Cube"), FVector(0, 0, 2), FRotator::ZeroRotator, FVector(Len / 100.f, 0.01f, 0.025f), 6.f);
	F->Parts.Last().EndScale = FVector(Len / 100.f, Width / 100.f, 0.025f);
	F->FillIndex = F->Parts.Num() - 1;
}

void AArcFx::Splash(UWorld* W, const FVector& Loc, float Radius, const FLinearColor& InColor)
{
	AArcFx* F = Spawn(W, Loc, EArcFxKind::Splash, InColor, 0.7f);
	if (!F) return;
	for (int32 i = 0; i < 14; ++i)
	{
		const float A = FMath::FRand() * 2 * PI;
		UStaticMeshComponent* M = Arc::AddPart(F, F->Root, TEXT("Sphere"), FVector::ZeroVector, FVector(0.12f), FRotator::ZeroRotator,
			FLinearColor::LerpUsingHSV(InColor, FLinearColor::White, FMath::FRand() * 0.5f), 2.f);
		M->SetCastShadow(false);
		FArcFxPart P;
		P.Comp = M;
		P.Velocity = FVector(FMath::Cos(A), FMath::Sin(A), 0) * Radius * FMath::FRandRange(1.f, 2.5f) + FVector(0, 0, FMath::FRandRange(350.f, 650.f));
		P.StartScale = FVector(0.16f);
		P.EndScale = FVector(0.02f);
		P.Gravity = 1600.f;
		F->Parts.Add(P);
	}
	F->AddMesh(TEXT("Cylinder"), FVector(0, 0, 4), FRotator::ZeroRotator, FVector(0.2f, 0.2f, 0.02f), 1.f);
	F->Parts.Last().EndScale = FVector(Radius / 50.f, Radius / 50.f, 0.01f);
}

void AArcFx::Pillar(UWorld* W, const FVector& Loc, float Radius, const FLinearColor& InColor, float InLife)
{
	AArcFx* F = Spawn(W, Loc, EArcFxKind::Pillar, InColor, InLife);
	if (!F) return;
	const float S = Radius / 50.f;
	F->AddMesh(TEXT("Cylinder"), FVector(0, 0, 400), FRotator::ZeroRotator, FVector(S, S, 8.f), 15.f);
	F->Parts.Last().EndScale = FVector(0.01f, 0.01f, 8.f);
	F->AddLight(Radius * 8.f, 80.f);
	F->AddSparks(10, 500.f, 10.f);
}

void AArcFx::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Age += DeltaSeconds;
	const float A = FMath::Clamp(Age / Life, 0.f, 1.f);

	for (int32 i = 0; i < Parts.Num(); ++i)
	{
		FArcFxPart& P = Parts[i];
		if (!P.Comp) continue;
		float K = A;
		if (Kind == EArcFxKind::Burst && P.Gravity == 0.f)
		{
			// gonfle vite, puis se résorbe
			K = A < 0.35f ? FMath::InterpEaseOut(0.f, 1.f, A / 0.35f, 2.f) : 1.f - (A - 0.35f) / 0.65f;
			P.Comp->SetRelativeScale3D(FMath::Lerp(P.StartScale, P.EndScale, FMath::Max(0.f, K)));
			continue;
		}
		if ((Kind == EArcFxKind::Telegraph || Kind == EArcFxKind::TelegraphLine))
		{
			if (i == FillIndex) P.Comp->SetRelativeScale3D(FMath::Lerp(P.StartScale, P.EndScale, A));
			continue;
		}
		if (!P.Velocity.IsNearlyZero() || P.Gravity > 0.f)
		{
			P.Velocity.Z -= P.Gravity * DeltaSeconds;
			P.Comp->AddRelativeLocation(P.Velocity * DeltaSeconds);
			P.Comp->AddRelativeRotation(FRotator(400 * DeltaSeconds, 300 * DeltaSeconds, 0));
		}
		const float E = (Kind == EArcFxKind::Ring || Kind == EArcFxKind::Splash) ? FMath::InterpEaseOut(0.f, 1.f, A, 2.f) : A;
		P.Comp->SetRelativeScale3D(FMath::Lerp(P.StartScale, P.EndScale, E));
	}

	if (Light)
	{
		Light->SetIntensity(LightPeak * (1.f - A) * (1.f - A));
	}

	if (Age >= Life)
	{
		Destroy();
	}
}
