// Champion : un ennemi connu, plus grand, d'une autre couleur, avec l'épée et la cape volées à un héros tombé avant vous.
// Il encaisse bien plus, garde les attaques de son espèce, et en a une de plus, toujours annoncée au sol.
// Nombre, force et réglages : ArcChampionCore.h.
#pragma once

#include "CoreMinimal.h"
#include "ArcMonster.h"
#include "ArcChampion.generated.h"

UCLASS()
class ARCANES_API AArcChampion : public AArcMonster
{
	GENERATED_BODY()

public:
	/** Serveur : nombre de champions de cette manche, au hasard. */
	static int32 RollCount(int32 Round);
	/** Cet ennemi de la manche peut-il être un champion ? */
	static bool CanBe(EArcMonsterKind K, int32 Round);
	/** Serveur : fait apparaître un champion et l'annonce aux joueurs. */
	static AArcMonster* Spawn(UWorld* W, EArcMonsterKind K, const FVector& At, float HealthMul = 1.f, float DamageMul = 1.f);

	virtual void BeginPlay() override;
	virtual FString GetDisplayName() const override;
	virtual int32 GetXP() const override;
	/** Un champion laisse un objet une fois sur trois. */
	virtual float GetItemChance() const override { return 0.35f; }
	virtual float GetVisualHeight() const override;
	virtual FVector GetBarPoint(const FVector& ScreenUp) const override;
	virtual bool FillPack() override;

protected:
	virtual void BuildBody() override;
	virtual void ThinkAI(float Dt) override;
	virtual void OnDied(AArcCharacterBase* Killer) override;

private:
	float BodyRadius() const;
	void StartSpecial(AArcCharacterBase* Prey);
	void LandSpecial();
	/** Gobelin et ogre : autour de lui. */
	void Whirl(float Radius, float Stun);
	/** Squelette : cinq flèches en éventail. */
	void Volley();
	/** Armure : une grande entaille droit devant. */
	void Cleave();
	void Strike(AArcCharacterBase* Victim, float Push, float Stun);

	bool bSpecial = false;
	FVector Aim = FVector::ForwardVector;
};
