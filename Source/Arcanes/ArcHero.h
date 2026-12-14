// Héros joué. Vue isométrique : la caméra est indépendante, le héros se tourne vers sa cible.
// Toutes les capacités passent par ExecuteAbility (serveur), décrites par les données d'ArcAbilities.
#pragma once

#include "CoreMinimal.h"
#include "ArcCharacterBase.h"
#include "ArcAbilities.h"
#include "ArcHero.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UStaticMeshComponent;

UCLASS()
class ARCANES_API AArcHero : public AArcCharacterBase
{
	GENERATED_BODY()

public:
	AArcHero();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual FString GetDisplayName() const override;

	// ----- Commandes locales (appelées par le PlayerController) -----
	void SetMoveTarget(const FVector& Target);
	void ClearMoveTarget() { bHasMoveTarget = false; }
	void SetStickMove(const FVector2D& Stick) { StickMove = Stick; }
	void SetAim(const FVector& Point) { AimPoint = Point; }
	void SetAttackHeld(bool bHeld) { bAttackHeld = bHeld; }
	bool TryCast(int32 Slot);
	void TryDodge();
	void ChooseOffer(int32 Index);
	void ChooseClass(int32 Index);
	void Zoom(float Delta);

	// ----- Serveur -----
	void AddXP(int32 Amount);
	void Equip(FName ItemId);
	void ServerLevelUp() { AddXP(XPToNext()); }
	void Revive(const FVector& At);
	void SetClass(FName NewClass);
	void SetPlayerSlot(uint8 InSlot) { PlayerSlot = InSlot; RebuildKit(); }

	/** Après une téléportation (nouvel étage) : oublie la destination du clic droit. */
	UFUNCTION(Client, Reliable)
	void ClientResetMove();

	// ----- Lecture (ATH) -----
	const FArcKit& GetKit() const { return Kit; }
	const FArcClassDef* GetClassDef() const { return ArcData::FindClass(ClassId); }
	float GetCooldownLeft(int32 Slot) const;
	float GetResource() const { return Resource; }
	float GetMaxResource() const { return MaxResource; }
	int32 GetLevel() const { return Level; }
	float GetXPPct() const { return float(XP) / FMath::Max(1, XPToNext()); }
	const TArray<FName>& GetOffers() const { return Offers; }
	const TArray<FName>& GetEquipped() const { return Equipped; }
	bool NeedsClassChoice() const { return !bClassChosen; }
	FLinearColor GetPlayerColor() const;
	FVector GetAimPoint() const { return AimPoint; }
	int32 XPToNext() const { return 50 + 35 * (Level - 1); }

	UPROPERTY(ReplicatedUsing = OnRep_Kit)
	uint8 PlayerSlot = 0;

protected:
	virtual void OnDied(AArcCharacterBase* Killer) override;
	virtual float IncomingDamageMul(const FArcHit& Hit) const override;

private:
	UFUNCTION(Server, Reliable)
	void ServerCast(int32 Slot, FVector Aim);

	UFUNCTION(Server, Reliable)
	void ServerDodge(FVector Dir);

	UFUNCTION(Server, Reliable)
	void ServerChooseOffer(int32 Index);

	UFUNCTION(Server, Reliable)
	void ServerChooseClass(FName NewClass);

	UFUNCTION()
	void OnRep_Kit();

	UFUNCTION()
	void OnRep_Cast();

	void RebuildKit();
	void BuildBody();
	void ExecuteAbility(const FArcAbility& A, const FVector& Aim);
	void MeleeHit(const FArcAbility& A, const FVector& Dir, float Reach, float AngleDeg);
	void NovaHit(const FArcAbility& A, float DmgScale);
	void StartDash(const FVector& Dir, float Speed, float Duration);
	void RollOffers();
	float DamageScale() const { return 1.f + 0.05f * (Level - 1); }
	FVector ClampToRange(const FVector& Aim, float Range) const;
	void FaceTowards(const FVector& Point);

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USpringArmComponent> CameraArm;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UCameraComponent> Camera;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> BodyParts;

	UPROPERTY()
	TObjectPtr<USceneComponent> WeaponPivot;

	UPROPERTY(ReplicatedUsing = OnRep_Kit)
	FName ClassId = TEXT("mage");

	UPROPERTY(ReplicatedUsing = OnRep_Kit)
	TArray<FName> Upgrades;

	UPROPERTY(ReplicatedUsing = OnRep_Kit)
	TArray<FName> Equipped;

	UPROPERTY(Replicated)
	bool bClassChosen = false;

	UPROPERTY(Replicated)
	int32 Level = 1;

	UPROPERTY(Replicated)
	int32 XP = 0;

	UPROPERTY(Replicated)
	float Resource = 100.f;

	UPROPERTY(Replicated)
	float MaxResource = 100.f;

	UPROPERTY(Replicated)
	TArray<FName> Offers;

	UPROPERTY(Replicated)
	TArray<double> ReadyAt;

	UPROPERTY(ReplicatedUsing = OnRep_Cast)
	uint8 CastCounter = 0;

	FArcKit Kit;
	FName BuiltClass;
	TArray<double> LocalReady;
	int32 PendingLevels = 0;
	int32 OilShots = 0;

	// Déplacement local
	bool bHasMoveTarget = false;
	FVector MoveTarget = FVector::ZeroVector;
	FVector2D StickMove = FVector2D::ZeroVector;
	FVector AimPoint = FVector::ZeroVector;
	bool bAttackHeld = false;
	double DodgeReady = 0.0;
	double InvulnUntil = 0.0;

	// Charge / roulade
	float DashLeft = 0.f;
	FVector DashDir = FVector::ZeroVector;
	float DashSpeed = 0.f;
	FArcAbility DashAbility;
	bool bDashHits = false;
	TSet<TWeakObjectPtr<AArcCharacterBase>> DashHit;

	float CastAnim = 0.f;
	float StepTimer = 0.f;
	bool bLyingForIntro = false;
};
