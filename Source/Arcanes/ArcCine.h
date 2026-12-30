// Une cinématique, lancée par le serveur et vue par tous : plusieurs caméras, zoom, ralenti, textes, nom d'un boss.
//
//   FArcScene S;
//   S.Id = TEXT("banque");                       // toujours le même : sert à savoir si on l'a déjà vue sur cette machine
//   FArcShot& A = S.Shots.AddDefaulted_GetRef(); // un plan ; en ajouter autant qu'on veut
//   A.Time = 2.f; A.From = ...; A.To = ...; A.LookFrom = ...; A.LookTo = ...; A.FovFrom = 50.f; A.FovTo = 35.f; // zoom avant
//   A.Glide = 0.8f;                              // 0 : coupe franche
//   A.Slow = 0.2f;                               // ralenti
//   AArcCine::Play(World, S, [Weak = TWeakObjectPtr<AMonActeur>(this)](bool bSkipped) { if (Weak.IsValid()) ... });
//
// Pendant une scène : l'ATH est caché, les héros ne bougent pas et ne prennent aucun dégât, les ennemis attendent (sauf bFoesAct),
// les cartes de choix aussi. Passer : Espace, Entrée, Échap ou A ; deux fois la première fois qu'on la voit, une seule ensuite.
// Sur le même écran, n'importe qui peut passer ; en ligne, il faut que chaque machine l'ait demandé.
// Les calculs sont dans ArcCineCore.h, le dessin des bandes et des textes dans ArcHUDCine.cpp.
#pragma once

#include "CoreMinimal.h"
#include "ArcCineCore.h"
#include "GameFramework/Actor.h"
#include "ArcCine.generated.h"

class ACameraActor;

/** Un plan : la caméra va de From à To en regardant de LookFrom à LookTo. */
USTRUCT()
struct FArcShot
{
	GENERATED_BODY()

	/** Secondes vraies, même au ralenti. */
	UPROPERTY() float Time = 2.f;
	UPROPERTY() FVector From = FVector::ZeroVector;
	UPROPERTY() FVector To = FVector::ZeroVector;
	UPROPERTY() FVector LookFrom = FVector::ZeroVector;
	UPROPERTY() FVector LookTo = FVector::ZeroVector;
	/** Angle de vue en degrés : plus petit, plus près. */
	UPROPERTY() float FovFrom = 50.f;
	UPROPERTY() float FovTo = 50.f;
	/** 0 : coupe franche. Sinon, secondes de glissement depuis le plan d'avant ; au premier plan, depuis la vue du jeu. */
	UPROPERTY() float Glide = 0.f;
	/** Vitesse du jeu : 1 normale, 0.1 presque arrêté. */
	UPROPERTY() float Slow = 1.f;
	/** Secousse au début du plan, en cm. */
	UPROPERTY() float Shake = 0.f;
	/** Facultatif : la caméra le suit. Les quatre points sont alors comptés depuis ses pieds, X devant lui, Y à sa droite. */
	UPROPERTY() TObjectPtr<AActor> On;

	/** Rempli par Play : où il était au départ, si une machine ne le connaît pas encore. */
	UPROPERTY() FVector Base = FVector::ZeroVector;
	UPROPERTY() float BaseYaw = 0.f;
	UPROPERTY() bool bFollows = false;
};

/** Un texte pendant la scène : une phrase, ou le nom d'un boss avec son surnom. */
USTRUCT()
struct FArcSceneText
{
	GENERATED_BODY()

	/** De quand à quand, en secondes depuis le début de la scène. */
	UPROPERTY() float At = 0.f;
	UPROPERTY() float Time = 2.f;
	/** La phrase, ou le nom. */
	UPROPERTY() FString Big;
	/** Celui qui parle, ou le surnom. Peut rester vide. */
	UPROPERTY() FString Small;
	UPROPERTY() FLinearColor Color = FLinearColor(0.92f, 0.85f, 0.7f);
	/** Vrai : le nom, imprimé dans une plaque de pâte. */
	UPROPERTY() bool bCard = false;
};

USTRUCT()
struct FArcScene
{
	GENERATED_BODY()

	UPROPERTY() FName Id;
	UPROPERTY() TArray<FArcShot> Shots;
	UPROPERTY() TArray<FArcSceneText> Texts;
	/** Les ennemis continuent d'agir. Les héros restent intouchables. */
	UPROPERTY() bool bFoesAct = false;
	/** Secondes pour revenir à la vue du jeu. */
	UPROPERTY() float Back = 0.6f;
};

UCLASS(NotPlaceable)
class ARCANES_API AArcCine : public AActor
{
	GENERATED_BODY()

public:
	AArcCine();

	/**
	 * Serveur seulement. OnEnd(passée ?) est appelée une seule fois, à la fin de la scène ou dès qu'on la passe, sauf si la partie repart à zéro (Stop).
	 * Une scène déjà en cours est d'abord terminée. Pendant les essais automatiques, rien ne se joue et OnEnd est appelée tout de suite.
	 */
	static AArcCine* Play(UWorld* W, const FArcScene& InScene, TFunction<void(bool)> OnEnd = nullptr);
	/** La scène en cours sur cette machine, ou nul. */
	static AArcCine* Get(const UWorld* W);
	static bool IsPlaying(const UWorld* W) { return Get(W) != nullptr; }
	/** Les ennemis doivent-ils attendre ? */
	static bool HoldsFoes(const UWorld* W);
	/** Nouvelle partie, changement d'étage : la scène s'arrête sans appeler OnEnd. */
	static void Stop(UWorld* W);
	/** Un essai automatique qui veut les voir. */
	static bool bInTests;

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;

	/** Un joueur de cette machine veut passer. */
	void Press(class AArcPlayerController* PC);
	/** Serveur : la machine de ce joueur veut passer. */
	void Vote(const APlayerController* PC);

	const FArcScene& GetScene() const { return Scene; }
	/** Secondes vraies depuis le début, sur cette machine. */
	float GetTime() const { return Clock; }
	float GetLength() const { return ArcCine::Length(Scene.Shots); }
	/** Bandes noires, 0 à 1. */
	float GetBands() const { return ArcCine::Bands(Clock, GetLength()); }
	/** Ce qu'on dit au joueur à propos de passer. */
	enum class EHint : uint8 { None, Once, Again, Waiting };
	EHint GetHint() const;

private:
	UPROPERTY(Replicated)
	FArcScene Scene;

	/** L'heure de la scène, pour celui qui arrive en plein milieu. */
	UPROPERTY(Replicated)
	float StartClock = 0.f;

	UPROPERTY(ReplicatedUsing = OnRep_Done)
	bool bDone = false;

	UFUNCTION()
	void OnRep_Done();

	/** Serveur. */
	void Finish(bool bSkipped, bool bTell = true);
	/** Chaque machine : rend l'image au jeu. */
	void Release();
	void MoveCamera();
	void SetSpeed(float Speed);
	/** Le plan i, ramené dans le repère de la carte. */
	ArcCine::FShot Placed(int32 i);

	UPROPERTY()
	TObjectPtr<ACameraActor> Cam;

	TFunction<void(bool)> Ended;
	float Clock = 0.f;
	ArcCine::FView Game;
	ArcCine::FSkip Skip;
	/** Machines qui veulent passer ; nul pour celle du serveur. */
	TArray<const void*> Votes;
	bool bVoted = false;
	bool bSeen = false;
	bool bReleased = false;

	static TArray<TWeakObjectPtr<AArcCine>> Playing;
};
