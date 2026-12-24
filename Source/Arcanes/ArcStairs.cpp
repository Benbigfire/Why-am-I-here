#include "ArcStairs.h"
#include "ArcClay.h"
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

	const FLinearColor Glow(0.35f, 0.85f, 1.f);
	// les marches sont dans le décor (ArcMapCore) ; ici, le cercle où le groupe se réunit
	// anneau de galets qui tourne, et des billes de pâte qui montent
	for (int32 i = 0; i < 8; ++i)
	{
		const float A = i * PI / 4.f;
		ArcClay::Add(this, Spin, TEXT("boule"), FVector(FMath::Cos(A) * 300.f, FMath::Sin(A) * 300.f, 4), FRotator(0, FMath::RadiansToDegrees(A) + 90.f, 0), FVector(0.62f, 0.26f, 0.12f), Glow, 1.2f);
	}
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
	if (Spin) Spin->SetRelativeRotation(FRotator(0, Age * 25.f, 0));
	for (int32 i = 0; i < Sparks.Num(); ++i)
	{
		const float K = FMath::Frac(Age * 0.28f + i * 0.1f), A = i * 2.4f + Age * 0.5f;
		Sparks[i]->SetRelativeLocation(FVector(FMath::Cos(A) * 130.f, FMath::Sin(A) * 130.f, 20.f + 420.f * K));
		Sparks[i]->SetRelativeScale3D(FVector(FMath::Max(0.01f, 0.26f * FMath::Sin(K * PI))));
	}
	if (Light) Light->SetIntensity(110.f + 15.f * FMath::Sin(Age * 2.f));
}
