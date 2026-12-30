// L'entremonde (nom provisoire) : ce qui se passe entre la tour et le désert. Seul et hors ligne, comme le reste de la zone 2.
// Le héros est aspiré en haut de la tour, traverse des vagues de pâte, se réveille sans rien, se rendort, comprend en rêve à quoi sert la pâte,
// fabrique sa première arme, puis le dispositif revient et le lâche dans le désert.
// Le déroulement, les caméras et les vagues sont dans ArcEntremondeCore.h ; ce qui touche la table de fabrication et la pâte, dans ArcEntremondeTable.cpp ;
// le changement d'étage et la sauvegarde, dans ArcGameModeEntremonde.cpp.
// Console : arc.EntremondeCalme 1 pour moins de roulis et de flou. Menu Debug : « L'entremonde ».
//
// Pour y jouer à plusieurs, il faudrait :
// - que le serveur garde le moment en cours et son heure de début (un état répliqué dans AArcGameState), au lieu de cet acteur local ;
// - que chaque machine dessine les vagues et sa caméra à partir de cette heure : ArcEntremondeCore.h ne dépend que du temps, il suffit donc tel quel ;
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

class AArcHero;
class ACameraActor;
class UInstancedStaticMeshComponent;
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
	float GetWhite() const { return ArcEntremonde::White(Step, Time); }
	FString GetLine() const;

private:
	void Go(EStep Next);
	void Finish();
	void MoveHero(float DeltaSeconds);
	void MoveCamera(float DeltaSeconds);
	void Draw(float DeltaSeconds);
	void Hold(bool bHeld);
	void BuildWorld();
	UStaticMeshComponent* AddModel(const TCHAR* Model, const TCHAR* Fallback, const FVector& At, const FVector& Scale, const FVector& FallbackScale, const FLinearColor& Color);
	void ShowBall(int32 I, const ArcEntremonde::FBall& B, const FLinearColor& Color);

	// ----- Pâte et table (ArcEntremondeTable.cpp) : provisoire, tant que les vrais sacs et la vraie table ne sont pas là -----
	void PlaceClay();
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
	UPROPERTY()
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> Waves;
	UPROPERTY()
	TArray<TObjectPtr<UMaterialInstanceDynamic>> WavePaint;
	UPROPERTY()
	TArray<TObjectPtr<USceneComponent>> Scenery; // le plateau, le fond, le ciel : dans l'entremonde seulement
	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> DeepPaint;
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Mouth;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Clouds;
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Balls;
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Picks;
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Table;

	TArray<TSharedPtr<struct FStreamableHandle>> Models;
	TArray<FLinearColor> BallColor;
	EStep Step = EStep::Aspire;
	float Time = 0.f;
	float Flow = 0.f;    // chemin parcouru par les vagues
	float Clock = 0.f;
	float Walked = 0.f;
	float Lit = -1.f;    // dernière lumière donnée aux vagues
	float Making = 0.f;
	float StartYaw = 0.f;
	int32 StartFloor = 0;
	int32 Picked = 0;
	bool bArmed = false;
	bool bSaved = false;
	bool bOver = false;
	FVector Base = FVector::ZeroVector;  // point du sol d'où partent les scènes
	FVector Focus = FVector::ZeroVector; // ce que suit la caméra
	FVector Last = FVector::ZeroVector;

	static TWeakObjectPtr<AArcEntremonde> Active;
};
