// Boss du troisième étage : le maître de forge, un troll forgeron. ArcForgeCore décide (déplacements, attaques, phases) ;
// ici : le corps, les annonces, les dégâts et les sons. Sa lave : ArcLave.
#pragma once

#include "CoreMinimal.h"
#include "ArcMonster.h"
#include "ArcForgeCore.h"
#include "ArcForgeron.generated.h"

class AArcFx;
class AArcLave;
class UPointLightComponent;

/** Le coup qu'il arme, et où il vise en ce moment. */
USTRUCT()
struct FArcForgeAim
{
	GENERATED_BODY()

	UPROPERTY()
	uint8 Move = 0; // ArcForge::EMove ; 0 : rien

	UPROPERTY()
	uint8 Serial = 0;

	UPROPERTY()
	FVector_NetQuantize At = FVector::ZeroVector; // lui (balayage), ou le point visé

	UPROPERTY()
	float Yaw = 0.f;

	UPROPERTY()
	float Warn = 0.f;

	UPROPERTY()
	double HitAt = 0.0; // heure du serveur
};

UCLASS()
class ARCANES_API AArcBossForgeron : public AArcMonster
{
	GENERATED_BODY()

public:
	AArcBossForgeron();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

	/** Dernière phase : couvert de lave, marteau rouge. */
	bool IsOnFire() const { return bOnFire; }
	/** Ligne affichée sous sa barre de vie. */
	FString GetStateLine() const;

protected:
	virtual void BuildBody() override;
	virtual void ThinkAI(float Dt) override;
	virtual float IncomingDamageMul(const FArcHit& Hit) const override;
	virtual bool IsArming() const override { return ArcForge::IsSweep(Brain.GetMove()) || Brain.GetMove() == ArcForge::EMove::Ecrase; }
	virtual void OnDied(AArcCharacterBase* Killer) override;

private:
	UFUNCTION()
	void OnRep_OnFire();

	/** L'annonce au sol, sur chaque écran : elle suit la visée, et s'arrête aux murs. */
	void ShowAim(float Dt);
	void SetAim(ArcForge::EMove M, float Warn);

	/** Tous ses bruits, sauf ceux de ses gestes (ArcVoix, par ServerPlay). */
	void Cue(const TCHAR* Name, const FVector& At) const;
	void Say(const FString& Words, const FLinearColor& Color) const;
	void Announce(ArcForge::EMove M, float Warn);
	void Strike();
	void Blow(int32 Change, int32 Count);
	void Ignite();
	void Go(const FVector& Goal, float Dt);
	void Hurt(AArcCharacterBase* C, float Damage, float Stun, float Push, bool bFire, const FVector& From);
	FVector OnFloor(ArcForge::FPt P) const;

	UPROPERTY(ReplicatedUsing = OnRep_OnFire)
	bool bOnFire = false;

	/** ArcForge::EMove, pour la ligne d'état. */
	UPROPERTY(Replicated)
	uint8 Move = 0;

	/** Changements de phase déjà faits (0 à 3). */
	UPROPERTY(Replicated)
	uint8 Phase = 0;

	UPROPERTY(Replicated)
	FArcForgeAim Aim;

	/** Local : l'annonce dessinée, et la visée qu'elle montre. */
	UPROPERTY()
	TObjectPtr<AArcFx> Warning;
	uint8 ShownSerial = 0;
	FVector ShownAt = FVector::ZeroVector, DrawnAt = FVector::ZeroVector;
	float ShownYaw = 0.f, DrawnYaw = 0.f, RedrawIn = 0.f;
	bool bCutAim = false;

	UPROPERTY()
	TObjectPtr<UPointLightComponent> Heat;

	UPROPERTY()
	TObjectPtr<AArcLave> Lava;

	/** Son corps en feu, chargé pendant le combat : pas d'à-coup quand il s'enflamme. */
	TSharedPtr<struct FStreamableHandle> FireBody;

	ArcForge::FBrain Brain;
	FVector PathAim = FVector::ZeroVector;
	float PathCd = 0.f;
	FVector StillFrom = FVector::ZeroVector;
	float StillTime = 0.f;
};
