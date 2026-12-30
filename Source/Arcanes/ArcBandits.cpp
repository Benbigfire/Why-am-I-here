#include "ArcBandits.h"
#include "ArcArena.h"
#include "ArcBagarre.h"
#include "ArcBagarreCore.h"
#include "ArcChariot.h"
#include "ArcDynamite.h"
#include "ArcDynamiteCore.h"
#include "ArcGameState.h"
#include "ArcJeuCore.h"
#include "ArcLisible.h"
#include "ArcModel.h"
#include "ArcMonsterAnim.h"
#include "ArcProjectile.h"
#include "ArcRideCore.h"
#include "ArcRules.h"
#include "ArcTrain.h"
#include "ArcTrainCore.h"
#include "ArcTypes.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"

namespace
{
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
	DOREPLIFETIME(AArcBandit, Skin);
}

const TCHAR* AArcBandit::CoatModel(int32 I) { return Coats[FMath::Abs(I) % UE_ARRAY_COUNT(Coats)]; }

namespace
{
	/** Le repère du train : vers l'avant, et vers la droite. */
	FVector RideFwd(float Yaw) { return FRotator(0, Yaw, 0).Vector(); }
	FVector RideRight(float Yaw) { return FRotator(0, Yaw + 90.f, 0).Vector(); }

	/** Tout ce qui galope à côté du train en ce moment, chevaux libres compris. */
	template <typename TDo> void EachRide(UWorld* W, TDo Do)
	{
		for (TActorIterator<AArcBandit> It(W); It; ++It) if (const FArcRide& R = It->GetRide(); !R.bCart && !R.Lane.IsZero()) Do(*It, R.Lane, R.Out, R.Start, R.Go, false);
		for (TActorIterator<AArcChariot> It(W); It; ++It) Do(*It, It->GetLane(), It->GetOut(), It->GetStart(), It->GetGo(), true);
	}
}

bool AArcBandit::FindLane(UWorld* W, bool bCart, float TrainYaw, FVector& InOutLane, FVector& InOutBoard, float& OutAge)
{
	const FVector Fwd = RideFwd(TrainYaw), Right = RideRight(TrainYaw);
	const double Now = Arc::Now(W);
	std::vector<ArcRide::FOther> All;
	EachRide(W, [&](const AActor*, const FVector& L, const FVector& Out, double Start, double Go, bool bIsCart)
	{
		if (Go > 0.0 && Now > Go + (bIsCart ? ArcRide::PairGap : 0.f) + ArcRide::Vacated) return; // sa place est libre
		All.push_back({ float(FVector::DotProduct(L, Fwd)), FVector::DotProduct(Out, Right) > 0.0 ? 1 : -1, bIsCart ? ArcRide::Cart : ArcRide::Horse, float(Now - Start) });
	});
	const float Along = float(FVector::DotProduct(InOutLane, Fwd)), Across = float(FVector::DotProduct(InOutLane, Right));
	const int32 Side = Across > 0.f ? 1 : -1;
	const float Far = ArcTrain::HalfLong - 350.f; // au-delà, il n'y a plus de wagon où sauter
	const ArcRide::FPlace P = ArcRide::Find(Along, Side, bCart ? ArcRide::Cart : ArcRide::Horse, All, -Far, Far, bCart ? 900.f : 2600.f);
	if (!P.bFound || (bCart && P.Side != Side)) return false; // un chariot reste du côté demandé, là où on le voit
	const FVector Shift = Fwd * (P.Along - Along);
	const bool bFlip = P.Side != Side;
	InOutLane += Shift - Right * (bFlip ? 2.f * Across : 0.f);
	InOutBoard += Shift - Right * (bFlip ? 2.f * float(FVector::DotProduct(InOutBoard, Right)) : 0.f);
	OutAge = P.Age;
	return true;
}

double AArcBandit::WhenLoose(UWorld* W, const FVector& InLane, const FVector& InOut, float TrainYaw, double Start, const AActor* Me)
{
	const FVector Fwd = RideFwd(TrainYaw);
	std::vector<ArcRide::FGone> Last;
	EachRide(W, [&](const AActor* Who, const FVector& L, const FVector& Out, double, double Go, bool bIsCart)
	{
		if (Who == Me || Go <= 0.0 || FVector::DotProduct(Out, InOut) < 0.0) return;
		Last.push_back({ float(FVector::DotProduct(L, Fwd)) + (bIsCart ? ArcRide::HorseAhead : 0.f), Go + (bIsCart ? ArcRide::PairGap : 0.f) });
	});
	return ArcRide::LeaveAt(Arc::Now(W), Start, float(FVector::DotProduct(InLane, Fwd)) + (Cast<AArcChariot>(Me) ? ArcRide::HorseAhead : 0.f), Last);
}

AArcBandit* AArcBandit::SpawnRider(UWorld* W, EArcMonsterKind K, const FVector& InLane, const FVector& InBoard, float TrainYaw, float InHealthMul, float InDamageMul, float Late)
{
	if (!W || !IsBandit(K)) return nullptr;
	FVector At = InLane, On = InBoard;
	float Age = 0.f;
	if (!FindLane(W, false, TrainYaw, At, On, Age)) return nullptr;
	Age -= Late;
	const float Half = Def(K).HalfHeight;
	const FVector Fwd = RideFwd(TrainYaw), Right = RideRight(TrainYaw);
	const FVector Out = Right * (FVector::DotProduct(At, Right) > 0.0 ? 1.f : -1.f);
	const ArcRide::FSpot Spot = ArcRide::At(Age, ArcRide::Horse);
	const FTransform T(FRotator(0, TrainYaw, 0), At + Fwd * Spot.Along + Out * Spot.Out + FVector(0, 0, ArcGalop::Seat + Half));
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
	B->Ride.Lane = At;
	B->Ride.Out = Out;
	B->Ride.Start = Arc::Now(W) - Age;
	B->Board = On;
	B->RideTime = FMath::FRandRange(7.f, 10.f);
	B->FinishSpawning(T);
	return B;
}

AArcBandit* AArcBandit::SpawnFromCast(UWorld* W, EArcMonsterKind K, const FVector& Ground, float Yaw, FName InSkin, float InHealthMul, float InDamageMul)
{
	if (!W || !IsBandit(K)) return nullptr;
	const FTransform T(FRotator(0, Yaw, 0), Ground + FVector(0, 0, Def(K).HalfHeight + 10.f));
	AArcBandit* B = W->SpawnActorDeferred<AArcBandit>(StaticClass(), T, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
	if (!B) return nullptr;
	B->Kind = K;
	B->HealthMul = InHealthMul;
	B->DamageMul = InDamageMul;
	B->Skin = InSkin;
	B->Pack.T = ArcPack::RollTemper(uint32(FMath::Rand()));
	B->Pack.T.Mood = ArcPack::EMood::Chasse;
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

AArcBandit* AArcBandit::SpawnPassenger(AArcChariot& InCart, EArcMonsterKind K, const FVector& InSeat, bool bDriver, const FVector& InBoard, float After, float InHealthMul, float InDamageMul)
{
	UWorld* W = InCart.GetWorld();
	const FTransform T(FRotator(0, InCart.GetYaw(), 0), InCart.PointAt(0.f, InSeat) + FVector(0, 0, Def(K).HalfHeight));
	AArcBandit* B = W->SpawnActorDeferred<AArcBandit>(StaticClass(), T, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!B) return nullptr;
	B->Kind = K;
	B->HealthMul = InHealthMul;
	B->DamageMul = InDamageMul;
	B->Pack.T = ArcPack::RollTemper(uint32(FMath::Rand()));
	B->Pack.T.Mood = ArcPack::EMood::Chasse;
	B->Ride.bOn = B->Ride.bCart = true;
	B->Ride.bDriver = bDriver;
	B->Ride.Yaw = InCart.GetYaw();
	B->Ride.Lane = InCart.GetLane();
	B->Ride.Out = InCart.GetOut();
	B->Ride.Start = InCart.GetStart();
	B->Cart = &InCart;
	B->Ride.Seat = InSeat;
	B->Board = InBoard;
	B->RideTime = After;
	B->FinishSpawning(T);
	return B;
}

bool AArcBandit::IsWindowTaken(UWorld* W, int32 Window)
{
	for (TActorIterator<AArcBandit> It(W); It; ++It)
		if (It->Ride.bWindow && !It->Ride.bDoor && !It->IsDead() && (It->Ride.bOn || It->bHovering) && FMath::Abs(It->Ride.Seat.Y - ArcTrain::WindowY(Window)) < 1.0) return true;
	return false;
}

AArcBandit* AArcBandit::SpawnAtWindow(UWorld* W, EArcMonsterKind K, int32 Window, float InHealthMul, float InDamageMul)
{
	using namespace ArcTrain;
	if (!W || !IsBandit(K) || IsWindowTaken(W, Window)) return nullptr;
	const float Y = WindowY(Window);
	const FTransform T(FRotator(0, 180.f, 0), FVector(DoorX, Y, Def(K).HalfHeight));
	AArcBandit* B = W->SpawnActorDeferred<AArcBandit>(StaticClass(), T, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!B) return nullptr;
	B->Kind = K;
	B->HealthMul = InHealthMul;
	B->DamageMul = InDamageMul;
	B->Pack.T = ArcPack::RollTemper(uint32(FMath::Rand()));
	B->Pack.T.Mood = ArcPack::EMood::Chasse;
	B->Ride.bOn = B->Ride.bCart = B->Ride.bWindow = true; // bCart : pas de cheval à lui
	B->Ride.Yaw = 90.f;
	B->Ride.Lane = FVector(-LaneX, Y, RailZ - 20.f);
	B->Ride.Out = FVector(-1, 0, 0);
	B->Ride.Seat = FVector(WindowX, Y, BenchZ);
	B->Ride.Start = Arc::Now(W);
	B->Board = FVector(-HalfWide + FMath::FRandRange(150.f, 260.f), Y, RoofZ);
	B->RideTime = FMath::FRandRange(0.9f, 2.6f);
	B->FinishSpawning(T);
	return B;
}

bool AArcBandit::IsAtDoor(const UWorld* W)
{
	for (TActorIterator<AArcBandit> It(W); It; ++It) if (It->Ride.bOn && It->Ride.bDoor && !It->IsDead()) return true;
	return false;
}

AArcBandit* AArcBandit::SpawnAtDoor(UWorld* W, EArcMonsterKind K, float InHealthMul, float InDamageMul)
{
	using namespace ArcTrain;
	if (!W || !IsBandit(K) || IsAtDoor(W)) return nullptr;
	const FTransform T(FRotator(0, 90.f, 0), FVector(ExitX, ExitIn, Def(K).HalfHeight + 4.f));
	AArcBandit* B = W->SpawnActorDeferred<AArcBandit>(StaticClass(), T, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!B) return nullptr;
	B->Kind = K;
	B->HealthMul = InHealthMul;
	B->DamageMul = InDamageMul;
	B->Pack.T = ArcPack::RollTemper(uint32(FMath::Rand()));
	B->Pack.T.Mood = ArcPack::EMood::Chasse;
	B->Ride.bOn = B->Ride.bCart = B->Ride.bWindow = B->Ride.bDoor = true;
	B->Ride.Yaw = 90.f;
	B->Ride.Lane = FVector(-LaneX, ExitOut, RailZ - 20.f);
	B->Ride.Out = FVector(-1, 0, 0);
	B->Ride.Seat = FVector(ExitX, ExitOut, 0.f);
	B->Ride.Start = Arc::Now(W);
	B->FinishSpawning(T);
	return B;
}

void AArcBandit::ClearLanes(UWorld* W)
{
	for (TActorIterator<AArcBandit> It(W); It; ++It) It->RideTime = 0.f;
}

bool AArcBandit::InWest() { return AArcArena::IsVillage() || AArcArena::IsOuest(); }

void AArcBandit::BeginPlay()
{
	bShownOn = Ride.bOn;
	if (HasAuthority()) bBare = AArcArena::IsBrawl() && !Ride.bOn && Kind != EArcMonsterKind::BanditDynamite; // avant Super : ses chiffres et son corps en dépendent
	if (HasAuthority() && InWest())
	{
		HealthMul *= ArcJeu::WestLife;
		DamageMul *= ArcJeu::WestDamage;
	}
	Super::BeginPlay();
	if (Ride.bOn) PassThrough(true);
	bHovering = Ride.bOn;
	if (Ride.bOn) GetCharacterMovement()->SetMovementMode(MOVE_Flying);
}

void AArcBandit::PassThrough(bool bPass)
{
	UCapsuleComponent* C = GetCapsuleComponent();
	C->SetCollisionResponseToChannel(ECC_WorldStatic, bPass ? ECR_Ignore : ECR_Block);
	// Overlap, pas Ignore : les tirs des héros sont de ce type-là, et ils traversaient les cavaliers sans les toucher
	C->SetCollisionResponseToChannel(ECC_WorldDynamic, bPass ? ECR_Overlap : ECR_Block);
	if (!IsDead()) C->SetCollisionResponseToChannel(ECC_Pawn, bPass ? ECR_Ignore : ECR_Block); // serrés dans un chariot, ils se repousseraient
}

void AArcBandit::Lighten()
{
	// À contre-jour, un manteau brun foncé devient une tache noire. Au train seulement : cuir plus clair, chacun selon sa couleur, et une lueur douce qui remplit l'ombre sans aucune lampe.
	// La tête, le visage et le foulard gardent leurs couleurs : c'est par eux qu'on reconnaît un bandit. Aperçu : BANDIT="2.4 2.9 1.5 .4" avec Outils/ApercuTrain/voyage.py
	const float Leather = Kind == EArcMonsterKind::BanditFusil ? 2.9f : Kind == EArcMonsterKind::BanditDynamite ? 1.5f : 2.4f;
	for (FArcTintPart& P : Tints) if (P.MID && P.MID == Model->BodyMID) { P.Base = FLinearColor(Leather, Leather, Leather); P.BaseGlow = 0.4f; }
	UMaterialInstanceDynamic* Own = UMaterialInstanceDynamic::Create(UArcModel::Clay(), this);
	if (!Own) return;
	Own->SetScalarParameterValue(TEXT("Perso"), 1.f);
	for (const TCHAR* Name : { TEXT("tete"), TEXT("visage"), TEXT("foulard") }) if (UStaticMeshComponent* C = Model->Piece(Name)) C->SetMaterial(0, Own);
	RegisterTint(Own, FLinearColor::White, 0.f);
}

void AArcBandit::BuildBody()
{
	if (GetNetMode() == NM_DedicatedServer) return;
	if ((!Skin.IsNone() && !Ride.bOn && BuildModel(*Skin.ToString())) || BuildModel(BodyOf(Kind, Ride.bOn && (!Ride.bCart || Ride.bDriver))))
	{
		RegisterTint(Model->WeaponMID, FLinearColor::White, 0.f);
		if (AArcArena::IsTrain() && (Skin.IsNone() || Ride.bOn)) Lighten();
		if (UStaticMeshComponent* Gun = bBare ? Model->Piece(TEXT("arme")) : nullptr) Gun->SetVisibility(false, true);
	}
	else if (!Model && Tints.Num() == 0)
	{
		const FLinearColor C = Def(Kind).Color;
		Part(TEXT("Cylinder"), FVector(0, 0, 65), FVector(0.6f, 0.6f, 1.2f), FRotator::ZeroRotator, C);
		Part(TEXT("Sphere"), FVector(0, 0, 140), FVector(0.5f), FRotator::ZeroRotator, C);
		Part(TEXT("Cylinder"), FVector(0, 0, 165), FVector(0.8f, 0.8f, 0.06f), FRotator::ZeroRotator, C * 0.5f);
	}
	if (Ride.bOn && !Ride.bCart && !Horse)
	{
		HorseRoot->SetRelativeLocation(FVector(0, 0, -Def(Kind).HalfHeight - ArcGalop::Seat));
		Horse = UArcModel::Build(this, HorseRoot, CoatModel(Ride.Coat));
		if (Horse) RegisterTint(Horse->BodyMID, FLinearColor::White, 0.f);
		Phase = FMath::FRand();
	}
}

void AArcBandit::OnRep_Ride()
{
	if (bShownOn == Ride.bOn) return;
	bShownOn = Ride.bOn;
	if (Ride.bOn || GetNetMode() == NM_DedicatedServer) return;
	if (!Ride.bCart || Ride.bDriver) BuildBody(); // debout : ses jambes ne sont plus autour de la selle
}

void AArcBandit::ReadAnim(ArcMAnim::FInput& In) const
{
	In.bRiding = Ride.bOn && (!Ride.bCart || Ride.bDriver);
	In.bInCart = Ride.bOn && Ride.bCart && !Ride.bDriver && !Ride.bWindow;
	In.bBare = bBare;
	if (Ride.bOn && !Ride.bCart)
	{
		const ArcGalop::FPose P = ArcGalop::At(Phase);
		In.SeatZ = P.Rise;
		In.SeatPitch = P.Trunk;
	}
	else if (Ride.bOn && !Ride.bWindow)
	{
		const ArcRide::FJolt J = ArcRide::Jolt(float(FMath::Fmod(Arc::Now(this) - Ride.Start, 600.0)));
		In.SeatZ = J.Rise + FMath::DegreesToRadians(J.Pitch) * -float(Ride.Seat.X); // l'avant et l'arrière ne sautent pas ensemble
		In.SeatPitch = J.Pitch;
	}
	if (Ride.bOn && !Ride.bWindow)
	{
		In.Twist = Twist;
		In.Speed = 0.f;
	}
	const float T = float(Arc::Now(this) - Ride.Leap);
	In.bHighBoard = Ride.bHigh;
	In.Leap = Ride.Leap > 0.0 && T < ArcRide::Board(Ride.bHigh).End() + 0.4f ? FMath::Max(0.f, T) : -1.f; // un peu après l'arrivée : il amortit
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
	bControlImmune = (Ride.bOn || bHovering) && !IsHanging();
	if (Ride.bOn && Ride.bWindow) { WaitAtWindow(Dt); return; }
	if (Ride.bOn) { RideAlong(Dt); return; }
	if (bHovering) { Leap(Dt); return; }
	if (bBare && HurlBottle(Dt)) return;
	if (Kind == EArcMonsterKind::BanditDynamite && WindupLeft <= 0.f && AttackCd <= Dt && AArcDynamite::NumLive(GetWorld()) >= ArcDyna::MaxLive) AttackCd = 0.4f + Dt;
	Super::ThinkAI(Dt);
}

bool AArcBandit::HurlBottle(float Dt)
{
	if (BottleLeft > 0.f)
	{
		AArcBricole* B = Bottle.Get();
		if (!CanAct() || !B)
		{
			// un coup l'arrête : la bouteille lui échappe, et reste par terre pour qui la veut
			BottleLeft = 0.f;
			if (B) B->Drop();
			if (AArcGameState* G = ArcRules::GS(this)) G->MulticastEraseTelegraph(BottleAt);
			return false;
		}
		Face(BottleAt, Dt, 8.f);
		if ((BottleLeft -= Dt) <= 0.f)
		{
			B->Hurl(BottleAt);
			Bottle = nullptr;
			AttackCd = FMath::Max(AttackCd, 0.8f);
		}
		return true;
	}
	if (!IsDrunk()) return false;
	if (BottleCd < 0.f) BottleCd = FMath::FRandRange(2.f, 4.5f); // pas dès la première seconde, ni tous ensemble
	BottleCd = FMath::Max(0.f, BottleCd - Dt);
	const AArcCharacterBase* T = Target.Get();
	if (BottleCd > 0.f || WindupLeft > 0.f || !CanAct() || !T || T->IsDead()) return false;
	const float Far = FVector::Dist2D(T->GetActorLocation(), GetActorLocation());
	if (Far < ArcBagarre::FoeNear || Far > ArcBagarre::FoeFar) return false;
	const FVector Off = FRotator(0, FMath::FRandRange(0.f, 360.f), 0).Vector() * FMath::FRandRange(0.f, ArcBagarre::FoeSpread) * DrunkClumsy();
	const FVector On = AArcArena::Safe(T->GetActorLocation() + T->GetVelocity() * 0.35f + Off, 30.f);
	BottleAt = ArcRules::GroundPoint(GetWorld(), On);
	Bottle = AArcBricole::Give(*this, ArcBagarre::Bouteille);
	if (!Bottle.IsValid()) return false;
	BottleCd = ArcBagarre::FoeRest * FMath::FRandRange(0.85f, 1.3f);
	BottleLeft = ArcBagarre::FoeWindup;
	Anim->ServerPlay(EArcMonsterAct::Attaque, ArcBagarre::FoeWindup);
	const float Flight = ArcDyna::FlightTime(FVector::Dist2D(GetActorLocation(), BottleAt)) * 1.25f;
	if (AArcGameState* G = ArcRules::GS(this)) G->MulticastTelegraph(BottleAt, ArcBagarre::FoeRadius, ArcBagarre::FoeWindup + ArcBagarre::Late + Flight);
	return true;
}

void AArcBandit::RideAlong(float Dt)
{
	const FArcMonsterDef& D = Def(Kind);
	const float RideAge = float(Arc::Now(this) - Ride.Start);
	AttackCd -= Dt;
	const FVector Fwd = RideFwd(Ride.Yaw);
	const FVector Up(0, 0, D.HalfHeight);
	FVector Next;
	if (!Ride.bCart)
	{
		const ArcRide::FSpot S = ArcRide::At(RideAge + 0.1f, ArcRide::Horse);
		Next = Ride.Lane + Fwd * S.Along + Ride.Out * S.Out + Up + FVector(0, 0, ArcGalop::Seat);
	}
	else if (Cart.IsValid()) Next = Cart->PointAt(0.1f, Ride.Seat) + Up;
	else { StartLeap(); return; }
	UCharacterMovementComponent* M = GetCharacterMovement();
	if (M->MovementMode != MOVE_Flying) M->SetMovementMode(MOVE_Flying);
	M->Velocity = ((Next - GetActorLocation()) / ArcRide::CatchTime(GetWorld()->GetDeltaSeconds(), 0.1f)).GetClampedToMaxSize(12000.f);
	if (!Ride.bCart || Ride.bDriver) SetActorRotation(FRotator(0, Ride.Yaw, 0));

	if (!CanAct())
	{
		if (WindupLeft > 0.f) OnStaggered();
		return;
	}
	if (!Target.IsValid() || Target->IsDead() || Target->IsOverboard() || FMath::FRand() < Dt * 0.4f) Target = FindTarget();
	AArcCharacterBase* T = Target.Get();
	float Want = 0.f;
	if (T) Want = FMath::Clamp(FMath::FindDeltaAngleDegrees(Ride.Yaw, float((T->GetActorLocation() - GetActorLocation()).Rotation().Yaw)), -110.f, 110.f);
	if (Ride.bDriver) Want *= 0.35f; // il regarde la route, surtout
	Twist = FMath::FInterpTo(Twist, Want, Dt, 7.f);
	if (Ride.bCart && !Ride.bDriver)
	{
		SetActorRotation(FRotator(0, Ride.Yaw + Twist, 0)); // debout, il se tourne tout entier
	}

	if (WindupLeft > 0.f)
	{
		WindupLeft -= Dt;
		if (WindupLeft <= 0.f)
		{
			PerformAttack();
			AttackCd = D.Cooldown * Pack.T.Cooldown * (Ride.bCart ? 1.5f : 1.f); // à plusieurs dans le chariot, chacun tire moins souvent
		}
		return;
	}
	if (RideAge < ArcRide::Settled || !T) return;
	if (RideAge > ArcRide::CatchUp + RideTime && ShotsLeft <= 0)
	{
		StartLeap();
		return;
	}
	if (Ride.bDriver) return; // les mains prises
	const bool bFull = Kind == EArcMonsterKind::BanditDynamite && AArcDynamite::NumLive(GetWorld()) >= ArcDyna::MaxLive;
	if (AttackCd <= 0.f && !bFull && FVector::Dist2D(T->GetActorLocation(), GetActorLocation()) < D.Range + 250.f)
	{
		WindupLeft = WindupTotal = D.Windup;
		Anim->ServerPlay(EArcMonsterAct::Attaque, D.Windup);
		LockedTarget = T->GetActorLocation();
	}
}

void AArcBandit::LeaveDoor()
{
	const float Age = float(Arc::Now(this) - Ride.Start);
	const FVector Up(0, 0, Def(Kind).HalfHeight + 4.f);
	UCharacterMovementComponent* M = GetCharacterMovement();
	if (Age >= ArcRide::DoorTime)
	{
		// dehors : à partir d'ici, un bandit à pied comme un autre
		Ride.bOn = false;
		bHovering = false;
		PassThrough(false);
		M->StopMovementImmediately();
		SetActorLocation(Ride.Seat + Up, false, nullptr, ETeleportType::TeleportPhysics);
		M->SetMovementMode(MOVE_Falling);
		AttackCd = FMath::Max(AttackCd, 0.6f);
		ForceNetUpdate();
		return;
	}
	const FVector Next(Ride.Seat.X, FMath::Lerp(double(ArcTrain::ExitIn), Ride.Seat.Y, double(ArcRide::FromDoor(Age + 0.1f))), Ride.Seat.Z);
	if (M->MovementMode != MOVE_Flying) M->SetMovementMode(MOVE_Flying);
	M->Velocity = ((Next + Up - GetActorLocation()) / ArcRide::CatchTime(GetWorld()->GetDeltaSeconds(), 0.1f)).GetClampedToMaxSize(2000.f);
	SetActorRotation(FRotator(0, 90.f, 0));
}

void AArcBandit::WaitAtWindow(float Dt)
{
	if (Ride.bDoor) { LeaveDoor(); return; }
	const float Age = float(Arc::Now(this) - Ride.Start);
	const FVector Up(0, 0, Def(Kind).HalfHeight), From(ArcTrain::DoorX, Ride.Seat.Y, 0.f);
	const ArcRide::FStep S = ArcRide::ToWindow(Age + 0.1f);
	const FVector Next(FMath::Lerp(From.X, Ride.Seat.X, S.Walk), Ride.Seat.Y, FMath::Lerp(From.Z, Ride.Seat.Z, S.Step));
	UCharacterMovementComponent* M = GetCharacterMovement();
	if (M->MovementMode != MOVE_Flying) M->SetMovementMode(MOVE_Flying);
	M->Velocity = ((Next + Up - GetActorLocation()) / ArcRide::CatchTime(GetWorld()->GetDeltaSeconds(), 0.1f)).GetClampedToMaxSize(2000.f);
	// il guette dehors, d'un côté puis de l'autre
	SetActorRotation(FRotator(0, 180.f + (Age > ArcRide::WindowWalk ? 32.f * FMath::Sin((Age - ArcRide::WindowWalk) * 1.9f) : 0.f), 0));
	if (!CanAct() || Age < ArcRide::WindowWalk) return;
	double Gap = 1e9;
	for (TActorIterator<AArcCharacterBase> It(GetWorld()); It; ++It)
		if (It->GetTeam() == EArcTeam::Heroes && !It->IsDead() && !It->IsOverboard()) Gap = FMath::Min(Gap, FMath::Abs(It->GetActorLocation().Y - Ride.Seat.Y));
	if (Gap < ArcRide::WindowSoon) RideTime -= Dt;
	if (RideTime <= 0.f || Age > ArcRide::WindowLong) StartLeap();
}

void AArcBandit::JumpNow()
{
	if (Ride.bOn && !IsDead()) StartLeap();
}

void AArcBandit::StartLeap()
{
	if (Ride.bDoor) return; // il sort par la porte, à pied
	const FArcMonsterDef& D = Def(Kind);
	WindupLeft = 0.f;
	ShotsLeft = 0;
	// où il va tomber : un endroit libre du wagon, à la hauteur demandée
	const FVector Right = RideRight(Ride.Yaw);
	const float Side = FVector::DotProduct(Ride.Out, Right) > 0.0 ? 1.f : -1.f, Want = float(Board.Z);
	const FVector Here = RideFwd(Ride.Yaw) * FVector::DotProduct(GetActorLocation(), RideFwd(Ride.Yaw));
	FVector On = AArcArena::Safe(FVector(Board.X, Board.Y, Want), D.Radius + 15.f);
	const float Top = AArcArena::FloorHeight(FVector(On.X, On.Y, Want));
	Board = FVector(On.X, On.Y, Top + D.HalfHeight + 4.f);
	Ride.bHigh = Top - GetFeetZ() > ArcRide::HighFrom;
	// il monte au bord en face de là, ou en face de lui si c'est le même wagon
	FVector Mouth = RideFwd(Ride.Yaw) * FMath::Lerp(FVector::DotProduct(On, RideFwd(Ride.Yaw)), FVector::DotProduct(Here, RideFwd(Ride.Yaw)), 0.35);
	Mouth += Right * Side * (ArcTrain::HalfWide + (Ride.bHigh ? ArcRide::HangOut : -ArcRide::ToeIn));
	if (FMath::Abs(AArcArena::FloorHeight(FVector(Mouth.X, Mouth.Y, Want) - Right * Side * 60.f) - Top) > 30.f) // ce n'est pas le même dessus : droit sur sa place
		Mouth = On + Right * (Side * (ArcTrain::HalfWide + (Ride.bHigh ? ArcRide::HangOut : -ArcRide::ToeIn)) - FVector::DotProduct(On, Right));
	Edge = FVector(Mouth.X, Mouth.Y, Top + D.HalfHeight + 4.f - (Ride.bHigh ? ArcRide::HangLow : 0.f));

	LeapFrom = GetActorLocation();
	Ride.bOn = false;
	Ride.Leap = Arc::Now(this);
	if (!Ride.bCart) Ride.Go = WhenLoose(GetWorld(), Ride.Lane, Ride.Out, Ride.Yaw, Ride.Start, this);
	Twist = 0.f;
	Cart = nullptr;
	ForceNetUpdate();
	OnRep_Ride();
	if (AArcGameState* G = ArcRules::GS(this)) G->MulticastTelegraph(FVector(Board.X, Board.Y, Top), 90.f, ArcRide::Board(Ride.bHigh).End()); // on voit où il va arriver
}

bool AArcBandit::IsHanging() const { return bHovering && !Ride.bOn && ArcRide::Hangs(float(Arc::Now(this) - Ride.Leap), Ride.bHigh); }

void AArcBandit::OnStaggered()
{
	Super::OnStaggered();
	if (HasAuthority() && !IsDead() && IsHanging()) Kill(LastHitBy.Get());
}

void AArcBandit::Leap(float Dt)
{
	const float T = float(Arc::Now(this) - Ride.Leap);
	UCharacterMovementComponent* M = GetCharacterMovement();
	if (T >= ArcRide::Board(Ride.bHigh).End())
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
	const ArcRide::FLeap L = ArcRide::LeapAt(T + 0.05f, Ride.bHigh);
	FVector Next = FMath::Lerp(LeapFrom, Edge, L.Reach);
	if (Ride.bWindow) // par l'ouverture, pas à travers le mur
	{
		const ArcRide::FOut O = ArcRide::FromWindow(T + 0.05f);
		Next = FVector(FMath::Lerp(LeapFrom.X, Edge.X, O.Out), FMath::Lerp(LeapFrom.Y, Edge.Y, O.Rise), FMath::Lerp(LeapFrom.Z, Edge.Z, O.Rise) + O.Lob - L.Lob);
	}
	Next += FVector((Board.X - Edge.X) * L.In, (Board.Y - Edge.Y) * L.In, (Board.Z - Edge.Z) * L.Up + L.Lob);
	M->Velocity = ((Next - GetActorLocation()) / ArcRide::CatchTime(GetWorld()->GetDeltaSeconds(), 0.05f)).GetClampedToMaxSize(4000.f);
	SetActorRotation(FRotator(0, (-Ride.Out).Rotation().Yaw, 0));
}

void AArcBandit::Shoot(float SpreadDeg)
{
	const AArcCharacterBase* T = Target.Get();
	if (!T) return;
	const FArcMonsterDef& D = Def(Kind);
	FArcAbility A;
	A.Id = TEXT("balle");
	A.Damage = D.Damage;
	A.Speed = D.ProjSpeed;
	A.Size = D.ProjSize;
	A.Life = Kind == EArcMonsterKind::BanditFusil ? 0.5f : 1.6f;
	A.Color = ArcLisible::Danger;
	const FVector Me = GetActorLocation() + FVector(0, 0, 15.f);
	FVector Dir = T->GetActorLocation() + T->GetVelocity() * ArcJeu::Lead(float(FVector::Dist2D(T->GetActorLocation(), Me)), D.ProjSpeed, InWest() ? ArcJeu::WestAim : 0.f) - Me;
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
	if (BottleLeft > 0.f) if (AArcGameState* G = ArcRules::GS(this)) G->MulticastEraseTelegraph(BottleAt); // sa bouteille tombe d'elle-même
	BottleLeft = 0.f;
	if (!Ride.bCart && !Ride.Lane.IsZero()) // son cheval continue seul, puis s'en va
	{
		if (Ride.Go <= 0.0) Ride.Go = WhenLoose(GetWorld(), Ride.Lane, Ride.Out, Ride.Yaw, Ride.Start, this);
		SetLifeSpan(FMath::Max(2.5f, float(Ride.Go - Arc::Now(this)) + ArcRide::LeaveTime));
		ForceNetUpdate();
	}
	if (!Ride.bOn && !bHovering) return;
	if (Ride.bDoor) // il tombe devant la porte, pas du train
	{
		Ride.bOn = bHovering = false;
		PassThrough(false);
		SetActorLocation(Ride.Seat + FVector(0, 0, Def(Kind).HalfHeight + 4.f), false, nullptr, ETeleportType::TeleportPhysics);
		GetCharacterMovement()->SetMovementMode(MOVE_Falling);
		ForceNetUpdate();
		return;
	}
	// tombé de cheval, du chariot ou du bord : le train le laisse derrière
	bHovering = false;
	bOverboard = true;
	PassThrough(true);
	UCharacterMovementComponent* M = GetCharacterMovement();
	M->SetMovementMode(MOVE_Falling);
	M->Velocity = RideFwd(Ride.Yaw) * -650.f + Ride.Out * 260.f + FVector(0, 0, 420.f);
}

void AArcBandit::Tick(float DeltaSeconds)
{
	Phase = FMath::Frac(Phase + ArcGalop::Hz * DeltaSeconds);
	Super::Tick(DeltaSeconds);
	UCharacterMovementComponent* M = GetCharacterMovement();
	if (!HasAuthority() && bHovering && !Ride.bOn && Arc::Now(this) > Ride.Leap + ArcRide::Board(Ride.bHigh).End())
	{
		bHovering = false;
		PassThrough(false);
	}
	if (HasAuthority() && IsDead() && bOverboard && GetFeetZ() < Ride.Lane.Z + 10.f && M->MovementMode != MOVE_Flying)
	{
		// il a touché le sable : il glisse derrière le train au lieu de s'y enfoncer
		M->SetMovementMode(MOVE_Flying);
		M->Velocity = RideFwd(Ride.Yaw) * -1800.f + FVector(Ride.Out) * 200.f;
	}
	if (GetNetMode() == NM_DedicatedServer) return;
	if (Horse) PoseHorse();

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

void AArcBandit::PoseHorse()
{
	if (Ride.Go > 0.0 || !Ride.bOn || IsDead())
	{
		// sans cavalier : sa place et son départ se calculent, chaque machine le voit au même endroit
		const double Now = Arc::Now(this);
		const float Since = Ride.Go > 0.0 ? float(Now - Ride.Go) : 0.f;
		if (Since > ArcRide::LeaveTime) { Horse->Clear(); Horse = nullptr; return; }
		const ArcRide::FSpot S = ArcRide::At(float(Now - Ride.Start), ArcRide::Horse), L = ArcRide::Leaves(FMath::Max(0.f, Since));
		HorseRoot->SetWorldLocationAndRotation(Ride.Lane + RideFwd(Ride.Yaw) * (S.Along + L.Along) + Ride.Out * (S.Out + L.Out), FRotator(0, Ride.Yaw, 0));
	}
	PoseGalop(*Horse, Phase);
}

void AArcBandit::PoseGalop(UArcModel& Mount, float At)
{
	const ArcGalop::FPose P = ArcGalop::At(At);
	// les angles d'ArcGalop penchent vers l'avant ; ceux d'Unreal lèvent le nez
	Mount.Pose(TEXT("corps"), FRotator(-P.Trunk, 0, 0), FVector(0, 0, P.Rise));
	Mount.Pose(TEXT("cou"), FRotator(-P.Neck, 0, 0));
	Mount.Pose(TEXT("tete"), FRotator(-P.Head, 0, 0));
	Mount.Pose(TEXT("machoire"), FRotator(-P.Jaw, 0, 0));
	Mount.Pose(TEXT("oreilleL"), FRotator(-P.Ear, 0, 0));
	Mount.Pose(TEXT("oreilleR"), FRotator(-P.Ear, 0, 0));
	Mount.Pose(TEXT("queue"), FRotator(-P.Tail, 0, 0));
	Mount.Pose(TEXT("queue2"), FRotator(-P.Tail2, P.Tail2Yaw, 0));
	static const TCHAR* const Hips[] = { TEXT("avantL"), TEXT("avantR"), TEXT("arriereL"), TEXT("arriereR") };
	static const TCHAR* const Knees[] = { TEXT("avantL2"), TEXT("avantR2"), TEXT("arriereL2"), TEXT("arriereR2") };
	for (int32 i = 0; i < 4; ++i)
	{
		Mount.Pose(Hips[i], FRotator(-P.Legs[i].Hip, 0, 0));
		Mount.Pose(Knees[i], FRotator(-P.Legs[i].Knee, 0, 0));
	}
}
