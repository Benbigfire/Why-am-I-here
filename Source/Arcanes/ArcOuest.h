// La grande carte de l'Ouest, à l'écran : les décors d'un quartier arrivent quand le héros approche, et repartent derrière lui.
// Le plan est dans ArcOuestCore.h, le déroulement (caisses, ennemis, sauvegarde) dans ArcGameModeOuest.cpp.
// L'arène garde les murs et les obstacles de toute la carte. Ici : le relief (on marche dessus), et tout ce qui se voit.
// Un bâtiment se voit de dehors tant que le héros n'y est pas ; dedans, ses murs et son toit laissent la place à l'intérieur. S'il cache
// le héros ou un ennemi qui l'attaque, un rond s'ouvre autour d'eux (sans la matière M_ArgileFenetre, il s'aplatit au sol).
#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "ArcMapCore.h"
#include "ArcOuest.generated.h"

class AArcGameState;
class AArcHero;
class UMaterialInstanceDynamic;
class UStaticMesh;
class UStaticMeshComponent;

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
	void Settle(const FVector& At) { Stream(At, true); MoveHouses(At, 0.f, true); }
	/** Ce quartier est-il entièrement posé ? */
	bool IsUp(int32 Quarter) const { return Views.IsValidIndex(Quarter) && Views[Quarter].bDone; }

	/** Le héros est-il dans ce bâtiment (sa place dans FMap::Houses) ? Cache-t-il quelqu'un ? Est-il aplati pour cela ? */
	/** Une autre façade pour ce bâtiment (la tête du sage ouvre la bouche). */
	void SetFront(int32 House, const TCHAR* Model);
	bool IsInside(int32 House) const { return Homes.IsValidIndex(House) && Homes[House].bInside; }
	bool IsCovering(int32 House) const { return Homes.IsValidIndex(House) && Homes[House].Goal > 0.f; }
	bool IsFlat(int32 House) const { return !Window && IsCovering(House); }

	static const TCHAR* QuarterName(int32 Quarter);
	/** Ce nom gardé par la sauvegarde ; INDEX_NONE : inconnu. */
	static int32 QuarterOf(FName Id);
	/** Ce héros est-il au départ de la route du village, sans personne à ses trousses ? */
	static bool AtTrail(const AArcHero& H);
	/** Ce que dit le bandeau en haut de l'écran. */
	static FString Status(const AArcGameState& G, const FVector& Me);

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	void Stream(const FVector& Hero, bool bNow);
	void Ask(int32 Quarter);
	void Drop(int32 Quarter);
	/** Pose le lot suivant : toutes les copies d'un même modèle, ou les lampes. */
	void AddNext(int32 Quarter);

	/** Le relief, en morceaux : on marche dessus, et on n'en dessine que ce qui est à l'image. */
	void BuildLand();
	void BuildRivers();
	void BuildFronts();
	/** Les caves : un sol noir tout autour, deux lampes dans chacune. */
	void BuildCellars();
	/** Le héros vient de descendre dans cette cave, ou de remonter (-1). */
	void Descend(int32 Cellar);
	void MoveHouses(const FVector& At, float DeltaSeconds, bool bNow);
	/** Les bandits et les caisses d'un bâtiment ne se voient qu'une fois dedans. Les habitants et les prisonniers s'en chargent eux-mêmes. */
	void Veil();
	/** Pose l'intérieur de ce bâtiment, ou le retire. */
	void Furnish(int32 House, bool bFinish);
	void Empty(int32 House);
	/** Une forme instanciée par pièce du modèle, ajoutée à Parts. */
	void AddLot(const FString& Model, const TArray<FTransform>& Spots, TArray<TObjectPtr<USceneComponent>>& Parts, bool bShown = true);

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
	FVector LastAt = FVector::ZeroVector; // le héros à l'image d'avant : un grand saut est une téléportation, pas un retard
	/** Range ces objets par modèle, et demande les modèles. */
	static void Sort(FView& V, const std::vector<ArcMap::FItem>& Items);

	/** Un bâtiment. */
	struct FHome
	{
		FView In;          // son intérieur, qui n'existe que près de sa porte
		float Flat = 0.f;  // 1 : aplati
		float Goal = 0.f;
		float Hold = 0.f;  // reste aplati un instant : il ne clignote pas quand on longe son bord
		bool bInside = false;
	};
	TArray<FHome> Homes;
	float VeilWait = 0.f;

	/** Les ronds ouverts dans les bâtiments : le héros d'abord, puis trois ennemis au plus. */
	struct FHole { TWeakObjectPtr<AActor> Who; FVector At = FVector::ZeroVector; float Open = 0.f; bool bWanted = false; };
	FHole Holes[4];
	void Pierce(float DeltaSeconds, bool bNow);

	/** Le relief ; les façades, une par bâtiment, toujours là ; et ce qui est posé dedans. */
	UPROPERTY()
	TArray<TObjectPtr<class UProceduralMeshComponent>> Lands;

	UPROPERTY()
	TArray<TObjectPtr<class UInstancedStaticMeshComponent>> Rivers;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Fronts;

	/** Par cave : son sol noir, puis ses lampes. */
	UPROPERTY()
	TArray<FArcQuarterLook> Depths;
	int32 Below = INDEX_NONE;

	UPROPERTY()
	TArray<FArcQuarterLook> Rooms;

	UPROPERTY()
	TArray<FArcQuarterLook> Looks;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> Paint;

	/** La même, avec les ronds ; vide si la matière n'est pas importée. */
	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> Window;
};
