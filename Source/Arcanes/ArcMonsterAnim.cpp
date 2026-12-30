#include "ArcMonsterAnim.h"
#include "ArcBandits.h"
#include "ArcBosses.h"
#include "ArcMicacael.h"
#include "ArcForgeron.h"
#include "ArcPeintures.h"
#include "ArcMonster.h"
#include "ArcRules.h"
#include "ArcStatusComponent.h"
#include "ArcWater.h"
#include "Components/SceneComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Net/UnrealNetwork.h"

static_assert(uint8(EArcMonsterAct::ForgeColere) == uint8(ArcMAnim::EAct::ForgeColere), "EArcMonsterAct doit suivre ArcMAnim::EAct");
static_assert(uint8(EArcMonsterKind::BanditDynamite) == uint8(ArcMAnim::EKind::BanditDynamite), "EArcMonsterKind doit suivre ArcMAnim::EKind");

UArcMonsterAnim::UArcMonsterAnim()
{
	PrimaryComponentTick.bCanEverTick = true;
	// Après l'acteur : la position de la racine calculée ici remplace celle des mouvements simples.
	PrimaryComponentTick.TickGroup = TG_PostUpdateWork;
	SetIsReplicatedByDefault(true);
}

void UArcMonsterAnim::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UArcMonsterAnim, ActRep);
}

const TCHAR* const* UArcMonsterAnim::PieceNames()
{
	// même ordre que ArcMAnim::EPiece
	static const TCHAR* const Names[] = {
		TEXT("racine"), TEXT("corps"), TEXT("tete"), TEXT("machoire"), TEXT("casserole"), TEXT("heaume"), TEXT("couronne"),
		TEXT("bras_g"), TEXT("bras_d"), TEXT("arme"), TEXT("jambe_g"), TEXT("jambe_d"),
		TEXT("cou"), TEXT("jambe_avg"), TEXT("jambe_avd"), TEXT("jambe_arg"), TEXT("jambe_ard"), TEXT("queue_1"), TEXT("queue_2"), TEXT("queue_3"),
		TEXT("aile_g"), TEXT("aile_g_bout"), TEXT("aile_d"), TEXT("aile_d_bout"),
		TEXT("milieu"), TEXT("bout"),
		TEXT("lunette"), TEXT("mouches")
	};
	static_assert(UE_ARRAY_COUNT(Names) == ArcMAnim::NbPieces, "un nom par morceau");
	return Names;
}

void UArcMonsterAnim::ServerPlay(EArcMonsterAct Act, float Windup)
{
	if (!GetOwner() || !GetOwner()->HasAuthority()) return;
	++ActRep.Serial;
	ActRep.Act = Act;
	ActRep.Windup = Windup;
	ActRep.Start = Arc::Now(this);
	OnRep_Act();
}

void UArcMonsterAnim::PlayStyled(ArcMAnim::EAct Act, float Windup, float Age)
{
	const AArcMonster* M = Cast<AArcMonster>(GetOwner());
	if (Act == ArcMAnim::EAct::Attaque && M)
	{
		Animator.Play(Act, Windup, Age, ArcMAnim::Attacks[uint8(M->Kind)]);
		return;
	}
	const ArcMAnim::FGesture& G = ArcMAnim::Gestures[uint8(Act)];
	Animator.Play(G.Played == ArcMAnim::EAct::Aucun ? Act : G.Played, Windup, Age, G.Style);
}

bool UArcMonsterAnim::IsRehearsing() const
{
	const AArcMonster* M = Cast<AArcMonster>(GetOwner());
	return ArcMAnim::Rehearsed != ArcMAnim::EAct::Aucun && M && !M->IsDead() && ArcMAnim::Belongs(ArcMAnim::Rehearsed, ArcMAnim::EKind(uint8(M->Kind)));
}

void UArcMonsterAnim::OnRep_Act()
{
	// Rattrape le retard du réseau ; une action trop vieille (joueur qui arrive en cours de partie) est ignorée.
	const float Age = FMath::Max(0.f, float(Arc::Now(this) - ActRep.Start));
	if (Age > ActRep.Windup + 0.5f) return;
	if (!IsRehearsing()) PlayStyled(ArcMAnim::EAct(uint8(ActRep.Act)), ActRep.Windup, Age);
	bCue = true;
	if (const AArcMonster* M = Cast<AArcMonster>(GetOwner())) ArcVoix::Act(*M, ActRep.Act, ActRep.Windup - Age);
}

bool UArcMonsterAnim::HasCue(float Dt) const
{
	const AArcMonster* M = Cast<AArcMonster>(GetOwner());
	if (!bReady || bCue || Animator.ImpactWithin(Dt)) return true;
	return M && (M->IsDead() != bWasDead || M->GetHealth() < LastHealth - M->GetMaxHealth() * 0.02f);
}

void UArcMonsterAnim::ReadState(float Dt, float Scale, ArcMAnim::FInput& In)
{
	const AArcMonster* M = CastChecked<AArcMonster>(GetOwner());
	const float K = 1.f / FMath::Max(0.1f, Scale);
	In.Dt = Dt;
	In.Speed = M->GetVelocity().Size2D() * K;
	const float Yaw = M->GetActorRotation().Yaw;
	if (Dt > 0.001f) In.Turn = FMath::FindDeltaAngleDegrees(LastYaw, Yaw) / Dt;
	LastYaw = Yaw;
	In.bInWater = M->IsInWater();
	In.bDead = M->IsDead();
	In.bFrozen = M->HasStatus(EArcStatus::Frozen);
	In.bStunned = M->HasStatus(EArcStatus::Stunned) || M->HasStatus(EArcStatus::Staggered);
	In.bFlung = M->HasStatus(EArcStatus::Flung);
	In.bAirborne = M->GetCharacterMovement()->IsFalling();
	In.FlungLeft = M->GetStatus()->Remaining(EArcStatus::Flung);
	const FVector Fly = M->GetActorRotation().UnrotateVector(M->GetVelocity());
	In.FlyX = float(Fly.X);
	In.FlyY = float(Fly.Y);
	In.bDancing = M->HasStatus(EArcStatus::Dancing);
	In.bAsleep = M->HasStatus(EArcStatus::Asleep);
	In.bDrunk = M->IsDrunk();
	In.bBurning = M->HasStatus(EArcStatus::Burning) && !M->bBoss;
	In.bShocked = M->HasStatus(EArcStatus::Shocked);
	In.HealthPct = M->GetHealthPct();

	if (const AArcBossDragon* D = Cast<AArcBossDragon>(M))
	{
		switch (D->GetDragonState())
		{
		case EArcDragonState::Diving: In.Boss = ArcMAnim::EBoss::Plonge; break;
		case EArcDragonState::Ground: In.Boss = ArcMAnim::EBoss::Sol; break;
		case EArcDragonState::Rising: In.Boss = ArcMAnim::EBoss::Monte; break;
		default: In.Boss = ArcMAnim::EBoss::Ciel; break;
		}
		if (In.bDead && !bWasDead)
		{
			FallDist = FMath::Max(0.f, M->GetFeetZ() - ArcRules::FloorZ(GetWorld(), M->GetActorLocation()));
		}
		In.GroundDist = FallDist * K;
	}
	else if (const AArcBossMicacael* Mi = Cast<AArcBossMicacael>(M))
	{
		In.Boss = Mi->IsFurious() ? ArcMAnim::EBoss::Colere : ArcMAnim::EBoss::Normal;
		In.bStunned |= Mi->GetMove() == EArcMicaMove::Sonne; // la tête lui tourne après ses tourbillons
	}
	else if (const AArcBossForgeron* Fo = Cast<AArcBossForgeron>(M)) In.Boss = Fo->IsOnFire() ? ArcMAnim::EBoss::Colere : ArcMAnim::EBoss::Normal;
	else if (const AArcBandit* Ba = Cast<AArcBandit>(M)) Ba->ReadAnim(In);
	else if (const AArcCavalier* Ca = Cast<AArcCavalier>(M))
	{
		In.Boss = Ca->IsOnFoot() ? ArcMAnim::EBoss::APied : Ca->GetMove() == EArcCavMove::Fatigue ? ArcMAnim::EBoss::Fatigue : ArcMAnim::EBoss::Normal;
		In.bStunned |= Ca->GetMove() == EArcCavMove::Etourdi; // il s'est assommé avec sa lance
	}
	else if (const AArcBossOctopus* O = Cast<AArcBossOctopus>(M))
	{
		In.Boss = O->IsSurfaced() ? ArcMAnim::EBoss::Surface : ArcMAnim::EBoss::Immergee;
		if (const AArcWater* W = AArcWater::FindAt(GetWorld(), M->GetActorLocation()))
		{
			In.WaterLevel = (W->SurfaceZ - M->GetFeetZ()) * K;
		}
	}
	else if (M->Kind == EArcMonsterKind::Dragon) In.Boss = ArcMAnim::EBoss::Sol; // serviteur : il reste posé
	else if (M->Kind == EArcMonsterKind::Pieuvre)
	{
		In.Boss = ArcMAnim::EBoss::Surface; // sortie du sol jusqu'à la taille
		In.WaterLevel = 20.f;
	}
}

void UArcMonsterAnim::Step(float Dt, USceneComponent* Root, float Scale)
{
	const AArcMonster* M = Cast<AArcMonster>(GetOwner());
	if (!M) return;
	RootComp = Root;
	ModelScale = Scale;
	if (!bReady)
	{
		// Attendu ici plutôt que dans BeginPlay : le type du monstre est alors arrivé chez tous les joueurs.
		bReady = true;
		Animator.Init(M->IsDancer() ? ArcMAnim::EKind::Danseur : ArcMAnim::EKind(uint8(M->Kind)), M->GetUniqueID());
		LastHealth = M->GetHealth();
		LastYaw = M->GetActorRotation().Yaw;
	}

	// Coup reçu : lu sur la vie, déjà répliquée. Le poison et le feu grignotent sans faire sursauter.
	const float Lost = LastHealth - M->GetHealth();
	const float Max = FMath::Max(1.f, M->GetMaxHealth());
	const bool bDot = M->HasStatus(EArcStatus::Burning) || M->HasStatus(EArcStatus::Poisoned)
		|| M->HasStatus(EArcStatus::Bleeding) || M->HasStatus(EArcStatus::Drowning);
	const float Threshold = M->bBoss ? (bDot ? 0.012f : 0.004f) : (bDot ? 0.1f : 0.02f);
	if (Lost > Max * Threshold && !M->IsDead())
	{
		Animator.Hurt(M->bBoss ? Lost / (Max * 0.04f) : Lost / (Max * 0.4f));
	}
	LastHealth = M->GetHealth();

	if (IsRehearsing())
	{
		RehearseWait -= Dt;
		if (RehearseWait <= 0.f)
		{
			PlayStyled(ArcMAnim::Rehearsed, ArcMAnim::RehearsedWindup, 0.f);
			RehearseWait = ArcMAnim::RehearsedWindup + 2.5f;
		}
	}
	else RehearseWait = 0.f;

	ArcMAnim::FInput In;
	ReadState(Dt, Scale, In);
	Animator.Update(In);
	ArcVoix::Live(*M, Voice, In.Boss, Dt);
	bWasDead = M->IsDead();
	bCue = false;
}

void UArcMonsterAnim::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	const AArcMonster* M = Cast<AArcMonster>(GetOwner());
	if (!bReady || !RootComp || !M) return;
	const ArcMAnim::FPieceDelta& R = Animator.GetPose().Pieces[0];
	RootComp->SetRelativeLocationAndRotation(
		FVector(0.f, 0.f, -AArcMonster::Def(M->Kind).HalfHeight * M->GetBodySize()) + FVector(R.X, R.Y, R.Z) * ModelScale,
		FQuat(R.QX, R.QY, R.QZ, R.QW));
	RootComp->SetRelativeScale3D(FVector(R.SX, R.SY, R.SZ));
}
