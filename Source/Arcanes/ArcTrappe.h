// Une cave de la grande carte (ArcMap::FCellar) : la trappe cachée dans le plancher d'un bâtiment, et l'échelle, juste dessous, qui en remonte.
// Fermée, la trappe se confond avec le parquet et rien ne la signale de loin : il faut s'en approcher pour que le bouton apparaisse.
// Une fois ouverte, un anneau de fer la rappelle ; la sauvegarde s'en souvient. En poser une : FPlanner::Under (ArcOuestCore.h).
// La cave est une pièce posée loin de la ville : on y passe pendant un court noir. Seulement seul et hors ligne, comme toute la grande carte.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ArcTrappe.generated.h"

class AArcHero;

UCLASS()
class ARCANES_API AArcTrappe : public AActor
{
	GENERATED_BODY()

public:
	AArcTrappe();
	/** Index : sa place dans FMap::Cellars. bKnown : déjà ouverte dans la sauvegarde. */
	static AArcTrappe* Spawn(UWorld* W, int32 Index, bool bKnown);
	static TArray<FString> Models();
	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

	/** La trappe ou l'échelle que ce héros peut prendre d'où il est ; nullptr : aucune. */
	static AArcTrappe* Near(const AArcHero& H);
	/** Le bouton. Faux s'il n'y a rien ici. */
	static bool Press(AArcHero& H);
	/** Où l'écrire, et quoi. */
	FVector Label(const AArcHero& H) const;
	const TCHAR* Verb(const AArcHero& H) const;
	bool IsKnown() const { return bKnown; }
	bool IsMoving() const { return Step != EStep::Rest; }

private:
	enum class EStep : uint8 { Rest, Lift, Dark, Land };
	void Build();
	bool IsBelow(const AArcHero& H) const;
	void Cross(AArcHero& H);
	void Fade(float From, float To, float Time) const;

	UPROPERTY()
	TObjectPtr<USceneComponent> Hinge;

	/** Ce qui ne se voit que le volet levé. */
	UPROPERTY()
	TObjectPtr<USceneComponent> Hole;

	UPROPERTY()
	TObjectPtr<USceneComponent> Ring;

	TWeakObjectPtr<AArcHero> Who;
	int32 Cellar = INDEX_NONE;
	EStep Step = EStep::Rest;
	float Left = 0.f;  // de cette étape
	float Swing = 0.f; // 0 fermée, 1 levée
	bool bDown = false; // on descend
	bool bKnown = false;
	bool bSeen = true;
};
