#include "ArcCharacterBase.h"
#include "ArcConfort.h"
#include "ArcPlayerController.h"
#include "ArcRoster.h"
#include "ArcCine.h"
#include "ArcArena.h"
#include "ArcBalanceCore.h"
#include "ArcModel.h"
#include "ArcSoulCore.h"
#include "ArcStatusComponent.h"
#include "ArcWater.h"
#include "ArcElements.h"
#include "ArcRules.h"
#include "ArcGameState.h"
#include "ArcPlayerState.h"
#include "ArcGameMode.h"
#include "ArcFx.h"
#include "ArcDeck.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"

AArcCharacterBase::AArcCharacterBase()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	SetReplicateMovement(true);

	Status = CreateDefaultSubobject<UArcStatusComponent>(TEXT("Status"));

	Visual = CreateDefaultSubobject<USceneComponent>(TEXT("Visual"));
	Visual->SetupAttachment(GetCapsuleComponent());
	Visual->SetRelativeLocation(FVector(0, 0, -GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight()));

	GetMesh()->SetVisibility(false);
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	UCharacterMovementComponent* M = GetCharacterMovement();
	M->bOrientRotationToMovement = true;
	M->RotationRate = FRotator(0, 720, 0);
	M->MaxStepHeight = 50.f;
	M->JumpZVelocity = 520.f;
	M->AirControl = 0.35f;
	M->BrakingDecelerationFlying = 1200.f;
	M->MaxFlySpeed = 300.f;
	bUseControllerRotationYaw = false;
	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;
}

void AArcCharacterBase::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AArcCharacterBase, Health);
	DOREPLIFETIME(AArcCharacterBase, MaxHealth);
	DOREPLIFETIME(AArcCharacterBase, bDead);
	DOREPLIFETIME(AArcCharacterBase, Team);
	DOREPLIFETIME(AArcCharacterBase, HurtCounter);
	DOREPLIFETIME(AArcCharacterBase, bMetal);
	DOREPLIFETIME(AArcCharacterBase, bFireCreature);
	DOREPLIFETIME(AArcCharacterBase, bBones);
	DOREPLIFETIME(AArcCharacterBase, bAquatic);
	DOREPLIFETIME(AArcCharacterBase, bBoss);
	DOREPLIFETIME(AArcCharacterBase, bFireImmune);
	DOREPLIFETIME(AArcCharacterBase, bSwimAlways);
	DOREPLIFETIME(AArcCharacterBase, bStormborn);
	DOREPLIFETIME(AArcCharacterBase, Armor);
	DOREPLIFETIME(AArcCharacterBase, Shaken);
}

void AArcCharacterBase::BeginPlay()
{
	if (UArcRoster* R = UArcRoster::Get(GetWorld())) R->Everyone.AddUnique(this);
	Super::BeginPlay();
	StatusLight = NewObject<UPointLightComponent>(this);
	StatusLight->SetupAttachment(GetCapsuleComponent());
	StatusLight->SetIntensityUnits(ELightUnits::Candelas);
	StatusLight->SetAttenuationRadius(500.f);
	StatusLight->SetCastShadows(false);
	Arc::SoftLight(StatusLight);
	StatusLight->SetIntensity(0.f);
	StatusLight->RegisterComponent();
}

void AArcCharacterBase::EndPlay(const EEndPlayReason::Type Reason)
{
	if (UArcRoster* R = UArcRoster::Get(GetWorld())) R->Everyone.RemoveSwap(this);
	Super::EndPlay(Reason);
}

UStaticMeshComponent* AArcCharacterBase::Part(const TCHAR* Shape, const FVector& Loc, const FVector& Scale, const FRotator& Rot, const FLinearColor& Color, float Glow)
{
	UStaticMeshComponent* C = Arc::AddPart(this, Visual, Shape, Loc, Scale, Rot, Color, Glow);
	if (UMaterialInstanceDynamic* MID = Cast<UMaterialInstanceDynamic>(C->GetMaterial(0)))
	{
		RegisterTint(MID, Color, Glow);
	}
	return C;
}

void AArcCharacterBase::RegisterTint(UMaterialInstanceDynamic* MID, const FLinearColor& Base, float Glow)
{
	FArcTintPart P;
	P.MID = MID;
	P.Base = Base;
	P.BaseGlow = Glow;
	Tints.Add(P);
}

bool AArcCharacterBase::BuildModel(const TCHAR* Name, float Scale)
{
	if (Model) { Model->Clear(); Model = nullptr; }
	Model = UArcModel::Build(this, Visual, Name, Scale);
	if (!Model) return false;
	RegisterTint(Model->BodyMID, FLinearColor::White, 0.f);
	return true;
}

void AArcCharacterBase::AnimateModel(float Dt, float Back, float Strike, float Fly, bool bAsleep)
{
	if (!Model) return;
	FArcPose P;
	P.Speed = GetVelocity().Size2D();
	P.Back = Back;
	P.Strike = Strike;
	P.Fly = Fly;
	if (bDead || bAsleep) P.Face = EArcFace::Mort;
	else if (GetWorld()->GetTimeSeconds() - LastHurtLocal < 0.3) P.Face = EArcFace::Touche;
	else if (Back > 0.f || Strike > 0.05f) P.Face = EArcFace::Attaque;
	else if (GetHealthPct() < 0.25f) P.Face = EArcFace::Peur;
	Model->Animate(Dt, P);
}

float AArcCharacterBase::GetVisualHeight() const
{
	return GetCapsuleComponent()->GetScaledCapsuleHalfHeight() * 2.f + 30.f;
}

FVector AArcCharacterBase::GetCenter() const
{
	return GetActorLocation();
}

float AArcCharacterBase::GetFeetZ() const
{
	return GetActorLocation().Z - GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
}

bool AArcCharacterBase::HasStatus(EArcStatus S) const
{
	return Status && Status->Has(S);
}

bool AArcCharacterBase::CanAct() const
{
	return !bDead && !HasStatus(EArcStatus::Stunned) && !HasStatus(EArcStatus::Frozen) && !HasStatus(EArcStatus::Dancing) && !HasStatus(EArcStatus::Asleep)
		&& !HasStatus(EArcStatus::Staggered) && !HasStatus(EArcStatus::Flung) && !IsOverboard();
}

bool AArcCharacterBase::IsConductive() const
{
	return bMetal || bInWater || HasStatus(EArcStatus::Wet);
}

bool AArcCharacterBase::IsEnemyOf(const AArcCharacterBase* Other) const
{
	if (!Other || Other == this) return false;
	if (Team == EArcTeam::Neutral || Other->Team == EArcTeam::Neutral) return true;
	return Team != Other->Team;
}

uint32 AArcCharacterBase::GetComboState() const
{
	const uint32 S = Status->Mask();
	const auto Bit = [S](EArcStatus What, uint32 On) { return S >> uint32(What) & 1u ? On : 0u; };
	uint32 Out = Bit(EArcStatus::Wet, ArcConfort::OnWet) | Bit(EArcStatus::Burning, ArcConfort::OnBurning) | Bit(EArcStatus::Chilled, ArcConfort::OnChilled)
		| Bit(EArcStatus::Frozen, ArcConfort::OnFrozen) | Bit(EArcStatus::Oiled, ArcConfort::OnOiled);
	if (bInWater) Out |= ArcConfort::OnWet;
	if (bControlImmune || bFireCreature || (bBoss && GetWorld()->GetTimeSeconds() < SteadyUntil)) Out |= ArcConfort::OnImmune;
	return Out;
}

float AArcCharacterBase::OutgoingDamageMul(EArcElement El) const
{
	float M = DamageMul;
	if (HasStatus(EArcStatus::Frenzy)) M *= 1.35f;
	if (bStormborn && El == EArcElement::Lightning) M *= 1.3f;
	return M;
}

void AArcCharacterBase::FloatText(const FString& Text, const FLinearColor& Color, bool bBig)
{
	if (AArcGameState* GS = ArcRules::GS(this))
	{
		GS->MulticastText(GetActorLocation() + FVector(FMath::FRandRange(-30.f, 30.f), FMath::FRandRange(-30.f, 30.f), GetVisualHeight() * 0.6f), Text, Color, bBig);
	}
}

// ------------------------------------------------------------------------------------------------
// Statuts et éléments : chaque règle est indépendante.
// ------------------------------------------------------------------------------------------------

void AArcCharacterBase::AddStatus(EArcStatus S, float Duration)
{
	if (!HasAuthority() || bDead || Duration <= 0.f) return;
	if (bControlImmune && (S == EArcStatus::Stunned || S == EArcStatus::Frozen || S == EArcStatus::Slowed || S == EArcStatus::Dancing || S == EArcStatus::Asleep)) return;
	if (S == EArcStatus::Wet && bFireCreature)
	{
		Douse();
		if (bDead) return;
	}
	if (S == EArcStatus::Burning && (bFireCreature || bFireImmune || HasStatus(EArcStatus::Shielded))) return;
	if (S == EArcStatus::Frozen && bFireCreature) return;
	if (S == EArcStatus::Poisoned && bBones) return;
	if (bBoss && (S == EArcStatus::Stunned || S == EArcStatus::Frozen || S == EArcStatus::Dancing))
	{
		// Une seule règle pour tous les boss : arrêté un court moment, puis plus du tout pendant BossSteady, quel que soit l'effet et le héros.
		const double T = GetWorld()->GetTimeSeconds();
		if (T < SteadyUntil)
		{
			if (T >= NextSteadyText && CanAct())
			{
				NextSteadyText = SteadyUntil; // dit une seule fois : l'écran reste clair
				FloatText(TEXT("Résiste"), FLinearColor(0.75f, 0.75f, 0.8f));
			}
			return;
		}
		Duration *= ArcBalance::BossHold;
		SteadyUntil = T + Duration + ArcBalance::BossSteady;
	}
	// pour un ennemi, le logo au-dessus de lui suffit
	if (Team == EArcTeam::Heroes && (S == EArcStatus::Stunned || S == EArcStatus::Frozen || S == EArcStatus::Dancing) && !HasStatus(S))
	{
		FloatText(Arc::StatusName(S), Arc::StatusColor(S));
	}
	Status->Add(S, Duration);
}

void AArcCharacterBase::SetDrunk(float Seconds)
{
	if (!HasAuthority() || bDead || bBoss || Seconds == 0.f) return;
	const bool bHero = Team == EArcTeam::Heroes;
	const float Left = Status->Remaining(EArcStatus::Drunk);
	if (Seconds < 0.f) Seconds = ArcSoul::Forever;
	else if (bHero) Seconds = FMath::Min(Left + Seconds, FMath::Max(Seconds, ArcSoul::HeroMax)); // boire encore prolonge, jusqu'à une limite
	if (Left <= 0.f)
	{
		NextHic = GetWorld()->GetTimeSeconds() + FMath::FRandRange(ArcSoul::HicMin, ArcSoul::HicMax);
		if (bHero) FloatText(Arc::StatusName(EArcStatus::Drunk), Arc::StatusColor(EArcStatus::Drunk));
	}
	AddStatus(EArcStatus::Drunk, Seconds);
}

void AArcCharacterBase::FallAsleep(float Duration, float Blow, float Blast, float BlastRadius, AArcCharacterBase* Singer)
{
	if (!HasAuthority() || bDead) return;
	if (bBoss)
	{
		// entre le chanteur et le boss : la tête d'un géant peut être hors de l'image, et ses chiffres de dégâts y sont
		AArcGameState* GS = ArcRules::GS(this);
		if (!Singer || !GS) return;
		const FVector To = GetActorLocation() - Singer->GetActorLocation();
		const FVector At = Singer->GetActorLocation() + To.GetSafeNormal2D() * FMath::Min(220.f, float(To.Size2D())) + FVector(0, 0, 150.f);
		GS->MulticastText(At, TEXT("Ne dort pas"), Arc::StatusColor(EArcStatus::Asleep), true);
		return;
	}
	SleepBlow = Blow;
	SleepBlast = Blast;
	SleepBlastRadius = BlastRadius;
	SleepSinger = Singer;
	AddStatus(EArcStatus::Asleep, Duration);
}

void AArcCharacterBase::Douse()
{
	// Au plus une fois par seconde : la pluie et les flaques mouillent sans arrêt.
	const double T = GetWorld()->GetTimeSeconds();
	if (T < NextDouse) return;
	NextDouse = T + 1.0;

	const float Amount = FMath::RoundToFloat(bBoss ? MaxHealth * 0.15f : FMath::Max(40.f, MaxHealth * 0.8f));
	AArcPlayerState::CreditDamage(LastHitBy.Get(), this, FMath::Min(Health, Amount));
	if (!bGodMode) Health = FMath::Max(0.f, Health - Amount);
	++HurtCounter;
	OnRep_Hurt();
	FloatText(TEXT("Éteint"), Arc::StatusColor(EArcStatus::Wet), true);
	if (AArcGameState* GS = ArcRules::GS(this))
	{
		GS->MulticastText(GetActorLocation() + FVector(0, 0, GetVisualHeight()), FString::FromInt(int32(Amount)), Arc::ElementColor(EArcElement::Water), true);
		GS->MulticastBurst(GetActorLocation(), 180.f, FLinearColor(0.8f, 0.85f, 0.9f));
	}
	if (Health <= 0.f) Kill(LastHitBy.Get());
}

void AArcCharacterBase::ApplyElement(EArcElement El, AArcCharacterBase* Source)
{
	if (!HasAuthority() || bDead) return;
	AArcGameState* GS = ArcRules::GS(this);
	switch (El)
	{
	case EArcElement::Fire:
		if (HasStatus(EArcStatus::Frozen))
		{
			Status->Remove(EArcStatus::Frozen);
			FloatText(TEXT("Dégel"), FLinearColor(1.f, 0.6f, 0.35f));
		}
		if (HasStatus(EArcStatus::Wet) && !bInWater)
		{
			Status->Remove(EArcStatus::Wet);
			FloatText(TEXT("Vapeur"), FLinearColor(0.85f, 0.9f, 0.95f));
			if (GS) GS->MulticastBurst(GetActorLocation() + FVector(0, 0, 60), 140.f, FLinearColor(0.8f, 0.85f, 0.9f));
			return;
		}
		if (HasStatus(EArcStatus::Oiled))
		{
			Status->Remove(EArcStatus::Oiled);
			ArcConfort::Combo(Source, ArcConfort::ECombo::Oil);
			ArcRules::OilBlast(GetWorld(), GetActorLocation(), Source);
			AddStatus(EArcStatus::Burning, 8.f);
			return;
		}
		if (!bInWater) AddStatus(EArcStatus::Burning, 4.f);
		break;

	case EArcElement::Cold:
		if (HasStatus(EArcStatus::Burning))
		{
			Status->Remove(EArcStatus::Burning);
			FloatText(TEXT("Éteint"), Arc::StatusColor(EArcStatus::Chilled));
			return;
		}
		if (HasStatus(EArcStatus::Wet) || HasStatus(EArcStatus::Chilled) || bInWater)
		{
			const bool bWas = HasStatus(EArcStatus::Frozen);
			Status->Remove(EArcStatus::Chilled);
			AddStatus(EArcStatus::Frozen, 2.5f);
			if (!bWas && HasStatus(EArcStatus::Frozen)) ArcConfort::Combo(Source, ArcConfort::ECombo::Ice); // un boss qui résiste ne rapporte rien
		}
		else
		{
			AddStatus(EArcStatus::Chilled, 4.f);
		}
		break;

	case EArcElement::Lightning:
		AddStatus(EArcStatus::Shocked, 1.3f);
		if ((HasStatus(EArcStatus::Wet) || bInWater) && !bStormborn)
		{
			const bool bWas = HasStatus(EArcStatus::Stunned);
			AddStatus(EArcStatus::Stunned, 1.2f);
			if (!bWas && HasStatus(EArcStatus::Stunned)) ArcConfort::Combo(Source, ArcConfort::ECombo::Storm);
		}
		break;

	case EArcElement::Water:
		if (HasStatus(EArcStatus::Burning))
		{
			Status->Remove(EArcStatus::Burning);
			if (GS) GS->MulticastBurst(GetActorLocation() + FVector(0, 0, 60), 120.f, FLinearColor(0.8f, 0.85f, 0.9f));
		}
		if (bFireCreature && Source && IsEnemyOf(Source)) LastHitBy = Source; // l'élimination revient à celui qui l'a mouillée
		AddStatus(EArcStatus::Wet, 8.f);
		break;

	case EArcElement::Oil:
		AddStatus(EArcStatus::Oiled, 10.f);
		if (HasStatus(EArcStatus::Burning))
		{
			Status->Remove(EArcStatus::Burning);
			Status->Remove(EArcStatus::Oiled);
			ArcConfort::Combo(Source, ArcConfort::ECombo::Oil);
			ArcRules::OilBlast(GetWorld(), GetActorLocation(), Source);
			AddStatus(EArcStatus::Burning, 8.f);
		}
		break;

	case EArcElement::Poison:
		AddStatus(EArcStatus::Poisoned, 5.f);
		break;

	case EArcElement::Wind:
		// il sèche, attise ce qui brûle, et chahute ce qui vole
		if (HasStatus(EArcStatus::Wet) && !bInWater) Status->Remove(EArcStatus::Wet);
		if (HasStatus(EArcStatus::Burning)) AddStatus(EArcStatus::Burning, Status->Remaining(EArcStatus::Burning) + 2.f);
		if (bHovering && !bBoss && BaseSpeed > 0.f && Source) // une tentacule est ancrée : lancée en l'air, elle traverserait le sol
		{
			const FVector Away = (GetActorLocation() - Source->GetActorLocation()).GetSafeNormal2D();
			LaunchCharacter(Away * 650.f + FVector(0, 0, 60.f), true, true);
		}
		break;

	default:
		break;
	}
}

float AArcCharacterBase::ReceiveHit(const FArcHit& H, AArcCharacterBase* Source)
{
	if (!HasAuthority() || bDead) return 0.f;
	AArcGameState* GS = ArcRules::GS(this);

	float M = 1.f;
	if (Source && Source != this) M *= Source->OutgoingDamageMul(H.Element);
	if (HasStatus(EArcStatus::Marked)) M *= 1.3f;
	if (HasStatus(EArcStatus::Shielded)) M *= 0.5f;
	M *= FMath::Clamp(1.f - Armor, 0.15f, 1.f);
	if (H.bHeavy && HasStatus(EArcStatus::Frozen))
	{
		M *= 1.8f;
		Status->Remove(EArcStatus::Frozen);
		FloatText(TEXT("Brisé"), Arc::StatusColor(EArcStatus::Frozen), true);
		if (Source && IsEnemyOf(Source)) ArcConfort::Combo(Source, ArcConfort::ECombo::Shatter);
		if (GS) GS->MulticastBurst(GetActorLocation(), 160.f, Arc::StatusColor(EArcStatus::Frozen));
	}
	// un poison ou une brûlure ne réveille pas : il faut un vrai coup
	const bool bWoken = H.Damage > 0.f && !H.bDot && HasStatus(EArcStatus::Asleep);
	if (bWoken)
	{
		M *= SleepBlow;
		Status->Remove(EArcStatus::Asleep);
		FloatText(TEXT("Debout !"), Arc::StatusColor(EArcStatus::Asleep), true);
	}
	if (H.Element == EArcElement::Lightning && IsConductive()) M *= 1.5f;
	if (H.Element == EArcElement::Fire && (HasStatus(EArcStatus::Wet) || bInWater)) M *= 0.5f;
	if (H.Element == EArcElement::Fire && (bFireCreature || bFireImmune)) M = 0.f;
	if (H.Element == EArcElement::Poison && bBones) M = 0.f;
	M *= IncomingDamageMul(H);
	if (Source) M *= ResistFrom(*Source);

	float Raw = FMath::RoundToFloat(H.Damage * M);
	const bool bTogether = Raw > 0.f && Source && Source->bBoss && Team == EArcTeam::Heroes && !IsServant() && !H.bDot;
	if (bTogether) Raw = BossBlows.Keep(Arc::Now(this), Raw);
	const float Amount = Endure(Raw);
	if (Amount > 0.f)
	{
		AArcPlayerState::CreditDamage(Source, this, FMath::Min(Health, Amount));
		if (!bGodMode) Health = FMath::Max(0.f, Health - Amount);
		if (Source) LastHitBy = Source;
		if (!H.bDot)
		{
			++HurtCounter;
			OnRep_Hurt();
		}
		const bool bHeroVictim = Team == EArcTeam::Heroes;
		FLinearColor Col = bHeroVictim ? FLinearColor(1.f, 0.3f, 0.25f) : (H.Element != EArcElement::None ? Arc::ElementColor(H.Element) : FLinearColor(1.f, 0.9f, 0.7f));
		if (GS && !IsServant() && !H.bDot) // les dégâts sur la durée se lisent sur la barre et la pastille, pas en pluie de petits chiffres
		{
			GS->MulticastDamage(this, GetActorLocation() + FVector(0, 0, GetVisualHeight() * 0.5f), Amount, Col, Source, H.bDot);
		}
		if (Source && Source->HasStatus(EArcStatus::Frenzy))
		{
			Source->Heal(Amount * 0.2f, false);
		}
	}
	else if (M == 0.f && H.Element != EArcElement::None && !H.bDot)
	{
		FloatText(TEXT("Immunisé"), FLinearColor(0.7f, 0.7f, 0.7f));
	}

	if (H.Element != EArcElement::None) ApplyElement(H.Element, Source);
	if (H.Stun > 0.f) AddStatus(EArcStatus::Stunned, H.Stun);
	if (H.Bleed > 0.f) AddStatus(EArcStatus::Bleeding, H.Bleed);
	if (H.Mark > 0.f) AddStatus(EArcStatus::Marked, H.Mark);
	if (H.Push > 0.f && !bBoss && !bDead && BaseSpeed > 0.f) // un tentacule est ancré : il ne s'envole pas
	{
		FVector D = GetActorLocation() - H.From;
		D.Z = 0;
		if (D.IsNearlyZero()) D = FVector(FMath::FRandRange(-1.f, 1.f), FMath::FRandRange(-1.f, 1.f), 0);
		LaunchCharacter(D.GetSafeNormal() * H.Push + FVector(0, 0, 250), true, true);
	}
	else if (Amount > 0.f && !H.bDot && !bBoss && BaseSpeed > 0.f && Team == EArcTeam::Monsters && !H.From.IsZero())
	{
		// petit recul à chaque coup : l'ennemi accuse le choc (les gros bougent moins), sans pouvoir être bloqué en boucle
		const double T = GetWorld()->GetTimeSeconds();
		const FVector D = (GetActorLocation() - H.From).GetSafeNormal2D();
		if (T >= NextFlinch && !D.IsNearlyZero())
		{
			NextFlinch = T + 0.3;
			const float Weight = FMath::Clamp(34.f / GetCapsuleComponent()->GetScaledCapsuleRadius(), 0.3f, 1.1f);
			GetCharacterMovement()->AddImpulse(D * (H.bHeavy ? 620.f : 380.f) * Weight, true);
		}
	}

	// Un vrai coup dérange le geste de la victime.
	if (Amount > 0.f && !H.bDot && !H.bNoStagger && Source && Source->IsEnemyOf(this) && Health > 0.f) ShakePosture(Amount / FMath::Max(1.f, MaxHealth), H.bHeavy);

	// La foudre saute d'un conducteur à l'autre, et son courant court dans l'eau où l'on se tient.
	if (H.Element == EArcElement::Lightning && !H.bNoChain)
	{
		ArcRules::LightningChain(this, Source, H.Damage);
		if (AArcElements* El = AArcElements::Get(GetWorld()); El && (bInWater || El->IsWet(FVector(GetActorLocation().X, GetActorLocation().Y, GetFeetZ())))) El->Shock(GetActorLocation(), 60.f, H.Damage, Source);
	}

	if (Health <= 0.f && !bDead)
	{
		Kill(Source ? Source : LastHitBy.Get());
	}
	if (H.Blast > 0.f) Fling(H.From, H.Blast); // après la mort éventuelle : le corps part aussi
	// il ne dort plus : la chaîne passe une seule fois par chacun
	if (bWoken && SleepBlast > 0.f && SleepSinger.IsValid()) ArcRules::Explode(GetWorld(), ArcRules::GroundPoint(GetWorld(), GetActorLocation()), SleepBlastRadius, SleepBlast, EArcElement::None, SleepSinger.Get());
	if (Source && Source != this && Amount > 0.f && !H.bDot)
	{
		Source->OnDealtHit(this, H, Amount, bDead);
		if (!bDead) OnHurt(Source);
	}
	return Amount;
}

// ------------------------------------------------------------------------------------------------
// Équilibre et corps projetés (réglages : ArcChocCore.h)
// ------------------------------------------------------------------------------------------------

const ArcChoc::FRule& AArcCharacterBase::PostureRule() const
{
	if (bBoss) return ArcChoc::Boss;
	if (Team == EArcTeam::Heroes) return ArcChoc::Hero;
	return GetCapsuleComponent()->GetScaledCapsuleRadius() >= ArcChoc::BigRadius ? ArcChoc::Big : ArcChoc::Small;
}

void AArcCharacterBase::ShakePosture(float Share, bool bHeavy)
{
	if (!HasAuthority() || bDead || IsServant()) return;
	const double T = GetWorld()->GetTimeSeconds();
	const ArcChoc::FRule& R = PostureRule();
	const bool bFull = Posture.Hit(T, Share, bHeavy, IsArming(), R);
	if (!bFull || T < SteadyUntil || HoldsFirm() || !CanAct()) return; // une jauge pleine attend le prochain coup
	Posture.Empty();
	SteadyUntil = T + R.Time + (bBoss ? ArcBalance::BossSteady : R.Steady);
	Status->Add(EArcStatus::Staggered, R.Time);
	OnStaggered();
	if (bBoss)
	{
		NextSteadyText = T + R.Time;
		FloatText(TEXT("Déséquilibré !"), FLinearColor(1.f, 0.85f, 0.4f), true);
	}
}

void AArcCharacterBase::Fling(const FVector& From, float Speed)
{
	if (!HasAuthority() || Team != EArcTeam::Monsters || bBoss || bControlImmune || BaseSpeed <= 0.f || HasStatus(EArcStatus::Frozen)) return;
	const double T = GetWorld()->GetTimeSeconds();
	if (!bDead && (bFlung || T < NextFling)) return;
	FVector D = (GetActorLocation() - From).GetSafeNormal2D();
	if (D.IsNearlyZero()) D = FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f).Vector();
	Speed *= ArcChoc::Weight(GetCapsuleComponent()->GetScaledCapsuleRadius());

	UCharacterMovementComponent* M = GetCharacterMovement();
	if (!bFlung)
	{
		FlungFriction = M->GroundFriction;
		FlungBrake = M->BrakingDecelerationWalking;
	}
	M->GroundFriction = ArcChoc::SlideFriction;
	M->BrakingDecelerationWalking = ArcChoc::SlideBrake;
	bFlung = true;
	bFlungDown = bFlungHit = false;
	FlungAge = WallHit = 0.f;
	FlungRoom = KeptRoom = AArcArena::RoomAt(GetActorLocation());
	KeptAt = GetActorLocation();
	Status->Add(EArcStatus::Flung, ArcChoc::FlingMax + ArcChoc::DownTime + ArcChoc::RiseTime);
	LaunchCharacter(D * Speed + FVector(0, 0, ArcChoc::Lift(Speed)), true, true);
	if (!bDead) OnStaggered();
}

void AArcCharacterBase::MoveBlockedBy(const FHitResult& Impact)
{
	Super::MoveBlockedBy(Impact);
	if (!bFlung || bFlungDown || bFlungHit || FMath::Abs(Impact.ImpactNormal.Z) > 0.5f || Cast<APawn>(Impact.GetActor())) return;
	// noté seulement : on est au milieu du calcul du déplacement, la suite se fait dans TickFling
	const FVector N = FVector(Impact.ImpactNormal).GetSafeNormal2D(), V = GetCharacterMovement()->Velocity * FVector(1, 1, 0);
	const float Into = -float(FVector::DotProduct(V, N));
	if (Into < ArcChoc::WallSpeed) return;
	bFlungHit = true;
	WallHit = Into;
	WallNormal = N;
	WallAlong = V + N * Into;
}

void AArcCharacterBase::TickFling(float Dt)
{
	if (!bFlung) return;
	FlungAge += Dt;
	if (WallHit > 0.f)
	{
		const float Speed = WallHit;
		WallHit = 0.f;
		LaunchCharacter(WallNormal * Speed * ArcChoc::WallBounce + WallAlong * ArcChoc::WallSlide + FVector(0, 0, ArcChoc::WallHop), true, true);
		if (!bDead)
		{
			FArcHit H;
			H.Damage = MaxHealth * ArcChoc::WallShare(Speed);
			H.bHeavy = true;
			H.bNoStagger = true;
			ReceiveHit(H, LastHitBy.Get());
		}
	}
	else if (!bFlungDown && FlungAge > 0.1f && (!GetCharacterMovement()->IsFalling() || FlungAge > ArcChoc::FlingMax))
	{
		bFlungDown = true;
		Status->Remove(EArcStatus::Flung);
		Status->Add(EArcStatus::Flung, ArcChoc::DownTime + ArcChoc::RiseTime);
	}
	else if (bFlungDown && !bDead && !HasStatus(EArcStatus::Flung)) EndFling();
}

void AArcCharacterBase::KeepInRoom()
{
	// les boss et les tentacules ont leurs propres déplacements
	if (Team != EArcTeam::Monsters || bBoss || BaseSpeed <= 0.f) return;
	const int32 Room = bFlung ? FlungRoom : AArcArena::LockedRoom();
	if (Room < 0) return;
	const FVector L = GetActorLocation();
	const float Low = AArcArena::FloorHeight(L) + GetSimpleCollisionHalfHeight();
	if (AArcArena::Holds(Room, L, bFlung ? GetSimpleCollisionRadius() : 0.f) && L.Z > Low - 60.f) // l'eau est 32 cm plus bas
	{
		KeptRoom = Room;
		KeptAt = L;
		return;
	}
	if (KeptRoom != Room) return; // pas encore entré : il sort d'une toile, ou il vient d'une autre salle
	const FVector V = GetCharacterMovement()->Velocity;
	SetActorLocation(FVector(KeptAt.X, KeptAt.Y, FMath::Max(L.Z, AArcArena::FloorHeight(KeptAt) + GetSimpleCollisionHalfHeight() - 40.f)), false, nullptr, ETeleportType::TeleportPhysics);
	GetCharacterMovement()->Velocity = FVector(0, 0, FMath::Max(0.0, V.Z));
	const float Speed = float(V.Size2D());
	if (bFlung && !bFlungDown && !bFlungHit && Speed >= ArcChoc::WallSpeed)
	{
		// le seuil se comporte comme un mur : TickFling le fait rebondir
		bFlungHit = true;
		WallHit = Speed;
		WallNormal = -V.GetSafeNormal2D();
		WallAlong = FVector::ZeroVector;
	}
}

void AArcCharacterBase::EndFling()
{
	bFlung = false;
	NextFling = GetWorld()->GetTimeSeconds() + ArcChoc::FlingSteady;
	GetCharacterMovement()->GroundFriction = FlungFriction;
	GetCharacterMovement()->BrakingDecelerationWalking = FlungBrake;
	// retombé hors de la map ou dans un recoin : le point libre voisin, comme pour un monstre coincé
	const FVector L = GetActorLocation();
	if (AArcArena::IsInside(L)) return;
	const FVector Out = AArcArena::Safe(L, GetSimpleCollisionRadius() + 15.f);
	SetActorLocation(FVector(Out.X, Out.Y, FMath::Max(L.Z, AArcArena::FloorHeight(Out) + GetSimpleCollisionHalfHeight() + 5.f)), false, nullptr, ETeleportType::TeleportPhysics);
}

float AArcCharacterBase::Heal(float Amount, bool bShowText)
{
	if (!HasAuthority() || bDead || Amount <= 0.f) return 0.f;
	const float Before = Health;
	Health = FMath::Min(MaxHealth, Health + Amount);
	if (bShowText && Health - Before >= 1.f)
	{
		FloatText(FString::Printf(TEXT("+%d"), int32(Health - Before)), FLinearColor(0.45f, 1.f, 0.45f));
	}
	return Health - Before;
}

void AArcCharacterBase::Kill(AArcCharacterBase* Killer)
{
	if (!HasAuthority() || bDead || CheatDeath()) return;
	bDead = true;
	Health = 0.f;
	bDiedBurning = HasStatus(EArcStatus::Burning);
	Status->Clear();
	OnRep_Dead();
	OnDied(Killer);
	if (AArcGameMode* GM = GetWorld()->GetAuthGameMode<AArcGameMode>())
	{
		GM->NotifyDeath(this, Killer);
	}
}

void AArcCharacterBase::OnRep_Dead()
{
	if (bDead)
	{
		GetCharacterMovement()->StopMovementImmediately();
		GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
		DeathAge = 0.f;
		if (StatusLight) StatusLight->SetIntensity(0.f);
	}
	else
	{
		GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
		if (Visual) Visual->SetRelativeRotation(FRotator::ZeroRotator);
	}
}

void AArcCharacterBase::OnRep_Hurt()
{
	UWorld* W = GetWorld();
	LastHurtLocal = W ? W->GetTimeSeconds() : 0.0;
	if (Team == EArcTeam::Heroes && IsLocallyControlled()) ArcConfort::Buzz(Cast<AArcPlayerController>(GetController()), ArcConfort::BuzzHurt);
	// un éclat par coup, avec un petit temps mort : dix coups à la seconde ne font pas dix étoiles
	if (W && Team == EArcTeam::Monsters && LastHurtLocal >= NextHitFx && GetNetMode() != NM_DedicatedServer)
	{
		NextHitFx = LastHurtLocal + 0.18;
		AArcFx::Hit(W, GetActorLocation(), GetSimpleCollisionRadius() * 1.6f, HitClay(), Health <= 0.f);
	}
	// Arrêt sur impact : le monstre touché se fige un instant, le coup paraît plus lourd. Jamais les héros ni les boss.
	if (W && Team == EArcTeam::Monsters && !bBoss && !bDead && LastHurtLocal >= NextFreeze)
	{
		NextFreeze = LastHurtLocal + 0.25;
		CustomTimeDilation = 0.05f;
		FTimerHandle H;
		W->GetTimerManager().SetTimer(H, FTimerDelegate::CreateWeakLambda(this, [this]() { CustomTimeDilation = 1.f; }), 0.075f, false);
	}
}

void AArcCharacterBase::UpdateHurtPunch()
{
	if (!Visual || Team != EArcTeam::Monsters || GetNetMode() == NM_DedicatedServer) return;
	// Écrasement bref du corps au moment du choc, sur la racine : marche avec n'importe quel modèle.
	const float T = float(GetWorld()->GetTimeSeconds() - LastHurtLocal) / 0.24f;
	if (T >= 1.f)
	{
		if (bPunched) Visual->SetRelativeScale3D(FVector::OneVector);
		bPunched = false;
		return;
	}
	bPunched = true;
	const float K = (bBoss ? 0.05f : 0.26f) * (1.f - T) * FMath::Cos(T * 5.f);
	Visual->SetRelativeScale3D(FVector(1.f + K, 1.f + K, 1.f - K));
}

void AArcCharacterBase::ServerLaunch_Implementation(FVector Velocity)
{
	if (bDead) return;
	LaunchCharacter(Velocity, true, true);
}

// ------------------------------------------------------------------------------------------------
// Tick
// ------------------------------------------------------------------------------------------------

void AArcCharacterBase::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UpdateHurtPunch();
	if (HasAuthority())
	{
		KeepInRoom();
		TickFling(DeltaSeconds);
	}

	if (bDead)
	{
		DeathAge += DeltaSeconds;
		if (Visual)
		{
			const float P = FMath::Clamp(DeathAge / 0.5f, 0.f, 1.f);
			Visual->SetRelativeRotation(FRotator(-85.f * P, 0, 0));
		}
		AnimateModel(DeltaSeconds);
		return;
	}

	if (HasAuthority())
	{
		if (IsDrunk() && GetWorld()->GetTimeSeconds() >= NextHic)
		{
			NextHic = GetWorld()->GetTimeSeconds() + FMath::FRandRange(ArcSoul::HicMin, ArcSoul::HicMax);
			FloatText(TEXT("Hic !"), Arc::StatusColor(EArcStatus::Drunk));
			if (AArcGameState* GS = ArcRules::GS(this)) GS->MulticastCue(TEXT("hoquet"), GetActorLocation());
		}
		// Dernier filet : passé sous le sol, on revient au point libre voisin au lieu de tomber sans fin.
		const FVector L = GetActorLocation();
		const bool bRider = AArcArena::IsTrain() && GetCharacterMovement()->MovementMode == MOVE_Flying; // un cavalier longe le train, plus bas que les toits
		if (!bRider && L.Z < AArcArena::FloorHeight(L) - 300.f)
		{
			const FVector Out = AArcArena::Safe(L, GetSimpleCollisionRadius() + 15.f);
			UE_LOG(LogTemp, Warning, TEXT("FILET %s sous le sol en %s"), *GetName(), *L.ToCompactString());
			GetCharacterMovement()->StopMovementImmediately();
			SetActorLocation(FVector(Out.X, Out.Y, AArcArena::FloorHeight(Out) + GetSimpleCollisionHalfHeight() + 5.f), false, nullptr, ETeleportType::TeleportPhysics);
		}
	}
	UpdateWater(DeltaSeconds);
	if (HasAuthority() || IsLocallyControlled())
	{
		UpdateMovementSpeed();
		TryMantle();
	}
	if (HasAuthority())
	{
		ServerStatusTick(DeltaSeconds);
		if (bBoss) Shaken = uint8(FMath::RoundToInt(255.f * FMath::Clamp(Posture.Pct(GetWorld()->GetTimeSeconds(), ArcChoc::Boss), 0.f, 1.f)));
	}
	UpdateTint(DeltaSeconds);
}

void AArcCharacterBase::UpdateMovementSpeed()
{
	UCharacterMovementComponent* M = GetCharacterMovement();
	float K = SpeedMul;
	if (HasStatus(EArcStatus::Chilled)) K *= 0.6f;
	if (HasStatus(EArcStatus::Slowed)) K *= 0.5f;
	if (HasStatus(EArcStatus::Frenzy)) K *= 1.15f;
	if (HasStatus(EArcStatus::Haste)) K *= 1.18f;
	if (bInWater && !bDeep && !bAquatic) K *= 0.75f;
	if (bSinking) K *= 0.35f;
	if (!CanAct()) K = 0.f;
	M->MaxWalkSpeed = BaseSpeed * K;
	M->MaxFlySpeed = bHovering ? BaseSpeed * K : BaseSpeed * K * (bAquatic ? 1.2f : 0.55f);
}

void AArcCharacterBase::SetBase(FMovementBaseInterfaceData* Under, const FName BoneName, bool bNotifyActor)
{
	// Le décor est construit par chaque machine : l'invité ne reconnaît pas le sol de l'hôte et jetait ses corrections de position.
	// Rien ne bouge sous les pieds ici, seule une créature compte encore comme appui.
	const bool bCreature = Under && Under->IsValid() && Cast<APawn>(Under->GetMovementBaseObjectOwner());
	Super::SetBase(bCreature ? Under : nullptr, bCreature ? BoneName : FName(), bNotifyActor);
}

void AArcCharacterBase::UpdateWater(float Dt)
{
	UWorld* W = GetWorld();
	const float Half = GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	const FVector Loc = GetActorLocation();
	const float Feet = Loc.Z - Half;

	// Les créatures volantes ignorent l'eau, sauf celles de feu : elles y tombent et s'y éteignent.
	CurrentWater = bHovering && !bFireCreature ? nullptr : AArcWater::FindAt(W, Loc);
	bDeep = false;
	if (CurrentWater)
	{
		const float Floor = ArcRules::FloorZ(W, Loc, 0.f, 3000.f);
		bDeep = (CurrentWater->SurfaceZ - Floor) > 140.f;
		if (bHovering && Floor > CurrentWater->SurfaceZ) CurrentWater = nullptr; // au-dessus d'un pont ou d'une plaque de glace
	}
	bInWater = CurrentWater && Feet < CurrentWater->SurfaceZ + (bHovering ? 40.f : 8.f); // la vasque tient les pieds juste au-dessus de la surface ; un pont ou la glace, plus haut
	bHeadUnder = bInWater && (Loc.Z + Half * 0.6f) < CurrentWater->SurfaceZ;

	if (bInWater && !bWasInWater && W && W->GetNetMode() != NM_DedicatedServer)
	{
		AArcFx::Splash(W, FVector(Loc.X, Loc.Y, CurrentWater->SurfaceZ), 120.f, FLinearColor(0.6f, 0.8f, 1.f));
	}
	bWasInWater = bInWater;

	UCharacterMovementComponent* M = GetCharacterMovement();
	if (bHovering)
	{
		if (!HasAuthority()) return;
		const bool bAboveWater = CurrentWater && Feet > CurrentWater->SurfaceZ - 20.f;
		if (M->MovementMode == MOVE_Flying && bAboveWater && !CanAct())
		{
			M->SetMovementMode(MOVE_Falling); // étourdie au-dessus de l'eau : elle tombe dedans
		}
		else if ((M->MovementMode == MOVE_Walking && !HasStatus(EArcStatus::Flung)) || (M->MovementMode == MOVE_Falling && CurrentWater && !bAboveWater))
		{
			M->SetMovementMode(MOVE_Flying); // repoussée puis retombée : elle reprend son vol
		}
		// repoussée au-dessus de l'eau, elle pique dedans au lieu de la survoler
		M->GravityScale = CurrentWater && M->MovementMode == MOVE_Falling ? 6.f : 1.f;
		return;
	}
	if (!(HasAuthority() || IsLocallyControlled())) return;

	const bool bCanSwim = bAquatic || bSwimAlways || !(bMetal || HasStatus(EArcStatus::Stunned) || HasStatus(EArcStatus::Frozen));
	if (bInWater && bDeep)
	{
		if (bCanSwim)
		{
			bSinking = false;
			M->GravityScale = 1.f;
			if (M->MovementMode != MOVE_Flying) M->SetMovementMode(MOVE_Flying);
			const float Target = CurrentWater->SurfaceZ - Half * (bAquatic ? 0.9f : 0.45f);
			M->Velocity.Z = FMath::Clamp((Target - Loc.Z) * 4.f, -400.f, 350.f);
		}
		else
		{
			// Étourdi, gelé ou en armure : on coule.
			if (M->MovementMode == MOVE_Flying) M->SetMovementMode(MOVE_Falling);
			M->GravityScale = 0.25f;
			bSinking = true;
		}
	}
	else
	{
		if (M->MovementMode == MOVE_Flying) M->SetMovementMode(MOVE_Falling);
		M->GravityScale = 1.f;
		bSinking = false;
	}
}

void AArcCharacterBase::TryMantle()
{
	// Grimpe automatiquement un rebord bas (sortir d'un canal, d'un bassin, monter sur un muret).
	UCharacterMovementComponent* M = GetCharacterMovement();
	if (bHovering || bSinking || !CanAct()) return;
	if (M->MovementMode != MOVE_Walking && M->MovementMode != MOVE_Flying) return;
	UWorld* W = GetWorld();
	const double T = W->GetTimeSeconds();
	if (T < NextMantle) return;
	FVector Dir = GetLastMovementInputVector();
	Dir.Z = 0;
	if (Dir.SizeSquared() < 0.04f) return;
	Dir.Normalize();

	const float R = GetCapsuleComponent()->GetScaledCapsuleRadius();
	const float Feet = GetFeetZ();
	FCollisionQueryParams Q(SCENE_QUERY_STAT(ArcMantle), false, this);
	FCollisionObjectQueryParams O(ECC_WorldStatic);
	FHitResult Hit;
	const FVector Start(GetActorLocation().X, GetActorLocation().Y, Feet + 30.f);
	if (!W->LineTraceSingleByObjectType(Hit, Start, Start + Dir * (R + 45.f), O, Q)) return;

	const FVector Top = FVector(GetActorLocation().X, GetActorLocation().Y, Feet) + Dir * (R + 55.f);
	if (!W->LineTraceSingleByObjectType(Hit, Top + FVector(0, 0, 230.f), Top + FVector(0, 0, 25.f), O, Q)) return;
	if (Hit.ImpactNormal.Z < 0.7f) return;
	const float Height = Hit.ImpactPoint.Z - Feet;
	if (Height < 35.f || Height > 210.f) return;
	// une barrière invisible au-dessus (meuble, comptoir, muret de décor) : on ne pourrait pas s'y tenir, et l'on rebondirait devant sans fin
	FCollisionResponseParams Solid;
	Solid.CollisionResponse.SetResponse(ECC_Pawn, ECR_Ignore); // quelqu'un déjà là-haut n'empêche pas de grimper
	if (W->OverlapBlockingTestByChannel(Hit.ImpactPoint + FVector(0, 0, 60.f), FQuat::Identity, ECC_Pawn, FCollisionShape::MakeSphere(10.f), Q, Solid)) return;

	const float Vz = FMath::Sqrt(2.f * 980.f * (Height + 45.f));
	const FVector V = Dir * 260.f + FVector(0, 0, Vz);
	NextMantle = T + 0.6;
	if (M->MovementMode == MOVE_Flying) M->SetMovementMode(MOVE_Falling);
	LaunchCharacter(V, true, true);
	if (!HasAuthority()) ServerLaunch(V);
}

void AArcCharacterBase::ServerStatusTick(float Dt)
{
	if (bInWater)
	{
		if (!HasStatus(EArcStatus::Wet) || Status->Remaining(EArcStatus::Wet) < 3.f) AddStatus(EArcStatus::Wet, 4.f);
		if (bDead) return; // créature de feu éteinte
		if (HasStatus(EArcStatus::Burning)) Status->Remove(EArcStatus::Burning);
	}
	if (bHeadUnder && !bAquatic)
	{
		if (Status->Remaining(EArcStatus::Drowning) < 0.4f)
		{
			if (!HasStatus(EArcStatus::Drowning)) FloatText(TEXT("Coule !"), Arc::StatusColor(EArcStatus::Drowning), true);
			Status->Add(EArcStatus::Drowning, 0.6f);
		}
	}

	DotAccum += Dt;
	if (DotAccum < 0.5f) return;
	DotAccum -= 0.5f;
	if (AArcCine::IsPlaying(GetWorld())) return; // pendant une cinématique, personne ne brûle

	float Dps = 0.f;
	EArcElement El = EArcElement::None;
	if (HasStatus(EArcStatus::Burning)) { Dps += 10.f + MaxHealth * 0.01f; El = EArcElement::Fire; }
	if (HasStatus(EArcStatus::Poisoned)) Dps += 6.f + MaxHealth * 0.006f;
	if (HasStatus(EArcStatus::Bleeding)) Dps += 6.f;
	if (HasStatus(EArcStatus::Drowning)) Dps += MaxHealth * 0.08f;
	if (Dps > 0.f)
	{
		FArcHit H;
		H.Damage = Endure(Dps * 0.5f);
		H.bDot = true;
		// pas d'élément ici : le feu déjà appliqué ne doit pas se ré-appliquer
		(void)El;
		AArcCharacterBase* Src = LastHitBy.Get();
		// le dégât sur la durée ignore l'armure et les multiplicateurs du lanceur
		AArcPlayerState::CreditDamage(Src, this, FMath::Min(Health, H.Damage));
		if (!bGodMode) Health = FMath::Max(0.f, Health - H.Damage);
		if (AArcGameState* GS = ArcRules::GS(this))
		{
			GS->MulticastDamage(this, GetActorLocation() + FVector(0, 0, GetVisualHeight() * 0.5f), H.Damage, FLinearColor(0.9f, 0.6f, 0.4f) * 0.9f, Src, true);
		}
		if (Health <= 0.f) Kill(Src);
	}
}

void AArcCharacterBase::UpdateTint(float Dt)
{
	if (GetNetMode() == NM_DedicatedServer) return;
	TintPhase += Dt;
	FLinearColor Over = FLinearColor::Transparent;
	float Glow = 0.f;
	FLinearColor LightCol = FLinearColor::Black;
	float LightI = 0.f;
	const bool bCalm = ArcConfort::Now().bCalm;
	const float Flick = bCalm ? 0.9f : 0.85f + 0.15f * FMath::Sin(TintPhase * 8.f); // plus vite et plus fort, un groupe en feu devenait un stroboscope

	const uint32 Mask = Status->Mask();
	const auto Is = [Mask](EArcStatus What) { return (Mask >> uint32(What) & 1u) != 0; };
	if (Is(EArcStatus::Frozen)) { Over = FLinearColor(0.75f, 0.95f, 1.f, 0.85f); Glow = 1.5f; LightCol = Over; LightI = 15.f; }
	else if (Is(EArcStatus::Burning)) { Over = FLinearColor(1.f, 0.35f, 0.05f, 0.55f * Flick); Glow = 2.f * Flick; LightCol = FLinearColor(1.f, 0.45f, 0.1f); LightI = 35.f * Flick; }
	else if (Is(EArcStatus::Shocked)) { Over = FLinearColor(1.f, 0.95f, 0.4f, 0.6f * Flick); Glow = 2.5f * Flick; LightCol = Over; LightI = 35.f * Flick; }
	else if (Is(EArcStatus::Poisoned)) { Over = FLinearColor(0.4f, 1.f, 0.2f, 0.4f); Glow = 1.f; LightCol = Over; LightI = 8.f; }
	else if (Is(EArcStatus::Oiled)) { Over = FLinearColor(0.25f, 0.16f, 0.05f, 0.55f); }
	else if (Is(EArcStatus::Frenzy)) { Over = FLinearColor(1.f, 0.1f, 0.05f, 0.35f); Glow = 1.5f; LightCol = Over; LightI = 15.f; }
	else if (Is(EArcStatus::Shielded)) { Over = FLinearColor(0.5f, 0.85f, 1.f, 0.35f); Glow = 2.f; LightCol = Over; LightI = 20.f; }

	const bool bWet = Is(EArcStatus::Wet);
	const double Now = GetWorld()->GetTimeSeconds();
	// Éclat d'un coup reçu : bref, et pas plus de trois par seconde. Sous des coups répétés, un ogre restait blanc, sans relief.
	if (Now - LastHurtLocal < 0.06 && Now - FlashAt > 0.33) FlashAt = Now;
	const float HurtK = FMath::Clamp(1.f - float(Now - FlashAt) / 0.12f, 0.f, 1.f) * (bCalm ? 0.4f : 1.f);

	// La plupart du temps rien n'a changé : on ne parle aux matières que de ce qui change. Quatre fois par seconde, on renvoie tout quand même,
	// car le bonbon magique et les parures écrivent dans les mêmes matières.
	TintFull -= Dt;
	const bool bAll = TintFull <= 0.f;
	if (bAll) TintFull = 0.2f + 0.1f * FMath::FRand();

	for (FArcTintPart& P : Tints)
	{
		if (!P.MID) continue;
		FLinearColor C = P.Base;
		if (bWet) C *= 0.6f;
		C = FMath::Lerp(C, FLinearColor(Over.R, Over.G, Over.B), Over.A);
		C = FMath::Lerp(C, FLinearColor::White, HurtK * 0.75f);
		const float G = P.BaseGlow + Glow + HurtK * 1.2f;
		if (!bAll && FMath::IsNearlyEqual(G, P.SentGlow, 0.01f) && C.Equals(P.SentColor, 0.004f)) continue;
		P.SentColor = C;
		P.SentGlow = G;
		Arc::SetColor(P.MID, C, G);
	}
	if (StatusLight)
	{
		const float I = UArcDeck::IsFast() ? 0.f : LightI; // éclairage allégé : la teinte du corps suffit
		StatusLight->SetVisibility(I > 0.f); // éteinte, elle sort vraiment du calcul des lumières
		if (I > 0.f)
		{
			StatusLight->SetLightColor(LightCol);
			StatusLight->SetIntensity(I);
		}
	}
}
