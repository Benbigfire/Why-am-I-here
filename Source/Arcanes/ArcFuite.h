// L'arrivée au village : les habitants se sauvent devant les héros. Un décor vivant, propre à chaque joueur ; tout le monde voit la
// même fuite, car elle ne dépend que de l'heure du serveur (AArcGameState::VillageFlee). Chemins, gestes et phrase : ArcFuiteCore.h.
#pragma once

#include "CoreMinimal.h"
#include "ArcFuiteCore.h"
#include "Components/ActorComponent.h"
#include "ArcFuite.generated.h"

class UArcModel;
class USceneComponent;

UCLASS()
class ARCANES_API UArcFuite : public UActorComponent
{
	GENERATED_BODY()

public:
	UArcFuite();
	/** À appeler par l'arène avant qu'elle ne range ses objets par salle. */
	static void Build(AActor* Arena);

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	void Shout(const FVector& At);

	std::vector<ArcFuite::FRunner> Runners;

	UPROPERTY()
	TArray<TObjectPtr<USceneComponent>> Hooks;

	/** Nul s'il n'est pas encore importé. */
	UPROPERTY()
	TArray<TObjectPtr<UArcModel>> Models;

	TArray<bool> Shown;
	float NextScream = 0.f;
	bool bCried = false;
};
