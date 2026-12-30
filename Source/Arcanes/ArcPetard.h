// La dynamite du pistolero : lancée au réticule, elle éclate sur le premier ennemi touché, ou peu après être tombée.
// Ses améliorations : petits bâtons après l'explosion, collante, détonateur, ardente (ArcUpgrades.cpp, « dynamite »).
// Celle des bandits, que l'on renvoie, est AArcDynamite. Comme elle, son vol ne dépend que de l'heure du serveur.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ArcAbilities.h"
#include "ArcPetard.generated.h"

class AArcCharacterBase;
class AArcHero;
class UStaticMeshComponent;

USTRUCT()
struct FArcPetardVol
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

	/** Heure de l'explosion ; 0 tant qu'elle vole. */
	UPROPERTY()
	double Boom = 0.0;

	/** L'ennemi où elle est collée ; To est alors sa place par rapport à lui. */
	UPROPERTY()
	TObjectPtr<AArcCharacterBase> Stuck = nullptr;
};

UCLASS()
class ARCANES_API AArcPetard : public AActor
{
	GENERATED_BODY()

public:
	AArcPetard();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	/** Serveur : bSmall pour les petits bâtons, qui n'en lancent pas d'autres. */
	static AArcPetard* Throw(AArcHero& By, const FArcAbility& A, const FVector& From, const FVector& To, bool bInSmall = false);
	/** Celle de ce héros qui attend son signal, ou nullptr. */
	static AArcPetard* Waiting(const AArcHero& H);
	/** Serveur : le signal. */
	static void BlowAll(const AArcHero& H);

	FVector Where() const;
	/** Un ennemi de ce héros est à portée de l'explosion. */
	bool HasPrey(const AArcHero& H) const;

private:
	bool IsFlying() const;
	void Rest(double Fuse);
	void Explode();

	UPROPERTY(Replicated)
	FArcPetardVol Vol;

	UPROPERTY(Replicated)
	float Radius = 220.f;

	UPROPERTY(Replicated)
	FLinearColor Glow = FLinearColor::White;

	UPROPERTY(Replicated)
	bool bSmall = false;

	UPROPERTY(Replicated)
	bool bRemote = false;

	UPROPERTY()
	TObjectPtr<USceneComponent> Turn;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Stick;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Spark;

	UPROPERTY()
	TObjectPtr<class UMaterialInstanceDynamic> Paint;

	FArcAbility Ability; // serveur
	float Age = 0.f;
	bool bHeld = false;                  // elle était collée à quelqu'un...
	FVector LastAt = FVector::ZeroVector; // ... et se trouvait là
};
