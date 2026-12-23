// Relie les animations des héros (ArcHeroPose) au jeu : observe le héros à chaque image, devine les gestes
// à jouer (sort lancé, coup reçu, roulade, niveau gagné, mort...) et donne la pose de chaque morceau à UArcModel.
// Le composant reste sur le héros quand son corps est reconstruit (nouvel équipement) : le geste en cours continue.
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ArcHeroPose.h"
#include "ArcHeroAnim.generated.h"

class AArcHero;
struct FArcPose;

struct FArcHeroPiece
{
	const TCHAR* Name = nullptr;
	FRotator Rot = FRotator::ZeroRotator;     // repère du héros : +X avant, +Y droite
	FVector Offset = FVector::ZeroVector;
	FVector Scale = FVector::OneVector;       // axes du maillage importé
};

UCLASS()
class ARCANES_API UArcHeroAnim : public UActorComponent
{
	GENERATED_BODY()

public:
	/** Le composant du héros, créé au besoin. nullptr pour les autres personnages. */
	static UArcHeroAnim* For(AActor* Owner, const TCHAR* Model);

	/** À chaque image. Vrai si un geste vient de partir : en stop motion, il faut alors une nouvelle pose tout de suite. */
	bool Watch(float Dt, const FArcPose& Pose);
	/** Avance de Dt secondes et calcule la pose. */
	const TArray<FArcHeroPiece>& Evaluate(float Dt);
	/** Expression voulue, dans l'ordre de EArcFace. */
	int32 GetFace() const { return Face; }

	/** Joue un geste par son identifiant (« victoire », « cri »...). */
	bool Play(const FString& Id);
	/** Vrai une fois par pied posé, pour caler le bruit de pas. */
	bool ConsumeStep() { return Animator.ConsumeStep(); }

private:
	ArcHeroPose::FAnimator Animator;
	ArcHeroPose::FInput Input;
	TArray<FArcHeroPiece> Pieces;
	FString ModelName;
	TArray<float> LastCooldowns;
	float LastHealth = -1.f;
	float LastYaw = 0.f;
	float SinceCast = 10.f;
	float SinceDodge = 10.f;
	int32 LastLevel = 0;
	int32 Face = 0;
	bool bWasStriking = false;
};
