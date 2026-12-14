// Zone au sol : huile, feu, flaque, glace, poison, nuage d'orage, pluie de flèches, sanctuaire, tentacules.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ArcTypes.h"
#include "ArcZone.generated.h"

class UStaticMeshComponent;
class UPointLightComponent;
class UMaterialInstanceDynamic;
class AArcCharacterBase;

UCLASS()
class ARCANES_API AArcZone : public AActor
{
	GENERATED_BODY()

public:
	AArcZone();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	// --- réglés avant FinishSpawning ---
	UPROPERTY(ReplicatedUsing = OnRep_Kind)
	EArcZoneKind Kind = EArcZoneKind::Oil;

	UPROPERTY(Replicated)
	float Radius = 300.f;

	UPROPERTY(Replicated)
	float Delay = 0.f;

	UPROPERTY(Replicated)
	bool bMetal = false;

	UPROPERTY(Replicated)
	EArcElement Element = EArcElement::None;

	float Duration = 5.f;
	float Dps = 0.f;
	float Damage = 0.f;
	float Stun = 0.f;
	float HealPerSec = 0.f;
	bool bHasSource = false;
	EArcTeam SourceTeam = EArcTeam::Neutral;
	TWeakObjectPtr<AArcCharacterBase> Source;

	/** Serveur : l'huile prend feu. */
	void Ignite(AArcCharacterBase* By);
	/** Serveur : éteint le feu / fait fondre la glace. */
	void Extinguish();
	void SetKind(EArcZoneKind NewKind, float NewDuration);
	bool IsActive() const;
	bool Covers(const FVector& P, float Margin = 0.f) const;

private:
	UFUNCTION()
	void OnRep_Kind();

	void BuildLook();
	void ServerPulse();
	bool Hostile(const AArcCharacterBase* C) const;

	UPROPERTY()
	TObjectPtr<USceneComponent> Root;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Disk;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> IceBlock;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Decor;

	UPROPERTY()
	TObjectPtr<UPointLightComponent> Light;

	UPROPERTY(Replicated)
	double BornAt = 0.0;

	float PulseAccum = 0.f;
	float StrikeAccum = 0.f;
	float Age = 0.f;
	EArcZoneKind BuiltKind = EArcZoneKind::Oil;
	bool bBuilt = false;
};
