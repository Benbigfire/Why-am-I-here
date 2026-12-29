// Les bandits du train : revolver, tromblon et dynamite, à pied ou à cheval. Vie, vitesse, dégâts et portée : la table de ArcMonster.cpp.
// À cheval, il rattrape le train, tire quelques secondes au galop le long du wagon, puis saute à bord et finit à pied :
// aucun ne reste donc hors d'atteinte d'une épée.
#pragma once

#include "CoreMinimal.h"
#include "ArcMonster.h"
#include "ArcBandits.generated.h"

namespace ArcMAnim { struct FInput; }

/** Sa chevauchée, connue de tous les joueurs. */
USTRUCT()
struct FArcRide
{
	GENERATED_BODY()

	UPROPERTY()
	bool bOn = false;

	UPROPERTY()
	uint8 Coat = 0;         // robe du cheval

	UPROPERTY()
	float Yaw = 0.f;        // vers où galope le cheval

	UPROPERTY()
	double Leap = 0.0;      // heure du saut à bord ; 0 : pas encore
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
	 * TrainYaw : le sens de la marche. Il compte dans les ennemis restants dès qu'il apparaît.
	 */
	static AArcBandit* SpawnRider(UWorld* W, EArcMonsterKind K, const FVector& Lane, const FVector& Board, float TrainYaw, float HealthMul = 1.f, float DamageMul = 1.f);

	/** Serveur : plus de place à côté du train (pont, tunnel) : tous les cavaliers sautent à bord dès qu'ils sont à sa hauteur. */
	static void ClearLanes(UWorld* W);

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual bool FillPack() override;

	/** Au saloon : ni revolver ni tromblon, il se bat à coups de poing. */
	bool IsBare() const { return bBare; }
	virtual const FArcMonsterDef& Own() const override;
	bool IsMounted() const { return Ride.bOn; }
	/** Ce que l'animation doit savoir de plus que pour un autre ennemi. */
	void ReadAnim(ArcMAnim::FInput& In) const;

protected:
	virtual void BuildBody() override;
	virtual void ThinkAI(float Dt) override;
	virtual void PerformAttack() override;
	virtual void OnDied(AArcCharacterBase* Killer) override;
	virtual bool HoldsFirm() const override { return Ride.bOn || Ride.Leap > 0.0 || Super::HoldsFirm(); }

private:
	UFUNCTION()
	void OnRep_Ride();

	void Shoot(float SpreadDeg);
	void RideAlong(float Dt);
	void Leap(float Dt);
	/** Il traverse les barrières du wagon quand il est à cheval ou en plein saut. */
	void PassThrough(bool bPass);
	void PoseHorse(float Dt);
	void DropHorse();

	UPROPERTY(ReplicatedUsing = OnRep_Ride)
	FArcRide Ride;

	/** Vers où il se tourne sur sa selle, par rapport au cheval (degrés). */
	UPROPERTY(Replicated)
	float Twist = 0.f;

	UPROPERTY(Replicated)
	bool bBare = false;

	UPROPERTY()
	TObjectPtr<USceneComponent> HorseRoot;

	UPROPERTY()
	TObjectPtr<UArcModel> Horse;

	FVector Lane = FVector::ZeroVector, Board = FVector::ZeroVector, LeapFrom = FVector::ZeroVector;
	float RideAge = 0.f, RideTime = 8.f;
	int32 ShotsLeft = 0;
	float NextShot = 0.f;

	// chez chaque joueur
	bool bShownOn = false;
	float Phase = 0.f;
	float HorseGone = -1.f;   // depuis que le cheval est seul
	FVector HorseAt = FVector::ZeroVector;
	float HatAge = 0.f;
};
