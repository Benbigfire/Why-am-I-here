#include "ArcPickup.h"
#include "ArcHero.h"
#include "ArcAbilities.h"
#include "ArcRules.h"
#include "ArcRelics.h"
#include "ArcShopCore.h"
#include "ArcGameState.h"
#include "ArcSound.h"
#include "Components/SphereComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Net/UnrealNetwork.h"

AArcPickup::AArcPickup()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	SetReplicateMovement(true);
	Sphere = CreateDefaultSubobject<USphereComponent>(TEXT("Sphere"));
	RootComponent = Sphere;
	Sphere->InitSphereRadius(90.f);
	Sphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Sphere->SetCollisionObjectType(ECC_WorldDynamic);
	Sphere->SetCollisionResponseToAllChannels(ECR_Ignore);
	Sphere->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	Sphere->SetGenerateOverlapEvents(true);
	Gem = CreateDefaultSubobject<USceneComponent>(TEXT("Gem"));
	Gem->SetupAttachment(Sphere);
}

AArcPickup* AArcPickup::Drop(UWorld* W, const FVector& At, EArcPickupKind InKind, FName InItem)
{
	if (!W) return nullptr;
	const FTransform T(At + FVector(0, 0, 60));
	AArcPickup* P = W->SpawnActorDeferred<AArcPickup>(AArcPickup::StaticClass(), T, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!P) return nullptr;
	P->Kind = InKind;
	P->ItemId = InItem;
	P->Velocity = FVector(FMath::FRandRange(-250.f, 250.f), FMath::FRandRange(-250.f, 250.f), 600.f);
	P->FinishSpawning(T);
	P->SetLifeSpan(InKind == EArcPickupKind::Item ? 120.f : 25.f);
	return P;
}

AArcPickup* AArcPickup::SpawnChest(UWorld* W, const FVector& Ground)
{
	if (!W) return nullptr;
	const FTransform T(FRotator(0, FMath::FRandRange(0.f, 360.f), 0), Ground + FVector(0, 0, 60));
	AArcPickup* P = W->SpawnActorDeferred<AArcPickup>(AArcPickup::StaticClass(), T, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!P) return nullptr;
	P->Kind = EArcPickupKind::Chest;
	P->bLanded = true;
	P->SetReplicateMovement(false);
	P->FinishSpawning(T);
	return P;
}

void AArcPickup::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AArcPickup, Kind);
	DOREPLIFETIME(AArcPickup, ItemId);
}

FString AArcPickup::GetLabel() const
{
	if (Kind == EArcPickupKind::Item)
	{
		if (const FArcItemDef* D = ArcData::FindItem(ItemId)) return FString::Printf(TEXT("%s (%s)"), *D->Name, *ArcData::SlotName(D->Slot));
	}
	if (Kind == EArcPickupKind::Chest) return TEXT("Coffre au trésor");
	return FString();
}

FLinearColor AArcPickup::GetColor() const
{
	switch (Kind)
	{
	case EArcPickupKind::HealthOrb: return FLinearColor(0.3f, 1.f, 0.35f);
	case EArcPickupKind::EssenceOrb: return FLinearColor(0.45f, 0.6f, 1.f);
	case EArcPickupKind::Chest: return FLinearColor(1.f, 0.78f, 0.3f);
	default:
		if (const FArcItemDef* D = ArcData::FindItem(ItemId)) return D->Color;
		return FLinearColor::White;
	}
}

void AArcPickup::BeginPlay()
{
	Super::BeginPlay();
	if (HasAuthority())
	{
		Sphere->OnComponentBeginOverlap.AddDynamic(this, &AArcPickup::OnOverlap);
	}
	if (GetNetMode() == NM_DedicatedServer) return;
	const FLinearColor C = GetColor();
	if (Kind == EArcPickupKind::Chest)
	{
		// coffre : caisse de bois cerclée d'or, couvercle bombé, lueur dorée qui s'échappe
		const FLinearColor Wood(0.3f, 0.17f, 0.08f);
		Arc::AddPart(this, Gem, TEXT("Cube"), FVector(0, 0, -30), FVector(1.f, 0.65f, 0.55f), FRotator::ZeroRotator, Wood);
		Arc::AddPart(this, Gem, TEXT("Cylinder"), FVector(0, 0, 0), FVector(0.65f, 0.65f, 1.f), FRotator(0, 0, 90), Wood * 1.2f);
		for (float X : { -35.f, 35.f })
		{
			Arc::AddPart(this, Gem, TEXT("Cube"), FVector(X, 0, -20), FVector(0.08f, 0.68f, 0.8f), FRotator::ZeroRotator, C, 2.f);
		}
		Arc::AddPart(this, Gem, TEXT("Cube"), FVector(0, 33, -12), FVector(0.14f, 0.04f, 0.18f), FRotator::ZeroRotator, C, 4.f);
		Arc::AddPart(this, Gem, TEXT("Cylinder"), FVector(0, 0, -58), FVector(1.7f, 1.7f, 0.02f), FRotator::ZeroRotator, C * 0.5f, 0.6f)->SetCastShadow(false);
	}
	else if (Kind == EArcPickupKind::Item)
	{
		const FArcItemDef* D = ArcData::FindItem(ItemId);
		const bool bBoss = D && D->bBossOnly;
		const float S = bBoss ? 0.8f : 0.55f;
		Arc::AddPart(this, Gem, TEXT("Cube"), FVector::ZeroVector, FVector(S), FRotator(45, 0, 45), C, 8.f);
		Arc::AddPart(this, Gem, TEXT("Cylinder"), FVector(0, 0, 350), FVector(0.25f, 0.25f, 7.f), FRotator::ZeroRotator, C, 6.f)->SetCastShadow(false);
		Arc::AddPart(this, Gem, TEXT("Cylinder"), FVector(0, 0, -55), FVector(1.8f, 1.8f, 0.02f), FRotator::ZeroRotator, C, 3.f)->SetCastShadow(false);
	}
	else
	{
		Arc::AddPart(this, Gem, TEXT("Sphere"), FVector::ZeroVector, FVector(0.35f), FRotator::ZeroRotator, C, 10.f);
	}
	Light = NewObject<UPointLightComponent>(this);
	Light->SetupAttachment(Gem);
	Light->SetIntensityUnits(ELightUnits::Candelas);
	const bool bBig = Kind == EArcPickupKind::Item || Kind == EArcPickupKind::Chest;
	if (bBig) Light->SetRelativeLocation(FVector(0, 0, 130)); // au ras du sol, elle peignait un disque jaune plat
	Light->SetIntensity(bBig ? 50.f : 15.f);
	Light->SetAttenuationRadius(bBig ? 900.f : 300.f);
	Light->SetLightColor(C);
	Light->SetCastShadows(false);
	Arc::SoftLight(Light);
	Light->RegisterComponent();
}

void AArcPickup::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Age += DeltaSeconds;
	if (Gem && Kind != EArcPickupKind::Chest)
	{
		Gem->SetRelativeRotation(FRotator(0, Age * 90.f, 0));
		Gem->SetRelativeLocation(FVector(0, 0, FMath::Sin(Age * 3.f) * 12.f));
	}
	if (HasAuthority() && !bLanded)
	{
		// petit saut à l'apparition puis pose au sol
		Velocity.Z -= 1800.f * DeltaSeconds;
		FVector L = GetActorLocation() + Velocity * DeltaSeconds;
		const FVector G = ArcRules::GroundPoint(GetWorld(), L + FVector(0, 0, 100));
		if (L.Z <= G.Z + 60.f && Velocity.Z < 0.f)
		{
			L.Z = G.Z + 60.f;
			bLanded = true;
		}
		SetActorLocation(L);
	}
	if (HasAuthority() && Age > 0.6f)
	{
		// ramassage aussi par chevauchement continu (si on attendait déjà dessus)
		TArray<AActor*> Over;
		Sphere->GetOverlappingActors(Over, AArcHero::StaticClass());
		for (AActor* A : Over)
		{
			TryGive(Cast<AArcHero>(A));
			if (!IsValid(this) || IsActorBeingDestroyed()) return;
		}
	}
}

void AArcPickup::OnOverlap(UPrimitiveComponent* OverlappedComp, AActor* Other, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (Age > 0.6f) TryGive(Cast<AArcHero>(Other));
}

void AArcPickup::TryGive(AArcHero* H)
{
	if (!H || H->IsDead() || IsActorBeingDestroyed()) return;
	switch (Kind)
	{
	case EArcPickupKind::HealthOrb:
		H->Heal(H->GetMaxHealth() * 0.2f);
		break;
	case EArcPickupKind::EssenceOrb:
		H->Refill(0.25f); // les niveaux viennent des salles : l'essence rend de quoi lancer des sorts
		break;
	case EArcPickupKind::Item:
		H->Equip(ItemId);
		break;
	case EArcPickupKind::Chest:
		OpenChest(H);
		break;
	}
	Destroy();
}

void AArcPickup::OpenChest(AArcHero* H)
{
	UWorld* W = GetWorld();
	const FVector At = GetActorLocation() - FVector(0, 0, 60);
	// deux objets (parfois une pièce de boss), de l'essence et de la vie
	TArray<FName> Common, Rare;
	for (const FArcItemDef& D : ArcData::Items())
	{
		(D.bBossOnly ? Rare : Common).Add(D.Id);
	}
	for (int32 i = 0; i < 2; ++i)
	{
		TArray<FName>& Pool = (i == 1 && Rare.Num() > 0 && FMath::FRand() < 0.3f) ? Rare : Common;
		if (Pool.Num() > 0) Drop(W, At, EArcPickupKind::Item, Pool[FMath::RandRange(0, Pool.Num() - 1)]);
	}
	for (int32 i = 0; i < 4; ++i) Drop(W, At, EArcPickupKind::EssenceOrb);
	Drop(W, At, EArcPickupKind::HealthOrb);
	UArcRelicBag::PayAll(W, ArcShop::CoinChest);
	if (AArcGameState* G = ArcRules::GS(this))
	{
		G->bTreasureFound = true;
		G->MulticastSound(EArcSfx::Chest, At, 1.f, false);
		G->MulticastPillar(At, 90.f, GetColor());
		G->MulticastAnnounce(TEXT("Trésor trouvé !"), FString::Printf(TEXT("%s a ouvert le coffre marqué d'un X"), H ? *H->GetDisplayName() : TEXT("Quelqu'un")), GetColor());
	}
}
