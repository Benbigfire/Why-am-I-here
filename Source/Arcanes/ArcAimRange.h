// Stand de tir automatique (développement) : un faux joueur imprécis tire sur de vrais monstres, sans puis avec la visée assistée.
// Lancer le jeu avec l'option -ArcBanc : les résultats sortent dans le journal (LogArcRange), puis le jeu se ferme.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ArcAimRange.generated.h"

class AArcPlayerController;
class AArcCharacterBase;

UCLASS()
class AArcAimRange : public AActor
{
	GENERATED_BODY()

public:
	AArcAimRange();
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY()
	TObjectPtr<AArcPlayerController> PC = nullptr;

private:
	void Finish();

	FRandomStream R;
	TWeakObjectPtr<AArcCharacterBase> Want;
	TArray<TPair<double, FVector>> Trace; // positions passées de la cible (retard de l'œil)
	FVector Error = FVector::ZeroVector;
	TArray<float> Corrections;
	int32 Phase = -1;
	float PhaseTime = 0.f;
	float Warmup = 0.f;
	FVector Home = FVector::ZeroVector;
	int32 Shots = 0;
	int32 StartLanded = 0;
};
