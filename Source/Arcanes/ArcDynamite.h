// La dynamite des bandits : elle tombe, la mèche brûle, et on peut la renvoyer (ArcDynamiteCore.h pour les règles).
// Son vol ne dépend que de l'heure du serveur : chaque machine le calcule, sans suivre des positions envoyées par le réseau.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ArcDynamite.generated.h"

class AArcCharacterBase;
class AArcHero;
class UStaticMeshComponent;

USTRUCT()
struct FArcDynaVol
{
	GENERATED_BODY()

	UPROPERTY()
	FVector From = FVector::ZeroVector;

	UPROPERTY()
	FVector To = FVector::ZeroVector;

	UPROPERTY()
	double Start = 0.0;

	UPROPERTY()
	float Time = 0.5f;

	/** Heure de l'explosion ; 0 tant qu'elle n'est pas tombée. */
	UPROPERTY()
	double Boom = 0.0;

	/** Celui qui vient de la renvoyer, ou nullptr. */
	UPROPERTY()
	TObjectPtr<AArcHero> By = nullptr;

	UPROPERTY()
	uint8 Serial = 0; // change à chaque renvoi
};

UCLASS()
class ARCANES_API AArcDynamite : public AActor
{
	GENERATED_BODY()

public:
	AArcDynamite();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	/** Serveur : lancée de From, elle tombera à To. Damage : ce qu'elle fait aux héros si personne ne la renvoie. */
	static AArcDynamite* Throw(UWorld* W, const FVector& From, const FVector& To, AArcCharacterBase* Thrower, float Damage);
	/** Dynamites allumées en ce moment. */
	static int32 NumLive(const UWorld* W);
	/** Celle que ce héros peut renvoyer tout de suite, ou nullptr. */
	static AArcDynamite* Near(const AArcHero& H);
	/** Où elle ira. Aim : ce qu'il vise ; Prey : l'ennemi que la manette a choisi pour lui. */
	static FVector GoalFor(const AArcHero& H, const FVector& Aim, bool bPad, bool bSteering, const AArcCharacterBase* Prey);
	/** Serveur : ce héros la renvoie. */
	void Kick(AArcHero& H, const FVector& Goal);

	bool IsFlying() const;
	float SecondsLeft() const;
	FVector Where() const;
	/** Point du vol qu'elle ferait d'ici à Goal, K de 0 à 1 (dessin de la visée). */
	FVector PathTo(const FVector& Goal, float K) const;

private:
	UFUNCTION()
	void OnRep_Vol();

	void Land();
	void Explode();

	UPROPERTY(ReplicatedUsing = OnRep_Vol)
	FArcDynaVol Vol;

	UPROPERTY()
	TObjectPtr<USceneComponent> Turn;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Stick;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Spark;

	UPROPERTY()
	TObjectPtr<class UMaterialInstanceDynamic> Paint;

	TWeakObjectPtr<AArcCharacterBase> Thrower;
	float Damage = 0.f;
	bool bLanded = false;
	uint8 SeenSerial = 0;
	float Age = 0.f;
};
