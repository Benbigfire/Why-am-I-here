// Reliques du marchand : des objets magiques qui changent la façon de jouer sans ajouter de sort ni de bouton.
// - ArcRelics : le catalogue (nom, texte, prix). Ajouter une relique = une ligne ici, son icône (Art/icones/source/reliques.py),
//   son prix dans Outils/ApercuMagasin/verif.cpp, et son effet dans UArcRelicBag.
// - UArcRelicBag : les pièces et les reliques d'un héros, et tous leurs effets. Vide à chaque nouvelle partie, avec le héros.
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ArcRelics.generated.h"

class AArcCharacterBase;
class AArcHero;
class AArcPickup;
struct FArcHit;
struct FArcKit;
struct FArcSavedRun;

struct FArcRelicDef
{
	FName Id; // icône : T_Relique_<Id>
	FString Name;
	FString Desc;
	int32 Price = 0;
	FLinearColor Color = FLinearColor::White;
	bool bCoopOnly = false; // inutile quand on joue seul : le marchand ne la propose pas
};

namespace ArcRelics
{
	const TArray<FArcRelicDef>& All();
	const FArcRelicDef* Find(FName Id);
}

UCLASS()
class ARCANES_API UArcRelicBag : public UActorComponent
{
	GENERATED_BODY()

public:
	/** Temps d'appui pour acheter, en secondes : assez long pour ne rien acheter en roulant par réflexe. */
	static constexpr float HoldTime = 0.7f;
	static constexpr float LidDelay = 12.f;

	UArcRelicBag();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	bool Has(FName Id) const { return Owned.Contains(Id); }
	const TArray<FName>& GetOwned() const { return Owned; }
	int32 GetGold() const { return Gold; }
	/** Faux pendant que la relique se recharge (couvercle) ou si elle a déjà servi à cet étage (cœur). */
	bool IsReady(FName Id) const;

	// ----- Pièces (serveur) -----
	/** Rend ce qui est vraiment entré dans la bourse, tirelire comprise. */
	int32 AddGold(int32 Amount);
	/** Donne cette somme à quelqu'un. Faux, et rien ne bouge, si la bourse est trop légère. */
	bool Pay(int32 Amount) { if (Amount < 0 || Gold < Amount) return false; Gold -= Amount; return true; }
	/** La même somme à chaque héros : la coop ne se dispute pas le butin. Elle s'affiche en or au-dessus de lui. */
	static void PayAll(const UWorld* W, int32 Amount);
	/** Un joueur arrivé en cours de partie reçoit ce que les autres ont déjà gagné. */
	static void CatchUp(const UWorld* W);

	/** Essais : ce nombre de reliques au hasard, à la place de celles du héros. */
	void DebugFill(int32 Count);
	/** Sauvegarde (ArcSave.h), au début d'un étage : le cœur de rechange y est toujours prêt. */
	void StoreTo(FArcSavedRun& Run) const;
	void RestoreFrom(const FArcSavedRun& Run);

	// ----- Achat (machine du joueur) -----
	/** L'objet au sol que ce héros porte déjà et peut recycler maintenant : tout près, hors combat. */
	AArcPickup* Recyclable() const;
	/** Recyclage en cours : cet objet. */
	const AArcPickup* GetRecycling() const;
	/** Vrai entre deux combats. En plein combat, le bouton reste une roulade. */
	bool IsCalm() const;
	static constexpr float RecycleReach = 210.f;

	/** Bouton d'achat enfoncé (celui de la roulade). Vrai s'il sert à acheter : le héros ne roule pas. */
	bool PressBuy(bool bShop = true);
	void ReleaseBuy() { Holding = INDEX_NONE; Recycling.Reset(); Held = 0.f; }
	/** Avancement de l'appui, 0 à 1. */
	float GetHold() const { return Holding == INDEX_NONE && !Recycling.IsValid() ? 0.f : FMath::Clamp(Held / HoldTime, 0.f, 1.f); }

	// ----- Effets, appelés par AArcHero -----
	void ApplyTo(FArcKit& Kit) const;
	float DodgeDelayMul() const { return Has(TEXT("Ressorts")) ? 0.5f : 1.f; }
	float IncomingMul(const FArcHit& Hit);
	float OutgoingMul() const;
	void OnDodge(const FVector& Dir);
	void OnHurt(AArcCharacterBase* Source);
	void OnDealtHit(AArcCharacterBase* Victim, const FArcHit& Hit, float Amount, bool bKilled);
	/** Le cœur de rechange : vrai si le héros se relève au lieu de tomber. */
	bool CheatDeath();

private:
	AArcHero* Hero() const;
	void Say(const FString& Text, const FLinearColor& Color) const;

	UFUNCTION(Server, Reliable)
	void ServerBuy(uint8 Stand);

	UFUNCTION(Server, Reliable)
	void ServerRecycle(AArcPickup* Item);

	UFUNCTION()
	void OnRep_Owned();

	UPROPERTY(Replicated)
	int32 Gold = 0;

	UPROPERTY(ReplicatedUsing = OnRep_Owned)
	TArray<FName> Owned;

	UPROPERTY(Replicated)
	double LidReadyAt = 0.0;

	/** Étage où le cœur de rechange a servi. */
	UPROPERTY(Replicated)
	int32 HeartFloor = 0;

	int32 Earned = 0; // sans le bonus de la tirelire
	float Change = 0.f; // fractions de pièce de la tirelire
	double ThunderReadyAt = 0.0;
	double LastHurt = 0.0;
	float LastHealth = 0.f;
	int32 Hits = 0;
	bool bPuddleNext = true;
	int32 Holding = INDEX_NONE;
	TWeakObjectPtr<AArcPickup> Recycling;
	float Held = 0.f;
};
