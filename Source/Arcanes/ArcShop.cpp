#include "ArcShop.h"
#include "ArcArena.h"
#include "ArcGameState.h"
#include "ArcHero.h"
#include "ArcModel.h"
#include "ArcPickup.h"
#include "ArcRules.h"
#include "ArcShopCore.h"
#include "ArcSound.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Net/UnrealNetwork.h"

namespace
{
	FVector ShopOffset(ArcMap::FPt P) { return FVector(P.X, P.Y, 0.f); }

	/** Sort du sol en dépassant un peu sa taille, comme une boule de pâte qu'on lâche. */
	float ShopSpring(float T)
	{
		if (T <= 0.f) return 0.01f;
		return FMath::Max(0.01f, 1.f - FMath::Exp(-7.f * T) * FMath::Cos(11.f * T));
	}
}

AArcShop::AArcShop()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	Merchant = CreateDefaultSubobject<USceneComponent>(TEXT("Merchant"));
	Merchant->SetupAttachment(RootComponent);
	Merchant->SetRelativeLocation(ShopOffset(ArcShop::MerchantAt()));
	Merchant->SetRelativeRotation(FRotator(0.f, 180.f, 0.f)); // face aux joueurs, donc à la caméra

	// obstacles : fermés dès que plus personne n'est dedans (TryBlock)
	for (int32 i = 0; i <= ArcShop::Stands; ++i)
	{
		const bool bMerchant = i == ArcShop::Stands;
		UCapsuleComponent* C = CreateDefaultSubobject<UCapsuleComponent>(*FString::Printf(TEXT("Block%d"), i));
		C->SetupAttachment(RootComponent);
		C->SetRelativeLocation(ShopOffset(bMerchant ? ArcShop::MerchantAt() : ArcShop::StandAt(i)));
		C->InitCapsuleSize(bMerchant ? ArcShop::MerchantR : ArcShop::StandR, bMerchant ? 300.f : 180.f);
		C->SetCollisionObjectType(ECC_WorldDynamic);
		C->SetCollisionResponseToAllChannels(ECR_Ignore);
		C->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCanEverAffectNavigation(false);
		C->CanCharacterStepUpOn = ECB_No;
		Blocks.Add(C);
		if (bMerchant) break;
		USceneComponent* S = CreateDefaultSubobject<USceneComponent>(*FString::Printf(TEXT("Stand%d"), i));
		S->SetupAttachment(RootComponent);
		S->SetRelativeLocation(ShopOffset(ArcShop::StandAt(i)));
		Stands.Add(S);
	}
}

void AArcShop::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AArcShop, Stock);
}

AArcShop* AArcShop::Find(const UWorld* W)
{
	if (W)
	{
		for (TActorIterator<AArcShop> It(W); It; ++It)
		{
			if (!It->IsActorBeingDestroyed()) return *It;
		}
	}
	return nullptr;
}

void AArcShop::Close(UWorld* W)
{
	for (TActorIterator<AArcShop> It(W); It; ++It) It->Destroy();
}

AArcShop* AArcShop::Open(UWorld* W)
{
	const AArcGameState* G = ArcRules::GS(W);
	if (!G) return nullptr;
	const ArcMap::FPt P = ArcShop::FindPlace(AArcArena::Plan());
	return OpenAt(W, FVector(P.X, P.Y, AArcArena::Plan().FloorAt(P.X, P.Y)), G->Floor);
}

AArcShop* AArcShop::OpenAt(UWorld* W, const FVector& Place, int32 Visit)
{
	const AArcGameState* G = ArcRules::GS(W);
	if (!G) return nullptr;
	Close(W);
	UArcRelicBag::CatchUp(W);

	int32 Heroes = 0;
	for (TActorIterator<AArcHero> It(W); It; ++It) ++Heroes;
	const TArray<FArcRelicDef>& All = ArcRelics::All();
	const bool bBankLate = AArcArena::Theme(G->Floor).Kind + 1 >= ArcShop::BankFloors;
	std::vector<int> Prices;
	std::vector<bool> Skip;
	for (const FArcRelicDef& D : All)
	{
		bool bEveryone = Heroes > 0;
		for (TActorIterator<AArcHero> It(W); It; ++It) bEveryone &= It->GetRelics()->Has(D.Id);
		Prices.push_back(D.Price);
		Skip.push_back(bEveryone || (D.bCoopOnly && Heroes < 2) || (bBankLate && D.Price == ArcShop::PriceBank));
	}

	const FTransform T(Place);
	AArcShop* S = W->SpawnActorDeferred<AArcShop>(StaticClass(), T, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!S) return nullptr;
	for (const int I : ArcShop::PickStock(Prices, Skip, unsigned(G->MapSeed), Visit)) S->Stock.Add(All[I].Id);
	S->FinishSpawning(T);
	return S;
}

FVector AArcShop::StandLocation(int32 I) const { return GetActorLocation() + ShopOffset(ArcShop::StandAt(I)); }
FVector AArcShop::MerchantLocation() const { return GetActorLocation() + ShopOffset(ArcShop::MerchantAt()); }

const FArcRelicDef* AArcShop::RelicAt(int32 I) const { return Stock.IsValidIndex(I) ? ArcRelics::Find(Stock[I]) : nullptr; }

int32 AArcShop::StandNear(const AArcHero& H) const
{
	int32 Best = INDEX_NONE;
	float Nearest = ArcShop::Reach;
	for (int32 i = 0; i < Stock.Num(); ++i)
	{
		const float D = FVector::Dist2D(H.GetActorLocation(), StandLocation(i));
		if (D < Nearest) { Nearest = D; Best = i; }
	}
	return Best;
}

float AArcShop::StandPop(int32 I) const
{
	const float Birth = ShopSpring(Age - 0.35f - 0.12f * I);
	return I >= 0 && I < int32(UE_ARRAY_COUNT(Pop)) ? Birth * (1.f + 0.35f * FMath::Sin(FMath::Clamp(Pop[I], 0.f, 1.f) * PI)) : Birth;
}

void AArcShop::BeginPlay()
{
	Super::BeginPlay();
	if (GetNetMode() == NM_DedicatedServer) return;

	Body = UArcModel::Build(this, Merchant, TEXT("marchand"));
	if (Body)
	{
		FaceCalm = UArcModel::Mesh(TEXT("marchand"), TEXT("visage_neutre"));
		FaceHappy = UArcModel::Mesh(TEXT("marchand"), TEXT("visage_content"));
	}
	else // modèles pas encore importés : une silhouette d'escargot en formes simples
	{
		const FLinearColor Skin(0.4f, 0.32f, 0.18f);
		Arc::AddPart(this, Merchant, TEXT("Sphere"), FVector(-60, 0, 130), FVector(1.f, 2.f, 2.f), FRotator::ZeroRotator, FLinearColor(0.35f, 0.08f, 0.1f));
		Arc::AddPart(this, Merchant, TEXT("Cylinder"), FVector(60, 0, 50), FVector(0.7f, 0.7f, 1.f), FRotator::ZeroRotator, Skin);
		Arc::AddPart(this, Merchant, TEXT("Sphere"), FVector(75, 0, 115), FVector(0.75f), FRotator::ZeroRotator, FLinearColor(0.2f, 0.08f, 0.28f));
	}
	for (USceneComponent* S : Stands)
	{
		if (UArcModel::Build(this, S, TEXT("etal"))) continue;
		Arc::AddPart(this, S, TEXT("Cylinder"), FVector(0, 0, 28), FVector(0.62f, 0.62f, 0.56f), FRotator::ZeroRotator, FLinearColor(0.2f, 0.1f, 0.05f));
		Arc::AddPart(this, S, TEXT("Cylinder"), FVector(0, 0, 59), FVector(0.7f, 0.7f, 0.08f), FRotator::ZeroRotator, FLinearColor(0.3f, 0.03f, 0.05f));
	}

	Light = NewObject<UPointLightComponent>(this);
	Light->SetupAttachment(RootComponent);
	Light->SetRelativeLocation(FVector(-40, 0, 330));
	Light->SetIntensityUnits(ELightUnits::Candelas);
	Light->SetIntensity(0.f);
	Light->SetAttenuationRadius(1100.f);
	Light->SetLightColor(FLinearColor(1.f, 0.66f, 0.34f));
	Light->SetCastShadows(false);
	Arc::SoftLight(Light);
	Light->RegisterComponent();

	Speak(TEXT("Psst... par ici, les affaires !"), 6.f);
	Tick(0.f); // déjà minuscule à la première image
}

void AArcShop::Speak(const FString& What, float Seconds)
{
	Line = What;
	LineUntil = Age + Seconds;
}

void AArcShop::MulticastSold_Implementation(uint8 Stand)
{
	if (Stand < int32(UE_ARRAY_COUNT(Pop))) Pop[Stand] = 1.f;
	Happy = 3.f;
	const TCHAR* Thanks[] = { TEXT("Bon choix ! Aucun remboursement."), TEXT("Il appartenait à un héros. Enfin, presque."), TEXT("Prends-en soin. Ou pas."), TEXT("Merci ! Je m'offre une feuille de salade."), TEXT("Garanti sans malédiction. Je crois.") };
	Speak(Thanks[FMath::RandRange(0, int32(UE_ARRAY_COUNT(Thanks)) - 1)], 4.f);
	if (GetNetMode() == NM_DedicatedServer) return;
	ArcSound::Play(this, EArcSfx::Chest, StandLocation(Stand), 0.35f, 1.25f);
	ArcSound::Cue(this, TEXT("marchand_vendu"), MerchantLocation());
}

void AArcShop::FreePickups()
{
	for (TActorIterator<AArcPickup> It(GetWorld()); It; ++It)
	{
		FVector L = It->GetActorLocation();
		const FVector M = MerchantLocation();
		if (FVector::Dist2D(L, M) > ArcShop::MerchantR + 40.f) continue;
		const float Side = L.Y >= M.Y ? 1.f : -1.f;
		const FVector To = GetActorLocation() + FVector(-215.f, Side * 60.f, 0.f);
		It->SetActorLocation(FVector(To.X, To.Y, L.Z));
	}
}

void AArcShop::TryBlock()
{
	for (UCapsuleComponent* C : Blocks)
	{
		if (C->GetCollisionEnabled() != ECollisionEnabled::NoCollision) continue;
		bool bFree = true;
		for (TActorIterator<AArcHero> It(GetWorld()); It && bFree; ++It)
		{
			bFree = FVector::Dist2D(It->GetActorLocation(), C->GetComponentLocation()) > C->GetScaledCapsuleRadius() + It->GetSimpleCollisionRadius() + 4.f;
		}
		if (bFree) C->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	}
}

void AArcShop::AnimateMerchant(float Dt)
{
	const float Born = ShopSpring(Age);
	Merchant->SetRelativeScale3D(FVector(Born));
	if (!Body) return;

	// il suit du regard le client le plus proche, et lève la tête vers la caméra
	const AArcHero* Client = nullptr;
	float Near = 900.f;
	for (TActorIterator<AArcHero> It(GetWorld()); It; ++It)
	{
		const float D = FVector::Dist2D(It->GetActorLocation(), MerchantLocation());
		if (!It->IsDead() && D < Near) { Near = D; Client = *It; }
	}
	if (Client && !bGreeted && Born > 0.9f)
	{
		bGreeted = true;
		ArcSound::Cue(this, TEXT("marchand_bonjour"), MerchantLocation());
	}
	float Want = 0.f;
	if (Client)
	{
		const FVector To = Merchant->GetComponentTransform().InverseTransformVectorNoScale(Client->GetActorLocation() - MerchantLocation());
		Want = FMath::Clamp(float(FMath::RadiansToDegrees(FMath::Atan2(To.Y, To.X))), -38.f, 38.f);
	}
	Look = FMath::FInterpTo(Look, Want, Dt, 4.f);
	const float Joy = FMath::Clamp(Happy, 0.f, 1.f);

	// repère des maillages importés : avant = +Y, donc basculer = tourner autour de X, pencher = autour de Y
	const auto Turn = [](float Tip, float Yaw, float Lean)
	{
		return FQuat(FVector::UpVector, FMath::DegreesToRadians(Yaw)) * FQuat(FVector::ForwardVector, FMath::DegreesToRadians(Tip)) * FQuat(FVector::RightVector, FMath::DegreesToRadians(Lean));
	};
	const float Breath = FMath::Sin(Age * 1.8f), Hop = FMath::Abs(FMath::Sin(Age * 9.f)) * Joy;
	if (USceneComponent* C = Body->Piece(TEXT("corps"))) C->SetRelativeScale3D(FVector(1.f - 0.008f * Breath + 0.02f * Hop, 1.f - 0.008f * Breath + 0.02f * Hop, 1.f + 0.016f * Breath - 0.04f * Hop));
	if (USceneComponent* C = Body->Piece(TEXT("tete"))) C->SetRelativeRotation(Turn(16.f + 2.5f * FMath::Sin(Age * 1.8f - 0.8f) + 6.f * Hop, Look, 4.f * FMath::Sin(Age * 0.9f)));
	if (USceneComponent* C = Body->Piece(TEXT("bras_g"))) C->SetRelativeRotation(Turn(6.f * FMath::Sin(Age * 1.3f) + 35.f * Hop, 0.f, 0.f));
	if (USceneComponent* C = Body->Piece(TEXT("bras_d"))) C->SetRelativeRotation(Turn(4.f + 5.f * FMath::Sin(Age * 2.1f), 0.f, 0.f)); // il soupèse ses pièces
	UStaticMesh* Face = Happy > 0.f && FaceHappy ? FaceHappy : FaceCalm;
	UStaticMeshComponent* V = Body->Piece(TEXT("visage"));
	if (V && Face && V->GetStaticMesh() != Face) V->SetStaticMesh(Face);
}

void AArcShop::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Age += DeltaSeconds;
	Happy = FMath::Max(0.f, Happy - DeltaSeconds);
	for (float& P : Pop) P = FMath::Max(0.f, P - DeltaSeconds * 2.5f);
	TryBlock();
	if (HasAuthority() && !bFreed && Age > 1.5f) // le butin du boss a fini de rebondir
	{
		bFreed = true;
		FreePickups();
	}
	if (GetNetMode() == NM_DedicatedServer) return;
	AnimateMerchant(DeltaSeconds);
	for (int32 i = 0; i < Stands.Num(); ++i) Stands[i]->SetRelativeScale3D(FVector(ShopSpring(Age - 0.2f - 0.12f * i)));
	if (Light) Light->SetIntensity(FMath::Min(1.f, Age) * (70.f + 5.f * FMath::Sin(Age * 7.f) + 3.f * FMath::Sin(Age * 13.f)));
}
