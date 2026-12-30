// Les passants de la grande carte : quelques habitants de la banque (ArcPassantCore.h), un de chaque, toujours recyclés autour du héros.
// Un décor vivant, seul et hors ligne : ni vie, ni sauvegarde, ni collision. Toute attaque qui brise une caisse les envoie rouler ; ils se relèvent.
#pragma once

#include "CoreMinimal.h"
#include "ArcPassantCore.h"
#include "Components/ActorComponent.h"
#include "ArcPassants.generated.h"

class UArcModel;
class USceneComponent;
struct FStreamableHandle;

UCLASS()
class ARCANES_API UArcPassants : public UActorComponent
{
	GENERATED_BODY()

public:
	UArcPassants();
	/** À appeler par l'arène quand elle construit la grande carte. */
	static UArcPassants* Build(AActor* Arena);
	static UArcPassants* Get(const UWorld* W);

	/** Une attaque a touché ce rond, ou seulement la part de ce rond tournée vers Dir (comme AArcCasse::Smash). Rend le nombre de passants projetés. */
	static int32 Strike(const UWorld* W, const FVector& At, float Radius, const FVector& Dir = FVector::ZeroVector, float CosHalf = -1.f);
	/** La même chose tout le long d'un trajet. */
	static int32 StrikeLine(const UWorld* W, const FVector& From, const FVector& To, float Radius);

	/** Pour les essais : combien sont là, et l'état de l'un d'eux. */
	int32 Num() const;
	const ArcPassant::FWalker* Any() const;

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	struct FOne
	{
		ArcPassant::FWalker Me;
		TSharedPtr<FStreamableHandle> Wait; // garde son modèle prêt
		bool bAsked = false;
		bool bTried = false;                // modèle absent : on n'essaie plus
		bool bHere = false;
	};
	TArray<FOne> All;

	UPROPERTY()
	TArray<TObjectPtr<USceneComponent>> Hooks;

	UPROPERTY()
	TArray<TObjectPtr<UArcModel>> Models;

	void Hurl(int32 i, const FVector& Dir);
	void Show(int32 i, bool bShow);
	void Dress(int32 i);
	void Pose(int32 i, float Dt);
	/** Lui trouve une place. bFresh : le héros vient d'arriver, même à l'image. */
	bool Bring(int32 i, const FVector& Hero, bool bFresh);

	ArcPassant::FRng Rng{ 20301 };
	FVector Last = FVector(1e9, 0, 0);
	float Fresh = 0.f; // temps qui reste pour peupler les rues d'un coup
	float Time = 0.f;
};
