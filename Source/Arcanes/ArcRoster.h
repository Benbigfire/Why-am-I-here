// Qui est là : la liste des personnages et des plans d'eau de ce monde, tenue à jour à leur arrivée et à leur départ.
// TActorIterator refait cette liste à chaque appel (recherche par classe, sous-classes comprises, et un tableau alloué) ; chaque
// personnage la demandait plusieurs fois par image. À utiliser dans une boucle qui lit ; pour créer ou détruire en route, copier d'abord.
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "ArcRoster.generated.h"

class AArcCharacterBase;
class AArcWater;

UCLASS()
class ARCANES_API UArcRoster : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static UArcRoster* Get(const UWorld* W);
	/** Vivants ou non, comme TActorIterator<AArcCharacterBase>. */
	static const TArray<TObjectPtr<AArcCharacterBase>>& Characters(const UWorld* W);
	static const TArray<TObjectPtr<AArcWater>>& Waters(const UWorld* W);

	UPROPERTY()
	TArray<TObjectPtr<AArcCharacterBase>> Everyone;

	UPROPERTY()
	TArray<TObjectPtr<AArcWater>> AllWater;
};
