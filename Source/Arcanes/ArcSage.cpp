#include "ArcSage.h"
#include "ArcArena.h"
#include "ArcForge.h"
#include "ArcFx.h"
#include "ArcGameMode.h"
#include "ArcGameState.h"
#include "ArcHero.h"
#include "ArcMapCore.h"
#include "ArcModel.h"
#include "ArcOuest.h"
#include "ArcOuestCore.h"
#include "ArcParole.h"
#include "ArcPlayerController.h"
#include "ArcQuetes.h"
#include "ArcSave.h"
#include "ArcSound.h"
#include "ArcTelephone.h"
#include "ArcTypes.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StreamableManager.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
	const FLinearColor SageGold(1.f, 0.82f, 0.4f);
	const TCHAR* const SageModel = TEXT("sage_plant");
	constexpr double SageRest = 20.0; // secondes entre deux siestes

	FString SageText(const char* S) { return FString(UTF8_TO_TCHAR(S)); }
	FString SageText(const std::string& S) { return FString(UTF8_TO_TCHAR(S.c_str())); }
	void SageFeed(const UObject* Context, const FString& Line)
	{
		if (AArcGameState* G = Context->GetWorld()->GetGameState<AArcGameState>()) G->MulticastFeed(Line, SageGold);
	}
}

// ------------------------------------------------------------------------------------------------
// Un socle
// ------------------------------------------------------------------------------------------------

AArcSocle::AArcSocle()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Racine"));
	Turning = CreateDefaultSubobject<USceneComponent>(TEXT("Tourne"));
	Turning->SetupAttachment(RootComponent);
}

AArcSocle* AArcSocle::Spawn(UWorld* W, const TCHAR* InModel, const FVector& Ground, float Yaw)
{
	if (!W) return nullptr;
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AArcSocle* A = W->SpawnActor<AArcSocle>(StaticClass(), FTransform(FRotator(0.f, Yaw, 0.f), Ground), P);
	if (!A) return nullptr;
	A->Model = InModel;
	A->Body = UArcModel::Build(A, A->RootComponent, InModel);
	if (A->Body) Arc::SetColor(A->Body->BodyMID, FLinearColor::White, 0.f);
	return A;
}

void AArcSocle::Show(const ArcTable::FWeapon& W)
{
	if (Shown || W.Ps.empty()) return;
	const ArcTable::FMesh Skin = ArcTable::Finish(W, 0.085);
	Shown = UArcForge::BuildMesh(this, Skin);
	if (!Shown) return;
	// pas plus d'un mètre, et son point le plus bas juste au-dessus du creux
	const FBox Box = Shown->GetBoundingBox();
	const float Scale = float(100.0 / FMath::Max(100.0, Box.GetSize().GetMax()));
	UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(this);
	M->SetStaticMesh(Shown);
	M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	M->SetGenerateOverlapEvents(false);
	M->SetCanEverAffectNavigation(false);
	M->SetupAttachment(Turning);
	M->SetRelativeScale3D(FVector(Scale));
	M->SetRelativeLocation(FVector(0.0, 0.0, 122.0 - Box.Min.Z * Scale));
	M->SetMaterial(0, UMaterialInstanceDynamic::Create(UArcModel::Clay(), M));
	M->RegisterComponent();
}

void AArcSocle::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Age += DeltaSeconds;
	Turning->SetRelativeLocation(FVector(0.f, 0.f, 5.f * FMath::Sin(Age * 1.8f)));
	Turning->SetRelativeRotation(FRotator(0.f, Age * 28.f, 0.f));
}

// ------------------------------------------------------------------------------------------------
// La quête
// ------------------------------------------------------------------------------------------------

UArcSage* UArcSage::Get(const UObject* Context)
{
	const UWorld* W = Context ? Context->GetWorld() : nullptr;
	return W ? W->GetSubsystem<UArcSage>() : nullptr;
}

TStatId UArcSage::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UArcSage, STATGROUP_Tickables);
}

const ArcMap::FSage* UArcSage::Plan() const
{
	const UWorld* W = GetWorld();
	const AArcGameMode* GM = W ? W->GetAuthGameMode<AArcGameMode>() : nullptr;
	if (!GM || !GM->IsSolo() || !AArcArena::IsOuest() || AArcArena::Plan().Sages.empty()) return nullptr;
	return &AArcArena::Plan().Sages[0];
}

bool UArcSage::Has(const std::string& Signal) const
{
	const UArcQuetes* Q = UArcQuetes::Get(this);
	return Q && Q->HasSignal(FName(*SageText(Signal)));
}

void UArcSage::Tell(const std::string& Signal)
{
	if (UArcQuetes* Q = UArcQuetes::Get(this)) Q->Signal(FName(*SageText(Signal)));
}

FVector UArcSage::Inside(const ArcSageQuete::FIn& P) const
{
	const ArcMap::FSage* S = Plan();
	if (!S) return FVector::ZeroVector;
	const ArcMap::FHouse& H = AArcArena::Plan().Houses[size_t(S->House)];
	const ArcMap::FPt A = ArcOuest::At(H, P.U, P.D);
	return FVector(A.X, A.Y, H.Z);
}

void UArcSage::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	NextLook -= DeltaTime;
	if (NextLook > 0.f) return;
	NextLook = 0.1f;
	const ArcMap::FSage* S = Plan();
	if (!S)
	{
		if (bPosed) Leave();
		return;
	}
	const AArcPlayerController* PC = Cast<AArcPlayerController>(GetWorld()->GetFirstPlayerController());
	AArcHero* H = PC ? PC->GetHero() : nullptr;
	if (!H || H->IsDead() || H->NeedsClassChoice()) return;
	const auto Knows = [this](const std::string& N) { return Has(N); };
	const FVector At = H->GetActorLocation();
	UArcOuest* West = UArcOuest::Get(GetWorld());

	// ----- La bouche. Le passage n'est pas dans la sauvegarde : c'est le signal qui le rouvre à chaque arrivée -----
	const bool bOpen = Has(ArcSageQuete::Open);
	const ArcMap::FHouse& Head = AArcArena::Plan().Houses[size_t(S->House)];
	if (bOpen && Head.Passage >= 0 && !AArcArena::Plan().Passages[size_t(Head.Passage)].bOpen) AArcArena::OpenPassage(GetWorld(), Head.Passage);
	if (West) West->SetFront(S->House, bOpen ? TEXT("sage_visage_ouvert") : TEXT("sage_visage"));

	Pose(AArcArena::Surface(At)); // d'une cave, ce qui est en ville reste posé
	PoseSage(*H);

	// ----- Une moitié sous ses pieds -----
	for (int32 p = 0; p < ArcSageQuete::Parts; ++p) for (int32 k = 0; k < 2; ++k)
	{
		if (!Halves[p][k].IsValid() || FVector::Dist2D(Halves[p][k]->GetActorLocation(), At) > ArcSageQuete::PickAt) continue;
		AArcFx::Ring(GetWorld(), Halves[p][k]->GetActorLocation() + FVector(0, 0, 6), 160.f, SageGold, 0.5f);
		Halves[p][k]->Destroy();
		Halves[p][k].Reset();
		Tell(ArcSageQuete::HalfOf(p, k));
		SageFeed(this, TEXT("Trouvé : ") + SageText(ArcSageQuete::Part[p].Half));
		if (ArcSageQuete::CanGlue(p, Knows)) SageFeed(this, TEXT("Les deux moitiés vont ensemble. Ouvre ton tapis."));
	}

	// ----- Il entre pour la première fois -----
	if (bOpen && West && West->IsInside(S->House) && !Has(ArcSageQuete::Entered))
	{
		Tell(ArcSageQuete::Entered);
		if (UArcTelephone* Phone = UArcTelephone::Get(this)) Phone->Give();
	}
}

void UArcSage::Pose(const FVector& At)
{
	const ArcMap::FSage& S = *Plan();
	if (!bPosed)
	{
		bPosed = true;
		for (const TCHAR* N : { SageModel, TEXT("sage_visage_ouvert"), TEXT("sage_socle") }) Models.Add(UArcModel::Preload(N));
		for (const ArcSageQuete::FPart& P : ArcSageQuete::Part)
		{
			const FString Id = SageText(P.Id);
			for (const FString& N : { TEXT("sage_socle_") + Id, TEXT("sage_socle_") + Id + TEXT("_plein"), TEXT("sage_") + Id + TEXT("_1"), TEXT("sage_") + Id + TEXT("_2") }) Models.Add(UArcModel::Preload(*N));
		}
	}

	for (int32 k = 0; k < 4; ++k)
	{
		const bool bLast = k == ArcSageQuete::Parts;
		FVector Spot = bLast ? Inside(ArcSageQuete::LastStand) : FVector(S.Stands[k].X, S.Stands[k].Y, 0.0);
		if (!bLast) Spot.Z = AArcArena::FloorHeight(Spot);
		const FString Want = bLast ? FString(TEXT("sage_socle")) : TEXT("sage_socle_") + SageText(ArcSageQuete::Part[k].Id) + (Has(ArcSageQuete::PlacedOf(k)) ? TEXT("_plein") : TEXT(""));
		const double Far = FVector::Dist2D(Spot, At);
		if (Stands[k].IsValid() && (Far > ArcOuest::DropAt || Stands[k]->Model != FName(*Want))) { Stands[k]->Destroy(); Stands[k].Reset(); }
		if (!Stands[k].IsValid() && Far < ArcOuest::LoadAt) Stands[k] = AArcSocle::Spawn(GetWorld(), *Want, Spot, 180.f);
		if (!bLast || !Stands[k].IsValid()) continue;
		const UArcOuest* West = UArcOuest::Get(GetWorld());
		Stands[k]->SetActorHiddenInGame(!West || !West->IsInside(S.House)); // l'intérieur ne se voit que de dedans
		if (Has(ArcSageQuete::Given)) Stands[k]->Show(Gift);
	}

	for (int32 p = 0; p < ArcSageQuete::Parts; ++p) for (int32 k = 0; k < 2; ++k)
	{
		FVector Spot(S.Halves[p][k].X, S.Halves[p][k].Y, 0.0);
		const double Far = FVector::Dist2D(Spot, At);
		const bool bFound = Has(ArcSageQuete::HalfOf(p, k));
		if (Halves[p][k].IsValid() && (bFound || Far > ArcOuest::DropAt)) { Halves[p][k]->Destroy(); Halves[p][k].Reset(); }
		if (Halves[p][k].IsValid() || bFound || Far > ArcOuest::LoadAt) continue;
		Spot.Z = AArcArena::FloorHeight(Spot);
		const std::string Model = ArcSageQuete::HalfOf(p, k);
		Halves[p][k] = AArcQueteObjet::Spawn(GetWorld(), ArcQuete::FThing{ Model.c_str(), Model.c_str(), ArcSageQuete::Part[p].Half, 1.f }, Spot);
	}
}

/** Il est à deux endroits de la carte, mais jamais aux deux à la fois sous nos yeux. */
void UArcSage::PoseSage(const AArcHero& H)
{
	const ArcMap::FSage& S = *Plan();
	const FVector At = AArcArena::Surface(H.GetActorLocation());
	const AArcGameMode* GM = GetWorld()->GetAuthGameMode<AArcGameMode>();
	const UArcQuetes* Quests = UArcQuetes::Get(this);
	const ArcQuete::FQuest* Quest = Quests ? Quests->GetBook().Find(ArcSageQuete::AtHome) : nullptr;
	const bool bMet = GM->HasHeard(FName(ArcSageQuete::Met)) || Has(ArcSageQuete::Open) || (Quest && (Quests->GetBoard().IsActive(*Quest) || Quests->GetBoard().IsDone(Quest->Id)));

	FVector Spot(S.Meet.X, S.Meet.Y, 0.0);
	double Far = FVector::Dist2D(Spot, At);
	if (Desert.IsValid() && (Far > ArcOuest::DropAt || (bMet && Far > ArcSageQuete::GoneAt))) { Desert->Destroy(); Desert.Reset(); }
	if (!Desert.IsValid() && !bMet && Far < ArcOuest::LoadAt)
	{
		Spot.Z = AArcArena::FloorHeight(Spot);
		Desert = AArcHabitant::Spawn(GetWorld(), FName(ArcSageQuete::InDesert), SageModel, Spot, 180.f);
	}

	const UArcOuest* West = UArcOuest::Get(GetWorld());
	const bool bWantIn = Has(ArcSageQuete::Open);
	Spot = bWantIn ? Inside(ArcSageQuete::Sits) : FVector(S.Home.X, S.Home.Y, 0.0);
	if (!bWantIn) Spot.Z = AArcArena::FloorHeight(Spot);
	Far = FVector::Dist2D(Spot, At);
	// la tête vient de s'ouvrir : il rentre chez lui quand on a le dos tourné, ou qu'on y est déjà
	const bool bMoves = Home.IsValid() && bHomeIn != bWantIn && (Far > 1500.0 || (West && West->IsInside(S.House)));
	if (Home.IsValid() && (Far > ArcOuest::DropAt || bMoves)) { Home->Destroy(); Home.Reset(); }
	if (!Home.IsValid() && Far < ArcOuest::LoadAt)
	{
		Home = AArcHabitant::Spawn(GetWorld(), FName(ArcSageQuete::AtHome), SageModel, Spot, bWantIn ? 150.f : 180.f);
		bHomeIn = bWantIn;
	}
}

void UArcSage::Leave()
{
	for (TWeakObjectPtr<AArcSocle>& A : Stands) { if (A.IsValid()) A->Destroy(); A.Reset(); }
	for (auto& Pair : Halves) for (TWeakObjectPtr<AArcQueteObjet>& A : Pair) { if (A.IsValid()) A->Destroy(); A.Reset(); }
	if (Desert.IsValid()) Desert->Destroy();
	if (Home.IsValid()) Home->Destroy();
	Desert.Reset();
	Home.Reset();
	Models.Reset();
	bPosed = false;
}

// ------------------------------------------------------------------------------------------------
// Le bouton
// ------------------------------------------------------------------------------------------------

UArcSage::ESpot UArcSage::SpotOf(const AArcHero& H, int32& Index) const
{
	const ArcMap::FSage* S = Plan();
	const AArcGameState* G = GetWorld()->GetGameState<AArcGameState>();
	if (!S || !G || H.IsDead() || G->Phase == EArcPhase::Fight) return ESpot::None;
	const FVector At = H.GetActorLocation();
	for (Index = 0; Index < ArcSageQuete::Parts; ++Index)
	{
		if (FVector::Dist2D(At, FVector(S->Stands[Index].X, S->Stands[Index].Y, 0.0)) < ArcSageQuete::PressAt) return ESpot::Stand;
	}
	const UArcOuest* West = UArcOuest::Get(GetWorld());
	if (!West || !West->IsInside(S->House)) return ESpot::None;
	if (FVector::Dist2D(At, Inside(ArcSageQuete::LastStand)) < ArcSageQuete::PressAt) return ESpot::Last;
	return FVector::Dist2D(At, Inside(ArcSageQuete::Bed)) < ArcSageQuete::BedAt ? ESpot::Bed : ESpot::None;
}

bool UArcSage::Prompt(const AArcHero& H, FVector& Where, FString& Verb, bool& bKey) const
{
	int32 K = 0;
	const ESpot Spot = SpotOf(H, K);
	bKey = true;
	if (Spot == ESpot::Stand)
	{
		const ArcSageQuete::FAct A = ArcSageQuete::At(K, [this](const std::string& N) { return Has(N); });
		if (A.Do == ArcSageQuete::EDo::Rien) return false;
		bKey = A.Do != ArcSageQuete::EDo::Manque;
		Verb = bKey ? TEXT("Poser ") + SageText(ArcSageQuete::Part[A.What].Name) : FString(TEXT("Assemble d'abord les deux moitiés sur ton tapis"));
		Where = Stands[K].IsValid() ? Stands[K]->GetActorLocation() : H.GetActorLocation();
	}
	else if (Spot == ESpot::Last)
	{
		if (Has(ArcSageQuete::Given)) return false;
		const UArcForge* Forge = H.GetForge();
		bKey = Forge && Forge->Num() > 0;
		Verb = bKey ? TEXT("Montrer : ") + Forge->Get(FMath::Max(0, Forge->InHand())).Name : FString(TEXT("Il attend quelque chose que tu as inventé"));
		Where = Inside(ArcSageQuete::LastStand);
	}
	else if (Spot == ESpot::Bed)
	{
		if (GetWorld()->GetTimeSeconds() - RestedAt < SageRest) return false;
		Verb = TEXT("Se reposer");
		Where = Inside(ArcSageQuete::Bed);
	}
	else return false;
	Where.Z += Spot == ESpot::Bed ? 130.f : 215.f;
	return true;
}

bool UArcSage::Press(AArcHero& H)
{
	FVector Where;
	FString Verb;
	bool bKey = false;
	if (!Prompt(H, Where, Verb, bKey) || !bKey) return false;
	int32 K = 0;
	const ESpot Spot = SpotOf(H, K);
	const auto Knows = [this](const std::string& N) { return Has(N); };
	AArcGameState* G = GetWorld()->GetGameState<AArcGameState>();
	if (Spot == ESpot::Bed)
	{
		RestedAt = GetWorld()->GetTimeSeconds();
		H.Heal(H.GetMaxHealth());
		SageFeed(this, TEXT("Une petite sieste. Tu as toute ta vie."));
		return true;
	}
	if (Spot == ESpot::Last)
	{
		const UArcForge* Forge = H.GetForge();
		Gift = Forge->Weapon(FMath::Max(0, Forge->InHand())); // une copie : il garde son arme
		Tell(ArcSageQuete::Given);
		G->MulticastBurst(Where, 110.f, SageGold);
		ArcSound::Play(this, EArcSfx::Gong, Where, 0.6f);
		return true;
	}
	const ArcSageQuete::FAct A = ArcSageQuete::At(K, Knows);
	if (A.Do == ArcSageQuete::EDo::Cracher)
	{
		G->MulticastBurst(Where - FVector(0, 0, 90.f), 60.f, FLinearColor(0.75f, 0.45f, 0.28f));
		ArcSound::Play(this, EArcSfx::Whoosh, Where, 0.6f, 0.7f);
		SageFeed(this, TEXT("Le socle le recrache. Il attend autre chose."));
		return true;
	}
	Tell(ArcSageQuete::PlacedOf(K));
	G->MulticastBurst(Where, 120.f, SageGold);
	ArcSound::Play(this, EArcSfx::Anvil, Where, 0.6f, 0.7f);
	SageFeed(this, SageText(ArcSageQuete::Part[K].Wakes));
	if (!ArcSageQuete::Wakes(Knows)) return true;
	Tell(ArcSageQuete::Open);
	G->MulticastAnnounce(TEXT("La tête de pierre ouvre la bouche"), TEXT("Quelque chose de lourd a bougé, de l'autre côté du ravin"), SageGold);
	ArcSound::Play2D(this, EArcSfx::Boom, 0.4f, 0.6f);
	return true;
}

// ------------------------------------------------------------------------------------------------
// Le tapis et la sauvegarde
// ------------------------------------------------------------------------------------------------

std::array<ArcTable::FTable::ERelic, 3> UArcSage::Relics() const
{
	using ERelic = ArcTable::FTable::ERelic;
	std::array<ERelic, 3> Out{};
	for (int32 p = 0; p < ArcSageQuete::Parts; ++p)
	{
		const bool bOne = Has(ArcSageQuete::HalfOf(p, 0)), bTwo = Has(ArcSageQuete::HalfOf(p, 1));
		Out[size_t(p)] = Has(ArcSageQuete::PlacedOf(p)) ? ERelic::None : Has(ArcSageQuete::GluedOf(p)) ? ERelic::Whole : bOne && bTwo ? ERelic::Both : bOne ? ERelic::First : bTwo ? ERelic::Second : ERelic::None;
	}
	return Out;
}

void UArcSage::Glued(const std::array<ArcTable::FTable::ERelic, 3>& Now)
{
	for (int32 p = 0; p < ArcSageQuete::Parts; ++p) if (Now[size_t(p)] == ArcTable::FTable::ERelic::Whole && !Has(ArcSageQuete::GluedOf(p))) Tell(ArcSageQuete::GluedOf(p));
}

void UArcSage::StoreTo(FArcSavedRun& Run) const
{
	Run.SageGift = Gift.Ps.empty() ? FArcForged() : UArcForge::Pack(Gift);
}

void UArcSage::Restore(const FArcSavedRun* From)
{
	Leave();
	RestedAt = -100.0;
	Gift = ArcTable::FWeapon();
	if (From && (From->SageGift.bFound || From->SageGift.Pieces.Num() > 0 || From->SageGift.Pull.Num() > 0 || !From->SageGift.Mold.IsNone()) && !UArcForge::Unpack(From->SageGift, Gift)) Gift = ArcTable::FWeapon();
}
