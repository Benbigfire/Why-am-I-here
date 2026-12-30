// Boss : la Matriarche des égouts (pieuvre géante au centre du bassin) et Vorgath (dragon qui plonge du ciel).
#pragma once

#include "CoreMinimal.h"
#include "ArcMonster.h"
#include "ArcVorgathCore.h"
#include "ArcBosses.generated.h"

/**
 * La Matriarche : immobile au centre du bassin. Elle fait jaillir des tentacules dans l'eau près des héros,
 * couvre les bords de son encre toxique, et ne remonte à la surface (vulnérable) que par moments.
 * Astuce : la foudre dans l'eau la frappe aussi, et tuer ses tentacules la blesse et la force à remonter.
 */
UCLASS()
class ARCANES_API AArcBossOctopus : public AArcMonster
{
	GENERATED_BODY()

public:
	AArcBossOctopus();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void Tick(float DeltaSeconds) override;
	void OnTentacleKilled();
	bool IsSurfaced() const { return bSurfaced; }
	/** Pendant sa présentation : hors de l'eau sans que le combat commence, puis de nouveau dessous. */
	void ShowOff(bool bUp);
	virtual bool IsWorthTargeting() const override { return bSurfaced; }

protected:
	virtual void BuildBody() override;
	virtual void ThinkAI(float Dt) override;
	virtual float IncomingDamageMul(const FArcHit& Hit) const override;
	virtual bool HoldsFirm() const override { return Super::HoldsFirm() || !bSurfaced; }

private:
	float GroupLife() const;
	void SummonTentacle(AArcCharacterBase* Near);
	void SetSurfaced(bool b);

	UPROPERTY(Replicated)
	bool bSurfaced = false;

	float SurfaceVis = 0.f;
	float PhaseLeft = 10.f;
	float TentacleCd = 3.f;
	float InkCd = 14.f;
	float SpitCd = 1.5f;
	float AddsCd = 18.f;
	int32 KilledThisDive = 0;
	int32 KillsToSurface = 2;
	int32 Spits = 0;
	TArray<FVector> Rising; // tentacules annoncés, pas encore sortis
};

UENUM()
enum class EArcDragonState : uint8
{
	Sky,
	Diving,
	Ground,
	Rising
};

/** Un souffle de Vorgath, tel que tous les joueurs doivent le voir. */
USTRUCT()
struct FArcBreathRep
{
	GENERATED_BODY()

	UPROPERTY()
	uint8 Serial = 0;           // change à chaque souffle

	UPROPERTY()
	bool bOn = false;           // faux : interrompu, ou rien encore

	UPROPERTY()
	bool bSky = false;

	UPROPERTY()
	FVector A = FVector::ZeroVector;   // au sol : sa place ; dans le ciel : début de la bande

	UPROPERTY()
	FVector B = FVector::ZeroVector;

	UPROPERTY()
	float Yaw = 0.f;

	UPROPERTY()
	float Side = 1.f;

	UPROPERTY()
	double FireAt = 0.0;        // heure du serveur où le feu commence
};

/**
 * Vorgath : tourne au-dessus de l'arène et balaie le sol d'un grand jet de feu, puis se pose : c'est là qu'on peut vraiment le blesser.
 * Au sol, il marche vers les héros (ArcVorgathCore) : morsure, griffes, coup de queue s'il est pris à revers, et un souffle qui
 * balaie devant lui et le laisse un instant à bout de souffle. Le geler ou l'étourdir au sol le retient plus longtemps.
 */
UCLASS()
class ARCANES_API AArcBossDragon : public AArcMonster
{
	GENERATED_BODY()

public:
	AArcBossDragon();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void Tick(float DeltaSeconds) override;
	EArcDragonState GetDragonState() const { return State; }
	virtual bool IsWorthTargeting() const override { return State == EArcDragonState::Ground; }
	/** D'où sort le feu. */
	FVector GetMouth() const;

protected:
	virtual void BuildBody() override;
	virtual void ThinkAI(float Dt) override;
	virtual float IncomingDamageMul(const FArcHit& Hit) const override;
	virtual bool HoldsFirm() const override { return Super::HoldsFirm() || State != EArcDragonState::Ground; } // en vol, rien ne le fait tomber
	virtual float FlyAmount() const override { return State == EArcDragonState::Ground ? 0.f : 1.f; }

private:
	void FlyTowards(const FVector& P, float Speed);
	TArray<AArcCharacterBase*> LivingHeroes() const;
	/** Souffle du ciel : une bande au sol qui passe par un héros. */
	void SkyBreath();
	/** Serveur : au sol, il suit les ordres d'ArcVorgathCore. */
	void Stalk(float Dt);
	void Strike(ArcVorgath::EMove Move);
	/** Le coup annoncé, prêt à tomber. */
	FTimerHandle StrikeTimer;
	void StartBreath(const ArcVorgath::FBreath& B);
	/** Serveur : avance le jet et brûle ceux qu'il traverse. */
	void TickBreath(float Dt);
	void StopBreath();

	UFUNCTION(NetMulticast, Unreliable)
	void MulticastWarn(FVector Loc, float Yaw, uint8 Move);

	/** Là où il va se poser. */
	UFUNCTION(NetMulticast, Unreliable)
	void MulticastWarnLanding(FVector Loc, float Radius, float Seconds);

	UFUNCTION()
	void OnRep_Breath();

	UPROPERTY(ReplicatedUsing = OnRep_Breath)
	FArcBreathRep BreathRep;

	UPROPERTY()
	TObjectPtr<class AArcDragonBreath> BreathFx;

	ArcVorgath::FBrain Brain;
	ArcVorgath::FBreath Breath;
	bool bBreathing = false;
	float BreathTime = 0.f;     // < 0 : annonce, >= 0 : le feu est parti
	int32 BreathStep = 0;
	std::vector<ArcVorgath::FEmber> Fires; // feux que ce souffle laisse au sol
	TArray<TWeakObjectPtr<AArcCharacterBase>> Burnt; // une seule brûlure par souffle

	FVector PickLanding() const;

	UPROPERTY(Replicated)
	EArcDragonState State = EArcDragonState::Sky;

	UPROPERTY()
	TObjectPtr<USceneComponent> WingL;

	UPROPERTY()
	TObjectPtr<USceneComponent> WingR;

	float Orbit = 0.f;
	float StateTime = 0.f;
	float NextLand = 8.f;
	float BreathCd = 3.f;
	float AddsCd = 20.f;
	FVector LandPoint = FVector::ZeroVector;
	float Flap = 0.f;
};
