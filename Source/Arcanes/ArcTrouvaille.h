// Les vraies armes posées dans les bâtiments de l'Ouest (FMap::Relics) : on entre, on passe dessus, elle est en main. Seulement seul et hors ligne.
// Celles déjà prises : UArcForge::HasPicked, gardé dans la sauvegarde. Une seule de chaque forme. Leur modèle : ArcTableVraie.cpp.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Subsystems/WorldSubsystem.h"
#include "ArcTrouvaille.generated.h"

class UArcModel;
class UStaticMesh;

UCLASS()
class ARCANES_API AArcTrouvaille : public AActor
{
	GENERATED_BODY()

public:
	AArcTrouvaille();
	static AArcTrouvaille* Spawn(UWorld* W, FName InForm, const FVector& Ground, float Yaw, int32 InHouse);
	virtual void Tick(float DeltaSeconds) override;

	FName Form;
	int32 House = INDEX_NONE; // sa place dans FMap::Houses ; INDEX_NONE : dehors
	bool bTold = false;       // il sait déjà qu'il n'a plus de place

private:
	UPROPERTY()
	TObjectPtr<USceneComponent> Turning;

	UPROPERTY()
	TObjectPtr<UStaticMesh> Shown;

	UPROPERTY()
	TObjectPtr<UArcModel> Base;

	float Age = 0.f;
};

UCLASS()
class ARCANES_API UArcTrouvailles : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

private:
	void Clear();

	TMap<FName, TWeakObjectPtr<AArcTrouvaille>> Posed;
	float NextLook = 0.f;
};
