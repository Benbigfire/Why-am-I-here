#include "ArcPetard.h"
#include "ArcArena.h"
#include "ArcClay.h"
#include "ArcCoffreFort.h"
#include "ArcDynamiteCore.h"
#include "ArcFx.h"
#include "ArcGameState.h"
#include "ArcHero.h"
#include "ArcModel.h"
#include "ArcPerks.h"
#include "ArcRules.h"
#include "ArcSound.h"
#include "ArcTypes.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"

namespace ArcPetardTuning
{
	constexpr float Thick = 14.f;       // posée sur le sol, pas enfoncée dedans
	constexpr float Fuse = 0.7f;        // au sol, avant d'éclater
	constexpr float SmallFuse = 0.3f;
	constexpr float StickFuse = 0.8f;   // collée à un ennemi
	constexpr float RemoteWait = 10.f;  // au détonateur : sans signal, elle finit par sauter
	constexpr float SmallPower = 0.35f; // petits bâtons, par rapport au grand
	constexpr float SmallRadius = 0.6f;
	constexpr float SmallReach = 520.f;
}

AArcPetard::AArcPetard()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Racine"));
	Turn = CreateDefaultSubobject<USceneComponent>(TEXT("Tourne"));
	Turn->SetupAttachment(RootComponent);
}

void AArcPetard::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AArcPetard, Vol);
	DOREPLIFETIME(AArcPetard, Radius);
	DOREPLIFETIME(AArcPetard, Glow);
	DOREPLIFETIME(AArcPetard, bSmall);
	DOREPLIFETIME(AArcPetard, bRemote);
}

AArcPetard* AArcPetard::Throw(AArcHero& By, const FArcAbility& A, const FVector& From, const FVector& To, bool bInSmall)
{
	UWorld* W = By.GetWorld();
	const FTransform T(From);
	AArcPetard* D = W->SpawnActorDeferred<AArcPetard>(StaticClass(), T, &By, &By, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!D) return nullptr;
	D->Ability = A;
	D->Radius = A.Radius;
	D->Glow = A.Color;
	D->bSmall = bInSmall;
	D->bRemote = A.Perk.bRemote;
	const FVector On = AArcArena::Safe(FVector(To.X, To.Y, By.GetActorLocation().Z), 40.f); // elle ne tombe pas dans le vide
	D->Vol.From = From;
	D->Vol.To = ArcRules::GroundPoint(W, On) + FVector(0, 0, ArcPetardTuning::Thick);
	D->Vol.Start = Arc::Now(W);
	D->Vol.Time = ArcDyna::FlightTime(FVector::Dist2D(From, D->Vol.To));
	D->FinishSpawning(T);
	return D;
}

AArcPetard* AArcPetard::Waiting(const AArcHero& H)
{
	for (TActorIterator<AArcPetard> It(H.GetWorld()); It; ++It)
	{
		if (It->GetOwner() == &H && It->bRemote && !It->IsActorBeingDestroyed()) return *It;
	}
	return nullptr;
}

void AArcPetard::BlowAll(const AArcHero& H)
{
	TArray<AArcPetard*> Mine;
	for (TActorIterator<AArcPetard> It(H.GetWorld()); It; ++It) if (It->GetOwner() == &H && It->bRemote) Mine.Add(*It);
	for (AArcPetard* P : Mine) P->Explode();
}

bool AArcPetard::IsFlying() const
{
	return !Vol.Stuck && !bHeld && Arc::Now(this) < Vol.Start + Vol.Time;
}

FVector AArcPetard::Where() const
{
	if (Vol.Stuck) return Vol.Stuck->GetActorLocation() + Vol.To;
	if (bHeld) return LastAt; // son porteur a disparu
	const float K = FMath::Clamp(float(Arc::Now(this) - Vol.Start) / FMath::Max(0.05f, Vol.Time), 0.f, 1.f);
	return FMath::Lerp(Vol.From, Vol.To, K) + FVector(0, 0, ArcDyna::Lob(K, ArcDyna::FlightTop(FVector::Dist2D(Vol.From, Vol.To))));
}

bool AArcPetard::HasPrey(const AArcHero& H) const
{
	for (const AArcCharacterBase* C : ArcRules::CharactersIn(GetWorld(), Where(), Radius * 0.7f))
	{
		if (H.IsEnemyOf(C) && !C->IsDead()) return true;
	}
	return false;
}

void AArcPetard::BeginPlay()
{
	Super::BeginPlay();
	if (GetNetMode() == NM_DedicatedServer) return;
	SetActorLocation(Where());
	const float Big = bSmall ? 0.95f : 1.7f;
	UStaticMesh* Mesh = UArcModel::Mesh(TEXT("bandit_dynamite"), TEXT("arme"));
	UMaterialInterface* Clay = UArcModel::Clay();
	if (Mesh && Clay)
	{
		Stick = NewObject<UStaticMeshComponent>(this);
		Stick->SetStaticMesh(Mesh);
		Stick->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Stick->SetupAttachment(Turn);
		Stick->SetRelativeScale3D(FVector(Big));
		Stick->SetRelativeLocation(-Mesh->GetBoundingBox().GetCenter() * Big); // elle tourne autour de son milieu
		Paint = UMaterialInstanceDynamic::Create(Clay, this);
		Stick->SetMaterial(0, Paint);
		Stick->RegisterComponent();
	}
	else Arc::AddPart(this, Turn, TEXT("Cylinder"), FVector::ZeroVector, FVector(0.16f, 0.16f, 0.5f) * Big * 0.6f, FRotator::ZeroRotator, Glow, 1.f);
	const float Tip = Mesh ? float(Mesh->GetBoundingBox().GetExtent().GetMax()) * Big : 34.f;
	Spark = ArcClay::Add(this, Turn, TEXT("etoile"), FVector(0, 0, Tip), FRotator::ZeroRotator, FVector(0.3f), FLinearColor(1.f, 0.75f, 0.2f), 4.f);
	if (!bSmall) ArcSound::Cue(this, TEXT("meche"), GetActorLocation(), 0.7f);
}

void AArcPetard::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Age += DeltaSeconds;
	const bool bFly = IsFlying();
	const FVector Here = Where();
	if (Vol.Stuck) { bHeld = true; LastAt = Here; }
	SetActorLocation(Here);
	const double Now = Arc::Now(this);

	if (GetNetMode() != NM_DedicatedServer)
	{
		// en l'air elle culbute ; posée elle clignote, de plus en plus vite ; au détonateur, un battement tranquille
		const float Left = Vol.Boom > 0.0 ? float(Vol.Boom - Now) : 1.f;
		const float B = bFly ? 0.f : bRemote && Left > 1.f ? 0.5f + 0.5f * FMath::Sin(Age * 5.f) : ArcDyna::Blink(Left);
		Turn->SetRelativeRotation(bFly ? FRotator(Age * 760.f, Age * 210.f, 0.f) : FRotator(0.f, 25.f, 62.f));
		Turn->SetRelativeScale3D(FVector(1.f + 0.2f * B));
		if (Paint) Arc::SetColor(Paint, FMath::Lerp(FLinearColor::White, Glow, 0.25f + 0.75f * B), 0.15f + 1.2f * B);
		if (Spark)
		{
			Spark->SetRelativeRotation(FRotator(Age * 500.f, Age * 330.f, 0.f));
			Spark->SetRelativeScale3D(FVector((bSmall ? 0.6f : 1.f) * (0.24f + 0.1f * FMath::Sin(Age * 47.f) + 0.06f * FMath::Sin(Age * 83.f))));
		}
	}

	if (!HasAuthority()) return;
	const AArcHero* By = Cast<AArcHero>(GetOwner());
	if (!By) { Destroy(); return; }
	if (bHeld && (!Vol.Stuck || Vol.Stuck->IsDead() || Vol.Stuck->IsActorBeingDestroyed()))
	{
		Explode(); // son porteur est tombé
		return;
	}
	if (!bFly)
	{
		if (Vol.Boom <= 0.0) Rest(bRemote ? ArcPetardTuning::RemoteWait : bSmall ? ArcPetardTuning::SmallFuse : ArcPetardTuning::Fuse);
		else if (Now >= Vol.Boom) Explode();
		return;
	}
	if (bSmall || Vol.Boom > 0.0 || Now < Vol.Start + 0.08) return; // les petits bâtons retombent toujours
	for (AArcCharacterBase* C : ArcRules::CharactersIn(GetWorld(), Here, 80.f, 130.f))
	{
		if (!By->IsEnemyOf(C) || C->IsDead()) continue;
		if (Ability.Perk.bStick)
		{
			const FVector Off = Here - C->GetActorLocation();
			Vol.To = Off.GetClampedToMaxSize(C->GetSimpleCollisionRadius() + 10.f);
			Vol.Stuck = C;
			Rest(bRemote ? ArcPetardTuning::RemoteWait : ArcPetardTuning::StickFuse);
		}
		else if (bRemote)
		{
			// au détonateur, elle rebondit sur lui et tombe à ses pieds
			Vol.From = Here;
			Vol.To = ArcRules::GroundPoint(GetWorld(), Here) + FVector(0, 0, ArcPetardTuning::Thick);
			Vol.Start = Now;
			Vol.Time = 0.2f;
			Rest(ArcPetardTuning::RemoteWait);
		}
		else Explode();
		return;
	}
}

void AArcPetard::Rest(double Fuse)
{
	Vol.Boom = Arc::Now(this) + Fuse;
	ForceNetUpdate();
}

void AArcPetard::Explode()
{
	AArcHero* By = Cast<AArcHero>(GetOwner());
	if (!HasAuthority() || !By || IsActorBeingDestroyed()) return;
	UWorld* W = GetWorld();
	const FVector At = Where();
	const FArcAbility A = Ability;
	Destroy(); // d'abord : une explosion peut en déclencher d'autres
	const ArcPerks::FScope Scope(&A);
	if (A.bLeaveZone)
	{
		FArcZoneSpec Z;
		Z.Kind = A.LeaveKind; Z.Radius = A.LeaveRadius; Z.Duration = A.LeaveDuration; Z.Dps = A.LeaveDps; Z.Element = A.Element;
		ArcRules::SpawnZone(W, ArcRules::GroundPoint(W, At), Z, By);
	}
	ArcRules::Explode(W, At, A.Radius, A.Damage * By->GetDamageScale(), A.Element, By, A.Stun);
	if (AArcGameState* G = ArcRules::GS(By)) G->MulticastBurst(At + FVector(0, 0, 40), A.Radius * 0.7f, Arc::ElementColor(EArcElement::Fire));
	for (TActorIterator<AArcCoffreFort> It(W); It; ++It)
	{
		if (!It->IsOpen() && FVector::Dist2D(At, It->GetActorLocation()) < A.Radius + ArcDyna::SafeGrip && FMath::Abs(At.Z - It->GetActorLocation().Z) < 260.f) It->Blast();
	}
	if (A.Perk.Split <= 0) return;

	// les petits bâtons : d'abord vers les ennemis proches, les autres en rond
	FArcAbility Bit = A;
	Bit.Damage *= ArcPetardTuning::SmallPower;
	Bit.Radius *= ArcPetardTuning::SmallRadius;
	Bit.Stun = 0.f;
	Bit.bLeaveZone = false;
	Bit.Perk = FArcPerk();
	TArray<FVector> Goals;
	for (const AArcCharacterBase* C : ArcRules::CharactersIn(W, At, ArcPetardTuning::SmallReach))
	{
		if (Goals.Num() < A.Perk.Split && By->IsEnemyOf(C) && !C->IsDead()) Goals.Add(C->GetActorLocation() + FVector(FMath::FRandRange(-50.f, 50.f), FMath::FRandRange(-50.f, 50.f), 0.f));
	}
	const float Turned = FMath::FRandRange(0.f, 360.f);
	for (int32 i = Goals.Num(); i < A.Perk.Split; ++i)
	{
		Goals.Add(At + FRotator(0.f, Turned + 360.f * i / A.Perk.Split, 0.f).Vector() * FMath::FRandRange(220.f, 380.f));
	}
	for (const FVector& Goal : Goals) Throw(*By, Bit, At + FVector(0, 0, 30.f), Goal, true);
}
