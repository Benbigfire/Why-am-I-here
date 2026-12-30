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
	Spit,
	Lance,  // lance de sang ou d'os du nécromancien
	Book,   // son livre, parti croquer tout seul
	Note,
	Bubble, // bulle du clerc
	Blade,  // onde du coup de grâce
	Bullet  // balle des bandits
};

/** Une pièce de pâte du projectile, animée par une formule du temps (rejouable par paliers). */
USTRUCT()
struct FArcProjPart
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Comp = nullptr;

	FVector Pos = FVector::ZeroVector;
	FQuat Rot = FQuat::Identity;
	FVector Scale = FVector::OneVector;
	FRotator Sway = FRotator::ZeroRotator;   // balancement, en degrés
	FRotator Spin = FRotator::ZeroRotator;   // degrés/s, autour des axes de la pièce
	float Pulse = 0.f;                       // gonflement, en part de la taille
	float Freq = 14.f;
	float Phase = 0.f;
	float Jerk = 0.f;                        // foudre : change de pose par à-coups, tant de fois par seconde
	bool bTail = false;                      // queue : s'allonge en X avec la distance parcourue
	float Shed = 0.f;                        // > 0 : morceau semé derrière, qui rapetisse pendant cette durée puis recommence
	FVector Drift = FVector::ZeroVector;     // dérive d'un morceau semé, cm/s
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
	virtual void PostNetReceiveVelocity(const FVector& NewVelocity) override;

	/** Serveur : tire un projectile décrit par une capacité. */
	static AArcProjectile* Launch(UWorld* W, const FArcAbility& Ab, const FVector& From, const FVector& Dir, AArcCharacterBase* Src,
		float DamageScale = 1.f, bool bIgnite = false, AArcCharacterBase* AimTarget = nullptr, float BendDegPerSec = 0.f,
		const TSet<TWeakObjectPtr<AArcCharacterBase>>* Skip = nullptr);

	/** Serveur : ne touche plus aucun personnage plus loin que cela de son départ, quelle que soit la fluidité du jeu. */
	void LimitReach(float Distance) { ReachFrom = GetActorLocation(); MaxReach = Distance; }

	FLinearColor ShownColor() const;
	bool IsHostileTo(const AArcCharacterBase* C) const;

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

	/** Tiré par un ennemi : même forme et même couleur pour tous, qu'on ne confond pas avec nos sorts. */
	/** Couleur du trait des balles : blanc pour le pistolero, or pour une balle renvoyée par un bouclier. */
	UPROPERTY(Replicated)
	bool bWhiteLine = false;

	UPROPERTY(ReplicatedUsing = OnRep_Hostile)
	bool bHostile = false;

	/** Tourne autour du lanceur : le serveur le place, il ne vole pas. */
	UPROPERTY(Replicated)
	bool bOrbit = false;

	/** Parti vers un cavalier ou un chariot, à côté du train : le bord des wagons ne l'arrête pas. */
	UPROPERTY(Replicated)
	bool bPastDecor = false;

private:
	UFUNCTION()
	void OnOverlap(UPrimitiveComponent* OverlappedComp, AActor* Other, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnBlock(UPrimitiveComponent* HitComp, AActor* Other, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit);

	void HitCharacter(AArcCharacterBase* C);
	/** Serveur : paré par le bouclier du guerrier, le tir repart chez son tireur. */
	void SendBack(AArcCharacterBase* By, float Force);
	void Impact(const FVector& Loc);
	/** Fin du vol d'un projectile qui revient. Rend faux s'il ne revient pas. */
	bool TurnBack();
	void TickReturn();
	FVector SmashFrom = FVector::ZeroVector; // où il était à l'image d'avant : un tir rapide ne saute pas par-dessus une caisse
	void TickOrbit(float Dt);
	void TickPulse(float Dt);
	void BuildLook();

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USphereComponent> Sphere;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UProjectileMovementComponent> Move;

	UPROPERTY()
	TObjectPtr<USceneComponent> LookRoot;

	UPROPERTY()
	TObjectPtr<UPointLightComponent> Light;

	// Apparence : pièces de pâte (référence rendue valable jusqu'au prochain ajout)
	FArcProjPart& AddPiece(const TCHAR* Piece, const FVector& Pos, const FQuat& Rot, const FVector& Scale, const FLinearColor& Tint, float Glow, bool bTurns = true);
	/** Morceaux semés derrière le projectile, décalés régulièrement. */
	void AddShed(const TCHAR* Piece, int32 N, float Period, float PieceScale, const FLinearColor& Tint, float Glow, const FVector& Drift);
	void AddTail(float Back, float Length, float Width, const FLinearColor& Tint, float Glow);
	void AddLight(float Intensity, float Radius);
	void BuildFire(float K, int32 Flames);
	void BuildArrow();
	void BuildHammer();
	void BuildDrop(float K);
	void BuildLance(float K);
	void BuildBook();
	void BuildOrb(float K);
	void BuildNote(float K);
	void BuildBubble(float K);
	void BuildBlade(float K);
	void BuildDanger();
	void BuildBullet();
	UFUNCTION()
	void OnRep_Hostile();
	void PoseLook();

	UPROPERTY()
	TArray<FArcProjPart> Pieces;

	FQuat LookBase = FQuat::Identity;
	FRotator LookSpin = FRotator::ZeroRotator;   // rotation de l'ensemble, degrés/s
	FVector LaunchedFrom = FVector::ZeroVector;
	float LookAge = 0.f;
	float FullSize = 20.f;  // taille d'origine : les formes sont composées pour elle...
	float LookScale = 1.f;  // ... puis tout est réduit d'un coup (ArcLisible::SpellSize)
	float LightPeak = 0.f;

	// Serveur
	FArcAbility Ability;
	float DamageScale = 1.f;
	bool bIgnite = false;
	int32 BouncesLeft = 0;
	/** Visée assistée : courbe très légèrement vers cette cible. */
	TWeakObjectPtr<AArcCharacterBase> BendTarget;
	float BendRate = 0.f;
	bool bDone = false;
	FVector ReachFrom = FVector::ZeroVector;
	float MaxReach = 0.f; // 0 : sans limite
	bool bReturning = false;
	float OrbitDeg = 0.f;
	float OrbitTurn = 0.f;
	float PulseLeft = 0.f;
	EArcTeam SourceTeam = EArcTeam::Neutral;
	TWeakObjectPtr<AArcCharacterBase> Source;
	TSet<TWeakObjectPtr<AArcCharacterBase>> AlreadyHit;
};
