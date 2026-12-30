// Les bandits du train : revolver, tromblon et dynamite, à pied, à cheval ou dans un chariot (ArcChariot). Vie, vitesse, dégâts et portée :
// la table de ArcMonster.cpp. Au galop, il rattrape le train, tire quelques secondes le long du wagon, puis saute à bord et finit à pied :
// aucun ne reste donc hors d'atteinte d'une épée. Les places, les trajets et le saut sont calculés dans ArcRideCore.h.
#pragma once

#include "CoreMinimal.h"
#include "ArcMonster.h"
#include "ArcBandits.generated.h"

namespace ArcMAnim { struct FInput; }
class AArcChariot;

/** Sa chevauchée, connue de tous les joueurs. */
USTRUCT()
struct FArcRide
{
	GENERATED_BODY()

	UPROPERTY()
	bool bOn = false;

	/** Passager d'un chariot : pas de cheval à lui. */
	UPROPERTY()
	bool bCart = false;

	/** Dans la voiture des voyageurs, à une fenêtre. Seat : sa place, dans le monde. */
	UPROPERTY()
	bool bWindow = false;

	/** Il sort par la petite porte d'un wagon (avec bWindow). Seat : devant la porte. */
	UPROPERTY()
	bool bDoor = false;

	/** Le cocher : assis, il tient les rênes. */
	UPROPERTY()
	bool bDriver = false;

	/** Le wagon est haut : il s'agrippe au bord au lieu d'atterrir de justesse. */
	UPROPERTY()
	bool bHigh = false;

	UPROPERTY()
	uint8 Coat = 0;         // robe du cheval

	UPROPERTY()
	FVector Seat = FVector::ZeroVector; // sa place dans le chariot

	UPROPERTY()
	float Yaw = 0.f;        // vers où galope le cheval

	UPROPERTY()
	double Start = 0.0;     // heure de son arrivée (ArcRide::At)

	UPROPERTY()
	double Leap = 0.0;      // heure du saut à bord ; 0 : pas encore

	UPROPERTY()
	double Go = 0.0;        // heure où son cheval, seul, se laisse distancer ; 0 : il est monté

	UPROPERTY()
	FVector Lane = FVector::ZeroVector; // sa place : le sol, dans l'axe du couloir

	UPROPERTY()
	FVector Out = FVector::ZeroVector; // en s'éloignant du train
};

UCLASS()
class ARCANES_API AArcBandit : public AArcMonster
{
	GENERATED_BODY()

public:
	AArcBandit();
	static bool IsBandit(EArcMonsterKind K) { return K >= EArcMonsterKind::BanditRevolver && K <= EArcMonsterKind::BanditDynamite; }

	/**
	 * Serveur : un bandit à cheval. Lane : le point du sol où galope le cheval, à côté du train ; Board : où il saute à bord ;
	 * TrainYaw : le sens de la marche ; Board.Z : la hauteur visée (380 pour l'étage d'une galerie, 0 pour son plancher).
	 * Si la place est prise, il en trouve une autre, au besoin de l'autre côté ; nullptr s'il n'y en a plus : réessayer plus tard.
	 * Il compte dans les ennemis restants dès qu'il apparaît. Late : il part de plus loin derrière, et met tant de secondes de plus.
	 */
	static AArcBandit* SpawnRider(UWorld* W, EArcMonsterKind K, const FVector& Lane, const FVector& Board, float TrainYaw, float HealthMul = 1.f, float DamageMul = 1.f, float Late = 0.f);

	/** Serveur, pour AArcChariot : un bandit de plus à bord du chariot. Seat : sa place sur le plancher ; After : quand il sautera, une fois le train rattrapé. */
	static AArcBandit* SpawnPassenger(AArcChariot& Cart, EArcMonsterKind K, const FVector& Seat, bool bDriver, const FVector& Board, float After, float HealthMul, float DamageMul);
	/** Serveur : un bandit de plus dans la voiture des voyageurs, qui sort par cette fenêtre (ArcTrain::WindowY) et se hisse sur le toit ; nullptr si elle est prise. */
	static AArcBandit* SpawnAtWindow(UWorld* W, EArcMonsterKind K, int32 Window, float HealthMul, float DamageMul);
	/** Serveur : la même chose, à pied, par la petite porte du wagon-prison (ArcTrain::ExitX) ; nullptr si quelqu'un en sort déjà. */
	static AArcBandit* SpawnAtDoor(UWorld* W, EArcMonsterKind K, float HealthMul, float DamageMul);
	/** Serveur : un bandit à pied qui prend la place de quelqu'un d'une mise en scène (ArcTroupe). InSkin : son modèle ; au saloon, ce sont les clients qui se battent. */
	static AArcBandit* SpawnFromCast(UWorld* W, EArcMonsterKind K, const FVector& Ground, float Yaw, FName InSkin, float HealthMul, float DamageMul);
	/** Serveur : quelqu'un est-il à cette fenêtre, ou en train d'en sortir ? */
	static bool IsWindowTaken(UWorld* W, int32 Window);
	/** Quelqu'un sort-il par la petite porte ? Vrai aussi chez les invités : la porte s'ouvre pour lui. */
	static bool IsAtDoor(const UWorld* W);
	/** Serveur : la place libre la plus proche de Lane pour un cheval ou un chariot ; Age : quand partir. Faux s'il n'y en a plus. */
	static bool FindLane(UWorld* W, bool bCart, float TrainYaw, FVector& InOutLane, FVector& InOutBoard, float& OutAge);
	/** Serveur : l'heure où un cheval libéré maintenant à cette place peut partir. */
	static double WhenLoose(UWorld* W, const FVector& Lane, const FVector& Out, float TrainYaw, double Start, const AActor* Me);
	/** Le galop d'un cheval, sans cavalier ou attelé. */
	static void PoseGalop(UArcModel& Mount, float At);
	static const TCHAR* CoatModel(int32 I);

	/** Serveur : plus de place à côté du train (pont, gare) : cavaliers et passagers sautent à bord dès qu'ils sont à sa hauteur. */
	static void ClearLanes(UWorld* W);

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;
	/** Au village ou sur la grande carte : les réglages des bandits de l'Ouest s'appliquent (ArcJeu::WestLife et suivants). */
	static bool InWest();
	virtual void Tick(float DeltaSeconds) override;
	virtual bool FillPack() override;

	/** Au saloon : ni revolver ni tromblon, il se bat à coups de poing. */
	bool IsBare() const { return bBare; }
	virtual const FArcMonsterDef& Own() const override;
	bool IsMounted() const { return Ride.bOn; }
	const FArcRide& GetRide() const { return Ride; }
	virtual bool IsOutboard() const override { return (Ride.bOn || bHovering) && !Ride.bDoor; }
	/** Serveur : harponné, il est arraché de sa selle et saute à bord plus tôt que prévu. */
	virtual void Unseat() override { JumpNow(); }
	/** Serveur : le chariot est détruit sous lui, il saute à bord tout de suite. */
	void JumpNow();
	/** Ce que l'animation doit savoir de plus que pour un autre ennemi. */
	void ReadAnim(ArcMAnim::FInput& In) const;

protected:
	virtual void BuildBody() override;
	/** Au train, à contre-jour : manteau et chapeau plus clairs, pour les voir. */
	void Lighten();
	virtual void ThinkAI(float Dt) override;
	virtual void PerformAttack() override;
	virtual void OnDied(AArcCharacterBase* Killer) override;
	virtual bool HoldsFirm() const override { return !IsHanging() && (Ride.bOn || bHovering || Super::HoldsFirm()); }
	/** Suspendu au bord, un choc lui fait lâcher prise. */
	virtual void OnStaggered() override;

private:
	UFUNCTION()
	void OnRep_Ride();

	void Shoot(float SpreadDeg);
	/** Au saloon : soûl, il attrape une bouteille et la lance. Vrai tant qu'il est occupé à ça. */
	bool HurlBottle(float Dt);
	void RideAlong(float Dt);
	void WaitAtWindow(float Dt);
	void LeaveDoor();
	void StartLeap();
	bool IsHanging() const;
	void Leap(float Dt);
	/** Il traverse les barrières du wagon quand il est à cheval ou en plein saut. */
	void PassThrough(bool bPass);
	void PoseHorse();

	UPROPERTY(ReplicatedUsing = OnRep_Ride)
	FArcRide Ride;

	/** Vers où il se tourne sur sa selle, par rapport au cheval (degrés). */
	UPROPERTY(Replicated)
	float Twist = 0.f;

	UPROPERTY(Replicated)
	bool bBare = false;

	/** Un autre corps que celui de son espèce ; vide : le sien. */
	UPROPERTY(Replicated)
	FName Skin;

	UPROPERTY()
	TObjectPtr<USceneComponent> HorseRoot;

	UPROPERTY()
	TObjectPtr<UArcModel> Horse;

	TWeakObjectPtr<AArcChariot> Cart;
	FVector Board = FVector::ZeroVector, LeapFrom = FVector::ZeroVector, Edge = FVector::ZeroVector; // Edge : où il s'agrippe, ou pose le bout des bottes
	float RideTime = 8.f;
	bool bOverboard = false;              // tombé du mauvais côté
	int32 ShotsLeft = 0;
	TWeakObjectPtr<class AArcBricole> Bottle; // celle qu'il va lancer
	FVector BottleAt = FVector::ZeroVector;
	float BottleLeft = 0.f, BottleCd = -1.f;
	float NextShot = 0.f;

	// chez chaque joueur
	bool bShownOn = false;
	float Phase = 0.f;
	float HatAge = 0.f;
};
