// Ce qui rend l'étage vivant sans jamais compter pour le jeu : les cages qui se balancent au plafond et les mouches autour
// des étrons. Local à chaque joueur, posé par l'arène d'après ArcMapCore (Hangs, Flies). Seule la salle montrée bouge.
#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "ArcVivant.generated.h"

class UInstancedStaticMeshComponent;
class UStaticMeshComponent;

UCLASS()
class ARCANES_API UArcVivant : public USceneComponent
{
	GENERATED_BODY()

public:
	UArcVivant();
	/** À appeler par l'arène quand l'étage est construit. nullptr s'il n'y a rien à poser. */
	static UArcVivant* Build(AActor* Arena);
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	/** Ne montre que cette salle. */
	void Show(int32 Room);

private:
	void PoseFlies(float Dt);

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Cages;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Swarm;

	TArray<int32> CageRoom;
	TArray<float> CageYaw;
	TArray<FVector> Spots; // toutes les nuées
	TArray<int32> SpotRoom;
	TArray<float> Scare;   // 0 tranquille, 1 dérangée
	int32 Shown = -1;
	float Time = 0.f;
	float Wait = 0.f;
};
