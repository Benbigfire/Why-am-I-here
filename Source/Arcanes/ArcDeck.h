// Steam Deck : baisse la qualité graphique toute seule quand le jeu tourne sur la console. Rien ne change sur PC.
// Pour essayer ces réglages sur PC : lancer avec « -Deck » (surtout pas « -Arc... », qui saute le menu).
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "ArcDeck.generated.h"

UCLASS()
class ARCANES_API UArcDeck : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static bool IsDeck();

	/** Éclairage allégé : braseros sans ombres, moins de petites lumières. Vrai sur Deck ; le menu le change avec la
	 *  qualité « Légère ». Les lumières de la salle suivent au prochain étage. */
	static bool IsFast();
	static void SetFast(bool bFast);

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
};
