// Banc d'essai de la visée (développement) : simule des milliers de tirs imparfaits et cherche les meilleurs réglages
// par « hill climbing » (on modifie un peu, on mesure, on garde seulement si c'est mieux).
// Lancer : UnrealEditor-Cmd.exe Arcanes.uproject -run=ArcAimBench
#pragma once

#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "ArcAimBench.generated.h"

UCLASS()
class UArcAimBenchCommandlet : public UCommandlet
{
	GENERATED_BODY()

public:
	virtual int32 Main(const FString& Params) override;
};
