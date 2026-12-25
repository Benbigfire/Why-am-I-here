// La salle du peintre : son balcon, ses quatre toiles, et la caméra qui suit son jet de peinture.
// Tout est local à chaque joueur : le peintre (AArcPeintre) réplique seulement l'étape du combat et la toile en cours.
#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "GameFramework/Actor.h"
#include "ArcGalerie.generated.h"

class AArcPeintre;
class ACameraActor;
class UArcModel;

/** Balcon et toiles, posés par l'arène à l'étage de la galerie. */
UCLASS()
class ARCANES_API UArcGalerie : public USceneComponent
{
	GENERATED_BODY()

public:
	UArcGalerie();
	/** À appeler par l'arène quand l'étage est construit. */
	static UArcGalerie* Build(AActor* Arena);
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Le peintre de ce combat se présente : les toiles redeviennent pleines. */
	void Follow(AArcPeintre* P);
	/** On ne la voit que depuis la salle du boss. */
	void Show(bool bOn);

private:
	UPROPERTY()
	TArray<TObjectPtr<UArcModel>> Canvases;

	TWeakObjectPtr<AArcPeintre> Painter;
	float Time = 0.f;
	bool bCrowdHidden = true;
};

/** Cinématique d'un réveil : le peintre, son jet, la toile, puis l'ennemi qui en sort. Le jeu reprend tout seul. */
UCLASS()
class ARCANES_API AArcPeintreCine : public AActor
{
	GENERATED_BODY()

public:
	AArcPeintreCine();
	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

	static void Start(AArcPeintre& P);
	/** Vrai tant qu'elle tient la caméra : les autres caméras attendent. */
	static bool IsPlaying(const UWorld* W);
	static AArcPeintreCine* Get(const UWorld* W);

	/** Bandes noires, 0 à 1. */
	float GetLetterbox() const;
	/** Titre du tableau, comme sur un cartel de musée. */
	FString GetTitle() const;

private:
	UPROPERTY()
	TObjectPtr<ACameraActor> Cam = nullptr;

	TWeakObjectPtr<AArcPeintre> Painter;
	int32 Canvas = 0;
	double Since = 0.0;
	FVector Pos = FVector::ZeroVector;
	FVector Look = FVector::ZeroVector;
	bool bPlaced = false;

	static TWeakObjectPtr<AArcPeintreCine> Active;
};
