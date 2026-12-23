// Démonstration filmée (-ArcDemo sur la ligne de commande) : chaque héros se bat, l'eau éteint le feu,
// puis les deux boss, avec une caméra proche. Voir Outils/demo.ps1 pour en faire une vidéo.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ArcDemo.generated.h"

class AArcCharacterBase;
class AArcHero;
class AArcPlayerController;
class ACameraActor;

UCLASS()
class ARCANES_API AArcDemo : public AActor
{
	GENERATED_BODY()

public:
	AArcDemo();
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY()
	TObjectPtr<AArcPlayerController> PC;

private:
	void Begin(AArcHero* H);
	void Film(AArcHero* H, float Dt);
	AArcCharacterBase* Nearest(const AArcHero* H) const;

	UPROPERTY()
	TObjectPtr<ACameraActor> Cam;

	FVector LookAt = FVector::ZeroVector;
	float Time = 0.f;       // temps dans la scène en cours
	float NextCast = 0.f;
	int32 Scene = -1;
	int32 Slot = 0;
	bool bCut = false;      // la caméra saute au lieu de glisser
};