// La piñata du musicien : les monstres se jettent dessus et oublient les héros. Elle éclate en bonbons quand elle est
// cassée ou que son temps est écoulé : les ennemis autour sont blessés, les alliés soignés.
#pragma once

#include "CoreMinimal.h"
#include "ArcAbilities.h"
#include "ArcCharacterBase.h"
#include "ArcPinata.generated.h"

class UStaticMeshComponent;
class AArcHero;

UCLASS()
class ARCANES_API AArcPinata : public AArcCharacterBase
{
	GENERATED_BODY()

public:
	AArcPinata();

	/** Serveur : pose les piñatas décrites par ce sort. */
	static void Hang(AArcHero& H, const FArcAbility& A, const FVector& At);
	/** Bonbons de pâte projetés tout autour (local). */
	static void Candies(UWorld* W, const FVector& At, float Radius, bool bFire);

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual float GetVisualHeight() const override { return 210.f; }
	virtual FString GetDisplayName() const override { return TEXT("Piñata"); }
	/** Ni visée, ni soins : ce n'est qu'une piñata. */
	virtual bool IsWorthTargeting() const override { return false; }

	/** Distance (cm) à laquelle les monstres la préfèrent aux héros. */
	static constexpr float LureRange = 1000.f;

protected:
	virtual void OnDied(AArcCharacterBase* Killer) override;

private:
	UFUNCTION(NetMulticast, Reliable)
	void MulticastBurst(float Radius, bool bFire);

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Body;

	FArcAbility Ability; // serveur
	TWeakObjectPtr<AArcHero> Musician;
	float Left = 5.f;
	float Age = 0.f;
};
