// Le corps du sage : ses gestes, sa langue molle, sa boucane, ses ronds, l'anneau qui tourne autour de lui et sa bave.
// Les mouvements sont dans ArcSageCore.h (film et contrôle sans Unreal : Outils/ApercuSage, Outils/VerifSage) ; ici, on les pose sur le modèle.
#pragma once

#include "CoreMinimal.h"
#include "ArcSageCore.h"
#include "Components/ActorComponent.h"
#include "ArcSageCorps.generated.h"

class UArcModel;
class UProceduralMeshComponent;

UCLASS()
class ARCANES_API UArcSageCorps : public UActorComponent
{
	GENERATED_BODY()

public:
	/** Body : le modèle sage_plant déjà assemblé. Nul si c'en est un autre. */
	static UArcSageCorps* Wear(UArcModel* Body);
	/** À chaque image. bSpeaks : il parle, son visage s'éclaire. */
	void Play(float DeltaSeconds, bool bSpeaks);

private:
	UProceduralMeshComponent* Sheet(USceneComponent* Under);
	void Draw(UProceduralMeshComponent& On, int32 Section, const ArcSage::FMesh& M, bool bSameFaces);

	UPROPERTY()
	TObjectPtr<UArcModel> Body;

	UPROPERTY()
	TObjectPtr<UProceduralMeshComponent> Tongue;

	/** Boucane, ronds, anneau : trois sections aux faces toujours pareilles. */
	UPROPERTY()
	TObjectPtr<UProceduralMeshComponent> Smoke;

	UPROPERTY()
	TObjectPtr<UProceduralMeshComponent> Drool;

	ArcSage::FReglages Tuning;
	ArcSage::FOs Bones;
	float Time = 0.f;
};
