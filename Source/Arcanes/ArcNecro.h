// Le nécromancien : ses serviteurs, son livre vivant, et la vie qu'il prend. Présent sur tous les héros, sans effet pour les autres classes.
// Les sorts sont décrits dans ArcAbilities, leurs améliorations dans ArcUpgrades ; ici, ce qui se passe quand ils partent.
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ArcAbilities.h"
#include "ArcMonster.h"
#include "ArcNecro.generated.h"

class AArcHero;
class AArcMinion;
class UStaticMeshComponent;

UCLASS()
class ARCANES_API UArcNecro : public UActorComponent
{
	GENERATED_BODY()

public:
	UArcNecro();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* Tick) override;

	bool IsNecro() const;
	/** Il relève les morts : le nécromancien, ou un autre qui a appris la Levée des morts dans l'Ouest. */
	bool Raises() const;
	/** Charge d'avance les corps qu'il relèvera : sinon le jeu accroche au premier de chaque sorte. Sur chaque machine. */
	void Prepare();
	/** Il a un sort qui lève des serviteurs : le nécromancien, ou le musicien avec sa Danse macabre. */
	bool HasTroop() const;
	bool IsFlying() const;
	float FlySpeed() const { return IsFlying() ? 1.5f : 1.f; }
	int32 CountServants() const;
	/** Le colosse (ArcVoie) : tous ses serviteurs retombent, pour se coller ensemble. Rend leur nombre. */
	int32 Gather(const FVector& To);
	/** Un serviteur levé ailleurs qu'ici : il est mené comme les autres. */
	void Enlist(AArcMinion& M);
	/** Un ordre d'attaque est en cours (interface). */
	bool HasOrder() const { return Order != nullptr; }

	/** Serveur : un ennemi vient de tomber, son corps peut servir. */
	static void Corpse(const AArcMonster& M);

	// ----- Chez le joueur : LT, tous les serviteurs sur l'ennemi visé ; personne de visé, ils reviennent -----
	void PressCommand();

	/** Sorts automatiques : ce sort sert-il à quelque chose maintenant ? */
	bool Wants(const FArcAbility& A) const;

	// ----- Serveur : les sorts -----
	void Drain(const FArcAbility& A, const FVector& Dir, AArcCharacterBase* AimTarget);
	void Raise(const FArcAbility& A, const FVector& Dir);
	/** Danse macabre : de petits danseurs morts sortent de terre autour de lui et se battent en dansant. */
	void RaiseDancers(const FArcAbility& A);
	void Sacrifice(const FArcAbility& A);
	void Fly(const FArcAbility& A);
	void Devour(const FArcAbility& A, const FVector& Dir);
	/** Sur chaque machine : les mâchoires du livre claquent à cet endroit. */
	UFUNCTION(NetMulticast, Unreliable)
	void MulticastBite(FVector_NetQuantize At, float Yaw, float Size);

private:
	TArray<TSharedPtr<struct FStreamableHandle>> Bodies;
	UFUNCTION(Server, Reliable)
	void ServerCommand(AArcCharacterBase* Enemy);

	AArcHero* Hero() const;
	int32 MaxServants() const;
	void LeadServants();
	/** Le plus vieux laisse sa place quand la troupe est pleine. */
	void MakeRoom(int32 Needed);
	void SummonTitan(const FArcAbility& A, const FVector& Dir);
	void LearnTitan(const AArcMonster& Boss);
	static EArcTitan TitanOf(const AArcMonster& Boss);

	void TickFlight(float Dt);
	void EndFlight();
	void TickBeam();
	void TickBites(float Dt);
	void AddBook(TArray<TObjectPtr<UStaticMeshComponent>>& Out);
	/** Pose les deux moitiés du livre dans le monde. Spine : sens du dos ; Pages : vers où il s'ouvre ; Close : 0 ouvert, 1 fermé. */
	static void PoseBook(UStaticMeshComponent* Left, UStaticMeshComponent* Right, const FVector& At, const FVector& Spine, const FVector& Pages, float Close, float Size);

	/** Ennemi dont le rayon boit la vie en ce moment. */
	UPROPERTY(Replicated)
	TObjectPtr<AArcCharacterBase> BeamTarget;

	UPROPERTY(Replicated)
	TObjectPtr<AArcCharacterBase> Order;

	UPROPERTY(Replicated)
	double FlyEnd = 0.0;

	struct FCorpse
	{
		FVector At = FVector::ZeroVector;
		EArcMonsterKind Kind = EArcMonsterKind::Gobelin;
		FName Look;
		double When = 0.0;
	};

	// serveur
	TArray<TWeakObjectPtr<AArcMinion>> Servants;
	TArray<FCorpse> Corpses;
	FArcAbility FlyAbility;
	FVector LastTrail = FVector::ZeroVector;
	double BeamUntil = 0.0;
	double OrderUntil = 0.0;
	double RecallUntil = 0.0;
	double NextLead = 0.0;
	double NextBite = 0.0;
	int32 Raised = 0;

	// sur chaque machine
	bool bFlying = false;
	float LookAge = 0.f;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Beads;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Mount; // le livre sous ses pieds : gauche, droite

	/** Moitiés de livre qui mordent, deux par morsure, réutilisées. */
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Jaws;

	struct FBite { FVector At = FVector::ZeroVector; float Yaw = 0.f, Size = 1.f, Age = 10.f; };
	TArray<FBite> Bites;
};
