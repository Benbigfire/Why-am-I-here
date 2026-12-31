// Ce que l'arbre de compétences donne au héros : ses passifs de combat, un passif pour explorer par voie, et son grand pouvoir.
// Les règles et toutes les valeurs : ArcArbreCore.h. Les points et l'écran : ArcHeroArbre.cpp et ArcHUDArbre.cpp.
// Présent sur tous les héros, sans effet tant qu'il n'a rien mis dans l'arbre. Seul et hors ligne, comme l'arbre : rien n'est répliqué.
#pragma once

#include "CoreMinimal.h"
#include "ArcArbreCore.h"
#include "ArcTypes.h"
#include "Components/ActorComponent.h"
#include "ArcVoie.generated.h"

class AArcCharacterBase;
class AArcHero;
class AArcMinion;
class AArcMonster;
class UArcModel;
class UStaticMeshComponent;

namespace ArcConfort { enum class ECombo : uint8; }

UCLASS()
class ARCANES_API UArcVoie : public UActorComponent
{
	GENERATED_BODY()

public:
	UArcVoie();
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* Tick) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

	// ----- Ce que le jeu lui signale -----
	void Struck(AArcCharacterBase* Victim, const FArcHit& Hit, float Amount, bool bKilled);
	void Combo(ArcConfort::ECombo Kind);
	/** Un ennemi vient de tomber. bBurning : il brûlait encore. */
	static void Fell(const AArcMonster& M, bool bBurning, const AArcCharacterBase* Killer);
	void ServantFell(const AArcMinion& M);
	void ServantStruck();

	// ----- Ce qu'il change -----
	float MoveScale() const;
	float HurtScale() const { return IsBall() ? ArcArbre::BallHurt : 1.f; }
	/** La meute : force des serviteurs. */
	float PackPower() const { return Pack; }
	bool IsBall() const { return Now == ArcArbre::Melee; }
	/** Sur le nuage-monture. */
	bool IsRiding() const { return Ride > 0.5f; }
	/** Le colosse est debout : ses serviteurs restent, même sans sort pour en lever. */
	bool HasGiant() const { return Now == ArcArbre::Troupe; }

	// ----- Le grand pouvoir -----
	/** La voie finie, -1 : aucun grand pouvoir. */
	int32 PowerOf() const;
	/** De 0 à 1 ; pendant le pouvoir, ce qu'il en reste. */
	float GetCharge() const;
	bool IsOn() const { return Now >= 0; }
	bool IsFull() const { return Now < 0 && Charge >= 1.f; }
	/** Le bouton. Faux : pas de pouvoir, ou pas encore prêt. */
	bool Unleash();
	/** Essais et menu Debug. */
	void FillUp() { Charge = 1.f; }
	/** Nouvelle classe, nouvelle partie. */
	void Reset();
	/** Hauteur sous plafond là où il est ; 0 dehors. */
	static float RoomAbove(const AArcHero& H);

private:
	AArcHero* Hero() const;
	bool Has(int32 Voie, int32 Step) const;
	void Gain(int32 Voie, float Part);
	void End();
	UStaticMeshComponent* Loose(const TCHAR* Piece, const FLinearColor& Color, float Glow);
	static void Drop(TArray<TObjectPtr<UStaticMeshComponent>>& Parts);
	AArcCharacterBase* Closest(const FVector& At, float Reach, const TArray<TWeakObjectPtr<AArcCharacterBase>>& Not) const;

	void StartEye();
	void TickEye(float Dt);
	void StartVolcano();
	void TickVolcano(float Dt);
	void StartBall();
	void TickBall(float Dt);
	void EndBall();
	void StartGiant();
	void TickGiant(float Dt);

	void TickRide(float Dt, bool bCalm);
	void TickFlame(float Dt, bool bCalm);
	void TickCrates();
	void TickPet(float Dt, bool bCalm);

	int32 Now = INDEX_NONE; // le grand pouvoir en cours (ArcArbre::EVoie)
	float Charge = 0.f;
	float Age = 0.f;        // depuis qu'il est parti
	float Beat = 0.f;

	// passifs
	int32 RushHits = 0;
	double RushUntil = 0.0;
	double NextWet = 0.0;
	double NextRain = 0.0;
	float Pack = 1.f;
	bool bRelay = false;    // la foudre qui passe dans l'eau ne repart pas d'elle-même
	bool bGather = false;   // les morts se collent : ils n'explosent pas

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Parts; // le pouvoir en cours

	// l'œil de la tempête
	TArray<TWeakObjectPtr<AArcCharacterBase>> Zapped;

	// le volcan
	struct FRun { FVector At = FVector::ZeroVector; FVector Dir = FVector::ForwardVector; TWeakObjectPtr<AArcCharacterBase> To; int32 Steps = 99; float Wait = 0.f; };
	FRun Runs[ArcArbre::LavaRuns];
	FVector Vent = FVector::ZeroVector;
	float Tall = 0.f;
	TMap<TWeakObjectPtr<AArcCharacterBase>, double> Burned;
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Pools;
	int32 NextPool = 0;

	// la boule de pâte
	struct FStuck { TWeakObjectPtr<AArcCharacterBase> Who; FVector Dir = FVector::UpVector; };
	TArray<FStuck> Stuck;
	FQuat Roll = FQuat::Identity;
	FVector LastAt = FVector::ZeroVector;
	float Swell = 0.f;

	// le colosse
	int32 Gathered = 0;
	FVector GiantAt = FVector::ZeroVector;
	TWeakObjectPtr<AArcMinion> Giant;

	// explorer
	float Ride = 0.f, Running = 0.f, LookAge = 0.f;
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Cloud;
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Flame;
	FVector FlameAt = FVector::ZeroVector;
	FVector Secret = FVector::ZeroVector;
	bool bSecret = false;
	float NextSense = 0.f;
	UPROPERTY()
	TObjectPtr<UArcModel> Pet;
	FVector PetAt = FVector::ZeroVector;
	FVector PetGoal = FVector::ZeroVector;
	bool bPetGoal = false;
	float NextFetch = 0.f, PetWalk = 0.f, PetYaw = 0.f;
};
