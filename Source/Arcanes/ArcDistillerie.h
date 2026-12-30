// La distillerie à bonbons, ce qui y bouge : la façade qui se soulève quand on entre, le chaudron, les nuages de la cheminée,
// le petit sorcier pris en otage, et les bonbons par terre. Plan et mouvements : ArcDistillerieCore.h. La porte est un AArcCasse, les
// bandits un camp de la grande carte (ArcGameModeOuest.cpp) : tout cela vient du même appel, ArcDistillerie::Lay.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ArcDistillerie.generated.h"

class AArcBonbon;
class AArcHabitant;
class UArcModel;

UCLASS()
class ARCANES_API AArcDistillerie : public AActor
{
	GENERATED_BODY()

public:
	AArcDistillerie();
	/** Index : sa place dans FMap::Distils. bFree : le sorcier est déjà libre. Taken : bonbons déjà mangés, un bit chacun. */
	static AArcDistillerie* Spawn(UWorld* W, int32 Index, bool bFree, int32 Taken);
	/** Les modèles qu'elle montre, pour les charger d'avance. */
	static TArray<const TCHAR*> Models();
	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

	/** Les bandits sont tombés : la chaîne casse, il saute de joie, lance un bonbon, et on peut lui parler. */
	void Free();
	/** Bonbons mangés, un bit chacun. */
	int32 GetTaken() const { return Taken; }
	/** Ce point est-il dans la pièce ? */
	bool Holds(const FVector& P) const;

private:
	void Build();
	USceneComponent* Hook(USceneComponent* Under, const FVector& At, float Yaw);
	void Sweet(int32 I, const FVector* From = nullptr);
	void PoseHostage(float Dt);

	UPROPERTY()
	TObjectPtr<USceneComponent> Room; // tout ce qui bouge dedans, visible seulement quand on y est

	UPROPERTY()
	TObjectPtr<USceneComponent> Jumps; // le sorcier

	UPROPERTY()
	TObjectPtr<UArcModel> Hostage;

	UPROPERTY()
	TObjectPtr<UArcModel> Cauldron;

	UPROPERTY()
	TObjectPtr<UArcModel> Press;

	UPROPERTY()
	TObjectPtr<UArcModel> Ball;

	UPROPERTY()
	TObjectPtr<UArcModel> Still;

	UPROPERTY()
	TArray<TObjectPtr<USceneComponent>> Clouds;

	TWeakObjectPtr<AArcHabitant> Friend; // le même, une fois libre
	TWeakObjectPtr<AArcBonbon> Sweets[3];
	int32 Taken = 0;
	bool bFree = false;
	float Since = 0.f; // depuis qu'il est libre
	int32 House = INDEX_NONE; // sa place dans FMap::Houses
	bool bOpen = false; // on voit dedans
	bool bFlat = false; // aplatie, pour montrer le héros derrière
	float Age = 0.f;
	float PoseWait = 0.f;
};
