#include "ArcWater.h"
#include "ArcTypes.h"
#include "EngineUtils.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"

AArcWater::AArcWater()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.05f;
	bReplicates = true;
	bAlwaysRelevant = true;
	SetNetUpdateFrequency(4.f);

	Surface = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Surface"));
	RootComponent = Surface;
	Surface->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Surface->SetCastShadow(false);
	Surface->SetMobility(EComponentMobility::Movable);
}

void AArcWater::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AArcWater, Min);
	DOREPLIFETIME(AArcWater, Max);
	DOREPLIFETIME(AArcWater, SurfaceZ);
	DOREPLIFETIME(AArcWater, FloorZ);
	DOREPLIFETIME(AArcWater, Group);
	DOREPLIFETIME(AArcWater, bMurky);
}

void AArcWater::BeginPlay()
{
	Super::BeginPlay();
	const FVector2D C = (Min + Max) * 0.5f;
	const FVector2D S = (Max - Min);
	Surface->SetStaticMesh(Arc::Shape(TEXT("Cube")));
	SetActorLocation(FVector(C.X, C.Y, SurfaceZ - 6.f));
	Surface->SetWorldScale3D(FVector(S.X / 100.f, S.Y / 100.f, 0.12f));
	SurfaceMID = Arc::Paint(Surface, bMurky ? FLinearColor(0.05f, 0.08f, 0.03f) : FLinearColor(0.02f, 0.2f, 0.19f), 0.15f);

	Glow = NewObject<UPointLightComponent>(this);
	Glow->SetupAttachment(Surface);
	Glow->SetUsingAbsoluteScale(true);
	Glow->SetIntensityUnits(ELightUnits::Candelas);
	Glow->SetAttenuationRadius(FMath::Max(S.X, S.Y) * 0.8f);
	Glow->SetCastShadows(false);
	Arc::SoftLight(Glow);
	Glow->SetLightColor(FLinearColor(0.2f, 0.5f, 0.8f));
	Glow->SetIntensity(2.f);
	Glow->RegisterComponent();
	Glow->SetWorldLocation(FVector(C.X, C.Y, SurfaceZ + 120.f));
}

bool AArcWater::Contains2D(const FVector& P, float Margin) const
{
	return P.X >= Min.X - Margin && P.X <= Max.X + Margin && P.Y >= Min.Y - Margin && P.Y <= Max.Y + Margin;
}

FVector AArcWater::RandomPoint() const
{
	return FVector(FMath::FRandRange(Min.X + 80, Max.X - 80), FMath::FRandRange(Min.Y + 80, Max.Y - 80), SurfaceZ);
}

AArcWater* AArcWater::FindAt(const UWorld* W, const FVector& P, float Margin)
{
	if (!W) return nullptr;
	for (TActorIterator<AArcWater> It(W); It; ++It)
	{
		if (It->Contains2D(P, Margin)) return *It;
	}
	return nullptr;
}

void AArcWater::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	// petite houle
	Phase += DeltaSeconds;
	if (Surface)
	{
		const FVector L = GetActorLocation();
		SetActorLocation(FVector(L.X, L.Y, SurfaceZ - 6.f + FMath::Sin(Phase * 1.3f) * 3.f));
	}
}
