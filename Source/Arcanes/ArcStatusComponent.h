// Statuts (mouillé, en feu, gelé...) répliqués. Le serveur décide, les clients affichent.
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ArcTypes.h"
#include "ArcStatusComponent.generated.h"

USTRUCT()
struct FArcStatusEntry
{
	GENERATED_BODY()

	UPROPERTY()
	EArcStatus Type = EArcStatus::Wet;

	UPROPERTY()
	double EndTime = 0.0;
};

UCLASS(ClassGroup = (Arcanes), meta = (BlueprintSpawnableComponent))
class ARCANES_API UArcStatusComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UArcStatusComponent();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	bool Has(EArcStatus S) const;
	float Remaining(EArcStatus S) const;
	/** Tous les statuts en cours, un bit chacun : une seule lecture de l'heure au lieu d'une par question. */
	uint32 Mask() const;
	/** Serveur : ajoute ou prolonge (garde la plus longue durée). */
	void Add(EArcStatus S, float Duration);
	void Remove(EArcStatus S);
	void Clear();
	const TArray<FArcStatusEntry>& GetAll() const { return Statuses; }

private:
	UPROPERTY(Replicated)
	TArray<FArcStatusEntry> Statuses;
};
