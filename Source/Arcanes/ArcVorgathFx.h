// Le souffle de Vorgath à l'écran : l'annonce au sol, puis un seul jet continu de la gueule jusqu'aux dalles.
// Tout est calculé par ArcVorgathCore ; ici on pose les pièces. Local à chaque joueur, jamais répliqué.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ArcVorgathCore.h"
#include "ArcVorgathFx.generated.h"

class AArcBossDragon;
class AArcFx;
class UInstancedStaticMeshComponent;
class UPointLightComponent;

UCLASS()
class ARCANES_API AArcDragonBreath : public AActor
{
	GENERATED_BODY()

public:
	AArcDragonBreath();
	virtual void Tick(float DeltaSeconds) override;

	/** FireAt : heure du serveur où le feu commence. */
	static AArcDragonBreath* Start(AArcBossDragon* Dragon, const ArcVorgath::FBreath& Breath, double FireAt);
	/** Il a été interrompu : l'annonce et le feu disparaissent. */
	void Stop();

	/** Pose une annonce au sol, dans la couleur du danger. Late : retard du réseau, en secondes. bSettled : elle en remplace une autre, sans réapparaître. */
	static AArcFx* Show(UWorld* World, const FVector& Origin, const std::vector<ArcVorgath::FMark>& Marks, float Late = 0.f, bool bSettled = false);

private:
	UInstancedStaticMeshComponent* Pieces(const TCHAR* Piece, const FLinearColor& Color, float Glow);

	UPROPERTY()
	TObjectPtr<USceneComponent> Root;

	/** Une série par sorte de morceau (ArcVorgath::EPuff). */
	UPROPERTY()
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> Series;

	UPROPERTY()
	TObjectPtr<UPointLightComponent> Light;

	UPROPERTY()
	TObjectPtr<AArcFx> Warning;

	TWeakObjectPtr<AArcBossDragon> Dragon;
	ArcVorgath::FBreath Breath;
	double FireTime = 0.0;
	float NextRoar = 0.f;
	std::vector<ArcVorgath::FPuff> Puffs;
	TArray<FTransform> Batch[int32(ArcVorgath::EPuff::Nombre)];
};
