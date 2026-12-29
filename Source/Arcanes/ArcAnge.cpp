#include "ArcAnge.h"
#include "ArcClay.h"
#include "ArcGameState.h"
#include "ArcHero.h"
#include "ArcPerks.h"
#include "ArcPlayerState.h"
#include "ArcProjectile.h"
#include "ArcRules.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Net/UnrealNetwork.h"

AArcAnge::AArcAnge()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;
	SetReplicateMovement(false); // sa place se déduit de celle du héros
	Look = CreateDefaultSubobject<USceneComponent>(TEXT("Look"));
	RootComponent = Look;
}

void AArcAnge::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AArcAnge, Side);
	DOREPLIFETIME(AArcAnge, Color);
}

void AArcAnge::Call(AArcHero& H, const FArcAbility& A)
{
	UWorld* W = H.GetWorld();
	for (TActorIterator<AArcAnge> It(W); It; ++It)
	{
		if (It->GetOwner() == &H) It->Destroy();
	}
	const int32 N = FMath::Max(1, A.Count);
	for (int32 i = 0; i < N; ++i)
	{
		const FTransform T(H.GetActorLocation() + FVector(0, 0, 260.f));
		AArcAnge* Ange = W->SpawnActorDeferred<AArcAnge>(AArcAnge::StaticClass(), T, &H, &H, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if (!Ange) continue;
		Ange->Side = uint8(i % 2);
		Ange->Color = A.Color;
		Ange->Ability = A;
		Ange->Next = 0.5f + A.Perk.SpiritEvery * i / N; // chacun son tour
		Ange->FinishSpawning(T);
		Ange->SetLifeSpan(A.ZoneDuration);
	}
}

void AArcAnge::BeginPlay()
{
	Super::BeginPlay();
	if (GetNetMode() == NM_DedicatedServer) return;
	// une figurine de 75 cm, pour rester lisible à la distance de la caméra : robe, tête, auréole et deux ailes
	SetActorScale3D(FVector(1.7f));
	const FLinearColor Creme(0.95f, 0.9f, 0.78f), Peau(0.9f, 0.62f, 0.45f);
	ArcClay::Add(this, Look, TEXT("goutte"), FVector(0, 0, -8.f), FRotator::ZeroRotator, FVector(0.42f, 0.42f, 0.5f), Creme, 0.35f);
	ArcClay::Add(this, Look, TEXT("boule"), FVector(2.f, 0, 16.f), FRotator::ZeroRotator, FVector(0.2f), Peau, 0.15f);
	ArcClay::Add(this, Look, TEXT("jonc"), FVector(0, 0, 32.f), FRotator(12.f, 0, 0), FVector(0.13f, 0.13f, 0.5f), Color, 1.6f);
	for (const float S : { -1.f, 1.f })
	{
		UStaticMeshComponent* Wing = ArcClay::Add(this, Look, TEXT("lambeau"), FVector(-8.f, 14.f * S, 6.f), FRotator(0, 90.f * S, 0), FVector(0.42f), FLinearColor(1.f, 0.97f, 0.9f), 0.5f);
		if (Wing) Wings.Add(Wing);
	}
}

FVector AArcAnge::Place(const AArcHero& H) const
{
	const float T = ArcClay::Step(Age);
	const FVector Off(-45.f, Side ? -120.f : 120.f, 100.f + 9.f * FMath::Sin(T * 2.6f + 3.f * Side));
	return H.GetActorLocation() + FRotator(0, H.GetActorRotation().Yaw, 0).RotateVector(Off);
}

void AArcAnge::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Age += DeltaSeconds;
	AArcHero* H = Cast<AArcHero>(GetOwner());
	if (!H || H->IsDead())
	{
		if (HasAuthority()) Destroy();
		return;
	}
	const FVector To = Place(*H);
	const bool bFar = FVector::DistSquared(GetActorLocation(), To) > FMath::Square(900.f); // nouvel étage : il réapparaît à sa place
	SetActorLocation(bFar ? To : FMath::VInterpTo(GetActorLocation(), To, DeltaSeconds, 7.f));
	SetActorRotation(FMath::RInterpTo(GetActorRotation(), FRotator(0, H->GetActorRotation().Yaw, 0), DeltaSeconds, 6.f));
	const float Beat = 26.f * FMath::Sin(ArcClay::Step(Age) * 13.f);
	for (int32 i = 0; i < Wings.Num(); ++i)
	{
		if (Wings[i]) Wings[i]->SetRelativeRotation(FRotator(i ? Beat : -Beat, i ? 90.f : -90.f, 0));
	}

	if (!HasAuthority()) return;
	Next -= DeltaSeconds;
	if (Next <= 0.f) Next = Act(*H) ? FMath::Max(0.2f, Ability.Perk.SpiritEvery) : 0.2f;
}

bool AArcAnge::Act(AArcHero& H)
{
	UWorld* W = GetWorld();
	const FVector From = GetActorLocation();
	if (Ability.Heal > 0.f)
	{
		AArcCharacterBase* Hurt = nullptr;
		float Low = HurtBelow;
		for (AArcCharacterBase* C : ArcRules::CharactersIn(W, H.GetActorLocation(), Ability.Range, 400.f))
		{
			if (H.IsEnemyOf(C) || C->IsServant() || !C->IsWorthTargeting() || C->GetHealthPct() >= Low) continue;
			Low = C->GetHealthPct();
			Hurt = C;
		}
		if (Hurt)
		{
			AArcPlayerState::CreditHeal(&H, Hurt, Hurt->Heal(Ability.Heal));
			if (AArcGameState* GS = ArcRules::GS(this)) GS->MulticastPillar(Hurt->GetActorLocation() - FVector(0, 0, 90), 30.f, Color);
			return true;
		}
	}

	AArcCharacterBase* Best = nullptr;
	float Near = Ability.Range;
	const FCollisionQueryParams P(SCENE_QUERY_STAT(ArcAngeLos), false, this);
	const FCollisionObjectQueryParams O(ECC_WorldStatic);
	for (TActorIterator<AArcCharacterBase> It(W); It; ++It)
	{
		AArcCharacterBase* C = *It;
		if (C->IsDead() || !H.IsEnemyOf(C) || !C->IsWorthTargeting()) continue;
		const float D = FMath::Max(0.f, float(FVector::Dist2D(C->GetActorLocation(), H.GetActorLocation())) - C->GetSimpleCollisionRadius());
		if (D >= Near || (!C->bBoss && !C->IsOutboard() && W->LineTraceTestByObjectType(From, C->GetActorLocation(), O, P))) continue; // derrière un mur
		Near = D;
		Best = C;
	}
	if (!Best) return false;

	FArcAbility Shot = Ability;
	Shot.Form = EArcForm::Projectile;
	Shot.Perk = FArcPerk();
	Shot.Count = 1;
	Shot.Heal = 0.f;
	Shot.Speed = 1900.f;
	Shot.Size = 14.f;
	Shot.Life = 1.2f;
	AArcProjectile::Launch(W, Shot, From, (Best->GetActorLocation() - From).GetSafeNormal(), &H, H.GetDamageScale(), false, Best, 240.f);
	return true;
}
