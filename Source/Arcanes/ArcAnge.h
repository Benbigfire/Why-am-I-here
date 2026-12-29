// L'ange gardien du clerc : une petite figurine ailée qui flotte derrière son épaule. Il soigne le plus blessé des alliés,
// et quand tout le monde va bien, il tire sur l'ennemi le plus proche. Chaque machine calcule sa place à partir du héros.
#pragma once

#include "CoreMinimal.h"
#include "ArcAbilities.h"
#include "GameFramework/Actor.h"
#include "ArcAnge.generated.h"

class AArcHero;
class UStaticMeshComponent;

UCLASS()
class ARCANES_API AArcAnge : public AActor
{
	GENERATED_BODY()

public:
	AArcAnge();

	/** Serveur : appelle les anges décrits par ce sort ; ceux du lancer précédent s'en vont. */
	static void Call(AArcHero& H, const FArcAbility& A);

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	/** Un allié sous cette part de sa vie passe avant les ennemis. */
	static constexpr float HurtBelow = 0.8f;

private:
	FVector Place(const AArcHero& H) const;
	/** Un geste (serveur) : un soin ou un tir. Faux s'il n'y a rien à faire. */
	bool Act(AArcHero& H);

	UPROPERTY()
	TObjectPtr<USceneComponent> Look;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Wings;

	/** 0 : au-dessus de l'épaule droite, 1 : de la gauche. */
	UPROPERTY(Replicated)
	uint8 Side = 0;

	UPROPERTY(Replicated)
	FLinearColor Color = FLinearColor::White;

	FArcAbility Ability; // serveur
	float Next = 0.5f;
	float Age = 0.f;
};
