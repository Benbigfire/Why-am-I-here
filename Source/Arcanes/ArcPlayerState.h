// Score d'un joueur pour toute la partie. Le serveur compte, tout le monde reçoit : il sert au classement de fin (ArcHUDScores.cpp).
// Il vit ici et pas sur le héros, qui est détruit et recréé à chaque nouvelle partie.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "ArcPlayerState.generated.h"

class AArcCharacterBase;
class UArcSac;
struct FArcSavedRun;

UCLASS()
class ARCANES_API AArcPlayerState : public APlayerState
{
	GENERATED_BODY()

public:
	// Règle : 1 point par dégât infligé, 1 point par vie rendue à un allié, un petit bonus au coup fatal, une chute en retire.
	// Le bonus reste petit exprès : en coop, on ne se dispute pas les éliminations.
	static constexpr int32 KillPoints = 20;
	static constexpr int32 FallPoints = 100;

	AArcPlayerState();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Score du joueur qui tient ce personnage. Nul pour un monstre, un piège ou un héros sans joueur. */
	static AArcPlayerState* Of(const AArcCharacterBase* C);

	// ----- Serveur -----
	/** Amount : la vie vraiment perdue, sans le surplus du coup fatal. */
	static void CreditDamage(const AArcCharacterBase* Source, const AArcCharacterBase* Victim, float Amount);
	/** Amount : la vie vraiment rendue. Se soigner soi-même ne compte pas. */
	static void CreditHeal(const AArcCharacterBase* Source, const AArcCharacterBase* Target, float Amount);
	void AddKill() { ++Kills; }
	void AddFall() { ++Falls; }
	void ResetScore();
	/** Sauvegarde (ArcSave.h). */
	void StoreTo(FArcSavedRun& Run) const;
	void RestoreFrom(const FArcSavedRun& Run);

	/** Son sac de pâte (ArcSac.h). */
	UArcSac* GetSac() const { return Sac; }

	int32 GetDamage() const { return FMath::RoundToInt32(Damage); }
	int32 GetHealing() const { return FMath::RoundToInt32(Healing); }
	int32 GetKills() const { return Kills; }
	int32 GetFalls() const { return Falls; }
	int32 GetPoints() const { return FMath::Max(0, GetDamage() + GetHealing() + KillPoints * Kills - FallPoints * Falls); }

private:
	UPROPERTY(Replicated)
	float Damage = 0.f;

	UPROPERTY(Replicated)
	float Healing = 0.f;

	UPROPERTY(Replicated)
	int32 Kills = 0;

	UPROPERTY(Replicated)
	int32 Falls = 0;

	UPROPERTY()
	TObjectPtr<UArcSac> Sac;
};
