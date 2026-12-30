// Le village western, à l'écran : le train qui entre en gare, les battants du saloon, ce que le vent pousse dans la rue.
// Tout est local à chaque joueur et suit AArcGameState::VillageStep. Le plan est dans ArcVillageCore.h, le déroulement dans
// ArcGameModeVillage.cpp. Ici aussi : les coups à mains nues du saloon.
#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "ArcVillage.generated.h"

class AArcCharacterBase;
class AArcGameState;
class UArcModel;
class UStaticMeshComponent;
struct FArcKit;

UCLASS()
class ARCANES_API UArcVillage : public USceneComponent
{
	GENERATED_BODY()

public:
	UArcVillage();
	/** À appeler par l'arène quand le village est construit. */
	static UArcVillage* Build(AActor* Arena, int32 Seed);

	/** Les armes sont restées à l'entrée : trois coups de poing, d'épaule et de coude, les mêmes pour toutes les classes. */
	static void BareHands(FArcKit& Kit);
	/** Ce que dit le bandeau en haut de l'écran. */
	static FString Status(const AArcGameState& G, int32 Left);
	/** Le nom d'un bâtiment, pour les annonces. */
	static const TCHAR* RoomName(int32 Room);

	/** La cellule que ce héros peut ouvrir d'où il est, une fois le poste repris ; -1 : aucune. */
	static int32 CellNear(const AArcCharacterBase& C);
	/** Au saloon, avant la bagarre : assez près du comptoir pour demander une bière. */
	static bool AtBar(const AArcCharacterBase& C);
	/** Le milieu de sa grille, au sol. */
	static FVector CellSpot(int32 Cell);

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	USceneComponent* Hook(USceneComponent* Under, const FVector& At, float Yaw);
	void BuildTrain();
	void BuildDoor();
	void BuildWind(int32 Seed);
	void BuildGate();
	/** Le portail s'aplatit tant que sa pancarte passe devant un héros. */
	void MoveGate(float Dt);
	void MoveTrain(float Dt);
	void MoveDoor(float Dt);
	void MoveWind(float Dt);

	/** Tout le train : il glisse le long de la voie. */
	UPROPERTY()
	TObjectPtr<USceneComponent> Train;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Smoke;

	/** Le portail de l'entrée, avec le nom du village. */
	UPROPERTY()
	TObjectPtr<USceneComponent> Entry;

	/** Les deux battants du saloon. */
	UPROPERTY()
	TArray<TObjectPtr<USceneComponent>> Leaves;

	struct FTumble { float X = 0.f, Speed = 0.f, Wait = 0.f, Y = 0.f, Spin = 0.f; };
	TArray<FTumble> Tumbles;

	UPROPERTY()
	TArray<TObjectPtr<USceneComponent>> TumbleHooks;

	UPROPERTY()
	TObjectPtr<USceneComponent> Bird;

	FVector BirdAt = FVector::ZeroVector;
	float BirdFly = -1.f;     // depuis son envol ; < 0 : il attend
	float TrainAge = -1.f;    // depuis que le train arrive ; < 0 : la voie est vide
	bool bBraked = false;
	float Swing = 0.f, SwingV = 0.f;
	float Flat = 0.f; // le portail : 0 debout, 1 aplati
	float Time = 0.f;
};
