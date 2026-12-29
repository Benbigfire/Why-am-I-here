// Les mini-boss du peintre (étage 4) : tout ce qui sort d'une toile.
//   AArcPeinture : ce qu'ils ont en commun (sortir de la toile, marcher, frapper en cône, disparaître en couleurs).
//   AArcCavalier : il charge, se fatigue, puis frappe en cône à droite ou à gauche. À la moitié de sa vie, son cheval s'écroule ;
//                  à pied, il pleure des flaques d'eau et s'assomme une fois sur quatre avec sa propre lance.
//   AArcCri      : il court dans tous les sens et pousse le cri existentiel devant lui ; de temps en temps, un grand cri touche toute la salle.
//   AArcCopie    : l'autoportrait du peintre. Pinceau qui change d'élément, mâchoires, jet de peinture, protection,
//                  vague de peinture ; elle se téléporte quand elle perd trop de vie d'un coup.
// Le chef d'orchestre est dans ArcPeintre.h, les toiles et la caméra dans ArcGalerie.h.
#pragma once

#include "CoreMinimal.h"
#include "ArcMonster.h"
#include "ArcPeintures.generated.h"

class AArcFx;

/** Effets de peinture, dessinés sur place chez chaque joueur (jamais répliqués). */
namespace ArcPeint
{
	/** Les couleurs de sa palette. */
	const TArray<FLinearColor>& Palette();
	/** Zone d'alerte en part de tarte, aux bords nets : la zone exacte que l'attaque touchera. */
	AArcFx* Secteur(UWorld* W, const FVector& Loc, float Yaw, float Range, float AngleDeg, float Life, const FLinearColor& Color);
	/** Vagues qui partent en éventail, du personnage jusqu'au bord de la zone. */
	void Ondes(UWorld* W, const FVector& Loc, float Yaw, float Range, float AngleDeg, const FLinearColor& A, const FLinearColor& B);
	/** Jet de peinture en cloche de A à B : il touche B après Flight secondes. */
	void Jet(UWorld* W, const FVector& A, const FVector& B, float Flight, float Size, const FLinearColor& Color);
	/** Où est la tête de ce jet à l'instant T (la caméra la suit). */
	FVector JetAt(const FVector& A, const FVector& B, float Flight, float T);
	/** Un personnage redevient de la peinture. */
	void Couleurs(UWorld* W, const FVector& Loc, float Radius);
	/** Rouleau de peinture qui avance tout droit sur Length, avec sa traînée au sol. */
	void Vague(UWorld* W, const FVector& Loc, float Yaw, float Length, float Width, float Speed, const FLinearColor& Color);
	/** Mâchoires de peinture qui claquent au sol après Delay secondes. */
	void Machoires(UWorld* W, const FVector& Loc, float Radius, float Delay, const FLinearColor& Color);
}

UCLASS(Abstract)
class ARCANES_API AArcPeinture : public AArcMonster
{
	GENERATED_BODY()

public:
	/** Une toile vaincue ne termine pas le combat : le peintre en réveille une autre. */
	virtual bool EndsFight() const override { return false; }
	/** Ligne affichée sous sa barre de vie. */
	virtual FString GetStateLine() const { return FString(); }
	virtual FVector GetHome() const { return Home; }

	/** Serveur : il sort de la toile en marchant dans cette direction. */
	void StepOut(const FVector& Dir);

	UFUNCTION(NetMulticast, Unreliable)
	void MulticastSecteur(FVector Loc, float Yaw, float Range, float AngleDeg, float Seconds);

	UFUNCTION(NetMulticast, Unreliable)
	void MulticastOndes(FVector Loc, float Yaw, float Range, float AngleDeg, FLinearColor A, FLinearColor B);

	UFUNCTION(NetMulticast, Unreliable)
	void MulticastJet(FVector A, FVector B, float Flight, float Size, FLinearColor Color);

	UFUNCTION(NetMulticast, Unreliable)
	void MulticastCouleurs(FVector Loc, float Radius);

	UFUNCTION(NetMulticast, Unreliable)
	void MulticastMachoires(FVector Loc, float Radius, float Delay, FLinearColor Color);

	UFUNCTION(NetMulticast, Unreliable)
	void MulticastVague(FVector Loc, float Yaw, float Length, float Width, float Speed, FLinearColor Color);

protected:
	virtual void ThinkAI(float Dt) override;
	/** Son combat, une fois sorti de la toile. */
	virtual void Fight(float Dt) {}
	virtual float IncomingDamageMul(const FArcHit& Hit) const override { return OutLeft > 0.f ? 0.f : 1.f; }
	virtual void OnDied(AArcCharacterBase* Killer) override;
	/** La horde ne le commande pas : il a son propre combat. */
	virtual bool FillPack() override { return false; }

	void Approach(const FVector& Goal, float Dt, float Strength);
	void Say(const FString& Words, const FLinearColor& Color) const;
	TArray<AArcCharacterBase*> LivingHeroes() const;
	/** Touche les héros dans la part de tarte ; rend ceux qui ont été touchés. */
	TArray<AArcCharacterBase*> HitSector(float Yaw, float Range, float AngleDeg, const FArcHit& Hit);
	/** Garde une proie vivante ; en change de temps en temps. */
	AArcCharacterBase* Prey(float Dt, float ChangeChance = 0.3f);
	FVector Feet() const;

	float OutLeft = 0.f;   // il finit de sortir de la toile : intouchable

private:
	FVector OutDir = FVector::ZeroVector;
	FVector Home = FVector::ZeroVector;
	FVector PathAim = FVector::ZeroVector;
	float PathCd = 0.f;
	FVector StillFrom = FVector::ZeroVector;
	float StillTime = 0.f;
};

// ------------------------------------------------------------------------------------------------

UENUM()
enum class EArcCavMove : uint8
{
	Marche,
	Vise,      // la lance baissée, il choisit sa ligne
	Charge,
	Fatigue,   // le cheval souffle : c'est le moment de frapper
	Cone,      // coup de lance en cône, à droite ou à gauche ; devant lui quand il est à pied
	Chute,     // le cheval s'écroule, intouchable
	Etourdi    // il s'est assommé tout seul
};

UCLASS()
class ARCANES_API AArcCavalier : public AArcPeinture
{
	GENERATED_BODY()

public:
	AArcCavalier();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void Tick(float DeltaSeconds) override;
	virtual FString GetStateLine() const override;
	virtual float GetBodySize() const override;

	bool IsOnFoot() const { return bOnFoot; }
	EArcCavMove GetMove() const { return Current; }

protected:
	virtual void BuildBody() override;
	virtual void Fight(float Dt) override;
	virtual float IncomingDamageMul(const FArcHit& Hit) const override;

private:
	UFUNCTION()
	void OnRep_OnFoot();

	void StartMove(EArcCavMove M, float Seconds = 0.f);
	void StartAim(AArcCharacterBase* P);
	void Gallop(float Dt);
	void StartCone();
	void LandCone();
	void FinishFall();
	void Weep();

	UPROPERTY(ReplicatedUsing = OnRep_OnFoot)
	bool bOnFoot = false;

	UPROPERTY(Replicated)
	EArcCavMove Current = EArcCavMove::Marche;

	float MoveLeft = 0.f;
	float Pause = 0.8f;
	int32 ConesLeft = 0;          // coups de lance avant la prochaine charge
	float ConeYaw = 0.f;
	FVector ChargeDir = FVector::ForwardVector;
	TSet<TWeakObjectPtr<AArcCharacterBase>> Trampled; // une charge ne touche chacun qu'une fois
	FVector LastTear = FVector::ZeroVector;
	float TearFx = 0.f;           // local à chaque joueur
};

// ------------------------------------------------------------------------------------------------

UCLASS()
class ARCANES_API AArcCri : public AArcPeinture
{
	GENERATED_BODY()

public:
	AArcCri();
	virtual FString GetStateLine() const override;

protected:
	virtual void BuildBody() override;
	virtual void Fight(float Dt) override;

private:
	void Scream();
	void GreatScream();

	FVector RunTo = FVector::ZeroVector;
	float RunLeft = 0.f;
	float ScreamCd = 2.f;
	float GreatCd = 8.f;
	bool bGreat = false;     // le souffle en cours est celui du grand cri
	bool bToldGreat = false; // le grand cri n'est expliqué qu'une fois
	float MoveLeft = 0.f;   // > 0 : il prend son souffle
	float AfterLeft = 0.f;  // il vide ses poumons sur place
	float ScreamYaw = 0.f;
};

// ------------------------------------------------------------------------------------------------

UENUM()
enum class EArcCopieMove : uint8
{
	Marche,
	Pinceau,
	Machoires,
	Jet,       // la peinture descend sur une proie prise dans les mâchoires
	Protege,
	Vague,     // il lance un rouleau de peinture tout droit
	Disparait  // il va réapparaître contre un héros
};

UCLASS()
class ARCANES_API AArcCopie : public AArcPeinture
{
	GENERATED_BODY()

public:
	AArcCopie();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void Tick(float DeltaSeconds) override;
	virtual FString GetStateLine() const override;

	/** Couleur du pinceau : celle de l'élément de son prochain coup. */
	EArcElement GetBrush() const { return Brush; }

protected:
	virtual void BuildBody() override;
	virtual void Fight(float Dt) override;
	virtual bool IsArming() const override { return Current == EArcCopieMove::Pinceau || Current == EArcCopieMove::Machoires || Current == EArcCopieMove::Jet; }

private:
	void StartMove(EArcCopieMove M, float Seconds = 0.f);
	void LandBrush();
	void SnapJaws();
	void AimJet();
	void LandJet();
	void NextColor();
	void AimWave(const FVector& At);
	void LaunchWave();
	void RollWave(float Dt);     // la vague avance et touche chacun une fois
	void CountLosses();          // la vie perdue dans les dernières secondes
	void StartBlink();
	void LandBlink();

	UPROPERTY(Replicated)
	EArcCopieMove Current = EArcCopieMove::Marche;

	UPROPERTY(Replicated)
	EArcElement Brush = EArcElement::Fire;

	EArcElement Shown = EArcElement::None; // couleur déjà posée sur le modèle, chez ce joueur
	float MoveLeft = 0.f;
	float Pause = 1.f;
	float JawCd = 3.f;
	float ShieldCd = 6.f;
	float StrikeYaw = 0.f;
	FVector JawAt = FVector::ZeroVector;
	FVector JetAt = FVector::ZeroVector;
	TArray<TWeakObjectPtr<AArcCharacterBase>> Bitten;
	TWeakObjectPtr<AArcCharacterBase> JetPrey;

	float WaveCd = 4.f;
	float WaveFront = -1.f;      // >= 0 : la vague roule, et voilà sa distance parcourue
	float WaveLength = 0.f;
	FVector WaveFrom = FVector::ZeroVector;
	FVector WaveDir = FVector::ForwardVector;
	EArcElement WaveElement = EArcElement::Fire;
	TSet<TWeakObjectPtr<AArcCharacterBase>> Soaked;

	TArray<FVector2D> Losses;    // X : quand, Y : combien
	float LastLife = 0.f;
	bool bHurtBadly = false;     // elle se téléporte dès la fin de son geste
	FVector BlinkAt = FVector::ZeroVector;
};
