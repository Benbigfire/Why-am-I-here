// Sons fabriqués en code (aucun fichier audio) : gouttes, pas, sorts, explosions, gong, rugissements.
// Chaque son est synthétisé une fois puis gardé en mémoire, avec un écho de donjon intégré
// (plusieurs retours de plus en plus sourds), et une réverbération globale est activée par AArcAmbience.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ArcSound.generated.h"

class UAudioComponent;
class UReverbEffect;
class USceneComponent;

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
	Descend,   // changement d'étage
	Wind,      // courant d'air glacé (crypte)
	Hit,       // coup qui touche (net et court)
	HitHeavy,  // coup lourd qui touche
	Kill,      // ennemi achevé
	Guitar,    // une note de guitare, ronde et douce (do)
	GuitarBite, // une note de guitare qui mord (la grave)
	ChestOpen,  // le coffre : loquet, bois qui grince, couvercle, pièces
	Count UMETA(Hidden)
};

namespace ArcSound
{
	/** Joue un son placé dans le monde (atténué avec la distance). Local à cette machine. */
	void Play(const UObject* WorldContext, EArcSfx Sfx, const FVector& At, float Volume = 1.f, float Pitch = 1.f);
	/** Volume général choisi dans les options, 0 à 1. */
	void SetMaster(float Volume);
	/** Joue un son sans position (ambiance, annonces). */
	void Play2D(const UObject* WorldContext, EArcSfx Sfx, float Volume = 1.f, float Pitch = 1.f);
	/** Une vraie musique enregistrée (Art/musique/MUS_<Name>.wav), qui suit At. nullptr si elle n'est pas importée. Local. */
	UAudioComponent* Music(const TCHAR* Name, USceneComponent* At, float Volume);
}

/** Ambiance sonore locale : seulement la réverbération du donjon, aucun son qui se répète. */
UCLASS()
class ARCANES_API AArcAmbience : public AActor
{
	GENERATED_BODY()

public:
	AArcAmbience();
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	UPROPERTY()
	TObjectPtr<UReverbEffect> Reverb = nullptr;
};
