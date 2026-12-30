// Une cellule de la grande carte (ArcMap::FJail) : les prisonniers derrière la grille, et le héros qui l'ouvre lui-même une fois leurs geôliers battus.
// Même geste qu'au village (AArcHero::TryVillageAct). La poser : FInside::Jail et Captive, dans ArcVilleCore.h.
// Seulement seul et hors ligne, comme toute la grande carte.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ArcPrison.generated.h"

class AArcHero;
class UArcModel;

UCLASS()
class ARCANES_API AArcPrison : public AActor
{
	GENERATED_BODY()

public:
	AArcPrison();
	/** Index : sa place dans FMap::Jails. bOpen : déjà ouverte dans la sauvegarde. */
	static AArcPrison* Spawn(UWorld* W, int32 Index, bool bOpen);
	/** Les modèles qu'elle montre, pour les charger d'avance. */
	static TArray<FString> Models();
	virtual void Tick(float DeltaSeconds) override;

	/** La cellule que ce héros peut ouvrir d'où il est ; nullptr : aucune. */
	static AArcPrison* Near(const AArcHero& H);
	/** Le bouton : ouvre la cellule. Faux s'il n'y en a pas ici. */
	static bool Press(const AArcHero& H);
	bool IsOpen() const { return bOpen; }
	/** Les prisonniers sont tous sortis. */
	bool IsEmpty() const;

private:
	struct FMan { FVector Home = FVector::ZeroVector, Out = FVector::ZeroVector; float Way = 0.f; float Wave = 0.f; };
	void Build();
	/** Les geôliers sont-ils battus ? */
	bool IsReady() const;

	UPROPERTY()
	TObjectPtr<USceneComponent> Hinge;

	UPROPERTY()
	TArray<TObjectPtr<USceneComponent>> Hooks;

	UPROPERTY()
	TArray<TObjectPtr<UArcModel>> Bodies;

	TArray<FMan> Men;
	int32 Jail = INDEX_NONE;
	bool bOpen = false;
	bool bSeen = false; // on voit dedans
	float Swing = 0.f;  // 0 fermée, 1 ouverte
	float Fear = 1.f;
	float Age = 0.f;
};
