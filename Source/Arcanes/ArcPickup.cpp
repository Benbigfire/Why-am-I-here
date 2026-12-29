#include "ArcPickup.h"
#include "ArcHero.h"
#include "ArcHeroAnim.h"
#include "ArcAbilities.h"
#include "ArcRules.h"
#include "ArcRelics.h"
#include "ArcShopCore.h"
#include "ArcGameState.h"
#include "ArcSound.h"
#include "ArcArena.h"
#include "ArcCoffreCore.h"
#include "ArcCouchFrame.h"
#include "ArcFx.h"
#include "ArcModel.h"
#include "ArcTrainCore.h"
#include "Components/SphereComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "EngineUtils.h"
#include "Net/UnrealNetwork.h"

namespace
{
	/** Face à la caméra du jeu : une épée ou un éventail vus par la tranche ne se reconnaissent pas. */
	constexpr float ToCamera = 180.f + ArcCouchFrame::YawDeg;
}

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
	// tombé d'un cavalier ou d'un chariot : le butin est lancé à bord, là où on peut le ramasser
	const bool bOutside = AArcArena::IsTrain() && FMath::Abs(At.X) > ArcTrain::HalfWide;
	FVector In = At;
	if (bOutside)
	{
		In = AArcArena::Safe(FVector(FMath::Sign(At.X) * (ArcTrain::HalfWide - 110.f), At.Y, 0.f), 60.f);
		In.Z = AArcArena::FloorHeight(In);
	}
	const FTransform T(FVector(At.X, At.Y, FMath::Max(At.Z, In.Z)) + FVector(0, 0, 60));
	AArcPickup* P = W->SpawnActorDeferred<AArcPickup>(AArcPickup::StaticClass(), T, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!P) return nullptr;
	P->Kind = InKind;
	P->ItemId = InItem;
	P->Velocity = FVector(FMath::FRandRange(-250.f, 250.f), FMath::FRandRange(-250.f, 250.f), 600.f);
	if (bOutside) P->Velocity = FVector((In.X - At.X) / ArcCoffre::Flight, (In.Y - At.Y) / ArcCoffre::Flight, ArcCoffre::Jump);
	P->FinishSpawning(T);
	P->SetLifeSpan(InKind == EArcPickupKind::Item ? 120.f : 25.f);
	return P;
}

AArcPickup* AArcPickup::Toss(UWorld* W, const FVector& From, const FVector& To, EArcPickupKind InKind, FName InItem)
{
	AArcPickup* P = Drop(W, From, InKind, InItem);
	if (P) P->Velocity = FVector((To.X - From.X) / ArcCoffre::Flight, (To.Y - From.Y) / ArcCoffre::Flight, ArcCoffre::Jump);
	return P;
}

AArcPickup* AArcPickup::SpawnChest(UWorld* W, const FVector& Ground)
{
	if (!W) return nullptr;
	const FTransform T(FRotator(0, ToCamera + FMath::FRandRange(-25.f, 25.f), 0), Ground + FVector(0, 0, 60));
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
	DOREPLIFETIME(AArcPickup, bOpen);
}

bool AArcPickup::IsOwnedBy(const AArcHero& H) const
{
	if (Kind != EArcPickupKind::Item || !H.GetEquipped().Contains(ItemId)) return false;
	// une carte a pu changer l'élément de l'attaque depuis : l'arme le remet
	const FArcItemDef* D = ArcData::FindItem(ItemId);
	return D && (D->BaseElement == EArcElement::None || (H.GetKit().Abilities.IsValidIndex(0) && H.GetKit().Abilities[0].Element == D->BaseElement));
}

int32 AArcPickup::RecyclePrice() const
{
	const FArcItemDef* D = ArcData::FindItem(ItemId);
	return D && D->bBossOnly ? ArcShop::RecycleBoss : ArcShop::RecycleItem;
}

AArcPickup* AArcPickup::NearestItem(const AArcHero& H, float Range)
{
	AArcPickup* Near = nullptr;
	for (TActorIterator<AArcPickup> It(H.GetWorld()); It; ++It)
	{
		if (It->Kind != EArcPickupKind::Item || It->IsActorBeingDestroyed()) continue;
		const float D = FVector::Dist(H.GetActorLocation(), It->GetActorLocation());
		if (D < Range) { Range = D; Near = *It; }
	}
	return Near;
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
	BuildBody();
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

void AArcPickup::BuildBody()
{
	const FLinearColor C = GetColor();
	const FArcItemDef* D = Kind == EArcPickupKind::Item ? ArcData::FindItem(ItemId) : nullptr;
	const FString Model = Kind == EArcPickupKind::Chest ? FString(TEXT("coffre"))
		: Kind == EArcPickupKind::HealthOrb ? FString(TEXT("butin_vie"))
		: Kind == EArcPickupKind::EssenceOrb ? FString(TEXT("butin_essence")) : TEXT("butin_") + ItemId.ToString();
	const float Size = Kind == EArcPickupKind::Item ? (D && D->bBossOnly ? 1.45f : 1.2f) : 1.f;
	Body = UArcModel::Build(this, Gem, *Model, Size);
	if (Body)
	{
		// le modèle est posé sur son origine ; l'acteur est 60 cm au-dessus du sol
		Body->SetRelativeLocation(FVector(0, 0, Kind == EArcPickupKind::Chest ? -60.f : Kind == EArcPickupKind::Item ? -28.f : -10.f));
		Arc::SetColor(Body->BodyMID, FLinearColor::White, 0.f);
		if (Kind == EArcPickupKind::Item) Base = UArcModel::Build(this, Sphere, TEXT("butin_socle"));
		if (Base)
		{
			Base->SetRelativeLocation(FVector(0, 0, -57));
			Arc::SetColor(Base->BodyMID, C, 0.5f);
		}
		return;
	}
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
}

void AArcPickup::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Age += DeltaSeconds;
	if (Kind == EArcPickupKind::Chest) TickChest(DeltaSeconds);
	else
	{
		// il se balance sans jamais montrer son dos
		Gem->SetRelativeRotation(FRotator(0, ToCamera + 32.f * FMath::Sin(Age * 1.6f), 0));
		Gem->SetRelativeLocation(FVector(0, 0, FMath::Sin(Age * 3.f) * 8.f));
		if (Base)
		{
			Base->SetVisibility(Age > ArcCoffre::Flight, true); // il se pose avec l'objet, il ne vole pas
			Base->SetRelativeRotation(FRotator(0, Age * 24.f, 0));
		}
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
		if (IsOwnedBy(*H)) return;
		H->Equip(ItemId);
		break;
	case EArcPickupKind::Chest:
		OpenChest();
		return; // il reste là, ouvert, puis s'efface
	}
	Destroy();
}

void AArcPickup::OpenChest()
{
	if (bOpen) return;
	bOpen = true;
	Sphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (AArcGameState* G = ArcRules::GS(this)) G->bTreasureFound = true;
	OnRep_Open();
}

void AArcPickup::OnRep_Open()
{
	if (!bOpen) return;
	ArcSound::Play(this, EArcSfx::ChestOpen, GetActorLocation(), 0.8f);
	// le héros le plus proche est celui qui l'ouvre : il force, et le couvercle le fait partir en arrière
	UArcHeroAnim* Opener = nullptr;
	float Near = 260.f;
	for (const AArcCharacterBase* C : ArcRules::CharactersIn(GetWorld(), GetActorLocation(), Near))
	{
		const float D = float(FVector::Dist2D(C->GetActorLocation(), GetActorLocation()));
		UArcHeroAnim* Anim = D < Near ? C->FindComponentByClass<UArcHeroAnim>() : nullptr;
		if (!Anim) continue;
		Near = D;
		Opener = Anim;
	}
	if (Opener) Opener->React(TEXT("coffre"), ArcCoffre::Pop);
}

void AArcPickup::TickChest(float DeltaSeconds)
{
	const float Was = OpenAge;
	if (bOpen) OpenAge += DeltaSeconds;
	const ArcCoffre::FPose P = bOpen ? ArcCoffre::Opening(OpenAge) : ArcCoffre::Closed(Age);
	// le modèle s'écrase vers le sol, pas vers le milieu de l'acteur
	Gem->SetRelativeLocation(FVector(0, 0, P.Hop - 60.f * (1.f - P.High)));
	Gem->SetRelativeRotation(FRotator(0, 0, P.Roll));
	Gem->SetRelativeScale3D(FVector(P.Wide, P.Wide, FMath::Max(P.High, 0.01f)));
	if (Body)
	{
		Body->Pose(TEXT("couvercle"), FRotator(P.Lid, 0, 0));
		Arc::SetColor(Body->BodyMID, FLinearColor::White, 0.12f * P.Glow);
	}
	if (Light) Light->SetIntensity(20.f + 130.f * P.Glow);
	if (bOpen && Was < ArcCoffre::Pop && OpenAge >= ArcCoffre::Pop && GetNetMode() != NM_DedicatedServer)
	{
		// une gerbe de pièces
		if (AArcFx* F = AArcFx::Spawn(GetWorld(), GetActorLocation() - FVector(0, 0, 58), 1.1f))
		{
			for (int32 i = 0; i < 16; ++i)
			{
				const FVector Dir = FRotator(0, i * 137.5f, 0).Vector();
				FArcFxPart& C = F->Add(TEXT("boule"), FVector(0, 0, 70) + Dir * 20.f, FVector(0.17f, 0.17f, 0.05f), FLinearColor(1.f, 0.62f, 0.1f), 0.35f, FMath::FRandRange(0.75f, 1.05f));
				C.Velocity = Dir * FMath::FRandRange(70.f, 230.f) + FVector(0, 0, FMath::FRandRange(430.f, 720.f));
				C.Gravity = 1500.f; C.FloorZ = 4.f; C.From = 0.6f; C.Grow = 0.1f; C.To = 0.6f;
				C.Spin = FRotator(FMath::FRandRange(300.f, 700.f), 0, FMath::FRandRange(-300.f, 300.f));
			}
		}
	}
	if (!HasAuthority()) return;
	if (!bSpilled && OpenAge >= ArcCoffre::Loot)
	{
		bSpilled = true;
		SpillChest();
	}
	if (OpenAge >= ArcCoffre::Gone) Destroy();
}

void AArcPickup::SpillChest()
{
	UWorld* W = GetWorld();
	const FVector At = GetActorLocation() - FVector(0, 0, 60);
	// deux objets (parfois une pièce de boss), chacun à sa place devant le coffre, puis de l'essence et de la vie autour
	const auto Spot = [&](float Yaw, float Far) { return AArcArena::Safe(At + FRotator(0, GetActorRotation().Yaw + Yaw, 0).Vector() * Far, 50.f); };
	TArray<FName> Common, Rare;
	for (const FArcItemDef& D : ArcData::Items())
	{
		(D.bBossOnly ? Rare : Common).Add(D.Id);
	}
	FName First;
	for (int32 i = 0; i < 2; ++i)
	{
		TArray<FName>& Pool = (i == 1 && Rare.Num() > 0 && FMath::FRand() < 0.3f) ? Rare : Common;
		Pool.Remove(First); // jamais deux fois le même
		if (Pool.Num() == 0) continue;
		First = Pool[FMath::RandRange(0, Pool.Num() - 1)];
		Toss(W, At, Spot(i ? 48.f : -48.f, 250.f), EArcPickupKind::Item, First);
	}
	for (int32 i = 0; i < 4; ++i) Toss(W, At, Spot((i < 2 ? -1.f : 1.f) * (i % 2 ? 88.f : 122.f), 200.f), EArcPickupKind::EssenceOrb);
	Toss(W, At, Spot(0.f, 190.f), EArcPickupKind::HealthOrb);
	UArcRelicBag::PayAll(W, ArcShop::CoinChest);
}
