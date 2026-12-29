// Monstres : une table de types (ArcMonster.cpp) + leurs coups (alerte au sol puis frappe).
// Qui va où, qui a vu qui : ArcPackCore, que UArcPack fait tourner pour toute la horde.
// Les mutants des égouts agissent sur l'eau : l'anguillard y lâche un courant. Le mutant crache une boue toxique, qui ne prend qu'au sec.
#pragma once

#include "CoreMinimal.h"
#include "ArcCharacterBase.h"
#include "ArcPackCore.h"
#include "ArcMonster.generated.h"

UENUM()
enum class EArcMonsterKind : uint8
{
	Gobelin,
	Squelette,
	Armure,
	Follet,
	Mutant,     // mutant toxique : crache du poison
	Anguille,   // anguillard : lâche un courant dans l'eau où il nage
	Ogre,
	Tentacule,  // membre de la Matriarche
	Pieuvre,    // boss
	Dragon,     // boss
	Micacael,   // boss
	Cavalier,   // peintures du peintre (ArcPeintures.h)
	Cri,
	Copie,
	Peintre,    // boss
	Forgeron,   // boss
	BanditRevolver, // bandits du train (ArcBandits.h)
	BanditFusil,
	BanditDynamite
};

struct FArcMonsterDef
{
	FString Name;
	float Health = 60.f;
	float Speed = 450.f;
	float Damage = 10.f;
	float Cooldown = 1.2f;
	float Range = 170.f;
	float Windup = 0.45f;
	float AoE = 0.f;          // > 0 : frappe une zone au sol
	float Radius = 34.f;
	float HalfHeight = 80.f;
	int32 XP = 10;
	bool bRanged = false;
	float ProjSpeed = 1400.f;
	float ProjSize = 20.f;
	EArcElement Element = EArcElement::None;
	bool bMetal = false;
	bool bFire = false;
	bool bBones = false;
	bool bAquatic = false;
	bool bHover = false;
	FLinearColor Color = FLinearColor::White;
};

UCLASS()
class ARCANES_API AArcMonster : public AArcCharacterBase
{
	GENERATED_BODY()

public:
	AArcMonster();

	static const FArcMonsterDef& Def(EArcMonsterKind K);
	/** Change la vie, la vitesse et les dégâts d'une espèce : ArcReglages y met les choix de Benjamin. Vaut pour ceux qui apparaissent ensuite. */
	static void Regler(EArcMonsterKind K, float Health, float Speed, float Damage);
	static bool ParseKind(const FString& S, EArcMonsterKind& Out);
	/** Serveur : fait apparaître un monstre, avec bonus de manche. */
	static AArcMonster* SpawnMonster(UWorld* W, EArcMonsterKind K, const FVector& At, float HealthMul = 1.f, float DamageMul = 1.f, ArcPack::EMood Mood = ArcPack::EMood::Chasse, TSubclassOf<AArcMonster> Class = nullptr);

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual FString GetDisplayName() const override { return Def(Kind).Name; }

	UPROPERTY(Replicated)
	EArcMonsterKind Kind = EArcMonsterKind::Gobelin;

	float HealthMul = 1.f;
	/** Serveur, boss : force de ses coups d'après les réglages du moment (le peintre : celle de ses toiles). */
	float BossPower() const;
	/** Serveur : ses tirs ne laissent pas de flaque (renforts de la pieuvre). */
	bool bNoPuddle = false;
	/** Taille du corps par rapport à son espèce (serviteurs). */
	virtual float GetBodySize() const { return 1.f; }
	/** Temps avant que le coup armé ne parte, 0 si rien ne se prépare (serveur). */
	float GetWindupLeft() const { return WindupLeft; }
	/** Ses chiffres : ceux de son espèce, sauf s'il se bat autrement (bandit à mains nues). */
	virtual const FArcMonsterDef& Own() const { return Def(Kind); }
	virtual int32 GetXP() const { return Def(Kind).XP; }
	virtual float GetItemChance() const { return Kind == EArcMonsterKind::Ogre ? 0.35f : 0.02f; }

	/** Un monstre caché ne se vise pas tout seul et n'est pas sur la carte : il faut le trouver. */
	UPROPERTY(Replicated)
	bool bLurking = false;
	virtual bool IsWorthTargeting() const override { return !bLurking; }
	/** Sa mort termine le combat de boss (faux pour les toiles du peintre : il en réveille une autre). */
	virtual bool EndsFight() const { return bBoss; }
	virtual FLinearColor HitClay() const override { return Def(Kind).Color; }
	/** Serveur : reste dans son coin, trouvé ou non sur la carte. */
	bool IsHiding() const { return Pack.T.Mood == ArcPack::EMood::Cache; }
	/** Serveur : il sort de sa cachette et rejoint le combat. */
	void ComeOut() { Pack.bCalled = true; }

	/** Serveur : place dans la horde, tenue par UArcPack. */
	ArcPack::FBody Pack;
	virtual bool FillPack();
	void ReadPack(AArcCharacterBase* Hero);

protected:
	/** Serveur : reprend la vie, la force et la résistance réglées en pleine partie (menu « Régler les boss »). Sa part de vie restante ne change pas. */
	void RetuneBoss();
	int32 BossVersion = 0;
	float BossBaseLife = 1.f;
	virtual void BuildBody();
	virtual void ThinkAI(float Dt);
	virtual void PerformAttack();
	virtual float FlyAmount() const { return 0.f; }
	virtual void OnDied(AArcCharacterBase* Killer) override;
	virtual bool IsArming() const override { return WindupLeft > 0.f; }
	virtual void OnStaggered() override;
	/** Serveur : l'annonce au sol d'un coup interruptible est posée en At, le coup part dans Seconds. Arrêté avant, elle s'efface (Tick). */
	void Announced(const FVector& At, float Seconds);
	/** Serveur : ce coup ne viendra plus. */
	void DropWarning();
	AArcCharacterBase* FindTarget(float MaxDist = 6000.f) const;
	/** Hauteur de vol des petits ennemis volants : à portée d'épée au-dessus du sol, plus haut au-dessus de l'eau. */
	float HoverZ() const;
	/** Rejoint la place donnée par la horde. */
	void Walk(float Dt);
	void Face(const FVector& P, float Dt, float Rate = 8.f);

	TWeakObjectPtr<AArcCharacterBase> Target;
	float AttackCd = 1.f;
	/** Le sursaut quand il aperçoit un héros. */
	float StartleLeft = 0.f;
	/** De quoi repérer un monstre qui n'avance plus. */
	FVector StuckFrom = FVector::ZeroVector;
	float StuckTime = 0.f;

	float WindupLeft = 0.f;
	float WindupTotal = 0.f;

	/** Animations du corps ; ServerPlay annonce chaque attaque à tous les joueurs. */
	UPROPERTY()
	TObjectPtr<class UArcMonsterAnim> Anim;

	float StrikeAge = 10.f;  // temps depuis la dernière frappe (animation)
	bool bWasWinding = false;
	FVector LockedTarget = FVector::ZeroVector;
	/** Où est posée l'annonce du coup en cours, et quand il part. */
	FVector WarnAt = FVector::ZeroVector;
	double WarnUntil = 0.0;
	float SpecialCd = 4.f;
	float BobPhase = 0.f;
	float Life = 0.f;
};
