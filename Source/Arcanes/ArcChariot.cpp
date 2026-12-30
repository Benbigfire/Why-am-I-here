#include "ArcChariot.h"
#include "ArcArena.h"
#include "ArcBandits.h"
#include "ArcDynamiteCore.h"
#include "ArcFx.h"
#include "ArcGameState.h"
#include "ArcModel.h"
#include "ArcRelics.h"
#include "ArcRideCore.h"
#include "ArcRules.h"
#include "ArcShopCore.h"
#include "ArcSound.h"
#include "ArcTrain.h"
#include "ArcTrainCore.h"
#include "ArcTypes.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Net/UnrealNetwork.h"

namespace
{
	constexpr float CartHalf = 122.f; // demi-hauteur de sa capsule
	/** Les places, depuis le sol au milieu de la caisse : le cocher sur son banc, les autres debout sur le plancher. */
	const FVector CartSeats[] = { FVector(148.f, 0.f, 140.f), FVector(57.f, -43.f, 100.f), FVector(-7.f, 46.f, 100.f), FVector(-76.f, -30.f, 100.f) };
}

AArcChariot::AArcChariot()
{
	Team = EArcTeam::Monsters;
	BaseSpeed = 0.f;        // aucun coup ne le fait reculer
	bHovering = true;
	bControlImmune = true;
	bBones = true;          // le poison n'a pas de prise sur des planches
	AutoPossessAI = EAutoPossessAI::Disabled;
	SetNetUpdateFrequency(20.f);
	SetReplicateMovement(false); // sa place se calcule (PointAt) : chaque machine le pose elle-même
	UCapsuleComponent* C = GetCapsuleComponent();
	C->InitCapsuleSize(120.f, CartHalf);
	C->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Ignore);
	C->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Overlap); // les tirs
	C->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	Visual->SetRelativeLocation(FVector(0, 0, -CartHalf));
	GetCharacterMovement()->GravityScale = 0.f;
	GetCharacterMovement()->DefaultLandMovementMode = MOVE_Flying;

	Planks = CreateDefaultSubobject<UBoxComponent>(TEXT("Planches"));
	Planks->SetupAttachment(C);
	Planks->SetBoxExtent(FVector(205.f, 125.f, 62.f));
	Planks->SetRelativeLocation(FVector(0, 0, 90.f - CartHalf));
	Planks->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Planks->SetCollisionObjectType(ECC_Pawn);
	Planks->SetCollisionResponseToAllChannels(ECR_Ignore);
	Planks->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Overlap);
	Planks->SetGenerateOverlapEvents(true);
	Planks->SetCanEverAffectNavigation(false);

	Hooks[0] = CreateDefaultSubobject<USceneComponent>(TEXT("Cheval1"));
	Hooks[1] = CreateDefaultSubobject<USceneComponent>(TEXT("Cheval2"));
	for (const TObjectPtr<USceneComponent>& H : Hooks) H->SetupAttachment(C);
}

void AArcChariot::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AArcChariot, Lane);
	DOREPLIFETIME(AArcChariot, Out);
	DOREPLIFETIME(AArcChariot, Yaw);
	DOREPLIFETIME(AArcChariot, Start);
	DOREPLIFETIME(AArcChariot, Go);
	DOREPLIFETIME(AArcChariot, Coats);
}

AArcChariot* AArcChariot::Spawn(UWorld* W, const FVector& InLane, const FVector& InBoard, float TrainYaw, float InHealthMul, float InDamageMul, int32 Crew)
{
	if (!W) return nullptr;
	FVector At = InLane, On = InBoard;
	float Age = 0.f;
	if (!AArcBandit::FindLane(W, true, TrainYaw, At, On, Age)) return nullptr;
	const FVector Fwd = FRotator(0, TrainYaw, 0).Vector(), Right = FRotator(0, TrainYaw + 90.f, 0).Vector();
	const FVector Away = Right * (FVector::DotProduct(At, Right) > 0.0 ? 1.f : -1.f);
	const ArcRide::FSpot Spot = ArcRide::At(Age, ArcRide::Cart);
	const FTransform T(FRotator(0, TrainYaw, 0), At + Fwd * Spot.Along + Away * Spot.Out + FVector(0, 0, CartHalf));
	AArcChariot* C = W->SpawnActorDeferred<AArcChariot>(StaticClass(), T, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!C) return nullptr;
	C->Lane = At;
	C->Out = Away;
	C->Yaw = TrainYaw;
	C->Start = Arc::Now(W) - Age;
	C->Coats = uint8(FMath::RandRange(0, 8));
	C->HealthMul = InHealthMul;
	C->FinishSpawning(T);

	const int32 Num = FMath::Clamp(Crew, 2, int32(UE_ARRAY_COUNT(CartSeats)));
	const int32 Bomber = FMath::FRand() < 0.4f ? FMath::RandRange(1, Num - 1) : -1; // jamais plus d'un lanceur de dynamite à bord
	for (int32 i = 0; i < Num; ++i)
	{
		const EArcMonsterKind K = i == Bomber ? EArcMonsterKind::BanditDynamite : i > 0 && FMath::FRand() < 0.35f ? EArcMonsterKind::BanditFusil : EArcMonsterKind::BanditRevolver;
		// ils sautent de l'arrière vers l'avant, à un peu plus d'une seconde l'un de l'autre ; le cocher en dernier
		const float After = i == 0 ? 5.5f + 1.5f * Num : 5.5f + 1.5f * (Num - 1 - i) + FMath::FRandRange(0.f, 0.5f);
		const FVector Spread = Fwd * ((i - (Num - 1) * 0.5f) * -150.f);
		if (AArcBandit* B = AArcBandit::SpawnPassenger(*C, K, CartSeats[i], i == 0, On + Spread, After, InHealthMul, InDamageMul)) C->Riders.Add(B);
	}
	return C;
}

FVector AArcChariot::PointAt(float Ahead, const FVector& Seat) const
{
	const ArcRide::FSpot S = ArcRide::At(float(Arc::Now(this) - Start) + Ahead, ArcRide::Cart);
	const FRotator Way(0, Yaw, 0);
	return Lane + Way.Vector() * S.Along + Out * S.Out + Way.RotateVector(Seat);
}

void AArcChariot::BeginPlay()
{
	Super::BeginPlay();
	GetCharacterMovement()->SetMovementMode(MOVE_Flying);
	if (HasAuthority()) Health = MaxHealth = FMath::RoundToFloat(ArcRide::CartLife * HealthMul);
	if (GetNetMode() == NM_DedicatedServer) return;
	if (!BuildModel(TEXT("caravane")))
	{
		Part(TEXT("Cube"), FVector(0, 0, 115), FVector(3.6f, 1.7f, 0.5f), FRotator::ZeroRotator, HitClay());
		for (int32 i = 0; i < 4; ++i) Part(TEXT("Cylinder"), FVector(i < 2 ? 139 : -139, i % 2 ? 130 : -130, 65), FVector(1.3f, 1.3f, 0.12f), FRotator(0, 0, 90), HitClay() * 0.6f);
	}
	for (int32 i = 0; i < 2; ++i)
	{
		Hooks[i]->SetRelativeLocation(FVector(ArcRide::HorseAhead, i ? ArcRide::HorseSide : -ArcRide::HorseSide, -CartHalf));
		Pair[i] = UArcModel::Build(this, Hooks[i], AArcBandit::CoatModel(i ? Coats / 3 : Coats));
		if (!Pair[i]) continue;
		Pair[i]->Pose(TEXT("selle"), FRotator::ZeroRotator, FVector::ZeroVector, FVector(0.001f)); // attelé : personne sur son dos
	}
	if (Go > 0.0) OnRep_Go();
}

float AArcChariot::IncomingDamageMul(const FArcHit& Hit) const { return Hit.Element == EArcElement::Fire ? ArcRide::CartFire : 1.f; }

float AArcChariot::ReceiveHit(const FArcHit& Hit, AArcCharacterBase* Source)
{
	const float Amount = Super::ReceiveHit(Hit, Source);
	if (Hit.Element == EArcElement::Fire && !IsDead() && HasStatus(EArcStatus::Burning)) AddStatus(EArcStatus::Burning, 8.f); // le bois brûle longtemps
	return Amount;
}

void AArcChariot::OnDied(AArcCharacterBase* Killer)
{
	int32 Aboard = 0;
	const bool bNear = Arc::Now(this) - Start > ArcRide::CatchUp * 0.8f; // encore loin derrière : personne ne peut sauter
	for (const TWeakObjectPtr<AArcBandit>& R : Riders)
	{
		AArcBandit* B = R.Get();
		if (!B || B->IsDead() || !B->IsMounted()) continue;
		++Aboard;
		if (bNear && FMath::FRand() < ArcRide::CartJump) B->JumpNow();
		else B->Kill(Killer);
	}
	Go = AArcBandit::WhenLoose(GetWorld(), Lane, Out, Yaw, Start, this);
	SetLifeSpan(float(Go - Arc::Now(this)) + ArcRide::PairGap + ArcRide::LeaveTime);
	ForceNetUpdate();
	OnRep_Go();
	if (Aboard > 0 && Killer)
	{
		UArcRelicBag::PayAll(GetWorld(), ArcShop::CoinChest);
		if (AArcGameState* G = ArcRules::GS(this)) G->MulticastFeed(FString::Printf(TEXT("Chariot détruit : %d pièces"), ArcShop::CoinChest), FLinearColor(1.f, 0.8f, 0.35f));
	}
}

void AArcChariot::OnRep_Go()
{
	if (Go <= 0.0 || Broken >= 0.f) return;
	Broken = 0.f;
	Planks->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (GetNetMode() != NM_DedicatedServer) Shatter();
}

/** Des planches partout ; ce qui reste du chariot verse vers le désert. */
void AArcChariot::Shatter()
{
	BrokenAt = PointAt(0.f, FVector::ZeroVector);
	if (!ArcSound::Cue(this, TEXT("chariot_casse"), BrokenAt)) ArcSound::Play(this, EArcSfx::Boom, BrokenAt, 0.6f, 1.3f);
	AArcFx* F = AArcFx::Spawn(GetWorld(), BrokenAt, 1.6f);
	if (!F) return;
	const FVector Back = FRotator(0, Yaw, 0).Vector() * -1.f;
	const bool bFire = bAflame;
	for (int32 i = 0; i < 22; ++i)
	{
		const FVector At(FMath::FRandRange(-170.f, 170.f), FMath::FRandRange(-90.f, 90.f), FMath::FRandRange(70.f, 150.f));
		const FVector Dir = FRotator(0, FMath::FRandRange(0.f, 360.f), 0).Vector();
		const bool bLong = i % 2 == 0;
		const FLinearColor Wood = HitClay() * FMath::FRandRange(0.7f, 1.5f);
		FArcFxPart& P = F->Add(TEXT("eclat"), FRotator(0, Yaw, 0).RotateVector(At), FVector(bLong ? 0.16f : 0.12f, bLong ? 0.16f : 0.12f, bLong ? 0.75f : 0.3f), bFire && i % 3 == 0 ? FLinearColor(1.f, 0.35f, 0.05f) : Wood, bFire && i % 3 == 0 ? 1.2f : 0.05f, FMath::FRandRange(0.8f, 1.4f));
		P.Velocity = Dir * FMath::FRandRange(120.f, 420.f) + Out * 160.f + Back * FMath::FRandRange(200.f, 900.f) + FVector(0, 0, FMath::FRandRange(320.f, 760.f));
		P.Gravity = 1500.f; P.FloorZ = 5.f; P.From = 0.9f; P.Grow = 0.05f; P.To = 0.5f;
		P.Rot = FRotator(FMath::FRandRange(0.f, 180.f), FMath::FRandRange(0.f, 360.f), 0.f);
		P.Spin = FRotator(FMath::FRandRange(-600.f, 600.f), FMath::FRandRange(-300.f, 300.f), FMath::FRandRange(-600.f, 600.f));
	}
}

void AArcChariot::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (HasAuthority() && !AArcArena::IsTrain()) { Destroy(); return; }
	if (HasAuthority() && !IsDead())
	{
		if (!Riders.ContainsByPredicate([](const TWeakObjectPtr<AArcBandit>& R) { return R.IsValid(); })) { Destroy(); return; } // l'étage vient d'être vidé
		// plus personne aux rênes : il verse
		const bool bDriven = Riders.ContainsByPredicate([](const TWeakObjectPtr<AArcBandit>& R) { return R.IsValid() && !R->IsDead() && R->IsMounted(); });
		if (!bDriven) Kill(nullptr);
	}
	// sans contrôleur, un personnage d'Unreal n'avance pas, même avec une vitesse : on le pose à sa place
	if (!IsDead() && !Lane.IsZero()) SetActorLocationAndRotation(PointAt(0.f, FVector(0, 0, CartHalf)), FRotator(0, Yaw, 0));
	if (!IsDead()) bAflame = HasStatus(EArcStatus::Burning);
	if (GetNetMode() != NM_DedicatedServer) Pose(DeltaSeconds);
}

void AArcChariot::Pose(float Dt)
{
	const float T = float(FMath::Fmod(Arc::Now(this) - Start, 600.0));
	const float Pace = UArcTrain::Drive(this).SpeedAt(Arc::Now(this));
	Roll = FMath::Fmod(Roll + FMath::RadiansToDegrees(Pace / 68.f) * Dt * 0.35f, 360.f); // plus lent qu'en vrai : sinon les rayons semblent tourner à l'envers
	for (int32 i = 0; i < 2; ++i)
	{
		if (!Pair[i]) continue;
		if (Go > 0.0)
		{
			// libres, les deux chevaux gardent leur place, puis partent l'un après l'autre
			const float Since = float(Arc::Now(this) - Go) - (i ? ArcRide::PairGap : 0.f);
			if (Since > ArcRide::LeaveTime) { Pair[i]->Clear(); Pair[i] = nullptr; continue; }
			const FVector Side = FRotator(0, Yaw + 90.f, 0).Vector();
			const float Mine = (i ? 1.f : -1.f) * ArcRide::HorseSide * (FVector::DotProduct(Side, Out) > 0.0 ? 1.f : -1.f); // sa place en s'éloignant du train
			const ArcRide::FSpot L = ArcRide::Leaves(FMath::Max(0.f, Since), Mine);
			Hooks[i]->SetWorldLocationAndRotation(PointAt(0.f, FVector(ArcRide::HorseAhead + L.Along, 0.f, 0.f)) + Out * L.Out, FRotator(0, Yaw, 0));
		}
		AArcBandit::PoseGalop(*Pair[i], FMath::Frac(T * ArcGalop::Hz + (i ? 0.37f : 0.f)));
	}
	if (!Model) return;
	const ArcRide::FJolt J = ArcRide::Jolt(T);
	if (Broken < 0.f)
	{
		Model->Pose(TEXT("corps"), FRotator(-J.Pitch, 0.f, J.Roll), FVector(0, 0, J.Rise));
		static const TCHAR* const Wheels[] = { TEXT("roueAvG"), TEXT("roueAvD"), TEXT("roueArG"), TEXT("roueArD") };
		for (int32 i = 0; i < 4; ++i) Model->Pose(Wheels[i], FRotator(-Roll * (i < 2 ? 1.17f : 1.f), i == 3 ? 3.f * FMath::Sin(T * 21.f) : 0.f, 0.f)); // une roue voilée
		Model->Pose(TEXT("bache"), FRotator(5.f * FMath::Sin(T * 12.f), 0.f, 2.f * FMath::Sin(T * 7.f)));
		Model->Pose(TEXT("crane"), FRotator(-3.f * J.Pitch, 0.f, 3.f * J.Roll));
		Model->Pose(TEXT("machoire"), FRotator(-14.f * FMath::Abs(FMath::Sin(T * 9.f)), 0.f, 0.f)); // il claque des dents
		Model->Pose(TEXT("timon"), FRotator(0.6f * FMath::Sin(T * 17.f), 0.f, 0.f));
		if (HasStatus(EArcStatus::Burning) && (NextFlame -= Dt) <= 0.f)
		{
			NextFlame = 0.35f;
			AArcFx::Burst(GetWorld(), PointAt(0.f, FVector(FMath::FRandRange(-150.f, 100.f), FMath::FRandRange(-60.f, 60.f), 130.f)), 75.f, Arc::ElementColor(EArcElement::Fire), 0.45f);
		}
		return;
	}
	// la caisse pique du nez, verse vers le désert et le train la laisse ; les roues partent chacune de leur côté
	Broken += Dt;
	const float B = Broken, Tip = ArcRide::Ramp(B, 0.f, 0.4f), Gone = ArcRide::Ramp(B, 1.1f, 1.5f);
	const float Lost = 1300.f * FMath::Square(FMath::Max(0.f, B - 0.15f)), Aside = 330.f * ArcRide::Smooth(B / 0.45f);
	Visual->SetRelativeRotation(FRotator::ZeroRotator); // la base couche les morts sur le dos
	Visual->SetWorldLocation(BrokenAt + FRotator(0, Yaw, 0).Vector() * -Lost + Out * Aside);
	Visual->SetVisibility(B < 1.5f, true);
	const float Way = FVector::DotProduct(FRotator(0, Yaw + 90.f, 0).Vector(), Out) > 0.0 ? 1.f : -1.f;
	Model->Pose(TEXT("corps"), FRotator(-16.f * Tip, 0.f, Way * (38.f * Tip + 8.f * FMath::Sin(B * 20.f) * (1.f - Tip))), FVector(0, 0, -58.f * Tip + 34.f * FMath::Sin(PI * FMath::Min(1.f, B / 0.4f))), FVector(1.f - 0.999f * Gone));
	Model->Pose(TEXT("timon"), FRotator(-24.f * Tip, 14.f * Tip, 0.f), FVector::ZeroVector, FVector(1.f - 0.999f * Gone));
	Model->Pose(TEXT("renes"), FRotator::ZeroRotator, FVector::ZeroVector, FVector(0.001f));
	static const TCHAR* const Loose[] = { TEXT("roueAvG"), TEXT("roueAvD"), TEXT("roueArG"), TEXT("roueArD") };
	for (int32 i = 0; i < 4; ++i)
	{
		const float Side = i % 2 ? 1.f : -1.f, Hop = FMath::Abs(FMath::Sin(B * (5.f + i))) * 70.f * FMath::Exp(-1.6f * B);
		Model->Pose(Loose[i], FRotator(-Roll - 500.f * B, Side * 25.f * Tip, Side * 12.f * FMath::Sin(B * 9.f + i)), FVector((i < 2 ? 160.f : -60.f) * B, Side * (90.f + 40.f * i) * B, Hop), FVector(1.f - 0.999f * Gone));
	}
}
