// L'attaque du train, à l'écran : les wagons, la locomotive, le désert qui recule et les panneaux qui balaient les toits.
// Tout est local à chaque joueur et suit l'heure du serveur : rien à répliquer. Seul le serveur donne les coups des panneaux.
// Les mesures et l'horaire sont dans ArcTrainCore.h, le sol et les murs dans ArcMapCore (PlanTrain), les vagues dans AArcGameMode.
#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "ArcTrain.generated.h"

class AArcCharacterBase;
class UArcModel;
class UInstancedStaticMeshComponent;
class UStaticMeshComponent;

UCLASS()
class ARCANES_API UArcTrain : public USceneComponent
{
	GENERATED_BODY()

public:
	UArcTrain();
	/** À appeler par l'arène quand l'étage du train est construit. */
	static UArcTrain* Build(AActor* Arena, int32 Seed);
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	USceneComponent* Hook(USceneComponent* Under, const FVector& At, float Yaw);
	/** Un modèle du train : le nez vers +Y, l'origine sur le rail. */
	UArcModel* Car(const TCHAR* Model, float Y);
	/** Décor d'une seule pièce, répété ; Mover : ce qui le fait reculer. */
	void Scatter(USceneComponent* Mover, const TCHAR* Model, const FVector& At, float Yaw, float Scale, bool bShadow);
	void BuildCars();
	void BuildDesert(int32 Seed);
	void MoveWheels(double Now);
	void MoveSmoke(double Now);
	void MoveSigns(double Now);
	void Strike(int32 Side, AArcCharacterBase& C);

	/** Un panneau en route, ou en attente hors de vue. */
	struct FBoard
	{
		int64 K = -1;
		bool bArmed = false;    // décidé quand la bande rouge apparaît : pas de panneau entre deux vagues
		bool bWarned = false;
		float LastY = 0.f;
		double HitAt = -10.0;
	};
	static constexpr int32 MaxBoards = 2;
	FBoard Boards[MaxBoards];

	/** Les deux enseignes de chaque emplacement ; une seule est visible. */
	UPROPERTY()
	TArray<TObjectPtr<UArcModel>> Signs;

	UPROPERTY()
	TArray<TObjectPtr<USceneComponent>> SignHooks;

	UPROPERTY()
	TArray<TObjectPtr<UArcModel>> Cars;

	UPROPERTY()
	TObjectPtr<UArcModel> Loco;

	UPROPERTY()
	TObjectPtr<USceneComponent> Land;

	UPROPERTY()
	TObjectPtr<USceneComponent> Props;

	UPROPERTY()
	TMap<FName, TObjectPtr<UInstancedStaticMeshComponent>> Lots;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Smoke;

	/** Une même personne n'est touchée qu'une fois par panneau. */
	TMap<TWeakObjectPtr<AArcCharacterBase>, double> Struck;
	int32 Plan = 0;
	double Last = 0.0;
};
