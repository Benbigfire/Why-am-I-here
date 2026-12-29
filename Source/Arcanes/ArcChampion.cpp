#include "ArcChampion.h"
#include "ArcChampionCore.h"
#include "ArcGameState.h"
#include "ArcModel.h"
#include "ArcMonsterAnim.h"
#include "ArcPickup.h"
#include "ArcProjectile.h"
#include "ArcRules.h"
#include "ArcArena.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"

namespace
{
	constexpr float ChampBigger = 1.2f; // comme les modèles *_champion
	const FLinearColor ChampCape(0.66f, 0.04f, 0.26f);
	const FLinearColor ChampGold(1.f, 0.78f, 0.3f);

	constexpr float WhirlRadius = 270.f;
	constexpr float StompRadius = 430.f;
	constexpr float CleaveLength = 620.f;
	constexpr float CleaveWidth = 200.f;
	constexpr float VolleyKeep = 450.f;    // le roi squelette se tient plus près qu'un archer : on le voit en entier à l'écran
	constexpr float VolleyRange = 550.f;   // plus loin, sa salve partirait du bord de l'écran
	constexpr float VolleyLength = 1150.f; // l'alerte au sol et les flèches s'arrêtent au même endroit

	constexpr float Muzzle = 70.f;         // les flèches partent devant lui

	/** Vrai pour les espèces qui ont un modèle de champion. */
	bool BreedOf(EArcMonsterKind K, ArcChampion::EBreed& Out)
	{
		switch (K)
		{
		case EArcMonsterKind::Gobelin: Out = ArcChampion::EBreed::Gobelin; return true;
		case EArcMonsterKind::Squelette: Out = ArcChampion::EBreed::Squelette; return true;
		case EArcMonsterKind::Armure: Out = ArcChampion::EBreed::Armure; return true;
		case EArcMonsterKind::Ogre: Out = ArcChampion::EBreed::Ogre; return true;
		default: return false;
		}
	}

	/** Temps pour voir venir le coup spécial et sortir de la zone. */
	float SpecialWindup(EArcMonsterKind K) { return K == EArcMonsterKind::Ogre ? 1.1f : 0.8f; }

	/** Distance du héros à laquelle il tente son coup spécial. */
	float SpecialRange(EArcMonsterKind K)
	{
		switch (K)
		{
		case EArcMonsterKind::Squelette: return VolleyRange;
		case EArcMonsterKind::Armure: return CleaveLength * 0.85f;
		case EArcMonsterKind::Ogre: return StompRadius * 0.85f;
		default: return WhirlRadius * 0.85f;
		}
	}
}

int32 AArcChampion::RollCount(int32 Round)
{
	return ArcChampion::Count(Round, FMath::FRand());
}

bool AArcChampion::CanBe(EArcMonsterKind K, int32 Round)
{
	ArcChampion::EBreed B;
	return BreedOf(K, B) && ArcChampion::CanBe(B, Round);
}

AArcMonster* AArcChampion::Spawn(UWorld* W, EArcMonsterKind K, const FVector& At, float InHealthMul, float InDamageMul)
{
	ArcChampion::EBreed B;
	if (!BreedOf(K, B)) return nullptr;
	AArcMonster* M = SpawnMonster(W, K, At, InHealthMul * ArcChampion::Game.Health[int32(B)], InDamageMul * ArcChampion::Game.Damage, ArcPack::EMood::Chasse, StaticClass());
	AArcGameState* GS = ArcRules::GS(W);
	if (M && GS)
	{
		GS->MulticastPillar(At, 110.f, ChampGold);
		GS->MulticastFeed(FString::Printf(TEXT("%s approche"), *M->GetDisplayName()), ChampGold);
	}
	return M;
}

void AArcChampion::BeginPlay()
{
	// il ne tourne pas autour des héros comme les prudents : il passe devant
	Pack.T.Nerve = 1.f;
	Pack.T.Cooldown = 0.9f;
	Super::BeginPlay();
	SpecialCd = FMath::FRandRange(1.f, 2.f); // on doit voir son coup spécial avant qu'il ne tombe
	// plus large, mais pas plus haut : la hauteur de la capsule porte aussi le modèle (Tick et UArcMonsterAnim)
	GetCapsuleComponent()->SetCapsuleRadius(BodyRadius());
}

float AArcChampion::BodyRadius() const
{
	// l'ogre remplit déjà les passages : il ne s'élargit pas
	return Def(Kind).Radius * (Kind == EArcMonsterKind::Ogre ? 1.f : ChampBigger);
}

bool AArcChampion::FillPack()
{
	if (!Super::FillPack()) return false;
	Pack.R = BodyRadius();
	if (Kind == EArcMonsterKind::Squelette) Pack.Keep = VolleyKeep;
	return true;
}

FString AArcChampion::GetDisplayName() const
{
	switch (Kind)
	{
	case EArcMonsterKind::Squelette: return TEXT("Roi squelette");
	case EArcMonsterKind::Armure: return TEXT("Armure du capitaine");
	case EArcMonsterKind::Ogre: return TEXT("Ogre champion");
	default: return TEXT("Gobelin champion");
	}
}

int32 AArcChampion::GetXP() const
{
	return Super::GetXP() * ArcChampion::Worth;
}

float AArcChampion::GetVisualHeight() const
{
	return Super::GetVisualHeight() * ChampBigger + 40.f;
}

FVector AArcChampion::GetBarPoint(const FVector& ScreenUp) const
{
	// la barre se pose au bord d'une boule qui contient la tête, la coiffe et les bras levés, et suit la tête quand il se penche
	const UStaticMeshComponent* Head = Model ? Model->Piece(TEXT("tete")) : nullptr;
	if (!Head) return Super::GetBarPoint(ScreenUp);
	float Around = 130.f;
	switch (Kind)
	{
	case EArcMonsterKind::Squelette: Around = 105.f; break;
	case EArcMonsterKind::Armure: Around = 90.f; break;
	case EArcMonsterKind::Ogre: Around = 150.f; break;
	default: break;
	}
	return Head->Bounds.Origin + ScreenUp * Around;
}

void AArcChampion::BuildBody()
{
	if (GetNetMode() == NM_DedicatedServer) return;
	const TCHAR* Name = Kind == EArcMonsterKind::Squelette ? TEXT("squelette_champion") : Kind == EArcMonsterKind::Armure ? TEXT("armure_champion")
		: Kind == EArcMonsterKind::Ogre ? TEXT("ogre_champion") : TEXT("gobelin_champion");
	if (BuildModel(Name)) RegisterTint(Model->WeaponMID, FLinearColor::White, 0.f);
	else Super::BuildBody(); // modèle pas encore importé : le corps ordinaire
}

void AArcChampion::ThinkAI(float Dt)
{
	if (!bSpecial)
	{
		AArcCharacterBase* Prey = Target.Get();
		if (SpecialCd <= 0.f && WindupLeft <= 0.f && StartleLeft <= 0.f && CanAct() && Prey && !Prey->IsDead()
			&& FVector::Dist2D(Prey->GetActorLocation(), GetActorLocation()) <= SpecialRange(Kind))
		{
			StartSpecial(Prey);
			return;
		}
		Super::ThinkAI(Dt);
		return;
	}

	// étourdi ou gelé pendant l'élan : le coup est perdu, c'est la récompense de l'avoir interrompu
	if (!CanAct())
	{
		bSpecial = false;
		if (WindupLeft > 0.f) OnStaggered();
		return;
	}
	WindupLeft -= Dt;
	if (WindupLeft > 0.f) return;
	WindupLeft = 0.f;
	bSpecial = false;
	LandSpecial();
	AttackCd = FMath::Max(AttackCd, 0.9f); // il souffle un instant : le moment de frapper
	ArcPack::Struck(Pack);
}

void AArcChampion::StartSpecial(AArcCharacterBase* Prey)
{
	SpecialCd = ArcChampion::Game.SpecialEvery * FMath::FRandRange(0.85f, 1.15f);
	const FVector Here = GetActorLocation();
	Aim = (Prey->GetActorLocation() - Here).GetSafeNormal2D();
	if (Aim.IsNearlyZero()) Aim = GetActorForwardVector();
	if (Kind == EArcMonsterKind::Squelette && !ArcPack::Clear(AArcArena::Plan(), { float(Here.X), float(Here.Y) }, { float(Prey->GetActorLocation().X), float(Prey->GetActorLocation().Y) }))
	{
		SpecialCd = 0.5f; // un mur devant lui : il garde sa salve
		return;
	}
	bSpecial = true;
	WindupLeft = WindupTotal = SpecialWindup(Kind);
	SetActorRotation(FRotator(0.f, Aim.Rotation().Yaw, 0.f)); // ne tourne plus : on peut sortir de la zone
	Anim->ServerPlay(EArcMonsterAct::Attaque, WindupTotal);

	AArcGameState* GS = ArcRules::GS(this);
	if (!GS) return;
	const FVector Ground = ArcRules::GroundPoint(GetWorld(), Here);
	Announced(Ground, WindupTotal);
	switch (Kind)
	{
	case EArcMonsterKind::Squelette:
		for (int32 i = -2; i <= 2; ++i) GS->MulticastTelegraphLine(Ground, ArcRules::GroundPoint(GetWorld(), Here + Aim.RotateAngleAxis(i * 13.f, FVector::UpVector) * VolleyLength), 30.f, WindupTotal);
		break;
	case EArcMonsterKind::Armure:
		GS->MulticastTelegraphLine(Ground, ArcRules::GroundPoint(GetWorld(), Here + Aim * CleaveLength), CleaveWidth, WindupTotal);
		break;
	default:
		GS->MulticastTelegraph(Ground, Kind == EArcMonsterKind::Ogre ? StompRadius : WhirlRadius, WindupTotal);
		break;
	}
}

void AArcChampion::LandSpecial()
{
	switch (Kind)
	{
	case EArcMonsterKind::Squelette: Volley(); break;
	case EArcMonsterKind::Armure: Cleave(); break;
	case EArcMonsterKind::Ogre: Whirl(StompRadius, 0.5f); break;
	default: Whirl(WhirlRadius, 0.f); break;
	}
}

void AArcChampion::Strike(AArcCharacterBase* Victim, float Push, float Stun)
{
	FArcHit H;
	H.Damage = Def(Kind).Damage * ArcChampion::Game.SpecialDamage;
	H.Push = Push;
	H.Stun = Stun;
	H.From = GetActorLocation();
	H.bHeavy = true;
	Victim->ReceiveHit(H, this);
}

void AArcChampion::Whirl(float Radius, float Stun)
{
	for (AArcCharacterBase* C : ArcRules::CharactersIn(GetWorld(), GetActorLocation(), Radius))
	{
		if (IsEnemyOf(C)) Strike(C, 600.f, Stun);
	}
	if (AArcGameState* GS = ArcRules::GS(this))
	{
		GS->MulticastSlash(GetActorLocation(), Aim, Radius, 350.f, ArcLisible::Danger);
		if (Stun > 0.f) GS->MulticastRing(ArcRules::GroundPoint(GetWorld(), GetActorLocation()), Radius, ArcLisible::Danger);
	}
}

void AArcChampion::Volley()
{
	FArcAbility A;
	A.Id = TEXT("champion");
	A.Damage = Def(Kind).Damage * ArcChampion::Game.SpecialDamage;
	A.Speed = Def(Kind).ProjSpeed * 0.8f; // un peu plus lente que sa flèche ordinaire : on passe entre les traits
	A.Size = Def(Kind).ProjSize;
	A.Life = (VolleyLength - Muzzle) / A.Speed;
	A.bArrow = true;
	A.Color = ChampGold;
	for (int32 i = -2; i <= 2; ++i)
	{
		const FVector Dir = Aim.RotateAngleAxis(i * 13.f, FVector::UpVector);
		AArcProjectile* P = AArcProjectile::Launch(GetWorld(), A, GetActorLocation() + Dir * Muzzle + FVector(0, 0, 20), Dir, this, 1.f);
		if (P) P->LimitReach(VolleyLength - Muzzle); // hors des lignes au sol, on n'est jamais touché
	}
}

void AArcChampion::Cleave()
{
	const FVector Here = GetActorLocation();
	for (AArcCharacterBase* C : ArcRules::CharactersIn(GetWorld(), Here + Aim * CleaveLength * 0.5f, CleaveLength * 0.6f))
	{
		if (!IsEnemyOf(C)) continue;
		const FVector To = C->GetActorLocation() - Here;
		const float Along = FVector::DotProduct(To, Aim);
		const float Side = (To - Aim * Along).Size2D();
		if (Along > -40.f && Along < CleaveLength + 40.f && Side < CleaveWidth * 0.5f + 40.f) Strike(C, 700.f, 0.f);
	}
	if (AArcGameState* GS = ArcRules::GS(this))
	{
		GS->MulticastCone(Here, Aim, CleaveLength, 24.f, ArcLisible::Danger);
		GS->MulticastSlash(Here, Aim, 260.f, 120.f, ArcLisible::Danger);
	}
}

void AArcChampion::OnDied(AArcCharacterBase* Killer)
{
	Super::OnDied(Killer);
	const FVector At = GetActorLocation();
	// toujours de quoi se soigner, en plus du butin de NotifyDeath
	AArcPickup::Drop(GetWorld(), At, EArcPickupKind::HealthOrb);
	if (AArcGameState* GS = ArcRules::GS(this)) GS->MulticastBurst(At, 200.f, ChampCape);
}
