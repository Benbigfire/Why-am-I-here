// Vitrine de contrôle (-ArcVitrine sur la ligne de commande) : aligne tous les modèles devant la caméra,
// les fait marcher et frapper, montre les deux boss, puis une vraie mêlée avec la caméra du jeu.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ArcShowroom.generated.h"

class AArcPlayerController;
class ACameraActor;
class UArcModel;

UCLASS()
class ARCANES_API AArcShowroom : public AActor
{
	GENERATED_BODY()

public:
	AArcShowroom();
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY()
	TObjectPtr<AArcPlayerController> PC;

private:
	void Put(const TCHAR* Name, const FVector& At, float Scale = 1.f);
	void Look(const FVector& From, const FVector& To, float Fov);

	UPROPERTY()
	TArray<TObjectPtr<UArcModel>> Models;

	UPROPERTY()
	TObjectPtr<ACameraActor> Cam;

	float Time = 0.f;
	int32 Beat = -1;
	int32 RuleStep = 0;
	bool bDouseSeen = false;
	void CheckRules(const class AArcHero* H);
	UPROPERTY()
	TObjectPtr<class AArcMonster> Wisp;
	int32 Stage = -1;
};
