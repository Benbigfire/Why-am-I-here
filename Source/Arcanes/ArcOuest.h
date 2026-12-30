// La grande carte de l'Ouest, à l'écran : les décors d'un quartier arrivent quand le héros approche, et repartent derrière lui.
// Le plan est dans ArcOuestCore.h, le déroulement (caisses, ennemis, sauvegarde) dans ArcGameModeOuest.cpp.
// L'arène garde le sol, les murs et les obstacles de toute la carte : ici, seulement ce qui se voit.
#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "ArcOuest.generated.h"

class AArcGameState;
class UMaterialInstanceDynamic;
class UStaticMesh;

/** Ce qui est posé pour un quartier. */
USTRUCT()
struct FArcQuarterLook
{
	GENERATED_BODY()

	UPROPERTY()
	TArray<TObjectPtr<USceneComponent>> Parts;
};

UCLASS()
class ARCANES_API UArcOuest : public USceneComponent
{
	GENERATED_BODY()

public:
	UArcOuest();
	/** À appeler par l'arène quand elle construit cette carte. */
	static UArcOuest* Build(AActor* Arena);
	static UArcOuest* Get(const UWorld* W);
	/** Le héros vient d'être posé là : tout ce qui est autour est construit avant l'image suivante. */
	void Settle(const FVector& At) { Stream(At, true); }
	/** Ce quartier est-il entièrement posé ? */
	bool IsUp(int32 Quarter) const { return Views.IsValidIndex(Quarter) && Views[Quarter].bDone; }

	static const TCHAR* QuarterName(int32 Quarter);
	/** Ce nom gardé par la sauvegarde ; INDEX_NONE : inconnu. */
	static int32 QuarterOf(FName Id);
	/** Ce que dit le bandeau en haut de l'écran. */
	static FString Status(const AArcGameState& G, const FVector& Me);

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	void Stream(const FVector& At, bool bNow);
	void Ask(int32 Quarter);
	void Drop(int32 Quarter);
	/** Pose le lot suivant : toutes les copies d'un même modèle, ou les lampes. */
	void AddNext(int32 Quarter);

	struct FLot
	{
		FString Model;
		TArray<FTransform> At;
	};
	struct FView
	{
		TArray<FLot> Lots;
		TArray<TSharedPtr<struct FStreamableHandle>> Wait; // gardés tant que le quartier est là
		int32 Next = 0;
		bool bAsked = false;
		bool bDone = false;
	};
	TArray<FView> Views;

	UPROPERTY()
	TArray<FArcQuarterLook> Looks;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> Paint;
};
