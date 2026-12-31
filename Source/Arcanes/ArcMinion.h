// Serviteur du nécromancien : le corps zombie d'un monstre, d'un héros tombé ou d'un boss dévoré, dans le camp des héros.
// Il reprend les coups de son espèce (ArcMonster), mais c'est UArcNecro qui lui donne sa cible et sa place.
#pragma once

#include "CoreMinimal.h"
#include "ArcAbilities.h"
#include "ArcMonster.h"
#include "ArcMinion.generated.h"

class AArcHero;

/** Tout ce qu'il faut pour lever un serviteur. */
struct FArcMinionSpec
{
	EArcMonsterKind Kind = EArcMonsterKind::Gobelin;
	FName Look = TEXT("zombie_gobelin");
	float Seconds = 28.f;  // avant de retomber en poussière
	float Life = 1.f;      // part de la vie de son espèce, au premier niveau du maître
	float Power = 1.f;     // part de ses dégâts
	float Size = 1.f;
	EArcTitan Titan = EArcTitan::Aucun;
	bool bGiant = false;   // le colosse de l'arbre (ArcVoie) : personne ne prend sa place
	bool bLimb = false;    // tentacule de la Matriarche : ne compte pas comme un serviteur
};

UCLASS()
class ARCANES_API AArcMinion : public AArcMonster
{
	GENERATED_BODY()

public:
	AArcMinion();
	/** Serveur : le fait sortir du sol à cet endroit. */
	static AArcMinion* Raise(AArcHero& Master, const FArcMinionSpec& Spec, const FVector& At);

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;
	virtual bool IsServant() const override { return true; }
	virtual bool IsDancer() const override { return Look == TEXT("danseuse_morte") || Look == TEXT("danseur_mort"); } // Look est répliqué
	virtual AArcHero* GetMaster() const override { return Master.Get(); }
	virtual FString GetDisplayName() const override { return TEXT("Serviteur"); }
	virtual int32 GetXP() const override { return 0; }
	virtual float GetItemChance() const override { return 0.f; }
	virtual bool FillPack() override { return false; } // jamais dans la horde
	virtual float GetBodySize() const override { return BodySize; }

	const FArcMinionSpec& GetSpec() const { return Spec; }
	float GetSecondsLeft() const { return SecondsLeft; }
	bool IsRanged() const { return Def(Kind).bRanged; }

	/** Serveur : ordre du maître, donné plusieurs fois par seconde. Sans cible, il rejoint Place. */
	void SetOrder(AArcCharacterBase* NewTarget, const FVector& NewPlace, bool bHurry);
	AArcCharacterBase* GetOrder() const { return Target.Get(); }

protected:
	virtual void BuildBody() override;
	virtual void ThinkAI(float Dt) override;
	virtual void PerformAttack() override;
	virtual void OnDied(AArcCharacterBase* Killer) override;
	virtual float OutgoingDamageMul(EArcElement El) const override;
	virtual void OnDealtHit(AArcCharacterBase* Victim, const FArcHit& Hit, float Amount, bool bKilled) override;
	virtual float ResistFrom(const AArcCharacterBase& Source) const override;
	virtual float Endure(float Amount) override;

private:
	/** Danseur face à un boss : part de sa vie qu'il peut encore perdre maintenant, et quand on l'a comptée. */
	float LossLeft = 1.f;
	double LossAt = 0.0;

	bool IsAnchored() const { return Def(Kind).Speed <= 0.f || Kind == EArcMonsterKind::Dragon; }
	float Reach() const;
	float SwingTime() const;
	void MoveTo(const FVector& To, float Dt);
	/** Frappe tous les ennemis d'un cercle. */
	void Smash(const FVector& At, float Radius, float Damage, EArcElement El, float Stun);

	/** Couleur de son maître : l'anneau au sol dit à qui il obéit. */
	UPROPERTY(Replicated)
	uint8 MasterSlot = 0;

	UPROPERTY(Replicated)
	FName Look = TEXT("zombie_gobelin");

	UPROPERTY(Replicated)
	float BodySize = 1.f;

	TWeakObjectPtr<AArcHero> Master;
	FArcMinionSpec Spec;
	FVector Place = FVector::ZeroVector;
	FVector Way = FVector::ZeroVector;
	float NextWay = 0.f;
	float RiseLeft = 0.6f;
	float SecondsLeft = 28.f;
	float Lost = 0.f; // depuis quand il n'arrive plus à rejoindre son maître
};
