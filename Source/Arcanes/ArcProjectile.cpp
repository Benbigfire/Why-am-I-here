#include "ArcProjectile.h"
#include "ArcSound.h"
#include "ArcAim.h"
#include "ArcCharacterBase.h"
#include "ArcRules.h"
#include "ArcWater.h"
#include "ArcGameState.h"
#include "EngineUtils.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Net/UnrealNetwork.h"

AArcProjectile::AArcProjectile()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	SetReplicateMovement(true);
	SetNetUpdateFrequency(30.f);

	Sphere = CreateDefaultSubobject<USphereComponent>(TEXT("Sphere"));
	RootComponent = Sphere;
	Sphere->InitSphereRadius(15.f);
	Sphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Sphere->SetCollisionObjectType(ECC_WorldDynamic);
	Sphere->SetCollisionResponseToAllChannels(ECR_Ignore);
	Sphere->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
	Sphere->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	Sphere->SetGenerateOverlapEvents(true);
	Sphere->SetCanEverAffectNavigation(false);

	Move = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("Move"));
	Move->UpdatedComponent = Sphere;
	Move->InitialSpeed = 3000.f;
	Move->MaxSpeed = 6000.f;
	Move->bRotationFollowsVelocity = true;
	Move->ProjectileGravityScale = 0.f;
	Move->bShouldBounce = false;

	LookRoot = CreateDefaultSubobject<USceneComponent>(TEXT("Look"));
	LookRoot->SetupAttachment(Sphere);
}

void AArcProjectile::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AArcProjectile, Color);
	DOREPLIFETIME(AArcProjectile, Size);
	DOREPLIFETIME(AArcProjectile, Speed);
	DOREPLIFETIME(AArcProjectile, Look);
	DOREPLIFETIME(AArcProjectile, Element);
}

AArcProjectile* AArcProjectile::Launch(UWorld* W, const FArcAbility& Ab, const FVector& From, const FVector& Dir, AArcCharacterBase* Src, float InDamageScale, bool bInIgnite, AArcCharacterBase* AimTarget, float BendDegPerSec)
{
	if (!W) return nullptr;
	const FTransform T(Dir.Rotation(), From);
	AArcProjectile* P = W->SpawnActorDeferred<AArcProjectile>(AArcProjectile::StaticClass(), T, Src, Src, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!P) return nullptr;
	P->Ability = Ab;
	P->DamageScale = InDamageScale;
	P->bIgnite = bInIgnite;
	P->BouncesLeft = Ab.Bounces;
	P->Source = Src;
	P->BendTarget = AimTarget;
	P->BendRate = BendDegPerSec;
	P->SourceTeam = Src ? Src->GetTeam() : EArcTeam::Neutral;
	P->Color = bInIgnite ? Arc::ElementColor(EArcElement::Fire) : Ab.Color;
	P->Size = Ab.Size;
	P->Speed = Ab.Speed;
	P->Element = Ab.Element;
	if (Ab.bArrow) P->Look = EArcProjLook::Arrow;
	else if (Ab.Element == EArcElement::Fire && Ab.Size >= 40.f) P->Look = EArcProjLook::Fireball;
	else if (Ab.bHeavy && Ab.Size >= 35.f) P->Look = EArcProjLook::Hammer;
	else if (Ab.Element == EArcElement::Poison) P->Look = EArcProjLook::Spit;
	P->Sphere->SetSphereRadius(FMath::Clamp(Ab.Size * 0.8f, 10.f, 60.f));
	P->Move->InitialSpeed = Ab.Speed;
	P->Move->MaxSpeed = Ab.Speed * 1.5f;
	P->Move->ProjectileGravityScale = Ab.Gravity;
	if (Src) P->Sphere->IgnoreActorWhenMoving(Src, true);
	P->FinishSpawning(T);
	P->SetLifeSpan(Ab.Life);
	return P;
}

void AArcProjectile::BeginPlay()
{
	Super::BeginPlay();
	if (HasAuthority())
	{
		Sphere->OnComponentBeginOverlap.AddDynamic(this, &AArcProjectile::OnOverlap);
		Sphere->OnComponentHit.AddDynamic(this, &AArcProjectile::OnBlock);
	}
	else
	{
		Move->Velocity = GetActorForwardVector() * Speed;
	}
	BuildLook();
	switch (Look)
	{
	case EArcProjLook::Arrow: ArcSound::Play(this, EArcSfx::Arrow, GetActorLocation(), 0.8f); break;
	case EArcProjLook::Fireball: ArcSound::Play(this, EArcSfx::Whoosh, GetActorLocation(), 1.f); break;
	case EArcProjLook::Orb: ArcSound::Play(this, EArcSfx::Zap, GetActorLocation(), 0.5f); break;
	default: ArcSound::Play(this, EArcSfx::Whoosh, GetActorLocation(), 0.6f); break;
	}
}

void AArcProjectile::BuildLook()
{
	if (GetNetMode() == NM_DedicatedServer) return;
	const float S = Size / 50.f;
	switch (Look)
	{
	case EArcProjLook::Arrow:
	{
		// Une flèche lisible vue de haut : longue hampe, pointe, empennage.
		const float L = 1.3f + Size / 20.f; // longueur en mètres
		Arc::AddPart(this, LookRoot, TEXT("Cylinder"), FVector(0, 0, 0), FVector(0.07f, 0.07f, L), FRotator(-90, 0, 0), FLinearColor(0.55f, 0.4f, 0.22f), 0.3f);
		Arc::AddPart(this, LookRoot, TEXT("Cone"), FVector(L * 50.f + 12.f, 0, 0), FVector(0.22f, 0.22f, 0.35f), FRotator(-90, 0, 0), Color, 6.f);
		Arc::AddPart(this, LookRoot, TEXT("Cube"), FVector(-L * 50.f + 10.f, 0, 0), FVector(0.3f, 0.02f, 0.18f), FRotator::ZeroRotator, Color, 2.f);
		Arc::AddPart(this, LookRoot, TEXT("Cube"), FVector(-L * 50.f + 10.f, 0, 0), FVector(0.3f, 0.18f, 0.02f), FRotator::ZeroRotator, Color, 2.f);
		break;
	}
	case EArcProjLook::Fireball:
		Arc::AddPart(this, LookRoot, TEXT("Sphere"), FVector::ZeroVector, FVector(S * 2.f), FRotator::ZeroRotator, FLinearColor(1.f, 0.3f, 0.02f), 12.f);
		Arc::AddPart(this, LookRoot, TEXT("Sphere"), FVector(8, 0, 0), FVector(S * 1.3f), FRotator::ZeroRotator, FLinearColor(1.f, 0.85f, 0.3f), 25.f);
		for (int32 i = 0; i < 6; ++i)
		{
			const float A = i * PI / 3.f;
			Arc::AddPart(this, LookRoot, TEXT("Cone"), FVector(-S * 40.f, FMath::Cos(A) * S * 40.f, FMath::Sin(A) * S * 40.f), FVector(S * 0.8f, S * 0.8f, S * 2.f),
				FRotator(90, 0, 0), FLinearColor(1.f, 0.45f, 0.05f), 10.f);
		}
		break;
	case EArcProjLook::Hammer:
		Arc::AddPart(this, LookRoot, TEXT("Cube"), FVector(0, 0, 0), FVector(S * 0.9f, S * 1.6f, S * 0.9f), FRotator::ZeroRotator, Color, 1.5f);
		Arc::AddPart(this, LookRoot, TEXT("Cylinder"), FVector(-S * 60.f, 0, 0), FVector(0.12f, 0.12f, S * 1.4f), FRotator(-90, 0, 0), FLinearColor(0.35f, 0.25f, 0.15f), 0.f);
		break;
	case EArcProjLook::Spit:
		Arc::AddPart(this, LookRoot, TEXT("Sphere"), FVector::ZeroVector, FVector(S * 1.6f, S * 1.2f, S * 1.2f), FRotator::ZeroRotator, Color, 5.f);
		break;
	default:
		Arc::AddPart(this, LookRoot, TEXT("Sphere"), FVector::ZeroVector, FVector(S * 1.8f), FRotator::ZeroRotator, Color, 10.f);
		Arc::AddPart(this, LookRoot, TEXT("Sphere"), FVector::ZeroVector, FVector(S * 1.1f), FRotator::ZeroRotator, FLinearColor::LerpUsingHSV(Color, FLinearColor::White, 0.6f), 20.f);
		break;
	}

	// traînée : sphères qui suivent avec du retard
	const int32 NTrail = Look == EArcProjLook::Arrow ? 3 : 6;
	for (int32 i = 0; i < NTrail; ++i)
	{
		const float K = 1.f - float(i + 1) / (NTrail + 1);
		const float TS = (Look == EArcProjLook::Arrow ? 0.12f : S * 1.4f) * K;
		UStaticMeshComponent* C = Arc::AddPart(this, LookRoot, TEXT("Sphere"), FVector::ZeroVector, FVector(TS), FRotator::ZeroRotator, Color, 8.f * K);
		C->SetUsingAbsoluteLocation(true);
		C->SetCastShadow(false);
		C->SetWorldLocation(GetActorLocation());
		Trail.Add(C);
	}

	Light = NewObject<UPointLightComponent>(this);
	Light->SetupAttachment(LookRoot);
	Light->SetIntensityUnits(ELightUnits::Candelas);
	Light->SetIntensity(Look == EArcProjLook::Fireball ? 200.f : (Look == EArcProjLook::Arrow ? 10.f : 50.f));
	Light->SetAttenuationRadius(Look == EArcProjLook::Fireball ? 1200.f : 500.f);
	Light->SetLightColor(Color);
	Light->SetCastShadows(false);
	Light->RegisterComponent();
}

void AArcProjectile::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (GetNetMode() != NM_DedicatedServer)
	{
		HistAccum += DeltaSeconds;
		if (HistAccum > 0.016f)
		{
			HistAccum = 0.f;
			History.Insert(GetActorLocation(), 0);
			if (History.Num() > 24) History.SetNum(24);
		}
		for (int32 i = 0; i < Trail.Num(); ++i)
		{
			const int32 Idx = FMath::Min(History.Num() - 1, (i + 1) * 2);
			if (Idx >= 0 && Trail[i]) Trail[i]->SetWorldLocation(History[Idx]);
		}
		if (Look == EArcProjLook::Hammer)
		{
			Spin += DeltaSeconds * 900.f;
			LookRoot->SetRelativeRotation(FRotator(-Spin, 0, 0));
		}
		else if (Look == EArcProjLook::Fireball && Light)
		{
			Light->SetIntensity(170.f + 60.f * FMath::Sin(GetGameTimeSinceCreation() * 25.f));
		}
	}

	if (!HasAuthority() || bDone) return;
	if (AArcCharacterBase* T = BendRate > 0.f ? BendTarget.Get() : nullptr)
	{
		if (T->IsDead() || AlreadyHit.Num() > 0) BendTarget.Reset();
		else
		{
			const FVector To = ArcAim::LeadPoint(GetActorLocation(), T->GetActorLocation(), T->GetVelocity(), Speed, FArcAimTuning().Lead);
			Move->Velocity = ArcAim::Bend(Move->Velocity, GetActorLocation(), To, BendRate * DeltaSeconds);
		}
	}
	// L'eau arrête les projectiles : c'est là que le froid gèle et que la foudre électrifie.
	if (AArcWater* Wt = AArcWater::FindAt(GetWorld(), GetActorLocation()))
	{
		if (GetActorLocation().Z < Wt->SurfaceZ + 15.f)
		{
			Impact(FVector(GetActorLocation().X, GetActorLocation().Y, Wt->SurfaceZ));
		}
	}
}

void AArcProjectile::LifeSpanExpired()
{
	if (HasAuthority() && !bDone && (Ability.ExplodeRadius > 0.f || Ability.bLeaveZone))
	{
		Impact(ArcRules::GroundPoint(GetWorld(), GetActorLocation()));
		return;
	}
	Super::LifeSpanExpired();
}

void AArcProjectile::OnOverlap(UPrimitiveComponent* OverlappedComp, AActor* Other, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (bDone) return;
	AArcCharacterBase* C = Cast<AArcCharacterBase>(Other);
	if (!C || C == Source.Get() || C->IsDead()) return;
	if (SourceTeam != EArcTeam::Neutral && C->GetTeam() == SourceTeam) return;
	if (AlreadyHit.Contains(C)) return;
	HitCharacter(C);
}

void AArcProjectile::OnBlock(UPrimitiveComponent* HitComp, AActor* Other, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit)
{
	if (bDone) return;
	Impact(Hit.ImpactPoint);
}

void AArcProjectile::HitCharacter(AArcCharacterBase* C)
{
	AlreadyHit.Add(C);
	AArcCharacterBase* Src = Source.Get();

	if (Ability.ExplodeRadius > 0.f)
	{
		FArcHit H;
		H.Damage = Ability.Damage * DamageScale;
		H.bProjectile = true;
		H.From = GetActorLocation();
		C->ReceiveHit(H, Src);
		Impact(C->GetActorLocation());
		return;
	}

	FArcHit H;
	H.Damage = Ability.Damage * DamageScale;
	H.Element = bIgnite ? EArcElement::Fire : Ability.Element;
	H.bProjectile = true;
	H.bHeavy = Ability.bHeavy;
	H.Stun = Ability.Stun;
	H.Bleed = Ability.Bleed;
	H.Push = Ability.Push;
	H.Mark = Ability.Mark;
	H.From = GetActorLocation() - GetVelocity().GetSafeNormal() * 200.f;
	C->ReceiveHit(H, Src);
	if (bIgnite) C->ApplyElement(EArcElement::Oil, Src);

	if (AArcGameState* GS = ArcRules::GS(this))
	{
		GS->MulticastBurst(GetActorLocation(), FMath::Max(60.f, Size * 2.5f), Color);
	}

	if (BouncesLeft > 0)
	{
		// rebondit vers l'ennemi le plus proche pas encore touché
		AArcCharacterBase* Best = nullptr;
		float BestD = 1400.f;
		for (TActorIterator<AArcCharacterBase> It(GetWorld()); It; ++It)
		{
			AArcCharacterBase* O = *It;
			if (O->IsDead() || AlreadyHit.Contains(O) || O == Src) continue;
			if (SourceTeam != EArcTeam::Neutral && O->GetTeam() == SourceTeam) continue;
			const float D = FVector::Dist(O->GetActorLocation(), C->GetActorLocation());
			if (D < BestD) { BestD = D; Best = O; }
		}
		if (Best)
		{
			--BouncesLeft;
			const FVector Dir = (Best->GetActorLocation() - GetActorLocation()).GetSafeNormal();
			Move->Velocity = Dir * Speed;
			SetActorRotation(Dir.Rotation());
			return;
		}
	}
	if (!Ability.bPierce)
	{
		Impact(GetActorLocation());
	}
}

void AArcProjectile::Impact(const FVector& Loc)
{
	if (bDone) return;
	bDone = true;
	UWorld* W = GetWorld();
	AArcCharacterBase* Src = Source.Get();
	const EArcElement El = bIgnite ? EArcElement::Fire : Ability.Element;

	if (Ability.ExplodeRadius > 0.f)
	{
		ArcRules::Explode(W, Loc, Ability.ExplodeRadius, Ability.ExplodeDamage * DamageScale, El, Src, Ability.Stun);
	}
	else
	{
		ArcRules::ElementAt(W, Loc, 160.f, Ability.Element, Src, Ability.Damage * DamageScale);
		if (AArcGameState* GS = ArcRules::GS(this))
		{
			GS->MulticastBurst(Loc, FMath::Max(50.f, Size * 2.f), Color);
		}
	}
	if (Ability.bLeaveZone)
	{
		FArcZoneSpec Z;
		Z.Kind = Ability.LeaveKind;
		Z.Radius = Ability.LeaveRadius;
		Z.Duration = Ability.LeaveDuration;
		Z.Dps = Ability.LeaveDps;
		Z.Element = Ability.LeaveKind == EArcZoneKind::Fire ? EArcElement::Fire : EArcElement::None;
		ArcRules::SpawnZone(W, Loc, Z, Src);
	}
	if (bIgnite)
	{
		ArcRules::ElementAt(W, Loc, 200.f, EArcElement::Fire, Src, Ability.Damage);
	}
	Destroy();
}
