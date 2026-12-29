// Les éléments au sol dans le monde : la grille de ArcElementsCore, ses effets sur les personnages et son image.
// Le serveur décide de tout ; chaque machine refait le même calcul à partir des mêmes événements (verser, allumer,
// souffler...), donc presque rien ne passe par le réseau.
// Coût : un seul autocollant pour toute l'eau, un maillage répété pour les flammes, un pour la vapeur, un pour le courant.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ArcTypes.h"
#include "ArcElementsCore.h"
#include "ArcElements.generated.h"

class AArcCharacterBase;
class UDecalComponent;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class UTexture2D;

UENUM()
enum class EArcElemEvent : uint8 { Clear, Spill, Ignite, Spark, Freeze, Cool, Wind, Current };

/** Tout tient en centimètres entiers : le serveur calcule avec les mêmes nombres que les invités. */
USTRUCT()
struct FArcElemEvent
{
	GENERATED_BODY()

	UPROPERTY() EArcElemEvent Type = EArcElemEvent::Clear;
	UPROPERTY() int16 X = 0;
	UPROPERTY() int16 Y = 0;
	UPROPERTY() int16 R = 0;
	/** Vent : direction en degrés. Courant : graine du tracé. */
	UPROPERTY() int16 A = 0;
	/** Vent : demi-ouverture en degrés. Feu : combustible versé, en dixièmes de seconde. */
	UPROPERTY() int16 B = 0;
	/** Vent : 0 droit devant, 1 vers l'extérieur, -1 vers le centre. */
	UPROPERTY() int8 Around = 0;
	UPROPERTY() uint8 Owner = 0;
};

UCLASS()
class ARCANES_API AArcElements : public AActor
{
	GENERATED_BODY()

public:
	AArcElements();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	static AArcElements* Get(const UWorld* W);

	// ----- Serveur -----
	/** Verse de l'eau : elle s'étale, reste 30 s, puis s'infiltre. */
	void Spill(const FVector& At, float Radius, AArcCharacterBase* Src);
	/** Allume le sol. Dps : dégâts par seconde aux ennemis de Src. Extra : secondes de combustible versé (huile). */
	int32 Ignite(const FVector& At, float Radius, float Dps, AArcCharacterBase* Src, float Extra = 0.f);
	/** Étincelle : ne prend que sur le bois et le tissu, évapore l'eau, fait fondre la glace. */
	void Spark(const FVector& At, float Radius, AArcCharacterBase* Src);
	void Freeze(const FVector& At, float Radius);
	/** Rend le nombre de cases éteintes. */
	int32 Cool(const FVector& At, float Radius);
	/** Dir nul : tout autour, vers l'extérieur ou vers le centre (bInward). */
	void Wind(const FVector& At, const FVector& Dir, float Length, float HalfAngleDeg, bool bInward = false);
	/** Lâche un courant dans l'eau qui touche ce cercle. Rend faux s'il n'y en a pas. */
	bool Shock(const FVector& At, float Radius, float Damage, AArcCharacterBase* Src);
	void ClearAll();

	bool IsWet(const FVector& P) const;
	bool TouchesFire(const FVector& P, float Radius) const;

private:
	UFUNCTION(NetMulticast, Reliable)
	void MulticastEvent(FArcElemEvent E);

	struct FOwner
	{
		TWeakObjectPtr<AArcCharacterBase> Src;
		EArcTeam Team = EArcTeam::Neutral;
		float Dps = 0.f;
		bool bNature = true; // danger du décor : touche tout le monde
	};
	struct FLive
	{
		TArray<ArcElem::FNode> Nodes;
		TMap<int32, int32> Where;         // case -> indice
		TArray<int32> Shown;              // indices dessinés : le tracé jusqu'aux personnages et quelques branches
		TSet<TWeakObjectPtr<AArcCharacterBase>> Hit;
		FOwner By;
		float Damage = 0.f, Age = 0.f, End = 0.f;
	};
	struct FSteam { FVector P; float Age = 0.f; float Size = 1.f; };

	uint8 OwnerFor(AArcCharacterBase* Src, float Dps);
	bool Harms(const FOwner& O, const AArcCharacterBase* C) const;
	/** Case où ce personnage a les pieds, ou -1 s'il n'y touche pas. */
	int32 CellOf(const AArcCharacterBase* C) const;
	bool EnsureMap();
	void StartCurrent(const FArcElemEvent& E);
	void ServerPulse();
	void ServerCurrents();
	void BuildLook();
	void UpdateSurface();
	void UpdatePieces(float DeltaSeconds);
	UInstancedStaticMeshComponent* Pieces(const TCHAR* Piece, const FLinearColor& Color, float Glow);
	static void SetPieces(UInstancedStaticMeshComponent* I, const TArray<FTransform>& T);

	ArcElem::FField Field;
	int32 BuiltFloor = -1, BuiltSeed = 0;
	unsigned Painted = 0;
	TArray<FOwner> Owners;
	uint8 LastOwner = 0;
	TArray<FLive> Lives;
	TMap<TWeakObjectPtr<AArcCharacterBase>, double> NextShock;
	/** Dégâts du courant annoncé : le serveur seul les connaît. */
	float PendingDamage = 0.f;
	float Pulse = 0.f, Time = 0.f, LastPose = -1.f;
	std::vector<ArcElem::FFlame> Flames;
	TArray<FSteam> Steam;
	std::vector<uint8> Pixels;
	bool bWarned = false;

	UPROPERTY() TObjectPtr<UTexture2D> Ground;   // eau, braise, glace, agitation
	UPROPERTY() TObjectPtr<UTexture2D> Heights;  // hauteur exacte du sol de chaque case
	UPROPERTY() TObjectPtr<UDecalComponent> Surface;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> SurfaceMID;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> FlameISM;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> SteamISM;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> BoltISM;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> PlainISM; // eau de secours si le matériau n'est pas importé
	UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> Lights;
};
