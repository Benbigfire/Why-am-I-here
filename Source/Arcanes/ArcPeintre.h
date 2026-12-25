// Boss du quatrième étage : le peintre. Intouchable sur son balcon, il réveille ses toiles l'une après l'autre
// d'un jet de peinture : le cavalier, le Cri, une foule d'ennemis en deux vagues, puis son propre portrait.
// Quand il n'a plus rien à peindre, il saute dans la salle : un coup de pied, un petit coup de pinceau, 148 points de vie.
// Ses peintures sont dans ArcPeintures.h, la salle et la caméra dans ArcGalerie.h.
#pragma once

#include "CoreMinimal.h"
#include "ArcPeintures.h"
#include "ArcPeintre.generated.h"

UENUM()
enum class EArcPeintreEtape : uint8
{
	Arrivee,  // il salue du balcon
	Reveil,   // son jet de peinture réveille la toile en cours (cinématique)
	Toile,    // les héros se battent contre ce qui en est sorti
	Colere,   // une toile de moins : il trépigne
	Saut,     // il saute du balcon
	Final     // dans la salle, enfin à portée
};

namespace ArcPeintreTemps
{
	// un réveil, en secondes depuis son début
	constexpr float Lance = 1.3f;    // le jet quitte le pinceau
	constexpr float Touche = 2.25f;  // il atteint la toile
	constexpr float Sortie = 2.9f;   // l'ennemi en sort
	constexpr float Fin = 5.2f;      // la caméra rend la main
}

UCLASS()
class ARCANES_API AArcPeintre : public AArcPeinture
{
	GENERATED_BODY()

public:
	AArcPeintre();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	/** Serveur : ouvre le combat. GroupLife : par combien multiplier la vie des toiles pour ce groupe ; les autres multiplicateurs sont ceux des ennemis de la salle. */
	static AArcPeintre* Open(UWorld* W, float GroupLife, float BossDamage, float FoeHealth, float FoeDamage, int32 Heroes);

	virtual bool EndsFight() const override { return true; }
	virtual bool IsWorthTargeting() const override { return Step == EArcPeintreEtape::Final; }
	virtual FString GetStateLine() const override;

	EArcPeintreEtape GetStep() const { return Step; }
	int32 GetCanvas() const { return Canvas; }
	/** Secondes depuis le début de l'étape. */
	float GetStepAge() const;
	double GetStepStart() const { return Since; }
	/** Le bout de son pinceau, et le milieu d'une toile. */
	FVector BrushTip() const;
	static FVector CanvasCenter(int32 I);

protected:
	virtual void BuildBody() override;
	virtual void ThinkAI(float Dt) override;
	virtual float IncomingDamageMul(const FArcHit& Hit) const override { return Step == EArcPeintreEtape::Final ? 1.f : 0.f; }
	virtual void OnDied(AArcCharacterBase* Killer) override;

private:
	void Go(EArcPeintreEtape S);
	void Wake();                 // ce qui vit dans la toile en cours en sort
	void SpawnWave(int32 N);
	void Pour(float Dt);         // les ennemis de la vague sortent un par un
	bool WaveBeaten() const;
	void HoldPerch();            // serveur : jusqu'à son saut, il reste debout sur son balcon
	void Leap(float Dt);
	void Brawl(float Dt);
	void SetBoss(AArcMonster* M, const FString& Name) const;

	UPROPERTY(Replicated)
	EArcPeintreEtape Step = EArcPeintreEtape::Arrivee;

	UPROPERTY(Replicated)
	uint8 Canvas = 0;

	UPROPERTY(Replicated)
	double Since = 0.0;

	double CineSeen = -1.0;      // réveil déjà filmé, chez ce joueur

	float GroupLife = 1.f;
	float BossMul = 1.f, FoeHealthMul = 1.f, FoeDamageMul = 1.f;
	int32 Heroes = 1;

	TWeakObjectPtr<AArcMonster> Creature;
	TArray<TWeakObjectPtr<AArcMonster>> Wave;
	TArray<EArcMonsterKind> ToPour;
	int32 WaveIndex = 0;
	float PourCd = 0.f;
	float NextWave = 0.f;        // > 0 : il prépare la deuxième vague
	bool bThrown = false, bSprayed = false, bOut = false;

	FVector Perch = FVector::ZeroVector; // sa place sur le balcon
	FVector LeapFrom = FVector::ZeroVector, LeapTo = FVector::ZeroVector;
	float StrikeLeft = 0.f;      // > 0 : il arme son coup
	float StrikeYaw = 0.f;
	float Rest = 1.f;
	bool bKick = false;
};
