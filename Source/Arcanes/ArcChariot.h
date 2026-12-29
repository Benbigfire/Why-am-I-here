// Le chariot des bandits : deux chevaux, un cocher et trois passagers qui tirent, puis sautent à bord du train l'un après l'autre.
// Il est en bois : le feu lui fait plus mal. Détruit, une partie de ses passagers réussit à sauter ; les autres tombent.
// Vide, il se brise tout seul. Ses passagers sont de vrais bandits (ArcBandits) : la vague compte avec eux, pas avec le chariot.
#pragma once

#include "CoreMinimal.h"
#include "ArcCharacterBase.h"
#include "ArcChariot.generated.h"

class AArcBandit;
class UBoxComponent;

UCLASS()
class ARCANES_API AArcChariot : public AArcCharacterBase
{
	GENERATED_BODY()

public:
	AArcChariot();

	/**
	 * Serveur : Lane, le point du sol au milieu du chariot, dans l'axe du couloir ; Board, où ses passagers sautent à bord (Board.Z : la hauteur visée) ;
	 * TrainYaw, le sens de la marche ; Crew, le nombre de bandits à bord, cocher compris (2 à 4).
	 * Si la place est prise, il en trouve une autre ; nullptr s'il n'y en a plus : réessayer plus tard.
	 */
	static AArcChariot* Spawn(UWorld* W, const FVector& InLane, const FVector& Board, float TrainYaw, float HealthMul = 1.f, float DamageMul = 1.f, int32 Crew = 4);

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual float ReceiveHit(const FArcHit& Hit, AArcCharacterBase* Source) override;
	virtual FString GetDisplayName() const override { return TEXT("Chariot des bandits"); }
	virtual float GetVisualHeight() const override { return 270.f; }
	virtual FLinearColor HitClay() const override { return FLinearColor(0.34f, 0.18f, 0.08f); }
	virtual bool IsOutboard() const override { return true; }

	FVector GetLane() const { return Lane; }
	FVector GetOut() const { return Out; }
	float GetYaw() const { return Yaw; }
	double GetStart() const { return Start; }
	double GetGo() const { return Go; }
	/** Où sera ce point du chariot dans Ahead secondes. Seat : depuis le sol au milieu de la caisse, +X vers l'avant. */
	FVector PointAt(float Ahead, const FVector& Seat) const;

protected:
	virtual void OnDied(AArcCharacterBase* Killer) override;
	virtual float IncomingDamageMul(const FArcHit& Hit) const override;

private:
	UFUNCTION()
	void OnRep_Go();

	void Pose(float Dt);
	void Shatter();

	UPROPERTY(Replicated)
	FVector Lane = FVector::ZeroVector;

	UPROPERTY(Replicated)
	FVector Out = FVector::ZeroVector;

	UPROPERTY(Replicated)
	float Yaw = 0.f;

	/** Heure de son arrivée (ArcRide::At). */
	UPROPERTY(Replicated)
	double Start = 0.0;

	/** Heure où ses chevaux, libres, se laissent distancer ; 0 : le chariot roule. */
	UPROPERTY(ReplicatedUsing = OnRep_Go)
	double Go = 0.0;

	UPROPERTY(Replicated)
	uint8 Coats = 0;

	/** La caisse entière se touche, pas seulement son milieu. */
	UPROPERTY()
	TObjectPtr<UBoxComponent> Planks;

	UPROPERTY()
	TObjectPtr<USceneComponent> Hooks[2];

	UPROPERTY()
	TObjectPtr<UArcModel> Pair[2];

	TArray<TWeakObjectPtr<AArcBandit>> Riders;
	float HealthMul = 1.f;

	// chez chaque joueur
	float Roll = 0.f;        // tour de roue, degrés
	float Broken = -1.f;     // depuis qu'il est en morceaux
	float NextFlame = 0.f;
	bool bAflame = false;    // il brûlait encore quand il a été détruit
	FVector BrokenAt = FVector::ZeroVector;
};
