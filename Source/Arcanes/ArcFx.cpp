// Moteur des effets : crée les pièces, les anime, et aiguille chaque appel vers la bonne famille.
#include "ArcFx.h"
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

AArcFx* AArcFx::Spawn(UWorld* W, const FVector& Loc, float InLife)
{
	if (!W || W->GetNetMode() == NM_DedicatedServer) return nullptr;
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AArcFx* F = W->SpawnActor<AArcFx>(AArcFx::StaticClass(), FTransform(Loc), P);
	if (F) F->Life = FMath::Max(0.05f, InLife);
	return F;
}

FArcFxPart& AArcFx::Add(const TCHAR* Piece, const FVector& Pos, const FVector& Scale, const FLinearColor& Color, float Glow, float PartLife, float Delay)
{
	FArcFxPart& P = Parts.AddDefaulted_GetRef();
	P.Pos = Pos;
	P.Scale = Scale;
	P.Color = Color;
	P.Glow = Glow;
	P.GlowEnd = Glow * 0.4f;
	P.Life = FMath::Max(0.03f, PartLife);
	P.Delay = Delay;
	P.Comp = ArcClay::Add(this, Root, Piece, Pos, FRotator::ZeroRotator, FVector(0.01f), Color, Glow);
	P.Comp->SetVisibility(false);
	Life = FMath::Max(Life, Delay + P.Life);
	return P;
}

void AArcFx::AddLight(const FLinearColor& Color, float Radius, float Intensity, const FVector& Pos)
{
	Light = NewObject<UPointLightComponent>(this);
	Light->SetupAttachment(Root);
	Light->SetRelativeLocation(Pos);
	Light->SetIntensityUnits(ELightUnits::Candelas);
	Light->SetIntensity(Intensity);
	Light->SetAttenuationRadius(Radius);
	Light->SetLightColor(Color);
	Light->SetCastShadows(false);
	Light->RegisterComponent();
	LightPeak = Intensity;
}

void AArcFx::AddCrumbs(int32 N, float Speed, float Size, const FLinearColor& Color, float Glow, float PartLife)
{
	for (int32 i = 0; i < N; ++i)
	{
		const FVector Dir = (FMath::VRand() * FVector(1, 1, 0.5f) + FVector(0, 0, 0.7f)).GetSafeNormal();
		const float S = Size / 100.f * FMath::FRandRange(0.6f, 1.3f);
		FArcFxPart& P = Add(TEXT("miette"), Dir * Size, FVector(S), Color, Glow, PartLife * FMath::FRandRange(0.7f, 1.f));
		P.Velocity = Dir * Speed * FMath::FRandRange(0.5f, 1.1f);
		P.Gravity = 1100.f;
		P.Rot = FRotator(FMath::FRand() * 360.f, FMath::FRand() * 360.f, 0.f);
		P.Spin = FRotator(FMath::FRandRange(-500.f, 500.f), FMath::FRandRange(-500.f, 500.f), 0.f);
		P.From = 1.f;
		P.Grow = 0.01f;
		P.To = 0.15f;
	}
}

void AArcFx::Pose(FArcFxPart& P, float Time)
{
	if (!P.Comp) return;
	const float T = Time - P.Delay;
	const bool bOn = T >= 0.f && T < P.Life;
	if (P.Comp->IsVisible() != bOn) P.Comp->SetVisibility(bOn);
	if (!bOn) return;

	const float K = T / P.Life;
	const float Travel = P.Drag > 0.01f ? (1.f - FMath::Exp(-P.Drag * T)) / P.Drag : T;
	FVector L = P.Pos + P.Velocity * Travel;
	L.Z = FMath::Max(L.Z - 0.5f * P.Gravity * T * T, FMath::Max(P.FloorZ, -1e6f));

	const float G = FMath::Max(0.01f, P.Grow);
	const float S = K < G ? FMath::Lerp(P.From, 1.f, FMath::InterpEaseOut(0.f, 1.f, K / G, 2.5f))
		: FMath::Lerp(1.f, P.To, FMath::InterpEaseIn(0.f, 1.f, (K - G) / FMath::Max(0.01f, 1.f - G), 1.7f));
	P.Comp->SetRelativeLocationAndRotation(L, P.Rot + P.Spin * T);
	P.Comp->SetRelativeScale3D(P.Scale * FMath::Max(0.002f, S));
	if (P.Glow != P.GlowEnd) ArcClay::Tint(P.Comp, P.Color, FMath::Lerp(P.Glow, P.GlowEnd, K));
}

void AArcFx::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Time = ArcClay::Step(Age);
	for (FArcFxPart& P : Parts) Pose(P, Time);
	if (Light)
	{
		const float A = FMath::Clamp(Age / Life, 0.f, 1.f);
		Light->SetIntensity(LightPeak * (1.f - A) * (1.f - A));
	}
	Age += DeltaSeconds;
	if (Age >= Life) Destroy();
}

void AArcFx::Burst(UWorld* W, const FVector& Loc, float Radius, const FLinearColor& Color, float InLife)
{
	const EArcStyle S = ArcClay::StyleOf(Color);
	switch (S)
	{
	case EArcStyle::Feu: BurstFire(W, Loc, Radius, Color, InLife); break;
	case EArcStyle::Fumee: BurstSmoke(W, Loc, Radius, Color, InLife); break;
	case EArcStyle::Neutre: case EArcStyle::Sang: BurstSteel(W, Loc, Radius, Color, InLife); break;
	default: BurstElement(W, Loc, Radius, Color, InLife, S); break;
	}
}

void AArcFx::Ring(UWorld* W, const FVector& Loc, float Radius, const FLinearColor& Color, float InLife)
{
	const EArcStyle S = ArcClay::StyleOf(Color);
	switch (S)
	{
	case EArcStyle::Feu: RingFire(W, Loc, Radius, Color, InLife); break;
	case EArcStyle::Neutre: case EArcStyle::Sang: case EArcStyle::Fumee: RingSteel(W, Loc, Radius, Color, InLife); break;
	default: RingElement(W, Loc, Radius, Color, InLife, S); break;
	}
}

void AArcFx::Cone(UWorld* W, const FVector& Loc, const FVector& Dir, float Range, float AngleDeg, const FLinearColor& Color)
{
	const EArcStyle S = ArcClay::StyleOf(Color);
	if (S == EArcStyle::Feu) ConeFire(W, Loc, Dir, Range, AngleDeg, Color);
	else ConeElement(W, Loc, Dir, Range, AngleDeg, Color, S);
}
