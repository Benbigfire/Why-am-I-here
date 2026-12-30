// Les gens de l'Ouest : citoyens au saloon et dans la voiture des voyageurs, shérif et adjoint au poste.
// Un décor vivant, propre à chaque joueur : ils ne se battent pas, ne prennent aucun coup et n'ont rien sur le réseau.
// Pendant un combat ils se cachent et tremblent ; une fois l'endroit libéré, ils regardent le héros le plus proche et le saluent.
// Leurs places au village sont dans ArcVillageCore.h (FMap::Guests), celles du train dans ArcGens.cpp.
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ArcGens.generated.h"

class AArcGameState;
class UArcModel;
class USceneComponent;

UCLASS()
class ARCANES_API UArcGens : public UActorComponent
{
	GENERATED_BODY()

public:
	UArcGens();
	/** À appeler par l'arène avant qu'elle ne range ses objets par salle. */
	static void Village(AActor* Arena);
	/** Trois voyageurs à leur fenêtre. Berth : la voiture ; BerthY : son milieu. */
	static void Coach(AActor* Arena, USceneComponent* Berth, float BerthY);

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	struct FWho
	{
		FVector Home = FVector::ZeroVector, Out = FVector::ZeroVector; // dans le repère de ce qui le porte
		float Yaw = 180.f;    // où il regarde quand personne n'est là
		int32 Room = -1;      // salle du village ; -1 : dans le train
		bool bLow = false;
		int32 Cell = -1;      // enfermé dans cette cellule du shérif : il attend qu'on lui ouvre
		float Fear = 1.f;     // 0 rassuré, 1 terrifié
		float Way = 0.f;      // 0 à sa place, 1 sorti
		float Wave = 0.f;     // où il en est de son salut, en secondes ; au-delà de WaveTime il attend
	};

	static UArcGens* Start(AActor* Arena);
	void BuildGates();
	void MoveGates(const AArcGameState& GS, float Dt);
	void Add(const TCHAR* Model, USceneComponent* Under, const FWho& Who);

	TArray<FWho> People;

	UPROPERTY()
	TArray<TObjectPtr<USceneComponent>> Hooks;

	UPROPERTY()
	TArray<TObjectPtr<UArcModel>> Models;

	/** Les grilles des cellules : elles s'ouvrent quand un héros les ouvre (AArcGameState::VillageFree). */
	UPROPERTY()
	TArray<TObjectPtr<USceneComponent>> Gates;

	TArray<float> GateOpen;

	float Time = 0.f;
};
