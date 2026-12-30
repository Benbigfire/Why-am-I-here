#include "ArcNecro.h"
#include "ArcArena.h"
#include "ArcBosses.h"
#include "ArcChampion.h"
#include "ArcClay.h"
#include "ArcGameState.h"
#include "ArcHero.h"
#include "ArcMicacael.h"
#include "ArcMinion.h"
#include "ArcModel.h"
#include "ArcPerks.h"
#include "ArcRules.h"
#include "ArcVoie.h"
#include "ArcWater.h"
#include "ArcZone.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"

namespace ArcNecroTuning
{
	const FLinearColor Soul(0.2f, 1.f, 0.42f), Ink(0.012f, 0.016f, 0.014f), Blood(0.85f, 0.04f, 0.06f), Bone(0.85f, 0.78f, 0.62f);

	constexpr int32 TotalServants = 16;    // tous nécromanciens confondus : la Steam Deck doit suivre
	constexpr double CorpseLasts = 20.0;   // un corps reste utilisable
	constexpr int32 MaxCorpses = 16;
	constexpr float Watch = 1500.f;        // jusqu'où les serviteurs vont chercher un ennemi, compté depuis leur maître
	constexpr double OrderLasts = 9.0, RecallLasts = 3.0;
	constexpr float WeakPart = 0.3f;       // un ennemi ordinaire sous cette part de vie est avalé d'un coup
	constexpr float FlyHeight = 165.f;     // au-dessus de la tête des ennemis
	constexpr int32 NumBeads = 22;
	constexpr float BiteTime = 0.42f;

	/** Les moitiés du livre sont exportées penchées de 20 degrés, comme il les tient. */
	const FVector MeshSpine(0.f, 0.9397f, 0.342f), MeshPages(0.f, -0.342f, 0.9397f);

	float GapTo(const FVector& From, const AArcCharacterBase* C)
	{
		return FMath::Max(0.f, float(FVector::Dist2D(From, C->GetActorLocation())) - C->GetSimpleCollisionRadius());
	}

	const TCHAR* Species(EArcMonsterKind K)
	{
		const TCHAR* Names[] = { TEXT("gobelin"), TEXT("squelette"), TEXT("armure"), TEXT("follet"), TEXT("mutant"), TEXT("anguille"), TEXT("ogre") };
		return int32(K) < UE_ARRAY_COUNT(Names) ? Names[int32(K)] : nullptr;
	}
}

using namespace ArcNecroTuning;

UArcNecro::UArcNecro()
{
	PrimaryComponentTick.bCanEverTick = true;
	SetIsReplicatedByDefault(true);
}

void UArcNecro::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UArcNecro, BeamTarget);
	DOREPLIFETIME(UArcNecro, Order);
	DOREPLIFETIME(UArcNecro, FlyEnd);
}

AArcHero* UArcNecro::Hero() const
{
	return Cast<AArcHero>(GetOwner());
}

void UArcNecro::Prepare()
{
	if (Bodies.Num() > 0 || GetNetMode() == NM_DedicatedServer || !HasTroop()) return;
	for (const TCHAR* Look : { TEXT("danseuse_morte"), TEXT("danseur_mort") }) Bodies.Add(UArcModel::Preload(Look));
	if (!Raises()) return;
	for (const TCHAR* Look : { TEXT("zombie_gobelin"), TEXT("zombie_gobelin_champion"), TEXT("zombie_squelette"), TEXT("zombie_squelette_champion"), TEXT("zombie_armure"), TEXT("zombie_armure_champion"), TEXT("zombie_ogre"), TEXT("zombie_ogre_champion"), TEXT("zombie_follet"), TEXT("zombie_mutant"), TEXT("zombie_anguille"), TEXT("zombie_guerrier"), TEXT("zombie_archer"), TEXT("zombie_clerc"), TEXT("zombie_mage") }) Bodies.Add(UArcModel::Preload(Look));
}

bool UArcNecro::IsNecro() const
{
	const AArcHero* H = Hero();
	const FArcClassDef* C = H && !H->NeedsClassChoice() ? H->GetClassDef() : nullptr;
	return C && C->Id == TEXT("necromancien");
}

bool UArcNecro::Raises() const
{
	const AArcHero* H = Hero();
	return IsNecro() || (H && H->GetKit().Abilities.ContainsByPredicate([](const FArcAbility& A) { return A.Form == EArcForm::Raise; }));
}

bool UArcNecro::HasTroop() const
{
	const AArcHero* H = Hero();
	// un danseur déjà levé reste jusqu'au bout de son temps, même si le sort a été remplacé entre-temps
	if (Servants.ContainsByPredicate([](const TWeakObjectPtr<AArcMinion>& M) { return M.IsValid() && !M->IsDead() && M->IsDancer(); })) return true;
	if (H && H->GetVoie()->HasGiant()) return true; // le colosse aussi
	return Raises() || (H && H->GetKit().Abilities.ContainsByPredicate([](const FArcAbility& A) { return A.Form == EArcForm::Echo || (A.Form == EArcForm::Nova && A.ServantLife > 0.f); })); // un écho peut lever les siens
}

bool UArcNecro::IsFlying() const
{
	return FlyEnd > 0.0 && Arc::Now(this) < FlyEnd;
}

// ------------------------------------------------------------------------------------------------
// La troupe
// ------------------------------------------------------------------------------------------------

int32 UArcNecro::MaxServants() const
{
	int32 Necros = 0;
	for (TActorIterator<AArcHero> It(GetWorld()); It; ++It) Necros += It->GetNecro()->HasTroop() ? 1 : 0;
	return FMath::Min(IsNecro() ? int32(Hero()->GetMaxResource()) : 5, TotalServants / FMath::Max(1, Necros));
}

int32 UArcNecro::CountServants() const
{
	int32 N = 0;
	for (const TWeakObjectPtr<AArcMinion>& M : Servants) if (M.IsValid() && !M->IsDead() && !M->GetSpec().bLimb) ++N;
	return N;
}

void UArcNecro::MakeRoom(int32 Needed)
{
	int32 Extra = CountServants() + Needed - MaxServants();
	for (int32 i = 0; i < Servants.Num() && Extra > 0; ++i)
	{
		AArcMinion* M = Servants[i].Get();
		if (!M || M->IsDead() || M->GetSpec().Titan != EArcTitan::Aucun || M->GetSpec().bGiant) continue;
		M->Kill(nullptr);
		--Extra;
	}
}

int32 UArcNecro::Gather(const FVector& To)
{
	AArcGameState* GS = ArcRules::GS(Hero());
	int32 Num = 0;
	for (const TWeakObjectPtr<AArcMinion>& M : TArray<TWeakObjectPtr<AArcMinion>>(Servants))
	{
		if (!M.IsValid() || M->IsDead()) continue;
		if (!M->GetSpec().bLimb) ++Num;
		if (GS) GS->MulticastBeam(M->GetActorLocation(), To + FVector(0, 0, 60.f), Soul, false);
		M->Kill(nullptr);
	}
	Servants.Reset();
	return Num;
}

void UArcNecro::Enlist(AArcMinion& M)
{
	Servants.Add(&M);
	NextLead = 0.0;
}

void UArcNecro::Corpse(const AArcMonster& M)
{
	const TCHAR* Name = Species(M.Kind);
	if (!Name || M.bBoss) return;
	FCorpse C;
	C.At = M.GetActorLocation();
	C.Kind = M.Kind;
	C.Look = FName(FString::Printf(TEXT("zombie_%s%s"), Name, M.IsA<AArcChampion>() ? TEXT("_champion") : TEXT("")));
	C.When = Arc::Now(&M);
	for (TActorIterator<AArcHero> It(M.GetWorld()); It; ++It)
	{
		UArcNecro* N = It->GetNecro();
		if (!N->Raises()) continue;
		N->Corpses.Add(C);
		if (N->Corpses.Num() > MaxCorpses) N->Corpses.RemoveAt(0);
	}
}

void UArcNecro::LeadServants()
{
	AArcHero* H = Hero();
	const double T = Arc::Now(this);
	const FVector Me = H->GetActorLocation();
	if (Order && (Order->IsDead() || Order->IsOutboard() || T > OrderUntil)) Order = nullptr;

	TArray<AArcCharacterBase*> Enemies;
	if (T >= RecallUntil)
	{
		for (TActorIterator<AArcCharacterBase> It(GetWorld()); It; ++It)
		{
			if (!It->IsDead() && H->IsEnemyOf(*It) && It->IsWorthTargeting() && !It->IsOutboard() && GapTo(Me, *It) < Watch) Enemies.Add(*It);
		}
	}
	const int32 N = FMath::Max(1, Servants.Num());
	for (int32 i = 0; i < Servants.Num(); ++i)
	{
		AArcMinion* M = Servants[i].Get();
		const FVector At = M->GetActorLocation();
		AArcCharacterBase* Best = M->GetSpec().bLimb ? nullptr : Order.Get();
		if (!Best)
		{
			float Score = MAX_flt;
			for (AArcCharacterBase* E : Enemies)
			{
				if (FMath::Abs(E->GetActorLocation().Z - At.Z) > 350.f + E->GetSimpleCollisionHalfHeight()) continue; // le dragon dans le ciel
				const float S = GapTo(At, E) + 0.35f * GapTo(Me, E) - (E == M->GetOrder() ? 200.f : 0.f);
				if (S < Score) { Score = S; Best = E; }
			}
		}
		// au repos, en demi-cercle derrière lui
		const float Turn = H->GetActorRotation().Yaw + 180.f + (N > 1 ? FMath::Lerp(-95.f, 95.f, i / float(N - 1)) : 0.f);
		M->SetOrder(Best, Me + FRotator(0, Turn, 0).Vector() * (i % 2 ? 260.f : 190.f), Order != nullptr);
	}
}

void UArcNecro::PressCommand()
{
	AArcHero* H = Hero();
	if (!H || !IsNecro() || !H->CanAct()) return;
	AArcCharacterBase* Best = H->GetAutoTarget();
	if (!Best)
	{
		float Near = 380.f; // autour du curseur
		for (TActorIterator<AArcCharacterBase> It(GetWorld()); It; ++It)
		{
			if (It->IsDead() || !H->IsEnemyOf(*It) || !It->IsWorthTargeting()) continue;
			const float D = GapTo(H->GetAimPoint(), *It);
			if (D < Near) { Near = D; Best = *It; }
		}
	}
	ServerCommand(Best);
}

void UArcNecro::ServerCommand_Implementation(AArcCharacterBase* Enemy)
{
	AArcHero* H = Hero();
	if (!H || !IsNecro() || H->IsDead()) return;
	const double T = Arc::Now(this);
	const bool bAttack = Enemy && !Enemy->IsDead() && H->IsEnemyOf(Enemy);
	Order = bAttack ? Enemy : nullptr;
	OrderUntil = T + OrderLasts;
	RecallUntil = bAttack ? 0.0 : T + RecallLasts;
	NextLead = 0.0;
	if (AArcGameState* GS = ArcRules::GS(H))
	{
		const AArcCharacterBase* At = bAttack ? Enemy : H;
		GS->MulticastText(At->GetActorLocation() + FVector(0, 0, At->GetVisualHeight()), bAttack ? TEXT("Attaquez !") : TEXT("À moi !"), Soul, true);
	}
}

// ------------------------------------------------------------------------------------------------
// Les sorts (serveur)
// ------------------------------------------------------------------------------------------------

bool UArcNecro::Wants(const FArcAbility& A) const
{
	const AArcHero* H = Hero();
	const FVector Me = H->GetActorLocation();
	int32 Close = 0;
	bool bAny = false, bPrey = false;
	for (TActorIterator<AArcCharacterBase> It(GetWorld()); It; ++It)
	{
		if (It->IsDead() || !H->IsEnemyOf(*It) || !It->IsWorthTargeting()) continue;
		const float Gap = GapTo(Me, *It);
		bAny |= Gap < 1100.f;
		Close += Gap < 420.f ? 1 : 0;
		bPrey |= Gap < A.Range && It->bBoss && It->GetHealthPct() <= A.DevourBoss;
	}
	const float Count = H->GetResource(); // connu aussi chez le joueur
	switch (A.Form)
	{
	case EArcForm::Raise: return bAny && (IsNecro() ? Count <= H->GetMaxResource() - FMath::Min(2, A.Count) : CountServants() <= MaxServants() - 2);
	case EArcForm::Sacrifice: return A.Perk.bDevour ? Count >= 2.f && H->GetHealthPct() < 0.55f : Count >= 3.f && bAny;
	case EArcForm::Fly: return Close >= 3 || (Close >= 1 && H->GetHealthPct() < 0.45f);
	case EArcForm::Devour: return bPrey || (bAny && A.Titan != EArcTitan::Aucun);
	default: return bAny;
	}
}

void UArcNecro::Drain(const FArcAbility& A, const FVector& Dir, AArcCharacterBase* AimTarget)
{
	AArcHero* H = Hero();
	const FVector Me = H->GetActorLocation();
	AArcCharacterBase* C = AimTarget;
	if (!C)
	{
		// personne de visé : le plus proche dans la direction du regard
		float Best = A.Range;
		for (AArcCharacterBase* E : ArcRules::CharactersIn(GetWorld(), Me, A.Range, 350.f))
		{
			const float Gap = GapTo(Me, E);
			if (!H->IsEnemyOf(E) || Gap >= Best || FVector::DotProduct((E->GetActorLocation() - Me).GetSafeNormal2D(), Dir) < 0.8f) continue;
			Best = Gap;
			C = E;
		}
	}
	if (!C) return;
	BeamTarget = C;
	BeamUntil = Arc::Now(this) + 0.45;
	FArcHit Hit; // sans origine : un rayon tenu ne fait pas sursauter à chaque battement
	Hit.Damage = A.Damage * H->GetDamageScale();
	Hit.Element = A.Element;
	C->ReceiveHit(Hit, H);
}

void UArcNecro::Raise(const FArcAbility& A, const FVector& Dir)
{
	AArcHero* H = Hero();
	const FVector Me = H->GetActorLocation();
	const double T = Arc::Now(this);
	Corpses.RemoveAll([T](const FCorpse& C) { return T - C.When > CorpseLasts; });
	const int32 Count = FMath::Min(A.Count, MaxServants());
	MakeRoom(Count);

	bool bHeroUp = false;
	for (const TWeakObjectPtr<AArcMinion>& M : Servants) bHeroUp |= M.IsValid() && !M->IsDead() && M->GetSpec().Life > 1.4f;
	for (int32 i = 0; i < Count; ++i)
	{
		FArcMinionSpec S;
		S.Seconds = A.ServantLife;
		FVector At = Me + Dir.RotateAngleAxis((i - (Count - 1) * 0.5f) * 38.f, FVector::UpVector) * 210.f;
		const int32 Body = A.Servant == EArcServant::Archers ? INDEX_NONE : Corpses.FindLastByPredicate([&](const FCorpse& C) { return FVector::Dist2D(C.At, Me) < A.Radius; });
		if (i == 0 && A.Perk.bHeroes && !bHeroUp)
		{
			// un de ceux qui sont entrés dans la tour avant nous : plus solide que les autres
			struct FFallen { const TCHAR* Look; EArcMonsterKind Kind; };
			const FFallen Fallen[] = { { TEXT("zombie_guerrier"), EArcMonsterKind::Armure }, { TEXT("zombie_archer"), EArcMonsterKind::Squelette }, { TEXT("zombie_clerc"), EArcMonsterKind::Armure }, { TEXT("zombie_mage"), EArcMonsterKind::Squelette } };
			const FFallen& F = Fallen[Raised % UE_ARRAY_COUNT(Fallen)];
			S.Kind = F.Kind;
			S.Look = F.Look;
			S.Life = 1.5f;
			S.Power = 1.4f;
		}
		else if (Body != INDEX_NONE)
		{
			S.Kind = Corpses[Body].Kind;
			S.Look = Corpses[Body].Look;
			At = Corpses[Body].At;
			Corpses.RemoveAt(Body);
			if (S.Kind == EArcMonsterKind::Ogre) { S.Life = 0.6f; S.Power = 0.6f; }
		}
		else if (A.Servant == EArcServant::Archers || Raised % 2 == 1)
		{
			S.Kind = EArcMonsterKind::Squelette;
			S.Look = TEXT("zombie_squelette");
		}
		S.Power *= A.Boost; // cartes de dégâts
		++Raised;
		if (AArcMinion* M = AArcMinion::Raise(*H, S, At)) Servants.Add(M);
	}
	NextLead = 0.0;
}

void UArcNecro::RaiseDancers(const FArcAbility& A)
{
	AArcHero* H = Hero();
	const int32 Count = FMath::Min(A.Count, MaxServants());
	MakeRoom(Count);
	int32 Up = 0;
	for (int32 i = 0; i < Count; ++i)
	{
		// Ils vont au contact et tiennent un peu plus qu'un gobelin. Une danseuse, un danseur, une danseuse...
		FArcMinionSpec S;
		S.Kind = EArcMonsterKind::Gobelin;
		S.Look = i % 2 ? TEXT("danseur_mort") : TEXT("danseuse_morte");
		S.Seconds = A.ServantLife;
		S.Life = 1.6f;
		S.Power = 0.8f * A.Boost; // cartes de dégâts
		const float Turn = H->GetActorRotation().Yaw + 360.f * i / Count;
		if (AArcMinion* M = AArcMinion::Raise(*H, S, H->GetActorLocation() + FRotator(0, Turn, 0).Vector() * 230.f))
		{
			Servants.Add(M);
			++Up;
		}
	}
	if (AArcGameState* GS = ArcRules::GS(H); GS && Up > 0)
	{
		const FString Text = Up > 1 ? FString::Printf(TEXT("%d danseurs morts se lèvent !"), Up) : FString(TEXT("Un danseur mort se lève !"));
		GS->MulticastText(H->GetActorLocation() + FVector(0, 0, H->GetVisualHeight()), Text, Soul, true);
	}
	NextLead = 0.0;
}

void UArcNecro::Sacrifice(const FArcAbility& A)
{
	AArcHero* H = Hero();
	UWorld* W = GetWorld();
	AArcGameState* GS = ArcRules::GS(H);
	const TArray<TWeakObjectPtr<AArcMinion>> Now = Servants; // la liste change pendant qu'ils tombent
	for (const TWeakObjectPtr<AArcMinion>& Weak : Now)
	{
		AArcMinion* M = Weak.Get();
		if (!M || M->IsDead() || M->GetSpec().Titan != EArcTitan::Aucun || FVector::Dist2D(M->GetActorLocation(), H->GetActorLocation()) > A.Range) continue;
		const FVector At = M->GetActorLocation();
		if (A.Perk.bDevour)
		{
			H->Heal(A.LifeGain * H->GetMaxHealth());
			if (GS) GS->MulticastBeam(At, H->GetActorLocation(), Blood, false);
			MulticastBite(At, H->GetActorRotation().Yaw, 1.f);
			M->Kill(nullptr);
			continue;
		}
		ArcRules::Explode(W, ArcRules::GroundPoint(W, At), A.Radius, A.Damage * H->GetDamageScale(), A.Element, H, A.Stun);
		if (A.Perk.Split > 0) ArcPerks::Split(H, A, At, H->GetDamageScale(), {});
		if (FMath::FRand() < A.Perk.RiseAgain)
		{
			if (GS) GS->MulticastText(At + FVector(0, 0, M->GetVisualHeight()), TEXT("Il se relève"), Soul, false);
			continue;
		}
		M->Kill(nullptr);
	}
}

EArcTitan UArcNecro::TitanOf(const AArcMonster& Boss)
{
	if (Boss.IsA<AArcBossOctopus>()) return EArcTitan::Matriarche;
	if (Boss.IsA<AArcBossMicacael>()) return EArcTitan::Micacael;
	if (Boss.IsA<AArcBossDragon>()) return EArcTitan::Vorgath;
	const AArcGameState* GS = ArcRules::GS(&Boss);
	return GS && AArcArena::Theme(GS->Floor).Kind == 2 ? EArcTitan::Forge : EArcTitan::Conservateur;
}

void UArcNecro::LearnTitan(const AArcMonster& Boss)
{
	AArcHero* H = Hero();
	const FName Id = ArcData::TrophyFor(TitanOf(Boss));
	const FArcUpgradeDef* U = ArcData::FindUpgrade(H->ClassId, Id);
	if (!U) return;
	const FName Class = H->ClassId;
	H->Upgrades.RemoveAll([Class](const FName& Old) { const FArcUpgradeDef* D = ArcData::FindUpgrade(Class, Old); return D && D->bTrophy; });
	H->Upgrades.Add(Id);
	H->RebuildKit();
	if (AArcGameState* GS = ArcRules::GS(H))
	{
		GS->MulticastText(H->GetActorLocation() + FVector(0, 0, 240), U->Name, Soul, true);
		GS->MulticastFeed(FString::Printf(TEXT("Le livre de %s a dévoré un boss. Son Festin appelle maintenant : %s"), *H->GetDisplayName(), *U->Name), Soul);
	}
}

void UArcNecro::SummonTitan(const FArcAbility& A, const FVector& Dir)
{
	AArcHero* H = Hero();
	for (const TWeakObjectPtr<AArcMinion>& M : TArray<TWeakObjectPtr<AArcMinion>>(Servants))
	{
		if (M.IsValid() && !M->IsDead() && M->GetSpec().Titan != EArcTitan::Aucun) M->Kill(nullptr); // un seul titan à la fois
	}
	FArcMinionSpec S;
	S.Titan = A.Titan;
	S.Seconds = A.ServantLife;
	S.Power = 1.5f;
	switch (A.Titan)
	{
	case EArcTitan::Matriarche: S.Kind = EArcMonsterKind::Pieuvre; S.Look = TEXT("zombie_pieuvre"); S.Size = 0.55f; S.Life = 0.25f; break;
	case EArcTitan::Micacael: S.Kind = EArcMonsterKind::Micacael; S.Look = TEXT("zombie_micacael"); S.Life = 0.25f; break;
	case EArcTitan::Vorgath: S.Kind = EArcMonsterKind::Dragon; S.Look = TEXT("zombie_dragon"); S.Size = 0.5f; S.Life = 0.2f; S.Power = 1.2f; break;
	case EArcTitan::Forge: S.Kind = EArcMonsterKind::Ogre; S.Look = TEXT("zombie_ogre"); S.Life = 2.5f; break;
	default: S.Kind = EArcMonsterKind::Ogre; S.Look = TEXT("zombie_ogre_champion"); S.Life = 2.5f; break;
	}
	MakeRoom(1);
	const FVector At = H->GetActorLocation() + Dir * 420.f;
	if (AArcMinion* M = AArcMinion::Raise(*H, S, At)) Servants.Add(M);
	if (A.Titan == EArcTitan::Matriarche)
	{
		for (int32 i = 0; i < 3; ++i)
		{
			FArcMinionSpec L = S;
			L.Kind = EArcMonsterKind::Tentacule;
			L.Look = TEXT("zombie_tentacule");
			L.Size = 0.8f;
			L.Life = 1.f;
			L.bLimb = true;
			if (AArcMinion* M = AArcMinion::Raise(*H, L, At + Dir.RotateAngleAxis(120.f * i, FVector::UpVector) * 420.f)) Servants.Add(M);
		}
	}
	if (AArcGameState* GS = ArcRules::GS(H)) GS->MulticastPillar(ArcRules::GroundPoint(GetWorld(), At), 90.f, Soul);
	NextLead = 0.0;
}

void UArcNecro::Devour(const FArcAbility& A, const FVector& Dir)
{
	AArcHero* H = Hero();
	const FVector Me = H->GetActorLocation();
	AArcMonster *Boss = nullptr, *Weak = nullptr, *Near = nullptr;
	float NearGap = A.Range, Low = WeakPart;
	for (TActorIterator<AArcMonster> It(GetWorld()); It; ++It)
	{
		AArcMonster* M = *It;
		if (M->IsDead() || !H->IsEnemyOf(M) || !M->IsWorthTargeting()) continue;
		const float Gap = GapTo(Me, M);
		if (Gap > A.Range || FMath::Abs(M->GetActorLocation().Z - Me.Z) > 450.f) continue;
		if (M->bBoss && M->GetHealthPct() <= A.DevourBoss) Boss = M;
		if (!M->bBoss && M->Kind != EArcMonsterKind::Tentacule && M->GetHealthPct() <= Low) { Low = M->GetHealthPct(); Weak = M; }
		if (Gap < NearGap) { NearGap = Gap; Near = M; }
	}

	AArcMonster* Meal = Boss ? Boss : Weak ? Weak : Near;
	if (Meal)
	{
		const FVector To = Meal->GetActorLocation() - Me;
		MulticastBite(Meal->GetActorLocation(), To.IsNearlyZero() ? H->GetActorRotation().Yaw : To.Rotation().Yaw, FMath::Clamp(Meal->GetSimpleCollisionRadius() / 32.f, 2.2f, 6.f));
	}
	if (Boss || Weak)
	{
		FArcHit Hit; // il porte tout ce qui reste de sa vie : le score et l'expérience comptent comme d'habitude
		Hit.Damage = Meal->GetHealth() * 20.f;
		Hit.bHeavy = true;
		Hit.From = Me;
		H->Heal(H->GetMaxHealth() * (Boss ? 1.f : 0.25f));
		const EArcTitan Was = A.Titan;
		if (Boss && Boss->EndsFight()) LearnTitan(*Boss); // avant sa mort : elle peut ouvrir l'étage suivant
		{
			const ArcPerks::FScope Scope(nullptr); // le repas a déjà été compté
			Meal->ReceiveHit(Hit, H);
		}
		if (!Meal->IsDead()) Meal->Kill(H);
		if (Boss || Was == EArcTitan::Aucun) return;
	}
	else if (Near)
	{
		FArcHit Hit;
		Hit.Damage = A.Damage * H->GetDamageScale();
		Hit.bHeavy = true;
		Hit.From = Me;
		Near->ReceiveHit(Hit, H);
	}
	if (A.Titan != EArcTitan::Aucun) SummonTitan(A, Dir);
}

// ------------------------------------------------------------------------------------------------
// Le vol sur le livre
// ------------------------------------------------------------------------------------------------

void UArcNecro::Fly(const FArcAbility& A)
{
	FlyAbility = A;
	FlyEnd = Arc::Now(this) + A.ZoneDuration;
	NextBite = 0.0;
	LastTrail = Hero()->GetActorLocation();
	Hero()->ForceNetUpdate();
}

void UArcNecro::TickFlight(float Dt)
{
	AArcHero* H = Hero();
	UCharacterMovementComponent* Move = H->GetCharacterMovement();
	const bool bWant = IsFlying() && !H->IsDead();
	const bool bMoves = H->HasAuthority() || H->IsLocallyControlled();
	if (bWant != bFlying)
	{
		bFlying = bWant;
		H->bHovering = bWant;
		H->GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, bWant || H->IsDead() ? ECR_Ignore : ECR_Block);
		if (!bWant)
		{
			if (bMoves && !H->IsDead()) Move->SetMovementMode(MOVE_Falling);
			if (H->HasAuthority()) EndFlight();
		}
	}
	if (!bFlying) return;
	const FVector Me = H->GetActorLocation();
	if (bMoves)
	{
		if (Move->MovementMode != MOVE_Flying) Move->SetMovementMode(MOVE_Flying);
		// il suit le relief, et l'eau, en regardant un peu devant lui
		float Ground = -MAX_flt;
		const FVector Ahead = Me + H->GetVelocity().GetSafeNormal2D() * 140.f;
		for (const FVector& P : { Me, Ahead })
		{
			Ground = FMath::Max(Ground, ArcRules::FloorZ(GetWorld(), P, 60.f));
			if (const AArcWater* Wt = AArcWater::FindAt(GetWorld(), P)) Ground = FMath::Max(Ground, Wt->SurfaceZ);
		}
		const float Want = Ground + H->GetSimpleCollisionHalfHeight() + FlyHeight;
		Move->Velocity.Z = FMath::Clamp((Want - Me.Z) * 6.f, -500.f, 700.f);
	}
	if (!H->HasAuthority()) return;

	const ArcPerks::FScope Scope(&FlyAbility);
	const double T = Arc::Now(this);
	if (FlyAbility.Damage > 0.f && T >= NextBite)
	{
		NextBite = T + 0.3;
		AArcCharacterBase* First = nullptr;
		for (AArcCharacterBase* C : ArcRules::CharactersIn(GetWorld(), Me, FlyAbility.Radius, 500.f))
		{
			if (!H->IsEnemyOf(C)) continue;
			FArcHit Hit;
			Hit.Damage = FlyAbility.Damage * H->GetDamageScale();
			Hit.From = Me;
			C->ReceiveHit(Hit, H);
			if (!First) First = C;
		}
		if (First) MulticastBite(First->GetActorLocation() + FVector(0, 0, 40.f), H->GetActorRotation().Yaw, 1.2f);
	}
	if (FlyAbility.bLeaveZone && FVector::Dist2D(Me, LastTrail) > FlyAbility.LeaveRadius * 1.6f)
	{
		LastTrail = Me;
		FArcZoneSpec Z;
		Z.Kind = FlyAbility.LeaveKind; Z.Radius = FlyAbility.LeaveRadius; Z.Duration = FlyAbility.LeaveDuration;
		ArcRules::SpawnZone(GetWorld(), ArcRules::GroundPoint(GetWorld(), Me), Z, H);
	}
}

void UArcNecro::EndFlight()
{
	AArcHero* H = Hero();
	FlyEnd = 0.0;
	if (H->IsDead()) return;
	// jamais posé dans un mur ni hors de la map
	const FVector Me = H->GetActorLocation(), Out = AArcArena::Safe(Me, H->GetSimpleCollisionRadius() + 5.f);
	if (FVector::Dist2D(Me, Out) > 20.f && !AArcWater::FindAt(GetWorld(), Me)) H->SetActorLocation(FVector(Out.X, Out.Y, Me.Z), false, nullptr, ETeleportType::TeleportPhysics);
	if (FlyAbility.Perk.EndBlast <= 0.f) return;
	FArcAbility B = FlyAbility;
	B.Damage = FlyAbility.Perk.EndBlast;
	B.Radius = FlyAbility.Perk.EndBlastRadius;
	B.Push = 900.f;
	B.bHeavy = true;
	const FVector Ground = ArcRules::GroundPoint(GetWorld(), H->GetActorLocation());
	ArcPerks::NovaAt(*H, B, Ground + FVector(0, 0, 85.f), H->GetDamageScale());
}

// ------------------------------------------------------------------------------------------------
// Chaque image
// ------------------------------------------------------------------------------------------------

void UArcNecro::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* Tick)
{
	Super::TickComponent(DeltaTime, TickType, Tick);
	AArcHero* H = Hero();
	if (!H) return;
	if (H->HasAuthority())
	{
		Servants.RemoveAll([](const TWeakObjectPtr<AArcMinion>& M) { return !M.IsValid() || M->IsDead(); });
		if (!HasTroop())
		{
			for (const TWeakObjectPtr<AArcMinion>& M : TArray<TWeakObjectPtr<AArcMinion>>(Servants)) M->Kill(nullptr); // il a changé de classe ou de sort
			Servants.Reset();
			BeamTarget = nullptr;
			FlyEnd = 0.0;
		}
		else
		{
			const double T = Arc::Now(this);
			if (IsNecro()) H->Resource = CountServants();
			if (T > BeamUntil || H->IsDead()) BeamTarget = nullptr;
			if (T >= NextLead)
			{
				NextLead = T + 0.2;
				LeadServants();
			}
		}
	}
	TickFlight(DeltaTime);
	if (GetNetMode() == NM_DedicatedServer) return;
	LookAge += DeltaTime;
	TickBeam();
	TickBites(DeltaTime);
}

// ------------------------------------------------------------------------------------------------
// Ce qu'on voit
// ------------------------------------------------------------------------------------------------

void UArcNecro::AddBook(TArray<TObjectPtr<UStaticMeshComponent>>& Out)
{
	for (const TCHAR* Piece : { TEXT("arme"), TEXT("bouclier") })
	{
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(GetOwner());
		C->SetStaticMesh(UArcModel::Mesh(TEXT("necromancien"), Piece));
		if (UMaterialInterface* Mat = UArcModel::Clay()) C->SetMaterial(0, Mat);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetGenerateOverlapEvents(false);
		C->SetCanEverAffectNavigation(false);
		C->SetupAttachment(GetOwner()->GetRootComponent());
		C->RegisterComponent();
		C->SetVisibility(false);
		Out.Add(C);
	}
}

void UArcNecro::PoseBook(UStaticMeshComponent* Left, UStaticMeshComponent* Right, const FVector& At, const FVector& Spine, const FVector& Pages, float Close, float Size)
{
	static const FQuat Rest = FRotationMatrix::MakeFromZY(MeshPages, MeshSpine).ToQuat();
	const FQuat Turn = FRotationMatrix::MakeFromZY(Pages, Spine).ToQuat() * Rest.Inverse();
	const float A = FMath::DegreesToRadians(76.f * Close); // les moitiés sont déjà relevées de 14 degrés
	Left->SetWorldLocationAndRotation(At, Turn * FQuat(MeshSpine, A));
	Right->SetWorldLocationAndRotation(At, Turn * FQuat(MeshSpine, -A));
	Left->SetWorldScale3D(FVector(Size));
	Right->SetWorldScale3D(FVector(Size));
}

void UArcNecro::TickBeam()
{
	AArcHero* H = Hero();
	const AArcCharacterBase* C = BeamTarget.Get();
	const bool bOn = C && !C->IsDead() && !H->IsDead();
	if (bOn && Beads.Num() == 0)
	{
		for (int32 i = 0; i < NumBeads; ++i)
		{
			const bool bSoul = i % 4 == 0;
			Beads.Add(ArcClay::Add(H, H->GetRootComponent(), TEXT("boule"), FVector::ZeroVector, FRotator::ZeroRotator, FVector(0.1f), bSoul ? Soul : Ink, bSoul ? 2.f : 0.f));
		}
	}
	const float T = ArcClay::Step(LookAge);
	const FVector To = H->GetActorLocation() + H->GetActorForwardVector() * 62.f + FVector(0, 0, 12.f); // le livre ouvert
	const FVector From = bOn ? C->GetActorLocation() : To;
	const FVector Along = To - From, Side = FVector::CrossProduct(Along.GetSafeNormal(), FVector::UpVector);
	for (int32 i = 0; i < Beads.Num(); ++i)
	{
		UStaticMeshComponent* B = Beads[i];
		if (!B) continue;
		if (B->IsVisible() != bOn) B->SetVisibility(bOn);
		if (!bOn) continue;
		// les perles coulent de l'ennemi vers le livre, tordues comme une corde
		const float U = FMath::Frac(T * 1.5f + float(i) / Beads.Num()), Belly = FMath::Sin(U * PI);
		const float A = U * 11.f + T * 7.f + (i % 2) * PI;
		B->SetWorldLocation(From + Along * U + (Side * FMath::Cos(A) + FVector::UpVector * FMath::Sin(A)) * 17.f * Belly + FVector(0, 0, 28.f * Belly));
		B->SetWorldScale3D(FVector((i % 4 == 0 ? 0.13f : 0.24f) * (0.55f + 0.6f * Belly)));
	}
}

void UArcNecro::MulticastBite_Implementation(FVector_NetQuantize At, float Yaw, float Size)
{
	if (GetNetMode() == NM_DedicatedServer) return;
	int32 Slot = Bites.IndexOfByPredicate([](const FBite& B) { return B.Age >= BiteTime; });
	if (Slot == INDEX_NONE)
	{
		if (Bites.Num() >= 6) return; // assez de mâchoires à l'écran
		Slot = Bites.AddDefaulted();
		AddBook(Jaws);
	}
	FBite& B = Bites[Slot];
	B.At = At;
	B.Yaw = Yaw;
	B.Size = Size;
	B.Age = 0.f;
}

void UArcNecro::TickBites(float Dt)
{
	AArcHero* H = Hero();
	for (int32 i = 0; i < Bites.Num(); ++i)
	{
		FBite& B = Bites[i];
		UStaticMeshComponent *L = Jaws[i * 2], *R = Jaws[i * 2 + 1];
		B.Age += Dt;
		const bool bOn = B.Age < BiteTime;
		if (L->IsVisible() != bOn) { L->SetVisibility(bOn); R->SetVisibility(bOn); }
		if (!bOn) continue;
		// ouvert en grand, il claque d'un coup, reste fermé un instant puis s'efface
		const float U = ArcClay::Step(B.Age) / BiteTime;
		const float Close = FMath::Square(FMath::Clamp((U - 0.12f) / 0.23f, 0.f, 1.f));
		const float Grow = FMath::Clamp(0.5f + U * 4.f, 0.f, 1.f) * FMath::Clamp((1.f - U) / 0.2f, 0.02f, 1.f);
		const FVector Dir = FRotator(0, B.Yaw, 0).Vector();
		const FVector At = B.At - Dir * B.Size * FMath::Lerp(62.f, 40.f, Close) + FVector(0, 0, 25.f);
		// les pages vers l'ennemi, un peu penchées vers la caméra : on voit la gueule se fermer
		PoseBook(L, R, At, FVector::CrossProduct(FVector::UpVector, Dir), (Dir + FVector(0, 0, 0.35f)).GetSafeNormal(), Close, B.Size * Grow);
	}

	// le livre qui le porte : il bat des couvertures comme des ailes
	if (bFlying && Mount.Num() == 0) AddBook(Mount);
	for (UStaticMeshComponent* C : Mount) if (C && C->IsVisible() != bFlying) C->SetVisibility(bFlying);
	if (bFlying)
	{
		const float T = ArcClay::Step(LookAge);
		const FVector Fwd = H->GetActorForwardVector();
		const FVector At = H->GetActorLocation() - FVector(0, 0, H->GetSimpleCollisionHalfHeight() + 12.f + 6.f * FMath::Sin(T * 9.f));
		PoseBook(Mount[0], Mount[1], At, (Fwd - FVector(0, 0, 0.12f)).GetSafeNormal(), (FVector::UpVector + Fwd * 0.12f).GetSafeNormal(), 0.14f + 0.2f * FMath::Sin(T * 9.f), 1.7f);
	}
	if (IsNecro() && H->Model)
	{
		// il n'a qu'un livre : pendant le vol, ses mains sont vides
		for (const TCHAR* Piece : { TEXT("arme"), TEXT("bouclier") })
		{
			UStaticMeshComponent* C = H->Model->Piece(Piece);
			if (C && C->IsVisible() == bFlying) C->SetVisibility(!bFlying);
		}
	}
}
