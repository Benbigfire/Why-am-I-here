#include "ArcPeintre.h"
#include "ArcGalerie.h"
#include "ArcMonsterAnim.h"
#include "ArcArena.h"
#include "ArcRules.h"
#include "ArcGameState.h"
#include "ArcPickup.h"
#include "ArcFx.h"
#include "ArcSound.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Net/UnrealNetwork.h"

/** Nommé : les fichiers sont compilés ensemble. */
namespace Peintre
{
	const FLinearColor Ink(1.f, 0.72f, 0.3f);

	// ----- Réglages demandés par Benjamin -----
	constexpr float ThirdOfOctopus = 1.f / 3.f;  // le cavalier et le Cri : le tiers de la vie de la pieuvre
	constexpr float CopyOfOctopus = 0.7f;        // sa copie : 70 %
	constexpr float LifeBoost = 2.f;             // après sa partie du 24 décembre : le double de vie pour tout le combat
	constexpr float OwnLife = 74.f;              // lui : 74 points de vie (avant LifeBoost), quel que soit le groupe
	constexpr int32 HitMin = 1, HitMax = 3;      // et des coups de 1 à 3

	constexpr float HelloTime = 2.2f;
	constexpr float AngryTime = 2.6f;
	constexpr float BetweenWaves = 1.8f;
	constexpr float LeapWarning = 0.9f;
	constexpr float LeapTime = ArcMAnim::LeapTime;
	constexpr float Bigger = 1.3f;               // ses coups aussi : 30 % plus gros
	constexpr float KickRange = 170.f * Bigger, KickAngle = 70.f;
	constexpr float StrokeRange = 190.f * Bigger, StrokeAngle = 90.f;
	constexpr float StrikeWarning = 0.5f;

	const FLinearColor& JetColor(int32 Canvas)
	{
		static const FLinearColor C[] = { FLinearColor(0.85f, 0.08f, 0.1f), FLinearColor(1.f, 0.5f, 0.05f), FLinearColor(0.15f, 0.65f, 0.25f), FLinearColor(0.2f, 0.4f, 1.f) };
		return C[FMath::Clamp(Canvas, 0, 3)];
	}
}

AArcPeintre::AArcPeintre()
{
	Kind = EArcMonsterKind::Peintre;
}

void AArcPeintre::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AArcPeintre, Step);
	DOREPLIFETIME(AArcPeintre, Canvas);
	DOREPLIFETIME(AArcPeintre, Since);
}

AArcPeintre* AArcPeintre::Open(UWorld* W, float InOctopusLife, float InBossDamage, float InFoeHealth, float InFoeDamage, int32 InHeroes)
{
	const FArcMonsterDef& D = Def(EArcMonsterKind::Peintre);
	const FTransform Balcony = AArcArena::BalconySpot();
	const FVector Room = Balcony.GetRotation().GetForwardVector();
	// sur son estrade de 30 cm, pour dépasser de la rambarde
	const FTransform T(Balcony.GetRotation(), Balcony.GetLocation() + Room * 110.f + FVector(0, 0, 30.f + D.HalfHeight));
	AArcPeintre* P = W->SpawnActorDeferred<AArcPeintre>(AArcPeintre::StaticClass(), T, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!P) return nullptr;
	P->HealthMul = Peintre::OwnLife * Peintre::LifeBoost / D.Health;
	P->DamageMul = 1.f;
	P->bBoss = true;
	P->OctopusLife = InOctopusLife;
	P->BossMul = InBossDamage;
	P->FoeHealthMul = InFoeHealth;
	P->FoeDamageMul = InFoeDamage;
	P->Heroes = FMath::Max(1, InHeroes);
	P->Since = Arc::Now(W);
	P->FinishSpawning(T);
	return P;
}

void AArcPeintre::BeginPlay()
{
	Super::BeginPlay();
	if (HasAuthority())
	{
		Perch = GetActorLocation();
		bControlImmune = true;
		HoldPerch();
	}
	if (GetNetMode() == NM_DedicatedServer) return;
	if (const AArcGameState* GS = ArcRules::GS(this))
	{
		if (UArcGalerie* G = GS->Arena ? GS->Arena->FindComponentByClass<UArcGalerie>() : nullptr) G->Follow(this);
	}
}

void AArcPeintre::BuildBody()
{
	if (GetNetMode() == NM_DedicatedServer) return;
	if (BuildModel(TEXT("peintre"))) return;
	const FLinearColor Smock(0.8f, 0.78f, 0.7f), Skin(0.85f, 0.6f, 0.45f);
	Part(TEXT("Cone"), FVector(0, 0, 60), FVector(0.9f, 0.9f, 1.3f), FRotator::ZeroRotator, Smock);
	Part(TEXT("Sphere"), FVector(4, 0, 140), FVector(0.65f), FRotator::ZeroRotator, Skin);
	Part(TEXT("Cylinder"), FVector(0, 0, 175), FVector(0.7f, 0.7f, 0.13f), FRotator(0, 0, 12), FLinearColor(0.5f, 0.05f, 0.1f));
	Part(TEXT("Cylinder"), FVector(35, 45, 95), FVector(0.06f, 0.06f, 1.1f), FRotator(-25, 0, 0), FLinearColor(0.45f, 0.28f, 0.12f));
}

FString AArcPeintre::GetStateLine() const { return TEXT("Il n'a plus rien à peindre"); }

float AArcPeintre::GetStepAge() const { return float(Arc::Now(this) - Since); }

FVector AArcPeintre::BrushTip() const
{
	return GetActorLocation() + GetActorForwardVector() * 85.f + GetActorRightVector() * 35.f + FVector(0, 0, 45);
}

FVector AArcPeintre::CanvasCenter(int32 I)
{
	// milieu de l'image, d'après TAILLES dans Art/source/peintre.py
	static const float Up[] = { 170.f, 154.f, 170.f, 239.f };
	const FTransform C = AArcArena::CanvasSpot(I);
	return C.GetLocation() + C.GetRotation().GetForwardVector() * 20.f + FVector(0, 0, Up[FMath::Clamp(I, 0, 3)]);
}

void AArcPeintre::Go(EArcPeintreEtape S)
{
	Step = S;
	Since = Arc::Now(this);
	ForceNetUpdate(); // la caméra de chacun part avec le geste du peintre
}

void AArcPeintre::SetBoss(AArcMonster* M, const FString& Name) const
{
	if (AArcGameState* GS = ArcRules::GS(this))
	{
		GS->Boss = M;
		GS->BossName = Name;
	}
}

void AArcPeintre::HoldPerch()
{
	if (Step == EArcPeintreEtape::Final) return;
	// Le balcon n'arrête personne. MOVE_Flying ne suffit pas : UpdateWater fait retomber tout ce qui vole hors de l'eau.
	UCharacterMovementComponent* M = GetCharacterMovement();
	if (M->MovementMode != MOVE_None) M->SetMovementMode(MOVE_None);
	if (Step != EArcPeintreEtape::Saut && !GetActorLocation().Equals(Perch, 0.5f)) SetActorLocation(Perch, false, nullptr, ETeleportType::TeleportPhysics);
}

void AArcPeintre::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (HasAuthority() && !IsDead()) HoldPerch();
	if (GetNetMode() == NM_DedicatedServer || Step != EArcPeintreEtape::Reveil || CineSeen == Since) return;
	CineSeen = Since;
	// quelqu'un qui arrive en cours de route ne voit pas la fin d'un film commencé sans lui
	if (GetStepAge() < 1.5f) AArcPeintreCine::Start(*this);
}

// ------------------------------------------------------------------------------------------------
// Du haut du balcon
// ------------------------------------------------------------------------------------------------

void AArcPeintre::ThinkAI(float Dt)
{
	const float Age = GetStepAge();
	if (Step == EArcPeintreEtape::Final) { Brawl(Dt); return; }
	if (Step == EArcPeintreEtape::Saut) { Leap(Dt); return; }

	// il se tourne vers ce qu'il peint, sinon vers le combat
	FVector LookAt = AArcArena::BossSpot();
	if (Step == EArcPeintreEtape::Reveil && Age < ArcPeintreTemps::Fin - 1.f) LookAt = CanvasCenter(Canvas) + AArcArena::BalconySpot().GetRotation().GetForwardVector() * 250.f;
	else if (const AArcMonster* C = Creature.Get()) LookAt = C->GetActorLocation();
	Face(LookAt, Dt, 5.f);

	switch (Step)
	{
	case EArcPeintreEtape::Arrivee:
		if (Age >= Peintre::HelloTime) Go(EArcPeintreEtape::Reveil);
		break;

	case EArcPeintreEtape::Reveil:
		if (!bThrown && Age >= 0.15f)
		{
			bThrown = true;
			Anim->ServerPlay(EArcMonsterAct::PeintreAnime, ArcPeintreTemps::Lance - Age);
		}
		if (!bSprayed && Age >= ArcPeintreTemps::Lance)
		{
			bSprayed = true;
			MulticastJet(BrushTip(), CanvasCenter(Canvas), ArcPeintreTemps::Touche - ArcPeintreTemps::Lance, 0.55f, Peintre::JetColor(Canvas));
		}
		if (!bOut && Age >= ArcPeintreTemps::Sortie)
		{
			bOut = true;
			Wake();
		}
		if (Canvas == 2 && bOut) Pour(Dt);
		if (Age >= ArcPeintreTemps::Fin)
		{
			bThrown = bSprayed = bOut = false;
			Go(EArcPeintreEtape::Toile);
		}
		break;

	case EArcPeintreEtape::Toile:
	{
		bool bBeaten = !Creature.IsValid() || Creature->IsDead();
		if (Canvas == 2)
		{
			Pour(Dt);
			bBeaten = false;
			if (NextWave > 0.f)
			{
				NextWave -= Dt;
				if (NextWave <= 0.f) SpawnWave(1);
			}
			else if (WaveBeaten())
			{
				if (WaveIndex > 0) bBeaten = true;
				else
				{
					// deuxième vague : le même geste, sans reprendre la caméra au milieu du combat
					WaveIndex = 1;
					NextWave = Peintre::BetweenWaves;
					Anim->ServerPlay(EArcMonsterAct::PeintreAnime, 0.8f);
					MulticastJet(BrushTip(), CanvasCenter(Canvas), Peintre::BetweenWaves, 0.55f, Peintre::JetColor(Canvas));
					Say(TEXT("Encore une couche !"), Peintre::Ink);
				}
			}
		}
		if (!bBeaten) break;
		// de quoi souffler avant la toile suivante
		UWorld* W = GetWorld();
		const FVector At = Creature.IsValid() ? Creature->GetActorLocation() : AArcArena::BossSpot();
		for (int32 i = 0; i < Heroes; ++i) AArcPickup::Drop(W, AArcArena::Safe(At + FRotator(0, i * 360.f / Heroes, 0).Vector() * 120.f, 40.f), EArcPickupKind::HealthOrb);
		Creature.Reset();
		SetBoss(nullptr, FString());
		static const TCHAR* Rage[] = { TEXT("Mon cavalier !!"), TEXT("Mon CHEF-D'ŒUVRE !!"), TEXT("Toute ma collection !!"), TEXT("MOI ! Mon portrait !!") };
		Say(Rage[Canvas], FLinearColor(1.f, 0.25f, 0.15f));
		Anim->ServerPlay(EArcMonsterAct::PeintreColere, 0.4f);
		Go(EArcPeintreEtape::Colere);
		break;
	}

	case EArcPeintreEtape::Colere:
		if (Age < Peintre::AngryTime) break;
		if (Canvas < 3)
		{
			++Canvas;
			Go(EArcPeintreEtape::Reveil);
			break;
		}
		// plus de toile : il descend régler ça lui-même
		{
			LeapFrom = Perch;
			const FVector Room = AArcArena::BalconySpot().GetRotation().GetForwardVector();
			const FVector To = AArcArena::Safe(LeapFrom + Room * 650.f, Def(Kind).Radius + 30.f);
			LeapTo = FVector(To.X, To.Y, AArcArena::FloorHeight(To) + Def(Kind).HalfHeight + 3.f);
			Anim->ServerPlay(EArcMonsterAct::PeintreSaut, Peintre::LeapWarning + Peintre::LeapTime);
			if (AArcGameState* GS = ArcRules::GS(this))
			{
				GS->MulticastTelegraph(LeapTo - FVector(0, 0, Def(Kind).HalfHeight), 150.f, Peintre::LeapWarning + Peintre::LeapTime);
				GS->MulticastAnnounce(TEXT("Le peintre saute !"), TEXT("Il n'a plus rien à peindre"), Peintre::Ink);
			}
			Go(EArcPeintreEtape::Saut);
		}
		break;

	default:
		break;
	}
}

void AArcPeintre::Wake()
{
	UWorld* W = GetWorld();
	const FTransform C = AArcArena::CanvasSpot(Canvas);
	const FVector Room = C.GetRotation().GetForwardVector();
	if (Canvas == 2)
	{
		WaveIndex = 0;
		SpawnWave(0);
		return;
	}
	struct FWho { EArcMonsterKind K; UClass* Class; const TCHAR* Name; float Part; };
	const FWho All[] = {
		{ EArcMonsterKind::Cavalier, AArcCavalier::StaticClass(), TEXT("Le Cavalier"), Peintre::ThirdOfOctopus },
		{ EArcMonsterKind::Cri, AArcCri::StaticClass(), TEXT("Le Cri"), Peintre::ThirdOfOctopus },
		{ EArcMonsterKind::Copie, AArcCopie::StaticClass(), TEXT("Autoportrait du peintre"), Peintre::CopyOfOctopus },
	};
	const FWho& Who = All[FMath::Min(int32(Canvas), 2)];
	const FArcMonsterDef& D = Def(Who.K);
	const FVector At = C.GetLocation() + Room * (D.Radius + 40.f);
	const FTransform T(C.GetRotation(), FVector(At.X, At.Y, C.GetLocation().Z + D.HalfHeight + 10.f));
	AArcPeinture* M = W->SpawnActorDeferred<AArcPeinture>(Who.Class, T, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
	if (!M) return;
	M->HealthMul = OctopusLife * Who.Part * Peintre::LifeBoost / D.Health;
	M->DamageMul = BossMul;
	M->bBoss = true;
	M->FinishSpawning(T);
	M->StepOut(Room);
	Creature = M;
	SetBoss(M, Who.Name);
	M->MulticastCouleurs(CanvasCenter(Canvas), 170.f);
}

void AArcPeintre::SpawnWave(int32 N)
{
	// première vague : une cohue de petits. Deuxième : moins nombreux, plus coriaces.
	ToPour.Reset();
	auto Add = [this](EArcMonsterKind K, int32 Count) { for (int32 i = 0; i < Count; ++i) ToPour.Add(K); };
	const int32 More = Heroes - 1;
	if (N == 0)
	{
		Add(EArcMonsterKind::Squelette, 2 + More / 2);
		Add(EArcMonsterKind::Gobelin, 6 + 2 * More);
	}
	else
	{
		Add(EArcMonsterKind::Mutant, 1 + More / 2);
		Add(EArcMonsterKind::Follet, 2 + More / 2);
		Add(EArcMonsterKind::Armure, 2 + More);
	}
	WaveIndex = N;
	NextWave = 0.f;
	PourCd = 0.f;
	Wave.Reset();
	MulticastCouleurs(CanvasCenter(Canvas), 170.f);
	if (AArcGameState* GS = ArcRules::GS(this)) GS->MulticastAnnounce(N == 0 ? TEXT("La Foule : première vague") : TEXT("La Foule : deuxième vague"), TEXT("Ils sortent de la toile"), Peintre::Ink);
}

void AArcPeintre::Pour(float Dt)
{
	PourCd -= Dt;
	if (ToPour.Num() == 0 || PourCd > 0.f) return;
	PourCd = 0.28f;
	const EArcMonsterKind K = ToPour.Pop();
	const FTransform C = AArcArena::CanvasSpot(Canvas);
	const FVector Room = C.GetRotation().GetForwardVector(), Side = C.GetRotation().GetRightVector();
	FVector At = AArcArena::Safe(C.GetLocation() + Room * FMath::FRandRange(90.f, 260.f) + Side * FMath::FRandRange(-120.f, 120.f), Def(K).Radius + 5.f);
	At.Z = AArcArena::FloorHeight(At) + (Def(K).bHover ? 150.f : 0.f);
	if (AArcMonster* M = SpawnMonster(GetWorld(), K, At, FoeHealthMul, FoeDamageMul))
	{
		M->SetActorRotation(C.GetRotation());
		Wave.Add(M);
	}
}

bool AArcPeintre::WaveBeaten() const
{
	return ToPour.Num() == 0 && !Wave.ContainsByPredicate([](const TWeakObjectPtr<AArcMonster>& M) { return M.IsValid() && !M->IsDead(); });
}

// ------------------------------------------------------------------------------------------------
// Dans la salle
// ------------------------------------------------------------------------------------------------

void AArcPeintre::Leap(float Dt)
{
	const float K = (GetStepAge() - Peintre::LeapWarning) / Peintre::LeapTime;
	if (K < 0.f) return;
	const float T = FMath::Min(1.f, K);
	SetActorLocation(FMath::Lerp(LeapFrom, LeapTo, T) + FVector(0, 0, 4.f * 170.f * T * (1.f - T)), false, nullptr, ETeleportType::TeleportPhysics);
	if (K < 1.f) return;
	Go(EArcPeintreEtape::Final);
	bControlImmune = false;
	GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	Rest = 1.4f; // il se remet de sa chute
	SetBoss(this, GetDisplayName());
	MulticastCouleurs(GetActorLocation(), 120.f);
	Say(TEXT("En garde !"), Peintre::Ink);
}

void AArcPeintre::Brawl(float Dt)
{
	Rest -= Dt;
	if (!CanAct()) { StrikeLeft = 0.f; return; }
	if (StrikeLeft > 0.f)
	{
		StrikeLeft -= Dt;
		if (StrikeLeft > 0.f) return;
		FArcHit H;
		H.Damage = float(FMath::RandRange(Peintre::HitMin, Peintre::HitMax));
		H.Push = bKick ? 420.f : 0.f;
		HitSector(StrikeYaw, bKick ? Peintre::KickRange : Peintre::StrokeRange, bKick ? Peintre::KickAngle : Peintre::StrokeAngle, H);
		if (!bKick) if (AArcGameState* GS = ArcRules::GS(this)) GS->MulticastSlash(GetActorLocation(), FRotator(0, StrikeYaw, 0).Vector(), Peintre::StrokeRange, Peintre::StrokeAngle, ArcPeint::Palette()[FMath::RandRange(0, 4)]);
		Rest = 0.7f;
		return;
	}
	AArcCharacterBase* P = Prey(Dt);
	if (!P || Rest > 0.6f) return;
	const FVector At = P->GetActorLocation();
	const float Dist = FVector::Dist2D(At, GetActorLocation());
	Face(At, Dt, 9.f);
	if (Dist > 110.f) Approach(At, Dt, 1.f);
	if (Rest > 0.f || Dist > Peintre::KickRange * 0.85f) return;
	bKick = !bKick;
	StrikeYaw = (At - GetActorLocation()).Rotation().Yaw;
	StrikeLeft = Peintre::StrikeWarning;
	Anim->ServerPlay(bKick ? EArcMonsterAct::PeintrePied : EArcMonsterAct::PeintrePinceau, StrikeLeft);
	Announced(Feet(), StrikeLeft);
	MulticastSecteur(WarnAt, StrikeYaw, bKick ? Peintre::KickRange : Peintre::StrokeRange, bKick ? Peintre::KickAngle : Peintre::StrokeAngle, StrikeLeft);
}

void AArcPeintre::OnDied(AArcCharacterBase* Killer)
{
	Super::OnDied(Killer);
	Say(TEXT("Je n'ai même pas signé..."), Peintre::Ink);
}
