// Vitrine : joue des attaques une par une et enregistre des images, pour juger les effets sans jouer.
// Voir Outils/vitrine.ps1. -ArcVitrine=mage3,archer0,zone1,... :
//   <classe><n>  : la vraie capacité n (0-4) de guerrier, mage, clerc ou archer, lancée par un héros
//   eau, eau1 (sur un feu), feu, courant, vent : les éléments au sol (AArcElements)
//   zone<n>      : la zone EArcZoneKind n      | burst<n> / ring<n> / beam<n> : effet pour l'élément EArcElement n
//   <amélioration> : le sort avec cette amélioration, sur deux groupes d'ennemis (noms : ArcUpgrades.cpp, ex. echo_givre)
//   tenue-<amélioration>+<amélioration>+<élément> : le héros habillé, sans attaque (ex. tenue-belier+elan+feu)
//   coffre : il s'ouvre   | butin<n> : l'objet n de la table (ArcAbilities.cpp, BuildItems)
//   souffle, alerte, alerteligne, pilier, plouf, crachat, fumee
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ArcVitrine.generated.h"

class AArcHero;
class ACameraActor;

UCLASS()
class AArcVitrine : public AActor
{
	GENERATED_BODY()

public:
	AArcVitrine();
	static void StartIfAsked(UWorld* W);
	virtual void Tick(float DeltaSeconds) override;

private:
	void Play(const FString& Name);
	bool PlayUpgrade(AArcHero* H, FName Id, const FVector& Ground);
	void Clean();

	UPROPERTY()
	TObjectPtr<ACameraActor> Cam;

	TArray<FString> Names;
	FString Folder;
	int32 Pass = 0;       // 0 = échauffement (chargement des matériaux), 1 = images
	int32 Index = -1;
	int32 Shot = 0;
	float T = 0.f;
	float Warm = 0.f;
	float Zoom = 0.7f;
	bool bFilm = false;
	int32 Frame = 0;
	FVector Home = FVector::ZeroVector;
};
