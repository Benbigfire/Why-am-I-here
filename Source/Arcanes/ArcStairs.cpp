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

	const FLinearColor Glow(0.35f, 0.85f, 1.f);
	// les marches sont dans le décor (ArcMapCore) ; ici, le cercle où le groupe se réunit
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
