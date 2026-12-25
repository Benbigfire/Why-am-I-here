// Parures : chaque amélioration de sort se voit sur le corps du héros, et l'arme change de forme avec son élément.
// Les pièces viennent de Art/source/parures.py et portent le nom de l'amélioration (ArcUpgrades.cpp) : rien à déclarer ici
// pour une nouvelle amélioration, sauf si sa pièce doit bouger (table ParureMoves dans ArcParures.cpp).
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Components/StaticMeshComponent.h"
#include "ArcTypes.h"
#include "ArcParures.generated.h"

class UArcModel;
class UMaterialInstanceDynamic;
struct FArcKit;

/** Garde les parures d'un héros d'un corps à l'autre, pour savoir lesquelles viennent d'apparaître. */
UCLASS()
class ARCANES_API UArcParures : public UActorComponent
{
	GENERATED_BODY()

public:
	UArcParures();

	/** Habille un corps tout juste assemblé. Renvoie la matière des parures, à teinter avec le reste du corps. */
	static UMaterialInstanceDynamic* Dress(AActor* Owner, UArcModel* Model, FName ClassId, const FArcKit& Kit, const TArray<FName>& Upgrades, bool& bOutWeapon);

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	struct FPart
	{
		TWeakObjectPtr<UStaticMeshComponent> Mesh;
		FName Name;
		FVector Home = FVector::ZeroVector;
		float Age = 0.f;   // temps depuis l'apparition
		float Spin = 0.f;  // degrés par seconde autour du héros
		float Bob = 0.f;   // flotte, amplitude en cm
		float Flicker = 0.f;
	};

	void Animate(float Dt);
	UMaterialInstanceDynamic* Wear(UArcModel* Model, FName ClassId, const FArcKit& Kit, const TArray<FName>& Upgrades, bool& bOutWeapon);

	/**
	 * Tenue complète (Art/source/tenues.py) : le palier monte d'un cran par amélioration, ou toutes les trois cartes de dégâts, la couleur vient des sorts améliorés.
	 * Remplace la tête, le corps et le bouclier. Renvoie leur matière, ou nullptr si la classe n'a pas de tenue.
	 */
	UMaterialInstanceDynamic* WearTenue(UArcModel* Model, FName ClassId, const FArcKit& Kit, const TArray<FName>& Upgrades, bool bNews);

	TArray<FPart> Parts;
	int32 Tier = 0;
	FName HeadSpell;
	FName BodySpell;
	FName WornClass;
	EArcElement Element = EArcElement::None;
	float Size = 1.f;
	float Time = 0.f;
};
