// La quête du sage caché, dans le jeu : le sage qu'on croise, les moitiés à ramasser, les trois socles, la tête de pierre qui ouvre la bouche, et son antre.
// Où tout est posé et les règles : ArcSageQueteCore.h (Outils/VerifSage). Ses phrases : quetes.txt et dialogues.txt. Les deux moitiés s'assemblent sur le tapis
// (ArcTable). Seulement seul et hors ligne, comme les quêtes ; tout est retenu par leurs signaux, sauf l'arme posée sur le dernier socle (FArcSavedRun::SageGift).
#pragma once

#include "CoreMinimal.h"
#include "ArcSageQueteCore.h"
#include "ArcTableCore.h"
#include "GameFramework/Actor.h"
#include "Subsystems/WorldSubsystem.h"
#include "ArcSage.generated.h"

class AArcGameMode;
class AArcHabitant;
class AArcHero;
class AArcQueteObjet;
class UArcModel;
class UArcQuetes;
class UStaticMesh;
struct FArcSavedRun;
struct FStreamableHandle;

/** Un socle, avec ou sans ce qu'on a posé dessus. Son obstacle est dans le plan de la carte. */
UCLASS()
class ARCANES_API AArcSocle : public AActor
{
	GENERATED_BODY()

public:
	AArcSocle();
	static AArcSocle* Spawn(UWorld* W, const TCHAR* Model, const FVector& Ground, float Yaw);
	/** L'arme du joueur, debout, qui tourne doucement. */
	void Show(const ArcTable::FWeapon& W);
	virtual void Tick(float DeltaSeconds) override;
	FName Model;

private:
	UPROPERTY()
	TObjectPtr<USceneComponent> Turning;

	UPROPERTY()
	TObjectPtr<UArcModel> Body;

	UPROPERTY()
	TObjectPtr<UStaticMesh> Shown;

	float Age = 0.f;
};

UCLASS()
class ARCANES_API UArcSage : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static UArcSage* Get(const UObject* Context);
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	/** Le bouton, devant un socle ou le lit de l'antre. Faux : rien à faire ici, il garde son rôle habituel. */
	bool Press(AArcHero& H);
	/** Ce que ce bouton ferait. bKey : faux, c'est seulement un conseil, sans touche. Faux : rien à dire. */
	bool Prompt(const AArcHero& H, FVector& Where, FString& Verb, bool& bKey) const;

	// ----- Pour le tapis -----
	std::array<ArcTable::FTable::ERelic, 3> Relics() const;
	void Glued(const std::array<ArcTable::FTable::ERelic, 3>& Now);

	// ----- Sauvegarde. Restore(nul) : une partie neuve -----
	void StoreTo(FArcSavedRun& Run) const;
	void Restore(const FArcSavedRun* From);

private:
	/** Nul : pas la grande carte, ou pas seul. */
	const ArcMap::FSage* Plan() const;
	bool Has(const std::string& Signal) const;
	void Tell(const std::string& Signal);
	enum class ESpot : uint8 { None, Stand, Last, Bed };
	ESpot SpotOf(const AArcHero& H, int32& Index) const;
	/** Un point de l'antre, au sol. */
	FVector Inside(const ArcSageQuete::FIn& P) const;
	void Pose(const FVector& At);
	void PoseSage(const AArcHero& H);
	void Leave();

	TWeakObjectPtr<AArcSocle> Stands[4];      // le dernier : celui de l'antre
	TWeakObjectPtr<AArcQueteObjet> Halves[3][2];
	TWeakObjectPtr<AArcHabitant> Desert, Home;
	bool bHomeIn = false;                     // Home est dans l'antre
	ArcTable::FWeapon Gift;
	TArray<TSharedPtr<FStreamableHandle>> Models;
	float NextLook = 0.f;
	double RestedAt = -100.0;
	bool bPosed = false;
};
