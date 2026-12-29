// Le coffre-fort du train : la dynamite l'abîme, puis il s'ouvre et donne des pièces à chaque héros. Réglages : ArcDynamiteCore.h.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ArcCoffreFort.generated.h"

class UArcModel;
class UBoxComponent;
class UPointLightComponent;

UCLASS()
class ARCANES_API AArcCoffreFort : public AActor
{
	GENERATED_BODY()

public:
	AArcCoffreFort();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	/** Serveur : le pose au sol ; la porte regarde vers Yaw. */
	static AArcCoffreFort* Spawn(UWorld* W, const FVector& Ground, float Yaw);
	/** Le coffre encore fermé le plus proche, à moins de Range (cm), ou nullptr. */
	static AArcCoffreFort* Nearest(const UWorld* W, const FVector& At, float Range);

	/** Serveur : une explosion l'a touché. */
	void Blast();
	bool IsOpen() const { return Hits >= Needed; }
	int32 GetHits() const { return Hits; }
	int32 GetNeeded() const { return Needed; }
	/** Où tombe la dynamite qu'on lui envoie : au pied de la porte. */
	FVector Front() const;

private:
	UFUNCTION()
	void OnRep_Hits();

	void SpillCoins();

	UPROPERTY(ReplicatedUsing = OnRep_Hits)
	uint8 Hits = 0;

	UPROPERTY(Replicated)
	uint8 Needed = 3;

	UPROPERTY()
	TObjectPtr<UBoxComponent> Block;

	UPROPERTY()
	TObjectPtr<USceneComponent> Shake;

	UPROPERTY()
	TObjectPtr<UArcModel> Body;

	UPROPERTY()
	TObjectPtr<UPointLightComponent> Light;

	float Since = 100.f; // depuis la dernière explosion
	bool bSpilled = false;
	bool bPaid = false;
};
