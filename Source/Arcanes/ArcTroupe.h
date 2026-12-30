// Ceux qu'on surprend en entrant dans un bâtiment du village : les clients du saloon, les bandits du poste et de la banque.
// Un décor vivant, propre à chaque joueur, qui suit AArcGameState::VillageScene. Quand le combat commence, le serveur met un vrai
// ennemi à la place de chacun (AArcGameMode::RiseFromCast) et celui d'ici disparaît (VillageRisen).
// Les places sont dans ArcVillageCore.h (FMap::Cast), les gestes dans ArcTroupeCore.h.
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ArcTroupe.generated.h"

class AArcGameState;
class UArcModel;
class USceneComponent;

UCLASS()
class ARCANES_API UArcTroupe : public UActorComponent
{
	GENERATED_BODY()

public:
	UArcTroupe();
	/** À appeler par l'arène avant qu'elle ne range ses objets par salle. */
	static void Build(AActor* Arena);

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	struct FPlayer
	{
		int32 Cast = 0;       // sa place dans FMap::Cast
		float Phase = 0.f;    // ses gestes ne tombent jamais avec ceux du voisin
		float Late = 0.f;     // il nous remarque un peu après les autres
		float Stare = 0.f;
		float Gaze = 0.f;
		bool bFree = false;   // les mains libres : son arme est cachée
		bool bShown = true;
	};

	USceneComponent* Hook(USceneComponent* Under, const FVector& At, float Yaw);
	/** Un accessoire dans la main d'un personnage. At : dans le repère du modèle (+X à sa gauche, +Y devant lui). */
	void Hold(UArcModel& Body, const TCHAR* Hand, const TCHAR* Model, const FVector& At);
	void Chatter(const AArcGameState& GS, float Dt);

	TArray<FPlayer> Players;

	UPROPERTY()
	TArray<TObjectPtr<USceneComponent>> Hooks;

	UPROPERTY()
	TArray<TObjectPtr<UArcModel>> Models;

	float Time = 0.f;
	float Seen = -1.f;    // depuis qu'ils nous ont vus ; < 0 : pas encore
	float NextWord = 0.f, NextSnore = 1.f;
};
