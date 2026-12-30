// Parler à quelqu'un. A (Espace au clavier) à côté de lui : il dit deux ou trois bulles courtes, le même bouton passe à la suivante.
// S'éloigner, Échap ou B quitte la conversation ; un combat aussi. Seulement seul et hors ligne : rien ne passe par le réseau.
// Les textes sont dans Content/Arc/Textes/dialogues.txt, relu dès qu'il change. Le calcul est dans ArcParoleCore.h, l'affichage
// dans ArcHUDParole.cpp, et ce qui a été entendu dans AArcGameMode::Hear, gardé par la sauvegarde.
//
// Poser quelqu'un n'importe où : AArcHabitant::Spawn(monde, nom dans les textes, modèle, point du sol, angle).
#pragma once

#include "CoreMinimal.h"
#include "ArcParoleCore.h"
#include "ArcQueteCore.h"
#include "GameFramework/Actor.h"
#include "Subsystems/WorldSubsystem.h"
#include "ArcParole.generated.h"

class AArcGameMode;
class AArcHero;
class UArcModel;

/** Quelqu'un à qui parler. Il ne bloque personne : son obstacle est dans le plan de la carte (FPlanner::Folk). */
UCLASS()
class ARCANES_API AArcHabitant : public AActor
{
	GENERATED_BODY()

public:
	AArcHabitant();
	/** Ground : le sol sous ses pieds. Modèle pas encore importé : un bandit sans arme prend sa place. */
	static AArcHabitant* Spawn(UWorld* W, FName InId, const FString& Model, const FVector& Ground, float Yaw);
	virtual void Tick(float DeltaSeconds) override;

	FName GetId() const { return Id; }
	/** Juste au-dessus de sa tête : la bulle part de là. */
	FVector GetTop() const { return GetActorLocation() + FVector(0.f, 0.f, 225.f); }

private:
	FName Id;

	UPROPERTY()
	TObjectPtr<USceneComponent> Turning;

	UPROPERTY()
	TObjectPtr<UArcModel> Body;
};

UCLASS()
class ARCANES_API UArcParole : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static UArcParole* Get(const UObject* Context);
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	/** Le bouton. Faux : personne à qui parler ici, il garde son rôle habituel (la roulade). */
	bool Press(AArcHero& H);
	/** Quitte la conversation. Faux s'il n'y en avait pas. Interrompue avant sa dernière bulle, elle sera reprise du début. */
	bool Stop();

	/** Celui à qui le bouton parlerait, ou qui parle déjà. */
	const AArcHabitant* GetNear() const { return Near.Get(); }
	bool IsTalking() const { return Scene.IsOn() && Near.IsValid(); }
	/** Son nom affiché. */
	FString GetSpeakerName() const;
	/** La bulle en cours. */
	FString GetLine() const;
	bool IsLastLine() const { return Scene.IsLast(); }
	/** Depuis combien de temps elle est là. */
	float GetAge() const;
	/** Les textes, relus s'ils ont changé. */
	const ArcParole::FBook& GetBook() { Load(); return Book; }

private:
	/** Relit les textes s'ils ont changé. */
	void Load();
	const ArcParole::FSpeaker* SpeakerOf(const AArcHabitant& Who) const;
	/** Commence ce qu'une quête lui fait dire. */
	void StartCue(const AArcHabitant& Who, const ArcQuete::FCue& Cue);
	/** À la dernière bulle, la conversation est entendue. */
	void Remember();

	ArcParole::FBook Book;
	ArcParole::FScene Scene;
	FName CueQuest; // la conversation vient d'une quête (ArcQuetes.h) : laquelle, et à quel moment
	ArcQuete::EMoment CueMoment = ArcQuete::EMoment::Rappel;
	TMap<FName, int32> Turns; // où en est chacun dans ses « toujours »
	TWeakObjectPtr<AArcHabitant> Near;
	FDateTime Stamp = FDateTime::MinValue();
	bool bLoaded = false;
};
