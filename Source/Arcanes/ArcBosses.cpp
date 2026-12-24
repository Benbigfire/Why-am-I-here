#include "ArcBosses.h"
#include "ArcMonsterAnim.h"
#include "ArcStatusComponent.h"
#include "ArcProjectile.h"
#include "ArcRules.h"
#include "ArcArena.h"
#include "ArcWater.h"
#include "ArcZone.h"
#include "ArcGameState.h"
#include "ArcFx.h"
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
	return bSurfaced ? 1.f : 0.2f;
}

void AArcBossOctopus::SetSurfaced(bool b)
{
	if (bSurfaced == b) return;
	bSurfaced = b;
	KilledThisDive = 0;
	PhaseLeft = b ? 7.f : 11.f;
	if (AArcGameState* GS = ArcRules::GS(this))
	{
		GS->MulticastSplash(GetActorLocation(), 700.f);
		if (b) GS->MulticastText(GetActorLocation() + FVector(0, 0, 500), TEXT("Elle fait surface !"), FLinearColor(1.f, 0.85f, 0.3f), true);
	}
}

void AArcBossOctopus::OnTentacleKilled()
{
	if (!HasAuthority() || IsDead()) return;
	FArcHit H;
	H.Damage = MaxHealth * 0.035f;
	H.bDot = true;
	const float Saved = Armor;
	Health = FMath::Max(1.f, Health - H.Damage);
	(void)Saved;
	if (AArcGameState* GS = ArcRules::GS(this))
	{
		GS->MulticastText(GetActorLocation() + FVector(0, 0, 450), FString::Printf(TEXT("%d"), int32(H.Damage)), FLinearColor(1.f, 0.6f, 0.9f), true);
	}
	++KilledThisDive;
	if (!bSurfaced && KilledThisDive >= 2) SetSurfaced(true);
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
	if (AArcGameState* GS = ArcRules::GS(this))
	{
		GS->MulticastTelegraph(Best, 220.f, 1.0f, FLinearColor(0.6f, 0.15f, 0.8f));
	}
	const float HM = HealthMul;
	const float DM = DamageMul;
	FTimerHandle T;
	W->GetTimerManager().SetTimer(T, FTimerDelegate::CreateWeakLambda(this, [this, Best, HM, DM]()
	{
		if (IsDead()) return;
		const FArcMonsterDef& D = Def(EArcMonsterKind::Tentacule);
		AArcMonster* Tm = SpawnMonster(GetWorld(), EArcMonsterKind::Tentacule, Best + FVector(0, 0, -D.HalfHeight - 10.f + 120.f), HM * 0.25f, DM);
		if (AArcGameState* GS = ArcRules::GS(this)) GS->MulticastSplash(Best, 260.f);
		// ceux qui étaient juste au-dessus sont projetés
		for (AArcCharacterBase* C : ArcRules::CharactersIn(GetWorld(), Best, 220.f))
		{
			if (!IsEnemyOf(C)) continue;
			FArcHit H;
			H.Damage = 18.f * DM;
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
	const float Rage = 1.f + (1.f - GetHealthPct()) * 0.8f;

	int32 Alive = 0;
	for (TActorIterator<AArcMonster> It(GetWorld()); It; ++It)
	{
		if (!It->IsDead() && !It->IsServant() && It->Kind == EArcMonsterKind::Tentacule) ++Alive;
	}

	if (TentacleCd <= 0.f)
	{
		TentacleCd = (bSurfaced ? 6.f : 4.f) / Rage;
		const int32 N = FMath::Min(1 + Heroes.Num() / 2 + (GetHealthPct() < 0.5f ? 1 : 0), 7 - Alive);
		if (N > 0) Anim->ServerPlay(EArcMonsterAct::PieuvreInvoque, 1.f);
		for (int32 i = 0; i < N; ++i) SummonTentacle(Heroes[FMath::RandRange(0, Heroes.Num() - 1)]);
	}

	if (InkCd <= 0.f)
	{
		InkCd = 16.f;
		Anim->ServerPlay(EArcMonsterAct::PieuvreEncre, 0.f);
		// l'encre ne se mélange pas à l'eau : elle retombe au sec, sous les héros, et l'eau devient l'abri
		for (AArcCharacterBase* T : Heroes)
		{
			FArcZoneSpec Z;
			Z.Kind = EArcZoneKind::Toxic;
			Z.Element = EArcElement::Poison;
			Z.Radius = 240.f;
			Z.Duration = 7.f;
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
			SpitCd = 1.4f / Rage;
			Anim->ServerPlay(EArcMonsterAct::PieuvreCrache, 0.f);
			AArcCharacterBase* T = Heroes[FMath::RandRange(0, Heroes.Num() - 1)];
			FArcAbility A;
			A.Id = TEXT("encre");
			A.Damage = 16.f;
			A.Speed = 1200.f;
			A.Size = 45.f;
			A.Element = EArcElement::Poison;
			A.Life = 4.f;
			A.Color = FLinearColor(0.25f, 0.6f, 0.1f);
			A.bLeaveZone = true; A.LeaveKind = EArcZoneKind::Toxic; A.LeaveRadius = 260; A.LeaveDuration = 7;
			const FVector From = GetActorLocation() + FVector(0, 0, 150);
			FVector Dir = T->GetActorLocation() - From;
			Dir.Z = 0;
			for (int32 i = -1; i <= 1; ++i)
			{
				AArcProjectile::Launch(GetWorld(), A, From + Dir.GetSafeNormal() * 300.f - FVector(0, 0, 150), Dir.GetSafeNormal().RotateAngleAxis(i * 12.f, FVector::UpVector), this, 1.f);
			}
		}
	}

	if (AddsCd <= 0.f)
	{
		AddsCd = 20.f;
		const AArcWater* Home = AArcWater::FindAt(GetWorld(), GetActorLocation());
		for (int32 i = 0; i < 2; ++i)
		{
			for (TActorIterator<AArcWater> It(GetWorld()); It; ++It)
			{
				if (FMath::FRand() < 0.3f && !It->IsDeep() && (!Home || It->Group == Home->Group))
				{
					SpawnMonster(GetWorld(), FMath::RandBool() ? EArcMonsterKind::Mutant : EArcMonsterKind::Anguille, It->RandomPoint(), HealthMul * 0.12f, DamageMul);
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
	if (State == EArcDragonState::Ground) return HasStatus(EArcStatus::Frozen) ? 1.3f : 1.f;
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
		P = AArcArena::Safe(P, 230.f);
		if (AArcWater::FindAt(GetWorld(), P)) continue;
		return ArcRules::GroundPoint(GetWorld(), FVector(P.X, P.Y, 1200.f));
	}
	return AArcArena::BossSpot(); // toujours dégagé
}

void AArcBossDragon::BreathLine()
{
	TArray<AArcCharacterBase*> Heroes;
	for (TActorIterator<AArcCharacterBase> It(GetWorld()); It; ++It)
	{
		if (!It->IsDead() && It->GetTeam() == EArcTeam::Heroes && !It->IsServant()) Heroes.Add(*It);
	}
	if (Heroes.Num() == 0) return;
	AArcCharacterBase* T = Heroes[FMath::RandRange(0, Heroes.Num() - 1)];
	FVector Dir = GetVelocity().GetSafeNormal2D();
	if (Dir.IsNearlyZero()) Dir = FVector(1, 0, 0);
	const FVector Mid = T->GetActorLocation();
	const FVector A = ArcRules::GroundPoint(GetWorld(), Mid - Dir * 700.f);
	const FVector B = ArcRules::GroundPoint(GetWorld(), Mid + Dir * 700.f);
	WindupLeft = WindupTotal = 1.3f;
	Anim->ServerPlay(EArcMonsterAct::DragonSouffleCiel, 1.3f);
	if (AArcGameState* GS = ArcRules::GS(this))
	{
		GS->MulticastTelegraphLine(A, B, 340.f, 1.3f);
	}
	const float DM = DamageMul;
	FTimerHandle H;
	GetWorld()->GetTimerManager().SetTimer(H, FTimerDelegate::CreateWeakLambda(this, [this, A, B, DM]()
	{
		if (IsDead()) return;
		AArcGameState* GS = ArcRules::GS(this);
		for (int32 i = 0; i <= 5; ++i)
		{
			const FVector P = FMath::Lerp(A, B, i / 5.f);
			if (GS)
			{
				GS->MulticastBeam(GetActorLocation() + GetActorForwardVector() * 400.f, P, FLinearColor(1.f, 0.4f, 0.05f), false);
			}
			FArcZoneSpec Z;
			Z.Kind = EArcZoneKind::Fire;
			Z.Radius = 220.f;
			Z.Duration = 5.f;
			Z.Dps = 16.f * DM;
			Z.Element = EArcElement::Fire;
			ArcRules::SpawnZone(GetWorld(), P, Z, this); // avant l'explosion, qui sécherait la flaque censée l'arrêter
			ArcRules::Explode(GetWorld(), P, 260.f, 22.f * DM, EArcElement::Fire, this, 0.f);
		}
	}), 1.3f, false);
}

void AArcBossDragon::GroundAttack()
{
	AArcGameState* GS = ArcRules::GS(this);
	UWorld* W = GetWorld();
	const FVector Fwd = GetActorForwardVector();
	const FVector Here = ArcRules::GroundPoint(W, GetActorLocation());
	const int32 Which = GroundAtkIndex++ % 3;
	const float DM = DamageMul;
	WindupLeft = WindupTotal = Which == 0 ? 0.7f : Which == 1 ? 0.9f : 1.f; // pour l'animation
	Anim->ServerPlay(Which == 0 ? EArcMonsterAct::DragonMorsure : Which == 1 ? EArcMonsterAct::DragonQueue : EArcMonsterAct::DragonSouffleSol, WindupTotal);

	if (Which == 0)
	{
		// morsure devant
		const FVector P = Here + Fwd * 420.f;
		if (GS) GS->MulticastTelegraph(P, 330.f, 0.7f);
		FTimerHandle H;
		W->GetTimerManager().SetTimer(H, FTimerDelegate::CreateWeakLambda(this, [this, P, DM]()
		{
			if (!CanAct()) return;
			for (AArcCharacterBase* C : ArcRules::CharactersIn(GetWorld(), P, 330.f))
			{
				if (!IsEnemyOf(C)) continue;
				FArcHit Hh; Hh.Damage = 38.f * DM; Hh.bHeavy = true; Hh.Push = 600.f; Hh.From = GetActorLocation();
				C->ReceiveHit(Hh, this);
			}
			if (AArcGameState* G = ArcRules::GS(this)) G->MulticastBurst(P, 200.f, FLinearColor(1.f, 0.8f, 0.6f));
		}), 0.7f, false);
	}
	else if (Which == 1)
	{
		// coup de queue circulaire
		if (GS) GS->MulticastTelegraph(Here, 620.f, 0.9f);
		FTimerHandle H;
		W->GetTimerManager().SetTimer(H, FTimerDelegate::CreateWeakLambda(this, [this, Here, DM]()
		{
			if (!CanAct()) return;
			for (AArcCharacterBase* C : ArcRules::CharactersIn(GetWorld(), Here, 620.f))
			{
				if (!IsEnemyOf(C)) continue;
				FArcHit Hh; Hh.Damage = 26.f * DM; Hh.Push = 750.f; Hh.Stun = 0.25f; Hh.From = Here;
				C->ReceiveHit(Hh, this);
			}
			if (AArcGameState* G = ArcRules::GS(this)) G->MulticastRing(Here, 680.f, FLinearColor(0.9f, 0.5f, 0.3f));
		}), 0.9f, false);
	}
	else
	{
		// souffle de feu en cône
		const FVector A = Here + Fwd * 200.f;
		const FVector B = Here + Fwd * 1300.f;
		if (GS) GS->MulticastTelegraphLine(A, B, 500.f, 1.0f);
		FTimerHandle H;
		W->GetTimerManager().SetTimer(H, FTimerDelegate::CreateWeakLambda(this, [this, A, B, DM]()
		{
			if (!CanAct()) return;
			AArcGameState* G = ArcRules::GS(this);
			// le feu au sol avant l'explosion, qui sécherait la flaque censée l'arrêter
			FArcZoneSpec Z;
			Z.Kind = EArcZoneKind::Fire; Z.Radius = 260.f; Z.Duration = 4.f; Z.Dps = 14.f * DM; Z.Element = EArcElement::Fire;
			ArcRules::SpawnZone(GetWorld(), (A + B) * 0.5f, Z, this);
			ArcRules::SpawnZone(GetWorld(), B, Z, this);
			for (int32 i = 0; i <= 4; ++i)
			{
				const FVector P = FMath::Lerp(A, B, i / 4.f);
				if (G) G->MulticastBurst(P + FVector(0, 0, 60), 160.f + i * 40.f, FLinearColor(1.f, 0.35f, 0.04f));
				ArcRules::Explode(GetWorld(), P, 200.f + i * 40.f, 24.f * DM, EArcElement::Fire, this, 0.f);
			}
		}), 1.0f, false);
	}
}

void AArcBossDragon::ThinkAI(float Dt)
{
	UWorld* W = GetWorld();
	AArcGameState* GS = ArcRules::GS(this);
	StateTime += Dt;
	AddsCd -= Dt;
	WindupLeft = FMath::Max(0.f, WindupLeft - Dt);
	// il tourne au-dessus de sa salle, pas de toute la tour
	const FVector Nest = AArcArena::BossSpot();
	const float SkyZ = Nest.Z + 1500.f;
	const float Half = Def(Kind).HalfHeight;

	if (AddsCd <= 0.f)
	{
		AddsCd = 22.f;
		for (int32 i = 0; i < 3; ++i)
		{
			SpawnMonster(W, EArcMonsterKind::Follet, AArcArena::Safe(Nest + FVector(FMath::FRandRange(-1100.f, 1100.f), FMath::FRandRange(-1100.f, 1100.f), 300.f), 40.f), 1.f, DamageMul);
		}
	}

	switch (State)
	{
	case EArcDragonState::Sky:
	{
		Orbit += Dt * 0.45f;
		FlyTowards(FVector(Nest.X + FMath::Cos(Orbit) * 950.f, Nest.Y + FMath::Sin(Orbit) * 950.f, SkyZ), 1300.f);
		BreathCd -= Dt;
		if (BreathCd <= 0.f)
		{
			BreathCd = FMath::FRandRange(2.8f, 4.2f) * (GetHealthPct() < 0.5f ? 0.7f : 1.f);
			BreathLine();
		}
		NextLand -= Dt;
		if (NextLand <= 0.f)
		{
			LandPoint = PickLanding();
			State = EArcDragonState::Diving;
			StateTime = 0.f;
			if (GS)
			{
				GS->MulticastTelegraph(LandPoint, 600.f, 1.8f);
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
			GroundAtkCd = 2.f; // le temps d'accourir
			for (AArcCharacterBase* C : ArcRules::CharactersIn(W, LandPoint, 600.f))
			{
				if (!IsEnemyOf(C)) continue;
				FArcHit H; H.Damage = 40.f * DamageMul; H.Push = 1100.f; H.Stun = 0.5f; H.From = LandPoint; H.bHeavy = true;
				C->ReceiveHit(H, this);
			}
			if (GS)
			{
				GS->MulticastRing(LandPoint, 750.f, FLinearColor(0.9f, 0.55f, 0.3f));
				GS->MulticastBurst(LandPoint, 380.f, FLinearColor(0.6f, 0.45f, 0.3f));
			}
		}
		break;
	}
	case EArcDragonState::Ground:
	{
		// reste posé ; gelé ou étourdi, il ne peut pas repartir
		if (CanAct()) StateTime += 0.f; else StateTime -= Dt;
		const FVector Goal = LandPoint + FVector(0, 0, Half + 5.f);
		GetCharacterMovement()->MaxFlySpeed = 200.f;
		if (FVector::Dist(GetActorLocation(), Goal) > 60.f) AddMovementInput((Goal - GetActorLocation()).GetSafeNormal(), 0.5f);
		if (AArcCharacterBase* T = FindTarget()) Face(T->GetActorLocation(), Dt, 2.f);
		GroundAtkCd -= Dt;
		if (GroundAtkCd <= 0.f && CanAct())
		{
			GroundAtkCd = GetHealthPct() < 0.5f ? 2.2f : 2.8f;
			GroundAttack();
		}
		if (StateTime > 14.f)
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
			NextLand = FMath::FRandRange(7.f, 12.f);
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
