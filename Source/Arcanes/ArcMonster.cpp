#include "ArcMonster.h"
#include "ArcCine.h"
#include "ArcBalanceCore.h"
#include "ArcBandits.h"
#include "ArcBossCore.h"
#include "ArcModel.h"
#include "ArcMonsterAnim.h"
#include "ArcVoix.h"
#include "ArcStatusComponent.h"
#include "ArcProjectile.h"
#include "ArcSoulCore.h"
#include "ArcRules.h"
#include "ArcArena.h"
#include "ArcWater.h"
#include "ArcElements.h"
#include "ArcZone.h"
#include "ArcGameState.h"
#include "ArcHero.h"
#include "AIController.h"
#include "EngineUtils.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Net/UnrealNetwork.h"

namespace
{
	TArray<FArcMonsterDef> BuildDefs()
	{
		TArray<FArcMonsterDef> D;
		D.SetNum(int32(EArcMonsterKind::BanditDynamite) + 1);
		auto& Gob = D[int32(EArcMonsterKind::Gobelin)];
		Gob.Name = TEXT("Gobelin"); Gob.Health = 60; Gob.Speed = 470; Gob.Damage = 10; Gob.Cooldown = 1.1f; Gob.Range = 170; Gob.Windup = 0.4f;
		Gob.Radius = 32; Gob.HalfHeight = 62; Gob.XP = 10; Gob.Color = FLinearColor(0.24f, 0.33f, 0.5f);

		auto& Sq = D[int32(EArcMonsterKind::Squelette)];
		Sq.Name = TEXT("Squelette archer"); Sq.Health = 50; Sq.Speed = 380; Sq.Damage = 12; Sq.Cooldown = 2.2f; Sq.Range = 1500; Sq.Windup = 0.6f;
		Sq.bRanged = true; Sq.ProjSpeed = 1500; Sq.ProjSize = 14; Sq.bBones = true; Sq.XP = 12; Sq.Color = FLinearColor(0.5f, 0.59f, 0.75f);

		auto& Ar = D[int32(EArcMonsterKind::Armure)];
		Ar.Name = TEXT("Armure creuse"); Ar.Health = 170; Ar.Speed = 340; Ar.Damage = 18; Ar.Cooldown = 1.6f; Ar.Range = 220; Ar.Windup = 0.6f;
		Ar.bMetal = true; Ar.Radius = 42; Ar.HalfHeight = 95; Ar.XP = 22; Ar.Color = FLinearColor(0.16f, 0.24f, 0.39f);

		auto& Fo = D[int32(EArcMonsterKind::Follet)];
		Fo.Name = TEXT("Feu follet"); Fo.Health = 40; Fo.Speed = 420; Fo.Damage = 10; Fo.Cooldown = 2.f; Fo.Range = 1100; Fo.Windup = 0.5f;
		Fo.bRanged = true; Fo.ProjSpeed = 1100; Fo.ProjSize = 26; Fo.Element = EArcElement::Fire; Fo.bFire = true; Fo.bHover = true; Fo.XP = 14;
		Fo.Radius = 30; Fo.HalfHeight = 40; Fo.Color = FLinearColor(1.f, 0.5f, 0.1f);

		auto& Mu = D[int32(EArcMonsterKind::Mutant)];
		Mu.Name = TEXT("Mutant toxique"); Mu.Health = 95; Mu.Speed = 430; Mu.Damage = 12; Mu.Cooldown = 2.f; Mu.Range = 950; Mu.Windup = 0.55f;
		Mu.bRanged = true; Mu.ProjSpeed = 1100; Mu.ProjSize = 30; Mu.Element = EArcElement::Poison; Mu.bAquatic = true; Mu.XP = 16;
		Mu.Radius = 40; Mu.HalfHeight = 75; Mu.Color = FLinearColor(0.35f, 0.6f, 0.15f);

		auto& An = D[int32(EArcMonsterKind::Anguille)];
		An.Name = TEXT("Anguillard"); An.Health = 85; An.Speed = 520; An.Damage = 14; An.Cooldown = 1.4f; An.Range = 200; An.Windup = 0.4f;
		An.Element = EArcElement::Lightning; An.bAquatic = true; An.XP = 16; An.Radius = 36; An.HalfHeight = 80; An.Color = FLinearColor(0.14f, 0.25f, 0.41f);

		auto& Og = D[int32(EArcMonsterKind::Ogre)];
		Og.Name = TEXT("Ogre"); Og.Health = 360; Og.Speed = 330; Og.Damage = 34; Og.Cooldown = 2.6f; Og.Range = 300; Og.Windup = 0.95f; Og.AoE = 330;
		Og.Radius = 75; Og.HalfHeight = 150; Og.XP = 45; Og.Color = FLinearColor(0.23f, 0.3f, 0.45f);

		auto& Te = D[int32(EArcMonsterKind::Tentacule)];
		Te.Name = TEXT("Tentacule"); Te.Health = 200; Te.Speed = 0; Te.Damage = 26; Te.Cooldown = 2.4f; Te.Range = 700; Te.Windup = 0.9f;
		Te.bAquatic = true; Te.bHover = true; Te.Radius = 55; Te.HalfHeight = 200; Te.XP = 0; Te.Color = FLinearColor(0.45f, 0.15f, 0.5f);

		auto& Pi = D[int32(EArcMonsterKind::Pieuvre)];
		Pi.Name = TEXT("La Matriarche des égouts"); Pi.Health = 4200; Pi.Speed = 0; Pi.Damage = 20; Pi.Cooldown = 2.f; Pi.Range = 3000;
		Pi.bAquatic = true; Pi.bHover = true; Pi.Radius = 230; Pi.HalfHeight = 240; Pi.XP = 200; Pi.Color = FLinearColor(0.35f, 0.1f, 0.4f);

		auto& Dr = D[int32(EArcMonsterKind::Dragon)];
		Dr.Name = TEXT("Vorgath, Fléau de Cendre"); Dr.Health = 5200; Dr.Speed = 1400; Dr.Damage = 38; Dr.Cooldown = 2.f; Dr.Range = 450;
		Dr.bHover = true; Dr.bFire = false; Dr.Radius = 200; Dr.HalfHeight = 200; Dr.XP = 400; Dr.Color = FLinearColor(0.35f, 0.05f, 0.03f);

		auto& Mi = D[int32(EArcMonsterKind::Micacael)];
		Mi.Name = TEXT("Micacaël"); Mi.Health = 4500; Mi.Speed = 300; Mi.Damage = 22; Mi.Cooldown = 1.6f; Mi.Range = 330;
		Mi.Radius = 75; Mi.HalfHeight = 140; Mi.XP = 200; Mi.Color = FLinearColor(0.32f, 0.17f, 0.07f);

		// Le peintre et ses toiles : à eux quatre, l'expérience d'un seul boss. Leur vie est réglée dans ArcPeintre.cpp.
		auto& Ca = D[int32(EArcMonsterKind::Cavalier)];
		Ca.Name = TEXT("Le Cavalier"); Ca.Health = 1400; Ca.Speed = 330; Ca.Damage = 20; Ca.Cooldown = 1.6f; Ca.Range = 440;
		Ca.bMetal = true; Ca.Radius = 95; Ca.HalfHeight = 150; Ca.XP = 50; Ca.Color = FLinearColor(0.55f, 0.58f, 0.65f);

		auto& Cr = D[int32(EArcMonsterKind::Cri)];
		Cr.Name = TEXT("Le Cri"); Cr.Health = 1400; Cr.Speed = 560; Cr.Damage = 18; Cr.Cooldown = 2.8f; Cr.Range = 620;
		Cr.Radius = 48; Cr.HalfHeight = 112; Cr.XP = 50; Cr.Color = FLinearColor(0.95f, 0.38f, 0.08f);

		auto& Co = D[int32(EArcMonsterKind::Copie)];
		Co.Name = TEXT("Autoportrait du peintre"); Co.Health = 2940; Co.Speed = 380; Co.Damage = 18; Co.Cooldown = 1.2f; Co.Range = 270;
		Co.Radius = 65; Co.HalfHeight = 130; Co.XP = 70; Co.Color = FLinearColor(0.25f, 0.4f, 0.65f);

		auto& Pe = D[int32(EArcMonsterKind::Peintre)];
		Pe.Name = TEXT("Le Peintre"); Pe.Health = 74; Pe.Speed = 430; Pe.Damage = 3; Pe.Cooldown = 1.f; Pe.Range = 170;
		Pe.Radius = 38; Pe.HalfHeight = 92; Pe.XP = 30; Pe.Color = FLinearColor(1.f, 0.72f, 0.3f);

		auto& Fg = D[int32(EArcMonsterKind::Forgeron)];
		Fg.Name = TEXT("Le Maître de forge"); Fg.Health = 5000; Fg.Speed = 300; Fg.Damage = 24; Fg.Cooldown = 1.6f; Fg.Range = 440;
		Fg.Radius = 95; Fg.HalfHeight = 170; Fg.XP = 200; Fg.Color = FLinearColor(0.34f, 0.2f, 0.16f);

		// Les bandits du train : leurs tirs sont dans ArcBandits.cpp, la dynamite dans ArcDynamiteCore.h.
		auto& Br = D[int32(EArcMonsterKind::BanditRevolver)];
		Br.Name = TEXT("Bandit au revolver"); Br.Health = 70; Br.Speed = 400; Br.Damage = 8; Br.Cooldown = 2.4f; Br.Range = 1200; Br.Windup = 0.6f;
		Br.bRanged = true; Br.ProjSpeed = 1500; Br.ProjSize = 14; Br.Radius = 38; Br.HalfHeight = 88; Br.XP = 13; Br.Color = FLinearColor(0.2f, 0.27f, 0.4f);

		auto& Bf = D[int32(EArcMonsterKind::BanditFusil)];
		Bf.Name = TEXT("Bandit au tromblon"); Bf.Health = 110; Bf.Speed = 360; Bf.Damage = 7; Bf.Cooldown = 3.f; Bf.Range = 620; Bf.Windup = 0.85f;
		Bf.bRanged = true; Bf.ProjSpeed = 1400; Bf.ProjSize = 13; Bf.Radius = 40; Bf.HalfHeight = 90; Bf.XP = 18; Bf.Color = FLinearColor(0.2f, 0.27f, 0.4f);

		auto& Bd = D[int32(EArcMonsterKind::BanditDynamite)];
		Bd.Name = TEXT("Dynamiteur"); Bd.Health = 80; Bd.Speed = 390; Bd.Damage = 26; Bd.Cooldown = 4.2f; Bd.Range = 1100; Bd.Windup = 0.9f;
		Bd.bRanged = true; Bd.Radius = 42; Bd.HalfHeight = 86; Bd.XP = 18; Bd.Color = FLinearColor(0.2f, 0.27f, 0.4f);
		return D;
	}
}

static FArcMonsterDef& DefOf(EArcMonsterKind K)
{
	static TArray<FArcMonsterDef> Defs = BuildDefs();
	return Defs[FMath::Clamp(int32(K), 0, Defs.Num() - 1)];
}

const FArcMonsterDef& AArcMonster::Def(EArcMonsterKind K)
{
	return DefOf(K);
}

void AArcMonster::Regler(EArcMonsterKind K, float Health, float Speed, float Damage)
{
	FArcMonsterDef& D = DefOf(K);
	D.Health = Health;
	D.Speed = Speed;
	D.Damage = Damage;
}

bool AArcMonster::ParseKind(const FString& S, EArcMonsterKind& Out)
{
	const FString L = S.ToLower();
	if (L == TEXT("gobelin")) { Out = EArcMonsterKind::Gobelin; return true; }
	if (L == TEXT("squelette")) { Out = EArcMonsterKind::Squelette; return true; }
	if (L == TEXT("armure")) { Out = EArcMonsterKind::Armure; return true; }
	if (L == TEXT("follet")) { Out = EArcMonsterKind::Follet; return true; }
	if (L == TEXT("mutant")) { Out = EArcMonsterKind::Mutant; return true; }
	if (L == TEXT("anguille") || L == TEXT("anguillard")) { Out = EArcMonsterKind::Anguille; return true; }
	if (L == TEXT("ogre")) { Out = EArcMonsterKind::Ogre; return true; }
	if (L == TEXT("tentacule")) { Out = EArcMonsterKind::Tentacule; return true; }
	if (L == TEXT("bandit") || L == TEXT("revolver")) { Out = EArcMonsterKind::BanditRevolver; return true; }
	if (L == TEXT("tromblon")) { Out = EArcMonsterKind::BanditFusil; return true; }
	if (L == TEXT("dynamiteur")) { Out = EArcMonsterKind::BanditDynamite; return true; }
	return false;
}

AArcMonster::AArcMonster()
{
	Team = EArcTeam::Monsters;
	Anim = CreateDefaultSubobject<UArcMonsterAnim>(TEXT("Anim"));
	AIControllerClass = AAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	SetNetUpdateFrequency(20.f);
	GetCharacterMovement()->RotationRate = FRotator(0, 540, 0);
	GetCharacterMovement()->bOrientRotationToMovement = false;
}

AArcMonster* AArcMonster::SpawnMonster(UWorld* W, EArcMonsterKind K, const FVector& At, float InHealthMul, float InDamageMul, ArcPack::EMood Mood, TSubclassOf<AArcMonster> Class)
{
	if (!W) return nullptr;
	const FArcMonsterDef& D = Def(K);
	const FTransform T(FRotator(0, FMath::FRandRange(0.f, 360.f), 0), At + FVector(0, 0, D.HalfHeight + 10.f));
	AArcMonster* M = W->SpawnActorDeferred<AArcMonster>(Class ? Class.Get() : AArcBandit::IsBandit(K) ? AArcBandit::StaticClass() : AArcMonster::StaticClass(), T, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
	if (!M) return nullptr;
	M->Kind = K;
	M->HealthMul = InHealthMul;
	M->DamageMul = InDamageMul;
	M->Pack.T = ArcPack::RollTemper(uint32(FMath::Rand()));
	M->Pack.T.Mood = Mood;
	M->bLurking = Mood == ArcPack::EMood::Cache;
	M->FinishSpawning(T);
	return M;
}

void AArcMonster::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AArcMonster, Kind);
	DOREPLIFETIME(AArcMonster, bLurking);
}

static bool IsCanvasKind(EArcMonsterKind K)
{
	return K == EArcMonsterKind::Cavalier || K == EArcMonsterKind::Cri || K == EArcMonsterKind::Copie;
}

/** L'étage de ce boss : sa place dans les tableaux d'ArcBalance. */
static int32 BossFloorOf(EArcMonsterKind K)
{
	return K == EArcMonsterKind::Micacael ? 1 : K == EArcMonsterKind::Forgeron ? 2 : K == EArcMonsterKind::Peintre || IsCanvasKind(K) ? 3 : K == EArcMonsterKind::Dragon ? 4 : 0;
}

static float BossArmorOf(EArcMonsterKind K)
{
	const float A = IsCanvasKind(K) ? ArcBalance::CanvasArmor : ArcBalance::BossArmor[BossFloorOf(K)];
	return FMath::Max(AArcMonster::Def(K).bMetal ? 0.3f : 0.f, A); // l'armure du cavalier vaut déjà un peu plus
}

/** Sa vie réglée, pour un héros seul au premier passage. */
static float BossLifeOf(EArcMonsterKind K)
{
	const float L = K == EArcMonsterKind::Cavalier ? Peintre::RiderLife : K == EArcMonsterKind::Cri ? Peintre::CriLife : K == EArcMonsterKind::Copie ? Peintre::CopyLife
		: K == EArcMonsterKind::Peintre ? Peintre::OwnLife : ArcBalance::Lives[BossFloorOf(K)];
	return FMath::Max(1.f, L);
}

float AArcMonster::BossPower() const
{
	const AArcGameState* G = GetWorld()->GetGameState<AArcGameState>();
	return ArcBalance::BossDamage(G ? G->Round : 1) * ArcBalance::BossMight(BossFloorOf(Kind));
}

void AArcMonster::RetuneBoss()
{
	BossVersion = ArcBalance::BossVersion;
	const float NewLife = BossLifeOf(Kind), Left = Health / FMath::Max(1.f, MaxHealth);
	HealthMul *= NewLife / BossBaseLife; // garde ce qui vient du nombre de joueurs et de la tour
	BossBaseLife = NewLife;
	MaxHealth = FMath::Max(1.f, FMath::RoundToFloat(Def(Kind).Health * HealthMul));
	Health = FMath::Max(1.f, MaxHealth * Left);
	Armor = BossArmorOf(Kind);
	if (Kind != EArcMonsterKind::Peintre) DamageMul = BossPower(); // ses coups à lui sont réglés à part
}

void AArcMonster::BeginPlay()
{
	const FArcMonsterDef& D = Own();
	const float Half = D.HalfHeight * GetBodySize();
	GetCapsuleComponent()->SetCapsuleSize(D.Radius * GetBodySize(), Half);
	Visual->SetRelativeLocation(FVector(0, 0, -Half));
	BaseSpeed = D.Speed * Pack.T.Speed; // jamais deux tout à fait à la même allure
	bHovering = D.bHover;
	if (HasAuthority())
	{
		MaxHealth = FMath::RoundToFloat(D.Health * HealthMul);
		Health = MaxHealth;
		bMetal = D.bMetal;
		bFireCreature = D.bFire;
		bBones = D.bBones;
		bAquatic = D.bAquatic;
		Armor = D.bMetal ? 0.3f : 0.f;
		if (bBoss)
		{
			Armor = BossArmorOf(Kind);
			BossBaseLife = BossLifeOf(Kind);
			BossVersion = ArcBalance::BossVersion;
		}
		AttackCd = FMath::FRandRange(0.5f, 1.5f);
		SpecialCd = FMath::FRandRange(3.f, 6.f);
	}
	if (bHovering) GetCharacterMovement()->SetMovementMode(MOVE_Flying);
	// la pieuvre et ses tentacules sortent du fond du bassin : le sol ne les repousse pas
	if (D.Speed <= 0.f) GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Ignore);
	Super::BeginPlay();
	BuildBody();
}

void AArcMonster::BuildBody()
{
	if (GetNetMode() == NM_DedicatedServer) return;
	const FArcMonsterDef& D = Def(Kind);
	const FLinearColor C = D.Color;
	const FLinearColor Dark = C * 0.45f;
	const FLinearColor Eye(1.f, 0.2f, 0.1f);
	const TCHAR* Names[] = { TEXT("gobelin"), TEXT("squelette"), TEXT("armure"), TEXT("follet"), TEXT("mutant"), TEXT("anguille"), TEXT("ogre"), TEXT("tentacule") };
	if (int32(Kind) < UE_ARRAY_COUNT(Names) && BuildModel(Names[int32(Kind)]))
	{
		RegisterTint(Model->WeaponMID, FLinearColor::White, 0.f);
		return;
	}
	switch (Kind)
	{
	case EArcMonsterKind::Gobelin:
		Part(TEXT("Cylinder"), FVector(0, 0, 30), FVector(0.35f, 0.35f, 0.55f), FRotator::ZeroRotator, Dark);
		Part(TEXT("Sphere"), FVector(0, 0, 75), FVector(0.65f, 0.6f, 0.55f), FRotator::ZeroRotator, C);
		Part(TEXT("Sphere"), FVector(8, 0, 112), FVector(0.45f), FRotator::ZeroRotator, C);
		Part(TEXT("Cone"), FVector(0, -28, 120), FVector(0.12f, 0.12f, 0.35f), FRotator(0, 0, 70), C);
		Part(TEXT("Cone"), FVector(0, 28, 120), FVector(0.12f, 0.12f, 0.35f), FRotator(0, 0, -70), C);
		Part(TEXT("Sphere"), FVector(28, -9, 118), FVector(0.07f), FRotator::ZeroRotator, Eye, 8.f);
		Part(TEXT("Sphere"), FVector(28, 9, 118), FVector(0.07f), FRotator::ZeroRotator, Eye, 8.f);
		Part(TEXT("Cube"), FVector(30, 30, 70), FVector(0.6f, 0.06f, 0.1f), FRotator(0, 0, 0), FLinearColor(0.5f, 0.5f, 0.5f));
		break;
	case EArcMonsterKind::Squelette:
		Part(TEXT("Cylinder"), FVector(0, -10, 40), FVector(0.08f, 0.08f, 0.8f), FRotator::ZeroRotator, C);
		Part(TEXT("Cylinder"), FVector(0, 10, 40), FVector(0.08f, 0.08f, 0.8f), FRotator::ZeroRotator, C);
		Part(TEXT("Cube"), FVector(0, 0, 115), FVector(0.25f, 0.45f, 0.6f), FRotator::ZeroRotator, C * 0.8f);
		Part(TEXT("Sphere"), FVector(0, 0, 165), FVector(0.33f), FRotator::ZeroRotator, C);
		Part(TEXT("Sphere"), FVector(14, -7, 168), FVector(0.06f), FRotator::ZeroRotator, FLinearColor(0.3f, 0.8f, 1.f), 10.f);
		Part(TEXT("Sphere"), FVector(14, 7, 168), FVector(0.06f), FRotator::ZeroRotator, FLinearColor(0.3f, 0.8f, 1.f), 10.f);
		Part(TEXT("Cylinder"), FVector(25, 30, 110), FVector(0.04f, 0.04f, 1.4f), FRotator::ZeroRotator, FLinearColor(0.35f, 0.25f, 0.15f));
		break;
	case EArcMonsterKind::Armure:
		Part(TEXT("Cylinder"), FVector(0, -15, 45), FVector(0.3f, 0.3f, 0.9f), FRotator::ZeroRotator, C * 0.7f);
		Part(TEXT("Cylinder"), FVector(0, 15, 45), FVector(0.3f, 0.3f, 0.9f), FRotator::ZeroRotator, C * 0.7f);
		Part(TEXT("Cube"), FVector(0, 0, 130), FVector(0.55f, 0.85f, 0.8f), FRotator::ZeroRotator, C);
		Part(TEXT("Cube"), FVector(0, 0, 190), FVector(0.4f, 0.4f, 0.4f), FRotator::ZeroRotator, C * 1.1f);
		Part(TEXT("Cube"), FVector(21, 0, 192), FVector(0.02f, 0.3f, 0.05f), FRotator::ZeroRotator, FLinearColor(0.2f, 0.9f, 1.f), 10.f);
		Part(TEXT("Cube"), FVector(40, 50, 110), FVector(1.4f, 0.1f, 0.2f), FRotator(20, 0, 0), C * 1.2f);
		break;
	case EArcMonsterKind::Follet:
		Part(TEXT("Sphere"), FVector(0, 0, 40), FVector(0.7f), FRotator::ZeroRotator, FLinearColor(1.f, 0.55f, 0.1f), 15.f);
		Part(TEXT("Sphere"), FVector(0, 0, 40), FVector(1.f), FRotator::ZeroRotator, FLinearColor(1.f, 0.25f, 0.02f), 6.f);
		Part(TEXT("Cone"), FVector(0, 0, 90), FVector(0.5f, 0.5f, 0.8f), FRotator::ZeroRotator, FLinearColor(1.f, 0.8f, 0.3f), 15.f);
		break;
	case EArcMonsterKind::Mutant:
		Part(TEXT("Sphere"), FVector(0, 0, 60), FVector(1.0f, 0.95f, 1.1f), FRotator::ZeroRotator, C);
		Part(TEXT("Sphere"), FVector(25, 20, 110), FVector(0.4f), FRotator::ZeroRotator, FLinearColor(0.5f, 0.9f, 0.2f), 3.f);  // pustules
		Part(TEXT("Sphere"), FVector(-15, -30, 95), FVector(0.3f), FRotator::ZeroRotator, FLinearColor(0.5f, 0.9f, 0.2f), 3.f);
		Part(TEXT("Sphere"), FVector(10, 0, 130), FVector(0.45f), FRotator::ZeroRotator, C * 0.8f);
		Part(TEXT("Sphere"), FVector(30, -8, 138), FVector(0.08f), FRotator::ZeroRotator, FLinearColor(0.8f, 1.f, 0.2f), 10.f);
		Part(TEXT("Sphere"), FVector(30, 8, 138), FVector(0.08f), FRotator::ZeroRotator, FLinearColor(0.8f, 1.f, 0.2f), 10.f);
		Part(TEXT("Cylinder"), FVector(0, -45, 60), FVector(0.15f, 0.15f, 0.9f), FRotator(0, 0, 25), Dark);
		Part(TEXT("Cylinder"), FVector(0, 45, 60), FVector(0.15f, 0.15f, 0.9f), FRotator(0, 0, -25), Dark);
		break;
	case EArcMonsterKind::Anguille:
		Part(TEXT("Cylinder"), FVector(0, 0, 80), FVector(0.45f, 0.45f, 1.5f), FRotator(10, 0, 0), C);
		Part(TEXT("Sphere"), FVector(20, 0, 160), FVector(0.5f, 0.4f, 0.4f), FRotator::ZeroRotator, C);
		Part(TEXT("Cube"), FVector(-5, 0, 110), FVector(0.05f, 0.05f, 1.2f), FRotator::ZeroRotator, FLinearColor(1.f, 0.95f, 0.4f), 6.f); // crête électrique
		Part(TEXT("Sphere"), FVector(42, -10, 165), FVector(0.07f), FRotator::ZeroRotator, FLinearColor(1.f, 1.f, 0.5f), 12.f);
		Part(TEXT("Sphere"), FVector(42, 10, 165), FVector(0.07f), FRotator::ZeroRotator, FLinearColor(1.f, 1.f, 0.5f), 12.f);
		break;
	case EArcMonsterKind::Ogre:
		Part(TEXT("Cylinder"), FVector(0, -30, 60), FVector(0.6f, 0.6f, 1.2f), FRotator::ZeroRotator, Dark);
		Part(TEXT("Cylinder"), FVector(0, 30, 60), FVector(0.6f, 0.6f, 1.2f), FRotator::ZeroRotator, Dark);
		Part(TEXT("Sphere"), FVector(0, 0, 190), FVector(1.9f, 1.8f, 1.7f), FRotator::ZeroRotator, C);
		Part(TEXT("Sphere"), FVector(35, 0, 285), FVector(0.7f), FRotator::ZeroRotator, C * 0.9f);
		Part(TEXT("Sphere"), FVector(68, -14, 292), FVector(0.1f), FRotator::ZeroRotator, Eye, 8.f);
		Part(TEXT("Sphere"), FVector(68, 14, 292), FVector(0.1f), FRotator::ZeroRotator, Eye, 8.f);
		Part(TEXT("Cylinder"), FVector(60, 90, 170), FVector(0.4f, 0.4f, 1.8f), FRotator(-40, 0, 0), FLinearColor(0.3f, 0.2f, 0.1f)); // massue
		break;
	case EArcMonsterKind::Tentacule:
		for (int32 i = 0; i < 6; ++i)
		{
			const float K = 1.f - i * 0.13f;
			Part(TEXT("Cylinder"), FVector(i * 6.f, 0, 40 + i * 65.f), FVector(0.9f * K, 0.9f * K, 0.7f), FRotator(i * 4.f, 0, 0), i % 2 ? C : C * 0.8f);
			Part(TEXT("Sphere"), FVector(i * 6.f + 35.f * K, 0, 40 + i * 65.f), FVector(0.18f * K), FRotator::ZeroRotator, FLinearColor(0.9f, 0.6f, 0.8f), 1.f); // ventouses
		}
		Part(TEXT("Cone"), FVector(40, 0, 440), FVector(0.4f, 0.4f, 0.7f), FRotator(15, 0, 0), C);
		break;
	default:
		break;
	}
}

AArcCharacterBase* AArcMonster::FindTarget(float MaxDist) const
{
	AArcCharacterBase* Best = nullptr;
	float BestD = MaxDist;
	for (TActorIterator<AArcCharacterBase> It(GetWorld()); It; ++It)
	{
		AArcCharacterBase* C = *It;
		if (C->IsDead() || C->IsOverboard() || !IsEnemyOf(C) || C->GetTeam() != EArcTeam::Heroes) continue;
		const float D = FVector::Dist(C->GetActorLocation(), GetActorLocation());
		if (D < BestD) { BestD = D; Best = C; }
	}
	return Best;
}

float AArcMonster::HoverZ() const
{
	const FVector L = GetActorLocation();
	const FVector Ahead = L + GetLastMovementInputVector().GetSafeNormal2D() * (GetSimpleCollisionRadius() + 90.f);
	const FCollisionQueryParams Q(SCENE_QUERY_STAT(ArcHover), false, this);
	const FCollisionObjectQueryParams O(ECC_WorldStatic);
	float Best = -MAX_flt;
	auto Look = [&](const FVector& P, float Up)
	{
		FHitResult Hit;
		// départ dans la pierre = mur trop haut pour passer par-dessus : on l'ignore
		if (!GetWorld()->LineTraceSingleByObjectType(Hit, P + FVector(0, 0, Up), P - FVector(0, 0, 4000.f), O, Q) || Hit.bStartPenetrating) return;
		float Z = Hit.ImpactPoint.Z + 85.f;
		if (const AArcWater* Wt = AArcWater::FindAt(GetWorld(), P))
		{
			if (Wt->SurfaceZ > Hit.ImpactPoint.Z) Z = Wt->SurfaceZ + 180.f;
		}
		Best = FMath::Max(Best, Z);
	};
	Look(L, 0.f);
	Look(Ahead, 220.f);
	return Best > -MAX_flt ? Best : L.Z;
}

void AArcMonster::Face(const FVector& P, float Dt, float Rate)
{
	FVector D = P - GetActorLocation();
	D.Z = 0;
	if (D.SizeSquared() < 1.f) return;
	const FRotator Want(0, D.Rotation().Yaw, 0);
	SetActorRotation(FMath::RInterpTo(GetActorRotation(), Want, Dt, Rate));
}

void AArcMonster::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (HasAuthority() && !CanAct()) DropWarning(); // étourdi, gelé, déséquilibré ou mort : tous les gestes sont perdus
	if (IsDead()) return;
	if (HasAuthority() && bBoss && BossVersion != ArcBalance::BossVersion) RetuneBoss();
	Life += DeltaSeconds;

	// Animation locale : rebond de marche, flottement.
	BobPhase += DeltaSeconds * (GetVelocity().Size2D() > 30.f ? 12.f : 2.f);
	const FArcMonsterDef& D = Def(Kind);
	if (Model)
	{
		const bool bWinding = WindupLeft > 0.f;
		StrikeAge += DeltaSeconds;
		if (bWasWinding && !bWinding && CanAct()) StrikeAge = 0.f;
		bWasWinding = bWinding;
		const float Back = bWinding ? FMath::SmoothStep(0.f, 0.6f, 1.f - WindupLeft / FMath::Max(0.1f, WindupTotal)) : 0.f;
		AnimateModel(DeltaSeconds, Back, 1.f - FMath::SmoothStep(0.16f, 0.4f, StrikeAge), FlyAmount());
		// Le modèle marche et arme ses coups lui-même : la racine ne fait plus que flotter ou sortir de l'eau.
		const float Rise = Kind == EArcMonsterKind::Tentacule ? -400.f * (1.f - FMath::Clamp(Life / 0.5f, 0.f, 1.f)) : 0.f;
		const float Float = bHovering && Kind != EArcMonsterKind::Tentacule ? FMath::Sin(BobPhase * 0.8f) * 15.f * (Kind == EArcMonsterKind::Dragon ? FlyAmount() : 1.f) : 0.f;
		if (Visual) Visual->SetRelativeLocation(FVector(0, 0, -D.HalfHeight * GetBodySize() + Rise + Float));
	}
	else if (Visual && Kind != EArcMonsterKind::Tentacule)
	{
		const float Bob = bHovering ? FMath::Sin(BobPhase * 0.8f) * 15.f : FMath::Abs(FMath::Sin(BobPhase)) * 6.f;
		const float Lunge = WindupLeft > 0.f ? -15.f : 0.f;
		Visual->SetRelativeLocation(FVector(0, 0, -D.HalfHeight + Bob));
		Visual->SetRelativeRotation(FRotator(Lunge, 0, 0));
	}
	else if (Visual && Kind == EArcMonsterKind::Tentacule)
	{
		const float Rise = FMath::Clamp(Life / 0.5f, 0.f, 1.f);
		Visual->SetRelativeLocation(FVector(0, 0, -D.HalfHeight - 400.f * (1.f - Rise)));
		Visual->SetRelativeRotation(FRotator(12.f * FMath::Sin(Life * 2.3f) + (WindupLeft > 0 ? -25.f : 0.f), 0, 10.f * FMath::Cos(Life * 1.7f)));
	}

	if (HasAuthority() && !AArcCine::HoldsFoes(GetWorld())) // une cinématique : il attend, comme tout le monde
	{
		ThinkAI(DeltaSeconds);
	}
}

void AArcMonster::ThinkAI(float Dt)
{
	const FArcMonsterDef& D = Own();
	AttackCd -= Dt;
	SpecialCd -= Dt;

	if (Kind == EArcMonsterKind::Tentacule && Life > 14.f)
	{
		// se retire sous l'eau (ce n'est pas une victoire : la Matriarche n'est pas blessée)
		if (AArcGameState* GS = ArcRules::GS(this)) GS->MulticastSplash(GetActorLocation(), 220.f);
		Destroy();
		return;
	}

	// Les petits volants restent près du sol : sans cela, ils gardaient leur hauteur d'apparition, hors d'atteinte des épées.
	if (bHovering && D.Speed > 0.f && GetCharacterMovement()->MovementMode == MOVE_Flying)
	{
		GetCharacterMovement()->Velocity.Z = FMath::Clamp((HoverZ() - GetActorLocation().Z) * 4.f, -400.f, 350.f);
	}

	if (!CanAct())
	{
		if (WindupLeft > 0.f) OnStaggered(); // étourdi ou gelé : son geste est perdu
		return;
	}

	// Éteint : une créature de feu mouillée ne peut plus lancer de feu tant qu'elle n'a pas séché.
	if (bFireCreature && HasStatus(EArcStatus::Wet))
	{
		WindupLeft = 0.f;
		AttackCd = FMath::Max(AttackCd, 0.5f);
	}

	// Pouvoirs des mutants : ils transforment l'eau.
	if (SpecialCd <= 0.f && IsInWater())
	{
		AArcGameState* GS = ArcRules::GS(this);
		if (Kind == EArcMonsterKind::Anguille && GetCurrentWater())
		{
			if (GS) GS->MulticastBurst(GetActorLocation(), 220.f, Arc::ElementColor(EArcElement::Lightning));
			if (AArcElements* El = AArcElements::Get(GetWorld())) El->Shock(GetActorLocation(), 60.f, 14.f * DamageMul, this);
			SpecialCd = 5.f;
			Anim->ServerPlay(EArcMonsterAct::Pouvoir, 0.f);
		}
	}

	// ancrée, une tentacule choisit seule sa cible ; les autres la reçoivent de la horde (UArcPack)
	if (D.Speed <= 0.f && (!Target.IsValid() || Target->IsDead() || FMath::FRand() < Dt * 0.5f)) Target = FindTarget();

	if (StartleLeft > 0.f)
	{
		StartleLeft -= Dt;
		if (Target.IsValid()) Face(Target->GetActorLocation(), Dt, 14.f);
		return;
	}

	AArcCharacterBase* T = Target.Get();
	if (!T || T->IsDead())
	{
		// personne en vue : il flâne, ou reste tranquille dans son coin
		WindupLeft = 0.f;
		if (D.Speed <= 0.f) return;
		Walk(Dt);
		if (GetVelocity().Size2D() > 20.f) Face(GetActorLocation() + GetVelocity(), Dt, 4.f);
		return;
	}

	const FVector ToT = T->GetActorLocation() - GetActorLocation();
	const float Dist = ToT.Size2D();

	if (WindupLeft > 0.f)
	{
		WindupLeft -= Dt;
		if (!D.AoE) Face(T->GetActorLocation(), Dt, 3.f);
		if (WindupLeft <= 0.f)
		{
			if (IsDrunk() && ArcSoul::Misses(FMath::FRand(), DrunkClumsy()))
			{
				// soûl : le geste part, mais dans le vide, et l'élan l'emporte
				FloatText(TEXT("Raté !"), Arc::StatusColor(EArcStatus::Drunk));
				LaunchCharacter(GetActorForwardVector().RotateAngleAxis(FMath::RandBool() ? 35.f : -35.f, FVector::UpVector) * 320.f, true, false);
				AddStatus(EArcStatus::Staggered, ArcSoul::Stumble);
			}
			else PerformAttack();
			AttackCd = D.Cooldown * (bBoss ? 1.f : Pack.T.Cooldown);
			ArcPack::Struck(Pack);
		}
		return;
	}

	Face(T->GetActorLocation(), Dt);

	if (D.Speed > 0.f) Walk(Dt);

	// un tireur qui a un mur devant lui garde sa flèche : il cherche d'abord un angle
	if (D.bRanged && AttackCd <= 0.f)
	{
		const FVector Tl = T->GetActorLocation();
		if (!ArcPack::Clear(AArcArena::Plan(), Pack.Pos, AArcArena::Foot(Tl))) AttackCd = 0.2f;
	}

	if (AttackCd <= 0.f && Dist <= D.Range + T->GetSimpleCollisionRadius())
	{
		WindupLeft = WindupTotal = D.Windup;
		Anim->ServerPlay(EArcMonsterAct::Attaque, D.Windup);
		LockedTarget = T->GetActorLocation();
		AArcGameState* GS = ArcRules::GS(this);
		if (GS)
		{
			if (D.AoE > 0.f)
			{
				LockedTarget = GetActorLocation() + ToT.GetSafeNormal2D() * FMath::Min(Dist, D.Range * 0.7f);
				Announced(ArcRules::GroundPoint(GetWorld(), LockedTarget), D.Windup);
				GS->MulticastTelegraph(WarnAt, D.AoE, D.Windup);
			}
			else if (Kind == EArcMonsterKind::Tentacule)
			{
				const FVector A = GetActorLocation();
				const FVector B = A + ToT.GetSafeNormal2D() * D.Range;
				LockedTarget = B;
				Announced(ArcRules::GroundPoint(GetWorld(), A), D.Windup);
				GS->MulticastTelegraphLine(WarnAt, ArcRules::GroundPoint(GetWorld(), B), 220.f, D.Windup);
			}
			else if (!D.bRanged && D.Damage >= 15.f) // les petits coups se voient au geste : dix cercles à la fois ne disent plus rien
			{
				Announced(ArcRules::GroundPoint(GetWorld(), GetActorLocation() + ToT.GetSafeNormal2D() * D.Range * 0.55f), D.Windup);
				GS->MulticastTelegraph(WarnAt, D.Range * 0.5f, D.Windup);
			}
		}
	}
}

bool AArcMonster::FillPack()
{
	const FArcMonsterDef& D = Own();
	if (D.Speed <= 0.f || Kind == EArcMonsterKind::Dragon) return false;
	const FVector L = GetActorLocation();
	Pack.Pos = AArcArena::Foot(L);
	Pack.Yaw = FMath::DegreesToRadians(float(GetActorRotation().Yaw));
	Pack.R = D.Radius;
	Pack.Keep = D.bRanged ? D.Range * 0.7f : D.Range * 0.85f;
	Pack.bRanged = D.bRanged;
	Pack.bBusy = WindupLeft > 0.f || !CanAct();
	Pack.bLeader = bBoss;
	Pack.bHurt = GetHealthPct() < 0.999f;
	return true;
}

void AArcMonster::ReadPack(AArcCharacterBase* Hero)
{
	Target = Hero;
	if (!Pack.bSpotted) return;
	// « ! » : il vient de voir un héros, et laisse le temps de réagir
	Pack.bSpotted = false;
	bLurking = false;
	StartleLeft = 0.45f;
	AttackCd = FMath::Max(AttackCd, 0.8f);
	FloatText(TEXT("!"), FLinearColor(1.f, 0.85f, 0.25f), true);
	if (AArcGameState* GS = ArcRules::GS(this)) GS->MulticastCue(TEXT("alerte"), GetActorLocation());
}

void AArcMonster::Walk(float Dt)
{
	const FArcMonsterDef& D = Own();
	const FVector Here = GetActorLocation();
	Pack.Pos = AArcArena::Foot(Here);
	const ArcMap::FPt Dir = ArcPack::Move(Pack, AArcArena::Plan(), AArcArena::Nav(), Dt);

	// Filet de sécurité : hors de la map, ou sur place depuis 6 s loin de sa place, il revient au point libre voisin.
	const FVector Goal(Pack.Goal.X, Pack.Goal.Y, Here.Z);
	StuckTime += Dt;
	if (!Target.IsValid() || FVector::Dist2D(Goal, Here) < 120.f || FVector::Dist2D(StuckFrom, Here) > 50.f) { StuckFrom = Here; StuckTime = 0.f; }
	if (StuckTime > 6.f || !AArcArena::IsInside(Here))
	{
		StuckTime = 0.f;
		const FVector Aim = Target.IsValid() ? AArcArena::Steer(Here, Target->GetActorLocation(), D.Radius) : Here;
		const FVector Out = AArcArena::Safe(FMath::Lerp(Here, Aim, 0.3f), D.Radius + 15.f);
		SetActorLocation(FVector(Out.X, Out.Y, FMath::Max(Here.Z, AArcArena::FloorHeight(Out) + D.HalfHeight + 5.f)), false, nullptr, ETeleportType::TeleportPhysics);
		return;
	}
	FVector Way(Dir.X, Dir.Y, 0.f); // la hauteur des volants est réglée dans ThinkAI
	if (IsDrunk()) Way = Way.RotateAngleAxis(ArcSoul::VeerAt(Arc::Now(this), float(GetUniqueID() % 97), DrunkClumsy()), FVector::UpVector);
	if (!Way.IsNearlyZero()) AddMovementInput(Way.GetSafeNormal(), float(Way.Size()));
}

void AArcMonster::PerformAttack()
{
	const FArcMonsterDef& D = Own();
	UWorld* W = GetWorld();
	AArcGameState* GS = ArcRules::GS(this);
	AArcCharacterBase* T = Target.Get();

	if (D.bRanged)
	{
		if (!T) return;
		FArcAbility A;
		A.Id = TEXT("monstre");
		A.Damage = D.Damage;
		A.Speed = D.ProjSpeed;
		A.Size = D.ProjSize;
		A.Element = D.Element;
		A.Life = 3.f;
		A.bArrow = Kind == EArcMonsterKind::Squelette;
		A.Color = D.Element != EArcElement::None ? Arc::ElementColor(D.Element) : FLinearColor(0.8f, 0.75f, 0.6f);
		if (Kind == EArcMonsterKind::Mutant)
		{
			A.bLeaveZone = !bNoPuddle; A.LeaveKind = EArcZoneKind::Toxic; A.LeaveRadius = 200; A.LeaveDuration = 6;
		}
		const FVector From = GetActorLocation() + GetActorForwardVector() * (D.Radius + 30.f) + FVector(0, 0, 20);
		FVector Dir = (T->GetActorLocation() + T->GetVelocity() * 0.25f) - From;
		Dir.Z = 0;
		AArcProjectile::Launch(W, A, From, Dir.GetSafeNormal(), this, 1.f);
		return;
	}

	if (Kind == EArcMonsterKind::Tentacule)
	{
		// coup de fouet en ligne : mouille et repousse
		const FVector A = GetActorLocation();
		const FVector Dir = (LockedTarget - A).GetSafeNormal2D();
		for (AArcCharacterBase* C : ArcRules::CharactersIn(W, A + Dir * D.Range * 0.5f, D.Range * 0.55f, 300.f))
		{
			if (!IsEnemyOf(C)) continue;
			const FVector To = C->GetActorLocation() - A;
			const float Along = FVector::DotProduct(To, Dir);
			const float Side = FMath::Abs(FVector::CrossProduct(Dir, To.GetSafeNormal2D()).Z) * To.Size2D();
			if (Along < 0.f || Along > D.Range || Side > 140.f) continue;
			FArcHit H;
			H.Damage = D.Damage;
			H.Element = EArcElement::Water;
			H.Push = 900.f;
			H.From = A;
			C->ReceiveHit(H, this);
		}
		if (GS)
		{
			for (int32 i = 1; i <= 4; ++i) GS->MulticastSplash(ArcRules::GroundPoint(W, A + Dir * D.Range * (i / 4.f)), 160.f);
		}
		for (int32 i = 1; i <= 4; ++i) ArcRules::DouseFires(W, ArcRules::GroundPoint(W, A + Dir * D.Range * (i / 4.f)), 120.f);
		return;
	}

	if (D.AoE > 0.f)
	{
		const FVector P = ArcRules::GroundPoint(W, LockedTarget);
		for (AArcCharacterBase* C : ArcRules::CharactersIn(W, P, D.AoE, 250.f))
		{
			if (!IsEnemyOf(C)) continue;
			FArcHit H;
			H.Damage = D.Damage;
			H.Stun = 0.6f;
			H.Push = 700.f;
			H.From = P;
			H.bHeavy = true;
			C->ReceiveHit(H, this);
		}
		if (GS)
		{
			GS->MulticastRing(P, D.AoE, ArcLisible::Danger);
			GS->MulticastBurst(P, D.AoE * 0.5f, ArcLisible::Danger);
		}
		ArcRules::ElementAt(W, P, D.AoE, EArcElement::None, this, D.Damage);
		return;
	}

	// mêlée : arc devant soi
	const FVector Fwd = GetActorForwardVector();
	for (AArcCharacterBase* C : ArcRules::CharactersIn(W, GetActorLocation(), D.Range + 40.f, 200.f))
	{
		if (!IsEnemyOf(C)) continue;
		const FVector To = (C->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
		if (FVector::DotProduct(To, Fwd) < 0.2f) continue;
		FArcHit H;
		H.Damage = D.Damage;
		H.Element = D.Element;
		H.bHeavy = Kind == EArcMonsterKind::Armure;
		H.From = GetActorLocation();
		H.Push = Kind == EArcMonsterKind::Armure ? 500.f : 0.f;
		C->ReceiveHit(H, this);
	}
	if (GS) GS->MulticastBurst(GetActorLocation() + Fwd * D.Range * 0.6f, 60.f, ArcLisible::Danger);
}

void AArcMonster::OnStaggered()
{
	if (bBoss) return; // chaque boss abandonne lui-même son geste, dans ThinkAI
	WindupLeft = 0.f;
	AttackCd = FMath::Max(AttackCd, 0.3f);
}

void AArcMonster::Announced(const FVector& At, float Seconds)
{
	WarnAt = At;
	WarnUntil = GetWorld()->GetTimeSeconds() + Seconds;
}

void AArcMonster::DropWarning()
{
	if (GetWorld()->GetTimeSeconds() >= WarnUntil) return;
	WarnUntil = 0.0;
	if (AArcGameState* GS = ArcRules::GS(this)) GS->MulticastEraseTelegraph(WarnAt);
}

void AArcMonster::OnDied(AArcCharacterBase* Killer)
{
	SetLifeSpan(2.5f);
	if (AArcGameState* GS = ArcRules::GS(this))
	{
		GS->MulticastBurst(GetActorLocation(), 90.f + Def(Kind).Radius, Def(Kind).Color);
		if (const TCHAR* Cue = ArcVoix::DeathCue(IsDancer() ? EArcMonsterKind::Squelette : Kind)) GS->MulticastCue(Cue, GetActorLocation());
	}
}
