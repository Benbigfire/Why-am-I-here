// Zone au sol : huile, feu, flaque, glace, poison des ennemis.
// Les sorts posés par un héros ne couvrent pas le sol : ils s'accrochent à des personnages (Held) et se dessinent sur eux.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ArcTypes.h"
#include "ArcPerkData.h"
#include "ArcZone.generated.h"

class UStaticMeshComponent;
class UPointLightComponent;
class UMaterialInstanceDynamic;
class AArcCharacterBase;

UCLASS()
class ARCANES_API AArcZone : public AActor
{
	GENERATED_BODY()

public:
	AArcZone();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void LifeSpanExpired() override;

	// --- réglés avant FinishSpawning ---
	UPROPERTY(ReplicatedUsing = OnRep_Kind)
	EArcZoneKind Kind = EArcZoneKind::Oil;

	UPROPERTY(Replicated)
	float Radius = 300.f;

	UPROPERTY(Replicated)
	float Delay = 0.f;

	UPROPERTY(Replicated)
	bool bMetal = false;

	UPROPERTY(Replicated)
	EArcElement Element = EArcElement::None;

	/** Sort de héros accroché à des personnages : les ennemis qu'il frappe, ou les alliés qu'il soutient. */
	UPROPERTY(Replicated)
	bool bHeld = false;

	UPROPERTY(Replicated)
	TArray<TObjectPtr<AArcCharacterBase>> Held;

	static bool CanBeHeld(EArcZoneKind K);

	float Duration = 5.f;
	float Dps = 0.f;
	float Damage = 0.f;
	float Stun = 0.f;
	float HealPerSec = 0.f;
	bool bHasSource = false;
	EArcTeam SourceTeam = EArcTeam::Neutral;
	TWeakObjectPtr<AArcCharacterBase> Source;
	/** Pouvoirs donnés par les améliorations du sort (serveur). */
	FArcPerk Perk;

	/** Serveur : l'huile prend feu. */
	void Ignite(AArcCharacterBase* By);
	/** Serveur : éteint le feu / fait fondre la glace. */
	void Extinguish();
	void SetKind(EArcZoneKind NewKind, float NewDuration);
	bool IsActive() const;
	bool IsFire() const { return Kind == EArcZoneKind::Fire || Kind == EArcZoneKind::FireLine; }
	bool Covers(const FVector& P, float Margin = 0.f) const;

private:
	UFUNCTION()
	void OnRep_Kind();

	void BuildLook();
	void ServerPulse();
	/** Serveur : choisit ceux que le sort tient ; un ennemi mort passe le relais à son voisin. */
	void Catch();
	bool HelpsAllies() const;
	/** Pièces du sort sur un personnage tenu (numéro dans Held). */
	void BuildHeldLook(int32 Slot);
	bool Hostile(const AArcCharacterBase* C) const;

	UPROPERTY()
	TObjectPtr<USceneComponent> Root;

	/** Collision de la glace (invisible) ; la pâte est dans Decor. */
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> IceBlock;

	/** Pièces de pâte à modeler, et leur mouvement au même indice. */
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Decor;

	enum class EMouv : uint8 { Fixe, Flamme, Bulle, Onde, Pluie, Fleche, Tentacule, Ronde, Nuage, Eclair };
	struct FMouv
	{
		EMouv Type = EMouv::Fixe;
		FVector Pos = FVector::ZeroVector;
		FVector Scale = FVector::OneVector;
		FRotator Rot = FRotator::ZeroRotator;
		float Phase = 0.f;
		float Rythme = 1.f;     // cycles par seconde
		int32 Slot = INDEX_NONE; // sur quel personnage tenu
	};
	TArray<FMouv> Mouvs;

	/** Rugosite : 1 = pâte ordinaire, moins = mouillée. */
	FMouv& AddClay(const TCHAR* Piece, EMouv Type, const FVector& Pos, const FVector& Scale, const FLinearColor& Color, float Glow = 0.f, float Rugosite = 1.f);
	void Animate();

	UPROPERTY()
	TObjectPtr<UPointLightComponent> Light;

	UPROPERTY(Replicated)
	double BornAt = 0.0;

	float PulseAccum = 0.f;
	float StrikeAccum = 0.f;
	int32 HeldWanted = 0;   // combien d'ennemis le sort a pris d'abord : il en garde autant
	int32 HeldBuilt = 0;    // personnages déjà habillés, sur cette machine
	int32 Beats = 0;        // fiesta : battements depuis le début
	float LookAge = 0.f;    // temps depuis que la zone est visible
	EArcZoneKind BuiltKind = EArcZoneKind::Oil;
	bool bBuilt = false;
};
