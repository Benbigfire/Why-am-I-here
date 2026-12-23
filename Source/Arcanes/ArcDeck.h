// Qualité graphique : trois niveaux, un seul endroit qui les applique.
// Steam Deck : « Rapide » par défaut. PC : rien n'est touché tant que le joueur n'a pas choisi.
// Pour essayer « Rapide » sur PC : lancer avec « -Deck » (surtout pas « -Arc... », qui saute le menu).
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "ArcDeck.generated.h"

enum class EArcQuality : uint8
{
	Rapide,
	Equilibre,
	Beau
};

UCLASS()
class ARCANES_API UArcDeck : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static bool IsDeck();

	/** Niveau en cours (choix du joueur, sinon « Rapide » sur Deck et « Beau » sur PC). */
	static EArcQuality Quality();
	/** Niveau « Rapide » : pas d'ombres de braseros, moins de petites lumières. */
	static bool IsFast() { return Quality() == EArcQuality::Rapide; }

	/** Pour le menu : applique le niveau tout de suite et le retient. Les lumières de la salle suivent au prochain étage. */
	static void SetQuality(EArcQuality Q);

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

private:
	static void Apply(EArcQuality Q);
};
