// Base commune des héros, monstres et boss : vie, statuts, règles élémentaires, eau, escalade.
// Les règles sont indépendantes les unes des autres : c'est leur combinaison qui crée les situations
// (étourdi dans l'eau profonde = on coule, mouillé + foudre = étourdi, huilé + feu = explosion...).
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "ArcTypes.h"
#include "ArcChocCore.h"
#include "ArcBalanceCore.h"
#include "ArcCharacterBase.generated.h"

class UArcStatusComponent;
class AArcWater;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class UArcModel;
class AArcHero;

USTRUCT()
struct FArcTintPart
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> MID = nullptr;

	FLinearColor Base = FLinearColor::White;
	float BaseGlow = 0.f;
	FLinearColor SentColor = FLinearColor(-1.f, -1.f, -1.f); // ce que la matière montre déjà
	float SentGlow = -1.f;
};

UCLASS(Abstract)
class ARCANES_API AArcCharacterBase : public ACharacter
{
	GENERATED_BODY()

public:
	AArcCharacterBase();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	using ACharacter::SetBase;
	virtual void SetBase(FMovementBaseInterfaceData* Under, const FName BoneName = NAME_None, bool bNotifyActor = true) override;

	// ----- Combat (serveur) -----
	virtual float ReceiveHit(const FArcHit& Hit, AArcCharacterBase* Source);
	void ApplyElement(EArcElement El, AArcCharacterBase* Source);
	void AddStatus(EArcStatus S, float Duration);
	/** Endort (sauf un boss). Le premier coup direct réveille : multiplié par Blow, il fait aussi éclater le dormeur si Blast > 0. */
	void FallAsleep(float Duration, float Blow, float Blast, float BlastRadius, AArcCharacterBase* Singer);
	/** Soûl pendant Seconds ; négatif : tout le combat. Rien pour un boss. Un héros déjà soûl ne dépasse pas ArcSoul::HeroMax. */
	void SetDrunk(float Seconds);
	/** Connu de tous les joueurs. */
	bool IsDrunk() const { return HasStatus(EArcStatus::Drunk); }
	/** Soûl : force du tangage de son écran (1 : normal, 0 : aucun). */
	virtual float DrunkScreen() const { return 1.f; }
	/** Soûl : à quel point il rate ses coups et marche de travers (1 : normal, 0 : jamais). */
	virtual float DrunkClumsy() const { return 1.f; }
	/** Un choc qui compte pour Share de sa vie : il peut perdre l'équilibre, et le geste qu'il préparait. */
	void ShakePosture(float Share, bool bHeavy);
	/** Projette ce corps loin de From (les ennemis ordinaires, vivants ou tués par l'explosion). */
	void Fling(const FVector& From, float Speed);
	virtual void MoveBlockedBy(const FHitResult& Impact) override;
	/** Jauge d'équilibre d'un boss, de 0 à 1 (connue de tous les joueurs). */
	float GetShaken() const { return Shaken / 255.f; }
	/** Rend la vie vraiment gagnée. */
	float Heal(float Amount, bool bShowText = true);
	void Kill(AArcCharacterBase* Killer);

	bool HasStatus(EArcStatus S) const;
	bool IsDead() const { return bDead; }
	/** Son corps en pièces ; nullptr s'il n'est pas importé. Il est refait quand son équipement change : ne pas le garder. */
	UArcModel* GetModel() const { return Model; }
	bool CanAct() const;
	/** Son état pour les combos d'éléments (ArcConfort::EOn). */
	uint32 GetComboState() const;
	bool IsConductive() const;
	bool IsEnemyOf(const AArcCharacterBase* Other) const;
	/** Visée automatique : faux quand frapper ne sert presque à rien (boss sous l'eau ou dans le ciel). */
	virtual bool IsWorthTargeting() const { return true; }
	/** À côté du train, au galop : on le vise et on le touche même quand le bord d'un wagon est dans le chemin, mais on ne peut pas aller le chercher à pied. */
	virtual bool IsOutboard() const { return false; }
	/** Héros qui a sauté du train : ni joueur aux commandes, ni proie, jusqu'à ce qu'il remonte. */
	virtual bool IsOverboard() const { return false; }
	/** Serveur : un crochet vient de le prendre alors qu'il galope. */
	virtual void Unseat() {}
	/** Serviteur du nécromancien : du camp des héros, mais ni un joueur ni une proie de choix. */
	virtual bool IsServant() const { return false; }
	/** Petit danseur mort de la Danse macabre : le corps d'un gobelin pour les règles, ses gestes et ses bruits à lui. */
	virtual bool IsDancer() const { return false; }
	virtual AArcHero* GetMaster() const { return nullptr; }
	EArcTeam GetTeam() const { return Team; }
	float GetHealth() const { return Health; }
	float GetMaxHealth() const { return MaxHealth; }
	float GetHealthPct() const { return MaxHealth > 0 ? Health / MaxHealth : 0.f; }
	UArcStatusComponent* GetStatus() const { return Status; }

	// ----- Eau -----
	bool IsInWater() const { return bInWater; }
	bool IsInDeepWater() const { return bInWater && bDeep; }
	bool IsSinking() const { return bSinking; }
	AArcWater* GetCurrentWater() const { return CurrentWater; }

	/** Hauteur visuelle pour les barres de vie et les textes. */
	virtual float GetVisualHeight() const;
	/** Où poser la barre de vie. ScreenUp : la direction du monde qui monte à l'écran. */
	virtual FVector GetBarPoint(const FVector& ScreenUp) const { return GetActorLocation() + FVector(0, 0, GetVisualHeight() * 0.55f + 20.f); }
	/** Couleur des morceaux de pâte qu'un coup lui arrache. */
	virtual FLinearColor HitClay() const { return FLinearColor(0.8f, 0.6f, 0.45f); }
	FVector GetCenter() const;
	virtual FString GetDisplayName() const { return TEXT("?"); }
	/** Distance horizontale au sol des pieds. */
	float GetFeetZ() const;

	UPROPERTY(Replicated)
	bool bMetal = false;

	UPROPERTY(Replicated)
	bool bFireCreature = false;

	UPROPERTY(Replicated)
	bool bBones = false;

	UPROPERTY(Replicated)
	bool bAquatic = false;

	UPROPERTY(Replicated)
	bool bBoss = false;

	UPROPERTY(Replicated)
	bool bFireImmune = false;

	UPROPERTY(Replicated)
	bool bSwimAlways = false;

	UPROPERTY(Replicated)
	bool bStormborn = false;

	UPROPERTY(Replicated)
	float Armor = 0.f;

	/** Ne subit ni l'eau ni la gravité (feux follets, dragon). */
	bool bHovering = false;
	/** Insensible à l'étourdissement et au gel (tentacules...). */
	bool bControlImmune = false;
	bool bGodMode = false;

	float BaseSpeed = 600.f;
	float SpeedMul = 1.f;
	float DamageMul = 1.f;

	/** Serveur : il brûlait encore en tombant. */
	bool bDiedBurning = false;

	/** Dernier coup reçu, pour créditer l'élimination (huile, noyade...). */
	TWeakObjectPtr<AArcCharacterBase> LastHitBy;

protected:
	virtual void OnDied(AArcCharacterBase* Killer) {}
	virtual float IncomingDamageMul(const FArcHit& Hit) const { return 1.f; }
	/** Part des dégâts reçus de cet attaquant-là. */
	virtual float ResistFrom(const AArcCharacterBase& Source) const { return 1.f; }
	/** Serveur : vie vraiment perdue sur ces dégâts, brûlure et poison compris. */
	virtual float Endure(float Amount) { return Amount; }
	/** Serveur : ce personnage vient de toucher quelqu'un (retour de coup pour le joueur). */
	virtual void OnDealtHit(AArcCharacterBase* Victim, const FArcHit& Hit, float Amount, bool bKilled) {}
	virtual float OutgoingDamageMul(EArcElement El) const;
	/** Serveur : quelqu'un vient de blesser ce personnage. */
	virtual void OnHurt(AArcCharacterBase* Source) {}
	/** Serveur : vrai si ce personnage échappe à la mort cette fois-ci (il a repris de la vie lui-même). */
	virtual bool CheatDeath() { return false; }
	virtual void UpdateMovementSpeed();
	/** Serveur : une attaque se prépare, un coup reçu maintenant pèse plus lourd. */
	virtual bool IsArming() const { return false; }
	/** Serveur : rien ne peut lui faire perdre l'équilibre en ce moment. */
	virtual bool HoldsFirm() const { return bControlImmune; }
	/** Serveur : il vient de perdre l'équilibre, ou d'être projeté. */
	virtual void OnStaggered() {}

	/** Enregistre un morceau de corps pour la teinte des statuts. */
	void RegisterTint(UMaterialInstanceDynamic* MID, const FLinearColor& Base, float Glow = 0.f);
	class UStaticMeshComponent* Part(const TCHAR* Shape, const FVector& Loc, const FVector& Scale, const FRotator& Rot, const FLinearColor& Color, float Glow = 0.f);

	UFUNCTION(Server, Reliable)
	void ServerLaunch(FVector Velocity);

	UFUNCTION()
	void OnRep_Dead();

	UFUNCTION()
	void OnRep_Hurt();

	void FloatText(const FString& Text, const FLinearColor& Color, bool bBig = false);

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UArcStatusComponent> Status;

	/** Racine des morceaux visuels (penche à la mort). */
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USceneComponent> Visual;

	UPROPERTY()
	TObjectPtr<UPointLightComponent> StatusLight;

	UPROPERTY()
	TArray<FArcTintPart> Tints;

	/** Corps en pâte à modeler ; nullptr si le modèle n'est pas importé (l'ancien corps en formes simples sert alors). */
	UPROPERTY()
	TObjectPtr<UArcModel> Model;

	/** Remplace le corps par un modèle importé et l'enregistre pour la teinte des statuts. */
	bool BuildModel(const TCHAR* Name, float Scale = 1.f);
	/** Back = arme le coup, Strike = frappe (0 à 1) ; l'expression est déduite de l'état. */
	void AnimateModel(float Dt, float Back = 0.f, float Strike = 0.f, float Fly = 0.f, bool bAsleep = false);

	UPROPERTY(Replicated)
	float Health = 100.f;

	UPROPERTY(Replicated)
	float MaxHealth = 100.f;

	UPROPERTY(ReplicatedUsing = OnRep_Dead)
	bool bDead = false;

	UPROPERTY(Replicated)
	EArcTeam Team = EArcTeam::Monsters;

	UPROPERTY(ReplicatedUsing = OnRep_Hurt)
	uint8 HurtCounter = 0;

	double LastHurtLocal = -10.0;
	double FlashAt = -10.0;
	float DeathAge = 0.f;

private:
	/** Serveur : coups de boss reçus presque en même temps. */
	ArcBalance::FBlows BossBlows;

	void UpdateWater(float Dt);
	/** Serveur : une créature de feu touchée par l'eau s'éteint et perd presque toute sa vie. */
	void Douse();
	void TryMantle();
	void ServerStatusTick(float Dt);
	const ArcChoc::FRule& PostureRule() const;
	void TickFling(float Dt);
	void EndFling();
	/** Serveur : un ennemi entré dans la salle du combat n'en sort plus, ni par une porte, ni par-dessus un mur, ni sous le sol. */
	void KeepInRoom();
	void UpdateTint(float Dt);
	void UpdateHurtPunch();

	UPROPERTY()
	TObjectPtr<AArcWater> CurrentWater = nullptr;

	bool bInWater = false;
	bool bDeep = false;
	bool bSinking = false;
	bool bHeadUnder = false;
	bool bWasInWater = false;
	double NextMantle = 0.0;
	float DotAccum = 0.f;
	float TintPhase = 0.f;
	float TintFull = 0.f;        // avant de tout renvoyer aux matières, même sans changement
	bool bPunched = false;
	double NextFlinch = 0.0;
	double NextFreeze = 0.0;
	double NextHitFx = 0.0;
	double NextDouse = 0.0;
	double SteadyUntil = 0.0;    // boss : résiste aux étourdissements, gels et danses jusque-là
	double NextSteadyText = 0.0;
	ArcChoc::FPosture Posture;
	/** Jauge d'équilibre d'un boss, sur 255. */
	UPROPERTY(Replicated)
	uint8 Shaken = 0;

	// Corps projeté (serveur) : les autres machines voient le statut Flung et la position
	bool bFlung = false;
	bool bFlungDown = false;     // retombé
	bool bFlungHit = false;      // a déjà heurté un mur pendant ce vol
	float FlungAge = 0.f;
	float WallHit = 0.f;         // vitesse contre le mur touché à cette image, 0 sinon
	FVector WallNormal = FVector::ZeroVector;
	FVector WallAlong = FVector::ZeroVector;
	double NextFling = 0.0;
	int32 FlungRoom = -1;        // la salle d'où il est parti
	int32 KeptRoom = -1;         // la salle où KeptAt est bon
	FVector KeptAt = FVector::ZeroVector;
	float FlungFriction = 8.f;   // réglages de marche à rendre quand il se relève
	float FlungBrake = 2048.f;
	double NextHic = 0.0;
	float SleepBlow = 1.f;       // sommeil : voir FallAsleep
	float SleepBlast = 0.f;
	float SleepBlastRadius = 0.f;
	TWeakObjectPtr<AArcCharacterBase> SleepSinger;
};
