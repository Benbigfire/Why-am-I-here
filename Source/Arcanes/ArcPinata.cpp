#include "ArcPinata.h"
#include "ArcClay.h"
#include "ArcFx.h"
#include "ArcHero.h"
#include "ArcPerks.h"
#include "ArcPlayerState.h"
#include "ArcRules.h"
#include "ArcSound.h"
#include "ArcZone.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"

AArcPinata::AArcPinata()
{
	Team = EArcTeam::Heroes; // les monstres visent ce camp
	bHovering = true;        // pendue en l'air : ni l'eau, ni le feu au sol
	bControlImmune = true;
	BaseSpeed = 0.f;         // ancrée : aucun coup ne la fait reculer
	AutoPossessAI = EAutoPossessAI::Disabled;
	GetCapsuleComponent()->InitCapsuleSize(48.f, 90.f);
	Visual->SetRelativeLocation(FVector(0, 0, -90.f));
	GetCharacterMovement()->GravityScale = 0.f;
	GetCharacterMovement()->DefaultLandMovementMode = MOVE_Flying;
}

void AArcPinata::Hang(AArcHero& H, const FArcAbility& A, const FVector& At)
{
	UWorld* W = H.GetWorld();
	const FVector Side = FVector::CrossProduct((At - H.GetActorLocation()).GetSafeNormal2D(), FVector::UpVector);
	const int32 N = FMath::Max(1, A.Count);
	for (int32 i = 0; i < N; ++i)
	{
		const FVector P = ArcRules::GroundPoint(W, At + Side * (i - (N - 1) * 0.5f) * 420.f + FVector(0, 0, 100.f)) + FVector(0, 0, 92.f);
		AArcPinata* Pi = W->SpawnActorDeferred<AArcPinata>(AArcPinata::StaticClass(), FTransform(P), &H, nullptr, ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
		if (!Pi) continue;
		Pi->Ability = A;
		Pi->Musician = &H;
		Pi->Left = A.ZoneDuration;
		Pi->Health = Pi->MaxHealth = FMath::RoundToFloat(110.f * H.GetDamageScale());
		Pi->FinishSpawning(FTransform(P));
	}
}

void AArcPinata::BeginPlay()
{
	Super::BeginPlay();
	GetCharacterMovement()->SetMovementMode(MOVE_Flying);
	if (GetNetMode() == NM_DedicatedServer) return;
	Body = ArcClay::Add(this, Visual, TEXT("pinata"), FVector(0, 0, 95.f), FRotator::ZeroRotator, FVector(1.35f), FLinearColor::White, 0.25f);
	Body->SetCastShadow(true);
	ArcSound::Play(this, EArcSfx::Summon, GetActorLocation(), 0.4f, 1.4f);
}

void AArcPinata::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Age += DeltaSeconds;
	if (Body)
	{
		// elle tombe du plafond, se balance, et s'affole à chaque coup reçu
		const float T = ArcClay::Step(Age);
		const float Drop = FMath::Square(FMath::Max(0.f, 1.f - T / 0.25f)) * 500.f;
		const float Hurt = FMath::Max(0.f, 1.f - float(GetWorld()->GetTimeSeconds() - LastHurtLocal) / 0.5f);
		Body->SetRelativeLocation(FVector(0, 0, 95.f + Drop + 8.f * FMath::Sin(T * 5.f)));
		Body->SetRelativeRotation(FRotator((10.f + 22.f * Hurt) * FMath::Sin(T * (4.f + 14.f * Hurt)), 90.f + 25.f * FMath::Sin(T * 2.2f), (8.f + 18.f * Hurt) * FMath::Cos(T * 3.1f)));
	}
	if (!HasAuthority() || IsDead()) return;
	Left -= DeltaSeconds;
	if (Left <= 0.f) Kill(nullptr);
}

void AArcPinata::OnDied(AArcCharacterBase* Killer)
{
	const FVector At = GetActorLocation(), Ground = At - FVector(0, 0, 90.f);
	const bool bFire = Ability.Element == EArcElement::Fire;
	MulticastBurst(Ability.Radius, bFire);
	if (AArcHero* H = Musician.Get())
	{
		const ArcPerks::FScope Scope(&Ability);
		for (AArcCharacterBase* C : ArcRules::CharactersIn(GetWorld(), At, Ability.Radius, 260.f))
		{
			if (C == this) continue;
			if (!H->IsEnemyOf(C))
			{
				AArcPlayerState::CreditHeal(H, C, C->Heal(Ability.Heal * 0.01f * C->GetMaxHealth()));
				continue;
			}
			FArcHit Hit;
			Hit.Damage = Ability.Damage * H->GetDamageScale();
			Hit.Element = Ability.Element;
			Hit.From = At;
			Hit.Push = Ability.Push;
			C->ReceiveHit(Hit, H);
		}
		if (Ability.bLeaveZone)
		{
			FArcZoneSpec Z;
			Z.Kind = Ability.LeaveKind; Z.Radius = Ability.LeaveRadius; Z.Duration = Ability.LeaveDuration; Z.Dps = Ability.LeaveDps * H->GetDamageScale();
			Z.Element = Ability.Element;
			ArcRules::SpawnZone(GetWorld(), Ground, Z, H);
		}
	}
	SetActorEnableCollision(false);
	SetLifeSpan(1.f); // le temps que l'éclatement arrive chez les autres joueurs
}

void AArcPinata::MulticastBurst_Implementation(float Radius, bool bFire)
{
	if (Body) Body->SetVisibility(false);
	Candies(GetWorld(), GetActorLocation(), Radius, bFire);
	ArcSound::Play(this, EArcSfx::Boom, GetActorLocation(), 0.55f, 1.3f);
	ArcSound::Play(this, EArcSfx::Chest, GetActorLocation(), 0.4f, 1.3f);
}

void AArcPinata::Candies(UWorld* W, const FVector& At, float Radius, bool bFire)
{
	if (bFire) AArcFx::Burst(W, At, Radius * 0.6f, Arc::ElementColor(EArcElement::Fire));
	AArcFx* F = AArcFx::Spawn(W, At, 1.1f);
	if (!F) return;
	const FLinearColor Colors[] = { FLinearColor(0.95f, 0.12f, 0.3f), FLinearColor(1.f, 0.72f, 0.1f), FLinearColor(0.08f, 0.7f, 0.6f), FLinearColor(0.4f, 0.75f, 0.12f), FLinearColor(0.95f, 0.4f, 0.75f) };
	const int32 N = FMath::Clamp(int32(Radius / 18.f), 18, 34);
	for (int32 i = 0; i < N; ++i)
	{
		const FVector Out = FRotator(0.f, 137.5f * i, 0.f).Vector();
		const float Far = Radius * FMath::Sqrt((i + 0.5f) / N);
		FArcFxPart& P = F->Add(TEXT("bonbon"), FVector(0, 0, 20.f), FVector(FMath::FRandRange(0.4f, 0.6f)), Colors[i % UE_ARRAY_COUNT(Colors)], 0.4f, 1.1f);
		// un arc de 0,7 s, puis le bonbon reste posé et rapetisse
		P.Velocity = Out * Far * 1.35f + FVector(0, 0, FMath::FRandRange(380.f, 520.f));
		P.Drag = 0.9f;
		P.Gravity = 1500.f;
		P.FloorZ = -80.f;
		P.Rot = FRotator(FMath::FRandRange(-60.f, 60.f), 137.5f * i, 0.f);
		P.Spin = FRotator(FMath::FRandRange(-500.f, 500.f), 0.f, FMath::FRandRange(-300.f, 300.f));
		P.From = 0.5f;
		P.Grow = 0.6f;
	}
	F->AddLight(FLinearColor(1.f, 0.75f, 0.35f), Radius * 1.5f, 40.f, FVector(0, 0, 60.f));
}
