#include "ArcStairs.h"
#include "ArcClay.h"
#include "ArcTypes.h"
#include "ArcSound.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"

namespace
{
	constexpr float DoorX = 148.f; // du milieu du palier à la porte, devant sa poignée
}

AArcStairs::AArcStairs()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void AArcStairs::BeginPlay()
{
	Super::BeginPlay();
	if (GetNetMode() == NM_DedicatedServer) return;

	const FLinearColor Glow(0.35f, 0.85f, 1.f);
	// Les marches, le palier et la porte sont dans le décor (ArcMapCore). Ici, ce qui dit « c'est ouvert » :
	// la porte s'emplit de lumière, des galets font le tour du palier, des billes de pâte en montent.
	Arc::AddPart(this, RootComponent, TEXT("Cube"), FVector(DoorX, 0.f, 112.f), FVector(0.06f, 2.5f, 2.2f), FRotator::ZeroRotator, Glow, 1.f)->SetCastShadow(false);
	for (int32 i = 0; i < 12; ++i) Pebbles.Add(ArcClay::Add(this, RootComponent, TEXT("boule"), FVector::ZeroVector, FRotator::ZeroRotator, FVector(0.5f, 0.22f, 0.12f), Glow, 1.2f));
	for (int32 i = 0; i < 10; ++i) Sparks.Add(ArcClay::Add(this, RootComponent, TEXT("boule"), FVector::ZeroVector, FRotator::ZeroRotator, FVector(0.01f), Glow, 1.4f));

	Light = NewObject<UPointLightComponent>(this);
	Light->SetupAttachment(RootComponent);
	Light->SetRelativeLocation(FVector(0, 0, 220));
	Light->SetIntensityUnits(ELightUnits::Candelas);
	Light->SetIntensity(120.f);
	Light->SetAttenuationRadius(1400.f);
	Light->SetLightColor(Glow);
	Light->SetCastShadows(false);
	Arc::SoftLight(Light);
	Light->RegisterComponent();

	ArcSound::Play(this, EArcSfx::Summon, GetActorLocation(), 1.f);
}

void AArcStairs::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Age += DeltaSeconds;
	for (int32 i = 0; i < Pebbles.Num(); ++i)
	{
		// un ovale couché le long du palier
		const float A = i * 2.f * PI / Pebbles.Num() + Age * 0.35f;
		const FVector At(FMath::Cos(A) * 130.f, FMath::Sin(A) * 420.f, 4.f);
		Pebbles[i]->SetRelativeLocationAndRotation(At, FRotator(0.f, FMath::RadiansToDegrees(FMath::Atan2(FMath::Cos(A) * 420.f, -FMath::Sin(A) * 130.f)), 0.f));
	}
	for (int32 i = 0; i < Sparks.Num(); ++i)
	{
		const float K = FMath::Frac(Age * 0.28f + i * 0.1f), A = i * 2.4f + Age * 0.5f;
		Sparks[i]->SetRelativeLocation(FVector(FMath::Cos(A) * 100.f, FMath::Sin(A) * 300.f, 20.f + 260.f * K));
		Sparks[i]->SetRelativeScale3D(FVector(FMath::Max(0.01f, 0.26f * FMath::Sin(K * PI))));
	}
	if (Light) Light->SetIntensity(110.f + 15.f * FMath::Sin(Age * 2.f));
}
