// Le bonbon magique : ramassé par terre, il rend le héros multicolore, rapide et intouchable pendant quelques secondes ; ce qu'il
// frôle s'envole. Réglages : ArcBonbonCore.h. Couleur : matière M_Sucre (Art/importer_sucre.py, Art/source/sucre.hlsl) ; pas encore
// importée, tout le corps glisse d'une couleur à l'autre.
//
// En poser un n'importe où : AArcBonbon::Spawn(monde, point du sol).
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameFramework/Actor.h"
#include "ArcBonbon.generated.h"

class AArcCharacterBase;
class AArcHero;
class UArcModel;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class UStaticMeshComponent;

/** Sur chaque héros : l'effet du bonbon, éteint le reste du temps. */
UCLASS()
class ARCANES_API UArcSucre : public UActorComponent
{
	GENERATED_BODY()

public:
	UArcSucre();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* Tick) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

	/** Serveur : il vient d'en manger un. */
	void Eat();
	bool IsOn() const;
	/** 0 à 1, en fondu au début et à la fin. */
	float GetForce() const;
	float MoveScale() const;

private:
	AArcHero* Hero() const;
	void Bump();
	/** Met la matière sucrée sur tout le corps, et sur ce qui s'y est ajouté depuis. */
	void Dress();
	void Undress();
	void Trail(float Dt);

	UPROPERTY(Replicated)
	double From = -1000.0; // heure serveur du dernier bonbon

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> Candy;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Crumbs;

	UPROPERTY()
	TArray<TObjectPtr<UMaterialInstanceDynamic>> CrumbPaint;

	UPROPERTY()
	TObjectPtr<UPointLightComponent> Light;

	/** Ce que chaque morceau portait avant. */
	UPROPERTY()
	TMap<TObjectPtr<UStaticMeshComponent>, TObjectPtr<UMaterialInstanceDynamic>> Before;

	TMap<TWeakObjectPtr<AArcCharacterBase>, double> Bumped;
	TWeakObjectPtr<UArcModel> Grown;
	FVector GrownFrom = FVector::OneVector;
	TArray<FVector> CrumbAt;
	TArray<float> CrumbAge;
	int32 NextCrumb = 0;
	float CrumbWait = 0.f;
	float LookAgain = 0.f;
	bool bWas = false;
	bool bReal = false; // M_Sucre est importée
};

/** Le bonbon par terre. */
UCLASS()
class ARCANES_API AArcBonbon : public AActor
{
	GENERATED_BODY()

public:
	AArcBonbon();
	/** Serveur. Ground : le sol dessous. From : s'il est lancé de là, il y vole d'abord. */
	static AArcBonbon* Spawn(UWorld* W, const FVector& Ground, const FVector* From = nullptr);
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	/** Mangé : l'acteur disparaît juste après. */
	bool IsEaten() const { return bEaten; }

private:
	UPROPERTY()
	TObjectPtr<USceneComponent> Gem;

	UPROPERTY()
	TObjectPtr<UArcModel> Body;

	UPROPERTY()
	TObjectPtr<UPointLightComponent> Light;

	FVector Tossed = FVector::ZeroVector;
	bool bTossed = false;
	bool bEaten = false;
	float Age = 0.f;
};
