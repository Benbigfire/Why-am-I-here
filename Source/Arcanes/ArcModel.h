// Corps en « pâte à modeler » : assemble les morceaux importés de Art/ (voir importer_unreal.py),
// les anime par le code et change l'expression du visage.
#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "ArcModel.generated.h"

class UArcHeroAnim;
class UStaticMesh;
class UStaticMeshComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;

enum class EArcFace : uint8
{
	Neutre,
	Attaque,
	Touche,
	Mort,
	Content,
	Peur,
	Count
};

/** Ce que le personnage est en train de faire, lu à chaque image. */
struct FArcPose
{
	float Speed = 0.f;       // vitesse horizontale (cm/s)
	float Back = 0.f;        // 0-1 : arme le coup
	float Strike = 0.f;      // 0-1 : frappe, puis revient à 0
	float Fly = 0.f;         // 0-1 : en vol (dragon)
	EArcFace Face = EArcFace::Neutre;
};

UCLASS()
class ARCANES_API UArcModel : public USceneComponent
{
	GENERATED_BODY()

public:
	/** Maillage importé, ou nullptr si Art/ n'a pas été importé. */
	static UStaticMesh* Mesh(const FString& Model, const FString& Piece);
	static UMaterialInterface* Clay();
	/** Charge en arrière-plan toutes les pièces d'un modèle qui servira plus tard ; elles restent prêtes tant que le résultat est gardé. */
	static TSharedPtr<struct FStreamableHandle> Preload(const TCHAR* Model);
	/** Morceaux connus d'un modèle : nom, articulation qui le porte, pivot dans le repère de celle-ci. */
	static void ForEachDef(const TCHAR* Model, TFunctionRef<void(const TCHAR* Piece, const TCHAR* Parent, const FVector& Pivot)> Fn);

	/** Assemble un modèle sous Parent. Renvoie nullptr s'il n'existe pas : l'appelant garde alors son ancien corps. */
	static UArcModel* Build(AActor* Owner, USceneComponent* Parent, const TCHAR* Model, float InScale = 1.f);

	void Animate(float Dt, const FArcPose& Pose);
	/** Vacillement des flammes (brasero). */
	void Flicker(float Time);
	void Clear();

	UStaticMeshComponent* Piece(const TCHAR* Name) const;
	/** Tourne ou déplace un morceau autour de son articulation, dans le repère du personnage (+X avant). */
	void Pose(const TCHAR* Name, const FRotator& Rot, const FVector& Offset = FVector::ZeroVector, const FVector& Scale = FVector::OneVector);

	/** La même chose dans le repère du maillage importé (+Y avant, +X à gauche), pour une animation calculée sur le modèle lui-même. */
	void PoseMesh(const TCHAR* Name, const FQuat& Rot, const FVector& Offset = FVector::ZeroVector, const FVector& Scale = FVector::OneVector);
	void SetFace(EArcFace F);

	/** Matière commune à tout le corps, et matière de l'arme (teinte de l'élément). */
	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> BodyMID;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> WeaponMID;

private:
	void PoseHero(float Dt);

	UPROPERTY()
	TMap<FName, TObjectPtr<UStaticMeshComponent>> Pieces;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMesh>> Faces;

	/** Animations propres aux héros ; vide pour les autres. */
	UPROPERTY()
	TObjectPtr<UArcHeroAnim> HeroAnim;

	TMap<FName, FVector> Pivots;
	bool bBigHead = false;   // héros jouable : tête agrandie (arc.TeteHeros)
	EArcFace Face = EArcFace::Count;
	float Stride = 0.f;
	float Walk = 0.f;
	float Age = 0.f;
	float Flap = 0.f;
	float Held = 0.f;        // temps écoulé depuis la dernière pose (stop motion)
	bool bStriking = false;
	float Air = 0.f;
	float Size = 1.f; // taille par rapport à un héros, pour l'ampleur des pas
};
