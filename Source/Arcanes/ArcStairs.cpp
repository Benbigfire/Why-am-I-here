#include "ArcStairs.h"
#include "ArcTypes.h"
#include "ArcSound.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"

AArcStairs::AArcStairs()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Spin = CreateDefaultSubobject<USceneComponent>(TEXT("Spin"));
	Spin->SetupAttachment(RootComponent);
}

void AArcStairs::BeginPlay()
{
	Super::BeginPlay();
	if (GetNetMode() == NM_DedicatedServer) return;

	const FLinearColor Frame(0.22f, 0.2f, 0.19f);
	const FLinearColor Glow(0.35f, 0.85f, 1.f);
	// encadrement de pierre
	Arc::AddPart(this, RootComponent, TEXT("Cube"), FVector(0, 170, 15), FVector(3.8f, 0.4f, 0.3f), FRotator::ZeroRotator, Frame);
	Arc::AddPart(this, RootComponent, TEXT("Cube"), FVector(0, -170, 15), FVector(3.8f, 0.4f, 0.3f), FRotator::ZeroRotator, Frame);
	Arc::AddPart(this, RootComponent, TEXT("Cube"), FVector(170, 0, 15), FVector(0.4f, 3.0f, 0.3f), FRotator::ZeroRotator, Frame);
	Arc::AddPart(this, RootComponent, TEXT("Cube"), FVector(-170, 0, 15), FVector(0.4f, 3.0f, 0.3f), FRotator::ZeroRotator, Frame);
	// marches qui s'enfoncent dans le noir (de plus en plus sombres)
	for (int32 i = 0; i < 5; ++i)
	{
		const float K = 1.f - i * 0.2f;
		const float W = 3.0f - i * 0.15f;
		Arc::AddPart(this, RootComponent, TEXT("Cube"), FVector(-120 + i * 55.f, 0, 3 - i * 0.4f), FVector(0.55f, W, 0.03f), FRotator::ZeroRotator, Frame * (0.6f * K));
	}
	Arc::AddPart(this, RootComponent, TEXT("Cube"), FVector(120, 0, 1), FVector(0.9f, 3.0f, 0.02f), FRotator::ZeroRotator, FLinearColor(0.005f, 0.005f, 0.01f));
	// anneau runique qui tourne et colonne de lumière visible de loin
	for (int32 i = 0; i < 8; ++i)
	{
		const float A = i * PI / 4.f;
		Arc::AddPart(this, Spin, TEXT("Cube"), FVector(FMath::Cos(A) * 300.f, FMath::Sin(A) * 300.f, 4), FVector(0.5f, 0.12f, 0.03f), FRotator(0, FMath::RadiansToDegrees(A) + 90.f, 0), Glow, 8.f)->SetCastShadow(false);
	}
	Arc::AddPart(this, RootComponent, TEXT("Cylinder"), FVector(0, 0, 900), FVector(0.5f, 0.5f, 18.f), FRotator::ZeroRotator, Glow, 3.f)->SetCastShadow(false);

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
	if (Spin) Spin->SetRelativeRotation(FRotator(0, Age * 25.f, 0));
	if (Light) Light->SetIntensity(110.f + 15.f * FMath::Sin(Age * 2.f));
}
