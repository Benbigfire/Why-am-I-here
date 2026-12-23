// Monstres : une table de types (ArcMonster.cpp) + une IA simple (poursuite, alerte au sol, frappe).
// Les mutants des égouts agissent sur l'eau : le mutant toxique empoisonne les canaux, l'anguillard les électrifie.
#pragma once

#include "CoreMinimal.h"
#include "ArcCharacterBase.h"
#include "ArcMonster.generated.h"

UENUM()
enum class EArcMonsterKind : uint8
{
	Gobelin,
	Squelette,
	Armure,
	Follet,
	Mutant,     // mutant toxique : crache du poison, empoisonne l'eau
	Anguille,   // anguillard : électrifie l'eau où il nage
	Ogre,
	Tentacule,  // membre de la Matriarche
	Pieuvre,    // boss
	Dragon,     // boss
	Micacael    // boss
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
	static bool ParseKind(const FString& S, EArcMonsterKind& Out);
	/** Serveur : fait apparaître un monstre, avec bonus de manche. */
	static AArcMonster* SpawnMonster(UWorld* W, EArcMonsterKind K, const FVector& At, float HealthMul = 1.f, float DamageMul = 1.f);

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual FString GetDisplayName() const override { return Def(Kind).Name; }

	UPROPERTY(Replicated)
	EArcMonsterKind Kind = EArcMonsterKind::Gobelin;

	float HealthMul = 1.f;
	int32 GetXP() const { return Def(Kind).XP; }

protected:
	virtual void BuildBody();
	virtual void ThinkAI(float Dt);
	virtual void PerformAttack();
	virtual float FlyAmount() const { return 0.f; }
	virtual void OnDied(AArcCharacterBase* Killer) override;
	AArcCharacterBase* FindTarget(float MaxDist = 6000.f) const;
	/** Hauteur de vol des petits ennemis volants : à portée d'épée au-dessus du sol, plus haut au-dessus de l'eau. */
	float HoverZ() const;
	void Face(const FVector& P, float Dt, float Rate = 8.f);

	TWeakObjectPtr<AArcCharacterBase> Target;
	float AttackCd = 1.f;
	/** Chemin : prochain point à rejoindre, et de quoi repérer un monstre qui n'avance plus. */
	FVector SteerAim = FVector::ZeroVector;
	float SteerCd = 0.f;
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
	float SpecialCd = 4.f;
	float BobPhase = 0.f;
	float Life = 0.f;
};
