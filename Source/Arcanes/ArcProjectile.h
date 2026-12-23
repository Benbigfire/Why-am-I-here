// Projectile répliqué : flèches (vraies flèches), boules de feu (vraies boules), marteaux, orbes.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ArcTypes.h"
#include "ArcAbilities.h"
#include "ArcProjectile.generated.h"

class USphereComponent;
class UProjectileMovementComponent;
class UStaticMeshComponent;
class UPointLightComponent;
class AArcCharacterBase;

UENUM()
enum class EArcProjLook : uint8
{
	Orb,
	Arrow,
	Fireball,
	Hammer,
	Spit
};

UCLASS()
class ARCANES_API AArcProjectile : public AActor
{
	GENERATED_BODY()

public:
	AArcProjectile();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void LifeSpanExpired() override;

	/** Serveur : tire un projectile décrit par une capacité. */
	static AArcProjectile* Launch(UWorld* W, const FArcAbility& Ab, const FVector& From, const FVector& Dir, AArcCharacterBase* Src,
		float DamageScale = 1.f, bool bIgnite = false, AArcCharacterBase* AimTarget = nullptr, float BendDegPerSec = 0.f);

	UPROPERTY(Replicated)
	FLinearColor Color = FLinearColor::White;

	UPROPERTY(Replicated)
	float Size = 20.f;

	UPROPERTY(Replicated)
	float Speed = 3000.f;

	UPROPERTY(Replicated)
	EArcProjLook Look = EArcProjLook::Orb;

	UPROPERTY(Replicated)
	EArcElement Element = EArcElement::None;

private:
	UFUNCTION()
	void OnOverlap(UPrimitiveComponent* OverlappedComp, AActor* Other, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnBlock(UPrimitiveComponent* HitComp, AActor* Other, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit);

	void HitCharacter(AArcCharacterBase* C);
	void Impact(const FVector& Loc);
	void BuildLook();

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USphereComponent> Sphere;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UProjectileMovementComponent> Move;

	UPROPERTY()
	TObjectPtr<USceneComponent> LookRoot;

	UPROPERTY()
	TObjectPtr<UPointLightComponent> Light;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Trail;

	TArray<FVector> History;
	float HistAccum = 0.f;
	float Spin = 0.f;

	// Serveur
	FArcAbility Ability;
	float DamageScale = 1.f;
	bool bIgnite = false;
	int32 BouncesLeft = 0;
	/** Visée assistée : courbe très légèrement vers cette cible. */
	TWeakObjectPtr<AArcCharacterBase> BendTarget;
	float BendRate = 0.f;
	bool bDone = false;
	EArcTeam SourceTeam = EArcTeam::Neutral;
	TWeakObjectPtr<AArcCharacterBase> Source;
	TSet<TWeakObjectPtr<AArcCharacterBase>> AlreadyHit;
};
