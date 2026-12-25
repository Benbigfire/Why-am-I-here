#include "ArcMicacael.h"
#include "ArcBalanceCore.h"
#include "ArcMonsterAnim.h"
#include "ArcModel.h"
#include "ArcStatusComponent.h"
#include "ArcRules.h"
#include "ArcArena.h"
#include "ArcWater.h"
#include "ArcZone.h"
#include "ArcGameState.h"
#include "ArcFx.h"
#include "ArcSound.h"
#include "EngineUtils.h"
#include "Net/UnrealNetwork.h"

/** Nommé : les fichiers sont compilés ensemble, un « Gold » anonyme gênerait les autres. */
namespace Mica
{
	const FLinearColor Brown(0.55f, 0.36f, 0.12f);
	const FLinearColor Stink(0.42f, 1.f, 0.2f);
	const FLinearColor Gold(1.f, 0.8f, 0.25f);

	// ----- Réglages -----
	constexpr float NutellaChance = 0.2f;   // une fois sur cinq, c'est du chocolat
	constexpr float NutellaHeal = 0.15f;    // part de la vie du héros
	constexpr float QuestionTime = 1.4f;    // « Merde ou Nutella ? » ; furieux, il ne demande plus
	constexpr float FuryAt = 0.5f;          // part de vie où il mue
	constexpr float ScreamWarning = 1.7f;   // assez pour sortir du cercle en courant depuis son centre
	constexpr float MoltTime = 2.2f;
	constexpr float WhirlWarning = 1.f;
	constexpr float WhirlRadius = 230.f * ArcBalance::BossReach;
	constexpr float MoltRadius = 420.f * ArcBalance::BossReach;
	constexpr float WhirlEvery = 9.f;
	constexpr float ThrowRange = 1100.f;    // au-delà, il serait hors de l'écran
}

AArcBossMicacael::AArcBossMicacael()
{
	Kind = EArcMonsterKind::Micacael;
}

void AArcBossMicacael::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AArcBossMicacael, bFurious);
	DOREPLIFETIME(AArcBossMicacael, Current);
}

void AArcBossMicacael::BuildBody()
{
	if (GetNetMode() == NM_DedicatedServer) return;
	Tints.Reset(); // à la mue, l'ancien corps s'en va avec ses matières
	if (BuildModel(bFurious ? TEXT("micacael_volant") : TEXT("micacael"))) return;

	// Modèle pas encore importé : formes simples. La mue ajoute les ailes.
	const FLinearColor C = Def(Kind).Color;
	if (!bFurious)
	{
		Part(TEXT("Sphere"), FVector(0, 0, 40), FVector(2.0f, 2.0f, 0.9f), FRotator::ZeroRotator, C);
		Part(TEXT("Sphere"), FVector(0, 0, 90), FVector(1.5f, 1.5f, 0.8f), FRotator::ZeroRotator, C * 1.15f);
		Part(TEXT("Sphere"), FVector(0, 0, 155), FVector(1.05f, 1.05f, 1.2f), FRotator::ZeroRotator, FLinearColor(0.75f, 0.7f, 0.55f));
		Part(TEXT("Sphere"), FVector(0, 0, 240), FVector(0.9f), FRotator::ZeroRotator, FLinearColor(0.75f, 0.42f, 0.28f));
		Part(TEXT("Cone"), FVector(0, 0, 295), FVector(0.6f, 0.6f, 0.5f), FRotator::ZeroRotator, C);
		Part(TEXT("Sphere"), FVector(38, -16, 250), FVector(0.2f), FRotator::ZeroRotator, FLinearColor::White, 2.f);
		Part(TEXT("Sphere"), FVector(38, 16, 250), FVector(0.2f), FRotator::ZeroRotator, FLinearColor::White, 2.f);
		Part(TEXT("Sphere"), FVector(35, -90, 120), FVector(0.6f), FRotator::ZeroRotator, C);
		Part(TEXT("Sphere"), FVector(35, 90, 120), FVector(0.6f), FRotator::ZeroRotator, C);
		return;
	}
	for (int32 S = -1; S <= 1; S += 2)
	{
		Part(TEXT("Cube"), FVector(-45, S * 130.f, 210), FVector(0.7f, 1.8f, 0.08f), FRotator(0, 0, S * -20.f), FLinearColor(0.75f, 0.7f, 0.52f));
	}
}

void AArcBossMicacael::OnRep_Furious()
{
	if (bFurious && HasActorBegunPlay()) BuildBody();
}

FString AArcBossMicacael::GetStateLine() const
{
	switch (Current)
	{
	case EArcMicaMove::Mue: return TEXT("Il gonfle : intouchable");
	case EArcMicaMove::Cri: return TEXT("Sortez du cercle !");
	case EArcMicaMove::Tourbillon: return TEXT("Tourbillon : courez !");
	case EArcMicaMove::Sonne: return TEXT("La tête lui tourne : frappez !");
	default: return bFurious ? TEXT("Version extrême") : TEXT("Mi-homme, mi-merde");
	}
}

float AArcBossMicacael::IncomingDamageMul(const FArcHit& Hit) const
{
	if (Current == EArcMicaMove::Mue) return 0.f;
	return Current == EArcMicaMove::Sonne ? 1.3f : 1.f;
}

TArray<AArcCharacterBase*> AArcBossMicacael::LivingHeroes() const
{
	TArray<AArcCharacterBase*> Out;
	for (TActorIterator<AArcCharacterBase> It(GetWorld()); It; ++It)
	{
		if (!It->IsDead() && It->GetTeam() == EArcTeam::Heroes && !It->IsServant()) Out.Add(*It);
	}
	return Out;
}

FVector AArcBossMicacael::Feet() const
{
	return ArcRules::GroundPoint(GetWorld(), GetActorLocation());
}

void AArcBossMicacael::Say(const FString& Words, const FLinearColor& Color) const
{
	if (AArcGameState* GS = ArcRules::GS(this)) GS->MulticastText(GetActorLocation() + FVector(0, 0, 210), Words, Color, true);
}

void AArcBossMicacael::StartMove(EArcMicaMove M)
{
	Current = M;
	bWhirling = false;
	bAsking = false;
	SpeedMul = bFurious ? 1.45f : 1.f;
	UpdateGrit();
	if (M == EArcMicaMove::Marche) Pause = bFurious ? 0.35f : 0.8f;
}

/** Ses grands gestes vont au bout. Les poings et les lancers restent interruptibles (résistance commune aux boss : AddStatus). */
void AArcBossMicacael::UpdateGrit()
{
	bControlImmune = Current == EArcMicaMove::Cri || Current == EArcMicaMove::Mue || Current == EArcMicaMove::Tourbillon;
}

// ------------------------------------------------------------------------------------------------
// Marche
// ------------------------------------------------------------------------------------------------

void AArcBossMicacael::Approach(const FVector& Goal, float Dt, float Strength)
{
	const FVector Here = GetActorLocation();
	const float Radius = Def(Kind).Radius;
	PathCd -= Dt;
	if (PathCd <= 0.f || FVector::Dist2D(PathAim, Here) < 40.f)
	{
		PathAim = AArcArena::Steer(Here, Goal, Radius);
		PathCd = 0.12f;
	}
	// Coincé loin de sa cible, ou hors de la map : il revient au point libre voisin.
	StillTime += Dt;
	if (FVector::Dist2D(StillFrom, Here) > 50.f) { StillFrom = Here; StillTime = 0.f; }
	if ((StillTime > 5.f && FVector::Dist2D(Here, Goal) > 450.f) || !AArcArena::IsInside(Here))
	{
		StillTime = 0.f;
		const FVector Out = AArcArena::Safe(FMath::Lerp(Here, PathAim, 0.3f), Radius + 15.f);
		SetActorLocation(FVector(Out.X, Out.Y, FMath::Max(Here.Z, AArcArena::FloorHeight(Out) + Def(Kind).HalfHeight + 5.f)), false, nullptr, ETeleportType::TeleportPhysics);
	}
	AddMovementInput((PathAim - Here).GetSafeNormal2D(), Strength);
}

void AArcBossMicacael::ChooseMove(AArcCharacterBase* Prey, float Dist)
{
	if (bFurious && WhirlCd <= 0.f && Dist < 1400.f)
	{
		StartMove(EArcMicaMove::Tourbillon);
		MoveLeft = Mica::WhirlWarning;
		WhirlCd = Mica::WhirlEvery;
		Anim->ServerPlay(EArcMonsterAct::MicaTourbillon, Mica::WhirlWarning);
		Announced(Feet(), Mica::WhirlWarning);
		if (AArcGameState* GS = ArcRules::GS(this)) GS->MulticastTelegraph(WarnAt, Mica::WhirlRadius, Mica::WhirlWarning);
		return;
	}
	if (ScreamCd <= 0.f && Dist < 520.f) { StartScream(); return; }
	// « Merde ! » passe avant les poings : c'est son attaque à lui, même au corps à corps
	if (ThrowCd <= 0.f && Dist < Mica::ThrowRange) { StartThrow(); return; }
	if (Dist < 330.f) { PunchIndex = 0; StartPunch(Prey); }
}

void AArcBossMicacael::ThinkAI(float Dt)
{
	ThrowCd -= Dt;
	ScreamCd -= Dt;
	WhirlCd -= Dt;
	Pause -= Dt;
	UpdateGrit();

	if (Current == EArcMicaMove::Mue)
	{
		MoveLeft -= Dt;
		if (MoveLeft <= 0.f) FinishMolt();
		return;
	}
	if (!bFurious && GetHealthPct() <= Mica::FuryAt)
	{
		StartMolt();
		return;
	}
	if (!CanAct())
	{
		// étourdi ou gelé : son geste est perdu, mais un lancer coupé revient vite
		if (Current == EArcMicaMove::Lance) ThrowCd = 0.f;
		if (Current != EArcMicaMove::Marche && Current != EArcMicaMove::Sonne) StartMove(EArcMicaMove::Marche);
		return;
	}

	if (!Target.IsValid() || Target->IsDead() || (Current == EArcMicaMove::Marche && FMath::FRand() < Dt * 0.4f)) Target = FindTarget();
	AArcCharacterBase* Prey = Target.Get();
	if (!Prey)
	{
		if (Current != EArcMicaMove::Marche) StartMove(EArcMicaMove::Marche);
		return;
	}
	const FVector PreyAt = Prey->GetActorLocation();
	const float Dist = FVector::Dist2D(PreyAt, GetActorLocation());
	MoveLeft -= Dt;

	switch (Current)
	{
	case EArcMicaMove::Marche:
		Face(PreyAt, Dt, 6.f);
		if (Dist > 230.f) Approach(PreyAt, Dt, 1.f);
		if (Pause <= 0.f) ChooseMove(Prey, Dist);
		break;

	case EArcMicaMove::Lance:
		// il continue de se promener en lançant
		Face(PreyAt, Dt, 6.f);
		if (Dist > 400.f) Approach(PreyAt, Dt, 0.45f);
		if (MoveLeft <= 0.f && bAsking) Answer();
		else if (MoveLeft <= 0.f)
		{
			Throw();
			StartMove(EArcMicaMove::Marche);
		}
		break;

	case EArcMicaMove::Poings:
		if (MoveLeft <= 0.f)
		{
			LandPunch();
			// la suite de l'enchaînement seulement s'il reste quelqu'un à portée
			if (++PunchIndex < (bFurious ? 3 : 2) && Dist < 420.f) StartPunch(Prey);
			else StartMove(EArcMicaMove::Marche);
		}
		break;

	case EArcMicaMove::Cri:
		if (MoveLeft <= 0.f)
		{
			LandScream();
			StartMove(EArcMicaMove::Marche);
		}
		break;

	case EArcMicaMove::Tourbillon:
		Whirl(Dt);
		break;

	case EArcMicaMove::Sonne:
		if (MoveLeft <= 0.f) StartMove(EArcMicaMove::Marche);
		break;

	default:
		break;
	}
}

// ------------------------------------------------------------------------------------------------
// « Merde ! » ou « Nutella ! »
// ------------------------------------------------------------------------------------------------

void AArcBossMicacael::StartThrow()
{
	StartMove(EArcMicaMove::Lance);
	ThrowCd = bFurious ? 3.f : 4.5f;
	if (bFurious) { Answer(); return; }
	bAsking = true;
	MoveLeft = Mica::QuestionTime;
	Say(TEXT("Merde... ou Nutella ?"), Mica::Gold);
	if (AArcGameState* GS = ArcRules::GS(this)) GS->MulticastCue(TEXT("mica_question"), GetActorLocation());
}

void AArcBossMicacael::Answer()
{
	bAsking = false;
	bNutella = FMath::FRand() < Mica::NutellaChance;
	MoveLeft = bFurious ? 0.6f : 0.8f;
	Anim->ServerPlay(bNutella ? EArcMonsterAct::MicaNutella : EArcMonsterAct::MicaMerde, MoveLeft);
	// le mot annonce ce qui arrive : on a le temps de fuir, ou de courir dessous
	Say(bNutella ? TEXT("NUTELLA !") : bFurious ? TEXT("MEEERDE !!!") : TEXT("MERDE !"), bNutella ? Mica::Gold : Mica::Stink);
}

void AArcBossMicacael::Throw()
{
	UWorld* W = GetWorld();
	AArcGameState* GS = ArcRules::GS(this);
	TArray<AArcCharacterBase*> Preys = LivingHeroes();
	// un héros parti à l'autre bout de la salle ne reçoit rien
	Preys.RemoveAll([this](const AArcCharacterBase* C) { return FVector::Dist2D(C->GetActorLocation(), GetActorLocation()) > 1800.f; });
	if (Preys.Num() == 0) return;
	const float Flight = bFurious ? 0.85f : 1.f;
	const FVector Hand = GetActorLocation() + GetActorForwardVector() * 60.f + FVector(0, 0, 130);
	// un pot de chocolat par héros ; les bombes visent un peu partout autour d'eux
	const int32 N = bNutella ? Preys.Num() : (bFurious ? 5 : 3) + Preys.Num() / 2;
	const int32 First = FMath::RandRange(0, Preys.Num() - 1);
	for (int32 i = 0; i < N; ++i)
	{
		const FVector Near = Preys[(First + i) % Preys.Num()]->GetActorLocation();
		const float Spread = bNutella ? 260.f : i < Preys.Num() ? 0.f : 420.f; // la première bombe tombe pile sur le héros
		const FVector Off = FRotator(0, FMath::FRandRange(0.f, 360.f), 0).Vector() * Spread * FMath::FRandRange(0.6f, 1.f);
		const FVector At = ArcRules::GroundPoint(W, AArcArena::Safe(Near + Off, 45.f));
		if (GS) GS->MulticastTelegraph(At, bNutella ? 90.f : AArcBombe::StinkRadius, Flight, bNutella ? Mica::Gold : ArcLisible::Danger);
		AArcBombe::Launch(W, Hand, At, Flight, bNutella, bFurious ? 18.f : 14.f, this);
	}
}

// ------------------------------------------------------------------------------------------------
// Les poings
// ------------------------------------------------------------------------------------------------

void AArcBossMicacael::StartPunch(AArcCharacterBase* Prey)
{
	if (PunchIndex == 0) StartMove(EArcMicaMove::Poings);
	const bool bSmash = PunchIndex == 2; // phase 2 : les deux poings pour finir
	MoveLeft = bSmash ? 0.75f : PunchIndex == 0 ? 0.65f : 0.5f;
	PunchRadius = (bSmash ? 300.f : 190.f) * ArcBalance::BossReach;
	const FVector Dir = (Prey->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
	SetActorRotation(FRotator(0, Dir.Rotation().Yaw, 0));
	PunchAt = ArcRules::GroundPoint(GetWorld(), GetActorLocation() + Dir * (bSmash ? 170.f : 200.f));
	Anim->ServerPlay(bSmash ? EArcMonsterAct::MicaEcrase : PunchIndex == 0 ? EArcMonsterAct::MicaPoingG : EArcMonsterAct::MicaPoingD, MoveLeft);
	Announced(PunchAt, MoveLeft);
	if (AArcGameState* GS = ArcRules::GS(this)) GS->MulticastTelegraph(PunchAt, PunchRadius, MoveLeft);
}

void AArcBossMicacael::LandPunch()
{
	const bool bSmash = PunchIndex == 2;
	for (AArcCharacterBase* C : ArcRules::CharactersIn(GetWorld(), PunchAt, PunchRadius))
	{
		if (!IsEnemyOf(C)) continue;
		FArcHit H;
		H.Damage = bSmash ? 32.f : bFurious ? 26.f : Def(Kind).Damage;
		H.bHeavy = true;
		H.Push = bSmash ? 800.f : 350.f;
		H.From = GetActorLocation();
		C->ReceiveHit(H, this);
	}
	if (AArcGameState* GS = ArcRules::GS(this))
	{
		if (bSmash) GS->MulticastRing(PunchAt, PunchRadius * 1.15f, ArcLisible::Danger);
		else GS->MulticastBurst(PunchAt + FVector(0, 0, 60), 120.f, Mica::Brown);
	}
}

// ------------------------------------------------------------------------------------------------
// Le cri
// ------------------------------------------------------------------------------------------------

void AArcBossMicacael::StartScream()
{
	StartMove(EArcMicaMove::Cri);
	MoveLeft = Mica::ScreamWarning;
	ScreamCd = bFurious ? 9.f : 12.f;
	ScreamRadius = (bFurious ? 680.f : 600.f) * ArcBalance::BossReach;
	Anim->ServerPlay(EArcMonsterAct::MicaCri, Mica::ScreamWarning);
	Announced(Feet(), Mica::ScreamWarning);
	if (AArcGameState* GS = ArcRules::GS(this)) GS->MulticastTelegraph(WarnAt, ScreamRadius, Mica::ScreamWarning);
}

void AArcBossMicacael::LandScream()
{
	const FVector Here = Feet();
	Say(TEXT("AAAAAAAAH !"), Arc::StatusColor(EArcStatus::Stunned));
	for (AArcCharacterBase* C : ArcRules::CharactersIn(GetWorld(), Here, ScreamRadius))
	{
		if (!IsEnemyOf(C)) continue;
		FArcHit H;
		H.Damage = 8.f;
		H.Stun = bFurious ? 1.6f : 1.2f;
		H.From = Here;
		C->ReceiveHit(H, this);
	}
	if (AArcGameState* GS = ArcRules::GS(this))
	{
		GS->MulticastRing(Here, ScreamRadius, ArcLisible::Danger);
	}
}

// ------------------------------------------------------------------------------------------------
// Phase 2
// ------------------------------------------------------------------------------------------------

void AArcBossMicacael::StartMolt()
{
	DropWarning(); // la mue coupe le coup qu'il préparait
	StartMove(EArcMicaMove::Mue);
	MoveLeft = Mica::MoltTime;
	GetStatus()->Clear();
	Anim->ServerPlay(EArcMonsterAct::MicaMue, Mica::MoltTime);
	if (AArcGameState* GS = ArcRules::GS(this))
	{
		GS->MulticastTelegraph(Feet(), Mica::MoltRadius, Mica::MoltTime);
		GS->MulticastAnnounce(TEXT("Micacaël se fâche !"), TEXT("Éloignez-vous, il va éclater"), FLinearColor(1.f, 0.45f, 0.1f));
	}
}

void AArcBossMicacael::FinishMolt()
{
	UWorld* W = GetWorld();
	const FVector Here = Feet();
	bFurious = true;
	OnRep_Furious();
	StartMove(EArcMicaMove::Marche);
	ThrowCd = 3.f;
	WhirlCd = 1.5f;
	ScreamCd = FMath::Max(ScreamCd, 6.f);
	for (AArcCharacterBase* C : ArcRules::CharactersIn(W, Here, Mica::MoltRadius))
	{
		if (!IsEnemyOf(C)) continue;
		FArcHit H;
		H.Damage = 20.f;
		H.Push = 1000.f;
		H.From = Here;
		C->ReceiveHit(H, this);
	}
	AArcGameState* GS = ArcRules::GS(this);
	if (GS)
	{
		GS->MulticastBurst(Here + FVector(0, 0, 120), Mica::MoltRadius, Mica::Brown);
		GS->MulticastRing(Here, Mica::MoltRadius * 1.15f, Mica::Brown);
	}
	// il en met partout
	for (int32 i = 0; i < 8; ++i)
	{
		const FVector At = ArcRules::GroundPoint(W, AArcArena::Safe(Here + FRotator(0, i * 45.f + 20.f, 0).Vector() * (i % 2 ? 820.f : 620.f), 45.f));
		if (GS) GS->MulticastTelegraph(At, AArcBombe::StinkRadius, 1.2f);
		AArcBombe::Launch(W, Here + FVector(0, 0, 200), At, 1.2f, false, 14.f, this);
	}
}

void AArcBossMicacael::Whirl(float Dt)
{
	if (!bWhirling)
	{
		if (MoveLeft > 0.f) return;
		bWhirling = true;
		MoveLeft = ArcMAnim::WhirlTime;
		WhirlHit = WhirlTrail = 0.f;
		SpeedMul = 1.8f; // 540 : un héros qui court (560) lui échappe de peu
	}
	else if (MoveLeft <= 0.f)
	{
		StartMove(EArcMicaMove::Sonne);
		MoveLeft = 2.f;
		WhirlCd = Mica::WhirlEvery;
		return;
	}

	if (AArcCharacterBase* Prey = Target.Get()) Approach(Prey->GetActorLocation(), Dt, 1.f);
	WhirlHit -= Dt;
	WhirlTrail -= Dt;
	if (WhirlHit <= 0.f)
	{
		WhirlHit = 0.4f;
		for (AArcCharacterBase* C : ArcRules::CharactersIn(GetWorld(), GetActorLocation(), Mica::WhirlRadius))
		{
			if (!IsEnemyOf(C)) continue;
			FArcHit H;
			H.Damage = 14.f;
			H.Push = 550.f;
			H.From = GetActorLocation();
			C->ReceiveHit(H, this);
		}
	}
	if (WhirlTrail <= 0.f)
	{
		WhirlTrail = 0.55f;
		FArcZoneSpec Z;
		Z.Kind = EArcZoneKind::Toxic;
		Z.Radius = 120.f;
		Z.Duration = 4.f;
		Z.Element = EArcElement::Poison;
		ArcRules::SpawnZone(GetWorld(), GetActorLocation(), Z, this);
	}
}

void AArcBossMicacael::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (IsDead() || GetNetMode() == NM_DedicatedServer) return;
	if (Current != EArcMicaMove::Tourbillon || GetVelocity().Size2D() < 60.f) return;
	// Tornade : des anneaux de matière qui s'ouvrent autour de lui, dessinés sur place et sans son, pour ne pas répéter un bruit.
	WhirlFx -= DeltaSeconds;
	if (WhirlFx > 0.f) return;
	WhirlFx = 0.22f;
	AArcFx::Ring(GetWorld(), GetActorLocation() - FVector(0, 0, Def(Kind).HalfHeight - 10.f), Mica::WhirlRadius, Mica::Brown, 0.4f);
}

void AArcBossMicacael::OnDied(AArcCharacterBase* Killer)
{
	Super::OnDied(Killer);
	Say(TEXT("Nu... tel... la..."), Mica::Gold);
}

// =================================================================================================
// Bombe puante, pot de chocolat
// =================================================================================================

AArcBombe::AArcBombe()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Spin = CreateDefaultSubobject<USceneComponent>(TEXT("Spin"));
	Spin->SetupAttachment(RootComponent);
}

void AArcBombe::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AArcBombe, Start);
	DOREPLIFETIME(AArcBombe, End);
	DOREPLIFETIME(AArcBombe, ThrownAt);
	DOREPLIFETIME(AArcBombe, Flight);
	DOREPLIFETIME(AArcBombe, bChocolate);
}

void AArcBombe::Launch(UWorld* W, const FVector& A, const FVector& B, float InFlight, bool bInChocolate, float InDamage, AArcCharacterBase* By)
{
	if (!W) return;
	const FTransform T(A);
	AArcBombe* Bomb = W->SpawnActorDeferred<AArcBombe>(AArcBombe::StaticClass(), T, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!Bomb) return;
	Bomb->Start = A;
	Bomb->End = B;
	Bomb->Flight = FMath::Max(0.1f, InFlight);
	Bomb->bChocolate = bInChocolate;
	Bomb->Damage = InDamage;
	Bomb->Thrower = By;
	Bomb->ThrownAt = Arc::Now(W);
	Bomb->FinishSpawning(T);
}

void AArcBombe::BeginPlay()
{
	Super::BeginPlay();
	if (GetNetMode() == NM_DedicatedServer) return;
	if (UArcModel::Build(this, Spin, bChocolate ? TEXT("pot_chocolat") : TEXT("bombe_puante"), 1.5f)) return;
	Arc::AddPart(this, Spin, TEXT("Sphere"), FVector::ZeroVector, FVector(0.6f), FRotator::ZeroRotator, bChocolate ? FLinearColor(0.12f, 0.05f, 0.02f) : Mica::Brown, 0.f);
}

void AArcBombe::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Age = float(Arc::Now(this) - ThrownAt);
	const float K = FMath::Clamp(Age / Flight, 0.f, 1.f);
	const FVector Flat = FMath::Lerp(Start, End + FVector(0, 0, 40), K);
	SetActorLocation(Flat + FVector(0, 0, 4.f * 330.f * K * (1.f - K)));
	if (K < 1.f)
	{
		Spin->SetRelativeRotation(FRotator(Age * 420.f, Age * 160.f, 0));
		return;
	}
	// le pot posé se tient droit, tourne et sautille pour qu'on le voie
	if (bChocolate)
	{
		Spin->SetRelativeRotation(FRotator(0, Age * 90.f, 0));
		Spin->SetRelativeLocation(FVector(0, 0, 14.f * FMath::Abs(FMath::Sin(Age * 3.f))));
	}
	if (!HasAuthority()) return;
	if (!bLanded) Land();
	else if (bChocolate) TryHeal();
}

void AArcBombe::Land()
{
	bLanded = true;
	if (AArcGameState* State = ArcRules::GS(this)) State->MulticastCue(bChocolate ? TEXT("mica_splat") : TEXT("bombe_eclate"), End);
	if (bChocolate)
	{
		SetLifeSpan(8.f);
		return;
	}
	AArcCharacterBase* By = Thrower.Get();
	if (By && !By->IsDead())
	{
		ArcRules::Explode(GetWorld(), End, StinkRadius, Damage, EArcElement::Poison, By);
		FArcZoneSpec Z;
		Z.Kind = EArcZoneKind::Toxic;
		Z.Radius = StinkRadius;
		Z.Duration = 5.f;
		Z.Element = EArcElement::Poison;
		ArcRules::SpawnZone(GetWorld(), End, Z, By);
	}
	// le lanceur est mort entre-temps : la bombe fait juste « pouf »
	else if (AArcGameState* GS = ArcRules::GS(this)) GS->MulticastBurst(End + FVector(0, 0, 40), 90.f, Mica::Brown);
	Destroy();
}

void AArcBombe::TryHeal()
{
	for (AArcCharacterBase* C : ArcRules::CharactersIn(GetWorld(), End, 100.f))
	{
		if (C->GetTeam() != EArcTeam::Heroes || C->IsServant()) continue;
		C->Heal(C->GetMaxHealth() * Mica::NutellaHeal);
		if (AArcGameState* GS = ArcRules::GS(this)) GS->MulticastBurst(End + FVector(0, 0, 50), 90.f, Mica::Gold);
		Destroy();
		return;
	}
}
