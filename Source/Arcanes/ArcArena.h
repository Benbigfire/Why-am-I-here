// L'arène des égouts engloutis, construite en code au lancement (aucune carte à créer).
//  - Centre : grand bassin profond (repaire de la Matriarche), piliers de métal dans l'eau.
//  - Quatre canaux peu profonds en croix, avec passerelles.
//  - Nord : remparts surélevés reliés par un chemin de ronde au-dessus du canal.
//  - Sud-ouest : marais vaseux traversé par un pont de bois entre deux remparts.
//  - Sud-est : salle en ruine avec flaques d'huile.  Nord-ouest : jardin mort.
// Chaque étage garde ce plan mais change d'ambiance (Égouts, Crypte gelée, Forge noyée), de décor,
// d'emplacement du trésor et de l'escalier. Le décor est tiré au sort avec une graine = étage,
// donc identique sur toutes les machines.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ArcArena.generated.h"

class UInstancedStaticMeshComponent;
class UArcModel;
class UPointLightComponent;

/** Ambiance d'un étage. */
struct FArcFloorTheme
{
	FString Name;
	FLinearColor Stone, Wall, Moss, Wood, Bone;
	/** Teinte du décor en pâte : les modèles ont leurs couleurs, l'étage les réchauffe ou les refroidit. */
	FLinearColor Clay() const { return Kind == 1 ? FLinearColor(0.85f, 1.05f, 1.35f) : Kind == 2 ? FLinearColor(0.95f, 0.65f, 0.5f) : FLinearColor(1.f, 1.f, 1.f); }
	/** La pierre des modèles est très foncée : éclaircie pour que le sol et les murs restent lisibles de nuit. */
	FLinearColor ClayStone() const { return Clay() * 1.6f; }
	FLinearColor ClayMoss() const { return Kind == 1 ? FLinearColor(3.f, 3.3f, 3.6f) : Kind == 2 ? FLinearColor(1.3f, 1.1f, 1.f) : FLinearColor(0.9f, 1.5f, 0.6f); }
	FLinearColor Fog, Flame, Moon, Sky;
	float FogDensity = 0.035f;
	float MoonIntensity = 3.f;
	int32 Kind = 0; // 0 égouts, 1 crypte gelée, 2 forge noyée
};

/** Rectangle de la mini-carte (coordonnées monde). */
struct FArcMapRect
{
	float X0, X1, Y0, Y1;
	uint8 Kind; // 0 sol, 1 eau, 2 rempart, 3 marais, 4 pont, 5 mur de ruine
};

UCLASS()
class ARCANES_API AArcArena : public AActor
{
	GENERATED_BODY()

public:
	AArcArena();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	static TArray<FVector> MonsterSpawns();
	static TArray<FVector> WaterSpawns();
	static TArray<FVector> OilSpots();
	static FVector HeroSpawn(int32 Index);
	static FVector PoolCenter() { return FVector(0, 0, -60); }
	static FVector LootCenter() { return FVector(2000, 1800, 0); }

	// ----- Étages -----
	static FArcFloorTheme Theme(int32 Floor);
	static FString FloorName(int32 Floor);
	static FVector TreasureSpot(int32 Floor);
	static FVector StairsSpot(int32 Floor);
	/** Tas de crânes fixes (la cinématique d'ouverture les filme). */
	static TArray<FVector> SkullPiles();
	static const TArray<FArcMapRect>& MapRects();

	/** Étage construit (réglé avant FinishSpawning). */
	int32 Floor = 1;

private:
	UInstancedStaticMeshComponent* MakeISM(const TCHAR* Shape, const FLinearColor& Color, bool bCollide = true);
	void Box(UInstancedStaticMeshComponent* ISM, float X0, float X1, float Y0, float Y1, float Z0, float Z1);
	void Stairs(float X0, float X1, float Y0, float Y1, float TopZ, int32 Steps, int32 Axis, int32 Sign);
	void Torch(const FVector& At, bool bBrazier);
	void Tree(const FVector& At, float Scale);
	void Skull(const FVector& At, float Yaw, float Scale, float Tilt = 0.f);
	void SkullPile(const FVector& At, int32 Count);
	void BuildBones();
	/** Décor en pâte à modeler, sans collision : les boîtes invisibles d'origine gardent la même carte. */
	void Decor(const TCHAR* Name, const FVector& At, float Yaw, const FVector& Scale, const FLinearColor& Tint = FLinearColor::White);
	void Slabs(float X0, float X1, float Y0, float Y1, float Z, const FLinearColor& Tint);
	void WallTiles(const FVector& From, const FVector& To, float Height, float Depth);
	void BuildThemeDecor();
	void BuildGeometry();
	void BuildLighting();
	void SpawnWaters();

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Stone;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Wall;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Moss;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Wood;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Metal;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Columns;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> BoneSpheres;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> BoneSticks;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> BoneJaws;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Sockets;

	/** Boîtes invisibles qui gardent les collisions là où un modèle les remplace à l'image. */
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Blocker;

	UPROPERTY()
	TMap<FName, TObjectPtr<UInstancedStaticMeshComponent>> DecorISM;

	UPROPERTY()
	TArray<TObjectPtr<UArcModel>> Braziers;

	bool bClay = false;

	UPROPERTY()
	TArray<TObjectPtr<UPointLightComponent>> Flames;

	FArcFloorTheme Th;
	FRandomStream Rng;

	TArray<float> FlameBase;
	float Time = 0.f;
};
