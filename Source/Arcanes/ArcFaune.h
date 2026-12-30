// Les bêtes de la grande carte : trois vautours, qui se posent sur le décor et s'envolent quand on approche, des bousiers et des lézards
// qui trottent au sol et s'enfoncent dans le sable. Un décor, propre au joueur. Les mouvements sont dans ArcPassantCore.h.
#pragma once

#include "CoreMinimal.h"
#include "ArcPassantCore.h"
#include "Components/ActorComponent.h"
#include "ArcFaune.generated.h"

class UArcModel;
class UInstancedStaticMeshComponent;
class USceneComponent;

UCLASS()
class ARCANES_API UArcFaune : public UActorComponent
{
	GENERATED_BODY()

public:
	UArcFaune();
	/** À appeler par l'arène quand elle construit la grande carte. */
	static UArcFaune* Build(AActor* Arena);

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	void AddVultures();
	void AddCritters();
	void MoveVultures(float Dt, const FVector& Hero, bool bFresh);
	void MoveCritters(float Dt, const FVector& Hero, bool bFresh);
	/** Un perchoir libre à cette distance du héros. */
	bool FindPerch(const FVector& Hero, float D0, float D1, ArcMap::FPt& Out);

	TArray<ArcPassant::FVulture> Vultures;
	TArray<ArcPassant::FCritter> Critters; // les bousiers, puis les lézards

	UPROPERTY()
	TArray<TObjectPtr<USceneComponent>> Hooks;

	UPROPERTY()
	TArray<TObjectPtr<UArcModel>> Birds;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Beetles;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Lizards;

	ArcPassant::FRng Rng{ 77 };
	FVector Last = FVector(1e9, 0, 0);
	float Time = 0.f;
};
