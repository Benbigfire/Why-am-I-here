// L'empreinte : dans l'Ouest, à côté d'un cactus, d'un piano, d'une éolienne..., le héros lance trois boules de sa pâte dessus. Elle en prend la
// forme et revient dans sa main : c'est une arme. Une seule par objet. Les objets et ce que chacun donne : ArcTable::MoldFrom et Molded (ArcTableTirer.cpp).
//
//   UArcEmpreintes* E = UArcEmpreintes::Get(this);   if (E && E->Press(*Hero)) return;
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Subsystems/WorldSubsystem.h"
#include "ArcEmpreinte.generated.h"

class AArcHero;
class UStaticMesh;
class UStaticMeshComponent;

/** La pâte qui part, prend la forme, et revient. */
UCLASS()
class ARCANES_API AArcEmpreinte : public AActor
{
	GENERATED_BODY()

public:
	AArcEmpreinte();
	static AArcEmpreinte* Throw(AArcHero& H, int32 InMold, int32 InColor, const FVector& Top);
	virtual void Tick(float DeltaSeconds) override;

private:
	void Give(AArcHero& H);

	UPROPERTY()
	TObjectPtr<USceneComponent> Turning;

	UPROPERTY()
	TObjectPtr<UStaticMesh> BallMesh;

	UPROPERTY()
	TObjectPtr<UStaticMesh> ArmMesh;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Ball;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Arm;

	TWeakObjectPtr<AArcHero> Who;
	FVector From = FVector::ZeroVector, To = FVector::ZeroVector;
	int32 Mold = 0, Color = 0;
	float Age = 0.f, Size = 1.f;
	bool bTouched = false;
};

UCLASS()
class ARCANES_API UArcEmpreintes : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	struct FSpot
	{
		int32 Mold = 0;
		FVector P = FVector::ZeroVector; // son pied
		float Reach = 0.f;               // du milieu de l'objet au héros
		int32 House = INDEX_NONE;        // sa place dans FMap::Houses ; INDEX_NONE : dehors
	};

	static UArcEmpreintes* Get(const UObject* Context);
	/** L'objet dont il peut prendre l'empreinte ici, arrêté et hors combat. Nul : rien, ou il a déjà cette arme. */
	const FSpot* Near(const AArcHero& H) const;
	/** Assez de pâte d'une couleur : laquelle. INDEX_NONE : non. */
	static int32 ColorOf(const AArcHero& H);
	static bool HasRoom(const AArcHero& H);
	/** Le bouton. Faux : rien à faire ici, il garde son rôle habituel. */
	bool Press(AArcHero& H);
	/** Tous les objets de l'Ouest (essais). */
	const TArray<FSpot>& All() const;

private:
	mutable TArray<FSpot> Spots;
	TWeakObjectPtr<AArcEmpreinte> Flying;
};
