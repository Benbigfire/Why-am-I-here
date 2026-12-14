// Plan d'eau : profond (on nage, on peut couler) ou peu profond (on est mouillé et ralenti).
// Tous les plans d'eau d'un même groupe sont reliés : la foudre et le poison s'y propagent.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ArcWater.generated.h"

class UStaticMeshComponent;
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
	bool IsToxic() const;
	FVector RandomPoint() const;

	/** Serveur : électrifie tout le groupe. */
	void Electrify(AArcCharacterBase* Source, float Damage);
	/** Serveur : rend tout le groupe toxique. */
	void Poison(float Duration);

	static AArcWater* FindAt(const UWorld* W, const FVector& P, float Margin = 0.f);
	static void ForGroup(const UWorld* W, uint8 Group, TFunctionRef<void(AArcWater*)> Fn);

private:
	UFUNCTION()
	void OnRep_State();

	void RefreshLook();

	UPROPERTY(ReplicatedUsing = OnRep_State)
	double ToxicUntil = 0.0;

	UPROPERTY(ReplicatedUsing = OnRep_State)
	double ShockUntil = 0.0;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Surface = nullptr;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> SurfaceMID = nullptr;

	UPROPERTY()
	TObjectPtr<UPointLightComponent> Glow = nullptr;

	bool bLookToxic = false;
	bool bLookShock = false;
	float Phase = 0.f;
};
