#include "ArcForgeron.h"
#include "ArcArena.h"
#include "ArcDeck.h"
#include "ArcFx.h"
#include "ArcGameState.h"
#include "ArcLave.h"
#include "ArcLisible.h"
#include "ArcModel.h"
#include "ArcMonsterAnim.h"
#include "ArcPeintures.h"
#include "ArcRules.h"
#include "ArcStatusComponent.h"
#include "ArcVorgathFx.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StreamableManager.h"
#include "EngineUtils.h"
#include "Net/UnrealNetwork.h"

/** Nommé : les fichiers sont compilés ensemble. */
namespace Forgeron
{
	const FLinearColor Ember(1.f, 0.45f, 0.1f);

	// ----- Dégâts (rythme, portées et phases : ArcForgeCore.h ; lave et onde : ArcLave.cpp) -----
	constexpr float SweepDamage = 24.f, SweepPush = 420.f;
	constexpr float SlamDamage = 34.f, SlamStun = 1.2f;
	constexpr float KickDamage = 42.f, KickPush = 1600.f;
	constexpr float FireMul = 1.35f; // en feu, il frappe plus fort
}

AArcBossForgeron::AArcBossForgeron()
{
	Kind = EArcMonsterKind::Forgeron;
	bFireImmune = true; // il travaille dans la braise depuis toujours
}

void AArcBossForgeron::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AArcBossForgeron, bOnFire);
	DOREPLIFETIME(AArcBossForgeron, Move);
	DOREPLIFETIME(AArcBossForgeron, Phase);
	DOREPLIFETIME(AArcBossForgeron, Aim);
}

void AArcBossForgeron::BeginPlay()
{
	Super::BeginPlay();
	if (GetNetMode() != NM_DedicatedServer) FireBody = UArcModel::Preload(TEXT("maitre_forge_feu"));
	if (!HasAuthority()) return;
	Brain.Reset(uint32(FMath::Rand()));
	Lava = AArcLave::Open(this);
}

void AArcBossForgeron::EndPlay(const EEndPlayReason::Type Reason)
{
	if (HasAuthority() && IsValid(Lava) && !IsDead()) Lava->Destroy(); // vaincu, la lave a déjà commencé à refroidir
	Super::EndPlay(Reason);
}

void AArcBossForgeron::BuildBody()
{
	if (GetNetMode() == NM_DedicatedServer) return;
	Tints.Reset(); // en prenant feu, l'ancien corps s'en va avec ses matières
	if (bOnFire && !Heat && !UArcDeck::IsFast())
	{
		Heat = NewObject<UPointLightComponent>(this);
		Heat->SetupAttachment(RootComponent);
		Heat->SetRelativeLocation(FVector(120.f, 0.f, 60.f));
		Heat->SetIntensityUnits(ELightUnits::Candelas);
		Heat->SetIntensity(90.f);
		Heat->SetAttenuationRadius(1000.f);
		Heat->SetLightColor(Forgeron::Ember);
		Heat->SetCastShadows(false);
		Arc::SoftLight(Heat);
		Heat->RegisterComponent();
	}
	if (BuildModel(bOnFire ? TEXT("maitre_forge_feu") : TEXT("maitre_forge"))) return;

	// Modèle pas encore importé : formes simples. En feu, seul le marteau change.
	const FLinearColor Iron(0.2f, 0.2f, 0.24f), Hot(1.f, 0.35f, 0.05f);
	if (!bOnFire)
	{
		const FLinearColor C = Def(Kind).Color;
		Part(TEXT("Sphere"), FVector(0, 0, 130), FVector(2.1f, 2.3f, 2.3f), FRotator::ZeroRotator, C);
		Part(TEXT("Sphere"), FVector(35, 0, 265), FVector(1.f), FRotator::ZeroRotator, C * 1.2f);
		Part(TEXT("Cube"), FVector(85, 0, 110), FVector(0.3f, 1.5f, 1.6f), FRotator::ZeroRotator, FLinearColor(0.2f, 0.09f, 0.04f));
		Part(TEXT("Cylinder"), FVector(70, 130, 150), FVector(0.25f, 0.25f, 2.6f), FRotator::ZeroRotator, FLinearColor(0.25f, 0.13f, 0.06f));
	}
	Part(TEXT("Cube"), FVector(70, 130, 290), FVector(1.5f, 0.9f, 0.9f), FRotator::ZeroRotator, bOnFire ? Hot : Iron, bOnFire ? 4.f : 0.f);
}

void AArcBossForgeron::OnRep_OnFire()
{
	if (bOnFire && HasActorBegunPlay()) BuildBody();
}

FString AArcBossForgeron::GetStateLine() const
{
	const ArcForge::EMove M = ArcForge::EMove(Move);
	if (M == ArcForge::EMove::Colere) return TEXT("La lave lui tombe dessus !");
	if (M == ArcForge::EMove::VersEnclume || M == ArcForge::EMove::Enclume)
	{
		return Phase == 0 ? TEXT("Il va à son enclume : intouchable") : Phase == 1 ? TEXT("Il va à son enclume : presque intouchable") : TEXT("Il chauffe son marteau : presque intouchable");
	}
	if (M == ArcForge::EMove::Ecrase) return TEXT("Marteau levé : reculez !");
	if (M == ArcForge::EMove::Pied) return TEXT("Il bondit !");
	if (bOnFire) return TEXT("En feu : mouillez-vous !");
	return Phase >= 2 ? TEXT("La lave jaillit : l'eau protège") : Phase == 1 ? TEXT("Les bassins sont pleins de lave") : TEXT("Esquivez le marteau");
}

float AArcBossForgeron::IncomingDamageMul(const FArcHit& Hit) const
{
	return Brain.DamageMul(GetHealthPct());
}

void AArcBossForgeron::Say(const FString& Words, const FLinearColor& Color) const
{
	if (AArcGameState* GS = ArcRules::GS(this)) GS->MulticastText(GetActorLocation() + FVector(0, 0, 230), Words, Color, true);
}

void AArcBossForgeron::Cue(const TCHAR* Name, const FVector& At) const
{
	if (AArcGameState* GS = ArcRules::GS(this)) GS->MulticastCue(Name, At);
}

void AArcBossForgeron::SetAim(ArcForge::EMove M, float Warn)
{
	const ArcForge::FStrike& S = Brain.GetStrike();
	if (Warn > 0.f)
	{
		++Aim.Serial;
		Aim.Warn = Warn;
		Aim.HitAt = Arc::Now(this) + Warn;
	}
	Aim.Move = uint8(M);
	if (M == ArcForge::EMove::Marche) return;
	Aim.At = OnFloor(ArcForge::IsSweep(M) ? S.Here : S.At);
	Aim.Yaw = S.Yaw;
}

void AArcBossForgeron::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (GetNetMode() != NM_DedicatedServer) ShowAim(DeltaSeconds);
}

void AArcBossForgeron::ShowAim(float Dt)
{
	const ArcForge::EMove M = ArcForge::EMove(Aim.Move);
	const float Left = float(Aim.HitAt - Arc::Now(this));
	if (M == ArcForge::EMove::Marche || Left <= 0.f || IsDead())
	{
		// étourdi avant de frapper : l'annonce s'efface avec le coup. Sinon elle finit seule.
		if (IsValid(Warning) && Left > 0.f) Warning->Destroy();
		Warning = nullptr;
		return;
	}
	const bool bNew = ShownSerial != Aim.Serial;
	const float K = bNew || HasAuthority() ? 1.f : FMath::Min(1.f, Dt * 18.f); // la visée arrive par à-coups du réseau
	ShownSerial = Aim.Serial;
	ShownAt = FMath::Lerp(ShownAt, FVector(Aim.At), K);
	ShownYaw += FMath::FindDeltaAngleDegrees(ShownYaw, Aim.Yaw) * K;

	const bool bSweep = ArcForge::IsSweep(M);
	const float Radius = M == ArcForge::EMove::Pied ? ArcForge::KickReach : ArcForge::SlamRadius;
	RedrawIn -= Dt;
	const bool bMoved = FVector::Dist2D(ShownAt, DrawnAt) > 8.f || (bSweep && FMath::Abs(FMath::FindDeltaAngleDegrees(DrawnYaw, ShownYaw)) > 1.5f);
	if (bNew || (bMoved && RedrawIn <= 0.f))
	{
		RedrawIn = 0.1f;
		DrawnAt = ShownAt;
		DrawnYaw = ShownYaw;
		const bool bWasCut = bCutAim;
		const ArcMap::FPt P{ float(ShownAt.X), float(ShownAt.Y) };
		std::vector<ArcVorgath::FMark> Marks;
		bCutAim = bSweep ? ArcVorgath::SliceMarks(AArcArena::Plan(), P, ShownYaw, ArcForge::SweepRange, ArcForge::SweepHalf * 2.f, Aim.Warn, Marks) : ArcVorgath::RoundMarks(AArcArena::Plan(), P, Radius, Aim.Warn, Marks);
		if (bNew || bCutAim || bWasCut)
		{
			// près d'un mur, la forme change avec la visée : on la redessine. Ailleurs, il suffit de la déplacer.
			if (!bNew && IsValid(Warning)) Warning->Destroy();
			if (bCutAim || !bNew)
			{
				bCutAim = true;
				Warning = AArcDragonBreath::Show(GetWorld(), ShownAt + FVector(0, 0, 4), Marks, FMath::Max(0.f, Aim.Warn - Left), !bNew);
			}
			else if (bSweep) Warning = ArcPeint::Secteur(GetWorld(), ShownAt, ShownYaw, ArcForge::SweepRange, ArcForge::SweepHalf * 2.f, Left, ArcLisible::Danger);
			else Warning = AArcFx::Telegraph(GetWorld(), ShownAt, Radius, Left);
		}
	}
	if (!bCutAim && IsValid(Warning))
	{
		Warning->SetActorLocation(FVector(ShownAt.X, ShownAt.Y, Warning->GetActorLocation().Z));
		if (bSweep) Warning->SetActorRotation(FRotator(0.f, ShownYaw, 0.f));
	}
}

FVector AArcBossForgeron::OnFloor(ArcForge::FPt P) const
{
	return ArcRules::GroundPoint(GetWorld(), FVector(P.X, P.Y, GetActorLocation().Z));
}

// ------------------------------------------------------------------------------------------------
// Déroulé
// ------------------------------------------------------------------------------------------------

void AArcBossForgeron::Go(const FVector& Goal, float Dt)
{
	const FVector Here = GetActorLocation();
	const FArcMonsterDef& D = Def(Kind);
	PathCd -= Dt;
	if (PathCd <= 0.f || FVector::Dist2D(PathAim, Here) < 40.f)
	{
		PathAim = AArcArena::Steer(Here, Goal, D.Radius);
		PathCd = 0.12f;
	}
	// Coincé loin de son but, ou hors de la map : il revient au point libre voisin.
	StillTime += Dt;
	if (FVector::Dist2D(StillFrom, Here) > 50.f) { StillFrom = Here; StillTime = 0.f; }
	if ((StillTime > 2.5f && FVector::Dist2D(Here, Goal) > 450.f) || !AArcArena::IsInside(Here))
	{
		StillTime = 0.f;
		const FVector Out = AArcArena::Safe(FMath::Lerp(Here, PathAim, 0.3f), D.Radius + 15.f);
		SetActorLocation(FVector(Out.X, Out.Y, FMath::Max(Here.Z, AArcArena::FloorHeight(Out) + D.HalfHeight + 5.f)), false, nullptr, ETeleportType::TeleportPhysics);
	}
	AddMovementInput((PathAim - Here).GetSafeNormal2D(), 1.f);
}

void AArcBossForgeron::ThinkAI(float Dt)
{
	const bool bBusy = Brain.Changing() || Brain.GetMove() == ArcForge::EMove::Pied;
	bControlImmune = bBusy; // rien n'arrête un changement de phase, ni un bond déjà parti
	if (!CanAct() && !bBusy)
	{
		Brain.Interrupt();
		Move = uint8(Brain.GetMove());
		SetAim(ArcForge::EMove::Marche, 0.f);
		return;
	}

	if (!Target.IsValid() || Target->IsDead() || (Brain.GetMove() == ArcForge::EMove::Marche && FMath::FRand() < Dt * 0.4f)) Target = FindTarget();
	const AArcCharacterBase* Prey = Target.Get();
	const FVector Here = GetActorLocation(), PreyAt = Prey ? Prey->GetActorLocation() : Here;
	const ArcForge::FOrder O = Brain.Step(Dt, { float(Here.X), float(Here.Y) }, GetActorRotation().Yaw, Prey != nullptr, { float(PreyAt.X), float(PreyAt.Y) }, GetHealthPct(), AArcArena::Plan());

	SetActorRotation(FRotator(0.f, O.Yaw, 0.f));
	if (O.bLeap) SetActorLocation(FVector(O.Put.X, O.Put.Y, AArcArena::FloorHeight(FVector(O.Put.X, O.Put.Y, Here.Z)) + Def(Kind).HalfHeight + 3.f), false, nullptr, ETeleportType::TeleportPhysics);
	else if (O.Speed > 0.f)
	{
		SpeedMul = O.Speed / Def(Kind).Speed;
		Go(FVector(O.Goal.X, O.Goal.Y, Here.Z), Dt);
	}

	if (O.Start != ArcForge::EMove::Marche) Announce(O.Start, O.Warn);
	else if (Aim.Move != 0) SetAim(ArcForge::EMove(Aim.Move), 0.f);
	if (O.bHit)
	{
		Strike();
		SetAim(ArcForge::EMove::Marche, 0.f);
	}
	if (O.Blow > 0) Blow(O.Change, O.Blow);
	if (O.bErupt && Lava) Lava->Erupt();
	if (O.bIgnite) Ignite();
	Move = uint8(Brain.GetMove());
	Phase = uint8(Brain.GetPhase());
}

void AArcBossForgeron::Announce(ArcForge::EMove M, float Warn)
{
	AArcGameState* GS = ArcRules::GS(this);
	switch (M)
	{
	case ArcForge::EMove::BalaieG:
	case ArcForge::EMove::BalaieD:
		Anim->ServerPlay(M == ArcForge::EMove::BalaieG ? EArcMonsterAct::ForgeBalaieG : EArcMonsterAct::ForgeBalaieD, Warn);
		SetAim(M, Warn);
		break;

	case ArcForge::EMove::Ecrase:
		Anim->ServerPlay(EArcMonsterAct::ForgeEcrase, Warn);
		SetAim(M, Warn);
		break;

	case ArcForge::EMove::Pied:
		Anim->ServerPlay(EArcMonsterAct::ForgePied, Warn);
		SetAim(M, Warn);
		break;

	case ArcForge::EMove::VersEnclume:
		GetStatus()->Clear();
		if (!GS) break;
		if (Brain.GetPhase() == 0) GS->MulticastAnnounce(TEXT("Il va frapper son enclume"), TEXT("Intouchable : la lave va couler dans les bassins"), Forgeron::Ember);
		else if (Brain.GetPhase() == 1) GS->MulticastAnnounce(TEXT("Il retourne à son enclume"), TEXT("La lave va jaillir : esquivez, ou mouillez-vous"), Forgeron::Ember);
		else GS->MulticastAnnounce(TEXT("Trois coups sur l'enclume"), TEXT("Il va prendre feu : l'eau vous protège"), Forgeron::Ember);
		break;

	case ArcForge::EMove::Enclume:
		Anim->ServerPlay(EArcMonsterAct::ForgeEnclume, Warn);
		break;

	case ArcForge::EMove::Colere:
		Anim->ServerPlay(EArcMonsterAct::ForgeColere, Warn);
		if (Lava) Lava->Rain(OnFloor({ float(GetActorLocation().X), float(GetActorLocation().Y) }), Warn + 0.5f);
		Cue(TEXT("forge_lave_tombe"), GetActorLocation());
		break;

	default:
		break;
	}
}

void AArcBossForgeron::Blow(int32 Change, int32 Count)
{
	const ArcMap::FPt A = AArcArena::Plan().Anvil;
	const FVector Top = OnFloor(A) + FVector(0, 0, 40);
	AArcGameState* GS = ArcRules::GS(this);
	if (GS)
	{
		GS->MulticastBurst(Top, 150.f + 40.f * Count, Arc::ElementColor(EArcElement::Fire));
		if (Change == 2) GS->MulticastText(Top + FVector(0, 0, 200), Count == 1 ? TEXT("UN !") : Count == 2 ? TEXT("DEUX !") : TEXT("TROIS !"), Forgeron::Ember, true);
	}
	if (Change == 0 && Lava) Lava->Pour();
}

void AArcBossForgeron::Ignite()
{
	bOnFire = true;
	OnRep_OnFire();
	Say(TEXT("ÇA CHAUFFE !"), Forgeron::Ember);
	if (AArcGameState* GS = ArcRules::GS(this)) GS->MulticastBurst(GetActorLocation(), 320.f, Arc::ElementColor(EArcElement::Fire));
}

// ------------------------------------------------------------------------------------------------
// Coups
// ------------------------------------------------------------------------------------------------

void AArcBossForgeron::Hurt(AArcCharacterBase* C, float Damage, float Stun, float Push, bool bFire, const FVector& From)
{
	FArcHit H;
	H.Damage = Damage * (bOnFire ? Forgeron::FireMul : 1.f);
	H.bHeavy = true;
	H.Stun = Stun;
	H.Push = Push;
	H.From = From;
	if (bFire) H.Element = EArcElement::Fire;
	C->ReceiveHit(H, this);
}

void AArcBossForgeron::Strike()
{
	const ArcForge::FStrike& S = Brain.GetStrike();
	const FVector Here = GetActorLocation(), At = OnFloor(S.At);
	AArcGameState* GS = ArcRules::GS(this);

	TArray<AArcCharacterBase*> Hit;
	for (AArcCharacterBase* C : ArcRules::CharactersIn(GetWorld(), Here, ArcForge::SlamAhead + ArcForge::SlamRadius + 100.f))
	{
		const FVector P = C->GetActorLocation();
		if (!C->IsDead() && IsEnemyOf(C) && ArcForge::Reaches(S, { float(P.X), float(P.Y) }, C->GetSimpleCollisionRadius() * 0.5f)) Hit.Add(C);
	}

	switch (S.M)
	{
	case ArcForge::EMove::BalaieG:
	case ArcForge::EMove::BalaieD:
		for (AArcCharacterBase* C : Hit) Hurt(C, Forgeron::SweepDamage, 0.f, Forgeron::SweepPush, false, Here);
		if (GS) GS->MulticastSlash(Here, FRotator(0, S.Yaw, 0).Vector(), ArcForge::SweepRange, ArcForge::SweepHalf * 2.f, ArcLisible::Danger);
		break;

	case ArcForge::EMove::Ecrase:
		for (AArcCharacterBase* C : Hit) Hurt(C, Forgeron::SlamDamage, Forgeron::SlamStun, 0.f, bOnFire, Here);
		if (GS) GS->MulticastBurst(At + FVector(0, 0, 40), ArcForge::SlamRadius * 0.8f, bOnFire ? Arc::ElementColor(EArcElement::Fire) : Def(Kind).Color);
		if (Lava) Lava->Wave(At, bOnFire);
		Cue(bOnFire ? TEXT("forge_frappe_feu") : TEXT("forge_vent"), At);
		break;

	case ArcForge::EMove::Pied:
	{
		// un seul pied, une seule face : le plus proche
		AArcCharacterBase* Face = nullptr;
		for (AArcCharacterBase* C : Hit)
		{
			if (!Face || FVector::Dist2D(C->GetActorLocation(), At) < FVector::Dist2D(Face->GetActorLocation(), At)) Face = C;
		}
		if (!Face) break;
		Hurt(Face, Forgeron::KickDamage, 0.f, Forgeron::KickPush, false, Here);
		if (GS)
		{
			GS->MulticastBurst(Face->GetActorLocation() + FVector(0, 0, 50), 130.f, ArcLisible::Danger);
			GS->MulticastText(Face->GetActorLocation() + FVector(0, 0, 130), TEXT("EN PLEINE FACE !"), Forgeron::Ember, true);
		}
		break;
	}

	default:
		break;
	}
	if (bOnFire && Lava) Lava->Put(ArcForge::Trail(AArcArena::Plan(), S));
}

void AArcBossForgeron::OnDied(AArcCharacterBase* Killer)
{
	Super::OnDied(Killer);
	if (Lava) Lava->Cool();
	Say(TEXT("Mon pied..."), Forgeron::Ember);
}
