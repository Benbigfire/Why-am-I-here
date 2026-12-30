// L'étage de la tour, construit en code au lancement (aucune carte à créer).
// Le plan vient de ArcMapCore (génération sans Unreal, vérifiable avec Outils/ApercuMap) : cinq étages, du bassin
// de la pieuvre au fond jusqu'au sommet à ciel ouvert où attend le dragon. Chaque étage est un anneau de salles plates,
// chacune quelques marches plus haut que la précédente, le boss dans la dernière ; une grille s'ouvre quand la salle est
// nettoyée. L'eau n'est qu'une marche de 24 cm où tout le monde a pied et peut se battre.
// Chaque partie tire sa graine : l'étage change à chaque fois, mais il est identique chez tous les joueurs.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ArcArena.generated.h"

namespace ArcMap { struct FMap; struct FPt; class FNav; }
class UInstancedStaticMeshComponent;
class UArcModel;
class UPointLightComponent;
class UPrimitiveComponent;

/** Ambiance d'un étage. */
struct FArcFloorTheme
{
	FString Name;
	FLinearColor Stone, Wall, Moss, Wood, Bone;
	/** Teinte du décor en pâte : les modèles ont leurs couleurs, l'étage les réchauffe ou les refroidit. */
	FLinearColor Clay() const { return Kind == 1 ? FLinearColor(0.85f, 1.05f, 1.35f) : Kind == 2 ? FLinearColor(1.05f, 0.82f, 0.74f) : Kind == 3 ? FLinearColor(1.1f, 0.92f, 0.95f) : Kind == 4 ? FLinearColor(0.9f, 0.97f, 1.15f) : FLinearColor(1.f, 1.f, 1.f); }
	/** La pierre des modèles est très foncée : éclaircie pour que le sol et les murs restent lisibles de nuit. */
	FLinearColor ClayStone() const { return Clay() * 1.6f; }
	FLinearColor ClayMoss() const { return Kind == 1 ? FLinearColor(3.f, 3.3f, 3.6f) : Kind == 2 ? FLinearColor(1.3f, 1.1f, 1.f) : FLinearColor(0.9f, 1.5f, 0.6f); }
	FLinearColor Fog, Flame, Moon, Sky;
	float FogDensity = 0.035f;
	float MoonIntensity = 3.f;
	int32 Kind = 0; // 0 égouts (pieuvre), 1 crypte, 2 forge, 3 galerie, 4 sommet (dragon), 5 l'attaque du train, 6 le village western, 7 la grande carte, 8 l'entremonde (hors de la tour)
};

/** Rectangle de la carte de la tour, du village et du train (coordonnées monde). La grande carte se dessine depuis son plan. */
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

	// ----- Plan de l'étage en cours -----
	/** Génère l'étage (sans effet s'il est déjà en place). À appeler avant toute question sur le plan. */
	static void SetMap(int32 InSeed, int32 InFloor);
	static bool IsInside(const FVector& P);
	/** Salle où se joue une manche (0 à 3 : combats, 4 : boss). */
	static int32 RoomOf(int32 Round);
	/** Salle de ce point (0 à 4, ou 5 : la cage du grand escalier). */
	static int32 RoomAt(const FVector& P);
	/** Salle en cours : Safe n'en sort plus. -1 : aucune (cinématique d'ouverture). */
	static void LockRoom(int32 Room);
	/** La grande porte de la banque du village est ouverte : la chambre forte devient une place comme une autre. */
	static void OpenVault();
	/** Salle en cours, -1 pendant la cinématique d'ouverture. */
	static int32 LockedRoom();
	static bool Holds(int32 Room, const FVector& P, float Radius);
	/** Hauteur du sol sec sous ce point, marches comprises. */
	static float FloorHeight(const FVector& P);
	/** Point de la map le plus proche où un corps de ce rayon tient debout (garde Z). */
	static FVector Safe(const FVector& P, float Radius);
	/** Ce point pour les calculs de plan. Au train, sa hauteur est celle du sol sous lui : on sait alors s'il est à l'étage d'une galerie. */
	static ArcMap::FPt Foot(const FVector& P);
	/** Où marcher tout de suite pour aller de From à To en contournant murs et piliers. */
	static FVector Steer(const FVector& From, const FVector& To, float Radius);

	/** Plan et chemins de l'étage, pour les calculs de groupe (ArcPackCore). */
	static const ArcMap::FMap& Plan();
	/** Les barrières invisibles des obstacles ronds : un héros qui saute passe à travers celles des obstacles bas (les hauts gardent leur corps plein). */
	static UPrimitiveComponent* PostBarrier(const UWorld* W);
	static ArcMap::FNav& Nav();

	static TArray<FVector> MonsterSpawns(int32 Room);
	static TArray<FVector> WaterSpawns(int32 Room);
	static TArray<FVector> OilSpots();
	/** Arrivée d'un héros dans une salle. */
	static FVector HeroSpawn(int32 Index, int32 Room = 0);
	static FVector PoolCenter();
	/** Où tombe le butin d'une salle, près de sa sortie. */
	static FVector LootCenter(int32 Room);
	static FVector BossSpot();
	/** Devant la petite porte par où l'on quitte cette salle. */
	static FVector GateSpot(int32 Gate);
	static bool AtGate(int32 Gate, const FVector& P);
	/** De la porte vers la salle, unitaire. */
	static FVector GateSide(int32 Gate);
	/** Contre les murs de la salle du boss, tournés vers la salle : le balcon du peintre et ses toiles (0 cavalier, 1 Cri, 2 vagues, 3 portrait). */
	static FTransform BalconySpot();
	static FTransform CanvasSpot(int32 I);
	static FVector TreasureSpot(int32 Floor);
	/** En haut du grand escalier, devant la porte de l'étage suivant. */
	static FVector StairsSpot(int32 Floor);
	static bool AtExit(const FVector& P);
	/** Où est posé le coffre-fort du train, tourné vers la caméra. */
	static FTransform VaultSpot();
	/** Train : à quai (Y : le milieu du quai) ou en route. Ouvre ou referme le bord des wagons, chez chaque joueur. */
	static void SetQuay(const UWorld* W, bool bOpen, float Y);
	static bool AtQuay();
	/** L'étage en cours est-il l'attaque du train ? */
	static bool IsTrain();
	/** Est-on dans le village western ? */
	static bool IsVillage();
	/** Est-on sur la grande carte de l'Ouest ? */
	static bool IsOuest();
	/** Grande carte : la cave où est ce point (sa place dans FMap::Cellars), ou -1 ; et l'endroit de la ville juste au-dessus, ou ce point lui-même. */
	static int32 CellarAt(const FVector& P);
	static FVector Surface(const FVector& P);
	/** Sous terre, le soleil et le ciel s'éteignent presque : il reste les lampes. */
	void SetCellar(bool bIn);
	/** Est-on entre la tour et le désert ? (ArcEntremonde.h) */
	static bool IsEntremonde();
	/** Grande carte : la grille des chemins suit le héros. À appeler souvent, elle ne se refait que tous les huit mètres. */
	static void Follow(const FVector& P);
	/** Grande carte : ouvre pour de bon une porte à briser ou un pont (Index : sa place dans FMap::Passages) ; les murs qui le fermaient et les chemins
	    des ennemis suivent. bOpen faux : le referme, quand une partie commence. La sauvegarde, elle, est faite par AArcGameMode. */
	static void OpenPassage(const UWorld* W, int32 Index, bool bOpen = true);
	/** Le passage de ce genre le plus proche, à moins de trois mètres ; INDEX_NONE : aucun. */
	static int32 PassageAt(const FVector& P);
	/** Au saloon, on se bat à mains nues : les armes restent à l'entrée. */
	static bool IsBrawl();
	/** Tas de crânes (la cinématique d'ouverture filme les trois premiers). */
	static TArray<FVector> SkullPiles();
	static const TArray<FArcMapRect>& MapRects();

	// ----- Ambiances -----
	/** Le soleil ou la lune : la seule lumière du ciel qui fait des ombres. */
	class UDirectionalLightComponent* GetSun() const;
	static FArcFloorTheme Theme(int32 Floor);
	static FString FloorName(int32 Floor);

	/** Étage construit (réglé avant FinishSpawning). */
	int32 Floor = 1;
	int32 Seed = 1;

private:
	UInstancedStaticMeshComponent* MakeISM(const TCHAR* Shape, const FLinearColor& Color, bool bCollide = true);
	void Box(UInstancedStaticMeshComponent* ISM, float X0, float X1, float Y0, float Y1, float Z0, float Z1);
	void Decor(const TCHAR* Name, const FVector& At, float Yaw, const FVector& Scale, const FLinearColor& Tint = FLinearColor::White, bool bShadow = true, int32 FromRoom = -1);
	void Fire(const FVector& At, bool bShadow);
	void Light(const FVector& At, const FLinearColor& Color, float Intensity, float Radius, bool bShadow, float Flicker);
	void BuildGeometry();
	void BuildDoors();
	void MoveDoors(float DeltaSeconds);
	/** Ne montre que cette salle ; ses murs sont aussi les seuls à arrêter les tirs. */
	void ShowRoom(int32 Room);
	void BuildThemeDecor();
	void BuildLighting();
	void ApplyLight();
	void SpawnWaters();
	/** Serveur : les caisses et les vases des salles de combat. */
	void SpawnBreaks();

	/** Le dessous des pavés, salle par salle. */
	UPROPERTY()
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> Dark;

	/** Les hauts murs entre deux salles, salle par salle : vus de l'autre côté, ce sont de simples murets. */
	UPROPERTY()
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> RoomWalls;

	/** Ce qu'on ne voit que depuis une salle. */
	TMultiMap<int32, TWeakObjectPtr<USceneComponent>> RoomViews;
	TWeakObjectPtr<class UArcGalerie> Galerie;
	TWeakObjectPtr<class UArcVivant> Vivant; // cages et mouches
	int32 ShownRoom = -1;
	float SortWait = 0.f;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Stone;

	/** Collisions invisibles : le décor en pâte n'en a pas. */
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Blocker;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> BlockerRound;

	/** N'arrêtent que les personnages. */
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Barrier;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> BarrierRound;

	/** Train : le bord du fond, par morceaux de QuayStep, et le quai qui les remplace en gare (son sol, puis ses trois bords). */
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> TrainSide;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> QuayParts;

	/** Grande carte : les murs invisibles d'un passage encore fermé, retirés quand il s'ouvre. */
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> PassageWalls;
	TArray<int32> PassageOf; // pour chacun, sa place dans FMap::Passages

	UPROPERTY()
	TMap<FName, TObjectPtr<UInstancedStaticMeshComponent>> DecorISM;

	UPROPERTY()
	TArray<TObjectPtr<UArcModel>> Braziers;

	/** Petites portes : un battant qui tourne autour de son bord, et la lumière derrière lui quand la salle est nettoyée. */
	UPROPERTY()
	TArray<TObjectPtr<USceneComponent>> DoorLeaves;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> DoorGlows;

	UPROPERTY()
	TArray<TObjectPtr<UPointLightComponent>> DoorLights;

	TArray<float> DoorOpen; // 0 : fermée
	bool bClay = false;

	UPROPERTY()
	TArray<TObjectPtr<UPointLightComponent>> Flames;

	UPROPERTY()
	TObjectPtr<class UDirectionalLightComponent> Moon;

	UPROPERTY()
	TObjectPtr<class USkyLightComponent> Sky;

	UPROPERTY()
	TObjectPtr<class UExponentialHeightFogComponent> Fog;

	UPROPERTY()
	TObjectPtr<class UPostProcessComponent> PP;

	int32 LightVersion = 0;
	bool bCellar = false;

	FArcFloorTheme Th;
	FRandomStream Rng;

	TArray<float> FlameBase;
	TArray<float> FlameFlicker;
	TArray<bool> FlameOfFloor;
	float PoseWait = 0.f;
	float Time = 0.f;
};
