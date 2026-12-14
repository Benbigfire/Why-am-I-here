// Effets visuels locaux (jamais répliqués). Le serveur les déclenche via AArcGameState::Multicast*.
// Tout est construit avec les formes de base : gerbes, anneaux, éclairs, alertes au sol.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ArcFx.generated.h"

class UStaticMeshComponent;
class UPointLightComponent;
class UMaterialInstanceDynamic;

UENUM()
enum class EArcFxKind : uint8
{
	Burst,        // explosion : boule qui gonfle + étincelles
	Ring,         // onde de choc au sol
	Beam,         // éclair en zigzag ou rayon
	Telegraph,    // alerte rouge au sol qui se remplit
	TelegraphLine,
	Splash,       // éclaboussure d'eau
	Pillar        // colonne de lumière (montée de niveau, butin)
};

USTRUCT()
struct FArcFxPart
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Comp = nullptr;

	FVector Velocity = FVector::ZeroVector;
	FVector StartScale = FVector::OneVector;
	FVector EndScale = FVector::OneVector;
	float Gravity = 0.f;
};

UCLASS()
class ARCANES_API AArcFx : public AActor
{
	GENERATED_BODY()

public:
	AArcFx();
	virtual void Tick(float DeltaSeconds) override;

	static void Burst(UWorld* W, const FVector& Loc, float Radius, const FLinearColor& Color, float Life = 0.5f);
	static void Ring(UWorld* W, const FVector& Loc, float Radius, const FLinearColor& Color, float Life = 0.45f);
	static void Beam(UWorld* W, const FVector& A, const FVector& B, const FLinearColor& Color, float Life = 0.25f, bool bZigzag = true, float Thickness = 12.f);
	static void Telegraph(UWorld* W, const FVector& Loc, float Radius, float Life, const FLinearColor& Color = FLinearColor(1.f, 0.15f, 0.05f));
	static void TelegraphLine(UWorld* W, const FVector& A, const FVector& B, float Width, float Life, const FLinearColor& Color = FLinearColor(1.f, 0.25f, 0.02f));
	static void Splash(UWorld* W, const FVector& Loc, float Radius, const FLinearColor& Color);
	static void Pillar(UWorld* W, const FVector& Loc, float Radius, const FLinearColor& Color, float Life = 1.2f);

private:
	static AArcFx* Spawn(UWorld* W, const FVector& Loc, EArcFxKind Kind, const FLinearColor& Color, float Life);
	UStaticMeshComponent* AddMesh(const TCHAR* Shape, const FVector& RelLoc, const FRotator& Rot, const FVector& Scale, float Glow);
	void AddLight(float Radius, float Intensity);
	void AddSparks(int32 N, float Speed, float Size);

	UPROPERTY()
	TArray<FArcFxPart> Parts;

	UPROPERTY()
	TObjectPtr<UPointLightComponent> Light = nullptr;

	UPROPERTY()
	TObjectPtr<USceneComponent> Root = nullptr;

	EArcFxKind Kind = EArcFxKind::Burst;
	FLinearColor Color = FLinearColor::White;
	float Life = 0.5f;
	float Age = 0.f;
	float LightPeak = 0.f;
	int32 FillIndex = INDEX_NONE; // partie qui se remplit (alertes)
};
