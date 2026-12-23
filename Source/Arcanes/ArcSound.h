// Sons fabriqués en code (aucun fichier audio) : gouttes, pas, sorts, explosions, gong, rugissements.
// Chaque son est synthétisé une fois puis gardé en mémoire, avec un écho de donjon intégré
// (plusieurs retours de plus en plus sourds), et une réverbération globale est activée par AArcAmbience.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ArcSound.generated.h"

class UReverbEffect;

UENUM()
enum class EArcSfx : uint8
{
	Drip,      // goutte qui tombe dans une flaque
	Step,      // pas sur la pierre
	Zap,       // crépitement électrique
	Thunder,   // coup de tonnerre
	Boom,      // explosion
	Whoosh,    // projectile, roulade
	Arrow,     // corde d'arc
	Splash,    // plongeon, éclaboussure
	Warn,      // alerte grave avant une attaque
	Summon,    // apparition (monstres, butin)
	Gong,      // début de manche, annonces
	Thump,     // onde de choc
	Roar,      // rugissement lointain
	Drone,     // nappe grave du donjon (ambiance)
	Anvil,     // marteau sur l'enclume (forge)
	Chest,     // coffre au trésor
	Descend,   // descente d'escalier
	Wind,      // courant d'air glacé (crypte)
	Hit,       // coup qui touche (net et court)
	HitHeavy,  // coup lourd qui touche
	Kill,      // ennemi achevé
	Count UMETA(Hidden)
};

namespace ArcSound
{
	/** Joue un son placé dans le monde (atténué avec la distance). Local à cette machine. */
	void Play(const UObject* WorldContext, EArcSfx Sfx, const FVector& At, float Volume = 1.f, float Pitch = 1.f);
	/** Joue un son sans position (ambiance, annonces). */
	void Play2D(const UObject* WorldContext, EArcSfx Sfx, float Volume = 1.f, float Pitch = 1.f);
}

/** Ambiance sonore locale : nappe grave, gouttes autour du joueur, échos lointains, réverbération du donjon. */
UCLASS()
class ARCANES_API AArcAmbience : public AActor
{
	GENERATED_BODY()

public:
	AArcAmbience();
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void Tick(float DeltaSeconds) override;

private:
	FVector ListenerSpot() const;

	UPROPERTY()
	TObjectPtr<UReverbEffect> Reverb = nullptr;

	float NextDrip = 1.f;
	float NextDrone = 0.f;
	float NextFar = 12.f;
	float NextTheme = 8.f;
};
