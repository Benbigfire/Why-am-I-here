// Cinématique d'ouverture « Why Am I Here » (locale, jamais répliquée).
// Gros plans sur les crânes de ceux venus avant nous, le bassin, un grand zoom arrière sur l'arène,
// puis la caméra redescend sur les héros qui se réveillent, sans aucun souvenir d'être arrivés ici.
// Espace, Échap ou A (manette) pour passer. Console : Arc_Intro pour la revoir.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ArcIntro.generated.h"

class ACameraActor;
class APlayerController;

UCLASS()
class ARCANES_API AArcIntro : public AActor
{
	GENERATED_BODY()

public:
	AArcIntro();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

	/** Lance la cinématique pour ce joueur local. bForce : même si elle a déjà été vue. */
	static AArcIntro* Start(APlayerController* PC, bool bForce);
	static AArcIntro* Get(const UWorld* W);
	static bool IsPlaying(const UWorld* W);
	/** 0 = héros étendus au sol, 1 = debout (1 aussi quand il n'y a pas de cinématique). */
	static float WakeAlpha(const UWorld* W);

	void Skip();

	// ----- Lecture par l'ATH -----
	float GetFade() const;                   // voile noir 0..1
	float GetLetterbox() const;              // bandes noires 0..1
	bool GetCaption(FString& Out, float& Alpha) const;
	float GetTitleAlpha() const;
	float GetTime() const { return Time; }

private:
	struct FShot
	{
		float Start, End;
		FVector From, To;
		FVector LookFrom, LookTo;
		float FovFrom, FovTo;
	};

	void BuildShots();
	void Finish();

	UPROPERTY()
	TObjectPtr<ACameraActor> Cam = nullptr;

	UPROPERTY()
	TObjectPtr<APlayerController> PC = nullptr;

	TArray<FShot> Shots;
	float Time = 0.f;
	int32 Warm = 0; // images déjà rendues sous le voile noir
	float Ending = -1.f; // > 0 : fondu de sortie (après Passer)
	bool bFinished = false;

	static TWeakObjectPtr<AArcIntro> Active;
	static bool bSeenThisSession;
};
