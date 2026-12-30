#include "ArcBosses.h"
#include "ArcBossCore.h"
#include "ArcBalanceCore.h"
#include "ArcMonsterAnim.h"
#include "ArcStatusComponent.h"
#include "ArcProjectile.h"
#include "ArcRules.h"
#include "ArcArena.h"
#include "ArcWater.h"
#include "ArcZone.h"
#include "ArcGameState.h"
#include "ArcFx.h"
#include "ArcModel.h"
#include "ArcPeintures.h"
#include "ArcVorgathFx.h"
#include "EngineUtils.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "TimerManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"

// =================================================================================================
// La Matriarche des égouts
// =================================================================================================

AArcBossOctopus::AArcBossOctopus()
{
	Kind = EArcMonsterKind::Pieuvre;
}

void AArcBossOctopus::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AArcBossOctopus, bSurfaced);
}

void AArcBossOctopus::BuildBody()
{
	if (GetNetMode() == NM_DedicatedServer) return;
	if (BuildModel(TEXT("pieuvre"), 1.5f)) return;
	const FLinearColor C(0.38f, 0.1f, 0.42f);
	const FLinearColor Belly(0.75f, 0.45f, 0.6f);
	// manteau
	Part(TEXT("Sphere"), FVector(0, 0, 330), FVector(4.6f, 4.6f, 4.2f), FRotator::ZeroRotator, C);
	Part(TEXT("Sphere"), FVector(-60, 0, 470), FVector(3.0f, 3.0f, 2.6f), FRotator::ZeroRotator, C * 0.85f);
	// yeux
	Part(TEXT("Sphere"), FVector(200, -90, 360), FVector(0.75f), FRotator::ZeroRotator, FLinearColor(1.f, 0.85f, 0.2f), 12.f);
	Part(TEXT("Sphere"), FVector(200, 90, 360), FVector(0.75f), FRotator::ZeroRotator, FLinearColor(1.f, 0.85f, 0.2f), 12.f);
	Part(TEXT("Cube"), FVector(232, -90, 360), FVector(0.05f, 0.12f, 0.5f), FRotator::ZeroRotator, FLinearColor::Black);
	Part(TEXT("Cube"), FVector(232, 90, 360), FVector(0.05f, 0.12f, 0.5f), FRotator::ZeroRotator, FLinearColor::Black);
	// bras qui ondulent autour
	for (int32 i = 0; i < 8; ++i)
	{
		const float A = i * PI / 4.f;
		Part(TEXT("Cone"), FVector(FMath::Cos(A) * 230.f, FMath::Sin(A) * 230.f, 150), FVector(1.1f, 1.1f, 3.f),
			FRotator(-55.f, FMath::RadiansToDegrees(A), 0.f), i % 2 ? C : Belly * 0.7f);
	}
}

float AArcBossOctopus::IncomingDamageMul(const FArcHit& Hit) const
{
	return bSurfaced ? 1.f : Matriarche::DiveMul;
}

void AArcBossOctopus::SetSurfaced(bool b)
{
	if (bSurfaced == b) return;
	bSurfaced = b;
	KilledThisDive = 0;
	PhaseLeft = b ? Matriarche::SurfaceTime : Matriarche::DiveTime;
	if (AArcGameState* GS = ArcRules::GS(this))
	{
		GS->MulticastSplash(GetActorLocation(), 700.f);
		if (b) GS->MulticastText(GetActorLocation() + FVector(0, 0, 500), TEXT("Elle fait surface !"), FLinearColor(1.f, 0.85f, 0.3f), true);
	}
}

void AArcBossOctopus::ShowOff(bool bUp)
{
	bSurfaced = bUp;
	if (AArcGameState* GS = ArcRules::GS(this)) GS->MulticastSplash(GetActorLocation(), 700.f);
}

void AArcBossOctopus::OnTentacleKilled()
{
	if (!HasAuthority() || IsDead()) return;
	FArcHit H;
	H.Damage = MaxHealth * Matriarche::KillShare;
	H.bDot = true;
	const float Saved = Armor;
	Health = FMath::Max(1.f, Health - H.Damage);
	(void)Saved;
	if (AArcGameState* GS = ArcRules::GS(this))
	{
		GS->MulticastText(GetActorLocation() + FVector(0, 0, 450), FString::Printf(TEXT("%d"), int32(H.Damage)), FLinearColor(1.f, 0.6f, 0.9f), true);
	}
	++KilledThisDive;
	if (!bSurfaced && KilledThisDive >= KillsToSurface) SetSurfaced(true);
}

/** Ce que le nombre de joueurs et de tours ajoute à la vie : ses bras et ses renforts en profitent, mais ne suivent pas sa vie à elle. */
float AArcBossOctopus::GroupLife() const
{
	return HealthMul * Def(Kind).Health / FMath::Max(1.f, ArcBalance::Lives[0]);
}

void AArcBossOctopus::SummonTentacle(AArcCharacterBase* Near)
{
	UWorld* W = GetWorld();
	// point d'eau le plus proche du héros visé (dans son bassin)
	FVector Best = GetActorLocation() + FVector(FMath::FRandRange(-600.f, 600.f), FMath::FRandRange(-600.f, 600.f), 0);
	float BestD = TNumericLimits<float>::Max();
	const AArcWater* Home = AArcWater::FindAt(W, GetActorLocation());
	for (TActorIterator<AArcWater> It(W); It; ++It)
	{
		AArcWater* Wt = *It;
		if (Wt->bMurky || (Home && Wt->Group != Home->Group)) continue; // les mares des autres salles sont derrière les grilles
		FVector P = Near ? Near->GetActorLocation() : Wt->RandomPoint();
		P.X = FMath::Clamp(P.X, Wt->Min.X + 90.f, Wt->Max.X - 90.f);
		P.Y = FMath::Clamp(P.Y, Wt->Min.Y + 90.f, Wt->Max.Y - 90.f);
		P.Z = Wt->SurfaceZ;
		const float D = Near ? FVector::Dist2D(P, Near->GetActorLocation()) : FMath::FRand();
		if (D < BestD) { BestD = D; Best = P; }
	}
	const FVector Jitter = Best + FVector(FMath::FRandRange(-120.f, 120.f), FMath::FRandRange(-120.f, 120.f), 0);
	if (AArcWater::FindAt(W, Jitter, -40.f)) Best = Jitter; // un tentacule sort de l'eau, jamais du sol
	// jamais deux côte à côte : si la place est prise, le point libre du bassin le plus proche du héros, sinon il ne sort pas
	TArray<FVector> Taken = Rising;
	for (TActorIterator<AArcMonster> It(W); It; ++It)
	{
		if (!It->IsDead() && !It->IsServant() && It->Kind == EArcMonsterKind::Tentacule) Taken.Add(It->GetActorLocation());
	}
	auto IsFree = [&Taken](const FVector& P)
	{
		return !Taken.ContainsByPredicate([&P](const FVector& T) { return FVector::Dist2D(P, T) < Matriarche::TentacleGap; });
	};
	if (!IsFree(Best))
	{
		const FVector Wanted = Near ? Near->GetActorLocation() : Best;
		bool bFound = false;
		BestD = TNumericLimits<float>::Max();
		for (TActorIterator<AArcWater> It(W); It; ++It)
		{
			if (It->bMurky || (Home && It->Group != Home->Group)) continue;
			for (int32 i = 0; i < 4; ++i)
			{
				const FVector P = It->RandomPoint();
				const float D = FVector::Dist2D(P, Wanted);
				if (D < BestD && IsFree(P) && AArcWater::FindAt(W, P, -40.f)) { BestD = D; Best = P; bFound = true; }
			}
		}
		if (!bFound) return;
	}
	Rising.Add(Best);
	if (AArcGameState* GS = ArcRules::GS(this))
	{
		GS->MulticastTelegraph(Best, 220.f, 1.0f);
	}
	const float HM = GroupLife();
	const float DM = DamageMul;
	FTimerHandle T;
	W->GetTimerManager().SetTimer(T, FTimerDelegate::CreateWeakLambda(this, [this, Best, HM, DM]()
	{
		Rising.Remove(Best);
		if (IsDead()) return;
		const FArcMonsterDef& D = Def(EArcMonsterKind::Tentacule);
		AArcMonster* Tm = SpawnMonster(GetWorld(), EArcMonsterKind::Tentacule, Best + FVector(0, 0, -D.HalfHeight - 10.f + 120.f), HM * Matriarche::TentacleLife / D.Health, DM);
		if (AArcGameState* GS = ArcRules::GS(this)) GS->MulticastSplash(Best, 260.f);
		// ceux qui étaient juste au-dessus sont projetés
		for (AArcCharacterBase* C : ArcRules::CharactersIn(GetWorld(), Best, 220.f))
		{
			if (!IsEnemyOf(C)) continue;
			FArcHit H;
			H.Damage = Matriarche::RiseDamage * DM;
			H.Element = EArcElement::Water;
			H.Push = 800.f;
			H.From = Best;
			C->ReceiveHit(H, this);
		}
		(void)Tm;
	}), 1.0f, false);
}

void AArcBossOctopus::ThinkAI(float Dt)
{
	// Toujours trempée : la foudre lui fait mal.
	if (!HasStatus(EArcStatus::Wet)) GetStatus()->Add(EArcStatus::Wet, 5.f);
	PhaseLeft -= Dt;
	TentacleCd -= Dt;
	InkCd -= Dt;
	AddsCd -= Dt;

	if (PhaseLeft <= 0.f) SetSurfaced(!bSurfaced);
	if (!CanAct()) return;

	// Héros vivants
	TArray<AArcCharacterBase*> Heroes;
	for (TActorIterator<AArcCharacterBase> It(GetWorld()); It; ++It)
	{
		if (!It->IsDead() && It->GetTeam() == EArcTeam::Heroes && !It->IsServant()) Heroes.Add(*It);
	}
	if (Heroes.Num() == 0) return;
	const float Rage = 1.f + (1.f - GetHealthPct()) * 0.4f;
	KillsToSurface = Heroes.Num() > 1 ? 2 : 1;

	int32 Alive = 0, Helpers = 0;
	for (TActorIterator<AArcMonster> It(GetWorld()); It; ++It)
	{
		if (It->IsDead() || It->IsServant()) continue;
		if (It->Kind == EArcMonsterKind::Tentacule) ++Alive;
		else if (It->bNoPuddle) ++Helpers;
	}

	if (TentacleCd <= 0.f)
	{
		TentacleCd = (bSurfaced ? Matriarche::SurfaceEvery : Matriarche::DiveEvery) / Rage;
		const int32 N = FMath::Min(Matriarche::PerCall + Heroes.Num() / 2 + (GetHealthPct() < 0.5f ? 1 : 0), Matriarche::MaxTentacles(Heroes.Num()) - Alive - Rising.Num());
		if (N > 0) Anim->ServerPlay(EArcMonsterAct::PieuvreInvoque, 1.f);
		for (int32 i = 0; i < N; ++i) SummonTentacle(Heroes[FMath::RandRange(0, Heroes.Num() - 1)]);
	}

	if (InkCd <= 0.f)
	{
		InkCd = Matriarche::InkEvery;
		Anim->ServerPlay(EArcMonsterAct::PieuvreEncre, 0.f);
		// l'encre ne se mélange pas à l'eau : elle retombe au sec, sous les héros, et l'eau devient l'abri
		// une flaque pour deux héros, jamais tous à la fois
		const int32 First = FMath::RandRange(0, Heroes.Num() - 1);
		for (int32 i = 0; i < (Heroes.Num() + 1) / 2; ++i)
		{
			AArcCharacterBase* T = Heroes[(First + i) % Heroes.Num()];
			FArcZoneSpec Z;
			Z.Kind = EArcZoneKind::Toxic;
			Z.Element = EArcElement::Poison;
			Z.Radius = Matriarche::InkRadius;
			Z.Duration = Matriarche::InkTime;
			Z.Delay = 1.f;
			ArcRules::SpawnZone(GetWorld(), T->GetActorLocation(), Z, this);
			if (AArcGameState* G = ArcRules::GS(this)) G->MulticastTelegraph(ArcRules::GroundPoint(GetWorld(), T->GetActorLocation()), Z.Radius, Z.Delay);
		}
		if (AArcGameState* GS = ArcRules::GS(this))
		{
			GS->MulticastBurst(GetActorLocation() + FVector(0, 0, 100), 650.f, FLinearColor(0.15f, 0.4f, 0.08f));
			GS->MulticastAnnounce(TEXT("Encre toxique"), TEXT("L'eau vous en protège"), Arc::ElementColor(EArcElement::Poison));
		}
	}

	if (bSurfaced)
	{
		SpitCd -= Dt;
		if (SpitCd <= 0.f)
		{
			SpitCd = Matriarche::SpitEvery / Rage;
			const bool bPuddle = Spits++ % Matriarche::PuddleEvery == 0;
			Anim->ServerPlay(EArcMonsterAct::PieuvreCrache, 0.f);
			FArcAbility A;
			A.Id = TEXT("encre");
			A.Damage = Matriarche::SpitDamage;
			A.Speed = Matriarche::SpitSpeed;
			A.Size = 45.f;
			A.Element = bPuddle ? EArcElement::Poison : EArcElement::None; // les autres : de l'encre noire, sans poison
			A.Life = 4.f;
			A.Color = bPuddle ? FLinearColor(0.25f, 0.6f, 0.1f) : FLinearColor(0.12f, 0.08f, 0.2f);
			A.LeaveKind = EArcZoneKind::Toxic; A.LeaveRadius = Matriarche::InkRadius; A.LeaveDuration = Matriarche::InkTime;
			A.bLeaveZone = bPuddle;
			const FVector From = GetActorLocation() + FVector(0, 0, 150);
			// le premier vise un héros au hasard, les suivants les autres, puis s'ouvrent en éventail
			const int32 First = FMath::RandRange(0, Heroes.Num() - 1);
			for (int32 i = 0; i < Matriarche::SpitCount; ++i)
			{
				FVector Dir = Heroes[(First + i) % Heroes.Num()]->GetActorLocation() - From;
				Dir.Z = 0;
				const int32 Turn = i / Heroes.Num();
				Dir = Dir.GetSafeNormal().RotateAngleAxis(18.f * ((Turn + 1) / 2) * (Turn % 2 ? 1.f : -1.f), FVector::UpVector);
				AArcProjectile::Launch(GetWorld(), A, From + Dir * 300.f - FVector(0, 0, 150), Dir, this, 1.f);
			}
		}
	}

	if (AddsCd <= 0.f)
	{
		AddsCd = Matriarche::AddsEvery;
		const AArcWater* Home = AArcWater::FindAt(GetWorld(), GetActorLocation());
		for (int32 i = Helpers; i < Matriarche::AddsMax; ++i) // jamais plus de renforts en vie
		{
			for (TActorIterator<AArcWater> It(GetWorld()); It; ++It)
			{
				if (FMath::FRand() < 0.3f && !It->IsDeep() && (!Home || It->Group == Home->Group))
				{
					AArcMonster* Helper = SpawnMonster(GetWorld(), FMath::RandBool() ? EArcMonsterKind::Mutant : EArcMonsterKind::Anguille, It->RandomPoint(), 0.12f * GroupLife(), DamageMul);
					if (Helper) Helper->bNoPuddle = true;
					break;
				}
			}
		}
	}
}

void AArcBossOctopus::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	// remonte / plonge doucement
	SurfaceVis = FMath::FInterpTo(SurfaceVis, bSurfaced ? 1.f : 0.f, DeltaSeconds, 2.5f);
	if (Visual && !IsDead())
	{
		const float Sway = FMath::Sin(GetGameTimeSinceCreation() * 1.3f) * 20.f;
		Visual->SetRelativeLocation(FVector(0, 0, -Def(Kind).HalfHeight - 330.f + 300.f * SurfaceVis + Sway));
	}
}

// =================================================================================================
// Vorgath, Fléau de Cendre
// =================================================================================================

AArcBossDragon::AArcBossDragon()
{
	Kind = EArcMonsterKind::Dragon;
	GetCharacterMovement()->MaxAcceleration = 4000.f;
	GetCharacterMovement()->BrakingDecelerationFlying = 2000.f;
}

void AArcBossDragon::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AArcBossDragon, State);
	DOREPLIFETIME(AArcBossDragon, BreathRep);
}

void AArcBossDragon::BuildBody()
{
	if (GetNetMode() == NM_DedicatedServer) return;
	bFireImmune = true;
	if (BuildModel(TEXT("dragon"))) return;
	const FLinearColor Scale(0.32f, 0.05f, 0.03f);
	const FLinearColor Belly(1.f, 0.45f, 0.1f);
	const FLinearColor Horn(0.85f, 0.8f, 0.7f);
	// corps
	Part(TEXT("Sphere"), FVector(0, 0, 200), FVector(4.f, 2.2f, 2.f), FRotator::ZeroRotator, Scale);
	Part(TEXT("Sphere"), FVector(10, 0, 160), FVector(3.2f, 1.6f, 1.2f), FRotator::ZeroRotator, Belly, 3.f);
	// cou et tête
	Part(TEXT("Cylinder"), FVector(230, 0, 300), FVector(0.8f, 0.8f, 2.4f), FRotator(-50, 0, 0), Scale);
	Part(TEXT("Cube"), FVector(360, 0, 390), FVector(1.6f, 0.9f, 0.7f), FRotator(-10, 0, 0), Scale);
	Part(TEXT("Cube"), FVector(440, 0, 370), FVector(0.9f, 0.6f, 0.35f), FRotator(-10, 0, 0), Scale * 1.2f);
	Part(TEXT("Sphere"), FVector(400, -38, 420), FVector(0.2f), FRotator::ZeroRotator, FLinearColor(1.f, 0.8f, 0.1f), 15.f);
	Part(TEXT("Sphere"), FVector(400, 38, 420), FVector(0.2f), FRotator::ZeroRotator, FLinearColor(1.f, 0.8f, 0.1f), 15.f);
	Part(TEXT("Cone"), FVector(320, -35, 460), FVector(0.25f, 0.25f, 0.9f), FRotator(-50, 0, 0), Horn);
	Part(TEXT("Cone"), FVector(320, 35, 460), FVector(0.25f, 0.25f, 0.9f), FRotator(-50, 0, 0), Horn);
	// queue
	for (int32 i = 0; i < 5; ++i)
	{
		const float K = 1.f - i * 0.17f;
		Part(TEXT("Sphere"), FVector(-220 - i * 110.f, 0, 190 - i * 15.f), FVector(1.3f * K, 1.0f * K, 0.9f * K), FRotator::ZeroRotator, Scale);
	}
	Part(TEXT("Cone"), FVector(-800, 0, 120), FVector(0.6f, 0.2f, 1.f), FRotator(90, 0, 0), Horn);
	// pattes
	for (int32 s = -1; s <= 1; s += 2)
	{
		Part(TEXT("Cylinder"), FVector(120, s * 120.f, 70), FVector(0.45f, 0.45f, 1.4f), FRotator::ZeroRotator, Scale);
		Part(TEXT("Cylinder"), FVector(-120, s * 120.f, 70), FVector(0.5f, 0.5f, 1.4f), FRotator::ZeroRotator, Scale);
	}
	// ailes (pivots animés)
	WingL = NewObject<USceneComponent>(this);
	WingL->SetupAttachment(Visual);
	WingL->SetRelativeLocation(FVector(40, -150, 280));
	WingL->RegisterComponent();
	WingR = NewObject<USceneComponent>(this);
	WingR->SetupAttachment(Visual);
	WingR->SetRelativeLocation(FVector(40, 150, 280));
	WingR->RegisterComponent();
	auto Wing = [this](USceneComponent* Pivot, float Side)
	{
		UStaticMeshComponent* A = Arc::AddPart(this, Pivot, TEXT("Cube"), FVector(-60, Side * 380.f, 0), FVector(3.2f, 7.5f, 0.08f), FRotator::ZeroRotator, FLinearColor(0.22f, 0.04f, 0.03f), 0.f);
		UStaticMeshComponent* B = Arc::AddPart(this, Pivot, TEXT("Cylinder"), FVector(80, Side * 380.f, 10), FVector(0.25f, 0.25f, 7.5f), FRotator(0, 0, 90), FLinearColor(0.15f, 0.03f, 0.02f), 0.f);
		if (UMaterialInstanceDynamic* M = Cast<UMaterialInstanceDynamic>(A->GetMaterial(0))) RegisterTint(M, FLinearColor(0.22f, 0.04f, 0.03f));
		(void)B;
	};
	Wing(WingL, -1.f);
	Wing(WingR, 1.f);
}

float AArcBossDragon::IncomingDamageMul(const FArcHit& Hit) const
{
	if (State == EArcDragonState::Ground) return (HasStatus(EArcStatus::Frozen) ? 1.3f : 1.f) * (Brain.IsTired() ? ArcVorgath::TiredMul : 1.f);
	return 0.12f;
}

void AArcBossDragon::FlyTowards(const FVector& P, float Speed)
{
	GetCharacterMovement()->MaxFlySpeed = Speed;
	const FVector D = P - GetActorLocation();
	if (D.Size() > 20.f) AddMovementInput(D.GetSafeNormal(), FMath::Clamp(D.Size() / 300.f, 0.2f, 1.f));
	if (D.Size2D() > 50.f) Face(P, GetWorld()->GetDeltaSeconds(), 3.f);
}

FVector AArcBossDragon::PickLanding() const
{
	TArray<AArcCharacterBase*> Heroes;
	for (TActorIterator<AArcCharacterBase> It(GetWorld()); It; ++It)
	{
		if (!It->IsDead() && It->GetTeam() == EArcTeam::Heroes && !It->IsServant()) Heroes.Add(*It);
	}
	for (int32 Try = 0; Try < 12; ++Try)
	{
		FVector P = Heroes.Num() ? Heroes[FMath::RandRange(0, Heroes.Num() - 1)]->GetActorLocation() : AArcArena::BossSpot();
		P += FVector(FMath::FRandRange(-600.f, 600.f), FMath::FRandRange(-600.f, 600.f), 0);
		// jamais dans un recoin d'où il ne pourrait pas sortir en marchant
		const ArcVorgath::FPt L = ArcVorgath::Landing(AArcArena::Plan(), { float(P.X), float(P.Y) });
		P.X = L.X; P.Y = L.Y;
		if (AArcWater::FindAt(GetWorld(), P)) continue;
		return ArcRules::GroundPoint(GetWorld(), FVector(P.X, P.Y, 1200.f));
	}
	return AArcArena::BossSpot(); // toujours dégagé
}

TArray<AArcCharacterBase*> AArcBossDragon::LivingHeroes() const
{
	TArray<AArcCharacterBase*> Out;
	for (TActorIterator<AArcCharacterBase> It(GetWorld()); It; ++It)
	{
		if (!It->IsDead() && It->GetTeam() == EArcTeam::Heroes && !It->IsServant()) Out.Add(*It);
	}
	return Out;
}

// ----- Souffles -----

FVector AArcBossDragon::GetMouth() const
{
	// bout du museau, dans le repère du morceau « tete » (les modèles regardent vers +Y)
	const UStaticMeshComponent* Head = Model ? Model->Piece(TEXT("tete")) : nullptr;
	if (Head) return Head->GetComponentTransform().TransformPosition(FVector(0.f, 150.f, 5.f));
	return GetActorLocation() + GetActorForwardVector() * 440.f + FVector(0, 0, 150);
}

void AArcBossDragon::SkyBreath()
{
	const TArray<AArcCharacterBase*> Heroes = LivingHeroes();
	if (Heroes.Num() == 0) return;
	const FVector At = Heroes[FMath::RandRange(0, Heroes.Num() - 1)]->GetActorLocation(), Here = GetActorLocation();
	Anim->ServerPlay(EArcMonsterAct::DragonSouffleCiel, ArcVorgath::SkyWarn);
	StartBreath(ArcVorgath::SkyBreath(AArcArena::Plan(), { float(Here.X), float(Here.Y) }, float(GetActorRotation().Yaw), { float(At.X), float(At.Y) }, ArcRules::GroundPoint(GetWorld(), At).Z));
}

void AArcBossDragon::StartBreath(const ArcVorgath::FBreath& B)
{
	Breath = B;
	bBreathing = true;
	BreathTime = -B.Warn();
	BreathStep = 0;
	ArcVorgath::Embers(B, AArcArena::Plan(), Fires);
	Burnt.Reset();
	WindupLeft = WindupTotal = B.Warn();

	++BreathRep.Serial;
	BreathRep.bOn = true;
	BreathRep.bSky = B.bSky;
	BreathRep.A = B.bSky ? FVector(B.A.X, B.A.Y, B.Ground) : FVector(B.From.X, B.From.Y, B.Ground);
	BreathRep.B = B.bSky ? FVector(B.B.X, B.B.Y, B.Ground) : FVector::ZeroVector;
	BreathRep.Yaw = B.Yaw;
	BreathRep.Side = B.Side;
	BreathRep.FireAt = Arc::Now(this) + B.Warn();
	OnRep_Breath();
}

void AArcBossDragon::StopBreath()
{
	if (!bBreathing) return;
	bBreathing = false;
	BreathRep.bOn = false;
	OnRep_Breath();
}

void AArcBossDragon::OnRep_Breath()
{
	if (!BreathRep.bOn)
	{
		if (IsValid(BreathFx)) BreathFx->Stop();
		BreathFx = nullptr;
		return;
	}
	ArcVorgath::FBreath B;
	B.bSky = BreathRep.bSky;
	B.Ground = BreathRep.A.Z;
	B.Yaw = BreathRep.Yaw;
	B.Side = BreathRep.Side;
	B.From = B.A = { float(BreathRep.A.X), float(BreathRep.A.Y) };
	B.B = { float(BreathRep.B.X), float(BreathRep.B.Y) };
	ArcVorgath::Fence(B, AArcArena::Plan());
	BreathFx = AArcDragonBreath::Start(this, B, BreathRep.FireAt);
}

void AArcBossDragon::TickBreath(float Dt)
{
	if (!bBreathing) return;
	const float T0 = BreathTime;
	BreathTime += Dt;
	if (BreathTime < 0.f) return;
	UWorld* W = GetWorld();
	const float From = FMath::Max(0.f, T0);
	const FVector Middle = Breath.bSky ? FVector((Breath.A.X + Breath.B.X) * 0.5f, (Breath.A.Y + Breath.B.Y) * 0.5f, Breath.Ground) : FVector(Breath.From.X, Breath.From.Y, Breath.Ground);
	for (AArcCharacterBase* C : ArcRules::CharactersIn(W, Middle, ArcVorgath::BreathRange + 200.f))
	{
		if (!IsEnemyOf(C) || Burnt.Contains(C)) continue;
		const FVector L = C->GetActorLocation();
		if (!Breath.Touches(From, BreathTime, { float(L.X), float(L.Y) }, C->GetSimpleCollisionRadius())) continue;
		Burnt.Add(C);
		FArcHit H;
		H.Damage = Breath.bSky ? Vorgath::SkyDamage : Vorgath::BreathDamage;
		H.Element = EArcElement::Fire;
		H.From = GetActorLocation();
		C->ReceiveHit(H, this);
	}

	// le sol prend feu derrière le jet, là où il vient de passer
	for (; BreathStep < int32(Fires.size()) && BreathTime >= Fires[BreathStep].At; ++BreathStep)
	{
		const ArcVorgath::FEmber& E = Fires[BreathStep];
		const FVector P = ArcRules::GroundPoint(W, FVector(E.P.X, E.P.Y, Breath.Ground));
		FArcZoneSpec Z;
		Z.Kind = EArcZoneKind::Fire; Z.Radius = E.R; Z.Duration = 4.f; Z.Dps = Vorgath::GroundFire; Z.Element = EArcElement::Fire;
		ArcRules::SpawnZone(W, P, Z, this); // avant le reste, qui sécherait la flaque censée l'arrêter
		ArcRules::ElementAt(W, P, E.R, EArcElement::Fire, this, 38.f);
	}
	if (BreathTime >= Breath.Sweep() + 0.1f) bBreathing = false; // l'image finit toute seule
}

// ----- Au sol -----

void AArcBossDragon::MulticastWarn_Implementation(FVector Loc, float Yaw, uint8 Move)
{
	std::vector<ArcVorgath::FMark> Marks;
	const ArcVorgath::EMove M = ArcVorgath::EMove(Move);
	if (ArcVorgath::StrikeMarks(AArcArena::Plan(), M, { float(Loc.X), float(Loc.Y) }, Yaw, Marks))
	{
		AArcDragonBreath::Show(GetWorld(), Loc + FVector(0, 0, 4), Marks); // coupée aux murs
		return;
	}
	const float Warn = ArcVorgath::WarnOf(M);
	if (M == ArcVorgath::EMove::Queue) AArcFx::Telegraph(GetWorld(), Loc, ArcVorgath::TailRadius, Warn);
	else if (M == ArcVorgath::EMove::Morsure) AArcFx::Telegraph(GetWorld(), Loc + FRotator(0, Yaw, 0).Vector() * ArcVorgath::BiteAhead, ArcVorgath::BiteRadius, Warn);
	else ArcPeint::Secteur(GetWorld(), Loc, Yaw + (M == ArcVorgath::EMove::GriffeD ? ArcVorgath::ClawSide : -ArcVorgath::ClawSide), ArcVorgath::ClawRange, ArcVorgath::ClawAngle, Warn, ArcLisible::Danger);
}

void AArcBossDragon::MulticastWarnLanding_Implementation(FVector Loc, float Radius, float Seconds)
{
	std::vector<ArcVorgath::FMark> Marks;
	if (ArcVorgath::RoundMarks(AArcArena::Plan(), { float(Loc.X), float(Loc.Y) }, Radius, Seconds, Marks)) AArcDragonBreath::Show(GetWorld(), Loc + FVector(0, 0, 4), Marks);
	else AArcFx::Telegraph(GetWorld(), Loc, Radius, Seconds);
}

void AArcBossDragon::Strike(ArcVorgath::EMove Move)
{
	using ArcVorgath::EMove;
	UWorld* W = GetWorld();
	const FVector Here = ArcRules::GroundPoint(W, GetActorLocation());
	const float Yaw = GetActorRotation().Yaw, Warn = ArcVorgath::WarnOf(Move);
	const ArcVorgath::FPt At{ float(Here.X), float(Here.Y) };
	WindupLeft = WindupTotal = Warn; // pour l'animation
	if (ArcVorgath::IsBreath(Move))
	{
		Anim->ServerPlay(Move == EMove::BalaieG ? EArcMonsterAct::DragonBalaieG : EArcMonsterAct::DragonBalaieD, Warn);
		StartBreath(ArcVorgath::GroundBreath(AArcArena::Plan(), At, Yaw, Move, Here.Z));
		return;
	}

	const FVector Bite = Here + FRotator(0, Yaw, 0).Vector() * ArcVorgath::BiteAhead;
	const float ClawYaw = Yaw + (Move == EMove::GriffeD ? ArcVorgath::ClawSide : -ArcVorgath::ClawSide);
	switch (Move)
	{
	case EMove::Morsure:
		Anim->ServerPlay(EArcMonsterAct::DragonMorsure, Warn);
		break;
	case EMove::Queue:
		Anim->ServerPlay(EArcMonsterAct::DragonQueue, Warn);
		break;
	default:
		Anim->ServerPlay(Move == EMove::GriffeG ? EArcMonsterAct::DragonGriffeG : EArcMonsterAct::DragonGriffeD, Warn);
		break;
	}
	// coupée par un mur, l'annonce part de lui ; sinon celle de la morsure est posée devant sa gueule (MulticastWarn)
	std::vector<ArcVorgath::FMark> Marks;
	const bool bCut = ArcVorgath::StrikeMarks(AArcArena::Plan(), Move, At, Yaw, Marks);
	Announced(Move == EMove::Morsure && !bCut ? Bite : Here, Warn);
	MulticastWarn(Here, Yaw, uint8(Move));

	W->GetTimerManager().SetTimer(StrikeTimer, FTimerDelegate::CreateWeakLambda(this, [this, Move, At, Yaw, ClawYaw, Here, Bite]()
	{
		if (!CanAct()) return;
		for (AArcCharacterBase* C : ArcRules::CharactersIn(GetWorld(), Here, ArcVorgath::BiteAhead + ArcVorgath::BiteRadius + 60.f))
		{
			const FVector L = C->GetActorLocation();
			if (!IsEnemyOf(C) || !ArcVorgath::Reaches(Move, At, Yaw, { float(L.X), float(L.Y) }, C->GetSimpleCollisionRadius())) continue;
			FArcHit H; // ReceiveHit y ajoute DamageMul
			H.From = Here;
			if (Move == EMove::Morsure) { H.Damage = Vorgath::BiteDamage; H.bHeavy = true; H.Push = 600.f; }
			else if (Move == EMove::Queue) { H.Damage = Vorgath::TailDamage; H.Push = 750.f; H.Stun = 0.25f; }
			else { H.Damage = Vorgath::ClawDamage; H.Push = 500.f; }
			C->ReceiveHit(H, this);
		}
		AArcGameState* G = ArcRules::GS(this);
		if (!G) return;
		if (Move == EMove::Morsure) G->MulticastBurst(Bite, 200.f, FLinearColor(1.f, 0.8f, 0.6f));
		else if (Move == EMove::Queue) G->MulticastRing(Here, ArcVorgath::TailRadius * 1.1f, ArcLisible::Danger);
		else
		{
			G->MulticastSlash(Here + FVector(0, 0, 80), FRotator(0, ClawYaw, 0).Vector(), ArcVorgath::ClawRange, ArcVorgath::ClawAngle, ArcLisible::Danger);
		}
	}), Warn, false);
}

void AArcBossDragon::Stalk(float Dt)
{
	UCharacterMovementComponent* Move = GetCharacterMovement();
	const FVector Here = GetActorLocation();
	const float Feet = AArcArena::FloorHeight(Here) + Def(Kind).HalfHeight + 5.f - Here.Z;
	FVector Want(0, 0, FMath::Abs(Feet) > 6.f ? FMath::Clamp(Feet * 4.f, -300.f, 300.f) : 0.f);
	if (!CanAct())
	{
		Brain.Cancel();
	}
	else
	{
		const TArray<AArcCharacterBase*> Heroes = LivingHeroes();
		if (!Target.IsValid() || Target->IsDead()) Target = FindTarget();
		if (const AArcCharacterBase* T = Target.Get())
		{
			std::vector<ArcVorgath::FPt> All;
			for (const AArcCharacterBase* H : Heroes) All.push_back({ float(H->GetActorLocation().X), float(H->GetActorLocation().Y) });
			const FVector P = T->GetActorLocation();
			// froid et ralentissements : UpdateMovementSpeed vient de les compter dans MaxFlySpeed
			const float Slow = BaseSpeed > 1.f ? FMath::Clamp(Move->MaxFlySpeed / BaseSpeed, 0.f, 1.2f) : 1.f;
			const ArcVorgath::FOrder O = Brain.Step(Dt, { float(Here.X), float(Here.Y) }, float(GetActorRotation().Yaw), { float(P.X), float(P.Y) }, All, GetHealthPct(), Slow, AArcArena::Plan());
			SetActorRotation(FRotator(0.f, O.Yaw, 0.f));
			Want += FVector(O.Dir.X, O.Dir.Y, 0.f) * O.Speed;
			if (O.Start != ArcVorgath::EMove::Rien)
			{
				Strike(O.Start);
				// ensuite il s'en prend au plus proche, ou à un autre : personne n'est oublié dans son coin
				Target = Heroes.Num() > 1 && FMath::FRand() < 0.4f ? Heroes[FMath::RandRange(0, Heroes.Num() - 1)] : FindTarget();
			}
		}
	}
	const float Speed = Want.Size();
	Move->MaxFlySpeed = FMath::Max(Speed, 50.f);
	if (Speed > 5.f) AddMovementInput(Want / Speed, 1.f);
}

void AArcBossDragon::ThinkAI(float Dt)
{
	UWorld* W = GetWorld();
	AArcGameState* GS = ArcRules::GS(this);
	StateTime += Dt;
	AddsCd -= Dt;
	WindupLeft = FMath::Max(0.f, WindupLeft - Dt);
	if (!CanAct())
	{
		StopBreath();
		W->GetTimerManager().ClearTimer(StrikeTimer); // le coup est perdu, même si l'arrêt est plus court que l'annonce
	}
	TickBreath(Dt);
	// il tourne au-dessus de sa salle, pas de toute la tour
	const FVector Nest = AArcArena::BossSpot();
	const float SkyZ = Nest.Z + 1500.f;
	const float Half = Def(Kind).HalfHeight;

	if (AddsCd <= 0.f)
	{
		AddsCd = Vorgath::AddsEvery;
		for (int32 i = 0; i < Vorgath::Adds; ++i)
		{
			SpawnMonster(W, EArcMonsterKind::Follet, AArcArena::Safe(Nest + FVector(FMath::FRandRange(-1100.f, 1100.f), FMath::FRandRange(-1100.f, 1100.f), 300.f), 40.f), 1.f, DamageMul / FMath::Max(0.01f, ArcBalance::BossMight(4)));
		}
	}

	switch (State)
	{
	case EArcDragonState::Sky:
	{
		NextLand -= Dt;
		if (bBreathing)
		{
			// il plane sur place, tourné vers son feu
			const ArcVorgath::FPt E = Breath.End(BreathTime);
			Face(FVector(E.X, E.Y, GetActorLocation().Z), Dt, 5.f);
			GetCharacterMovement()->MaxFlySpeed = 200.f;
			Orbit = FMath::Atan2(GetActorLocation().Y - Nest.Y, GetActorLocation().X - Nest.X);
			break;
		}
		Orbit += Dt * 0.45f;
		FlyTowards(FVector(Nest.X + FMath::Cos(Orbit) * 950.f, Nest.Y + FMath::Sin(Orbit) * 950.f, SkyZ), 1300.f);
		BreathCd -= Dt;
		if (BreathCd <= 0.f)
		{
			BreathCd = FMath::FRandRange(Vorgath::SkyEveryMin, Vorgath::SkyEveryMax) * (GetHealthPct() < 0.5f ? 0.7f : 1.f);
			SkyBreath();
			break;
		}
		if (NextLand <= 0.f)
		{
			LandPoint = PickLanding();
			State = EArcDragonState::Diving;
			StateTime = 0.f;
			if (GS)
			{
				MulticastWarnLanding(LandPoint, ArcVorgath::LandRadius, Vorgath::LandWarn);
				GS->MulticastAnnounce(TEXT("Vorgath plonge !"), TEXT("C'est le moment de frapper"), FLinearColor(1.f, 0.45f, 0.1f));
			}
		}
		break;
	}
	case EArcDragonState::Diving:
	{
		const FVector Goal = LandPoint + FVector(0, 0, Half + 5.f);
		FlyTowards(Goal, 2600.f);
		if (FVector::Dist(GetActorLocation(), Goal) < 160.f || StateTime > 3.f)
		{
			State = EArcDragonState::Ground;
			StateTime = 0.f;
			Brain.Land(FMath::Rand()); // il laisse le temps d'accourir
			Target = FindTarget();
			for (AArcCharacterBase* C : ArcRules::CharactersIn(W, LandPoint, ArcVorgath::LandRadius))
			{
				if (!IsEnemyOf(C)) continue;
				FArcHit H; H.Damage = Vorgath::LandDamage; H.Push = 1100.f; H.Stun = 0.5f; H.From = LandPoint; H.bHeavy = true;
				C->ReceiveHit(H, this);
			}
			if (GS)
			{
				GS->MulticastRing(LandPoint, ArcVorgath::LandRadius * 1.1f, ArcLisible::Danger);
				GS->MulticastBurst(LandPoint, 380.f, FLinearColor(0.6f, 0.45f, 0.3f));
			}
		}
		break;
	}
	case EArcDragonState::Ground:
	{
		// reste posé ; gelé ou étourdi, il ne peut pas repartir
		if (CanAct()) StateTime += 0.f; else StateTime -= Dt;
		Stalk(Dt);
		if (StateTime > ArcVorgath::GroundTime && !Brain.IsBusy() && CanAct())
		{
			State = EArcDragonState::Rising;
			StateTime = 0.f;
			if (GS) GS->MulticastRing(GetActorLocation() - FVector(0, 0, Half), 500.f, FLinearColor(0.8f, 0.6f, 0.4f));
		}
		break;
	}
	case EArcDragonState::Rising:
	{
		FlyTowards(FVector(GetActorLocation().X, GetActorLocation().Y, SkyZ), 1400.f);
		if (GetActorLocation().Z > SkyZ - 150.f || StateTime > 3.f)
		{
			State = EArcDragonState::Sky;
			StateTime = 0.f;
			NextLand = FMath::FRandRange(ArcVorgath::SkyMin, ArcVorgath::SkyMax);
			Orbit = FMath::Atan2(GetActorLocation().Y - Nest.Y, GetActorLocation().X - Nest.X);
		}
		break;
	}
	}
}

void AArcBossDragon::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (IsDead()) return;
	if (HasAuthority())
	{
		bFireImmune = true;
	}
	// battements d'ailes : rapides en vol, repliées au sol
	const bool bAir = State != EArcDragonState::Ground;
	Flap += DeltaSeconds * (bAir ? 5.f : 1.5f);
	const float Amp = bAir ? 35.f : 8.f;
	const float Fold = bAir ? 0.f : 40.f;
	if (WingL) WingL->SetRelativeRotation(FRotator(0, 0, -FMath::Sin(Flap) * Amp - Fold));
	if (WingR) WingR->SetRelativeRotation(FRotator(0, 0, FMath::Sin(Flap) * Amp + Fold));
}
