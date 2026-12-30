// Le pistolero : revolver ou tromblon, L2 pour changer, et ses tirs à lui. Présent sur tous les héros, sans effet pour les autres classes.
// À partir de l'Ouest, une arme fabriquée à la table (ArcForge) prend la place du revolver : L2 passe d'elle au tromblon, qu'il garde toujours.
// Les chargeurs sont dans ArcPistoleroCore.h, les chiffres des tirs dans ArcAbilities.cpp (« revolver ») et ApplyTo, la dynamite dans ArcPetard.h.
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ArcAbilities.h"
#include "ArcPistoleroCore.h"
#include "ArcPistolero.generated.h"

class AArcHero;
class AArcCharacterBase;
class UStaticMeshComponent;

UCLASS()
class ARCANES_API UArcPistolero : public UActorComponent
{
	GENERATED_BODY()

public:
	UArcPistolero();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Seul le pistolero a ces armes. */
	bool CanUse() const;
	bool HasBlunder() const { return bBlunder; }
	/** Joueur local : change d'arme. */
	void Switch();
	/** Le kit a encore l'attaque du revolver : la retient, avant que la table ne la remplace. */
	void Keep(const FArcKit& Kit);
	/** Met l'attaque de l'arme en main dans le kit. À appeler après UArcForge::ApplyTo. */
	void ApplyTo(FArcKit& Kit);
	/** Le modèle de l'arme fabriquée, déjà dans sa main : caché pendant qu'il tient le tromblon. */
	void KeepForged(const TArray<UStaticMeshComponent*>& Parts);
	/** Le même kit avec l'attaque du revolver : les cartes ne parlent que d'elle. */
	FArcKit Plain(const FArcKit& Kit) const;
	/** Nom du sort de l'autre arme, pour son icône. */
	FName OtherId() const;
	/** Montre l'arme en main, l'autre à sa place, ou aucune (à mains nues). */
	void ShowGuns(bool bBare) const;

	// ----- Chargeurs (joueur local et serveur, chacun les siens) -----
	int32 Loaded(bool bOther) const;
	int32 MagSize(bool bOther) const;
	/** Attente avant le prochain coup, si celui-ci part maintenant. */
	float Wait(int32 Slot, float Rest) const;
	void Fired(int32 Slot, float Rest);
	/** Geste interrompu avant le coup. */
	void Refund(int32 Slot);

	/** Joueur local : cette touche fait sauter la dynamite qui attend, au lieu d'en lancer une autre. */
	bool Detonate(int32 Slot);
	/** Sorts automatiques : le signal part tout seul dès qu'un ennemi est assez près de la dynamite qui attend. */
	bool AutoDetonate();

	// ----- Serveur -----
	/** Les tirs qui ne partent pas tout droit : deux revolvers, chevrotine, vide-barillet. Faux : le tir ordinaire. */
	bool Shoot(const FArcAbility& A, const FVector& Origin, const FVector& Dir, AArcCharacterBase* Target);
	/** Midi pile : une balle pour chaque ennemi visible. */
	void HighNoon(const FArcAbility& A);
	/** Tromblon tiré à bout portant : il s'envole en arrière. */
	void Kickback(const FArcAbility& A, const FVector& Dir);

private:
	UFUNCTION(Server, Reliable)
	void ServerSetBlunder(bool bOn);
	UFUNCTION(Server, Reliable)
	void ServerDetonate();
	/** Les deux armes sont pleines : le joueur tient ses propres comptes. */
	UFUNCTION(Client, Reliable)
	void ClientFill();
	UFUNCTION(NetMulticast, Unreliable)
	void MulticastGesture(FName Id);
	UFUNCTION()
	void OnRep_Blunder();

	AArcHero* Hero() const;
	void SetBlunder(bool bOn);
	void Write(FArcAbility& A) const;
	/** L'arme en main a un chargeur : pas celles de la table. */
	bool Counts() const { return bBlunder || !bForged; }
	void ShotAt(const FArcAbility& A, const FVector& From, FVector Dir, AArcCharacterBase* Target) const;

	UPROPERTY(ReplicatedUsing = OnRep_Blunder)
	bool bBlunder = false;

	FArcAbility Revolver; // l'attaque de base du kit, avant de regarder l'arme en main
	FArcAbility Made;     // celle de l'arme fabriquée
	bool bForged = false; // il en porte une
	int32 MadeSerial = 0; // laquelle
	TArray<TWeakObjectPtr<UStaticMeshComponent>> ForgedParts;
	ArcPisto::FGuns Guns;
	int32 FiredWith = 0;
};
