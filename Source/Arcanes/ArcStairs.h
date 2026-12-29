// Escalier vers l'étage suivant : la porte en haut du grand escalier, ouverte quand le boss de l'étage tombe.
// Tout le groupe vivant doit se tenir dessus quelques secondes pour descendre.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ArcStairs.generated.h"

class UPointLightComponent;
class UStaticMeshComponent;

UCLASS()
class ARCANES_API AArcStairs : public AActor
{
	GENERATED_BODY()

public:
	AArcStairs();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

private:
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Pebbles; // elles font le tour du palier

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Sparks; // elles montent : c'est par là

	UPROPERTY()
	TObjectPtr<UPointLightComponent> Light = nullptr;

	float Age = 0.f;
};
