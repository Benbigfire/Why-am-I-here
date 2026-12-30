// Parler à quelqu'un. A (Espace au clavier) à côté de lui : il dit deux ou trois bulles courtes, le même bouton passe à la suivante.
// S'éloigner, Échap ou B quitte la conversation ; un combat aussi. Seulement seul et hors ligne : rien ne passe par le réseau.
// Les textes sont dans Content/Arc/Textes/dialogues.txt, relu dès qu'il change. Le calcul est dans ArcParoleCore.h, l'affichage
// dans ArcHUDParole.cpp, et ce qui a été entendu dans AArcGameMode::Hear, gardé par la sauvegarde.
//
// Poser quelqu'un n'importe où : AArcHabitant::Spawn(monde, nom dans les textes, modèle, point du sol, angle).
#pragma once

#include "CoreMinimal.h"
#include "ArcMapCore.h"
#include "ArcParoleCore.h"
#include "ArcQueteCore.h"
#include "GameFramework/Actor.h"
#include "Subsystems/WorldSubsystem.h"
#include "ArcParole.generated.h"

class AArcGameMode;
class AArcHero;
class UArcModel;
class UArcSageCorps;
class UAudioComponent;

/** Quelqu'un à qui parler. Il ne bloque personne : son obstacle est dans le plan de la carte (FPlanner::Folk). */
UCLASS()
class ARCANES_API AArcHabitant : public AActor
{
	GENERATED_BODY()

public:
	AArcHabitant();
	/** Ground : le sol sous ses pieds. Modèle pas encore importé : un bandit sans arme prend sa place. */
	static AArcHabitant* Spawn(UWorld* W, FName InId, const FString& Model, const FVector& Ground, float Yaw, ArcMap::EHabit InHabit = ArcMap::EHabit::Rien);
	/** Quelqu'un dont le corps est ailleurs (un passant, ArcPassants.h) : seulement de quoi lui parler. */
	static AArcHabitant* Voice(UWorld* W, FName InId);
	/** Où il est maintenant, pour ses murmures et pour sa bulle. bHere : on peut lui parler. */
	void Follow(const FVector& Ground, float InTall, ArcParole::EPlace InPlace, bool bHere);
	virtual void Tick(float DeltaSeconds) override;

	FName GetId() const { return Id; }
	/** Juste au-dessus de sa tête : la bulle part de là. */
	FVector GetTop() const { return GetActorLocation() + FVector(0.f, 0.f, 225.f * Tall + Lift); }
	ArcParole::EPlace GetPlace() const { return Place; }
	ArcMap::EHabit GetHabit() const { return Habit; }

private:
	/** Au piano : les mains suivent l'air, qui sort du piano et s'entend jusque dans la rue. */
	void PlayPiano(float DeltaSeconds, bool bPlays);
	void Preach(float DeltaSeconds);

	FName Id;
	ArcMap::EHabit Habit = ArcMap::EHabit::Rien;
	ArcParole::EPlace Place = ArcParole::EPlace::Partout;
	int32 House = INDEX_NONE; // le bâtiment où il est, dans la grande carte : on ne le voit qu'une fois dedans
	bool bVoice = false;
	float Tall = 1.f, Lift = 0.f, Time = 0.f, Loud = 0.f;

	UPROPERTY()
	TObjectPtr<UAudioComponent> Air;

	UPROPERTY()
	TObjectPtr<USceneComponent> Turning;

	UPROPERTY()
	TObjectPtr<UArcModel> Body;

	/** Le sage caché a ses propres gestes (ArcSageCorps.h). */
	UPROPERTY()
	TObjectPtr<UArcSageCorps> Sage;
};

UCLASS()
class ARCANES_API UArcParole : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static UArcParole* Get(const UObject* Context);
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	/** Le bouton. Faux : personne à qui parler ici, il garde son rôle habituel (la roulade). */
	bool Press(AArcHero& H);
	/** Quitte la conversation. Faux s'il n'y en avait pas. Interrompue avant sa dernière bulle, elle sera reprise du début. */
	bool Stop();

	/** Celui à qui le bouton parlerait, ou qui parle déjà. */
	const AArcHabitant* GetNear() const { return Near.Get(); }
	bool IsTalking() const { return Scene.IsOn() && Near.IsValid(); }
	/** Son nom affiché. */
	FString GetSpeakerName() const;
	/** La bulle en cours. */
	FString GetLine() const;
	bool IsLastLine() const { return Scene.IsLast(); }
	/** Depuis combien de temps elle est là. */
	float GetAge() const;
	/** Les textes, relus s'ils ont changé. */
	const ArcParole::FBook& GetBook() { Load(); return Book; }
	/** Ce que le prochain appui coûte, en pièces ; 0 : rien. */
	int32 GetPrice() const { return IsTalking() ? Scene.Price() : 0; }

	/** Les murmures : de petites bulles, dites tout seul. */
	struct FBubble
	{
		TWeakObjectPtr<AArcHabitant> Who;
		FString Line;
		double Since = 0.0;
		float Life = 3.f;
	};
	const TArray<FBubble>& GetBubbles() const { return Bubbles; }

private:
	/** Relit les textes s'ils ont changé. */
	void Load();
	const ArcParole::FSpeaker* SpeakerOf(const AArcHabitant& Who) const;
	/** Commence ce qu'une quête lui fait dire. */
	void StartCue(const AArcHabitant& Who, const ArcQuete::FCue& Cue);
	/** À la dernière bulle, la conversation est entendue. */
	void Remember();
	void Murmur(const AArcHero* H, bool bCalm);
	/** Un tas de pâte qui existe encore, vu d'ici ; vide : il n'en reste plus. */
	std::string ClayFor(const AArcHabitant& Who) const;
	void Do(AArcHero& H, const AArcHabitant& Who, const ArcParole::FAct& A);

	ArcParole::FBook Book;
	ArcParole::FScene Scene;
	FName CueQuest; // la conversation vient d'une quête (ArcQuetes.h) : laquelle, et à quel moment
	ArcQuete::EMoment CueMoment = ArcQuete::EMoment::Rappel;
	TMap<FName, int32> Turns; // où en est chacun dans ses « toujours »
	TWeakObjectPtr<AArcHabitant> Near;
	FDateTime Stamp = FDateTime::MinValue();
	bool bLoaded = false;
	TArray<FBubble> Bubbles;
	TMap<FName, double> Said; // quand chacun a murmuré pour la dernière fois
	double NextMurmur = 0.0;
};
