// Moteur des effets : crée les pièces, les anime, et aiguille chaque appel vers la bonne famille.
#include "ArcFx.h"
#include "ArcTypes.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/GameStateBase.h"
#include "Materials/MaterialInstanceDynamic.h"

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

float AArcFx::Density(const UWorld* W)
{
	const AGameStateBase* G = W ? W->GetGameState() : nullptr;
	const int32 Players = G ? G->PlayerArray.Num() : 1; // en couch coop aussi, chacun a le sien
	return Players <= 1 ? 1.f : Players == 2 ? 0.6f : 0.4f;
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
	// beaucoup d'éclairs de lumière à la fois, et tout l'écran clignote : à plusieurs, on en garde quelques-uns
	int32 Lit = 0;
	for (TActorIterator<AArcFx> It(GetWorld()); It; ++It) Lit += It->Light ? 1 : 0;
	const float Share = Density(GetWorld());
	if (Lit >= FMath::CeilToInt32(6.f * Share)) return;
	Light = NewObject<UPointLightComponent>(this);
	Light->SetupAttachment(Root);
	Light->SetRelativeLocation(Pos);
	Light->SetIntensityUnits(ELightUnits::Candelas);
	Intensity *= Share;
	Light->SetIntensity(Intensity);
	Light->SetAttenuationRadius(Radius);
	Light->SetLightColor(Color);
	Light->SetCastShadows(false);
	Arc::SoftLight(Light);
	Light->RegisterComponent();
	LightPeak = Intensity;
}

float AArcFx::AddWave(const TCHAR* Piece, float Radius, float Height, const FLinearColor& A, const FLinearColor& B, float Glow, float Rugosite, bool bEau)
{
	const float Duree = FMath::Clamp(0.5f + Radius / 2600.f, 0.5f, 0.85f);
	const int32 N = FMath::Clamp(int32(Radius / 26.f), 9, 18);
	const float Tour = FMath::FRand() * 360.f;
	for (int32 i = 0; i < N; ++i)
	{
		// Scale.Y : largeur du pan quand la crête est à 1 m du centre ; un peu de recouvrement pour ne laisser aucun trou
		FArcFxPart& P = Add(Piece, FVector::ZeroVector, FVector(1.f, 2.f * PI / N * 1.22f, Height / 100.f * FMath::FRandRange(0.82f, 1.15f)), i % 3 == 2 ? B : A, Glow, Duree);
		P.Rot = FRotator(0.f, Tour + 360.f * i / N, 0.f);
		P.bEau = bEau;
		// l'eau est continue : pas de marche d'un pan à l'autre, seulement une houle lente autour du cercle
		if (bEau) P.Scale.Z = Height / 100.f * (1.f + 0.07f * FMath::Sin(4.f * PI * i / N));
		P.Vague = Radius;
		P.GlowEnd = Glow * 0.3f;
		if (Rugosite < 1.f) if (UMaterialInstanceDynamic* M = Cast<UMaterialInstanceDynamic>(P.Comp->GetMaterial(0))) M->SetScalarParameterValue(TEXT("Rugosite"), Rugosite);
	}
	return Duree;
}

void AArcFx::AddCrumbs(int32 N, float Speed, float Size, const FLinearColor& Color, float Glow, float PartLife)
{
	N = FMath::CeilToInt32(N * Density(GetWorld()));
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
	if (P.Vague > 0.f)
	{
		// la crête court vers la limite en freinant ; la traîne se décolle du centre plus tard et la rattrape au bord
		const float Crete = P.Vague * FMath::InterpEaseOut(0.06f, 1.f, FMath::Min(1.f, K / 0.72f), 2.f);
		const float Traine = P.Vague * FMath::InterpEaseIn(0.f, P.bEau ? 0.6f : 0.8f, FMath::Clamp((K - 0.22f) / 0.78f, 0.f, 1.f), 1.5f);
		const float Long = FMath::Max(4.f, Crete - Traine);
		// à la limite, la vague se déchire : chaque pan se resserre et s'éteint à son heure, sans jamais laisser un anneau
		const float Tard = 0.2f * FMath::Frac(P.Rot.Yaw * 0.3717f + 10.f);
		const float Fin = P.bEau ? 0.f : FMath::SmoothStep(0.5f + Tard, 0.8f + Tard, K);
		const float Chute = P.bEau ? FMath::SmoothStep(0.55f, 1.f, K) : 0.f;
		const float Haut = FMath::Min(1.f, 0.35f + K / 0.3f) * (1.f - 0.75f * Fin) * (1.f - 0.92f * Chute);
		P.Comp->SetRelativeLocationAndRotation(P.Pos + FRotator(0.f, P.Rot.Yaw, 0.f).Vector() * Crete - FVector(0, 0, 14.f * Chute * Chute), FRotator(0.f, P.Rot.Yaw, 0.f));
		P.Comp->SetRelativeScale3D(FVector(Long / 100.f * (1.f - 0.6f * Fin), FMath::Max(0.01f, P.Scale.Y * Crete / 100.f * (1.f - Fin)), FMath::Max(0.01f, P.Scale.Z * Haut)));
		ArcClay::Tint(P.Comp, P.Color, FMath::Lerp(P.Glow, P.GlowEnd, K));
		return;
	}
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
