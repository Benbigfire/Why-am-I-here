// Branche le comportement de groupe (ArcPackCore) sur les monstres du monde. Côté serveur seulement.
// Dix fois par seconde pour toute la horde, pas à chaque image : c'est ce qui le garde léger sur la Steam Deck.
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "ArcPack.generated.h"

UCLASS()
class ARCANES_API UArcPack : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

private:
	float Since = 0.f;
};
