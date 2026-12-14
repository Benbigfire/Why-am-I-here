#include "ArcPickup.h"
#include "ArcHero.h"
#include "ArcAbilities.h"
#include "ArcRules.h"
#include "ArcGameState.h"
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
	P->Velocity = FVector(FMath::FRandRange(-250, 250), FMath::FRandRange(-250, 250), 600.f);
	P->FinishSpawning(T);
	P->SetLifeSpan(InKind == EArcPickupKind::Item ? 120.f : 25.f);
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
	return FString();
}

FLinearColor AArcPickup::GetColor() const
{
	switch (Kind)
	{
	case EArcPickupKind::HealthOrb: return FLinearColor(0.3f, 1.f, 0.35f);
	case EArcPickupKind::EssenceOrb: return FLinearColor(0.45f, 0.6f, 1.f);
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
	if (Kind == EArcPickupKind::Item)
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
	Light->SetIntensity(Kind == EArcPickupKind::Item ? 80.f : 15.f);
	Light->SetAttenuationRadius(Kind == EArcPickupKind::Item ? 900.f : 300.f);
	Light->SetLightColor(C);
	Light->SetCastShadows(false);
	Light->RegisterComponent();
}

void AArcPickup::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Age += DeltaSeconds;
	if (Gem)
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
		H->AddXP(15);
		break;
	case EArcPickupKind::Item:
		H->Equip(ItemId);
		break;
	}
	Destroy();
}
