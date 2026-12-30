// Le coffre-fort du train : la dynamite l'abîme, puis il s'ouvre et donne des pièces à chaque héros. Réglages : ArcDynamiteCore.h.
// À la banque du village, la grande porte ronde est le même : ouverte, elle laisse entrer dans la chambre forte. Les pièces sont
// alors dans les petits coffres du fond, qui s'ouvrent quand un héros s'en approche.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ArcCoffreFort.generated.h"

class UArcModel;
class UBoxComponent;
class UPointLightComponent;

UENUM()
enum class EArcCoffreFort : uint8
{
	Train,
	Chambre, // la grande porte ronde, avec les murs de la chambre forte
	Petit    // un coffre de la chambre forte
};

UCLASS()
class ARCANES_API AArcCoffreFort : public AActor
{
	GENERATED_BODY()

public:
	AArcCoffreFort();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	/** Serveur : le pose au sol ; la porte regarde vers Yaw. */
	static AArcCoffreFort* Spawn(UWorld* W, const FVector& Ground, float Yaw, EArcCoffreFort InStyle = EArcCoffreFort::Train);
	/** Serveur : la grande porte de la banque et les petits coffres derrière elle, selon le plan du village. */
	static AArcCoffreFort* SpawnBank(UWorld* W);
	virtual void Destroyed() override;
	/** Serveur : ouvert d'un coup, pour qui passe la salle. */
	void OpenNow();
	/** La dynamite l'ouvre-t-elle ? Pas les petits coffres. */
	bool IsTarget() const { return Style != EArcCoffreFort::Petit; }
	/** Au-dessus de lui, où l'on compte les explosions. */
	float SignHigh() const { return Style == EArcCoffreFort::Chambre ? 370.f : 250.f; }
	/** Le coffre encore fermé le plus proche, à moins de Range (cm), ou nullptr. */
	static AArcCoffreFort* Nearest(const UWorld* W, const FVector& At, float Range);

	/** Serveur : une explosion l'a touché. */
	void Blast();
	bool IsOpen() const { return Hits >= Needed; }
	int32 GetHits() const { return Hits; }
	int32 GetNeeded() const { return Needed; }
	/** Où tombe la dynamite qu'on lui envoie : au pied de la porte. */
	FVector Front() const;

private:
	UFUNCTION()
	void OnRep_Hits();

	void SpillCoins();
	/** La grande porte est ouverte : on peut passer, sur cette machine. */
	void OpenWay();
	/** Les murs de la chambre forte s'abaissent quand un héros est dedans : ils le cacheraient. */
	void LowerWalls(float DeltaSeconds);
	/** Un héros est-il assez près d'un petit coffre pour l'ouvrir ? */
	bool HeroNear(float Reach) const;

	UPROPERTY(Replicated)
	EArcCoffreFort Style = EArcCoffreFort::Train;

	/** Serveur : les petits coffres de cette chambre forte. */
	UPROPERTY()
	TArray<TObjectPtr<AArcCoffreFort>> Inside;

	UPROPERTY(ReplicatedUsing = OnRep_Hits)
	uint8 Hits = 0;

	UPROPERTY(Replicated)
	uint8 Needed = 3;

	UPROPERTY()
	TObjectPtr<UBoxComponent> Block;

	UPROPERTY()
	TObjectPtr<USceneComponent> Shake;

	UPROPERTY()
	TObjectPtr<UArcModel> Body;

	UPROPERTY()
	TObjectPtr<UPointLightComponent> Light;

	float Since = 100.f; // depuis la dernière explosion
	bool bSpilled = false;
	bool bPaid = false;
	int32 Coins = 0;
	float Flat = 0.f; // 1 : murs abaissés
};
