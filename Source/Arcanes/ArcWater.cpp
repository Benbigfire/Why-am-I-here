#include "ArcWater.h"
#include "ArcModel.h"
#include "ArcRoster.h"
#include "ArcTypes.h"
#include "ArcDeck.h"
#include "EngineUtils.h"
#include "Components/InstancedStaticMeshComponent.h"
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

bool AArcWater::BuildClay()
{
	UMaterialInterface* Mat = UArcModel::Clay();
	if (!Mat || !UArcModel::Mesh(TEXT("eau"), TEXT("eau_11"))) return false;
	const auto Layer = [&](UStaticMesh* Mesh, const FLinearColor& Tint)
	{
		UInstancedStaticMeshComponent* I = NewObject<UInstancedStaticMeshComponent>(this);
		I->SetStaticMesh(Mesh);
		I->SetMobility(EComponentMobility::Movable);
		I->SetupAttachment(RootComponent);
		I->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		I->SetCastShadow(false);
		I->RegisterComponent();
		AddInstanceComponent(I);
		UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(Mat, this);
		Arc::SetColor(M, Tint, 0.f);
		I->SetMaterial(0, M);
		return I;
	};
	const FLinearColor Tint = bMurky ? FLinearColor(0.9f, 0.62f, 0.3f) : FLinearColor::White;
	// le motif se répète tous les 2 m et suit le monde : deux bassins qui se touchent se raccordent
	UInstancedStaticMeshComponent* Tiles[2][2];
	for (int32 i = 0; i < 2; ++i) for (int32 j = 0; j < 2; ++j) Tiles[i][j] = Layer(UArcModel::Mesh(TEXT("eau"), *FString::Printf(TEXT("eau_%d%d"), i, j)), Tint);
	if (UStaticMesh* M = UArcModel::Mesh(TEXT("ecume"), TEXT("corps"))) Foam = Layer(M, Tint);

	const FVector At = GetActorLocation();
	const int32 X0 = FMath::RoundToInt32(Min.X / 100.f), X1 = FMath::RoundToInt32(Max.X / 100.f);
	const int32 Y0 = FMath::RoundToInt32(Min.Y / 100.f), Y1 = FMath::RoundToInt32(Max.Y / 100.f);
	for (int32 x = X0; x < X1; ++x)
	{
		for (int32 y = Y0; y < Y1; ++y)
		{
			const FVector Spot(x * 100.f + 50.f - At.X, y * 100.f + 50.f - At.Y, 0.f);
			Tiles[x & 1][y & 1]->AddInstance(FTransform(Spot));
			// un carreau sur trois environ, toujours les mêmes
			const uint32 Dice = (uint32(x) * 73856093u ^ uint32(y) * 19349663u) >> 4;
			if (Foam && Dice % 3 == 0) Foam->AddInstance(FTransform(FRotator(0, (Dice % 5) * 9.f - 18.f, 0), Spot, FVector(0.75f + 0.1f * (Dice % 4))));
		}
	}
	return true;
}

void AArcWater::BeginPlay()
{
	Super::BeginPlay();
	if (UArcRoster* R = UArcRoster::Get(GetWorld())) R->AllWater.AddUnique(this);
	const FVector2D C = (Min + Max) * 0.5f;
	const FVector2D S = (Max - Min);
	SetActorLocation(FVector(C.X, C.Y, SurfaceZ - 6.f));
	if (!BuildClay())
	{
		Surface->SetStaticMesh(Arc::Shape(TEXT("Cube")));
		Surface->SetWorldScale3D(FVector(S.X / 100.f, S.Y / 100.f, 0.12f));
		SurfaceMID = Arc::Paint(Surface, bMurky ? FLinearColor(0.05f, 0.08f, 0.03f) : FLinearColor(0.02f, 0.2f, 0.19f), 0.15f);
	}

	if (UArcDeck::IsFast() || S.GetMin() < 350.f) return; // une lueur de plus par bassin, à peine visible ; aucune pour les morceaux de canal, trop nombreux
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

void AArcWater::EndPlay(const EEndPlayReason::Type Reason)
{
	if (UArcRoster* R = UArcRoster::Get(GetWorld())) R->AllWater.RemoveSwap(this);
	Super::EndPlay(Reason);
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
	for (AArcWater* Pool : UArcRoster::Waters(W))
	{
		if (Pool->Contains2D(P, Margin)) return Pool;
	}
	return nullptr;
}

void AArcWater::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	// petite houle
	Phase += DeltaSeconds;
	// Chaque mouvement renvoie tous les carreaux à la carte graphique : seulement pour l'eau qu'on voit.
	if (Foam && !Foam->WasRecentlyRendered(0.3f)) return;
	if (Surface)
	{
		const FVector L = GetActorLocation();
		if (!UArcDeck::IsFast()) SetActorLocation(FVector(L.X, L.Y, SurfaceZ - 6.f + FMath::Sin(Phase * 1.3f) * 3.f)); // éclairage allégé : l'écume seule bouge
		if (Foam) Foam->SetRelativeLocation(FVector(FMath::Sin(Phase * 0.55f) * 9.f, FMath::Cos(Phase * 0.4f) * 9.f, 1.5f * FMath::Sin(Phase * 1.9f)));
	}
}
