// L'entremonde (nom provisoire) : ce qui se passe entre la tour et le désert. Seul et hors ligne, comme le reste de la zone 2.
// Le héros est aspiré en haut de la tour, dérive dans une spirale, flotte au-dessus d'une rivière de nuit, se réveille sans rien, se rendort, comprend en rêve
// à quoi sert la pâte, se réveille dans un monde blanc où il fabrique sa première arme ; elle met les couleurs, le désert se construit autour de lui, et il y est.
// Le déroulement, les caméras et la place de chaque chose sont dans ArcEntremondeCore.h ; la rivière, la spirale, le ciel et la page blanche sont quatre matières,
// écrites dans Art/source/entre_*.hlsl et créées par Art/importer_bd.py ; ce qui touche la table de fabrication et la pâte, dans ArcEntremondeTable.cpp ;
// le changement d'étage et la sauvegarde, dans ArcGameModeEntremonde.cpp.
// Console : arc.EntremondeCalme 1 pour moins de roulis et de flou ; arc.EntremondeForce pour la lumière de la spirale et de la rivière. Menu Debug : « L'entremonde ».
//
// Pour y jouer à plusieurs, il faudrait :
// - que le serveur garde le moment en cours et son heure de début (un état répliqué dans AArcGameState), au lieu de cet acteur local ;
// - que chaque machine dessine le décor et sa caméra à partir de cette heure : ArcEntremondeCore.h ne dépend que du temps, il suffit donc tel quel ;
//   sur le canapé, une seule caméra pour tous pendant les scènes, l'image commune pendant les moments joués ;
// - des places autour du plateau (un héros par quart), et passer une scène seulement quand tous l'ont demandé ;
// - un tas de pâte et une table par joueur, et le départ quand la dernière arme est faite ;
// - répliquer AArcHero::SpellsAwake, et décider si un sort retrouvé l'est pour tous ;
// - que la grande carte elle-même accepte plusieurs joueurs (elle est faite pour un seul).
#pragma once

#include "CoreMinimal.h"
#include "ArcEntremondeCore.h"
#include "GameFramework/Actor.h"
#include "ArcEntremonde.generated.h"

class AArcEtabli;
class AArcHero;
class ACameraActor;
class UInstancedStaticMeshComponent;
class UProceduralMeshComponent;
class UMaterialInstanceDynamic;
class UStaticMeshComponent;

UCLASS()
class ARCANES_API AArcEntremonde : public AActor
{
	GENERATED_BODY()

public:
	using EStep = ArcEntremonde::EStep;

	AArcEntremonde();
	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

	static AArcEntremonde* Begin(AArcHero* Hero, EStep From);
	static AArcEntremonde* Get(const UWorld* W);
	/** Une scène se regarde : le joueur ne commande rien, et peut la passer. */
	static bool IsWatching(const UWorld* W);
	/** Le héros est une ébauche de pâte. */
	static bool IsRaw(const UWorld* W);
	/** Et il n'a pas encore d'arme. */
	static bool IsBare(const UWorld* W);
	/** Il est emporté, ou il tombe. */
	static bool IsFlying(const UWorld* W);
	/** Il flotte (0 à 1) : bras et jambes à la dérive. Et il lève son arme (0 à 1). */
	static float FloatAlpha(const UWorld* W);
	static float RaiseAlpha(const UWorld* W);
	/** Il est bien : il sourit, même endormi. */
	static bool IsBlissful(const UWorld* W);
	/** 0 : étendu, 1 : debout (1 aussi hors d'ici). */
	static float WakeAlpha(const UWorld* W);
	/** Ce que la sauvegarde écrit dans FArcSavedRun::Place. */
	static FName Place() { return TEXT("entremonde"); }

	void Skip();
	EStep GetStep() const { return Step; }
	float GetTime() const { return Time; }
	int32 GetPicked() const { return Picked; }

	// ----- Lecture par l'ATH -----
	float GetEyes() const { return ArcEntremonde::Eyes(Step, Time); }
	/** Le voile de couleur entre deux lieux ; A : son épaisseur. */
	FLinearColor GetVeil() const { FLinearColor C(FColor(uint8(Cover.R + 0.5f), uint8(Cover.G + 0.5f), uint8(Cover.B + 0.5f))); C.A = Cover.A; return C; }
	FString GetLine() const;

private:
	void Go(EStep Next);
	void Finish();
	void MoveHero(float DeltaSeconds);
	void MoveCamera(float DeltaSeconds);
	void Draw(float DeltaSeconds);
	void Hold(bool bHeld);
	void BuildWorld();
	/** Une nappe de triangles : At(u, v), de 0 à 1. A de Color : la lueur de la pâte, 0 d'habitude. Normal : pour l'éclairer autrement que selon sa forme. */
	UProceduralMeshComponent* AddSheet(int32 Nu, int32 Nv, TFunctionRef<FVector(float, float)> At, UMaterialInterface* Look, const FLinearColor& Color, const TFunction<FVector(float, float)>& Normal = nullptr);
	UInstancedStaticMeshComponent* AddStars(USceneComponent* Parent, int32 Count, float Size, TFunctionRef<FVector(int32)> At);
	/** Une des matières de l'entremonde (M_Entre...) ; sans elle, une couleur unie. */
	UMaterialInstanceDynamic* Paint(const TCHAR* Name, const FLinearColor& Fallback);
	void DrawWorld();
	UStaticMeshComponent* AddModel(const TCHAR* Model, const TCHAR* Fallback, const FVector& At, const FVector& Scale, const FVector& FallbackScale, const FLinearColor& Color);
	void ShowBall(int32 I, const ArcEntremonde::FBall& B, const FLinearColor& Color, const FVector& From);

	// ----- Pâte et table (ArcEntremondeTable.cpp) -----
	void PlaceClay();
	void GrowTable();
	/** Boules ramassées jusqu'ici. */
	int32 TakeClay(float DeltaSeconds);
	void PlaceTable();
	/** Vrai quand la première arme est faite. */
	bool MakeWeapon(float DeltaSeconds);
	void ClearTable();

	UPROPERTY()
	TObjectPtr<AArcHero> Hero;
	UPROPERTY()
	TObjectPtr<ACameraActor> Cam;
	// les trois décors : un seul se voit à la fois (ArcEntremonde::World)
	UPROPERTY()
	TArray<TObjectPtr<USceneComponent>> TunnelParts;
	UPROPERTY()
	TArray<TObjectPtr<USceneComponent>> RiverParts;
	UPROPERTY()
	TArray<TObjectPtr<USceneComponent>> PageParts;
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Sky;
	UPROPERTY()
	TObjectPtr<USceneComponent> Night;    // au bout de la spirale
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Pebble;
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> PropMesh;
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> WispMesh;
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> PotMesh;
	UPROPERTY()
	TObjectPtr<UProceduralMeshComponent> Dome; // le haut du ciel du désert, le temps de l'arrivée
	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> SpiralPaint;
	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> RiverPaint;
	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> SkyPaint;
	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> PagePaint; // tout le monde blanc a la même : une seule vague de couleur
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Mouth;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Clouds;
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Balls;
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Picks;
	UPROPERTY()
	TObjectPtr<AArcEtabli> Bench;

	TArray<TSharedPtr<struct FStreamableHandle>> Models;
	TArray<FLinearColor> BallColor;       // A : son éclat
	TArray<float> PropSize;
	EStep Step = EStep::Aspire;
	float Time = 0.f;
	float Clock = 0.f;   // ne revient jamais à zéro : le flottement ne saute pas d'un moment à l'autre
	float StartYaw = 0.f;
	int32 StartFloor = 0;
	int32 Picked = 0;
	int32 Owned = 0;     // armes fabriquées qu'il avait en arrivant à la table
	bool bArmed = false;
	bool bSaved = false;
	bool bOver = false;
	FVector Base = FVector::ZeroVector;  // point du sol d'où partent les scènes
	FVector Focus = FVector::ZeroVector; // ce que suit la caméra
	ArcEntremonde::FCover Cover; // le voile à l'écran
	int32 Fresh = 0;     // images qui suivent un changement de lieu
	bool bSkipping = false;

	static TWeakObjectPtr<AArcEntremonde> Active;
};
