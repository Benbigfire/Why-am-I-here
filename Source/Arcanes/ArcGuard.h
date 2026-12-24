// Le bouclier du guerrier : la touche, le regard, les coups arrêtés. La règle elle-même est dans ArcGuardCore.
// Tenir la touche bloque ce qui vient de devant ; l'appuyer juste avant le coup le pare : l'attaquant est sonné et marqué,
// un tir repart chez son tireur. Présent sur tous les héros, sans effet pour les autres classes.
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ArcGuardCore.h"
#include "ArcGuard.generated.h"

class AArcHero;
class AArcCharacterBase;
struct FArcHit;

UCLASS()
class ARCANES_API UArcGuard : public UActorComponent
{
	GENERATED_BODY()

public:
	UArcGuard();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* Tick) override;

	/** Le bouclier de ce personnage, nullptr si ce n'est pas un héros. */
	static UArcGuard* Of(const AActor* Actor);

	/** Seul le guerrier a un bouclier. */
	bool CanUse() const;
	/** Le bouclier est levé en ce moment (pas pendant un sort, une roulade ou un étourdissement). */
	bool IsUp() const;
	/** Le joueur tient la touche : l'attaque de base attend. */
	bool IsWanted() const;
	float MoveScale() const { return IsUp() ? Tuning.Move : 1.f; }

	// ----- Commandes locales -----
	void Press();
	void Release();

	// ----- Serveur -----
	/** Un coup arrive sur le héros. Vrai : paré, rien ne passe. Sinon H est réduit si le bouclier l'a bloqué. */
	bool Stop(FArcHit& H, AArcCharacterBase* Source);
	/** Un tir arrive. Vrai : il est renvoyé, avec cette force. */
	bool ReturnsShot(const FVector& From, float& OutForce);

	ArcGuard::FTuning Tuning;

private:
	UFUNCTION(Server, Reliable)
	void ServerHold(bool bHold, bool bAuto, float Yaw);
	UFUNCTION(Server, Unreliable)
	void ServerAim(bool bAuto, float Yaw);
	/** La garde s'est brisée : il faut rappuyer. */
	UFUNCTION(Client, Reliable)
	void ClientDrop();
	UFUNCTION(NetMulticast, Unreliable)
	void MulticastResult(uint8 Result, FVector_NetQuantize At);

	AArcHero* Hero() const;
	float AngleTo(const FVector& From) const;
	/** Vers où tenir le bouclier : la souris ou le stick droit, sinon le coup le plus pressant. */
	float WantedYaw() const;
	float ThreatYaw() const;
	void Counter(AArcCharacterBase* Source);

	UPROPERTY(Replicated)
	bool bHeld = false;

	ArcGuard::FGuard Core;    // serveur
	bool bWanted = false;     // joueur local
	bool bAutoYaw = true;
	float HeldYaw = 0.f;
	double NextAim = 0.0;
};
