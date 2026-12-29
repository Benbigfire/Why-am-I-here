#include "ArcGuard.h"
#include "ArcAbilities.h"
#include "ArcFx.h"
#include "ArcHero.h"
#include "ArcHeroAnim.h"
#include "ArcMonster.h"
#include "ArcProjectile.h"
#include "ArcSound.h"
#include "ArcStatusComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Net/UnrealNetwork.h"

UArcGuard::UArcGuard()
{
	PrimaryComponentTick.bCanEverTick = true;
	SetIsReplicatedByDefault(true);
}

void UArcGuard::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UArcGuard, bHeld);
}

UArcGuard* UArcGuard::Of(const AActor* Actor)
{
	const AArcHero* H = Cast<AArcHero>(Actor);
	return H ? H->GetGuard() : nullptr;
}

AArcHero* UArcGuard::Hero() const
{
	return Cast<AArcHero>(GetOwner());
}

bool UArcGuard::CanUse() const
{
	const AArcHero* H = Hero();
	const FArcClassDef* C = H && !H->NeedsClassChoice() ? H->GetClassDef() : nullptr;
	return C && C->Id == TEXT("guerrier");
}

bool UArcGuard::IsWanted() const
{
	const AArcHero* H = Hero();
	if (!H || !CanUse()) return false;
	return !H->HasAuthority() && H->IsLocallyControlled() ? bWanted : bHeld;
}

bool UArcGuard::IsUp() const
{
	const AArcHero* H = Hero();
	return IsWanted() && H->CanAct() && !H->IsCasting() && !H->IsDashing() && !H->IsInDeepWater();
}

// ------------------------------------------------------------------------------------------------
// La touche et le regard
// ------------------------------------------------------------------------------------------------

void UArcGuard::Press()
{
	AArcHero* H = Hero();
	if (!H || !CanUse() || !H->CanAct() || bWanted) return;
	bWanted = true;
	bAutoYaw = H->IsAutoAiming();
	HeldYaw = WantedYaw();
	H->CancelCast(); // comme la roulade : le bouclier se lève tout de suite, le sort interrompu est rendu
	ServerHold(true, bAutoYaw, HeldYaw);
}

void UArcGuard::Release()
{
	if (!bWanted) return;
	bWanted = false;
	ServerHold(false, bAutoYaw, HeldYaw);
}

void UArcGuard::ServerHold_Implementation(bool bHold, bool bAuto, float Yaw)
{
	AArcHero* H = Hero();
	if (!H) return;
	bAutoYaw = bAuto;
	HeldYaw = Yaw;
	if (!bHold)
	{
		bHeld = false;
		Core.Release();
		return;
	}
	if (!CanUse() || !H->CanAct())
	{
		ClientDrop();
		return;
	}
	H->CancelCast();
	bHeld = true;
	Core.Press(Arc::Now(this), Tuning);
	if (bAutoYaw) HeldYaw = ThreatYaw();
	H->SetActorRotation(FRotator(0.f, HeldYaw, 0.f)); // tourné avant le premier coup, sans attendre l'image suivante
}

void UArcGuard::ServerAim_Implementation(bool bAuto, float Yaw)
{
	bAutoYaw = bAuto;
	HeldYaw = Yaw;
}

void UArcGuard::ClientDrop_Implementation()
{
	bWanted = false;
}

float UArcGuard::WantedYaw() const
{
	const AArcHero* H = Hero();
	if (H->IsAutoAiming()) return ThreatYaw();
	const FVector D = H->GetAimPoint() - H->GetActorLocation();
	return D.SizeSquared2D() > 400.f ? float(D.Rotation().Yaw) : float(H->GetActorRotation().Yaw);
}

float UArcGuard::ThreatYaw() const
{
	const AArcHero* H = Hero();
	const FVector Here = H->GetActorLocation();
	const AActor* Best = nullptr;
	float Soonest = 0.7f; // secondes avant l'impact : plus tard, on a le temps de se retourner
	for (TActorIterator<AArcProjectile> It(GetWorld()); It; ++It)
	{
		if (!It->IsHostileTo(H)) continue;
		const FVector To = Here - It->GetActorLocation(), V = It->GetVelocity();
		const float Speed = FMath::Max(1.f, float(V.Size2D())), Gap = float(To.Size2D());
		if (Gap > 60.f && FVector::DotProduct(To.GetSafeNormal2D(), V.GetSafeNormal2D()) < 0.9f) continue; // il passe à côté
		if (Gap / Speed < Soonest) { Soonest = Gap / Speed; Best = *It; }
	}
	const AArcMonster* Near = nullptr;
	float NearGap = 900.f;
	for (TActorIterator<AArcMonster> It(GetWorld()); It; ++It)
	{
		if (It->IsDead() || !It->IsEnemyOf(H) || !It->IsWorthTargeting()) continue;
		const float Gap = float(FVector::Dist2D(It->GetActorLocation(), Here)) - It->GetSimpleCollisionRadius();
		if (Gap < NearGap) { NearGap = Gap; Near = *It; }
		const float Left = It->GetWindupLeft();
		const FArcMonsterDef& D = AArcMonster::Def(It->Kind);
		if (Left > 0.f && !D.bRanged && Left < Soonest && Gap < D.Range + 120.f) { Soonest = Left; Best = *It; }
	}
	if (!Best) Best = Near;
	if (!Best) return float(H->GetActorRotation().Yaw);
	const FVector D = Best->GetActorLocation() - Here;
	return D.SizeSquared2D() > 1.f ? float(D.Rotation().Yaw) : float(H->GetActorRotation().Yaw);
}

void UArcGuard::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* Tick)
{
	Super::TickComponent(DeltaTime, TickType, Tick);
	AArcHero* H = Hero();
	if (!H) return;
	const bool bLocal = H->IsLocallyControlled();
	if (H->IsDead() || (bLocal && bWanted && !CanUse()))
	{
		if (bLocal) Release();
		if (H->HasAuthority()) { bHeld = false; Core.Release(); }
		return;
	}
	if (!IsUp()) return;
	if (bLocal)
	{
		bAutoYaw = H->IsAutoAiming();
		HeldYaw = WantedYaw();
		if (!H->HasAuthority() && GetWorld()->GetTimeSeconds() >= NextAim)
		{
			NextAim = GetWorld()->GetTimeSeconds() + 0.06;
			ServerAim(bAutoYaw, HeldYaw);
		}
	}
	else if (!H->HasAuthority()) return; // héros d'un autre joueur : sa rotation arrive du serveur
	else if (bAutoYaw) HeldYaw = ThreatYaw();
	const FRotator Now = H->GetActorRotation();
	H->SetActorRotation(FRotator(0.f, FMath::FixedTurn(float(Now.Yaw), HeldYaw, 1100.f * DeltaTime), 0.f));
}

// ------------------------------------------------------------------------------------------------
// Les coups (serveur)
// ------------------------------------------------------------------------------------------------

float UArcGuard::AngleTo(const FVector& From) const
{
	const AArcHero* H = Hero();
	const FVector D = From - H->GetActorLocation();
	if (D.SizeSquared2D() < 1.f) return 0.f;
	return FMath::FindDeltaAngleDegrees(float(H->GetActorRotation().Yaw), float(D.Rotation().Yaw));
}

bool UArcGuard::ReturnsShot(const FVector& From, float& OutForce)
{
	AArcHero* H = Hero();
	const double T = Arc::Now(this);
	if (!H || !IsUp() || !Core.IsPerfect(T) || FMath::Abs(AngleTo(From)) > Tuning.ArcDeg * 0.5f) return false;
	Core.Receive(T, 0.f, 0.f, H->Resource, H->MaxResource, Tuning);
	OutForce = Tuning.Reflect * H->DamageScale();
	MulticastResult(uint8(ArcGuard::EResult::Pare), From);
	H->FloatText(TEXT("Renvoyé !"), FLinearColor(1.f, 0.85f, 0.4f), true);
	return true;
}

bool UArcGuard::Stop(FArcHit& Hit, AArcCharacterBase* Source)
{
	AArcHero* H = Hero();
	if (!H || !IsUp() || Hit.bDot || Hit.Damage <= 0.f || (Source && !Source->IsEnemyOf(H))) return false;
	// Un corps à corps vient de l'attaquant (l'onde d'un ogre éclate parfois sous nos pieds) ; un tir, de sa trajectoire.
	if (!Source && Hit.From.IsZero()) return false;
	const FVector From = Source && !Hit.bProjectile ? Source->GetActorLocation() : Hit.From;
	const float Share = Hit.Damage * (Source ? Source->DamageMul : 1.f) / FMath::Max(1.f, H->MaxHealth);

	const ArcGuard::EResult R = Core.Receive(Arc::Now(this), AngleTo(From), Share, H->Resource, H->MaxResource, Tuning);
	if (R == ArcGuard::EResult::Passe) return false;
	MulticastResult(uint8(R), From);
	if (R == ArcGuard::EResult::Pare)
	{
		H->FloatText(TEXT("Parade !"), FLinearColor(1.f, 0.85f, 0.4f), true);
		if (Source && !Hit.bProjectile) Counter(Source);
		return true;
	}

	// bloqué : le bouclier prend l'élément et le choc (Leak : part des dégâts qui passe quand même)
	Hit.Damage *= Tuning.Leak;
	Hit.Element = EArcElement::None;
	Hit.Stun = Hit.Bleed = Hit.Mark = 0.f;
	Hit.Push = 0.f;
	Hit.bHeavy = false;
	Hit.bNoStagger = true; // derrière son bouclier, il tient bon
	if (R == ArcGuard::EResult::Brise)
	{
		bHeld = false;
		ClientDrop();
		H->FloatText(TEXT("Garde brisée"), FLinearColor(1.f, 0.4f, 0.3f), true);
		H->AddStatus(EArcStatus::Stunned, Tuning.BreakStun);
	}
	return false;
}

void UArcGuard::Counter(AArcCharacterBase* Source)
{
	if (Source->IsDead()) return;
	Source->LastHitBy = Hero();
	Source->AddStatus(EArcStatus::Marked, 3.f);
	Source->ShakePosture(ArcChoc::ParryShare, false); // un boss : le quart de sa jauge d'équilibre
	if (!Source->bBoss) Source->AddStatus(EArcStatus::Stunned, Tuning.Stun); // un boss garde son enchaînement, sinon il ne bougerait plus
}

void UArcGuard::MulticastResult_Implementation(uint8 Result, FVector_NetQuantize At)
{
	AArcHero* H = Hero();
	UWorld* W = GetWorld();
	if (!H || !W || W->GetNetMode() == NM_DedicatedServer) return;
	const FVector Dir = (FVector(At) - H->GetActorLocation()).GetSafeNormal2D();
	const FVector Shield = H->GetActorLocation() + Dir * 70.f + FVector(0, 0, 15.f);
	UArcHeroAnim* Anim = H->FindComponentByClass<UArcHeroAnim>();
	const bool bLocal = H->IsLocallyControlled();
	switch (ArcGuard::EResult(Result))
	{
	case ArcGuard::EResult::Pare:
		if (Anim) Anim->Play(TEXT("parade"));
		AArcFx::Burst(W, Shield, 120.f, FLinearColor(1.f, 0.85f, 0.62f), 0.4f);
		AArcFx::Ring(W, H->GetActorLocation() - FVector(0, 0, 85.f), 230.f, FLinearColor(1.f, 0.8f, 0.25f), 0.35f);
		ArcSound::Play(this, EArcSfx::Anvil, Shield, 0.5f, FMath::FRandRange(1.3f, 1.6f));
		if (bLocal) H->Trauma = FMath::Max(H->Trauma, 0.45f);
		break;
	case ArcGuard::EResult::Bloque:
		if (Anim) Anim->Play(TEXT("bloque"));
		AArcFx::Burst(W, Shield, 55.f, FLinearColor(0.7f, 0.75f, 0.85f), 0.3f);
		ArcSound::Play(this, EArcSfx::HitHeavy, Shield, 0.3f, FMath::FRandRange(0.7f, 0.95f));
		if (bLocal) H->Trauma = FMath::Max(H->Trauma, 0.2f);
		break;
	case ArcGuard::EResult::Brise:
		AArcFx::Burst(W, Shield, 150.f, FLinearColor(0.7f, 0.75f, 0.85f), 0.5f);
		ArcSound::Play(this, EArcSfx::Thump, Shield, 0.6f, 0.8f);
		if (bLocal) H->Trauma = FMath::Max(H->Trauma, 0.6f);
		break;
	default:
		break;
	}
}
