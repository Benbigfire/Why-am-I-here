// L'arène des égouts engloutis, construite en code au lancement (aucune carte à créer).
//  - Centre : grand bassin profond (repaire de la Matriarche), piliers de métal dans l'eau.
//  - Quatre canaux peu profonds en croix, avec passerelles.
//  - Nord : remparts surélevés reliés par un chemin de ronde au-dessus du canal.
//  - Sud-ouest : marais vaseux traversé par un pont de bois entre deux remparts.
//  - Sud-est : salle en ruine avec flaques d'huile.  Nord-ouest : jardin mort.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ArcArena.generated.h"

class UInstancedStaticMeshComponent;
class UPointLightComponent;

UCLASS()
class ARCANES_API AArcArena : public AActor
{
	GENERATED_BODY()

public:
	AArcArena();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	static TArray<FVector> MonsterSpawns();
	static TArray<FVector> WaterSpawns();
	static TArray<FVector> OilSpots();
	static FVector HeroSpawn(int32 Index);
	static FVector PoolCenter() { return FVector(0, 0, -60); }
	static FVector LootCenter() { return FVector(2000, 1800, 0); }

private:
	UInstancedStaticMeshComponent* MakeISM(const TCHAR* Shape, const FLinearColor& Color, bool bCollide = true);
	void Box(UInstancedStaticMeshComponent* ISM, float X0, float X1, float Y0, float Y1, float Z0, float Z1);
	void Stairs(float X0, float X1, float Y0, float Y1, float TopZ, int32 Steps, int32 Axis, int32 Sign);
	void Torch(const FVector& At, bool bBrazier);
	void Tree(const FVector& At, float Scale);
	void BuildGeometry();
	void BuildLighting();
	void SpawnWaters();

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Stone;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Wall;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Moss;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Wood;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Metal;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Columns;

	UPROPERTY()
	TArray<TObjectPtr<UPointLightComponent>> Flames;

	TArray<float> FlameBase;
	float Time = 0.f;
};
