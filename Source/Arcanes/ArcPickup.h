// Butin au sol : orbes de vie, orbes d'essence (expérience), objets (armes, armures, reliques).
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ArcPickup.generated.h"

class USphereComponent;
class UPointLightComponent;
class AArcHero;

UENUM()
enum class EArcPickupKind : uint8
{
	HealthOrb,
	EssenceOrb,
	Item,
	Chest     // coffre au trésor de l'étage (marqué d'un X sur la carte)
};

UCLASS()
class ARCANES_API AArcPickup : public AActor
{
	GENERATED_BODY()

public:
	AArcPickup();

	static AArcPickup* Drop(UWorld* W, const FVector& At, EArcPickupKind Kind, FName ItemId = NAME_None);
	/** Pose le coffre au trésor (sans rebond, ne disparaît pas). */
	static AArcPickup* SpawnChest(UWorld* W, const FVector& Ground);

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(Replicated)
	EArcPickupKind Kind = EArcPickupKind::HealthOrb;

	UPROPERTY(Replicated)
	FName ItemId;

	FString GetLabel() const;
	FLinearColor GetColor() const;

private:
	UFUNCTION()
	void OnOverlap(UPrimitiveComponent* OverlappedComp, AActor* Other, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	void TryGive(AArcHero* H);
	void OpenChest(AArcHero* H);

	UPROPERTY()
	TObjectPtr<USphereComponent> Sphere;

	UPROPERTY()
	TObjectPtr<USceneComponent> Gem;

	UPROPERTY()
	TObjectPtr<UPointLightComponent> Light;

	float Age = 0.f;
	FVector Velocity = FVector::ZeroVector;
	bool bLanded = false;
};
