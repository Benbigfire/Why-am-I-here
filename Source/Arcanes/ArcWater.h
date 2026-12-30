// Plan d'eau : profond (on nage, on peut couler) ou peu profond (on est mouillé et ralenti).
// Le courant y court comme dans l'eau versée (AArcElements). Le poison ne s'y mélange pas.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ArcWater.generated.h"

class UStaticMeshComponent;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class AArcCharacterBase;

UCLASS()
class ARCANES_API AArcWater : public AActor
{
	GENERATED_BODY()

public:
	AArcWater();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void Tick(float DeltaSeconds) override;

	/** À régler avant FinishSpawning (réplication initiale). */
	UPROPERTY(Replicated)
	FVector2D Min = FVector2D::ZeroVector;

	UPROPERTY(Replicated)
	FVector2D Max = FVector2D::ZeroVector;

	UPROPERTY(Replicated)
	float SurfaceZ = 0.f;

	UPROPERTY(Replicated)
	float FloorZ = -300.f;

	UPROPERTY(Replicated)
	uint8 Group = 0;

	UPROPERTY(Replicated)
	bool bMurky = false; // marais : eau verdâtre

	bool Contains2D(const FVector& P, float Margin = 0.f) const;
	bool IsDeep() const { return SurfaceZ - FloorZ > 140.f; }
	FVector RandomPoint() const;

	static AArcWater* FindAt(const UWorld* W, const FVector& P, float Margin = 0.f);

private:
	/** Vagues en pâte à modeler, par carreaux de 1 m. Faux si Art/ n'a pas été importé. */
	bool BuildClay();

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Foam = nullptr;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Surface = nullptr;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> SurfaceMID = nullptr;

	UPROPERTY()
	TObjectPtr<UPointLightComponent> Glow = nullptr;

	float Phase = 0.f;
};
