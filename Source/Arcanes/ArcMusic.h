// La guitare du musicien : jouer pour les alliés (vitesse) ou contre les ennemis (notes qui les cherchent), L2 pour changer.
// Présent sur tous les héros, sans effet pour les autres classes. Les chiffres sont dans ArcAbilities.cpp (« accord » et « notes »).
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ArcMusic.generated.h"

class AArcHero;
class AArcCharacterBase;
class AArcProjectile;
class UAudioComponent;
struct FArcAbility;
struct FArcKit;

UCLASS()
class ARCANES_API UArcMusic : public UActorComponent
{
	GENERATED_BODY()

public:
	UArcMusic();
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Seul le musicien a une guitare. */
	bool CanUse() const;
	/** La guitare envoie des notes aux ennemis ; sinon elle donne du rythme aux alliés. */
	bool IsAttacking() const { return bAttack; }
	/** Joueur local : change de mode. */
	void Switch();
	/** Met l'attaque de base du mode en cours dans le kit. */
	void ApplyTo(FArcKit& Kit) const;
	/** L'attaque de base de l'autre mode, pour montrer ce que la touche va donner. */
	FArcAbility OtherMode() const;

	/** Il joue l'accord : il continue de marcher à pleine vitesse. */
	bool IsStrolling() const;
	/** Sorts automatiques, mode soutien : quelqu'un va manquer de rythme. */
	bool WantsChord() const;
	/** Le rythme raccourcit l'attente entre deux attaques de base. */
	static float Pace(const AArcCharacterBase& C, int32 Slot);

	// ----- Serveur -----
	/** L'accord : du rythme pour tous les alliés autour. */
	void Strum(const FArcAbility& A);
	/** Il vient de jouer : une simple note pour l'attaque de base, un morceau pour un sort. Chez tous les joueurs. */
	void Accompany(const FArcAbility& A);
	/** L'ennemi qu'une note va chercher : proche et visible, avec un peu de hasard pour que deux notes se partagent. */
	static AArcCharacterBase* Listener(const AArcProjectile& Note, const AArcCharacterBase* Src);

	/** Notes de pâte qui s'envolent en rond jusqu'à Radius (local). */
	static void Notes(UWorld* W, const FVector& At, float Radius, int32 Num);

private:
	UFUNCTION(Server, Reliable)
	void ServerSetAttack(bool bOn);
	UFUNCTION(NetMulticast, Unreliable)
	void MulticastPlay(float Radius, uint8 Num, FName Tune);
	/** Note : sa place dans la gamme du mode. */
	UFUNCTION(NetMulticast, Unreliable)
	void MulticastNote(float Radius, uint8 Note, bool bBite);
	UFUNCTION()
	void OnRep_Attack();

	AArcHero* Hero() const;
	void SetAttack(bool bOn);

	UPROPERTY(ReplicatedUsing = OnRep_Attack)
	bool bAttack = false;

	/** Le morceau du dernier sort, chez chaque joueur : le suivant le remplace. */
	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> Solo;
	uint8 LastNote = 0; // serveur
};
