// Butin au sol : orbes de vie, orbes d'essence (expérience), objets (armes, armures, reliques).
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ArcPickup.generated.h"

class USphereComponent;
class UPointLightComponent;
class UArcModel;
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
	/** Sort du coffre et retombe à cet endroit précis : les objets ne se posent pas l'un sur l'autre. */
	static AArcPickup* Toss(UWorld* W, const FVector& From, const FVector& To, EArcPickupKind Kind, FName ItemId = NAME_None);
	/** Pose le coffre au trésor (sans rebond, ne disparaît pas). */
	static AArcPickup* SpawnChest(UWorld* W, const FVector& Ground);

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(Replicated)
	EArcPickupKind Kind = EArcPickupKind::HealthOrb;

	UPROPERTY(Replicated)
	FName ItemId;

	UPROPERTY(ReplicatedUsing = OnRep_Open)
	bool bOpen = false; // coffre : quelqu'un l'a ouvert

	FLinearColor GetColor() const;
	/** Ce héros porte déjà cet objet : il le laisse aux autres. */
	bool IsOwnedBy(const AArcHero& H) const;
	/** Pièces qu'il rapporte à celui qui l'a déjà. */
	int32 RecyclePrice() const;
	/** L'objet au sol le plus proche de ce héros, à moins de Range (cm). */
	static AArcPickup* NearestItem(const AArcHero& H, float Range);
	void OpenChest();

private:
	UFUNCTION()
	void OnOverlap(UPrimitiveComponent* OverlappedComp, AActor* Other, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	void TryGive(AArcHero* H);
	void SpillChest();
	void TickChest(float DeltaSeconds);
	void BuildBody();

	UFUNCTION()
	void OnRep_Open();

	/** En pâte à modeler ; vide si Art/ n'a pas été importé, on garde alors les formes simples. */
	UPROPERTY()
	TObjectPtr<UArcModel> Body;

	UPROPERTY()
	TObjectPtr<UArcModel> Base; // anneau au sol, à la couleur de l'objet

	UPROPERTY()
	TObjectPtr<USphereComponent> Sphere;

	UPROPERTY()
	TObjectPtr<USceneComponent> Gem;

	UPROPERTY()
	TObjectPtr<UPointLightComponent> Light;

	float Age = 0.f;
	FVector Velocity = FVector::ZeroVector;
	bool bLanded = false;
	float OpenAge = 0.f;
	bool bSpilled = false;
};
