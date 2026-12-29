// Effets visuels locaux en pâte à modeler (jamais répliqués). Le serveur les déclenche via AArcGameState::Multicast*.
// Chaque effet est un jeu de pièces du kit (ArcClay) animées par une formule : position, taille, rotation et lueur
// se déduisent du temps écoulé, ce qui permet de jouer l'effet par paliers (stop motion).
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ArcClay.h"
#include "ArcLisible.h"
#include "ArcFx.generated.h"

class UStaticMeshComponent;
class UPointLightComponent;

/** Une pièce animée. Tout est exprimé dans le repère de l'effet. */
USTRUCT()
struct FArcFxPart
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Comp = nullptr;

	float Delay = 0.f;                              // secondes avant d'apparaître
	float Life = 0.5f;                              // durée de la pièce
	FVector Pos = FVector::ZeroVector;
	FVector Velocity = FVector::ZeroVector;         // cm/s
	float Gravity = 0.f;                            // cm/s²
	float Drag = 0.f;                               // freinage : 0 aucun, 3-6 net
	FRotator Rot = FRotator::ZeroRotator;
	FRotator Spin = FRotator::ZeroRotator;          // degrés/s
	FVector Scale = FVector::OneVector;             // taille au plus fort (1 = 1 m pour la plupart des pièces)
	float From = 0.1f;                              // part de la taille à l'apparition
	float To = 0.f;                                 // part de la taille à la fin
	float Grow = 0.3f;                              // part de la vie passée à grandir
	FLinearColor Color = FLinearColor::White;
	float Glow = 0.f;
	float GlowEnd = 0.f;
	float FloorZ = -1e6f;                           // la pièce ne descend pas plus bas (pose au sol)
	bool bEau = false;                              // vague d'eau : elle s'affaisse et rentre dans le sol au lieu de se déchirer
	float Vague = 0.f;                              // > 0 : pan de vague qui s'étale du centre jusqu'à ce rayon (cm), vers Rot.Yaw
};

UCLASS()
class ARCANES_API AArcFx : public AActor
{
	GENERATED_BODY()

public:
	AArcFx();
	virtual void Tick(float DeltaSeconds) override;

	// ----- Appels du jeu : la couleur décide du style (ArcClay::StyleOf) -----
	static void Burst(UWorld* W, const FVector& Loc, float Radius, const FLinearColor& Color, float Life = 0.5f);
	static void Ring(UWorld* W, const FVector& Loc, float Radius, const FLinearColor& Color, float Life = 0.45f);
	static void Beam(UWorld* W, const FVector& A, const FVector& B, const FLinearColor& Color, float Life = 0.25f, bool bZigzag = true, float Thickness = 12.f);
	/** Rend l'effet posé : l'attaquant qui suit sa cible peut le déplacer. */
	static AArcFx* Telegraph(UWorld* W, const FVector& Loc, float Radius, float Life, const FLinearColor& Color = ArcLisible::Danger);
	/** Efface les annonces posées à cet endroit : l'attaque a été interrompue. */
	static void EraseTelegraph(UWorld* W, const FVector& Loc);
	static void TelegraphLine(UWorld* W, const FVector& A, const FVector& B, float Width, float Life, const FLinearColor& Color = ArcLisible::Danger);
	static void Splash(UWorld* W, const FVector& Loc, float Radius, const FLinearColor& Color);
	static void Pillar(UWorld* W, const FVector& Loc, float Radius, const FLinearColor& Color, float Life = 1.2f);
	/** Coup d'arme : croissant de pâte balayé devant l'attaquant. */
	static void Slash(UWorld* W, const FVector& Loc, const FVector& Dir, float Range, float AngleDeg, const FLinearColor& Color);

	/** Frappe d'un héros tout autour de lui : le geste se voit sur lui, jamais au sol. bBlades : des lames tournent (coups d'arme). */
	static void Whirl(UWorld* W, const FVector& Loc, float Radius, const FLinearColor& Color, bool bBlades);
	/** Le coup porte : une étoile sur la victime, et des morceaux de sa propre pâte qui sautent. */
	static void Hit(UWorld* W, const FVector& Loc, float Size, const FLinearColor& Clay, bool bKill);
	/** Part des effets gardée selon le nombre de joueurs : 1 seul, 0,6 à deux, 0,4 à trois et plus. */
	static float Density(const UWorld* W);

	/** Souffle ou vague devant le lanceur : Loc = lanceur, le cône s'ouvre vers Dir. */
	static void Cone(UWorld* W, const FVector& Loc, const FVector& Dir, float Range, float AngleDeg, const FLinearColor& Color);

	/** Chaîne du harpon, tendue puis ramenée vers From. */
	static void Chain(UWorld* W, const FVector& From, const FVector& To, const FLinearColor& Color);
	/** Vague qui porte un héros sur Range cm pendant Time secondes ; Feet = ses pieds au départ. */
	static void Surf(UWorld* W, const FVector& Feet, const FVector& Dir, float Range, float Time, float Width, const FLinearColor& Color);

	// ----- Outils pour composer un effet -----
	static AArcFx* Spawn(UWorld* W, const FVector& Loc, float Life);
	/** Ajoute une pièce ; règle ensuite les champs du résultat (référence valable jusqu'au prochain Add). */
	FArcFxPart& Add(const TCHAR* Piece, const FVector& Pos, const FVector& Scale, const FLinearColor& Color, float Glow, float PartLife, float Delay = 0.f);
	/** C'est l'annonce d'une attaque : EraseTelegraph peut l'effacer. */
	void MarkTelegraph() { bTelegraph = true; }
	void AddLight(const FLinearColor& Color, float Radius, float Intensity, const FVector& Pos = FVector::ZeroVector);
	/** Vague en rond, d'un seul tenant : part du centre, roule et retombe exactement à Radius. Renvoie sa durée. */
	float AddWave(const TCHAR* Piece, float Radius, float Height, const FLinearColor& A, const FLinearColor& B, float Glow, float Rugosite = 1.f, bool bEau = false);
	/** Miettes de pâte projetées. */
	void AddCrumbs(int32 N, float Speed, float Size, const FLinearColor& Color, float Glow, float PartLife);

private:
	// une fonction par famille, chacune dans son fichier
	static void BurstFire(UWorld* W, const FVector& Loc, float Radius, const FLinearColor& Color, float Life);     // ArcFxFeu.cpp
	static void RingFire(UWorld* W, const FVector& Loc, float Radius, const FLinearColor& Color, float Life);      // ArcFxFeu.cpp
	static void BurstSmoke(UWorld* W, const FVector& Loc, float Radius, const FLinearColor& Color, float Life);    // ArcFxFeu.cpp
	static void ConeFire(UWorld* W, const FVector& Loc, const FVector& Dir, float Range, float AngleDeg, const FLinearColor& Color); // ArcFxFeu.cpp
	static void ConeElement(UWorld* W, const FVector& Loc, const FVector& Dir, float Range, float AngleDeg, const FLinearColor& Color, EArcStyle Style); // ArcFxElements.cpp
	static void BurstSteel(UWorld* W, const FVector& Loc, float Radius, const FLinearColor& Color, float Life);    // ArcFxCoups.cpp
	static void RingSteel(UWorld* W, const FVector& Loc, float Radius, const FLinearColor& Color, float Life);     // ArcFxCoups.cpp
	static void BurstElement(UWorld* W, const FVector& Loc, float Radius, const FLinearColor& Color, float Life, EArcStyle Style); // ArcFxElements.cpp
	static void RingElement(UWorld* W, const FVector& Loc, float Radius, const FLinearColor& Color, float Life, EArcStyle Style);  // ArcFxElements.cpp

	void Pose(FArcFxPart& P, float Time);

	UPROPERTY()
	TArray<FArcFxPart> Parts;

	UPROPERTY()
	TObjectPtr<UPointLightComponent> Light = nullptr;

	UPROPERTY()
	TObjectPtr<USceneComponent> Root = nullptr;

	bool bTelegraph = false;
	float Life = 0.5f;
	float Age = 0.f;
	float LightPeak = 0.f;
};
