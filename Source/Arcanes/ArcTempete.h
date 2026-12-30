// Les tempêtes de sable de l'Ouest (village, train, grande carte), à l'écran et à l'oreille.
// Le serveur décide de l'heure et de la force (AArcGameState::Storm) ; le reste est local à chaque joueur.
// Rien à appeler depuis un niveau : les tempêtes viennent seules dès qu'on est dans l'Ouest. Pour en lancer une : UArcTempete::Launch.
// Les nombres sont dans ArcTempeteCore.h. Sans Art/importer_tempete.py, pas de brouillard ; sans importer_sons.py, pas de son.
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "ArcTempeteCore.h"
#include "ArcTempete.generated.h"

class AArcGameState;
class UAudioComponent;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UPostProcessComponent;

/** La tempête en cours, répliquée par AArcGameState. */
USTRUCT()
struct FArcStorm
{
	GENERATED_BODY()

	/** ArcTempete::EKind */
	UPROPERTY()
	uint8 Kind = 0;

	UPROPERTY()
	bool bQuick = false;

	UPROPERTY()
	float Life = 0.f;

	/** Heure du serveur où elle a commencé. */
	UPROPERTY()
	double Began = 0.0;
};

UCLASS()
class ARCANES_API UArcTempete : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	/** Est-on dans un lieu où le sable peut se lever ? */
	static bool CanBlow();
	/** Serveur : lance une tempête (ArcTempete::EKind), ou fait retomber celle qui souffle avec None. Seconds <= 0 : une durée au hasard. Faux hors de l'Ouest. */
	static bool Launch(UWorld* W, int32 Kind, float Seconds = 0.f, bool bQuick = false);
	/** Menu Debug et console : « moderee », « grosse », « stop », ou vide pour la suivante des trois. */
	static bool Debug(UWorld* W, const FString& Which);
	/** Ce que fera Debug sans argument. */
	static const TCHAR* DebugNext(const UWorld* W);

	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual void Deinitialize() override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	/** Un grain : il vole vers Aim, frappe un mur ou passe, puis rebondit et retombe. */
	struct FGrain
	{
		FVector At = FVector::ZeroVector, Speed = FVector::ZeroVector, Wall = FVector::ZeroVector;
		float Left = 0.f;      // secondes avant le mur, ou avant de disparaître
		float Fade = 0.f;      // durée du rebond, 0 en vol
		float Size = 1.f, Age = 0.f;
		bool bWall = false, bLive = false;
	};
	struct FPuff { FVector At = FVector::ZeroVector, Drift = FVector::ZeroVector; float Age = 1e9f, Size = 1.f, Yaw = 0.f; };

	/** Serveur : l'heure de la prochaine. */
	void Direct(AArcGameState& G);
	void Show(const AArcGameState& G, float Dt);
	void Open(const AArcGameState& G);
	void Close();
	void MoveFog(const AArcGameState& G, float Dt);
	void MoveGrains(float Dt);
	/** Ce point est-il dans la pièce du héros, ou devant elle pour la caméra ? */
	bool InRoom(const FVector& P) const;
	bool Throw(FGrain& G);
	void MoveSound(float Dt);
	UInstancedStaticMeshComponent* Swarm(const TCHAR* Piece, int32 Num, const FLinearColor& Color, float& OutUnit);

	/** Tout ce qui se voit et s'entend est attaché à cet acteur local. */
	UPROPERTY()
	TObjectPtr<AActor> Stage;

	UPROPERTY()
	TObjectPtr<UPostProcessComponent> Fog;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> FogPaint;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> GrainMesh;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> PuffMesh;

	UPROPERTY()
	TObjectPtr<UAudioComponent> WindLoop;

	UPROPERTY()
	TObjectPtr<UAudioComponent> SandLoop;

	TArray<FGrain> Grains;
	TArray<FPuff> Puffs;
	TArray<FTransform> Poses;
	float GrainUnit = 1.f, PuffUnit = 1.f; // échelle qui donne un modèle de 1 cm
	int32 NextPuff = 0, Rays = 0;

	ArcTempete::FLook Now;                 // ce qu'on montre, adouci : ni saut ni coupure
	FVector Wind = FVector::ForwardVector;
	double Slide[3] = {};
	float Fight = 0.f, Gust = 1.f, Focus = 2500.f, Feet = 0.f, Muffle = 0.f;
	float NextHit = 0.f, NextSquall = 0.f, SoundWait = 0.f;
	bool bInside = false, bEmpty = true;   // bInside : sous un vrai toit, ou sous terre : plus de sable du tout, seulement le son
	/** Grande carte : le bâtiment où est le héros (sa place dans FMap::Houses), ou -1. On y voit la pièce sans son toit : le sable souffle autour, pas dedans. */
	int32 Cabin = INDEX_NONE;
	bool bMask = false;                    // la matière sait-elle laisser une pièce tranquille ?
	FVector CabinEye = FVector::ZeroVector;

	double NextAt = -1.0;                  // serveur : heure de la prochaine ; < 0 : à tirer
	int32 LastKind = 0, SeenFloor = -1, SeenSeed = 0;
};
