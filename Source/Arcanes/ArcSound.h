// Deux sortes de sons.
// 1. Les sons enregistrés (Art/sons, table ArcSonsTable.inl), joués par leur nom : ArcSound::Cue(this, TEXT("dragon_feu"), Loc).
//    Chacun a plusieurs prises, tirées comme des cartes : jamais deux fois la même à la suite.
// 2. Les sons fabriqués en code (EArcSfx) : ils servent de secours tant que les enregistrements ne sont pas importés.
// Chaque son est synthétisé une fois puis gardé en mémoire, avec un écho de donjon intégré
// (plusieurs retours de plus en plus sourds), et une réverbération globale est activée par AArcAmbience.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ArcSound.generated.h"

class UAudioComponent;
class UReverbEffect;
struct FStreamableHandle;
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
	/** Un son enregistré, par son nom. Faux s'il n'est pas dans la table ou pas importé. Local à cette machine (pour tous : AArcGameState::MulticastCue). */
	bool Cue(const UObject* WorldContext, const TCHAR* Name, const FVector& At, float Volume = 1.f, float Pitch = 1.f);
	/** Le même, sans position. */
	bool Cue2D(const UObject* WorldContext, const TCHAR* Name, float Volume = 1.f, float Pitch = 1.f);
	/** Version enregistrée d'un son de code. Faux : jouer le son de code. */
	bool Recorded(const UObject* WorldContext, EArcSfx Sfx, const FVector* At, float Volume, float Pitch);
	/** Charge tous les sons en arrière-plan : aucun accroc au premier coup. */
	TSharedPtr<FStreamableHandle> Preload();
	float GetMaster();

	/** Musique de fond : volume choisi dans les options, 0 à 1. */
	void SetMusicVolume(float Volume);
	float GetMusicVolume();
	/** La musique de fond s'efface pendant Seconds (le musicien joue). */
	void Duck(float Seconds);
	bool IsDucked();

	/** Bruits de pas au choix du joueur (options, ou Arc.Pas dans la console). */
	constexpr int32 NumStepStyles = 4;
	void SetStepStyle(int32 Style);
	int32 GetStepStyle();
	const TCHAR* StepStyleName(int32 Style);
	const TCHAR* StepCue();
	void Step(const UObject* WorldContext, const FVector& At, bool bWet, float Volume);

	/** Une vraie musique enregistrée (Art/musique/MUS_<Name>.wav), qui suit At. nullptr si elle n'est pas importée. Local. */
	UAudioComponent* Music(const TCHAR* Name, USceneComponent* At, float Volume);
}

/**
 * Ambiance sonore locale : réverbération, musique de l'étage (et celle de son boss), petits bruits lointains.
 * Benjamin ne supporte pas les sons qui reviennent : les bruits sont rares, à intervalles irréguliers, et jamais deux fois le même à la suite.
 */
UCLASS()
class ARCANES_API AArcAmbience : public AActor
{
	GENERATED_BODY()

public:
	AArcAmbience();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	UPROPERTY()
	TObjectPtr<UReverbEffect> Reverb = nullptr;

	void UpdateMusic();
	void Whisper(float Dt);

	UPROPERTY()
	TObjectPtr<UAudioComponent> Track = nullptr;

	UPROPERTY()
	TObjectPtr<UAudioComponent> Leaving = nullptr; // le morceau d'avant, le temps qu'il s'éteigne

	FString Playing;          // morceau en cours, sans le préfixe MUS_
	float Level = -1.f;       // dernier volume demandé
	double NextMusic = 0.0;   // en temps réel
	float NextWhisper = 12.f;
	double ColorsAt = 0.0;    // entremonde : l'heure du début de « couleurs », pour savoir où il en est
	bool bFalling = false;
	TSharedPtr<struct FStreamableHandle> Loaded; // garde les sons en mémoire
};
