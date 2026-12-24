// Boss du deuxième étage : Micacaël, mi-homme mi-merde, l'archange des égouts.
// Il se promène en criant « Merde ! » (bombes puantes) ou « Nutella ! » (pots de chocolat qui soignent), cogne, et hurle.
// À la moitié de sa vie il mue : un caca entier, ailé et furieux. Mêmes attaques en version extrême, plus les tourbillons.
#pragma once

#include "CoreMinimal.h"
#include "ArcMonster.h"
#include "ArcMicacael.generated.h"

class UArcModel;

UENUM()
enum class EArcMicaMove : uint8
{
	Marche,
	Lance,      // bombes puantes ou chocolat
	Poings,     // gauche, droite, puis les deux
	Cri,        // étourdit ceux qui restent dans le cercle
	Mue,        // passage en phase 2, intouchable
	Tourbillon, // phase 2 : il tourne en poursuivant un héros
	Sonne       // la tête lui tourne : plus fragile, il ne fait rien
};

UCLASS()
class ARCANES_API AArcBossMicacael : public AArcMonster
{
	GENERATED_BODY()

public:
	AArcBossMicacael();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void Tick(float DeltaSeconds) override;

	bool IsFurious() const { return bFurious; }
	EArcMicaMove GetMove() const { return Current; }
	/** Ligne affichée sous sa barre de vie. */
	FString GetStateLine() const;

protected:
	virtual void BuildBody() override;
	virtual void ThinkAI(float Dt) override;
	virtual float IncomingDamageMul(const FArcHit& Hit) const override;
	virtual bool IsArming() const override { return Current == EArcMicaMove::Lance || Current == EArcMicaMove::Poings; }
	virtual void OnDied(AArcCharacterBase* Killer) override;

private:
	UFUNCTION()
	void OnRep_Furious();

	void StartMove(EArcMicaMove M);
	void UpdateGrit();
	void ChooseMove(AArcCharacterBase* Prey, float Dist);
	void Approach(const FVector& Goal, float Dt, float Strength);
	void Say(const FString& Words, const FLinearColor& Color) const;
	void StartThrow();
	void Answer();
	void Throw();
	void StartPunch(AArcCharacterBase* Prey);
	void LandPunch();
	void StartScream();
	void LandScream();
	void StartMolt();
	void FinishMolt();
	void Whirl(float Dt);
	TArray<AArcCharacterBase*> LivingHeroes() const;
	FVector Feet() const;

	UPROPERTY(ReplicatedUsing = OnRep_Furious)
	bool bFurious = false;

	UPROPERTY(Replicated)
	EArcMicaMove Current = EArcMicaMove::Marche;

	float MoveLeft = 0.f;      // temps avant l'impact, ou avant la fin du geste
	float Pause = 1.5f;        // répit entre deux attaques
	float ThrowCd = 1.5f;
	float ScreamCd = 7.f;
	float WhirlCd = 2.f;
	bool bNutella = false;
	bool bAsking = false; // il a posé sa question et n'a pas encore choisi
	int32 PunchIndex = 0;
	FVector PunchAt = FVector::ZeroVector;
	float PunchRadius = 200.f;
	float ScreamRadius = 600.f;
	bool bWhirling = false;    // faux pendant l'alerte qui précède les tourbillons
	float WhirlHit = 0.f;
	float WhirlTrail = 0.f;
	float WhirlFx = 0.f;       // local à chaque joueur

	FVector PathAim = FVector::ZeroVector;
	float PathCd = 0.f;
	FVector StillFrom = FVector::ZeroVector;
	float StillTime = 0.f;
};

/** Ce que Micacaël lance, en cloche : une bombe puante, ou un pot de chocolat qui reste au sol et soigne le premier qui l'attrape. */
UCLASS()
class ARCANES_API AArcBombe : public AActor
{
	GENERATED_BODY()

public:
	AArcBombe();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	/** Serveur. */
	static void Launch(UWorld* W, const FVector& A, const FVector& B, float InFlight, bool bInChocolate, float InDamage, AArcCharacterBase* By);

	static constexpr float StinkRadius = 190.f;

private:
	void Land();
	void TryHeal();

	UPROPERTY(Replicated)
	FVector Start = FVector::ZeroVector;

	UPROPERTY(Replicated)
	FVector End = FVector::ZeroVector;

	UPROPERTY(Replicated)
	double ThrownAt = 0.0;

	UPROPERTY(Replicated)
	float Flight = 1.f;

	UPROPERTY(Replicated)
	bool bChocolate = false;

	UPROPERTY()
	TObjectPtr<USceneComponent> Spin;

	float Damage = 14.f;
	bool bLanded = false;
	TWeakObjectPtr<AArcCharacterBase> Thrower;
};
