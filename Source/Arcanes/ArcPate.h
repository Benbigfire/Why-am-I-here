// La pâte par terre et ce qu'on en construit. Mesures, mouvements et emplacements : ArcPateCore.h. Le sac : ArcSac.h.
//
//   AArcPate::Drop(monde, endroit, ArcPate::Orange, 2);           deux boules sautent là, puis vont dans le sac du héros proche
//   AArcCasse::SpawnClay(monde, sol, { ArcPate::Grise, ... }, true);   un reste de pâte à briser (ArcCasse.h)
//   AArcOuvrage::Spawn(monde, plan de l'ouvrage, déjà construit);  un tas qui devient un pont
//
// Tout est dessiné en groupe : quatre dessins au plus pour toutes les boules au sol, et autant par ouvrage.
// Seul et hors ligne seulement.
#pragma once

#include "CoreMinimal.h"
#include "ArcPateCore.h"
#include "GameFramework/Actor.h"
#include "ArcPate.generated.h"

class AArcHero;
class UBoxComponent;
class UInstancedStaticMeshComponent;

namespace ArcPate
{
	inline FLinearColor Color(int32 C) { const FRgb& T = Tint[C < 0 || C >= Colors ? 0 : C]; return FLinearColor(T.R, T.G, T.B); }
	/** Un groupe de bosses d'une couleur, sans collision. Place chacune avec Set, puis Show. */
	ARCANES_API UInstancedStaticMeshComponent* Group(AActor* Owner, USceneComponent* Parent, int32 C, bool bShadow);
	/** La place d'une bosse, dans le repère du groupe. */
	ARCANES_API FTransform Place(const FLump& L);
	/** Met exactement ces bosses dans le groupe. */
	ARCANES_API void Show(UInstancedStaticMeshComponent* Group, const TArray<FTransform>& At);
}

/** Toutes les boules au sol, dans un seul acteur. */
UCLASS()
class ARCANES_API AArcPate : public AActor
{
	GENERATED_BODY()

public:
	AArcPate();
	virtual void Tick(float DeltaSeconds) override;

	/** Des boules sautent de cet endroit. Dir : le sens du coup, s'il y en a un. */
	static void Drop(UWorld* W, const FVector& At, int32 Color, int32 Num = 1, const FVector& Dir = FVector::ZeroVector);
	/** Combien attendent par terre, celles qui volent comprises. */
	static int32 Loose(const UWorld* W);
	/** La boule posée la plus proche, à moins de Range. */
	static bool NearestBall(const UWorld* W, const FVector& At, float Range, FVector& Out);
	/** Lance vers le héros la boule qui est là, s'il a de la place. */
	static void Fetch(const UWorld* W, const FVector& At);
	/** Retire tout ce qui traîne. */
	static void Clear(const UWorld* W);

private:
	static AArcPate* Of(const UWorld* W);
	void Draw();

	TArray<ArcPate::FBall> Balls;
	bool bFull = false; // on a déjà dit que le sac est plein

	UPROPERTY()
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> Groups;
};

/** Un tas de pâte qui devient un pont quand on maintient le bouton de la roulade. */
UCLASS()
class ARCANES_API AArcOuvrage : public AActor
{
	GENERATED_BODY()

public:
	AArcOuvrage();
	virtual void Tick(float DeltaSeconds) override;

	static AArcOuvrage* Spawn(UWorld* W, const ArcPate::FWork& Plan, bool bBuilt);
	/** Celui que ce héros peut construire d'ici ; nul pendant un combat. */
	static AArcOuvrage* Near(const AArcHero& H);
	/** Le bouton. Faux : rien à construire ici, il garde son rôle habituel. */
	static bool Press(const AArcHero& H);
	static void Release(const UWorld* W);

	bool IsBuilt() const { return Build.bDone; }
	bool IsHeld() const { return Build.bHeld; }
	float GetPart() const { return Build.Part(Plan.Num); }
	/** Au-dessus du tas : l'étiquette part de là. */
	FVector GetTop() const { return FVector(Plan.Pile.X, Plan.Pile.Y, Plan.Pile.Z + 165.f); }

private:
	void Draw();

	ArcPate::FWork Plan;
	ArcPate::FBuild Build;
	float Age = 0.f;

	UPROPERTY()
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> Groups;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Dots; // les pointillés, là où ira le pont

	UPROPERTY()
	TObjectPtr<UBoxComponent> Deck;
};
