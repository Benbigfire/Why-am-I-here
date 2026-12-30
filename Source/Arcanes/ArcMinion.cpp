#include "ArcMinion.h"
#include "ArcArena.h"
#include "ArcGameState.h"
#include "ArcHero.h"
#include "ArcModel.h"
#include "ArcMonsterAnim.h"
#include "ArcPackCore.h"
#include "ArcRules.h"
#include "ArcVoie.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Net/UnrealNetwork.h"

namespace ArcMinionTuning
{
	const FLinearColor Soul(0.2f, 1.f, 0.42f);
	constexpr float BreathReach = 720.f, BreathDeg = 75.f; // souffle de Vorgath zombie
	constexpr float WhipRadius = 420.f;                    // éclaboussure de la Matriarche
	constexpr float StompRadius = 330.f;                   // Micacaël
	constexpr float DancerVsBoss = 0.45f;                  // part des coups d'un boss qu'un danseur mort encaisse
	constexpr float DancerBurst = 0.1f;                    // et tant qu'un boss est debout, part de sa vie qu'il peut perdre d'un coup
	constexpr float DancerLoss = 0.07f;                    // puis par seconde, quoi qu'il reçoive : au moins 13 s debout
	constexpr float FarFromMaster = 2300.f;                // au-delà, il ressort de terre à côté de lui
}

AArcMinion::AArcMinion()
{
	Team = EArcTeam::Heroes;
}

AArcMinion* AArcMinion::Raise(AArcHero& Hero, const FArcMinionSpec& S, const FVector& At)
{
	UWorld* W = Hero.GetWorld();
	const FArcMonsterDef& D = Def(S.Kind);
	const FVector Spot = AArcArena::Safe(At, D.Radius * S.Size + 5.f);
	const float Floor = ArcRules::FloorZ(W, FVector(Spot.X, Spot.Y, Hero.GetActorLocation().Z), 60.f);
	const FTransform T(FRotator(0, Hero.GetActorRotation().Yaw, 0), FVector(Spot.X, Spot.Y, Floor + D.HalfHeight * S.Size + 5.f));
	AArcMinion* M = W->SpawnActorDeferred<AArcMinion>(StaticClass(), T, &Hero, &Hero, ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
	if (!M) return nullptr;
	const FArcClassDef* C = Hero.GetClassDef();
	M->Kind = S.Kind;
	M->Spec = S;
	M->Look = S.Look;
	M->BodySize = S.Size;
	M->Master = &Hero;
	M->MasterSlot = Hero.PlayerSlot;
	M->SecondsLeft = S.Seconds;
	M->HealthMul = S.Life * Hero.GetMaxHealth() / FMath::Max(1.f, C ? C->Health : 180.f); // il grandit avec la vie de son maître
	M->DamageMul = S.Power * Hero.ShownDamageScale();
	M->Place = T.GetLocation();
	M->FinishSpawning(T);
	if (M->IsDancer())
	{
		M->bBones = true;      // que des os : le poison ne lui fait rien
		M->RiseLeft = 0.75f;   // le temps de sa vrille hors de terre (ArcMonsterAnimCore, Danseur)
	}
	if (AArcGameState* GS = ArcRules::GS(W)) GS->MulticastPillar(FVector(Spot.X, Spot.Y, Floor), 45.f * S.Size + 20.f, ArcMinionTuning::Soul);
	return M;
}

void AArcMinion::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AArcMinion, MasterSlot);
	DOREPLIFETIME(AArcMinion, Look);
	DOREPLIFETIME(AArcMinion, BodySize);
}

void AArcMinion::BeginPlay()
{
	Super::BeginPlay();
	AttackCd = FMath::FRandRange(0.f, 0.4f);
	// il arrête les ennemis, jamais les héros
	for (TActorIterator<AArcHero> It(GetWorld()); It; ++It)
	{
		GetCapsuleComponent()->IgnoreActorWhenMoving(*It, true);
		It->GetCapsuleComponent()->IgnoreActorWhenMoving(this, true);
	}
}

void AArcMinion::BuildBody()
{
	if (GetNetMode() == NM_DedicatedServer) return;
	if (BuildModel(*Look.ToString(), BodySize)) RegisterTint(Model->WeaponMID, FLinearColor::White, 0.f);
	else Super::BuildBody(); // zombie pas encore importé : le corps ordinaire
	const float R = Def(Kind).Radius * BodySize / 45.f;
	UStaticMeshComponent* Ring = Arc::AddPart(this, GetCapsuleComponent(), TEXT("Cylinder"), FVector(0, 0, 4.f - Def(Kind).HalfHeight * BodySize), FVector(R, R, 0.02f), FRotator::ZeroRotator, AArcHero::SlotColor(MasterSlot), 2.f);
	Ring->SetCastShadow(false);
}

void AArcMinion::SetOrder(AArcCharacterBase* NewTarget, const FVector& NewPlace, bool bHurry)
{
	if (WindupLeft <= 0.f) Target = NewTarget; // un coup armé va au bout
	Place = NewPlace;
	const float Far = Master.IsValid() ? FVector::Dist2D(GetActorLocation(), Master->GetActorLocation()) : 0.f;
	SpeedMul = !NewTarget && Far > 420.f ? 1.8f : bHurry ? 1.45f : 1.15f; // il traîne moins que l'original : il doit suivre un héros
}

float AArcMinion::ResistFrom(const AArcCharacterBase& Source) const
{
	if (!IsDancer()) return 1.f;
	const AArcMonster* M = Cast<AArcMonster>(&Source);
	return Source.bBoss || (M && M->Kind == EArcMonsterKind::Tentacule) ? ArcMinionTuning::DancerVsBoss : 1.f; // les bras de la pieuvre comptent comme elle
}

float AArcMinion::Endure(float Amount)
{
	if (Amount <= 0.f || !IsDancer()) return Amount;
	const AArcGameState* GS = ArcRules::GS(this);
	if (!GS || !GS->Boss || GS->Boss->IsDead()) return Amount;
	const double Now = GetWorld()->GetTimeSeconds();
	LossLeft = FMath::Min(ArcMinionTuning::DancerBurst, LossLeft + float(Now - LossAt) * ArcMinionTuning::DancerLoss);
	LossAt = Now;
	const float Taken = FMath::Min(Amount, LossLeft * MaxHealth);
	LossLeft -= Taken / MaxHealth;
	return Taken;
}

float AArcMinion::Reach() const
{
	switch (Kind)
	{
	case EArcMonsterKind::Dragon: return ArcMinionTuning::BreathReach * 0.85f;
	case EArcMonsterKind::Pieuvre: return ArcMinionTuning::WhipRadius * 0.9f;
	case EArcMonsterKind::Micacael: return 220.f;
	case EArcMonsterKind::Follet: case EArcMonsterKind::Mutant: return 850.f;
	case EArcMonsterKind::Squelette: return 1000.f;
	default: return Def(Kind).Range;
	}
}

float AArcMinion::SwingTime() const
{
	return Spec.Titan != EArcTitan::Aucun && !Spec.bLimb ? 0.7f : Def(Kind).Windup;
}

void AArcMinion::MoveTo(const FVector& To, float Dt)
{
	const FVector Here = GetActorLocation();
	NextWay -= Dt;
	if (NextWay <= 0.f)
	{
		NextWay = FMath::FRandRange(0.12f, 0.2f); // le chemin ne se recalcule pas à chaque image
		Way = AArcArena::Steer(Here, To, GetSimpleCollisionRadius());
	}
	const FVector D = (Way - Here).GetSafeNormal2D();
	AddMovementInput(D, 1.f);
	if (!Target.IsValid()) Face(Here + D * 100.f, Dt);
}

void AArcMinion::ThinkAI(float Dt)
{
	AArcHero* Hero = Master.Get();
	SecondsLeft -= Dt;
	if (SecondsLeft <= 0.f || !Hero || Hero->IsDead())
	{
		Kill(nullptr); // il retombe en poussière
		return;
	}
	if (RiseLeft > 0.f)
	{
		RiseLeft -= Dt;
		return;
	}
	const FArcMonsterDef& D = Def(Kind);
	AttackCd -= Dt;
	if (bHovering && D.Speed > 0.f && !IsAnchored() && GetCharacterMovement()->MovementMode == MOVE_Flying)
	{
		GetCharacterMovement()->Velocity.Z = FMath::Clamp((HoverZ() - GetActorLocation().Z) * 4.f, -400.f, 350.f);
	}
	if (!CanAct())
	{
		WindupLeft = 0.f;
		return;
	}

	const FVector Here = GetActorLocation();
	AArcCharacterBase* T = Target.Get();
	if (T && T->IsDead()) { Target = nullptr; T = nullptr; }

	if (WindupLeft > 0.f)
	{
		WindupLeft -= Dt;
		if (T) Face(T->GetActorLocation(), Dt, 5.f);
		if (WindupLeft <= 0.f)
		{
			PerformAttack();
			AttackCd = D.Cooldown;
		}
		return;
	}

	// une grille s'est refermée entre eux : il ressort de terre du bon côté, même avec un ennemi en vue
	const int32 Locked = AArcArena::Plan().Only;
	const bool bShutOut = Locked >= 0 && AArcArena::RoomAt(Hero->GetActorLocation()) == Locked && AArcArena::RoomAt(Here) != Locked;
	if (!T || bShutOut)
	{
		if (IsAnchored() && !bShutOut) return;
		const float Gap = FVector::Dist2D(Here, Place);
		Lost = Gap > 500.f && GetVelocity().Size2D() < 60.f ? Lost + Dt : 0.f;
		if (bShutOut || Gap > ArcMinionTuning::FarFromMaster || Lost > 3.f || !AArcArena::IsInside(Here))
		{
			Lost = 0.f;
			const FVector Out = AArcArena::Safe(Hero->GetActorLocation(), GetSimpleCollisionRadius() + 10.f);
			SetActorLocation(FVector(Out.X, Out.Y, Hero->GetFeetZ() + GetSimpleCollisionHalfHeight() + 5.f), false, nullptr, ETeleportType::TeleportPhysics);
			if (AArcGameState* GS = ArcRules::GS(this)) GS->MulticastPillar(ArcRules::GroundPoint(GetWorld(), Out), 45.f, ArcMinionTuning::Soul);
			return;
		}
		if (Gap > 90.f) MoveTo(Place, Dt);
		return;
	}

	const FVector At = T->GetActorLocation();
	const float Gap = FVector::Dist2D(Here, At) - T->GetSimpleCollisionRadius();
	const bool bSees = !D.bRanged || ArcPack::Clear(AArcArena::Plan(), AArcArena::Foot(Here), AArcArena::Foot(At));
	Face(At, Dt);
	if (Gap > Reach() * 0.85f || !bSees)
	{
		if (!IsAnchored()) MoveTo(At, Dt);
	}
	if (AttackCd > 0.f || Gap > Reach() || !bSees) return;

	WindupLeft = WindupTotal = SwingTime();
	LockedTarget = At;
	EArcMonsterAct Act = EArcMonsterAct::Attaque;
	if (Kind == EArcMonsterKind::Dragon) Act = EArcMonsterAct::DragonSouffleSol;
	else if (Kind == EArcMonsterKind::Pieuvre) Act = EArcMonsterAct::PieuvreInvoque;
	else if (Kind == EArcMonsterKind::Micacael) Act = EArcMonsterAct::MicaEcrase;
	else if (Kind == EArcMonsterKind::Tentacule) LockedTarget = Here + (At - Here).GetSafeNormal2D() * D.Range;
	Anim->ServerPlay(Act, WindupTotal);
}

void AArcMinion::Smash(const FVector& At, float Radius, float Damage, EArcElement El, float Stun)
{
	for (AArcCharacterBase* C : ArcRules::CharactersIn(GetWorld(), At, Radius, 300.f))
	{
		if (!IsEnemyOf(C)) continue;
		FArcHit H;
		H.Damage = Damage;
		H.Element = El;
		H.Stun = Stun;
		H.bHeavy = true;
		H.From = GetActorLocation();
		C->ReceiveHit(H, this);
	}
}

void AArcMinion::PerformAttack()
{
	UWorld* W = GetWorld();
	AArcGameState* GS = ArcRules::GS(this);
	const FArcMonsterDef& D = Def(Kind);
	const FVector Here = GetActorLocation(), Fwd = GetActorForwardVector();
	switch (Kind)
	{
	case EArcMonsterKind::Dragon:
	{
		const float CosHalf = FMath::Cos(FMath::DegreesToRadians(ArcMinionTuning::BreathDeg * 0.5f));
		for (AArcCharacterBase* C : ArcRules::CharactersIn(W, Here, ArcMinionTuning::BreathReach, 350.f))
		{
			if (!IsEnemyOf(C) || FVector::DotProduct((C->GetActorLocation() - Here).GetSafeNormal2D(), Fwd) < CosHalf) continue;
			FArcHit H;
			H.Damage = D.Damage;
			H.Element = EArcElement::Fire;
			H.From = Here;
			C->ReceiveHit(H, this);
		}
		if (GS) GS->MulticastCone(Here, Fwd, ArcMinionTuning::BreathReach, ArcMinionTuning::BreathDeg, Arc::ElementColor(EArcElement::Fire));
		return;
	}
	case EArcMonsterKind::Pieuvre:
		Smash(Here, ArcMinionTuning::WhipRadius, D.Damage, EArcElement::Water, 0.f);
		if (GS) GS->MulticastSplash(ArcRules::GroundPoint(W, Here), ArcMinionTuning::WhipRadius);
		return;
	case EArcMonsterKind::Micacael:
	{
		const FVector At = ArcRules::GroundPoint(W, Here + Fwd * 130.f);
		Smash(At, ArcMinionTuning::StompRadius, D.Damage * 1.6f, EArcElement::None, 0.4f);
		if (GS)
		{
			GS->MulticastBurst(At, ArcMinionTuning::StompRadius * 0.45f, D.Color);
		}
		return;
	}
	default:
		break;
	}

	// un ogre frappe un point du sol : celui de sa cible, sans dépasser l'allonge de sa massue
	if (D.AoE > 0.f) LockedTarget = Here + (LockedTarget - Here).GetSafeNormal2D() * FMath::Min(FVector::Dist2D(LockedTarget, Here), D.Range * 0.7f);
	Super::PerformAttack();
	if (Spec.Titan == EArcTitan::Forge)
	{
		FArcZoneSpec Z;
		Z.Kind = EArcZoneKind::Fire;
		Z.Element = EArcElement::Fire;
		Z.Radius = 260.f; Z.Duration = 4.f; Z.Dps = 14.f * DamageMul;
		ArcRules::SpawnZone(W, ArcRules::GroundPoint(W, LockedTarget), Z, this);
	}
	else if (Spec.Titan == EArcTitan::Conservateur)
	{
		for (AArcCharacterBase* C : ArcRules::CharactersIn(W, LockedTarget, D.AoE, 250.f)) if (IsEnemyOf(C)) C->AddStatus(EArcStatus::Stunned, 1.8f);
	}
}

void AArcMinion::OnDied(AArcCharacterBase*)
{
	SetLifeSpan(1.5f);
	if (AArcGameState* GS = ArcRules::GS(this)) GS->MulticastBurst(GetActorLocation(), 70.f + Def(Kind).Radius * BodySize, ArcMinionTuning::Soul * 0.6f);
	if (Master.IsValid()) Master->GetVoie()->ServantFell(*this);
}

float AArcMinion::OutgoingDamageMul(EArcElement El) const
{
	return Super::OutgoingDamageMul(El) * (Master.IsValid() ? Master->GetVoie()->PackPower() : 1.f); // La meute
}

void AArcMinion::OnDealtHit(AArcCharacterBase* Victim, const FArcHit& Hit, float Amount, bool bKilled)
{
	Super::OnDealtHit(Victim, Hit, Amount, bKilled);
	if (Master.IsValid()) Master->GetVoie()->ServantStruck();
}
