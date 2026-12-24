// Boss : la Matriarche des égouts (pieuvre géante au centre du bassin) et Vorgath (dragon qui plonge du ciel).
#pragma once

#include "CoreMinimal.h"
#include "ArcMonster.h"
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
	virtual bool IsWorthTargeting() const override { return bSurfaced; }

protected:
	virtual void BuildBody() override;
	virtual void ThinkAI(float Dt) override;
	virtual float IncomingDamageMul(const FArcHit& Hit) const override;

private:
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
};

UENUM()
enum class EArcDragonState : uint8
{
	Sky,
	Diving,
	Ground,
	Rising
};

/**
 * Vorgath : tourne au-dessus de l'arène et crache des traînées de feu (alertes au sol).
 * Il se pose toutes les 5 à 30 secondes : c'est là qu'on peut vraiment le blesser.
 * Le geler ou l'étourdir au sol le retient plus longtemps.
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

protected:
	virtual void BuildBody() override;
	virtual void ThinkAI(float Dt) override;
	virtual float IncomingDamageMul(const FArcHit& Hit) const override;
	virtual float FlyAmount() const override { return State == EArcDragonState::Ground ? 0.f : 1.f; }

private:
	void FlyTowards(const FVector& P, float Speed);
	void BreathLine();
	void GroundAttack();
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
	float GroundAtkCd = 1.5f;
	int32 GroundAtkIndex = 0;
	float AddsCd = 20.f;
	FVector LandPoint = FVector::ZeroVector;
	float Flap = 0.f;
};
