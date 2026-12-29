#include "ArcBandits.h"
#include "ArcArena.h"
#include "ArcDynamite.h"
#include "ArcDynamiteCore.h"
#include "ArcGameState.h"
#include "ArcLisible.h"
#include "ArcModel.h"
#include "ArcMonsterAnim.h"
#include "ArcProjectile.h"
#include "ArcRules.h"
#include "ArcTypes.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Net/UnrealNetwork.h"

namespace
{
	constexpr float RiderCatchUp = 2.4f;      // il rattrape le train
	constexpr float CatchFrom = 2600.f;  // de cette distance
	constexpr float BoardTime = 0.75f;
	constexpr float LeftBehind = 900.f;      // vitesse à laquelle un cheval seul se laisse distancer
	const TCHAR* const Coats[] = { TEXT("cheval_bai"), TEXT("cheval_creme"), TEXT("cheval_noir") };

	const TCHAR* BodyOf(EArcMonsterKind K, bool bSaddle)
	{
		switch (K)
		{
		case EArcMonsterKind::BanditFusil: return bSaddle ? TEXT("bandit_fusil_selle") : TEXT("bandit_fusil");
		case EArcMonsterKind::BanditDynamite: return bSaddle ? TEXT("bandit_dynamite_selle") : TEXT("bandit_dynamite");
		default: return bSaddle ? TEXT("bandit_revolver_selle") : TEXT("bandit_revolver");
		}
	}
}

AArcBandit::AArcBandit()
{
	HorseRoot = CreateDefaultSubobject<USceneComponent>(TEXT("Cheval"));
	HorseRoot->SetupAttachment(GetCapsuleComponent());
}

void AArcBandit::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AArcBandit, Ride);
	DOREPLIFETIME(AArcBandit, Twist);
	DOREPLIFETIME(AArcBandit, bBare);
}

AArcBandit* AArcBandit::SpawnRider(UWorld* W, EArcMonsterKind K, const FVector& InLane, const FVector& InBoard, float TrainYaw, float InHealthMul, float InDamageMul)
{
	if (!W || !IsBandit(K)) return nullptr;
	const float Half = Def(K).HalfHeight;
	const FVector Seat = InLane + FVector(0, 0, ArcGalop::Seat + Half);
	const FTransform T(FRotator(0, TrainYaw, 0), Seat - FRotator(0, TrainYaw, 0).Vector() * CatchFrom);
	AArcBandit* B = W->SpawnActorDeferred<AArcBandit>(StaticClass(), T, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!B) return nullptr;
	B->Kind = K;
	B->HealthMul = InHealthMul;
	B->DamageMul = InDamageMul;
	B->Pack.T = ArcPack::RollTemper(uint32(FMath::Rand()));
	B->Pack.T.Mood = ArcPack::EMood::Chasse;
	B->Ride.bOn = true;
	B->Ride.Yaw = TrainYaw;
	B->Ride.Coat = uint8(FMath::RandRange(0, int32(UE_ARRAY_COUNT(Coats)) - 1));
	B->Lane = Seat;
	const FVector On = AArcArena::Safe(InBoard, Def(K).Radius + 15.f);
	B->Board = FVector(On.X, On.Y, AArcArena::FloorHeight(On) + Half + 4.f);
	B->RideTime = FMath::FRandRange(7.f, 10.f);
	B->FinishSpawning(T);
	return B;
}

const FArcMonsterDef& AArcBandit::Own() const
{
	if (!bBare) return Def(Kind);
	// un par espèce : le gros du tromblon cogne plus fort et plus lentement
	auto Fists = [](EArcMonsterKind K, float Damage, float Cooldown, float Windup, float Speed)
	{
		FArcMonsterDef D = Def(K);
		D.Name = TEXT("Bagarreur");
		D.bRanged = false;
		D.Range = 125.f;
		D.Damage = Damage;
		D.Cooldown = Cooldown;
		D.Windup = Windup;
		D.Speed = Speed;
		return D;
	};
	static const FArcMonsterDef Small = Fists(EArcMonsterKind::BanditRevolver, 9.f, 1.3f, 0.42f, 430.f);
	static const FArcMonsterDef Big = Fists(EArcMonsterKind::BanditFusil, 14.f, 1.9f, 0.6f, 370.f);
	return Kind == EArcMonsterKind::BanditFusil ? Big : Small;
}

void AArcBandit::ClearLanes(UWorld* W)
{
	for (TActorIterator<AArcBandit> It(W); It; ++It) It->RideTime = 0.f;
}

void AArcBandit::BeginPlay()
{
	bShownOn = Ride.bOn;
	if (HasAuthority()) bBare = AArcArena::IsBrawl() && !Ride.bOn && Kind != EArcMonsterKind::BanditDynamite; // avant Super : ses chiffres et son corps en dépendent
	Super::BeginPlay();
	if (Ride.bOn) PassThrough(true);
	bHovering = Ride.bOn;
	if (Ride.bOn) GetCharacterMovement()->SetMovementMode(MOVE_Flying);
}

void AArcBandit::PassThrough(bool bPass)
{
	const ECollisionResponse R = bPass ? ECR_Ignore : ECR_Block;
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_WorldStatic, R);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_WorldDynamic, R);
}

void AArcBandit::BuildBody()
{
	if (GetNetMode() == NM_DedicatedServer) return;
	if (BuildModel(BodyOf(Kind, Ride.bOn)))
	{
		RegisterTint(Model->WeaponMID, FLinearColor::White, 0.f);
		if (UStaticMeshComponent* Gun = bBare ? Model->Piece(TEXT("arme")) : nullptr) Gun->SetVisibility(false, true);
	}
	else if (!Model && Tints.Num() == 0)
	{
		const FLinearColor C = Def(Kind).Color;
		Part(TEXT("Cylinder"), FVector(0, 0, 65), FVector(0.6f, 0.6f, 1.2f), FRotator::ZeroRotator, C);
		Part(TEXT("Sphere"), FVector(0, 0, 140), FVector(0.5f), FRotator::ZeroRotator, C);
		Part(TEXT("Cylinder"), FVector(0, 0, 165), FVector(0.8f, 0.8f, 0.06f), FRotator::ZeroRotator, C * 0.5f);
	}
	if (Ride.bOn && !Horse)
	{
		HorseRoot->SetRelativeLocation(FVector(0, 0, -Def(Kind).HalfHeight - ArcGalop::Seat));
		Horse = UArcModel::Build(this, HorseRoot, Coats[Ride.Coat % UE_ARRAY_COUNT(Coats)]);
		if (Horse) RegisterTint(Horse->BodyMID, FLinearColor::White, 0.f);
		Phase = FMath::FRand();
	}
}

void AArcBandit::OnRep_Ride()
{
	if (bShownOn == Ride.bOn) return;
	bShownOn = Ride.bOn;
	if (Ride.bOn || GetNetMode() == NM_DedicatedServer) return;
	BuildBody(); // debout : ses jambes ne sont plus autour de la selle
	DropHorse();
}

void AArcBandit::DropHorse()
{
	if (!Horse || HorseGone >= 0.f) return;
	HorseGone = 0.f;
	HorseAt = HorseRoot->GetComponentLocation();
}

void AArcBandit::ReadAnim(ArcMAnim::FInput& In) const
{
	In.bRiding = Ride.bOn;
	In.bBare = bBare;
	if (Ride.bOn)
	{
		const ArcGalop::FPose P = ArcGalop::At(Phase);
		In.SeatZ = P.Rise;
		In.SeatPitch = P.Trunk;
		In.Twist = Twist;
		In.Speed = 0.f;
	}
	const float K = float(Arc::Now(this) - Ride.Leap) / BoardTime;
	In.Leap = Ride.Leap > 0.0 && K < 1.4f ? FMath::Max(0.f, K) : -1.f; // au-delà de 1 : il amortit
}

bool AArcBandit::FillPack()
{
	if (Ride.bOn || bHovering) return false; // il suit le train, pas la horde
	return Super::FillPack();
}

void AArcBandit::ThinkAI(float Dt)
{
	// deuxième balle du revolver
	if (ShotsLeft > 0)
	{
		NextShot -= Dt;
		if (!CanAct() || !Target.IsValid() || Target->IsDead()) ShotsLeft = 0;
		else if (NextShot <= 0.f) { --ShotsLeft; NextShot = 0.2f; Shoot(5.f); }
	}
	bControlImmune = Ride.bOn || bHovering;
	if (Ride.bOn) { RideAlong(Dt); return; }
	if (bHovering) { Leap(Dt); return; }
	if (Kind == EArcMonsterKind::BanditDynamite && WindupLeft <= 0.f && AttackCd <= Dt && AArcDynamite::NumLive(GetWorld()) >= ArcDyna::MaxLive) AttackCd = 0.4f + Dt;
	Super::ThinkAI(Dt);
}

void AArcBandit::RideAlong(float Dt)
{
	const FArcMonsterDef& D = Def(Kind);
	RideAge += Dt;
	AttackCd -= Dt;
	const FVector Fwd = FRotator(0, Ride.Yaw, 0).Vector();
	// il rattrape le train, puis avance et recule un peu le long du wagon
	auto Spot = [&](float T)
	{
		const float K = 1.f - FMath::Clamp(T / RiderCatchUp, 0.f, 1.f);
		const float Settled = FMath::Clamp((T - RiderCatchUp) / 1.5f, 0.f, 1.f);
		return Lane - Fwd * (CatchFrom * K * K) + Fwd * (110.f * FMath::Sin((T - RiderCatchUp) * 1.1f) * Settled);
	};
	UCharacterMovementComponent* M = GetCharacterMovement();
	if (M->MovementMode != MOVE_Flying) M->SetMovementMode(MOVE_Flying);
	M->Velocity = ((Spot(RideAge + 0.1f) - GetActorLocation()) / 0.1f).GetClampedToMaxSize(4000.f);
	SetActorRotation(FRotator(0, Ride.Yaw, 0));

	if (!CanAct())
	{
		if (WindupLeft > 0.f) OnStaggered();
		return;
	}
	if (!Target.IsValid() || Target->IsDead() || FMath::FRand() < Dt * 0.4f) Target = FindTarget();
	AArcCharacterBase* T = Target.Get();
	float Want = 0.f;
	if (T) Want = FMath::Clamp(FMath::FindDeltaAngleDegrees(Ride.Yaw, float((T->GetActorLocation() - GetActorLocation()).Rotation().Yaw)), -110.f, 110.f);
	Twist = FMath::FInterpTo(Twist, Want, Dt, 7.f);

	if (WindupLeft > 0.f)
	{
		WindupLeft -= Dt;
		if (WindupLeft <= 0.f)
		{
			PerformAttack();
			AttackCd = D.Cooldown * Pack.T.Cooldown;
		}
		return;
	}
	if (RideAge < RiderCatchUp || !T) return;
	if (RideAge > RiderCatchUp + RideTime && ShotsLeft <= 0)
	{
		LeapFrom = GetActorLocation();
		Ride.bOn = false;
		Ride.Leap = Arc::Now(this);
		Twist = 0.f;
		ForceNetUpdate();
		OnRep_Ride();
		if (AArcGameState* G = ArcRules::GS(this)) G->MulticastTelegraph(FVector(Board.X, Board.Y, Board.Z - D.HalfHeight), 90.f, BoardTime); // on voit où il va tomber
		return;
	}
	const bool bFull = Kind == EArcMonsterKind::BanditDynamite && AArcDynamite::NumLive(GetWorld()) >= ArcDyna::MaxLive;
	if (AttackCd <= 0.f && !bFull && FVector::Dist2D(T->GetActorLocation(), GetActorLocation()) < D.Range + 250.f)
	{
		WindupLeft = WindupTotal = D.Windup;
		Anim->ServerPlay(EArcMonsterAct::Attaque, D.Windup);
		LockedTarget = T->GetActorLocation();
	}
}

void AArcBandit::Leap(float Dt)
{
	const float K = float(Arc::Now(this) - Ride.Leap) / BoardTime;
	UCharacterMovementComponent* M = GetCharacterMovement();
	if (K >= 1.f)
	{
		bHovering = false;
		PassThrough(false);
		M->StopMovementImmediately();
		SetActorLocation(Board, false, nullptr, ETeleportType::TeleportPhysics);
		M->SetMovementMode(MOVE_Falling); // le sol le reprend à l'image suivante
		AttackCd = FMath::Max(AttackCd, 0.9f);
		return;
	}
	if (M->MovementMode != MOVE_Flying) M->SetMovementMode(MOVE_Flying);
	const float To = FMath::Min(1.f, K + 0.05f / BoardTime);
	const FVector Next = FMath::Lerp(LeapFrom, Board, To) + FVector(0, 0, ArcDyna::Lob(To, 190.f));
	M->Velocity = ((Next - GetActorLocation()) / 0.05f).GetClampedToMaxSize(4000.f);
	SetActorRotation(FRotator(0, (Board - LeapFrom).Rotation().Yaw, 0));
}

void AArcBandit::Shoot(float SpreadDeg)
{
	const AArcCharacterBase* T = Target.Get();
	if (!T) return;
	const FArcMonsterDef& D = Def(Kind);
	FArcAbility A;
	A.Id = TEXT("monstre");
	A.Damage = D.Damage;
	A.Speed = D.ProjSpeed;
	A.Size = D.ProjSize;
	A.Life = Kind == EArcMonsterKind::BanditFusil ? 0.5f : 1.6f;
	A.Color = ArcLisible::Danger;
	const FVector Me = GetActorLocation() + FVector(0, 0, 15.f);
	FVector Dir = T->GetActorLocation() + T->GetVelocity() * 0.12f - Me;
	if (FMath::Abs(Dir.Z) < 110.f) Dir.Z = 0.f; // il ne vise en hauteur que pour un héros sur le toit
	Dir = Dir.GetSafeNormal().RotateAngleAxis(SpreadDeg, FVector::UpVector);
	AArcProjectile::Launch(GetWorld(), A, Me + Dir * (D.Radius + 45.f), Dir, this, 1.f);
}

void AArcBandit::PerformAttack()
{
	if (bBare) { Super::PerformAttack(); return; } // un coup de poing : la mêlée ordinaire
	const FArcMonsterDef& D = Def(Kind);
	const AArcCharacterBase* T = Target.Get();
	if (!T) return;
	switch (Kind)
	{
	case EArcMonsterKind::BanditFusil:
		for (int32 i = -2; i <= 2; ++i) Shoot(i * 8.f + FMath::FRandRange(-2.f, 2.f));
		break;
	case EArcMonsterKind::BanditDynamite:
	{
		if (AArcDynamite::NumLive(GetWorld()) >= ArcDyna::MaxLive) return;
		const FVector Off = FRotator(0, FMath::FRandRange(0.f, 360.f), 0).Vector() * FMath::FRandRange(0.f, 90.f);
		FVector To = T->GetActorLocation() + T->GetVelocity() * 0.35f + Off;
		if (!Ride.bOn) To = GetActorLocation() + (To - GetActorLocation()).GetClampedToMaxSize2D(D.Range);
		To = AArcArena::Safe(To, 60.f); // toujours là où un héros peut aller la chercher
		AArcDynamite::Throw(GetWorld(), GetActorLocation() + GetActorRightVector() * 40.f + FVector(0, 0, 80.f), To, this, D.Damage);
		break;
	}
	default:
		Shoot(-3.f);
		ShotsLeft = 1;
		NextShot = 0.2f;
		break;
	}
}

void AArcBandit::OnDied(AArcCharacterBase* Killer)
{
	Super::OnDied(Killer);
	if (!Ride.bOn && !bHovering) return;
	// tombé de cheval : le train le laisse derrière
	const FVector Fwd = FRotator(0, Ride.Yaw, 0).Vector();
	bHovering = false;
	PassThrough(true);
	UCharacterMovementComponent* M = GetCharacterMovement();
	M->SetMovementMode(MOVE_Falling);
	M->Velocity = Fwd * -650.f + FVector(0, 0, 420.f);
}

void AArcBandit::Tick(float DeltaSeconds)
{
	Phase = FMath::Frac(Phase + ArcGalop::Hz * DeltaSeconds);
	Super::Tick(DeltaSeconds);
	UCharacterMovementComponent* M = GetCharacterMovement();
	if (!HasAuthority() && bHovering && !Ride.bOn && Arc::Now(this) > Ride.Leap + BoardTime)
	{
		bHovering = false;
		PassThrough(false);
	}
	if (HasAuthority() && IsDead() && !Lane.IsZero() && Ride.bOn && GetActorLocation().Z < Lane.Z - ArcGalop::Seat && M->MovementMode != MOVE_Flying)
	{
		// il a touché le sable : il glisse derrière le train au lieu de s'y enfoncer
		const FVector V = M->Velocity;
		M->SetMovementMode(MOVE_Flying);
		M->Velocity = FVector(V.X, V.Y, 0.f);
	}
	if (GetNetMode() == NM_DedicatedServer) return;
	if (IsDead()) DropHorse();
	if (Horse) PoseHorse(DeltaSeconds);

	if (!Model) return;
	// le chapeau et le foulard ne sont pas dans les poses communes à tous les monstres
	const float T = float(GetWorld()->GetTimeSeconds()) + float(GetUniqueID() % 17u);
	const float Wind = Ride.bOn ? 1.f : FMath::Clamp(float(GetVelocity().Size2D()) / 400.f, 0.f, 1.f);
	Model->Pose(TEXT("foulard"), FRotator(Wind * (6.f + 7.f * FMath::Sin(T * 13.f)), 0.f, Wind * 8.f * FMath::Sin(T * 9.f)));
	if (IsDead())
	{
		HatAge += DeltaSeconds;
		const float K = FMath::Clamp(HatAge / 0.9f, 0.f, 1.f); // il saute et retombe à côté
		Model->Pose(TEXT("chapeau"), FRotator(300.f * K, 80.f * K, 0.f), FVector(-30.f * K, 25.f * K, ArcDyna::Lob(K, 90.f) - 10.f * K));
	}
	else Model->Pose(TEXT("chapeau"), FRotator(Wind * 5.f * FMath::Sin(T * 11.f), 0.f, 0.f), FVector(0, 0, Wind * 3.f * FMath::Abs(FMath::Sin(T * 11.f))));
}

void AArcBandit::PoseHorse(float Dt)
{
	if (HorseGone >= 0.f)
	{
		HorseGone += Dt;
		if (HorseGone > 3.2f) { Horse->Clear(); Horse = nullptr; return; }
		const FRotator Way(0, Ride.Yaw, 0);
		HorseAt -= Way.Vector() * LeftBehind * FMath::Min(1.f, HorseGone * 1.5f) * Dt;
		HorseRoot->SetWorldLocationAndRotation(HorseAt, Way);
	}
	const ArcGalop::FPose P = ArcGalop::At(Phase);
	// les angles d'ArcGalop penchent vers l'avant ; ceux d'Unreal lèvent le nez
	Horse->Pose(TEXT("corps"), FRotator(-P.Trunk, 0, 0), FVector(0, 0, P.Rise));
	Horse->Pose(TEXT("cou"), FRotator(-P.Neck, 0, 0));
	Horse->Pose(TEXT("tete"), FRotator(-P.Head, 0, 0));
	Horse->Pose(TEXT("machoire"), FRotator(-P.Jaw, 0, 0));
	Horse->Pose(TEXT("oreilleL"), FRotator(-P.Ear, 0, 0));
	Horse->Pose(TEXT("oreilleR"), FRotator(-P.Ear, 0, 0));
	Horse->Pose(TEXT("queue"), FRotator(-P.Tail, 0, 0));
	Horse->Pose(TEXT("queue2"), FRotator(-P.Tail2, P.Tail2Yaw, 0));
	static const TCHAR* const Hips[] = { TEXT("avantL"), TEXT("avantR"), TEXT("arriereL"), TEXT("arriereR") };
	static const TCHAR* const Knees[] = { TEXT("avantL2"), TEXT("avantR2"), TEXT("arriereL2"), TEXT("arriereR2") };
	for (int32 i = 0; i < 4; ++i)
	{
		Horse->Pose(Hips[i], FRotator(-P.Legs[i].Hip, 0, 0));
		Horse->Pose(Knees[i], FRotator(-P.Legs[i].Knee, 0, 0));
	}
}
