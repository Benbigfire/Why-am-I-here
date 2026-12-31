// L'attaque du train, à l'écran : les wagons, la locomotive, le désert qui recule et les panneaux qui balaient les toits.
// Tout est local à chaque joueur et suit la distance parcourue ; le serveur ne réplique que l'ordre de marche (FArcTrainOrder).
// Pour agir sur le train depuis n'importe où : UArcTrain::Order(World, Cran), Speed, Distance. Seul le serveur donne les coups des panneaux.
// Les mesures, le parcours et l'horaire sont dans ArcTrainCore.h, le sol et les murs dans ArcMapCore (PlanTrain), les vagues dans AArcGameMode.
#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "ArcTrainCore.h"
#include "ArcTrain.generated.h"

class AArcCharacterBase;
class UDirectionalLightComponent;
class UMaterialInstanceDynamic;

namespace ArcTrain { struct FDrive; }

/** Cran du levier. L'arrêt est réservé au mode de jeu : le levier ne le propose pas. */
UENUM()
enum class EArcTrainNotch : uint8 { Stop, Slow, Cruise, Full };

/** L'ordre de marche, répliqué par AArcGameState : chaque machine en déduit la distance (ArcTrain::FDrive). */
USTRUCT()
struct FArcTrainOrder
{
	GENERATED_BODY()

	UPROPERTY()
	double T0 = 0.0;

	UPROPERTY()
	double D0 = 0.0;

	UPROPERTY()
	float V0 = 0.f;

	UPROPERTY()
	EArcTrainNotch Notch = EArcTrainNotch::Cruise;

	/** Heure du départ : le plan d'ouverture commence là. */
	UPROPERTY()
	double Began = 0.0;

	/** L'ordre est de s'arrêter en gare : garder l'allure pendant Hold, puis freiner doucement. */
	UPROPERTY()
	bool bStation = false;

	UPROPERTY()
	float Hold = 0.f;

	/** La dernière gare, sur la voie ; négatif : aucune encore. Elle reste en place quand le train repart. */
	UPROPERTY()
	double StationAt = -1.0;

	/** Où est le milieu de son quai le long du train arrêté. */
	UPROPERTY()
	float QuayY = 0.f;
};
class UArcModel;
class UInstancedStaticMeshComponent;
class UProceduralMeshComponent;
class UStaticMesh;
class UStaticMeshComponent;

UCLASS()
class ARCANES_API UArcTrain : public USceneComponent
{
	GENERATED_BODY()

public:
	UArcTrain();
	/** À appeler par l'arène quand l'étage du train est construit. */
	static UArcTrain* Build(AActor* Arena, int32 Seed);

	// ----- Conduire -----
	static ArcTrain::FDrive Drive(const UObject* WorldContext);
	static EArcTrainNotch Notch(const UObject* WorldContext);
	/** Serveur : le train part d'ici, à l'arrêt, et prend sa vitesse de croisière. */
	static void Depart(UWorld* W);
	/** Serveur : change d'allure. */
	static void Order(UWorld* W, EArcTrainNotch To);
	/** Serveur : s'arrêter à la prochaine gare, le quai à la hauteur de GroupY. Le train doit être à sa vitesse de croisière. */
	static void OrderStation(UWorld* W, float GroupY);
	/** Arrêté en gare, le quai est ouvert. */
	static bool InStation(const UObject* WorldContext);
	/** 1 : plan éloigné du départ ; 0 : vue du jeu. */
	static float Opening(const UObject* WorldContext);
	/** 1 : la gare entière à l'image, quand le train y arrive ; 0 : vue du jeu. */
	static float Showing(const UObject* WorldContext);
	/** Ce que fera le levier si on le tire maintenant. */
	static EArcTrainNotch Next(EArcTrainNotch Now);
	static const TCHAR* Verb(EArcTrainNotch To);
	/** Le levier est-il à portée de ce héros ? */
	static bool AtLever(const AArcCharacterBase& C);
	static FVector LeverSpot();
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void OnUnregister() override;

private:
	USceneComponent* Hook(USceneComponent* Under, const FVector& At, float Yaw);
	/** Un modèle du train : le nez vers +Y, l'origine sur le rail. */
	UArcModel* Car(const TCHAR* Model, USceneComponent* Under);
	/** Le crochet d'un wagon et de tout ce qu'il porte ; il suit la voie quand il est loin du groupe. */
	USceneComponent* Berth(float Y);
	/** Le paysage : la dalle numéro N remplit l'emplacement Slot avec sa terre, sa voie et son décor. */
	void LayTile(int64 N, int32 Slot);
	/** Place suivante de ce modèle sur la dalle ; At vide : rien ici. bAfar : sa version allégée, si elle existe. */
	void PutLot(const TCHAR* Model, int32 PerTile, int32 Slot, const FTransform* At, bool bShadow, bool bAfar);
	struct FLandLot;
	FLandLot* LotOf(const FString& Model, int32 PerTile, bool bShadow);
	/** Envoie à Unreal les lots qui ont changé. */
	void SendLots();
	/** Matière qui se courbe avec la voie. */
	UMaterialInstanceDynamic* LandPaint(UObject* Outer);
	void BuildCars();
	void MoveLand(double Dist);
	/** La vallée : des images plates superposées, chacune à sa vitesse (ArcTrain::Fonds). */
	void BuildFonds();
	/** Une nappe de Nu x Nv cases, sans collision ni ombre ; At : la place d'un coin, de (0, 0) à (Nu, Nv). */
	UProceduralMeshComponent* AddFond(int32 Nu, int32 Nv, TFunctionRef<FVector(int32, int32)> At, UMaterialInterface* Look);
	void MoveFonds(double Dist);
	/** Fumée au-dessus du train, poussière et cailloux le long des roues : trois lots, déplacés à chaque image. */
	void BuildRush();
	void MoveRush(double Dist, float Pace);
	/** Pose sur la voie courbe une chose qui la suit. */
	void OnRail(USceneComponent* H, float Y, float Z) const;
	/** Le milieu de ce que montre l'image : c'est autour de lui que la voie se courbe. */
	void MoveFocus(float Dt);
	void MoveStation(double Dist);
	void MoveWheels(double Now, double Dist);
	void MoveSmoke(double Now, float Pace);
	void MoveSigns(double Now, double Dist, float V);
	void MoveLever(float Dt);
	void Strike(int32 Side, AArcCharacterBase& C);

	/** Un panneau en route, ou en attente hors de vue. */
	struct FBoard
	{
		int64 K = -1;
		bool bArmed = false;    // décidé quand la bande rouge apparaît : pas de panneau entre deux vagues
		uint32 Told = 0;        // wagons déjà avertis, un bit chacun
		float LastY = 0.f;
		double HitAt = -10.0;
	};
	static constexpr int32 MaxBoards = 2;
	FBoard Boards[MaxBoards];

	/** Les deux enseignes de chaque emplacement ; une seule est visible. */
	UPROPERTY()
	TArray<TObjectPtr<UArcModel>> Signs;

	UPROPERTY()
	TArray<TObjectPtr<USceneComponent>> SignHooks;

	UPROPERTY()
	TArray<TObjectPtr<UArcModel>> Cars;

	UPROPERTY()
	TObjectPtr<UArcModel> Loco;

	/** Un crochet par wagon, puis le tender et la locomotive ; BerthY : leur milieu quand la voie est droite. */
	UPROPERTY()
	TArray<TObjectPtr<USceneComponent>> Berths;

	TArray<float> BerthY;

	/** Le quai, la maison de la gare et le panneau qui l'annonce : ils reculent avec le paysage. */
	UPROPERTY()
	TObjectPtr<USceneComponent> StationHook;

	UPROPERTY()
	TObjectPtr<USceneComponent> CallHook;
	/** Le tapis qui mène au marchand : il se déroule à l'arrêt, du wagon plat jusqu'au quai. */
	UPROPERTY()
	TObjectPtr<USceneComponent> Carpet;
	float Rolled = 0.f;

	UPROPERTY()
	TObjectPtr<UArcModel> Lever;

	/** La petite porte du wagon-prison, de 0 (fermée) à 1. */
	float Ajar = 0.f;

	/** Tout le paysage : un seul crochet qui recule. */
	UPROPERTY()
	TObjectPtr<USceneComponent> Land;

	UPROPERTY()
	TArray<TObjectPtr<UProceduralMeshComponent>> Fonds;
	/** Ce qui monte à bord plus tard, gardé en mémoire tant que le train existe. */
	TArray<TSharedPtr<struct FStreamableHandle>> Ready;
	/** Le ciel peint, avec son soleil. */
	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> SkyPaint;

	UPROPERTY()
	TArray<TObjectPtr<UMaterialInstanceDynamic>> FondPaints;


	/** Fumée, poussière, cailloux. */
	UPROPERTY()
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> Rush;
	TArray<FTransform> RushAt;
	bool bRushed = false;

	/** Le bout du monde : le ciel. */
	UPROPERTY()
	TObjectPtr<USceneComponent> Rim;

	/** Un lot par modèle, et un autre pour sa version vue de loin. */
	UPROPERTY()
	TMap<FName, TObjectPtr<UInstancedStaticMeshComponent>> Lots;

	/** Les places d'un lot : chaque dalle a les siennes, refaites quand elle arrive devant ou change de finesse. Unreal ne reçoit que celles qui servent. */
	struct FLandLot
	{
		TArray<FTransform> Places;
		TBitArray<> Taken;
		bool bDirty = false;
	};
	TMap<FName, FLandLot> LotPlaces;
	TSet<FName> NoLots;               // modèles absents : inutile de les chercher à chaque dalle
	bool bAfarTile = false;           // la dalle qu'on remplit est vue de loin
	bool Afar[ArcTrain::MaxSlots] = {};

	UPROPERTY()
	TArray<TObjectPtr<UMaterialInstanceDynamic>> LandPaints;

	UPROPERTY()
	TObjectPtr<UDirectionalLightComponent> Sun;

	ArcTrain::FReach Reach = ArcTrain::ReachFar; // choisi avec la qualité, à la construction du train
	int64 Laid[ArcTrain::MaxSlots];
	/** Plan large ou cinématique : le paysage courbé reste dessiné jusqu'à la brume. */
	void ShowWide(bool bOn);
	void WidenMesh(UStaticMesh* Mesh);
	bool bWide = false;
	TMap<UStaticMesh*, TPair<FVector, FVector>> TrueBounds; // les marges d'origine des modèles, à rendre après le plan large ; Lots les garde en mémoire
	int64 Epoch = -1;                 // voyage en cours : les places sont comptées depuis son départ
	TMap<FName, int32> Used;          // places déjà prises par la dalle qu'on remplit
	float Way = 0.f;                  // courbe de la voie en ce moment
	float Focus = 0.f, Plat = 2990.f; // le train est droit à moins de Plat de Focus (ArcTrain::Curve)
	bool bFocused = false;
	double StationAt = -1.0;          // la gare autour de laquelle le paysage est posé
	float LastQuay = 0.f;             // où était le milieu du quai à l'image d'avant
	float SunYaw = 0.f;
	float LeverPitch = 0.f;
	EArcTrainNotch Heard = EArcTrainNotch::Cruise;
	double Called = -1.0;             // gare déjà annoncée

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Smoke;

	/** Une même personne n'est touchée qu'une fois par panneau. */
	TMap<TWeakObjectPtr<AArcCharacterBase>, double> Struck;
	int32 Plan = 0;
};
