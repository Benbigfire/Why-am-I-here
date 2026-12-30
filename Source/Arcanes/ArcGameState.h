// État de partie répliqué (manche, boss, phase) + relais des effets visuels vers tous les joueurs.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "ArcSound.h"
#include "ArcLisible.h"
#include "ArcTempete.h"
#include "ArcTrain.h"
#include "ArcGameState.generated.h"

class AArcCharacterBase;
class AArcArena;
class AArcAmbience;
class AArcElements;

UENUM()
enum class EArcPhase : uint8
{
	Intermission, // pause entre deux manches : butin, soins
	Fight,        // manche en cours
	Boss,         // combat de boss
	Defeat,       // tout le groupe est tombé
	Descent       // boss vaincu : l'escalier vers l'étage suivant est ouvert
};

UCLASS()
class ARCANES_API AArcGameState : public AGameStateBase
{
	GENERATED_BODY()

public:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void PostInitializeComponents() override;
	virtual void BeginPlay() override;

	UPROPERTY(Replicated)
	int32 Round = 0;

	UPROPERTY(Replicated)
	int32 EnemiesLeft = 0;

	UPROPERTY(Replicated)
	EArcPhase Phase = EArcPhase::Intermission;

	UPROPERTY(Replicated)
	double PhaseEnd = 0.0;

	UPROPERTY(Replicated)
	TObjectPtr<AArcCharacterBase> Boss = nullptr;

	UPROPERTY(Replicated)
	FString BossName;

	UPROPERTY(Replicated)
	int32 BestRound = 0;

	// ----- Étages -----
	UPROPERTY(ReplicatedUsing = OnRep_Floor)
	int32 Floor = 1;

	/** Graine des étages de cette partie : une nouvelle partie, de nouvelles maps. */
	UPROPERTY(ReplicatedUsing = OnRep_Floor)
	int32 MapSeed = 1;

	UPROPERTY(Replicated)
	bool bTreasureFound = false;

	UPROPERTY(Replicated)
	bool bStairsOpen = false;

	/** Salle en cours (0 à 3 : combats, 4 : boss, 5 : marchand et grand escalier). On ne voit que celle-là. */
	UPROPERTY(Replicated)
	int32 Room = 0;

	/** Salle dont la petite porte est ouverte (-1 : fermée, on se bat). */
	UPROPERTY(Replicated)
	int32 OpenGate = -1;

	/** Le groupe passe la porte : image noire, chacun choisit son amélioration, puis tout le monde entre. */
	UPROPERTY(Replicated)
	bool bPassage = false;

	/** Attaque du train : l'ordre de marche (UArcTrain::Order pour le changer). */
	UPROPERTY(Replicated)
	FArcTrainOrder TrainOrder;

	/** La tempête de sable en cours (UArcTempete::Launch pour en lancer une). */
	UPROPERTY(Replicated)
	FArcStorm Storm;

	/** Village western : bâtiments déjà nettoyés (un bit par salle), et où l'on en est (ArcVillage::EStep). */
	UPROPERTY(Replicated)
	uint8 VillageDone = 0;

	UPROPERTY(Replicated)
	uint8 VillageStep = 0;

	/** Quand les habitants ont commencé à se sauver, à l'heure du serveur (ArcFuite) ; 0 : pas encore. */
	UPROPERTY(Replicated)
	double VillageFlee = 0.0;

	/** La mise en scène du bâtiment où l'on entre (ArcVillage::EScene). */
	UPROPERTY(Replicated)
	uint8 VillageScene = 0;

	/** Ceux de FMap::Cast dont un vrai ennemi a pris la place, un bit chacun. */
	UPROPERTY(Replicated)
	int32 VillageRisen = 0;

	/** Cellules du shérif déjà ouvertes par les héros, un bit chacune. */
	UPROPERTY(Replicated)
	uint8 VillageFree = 0;

	/** Héros réunis en haut de l'escalier ou devant la porte / héros vivants (pour l'ATH). */
	UPROPERTY(Replicated)
	uint8 OnStairs = 0;

	UPROPERTY(Replicated)
	uint8 NeededOnStairs = 0;

	/** À plusieurs : secondes restantes pour choisir sa capacité (0 = pas de limite). */
	UPROPERTY(Replicated)
	uint8 ChoiceSeconds = 0;

	/** Classes débloquées par l'hôte (ArcDeblocage). */
	UPROPERTY(Replicated)
	TArray<FName> OpenClasses;

	/** Reconstruit le décor pour l'étage courant (serveur : appelé par le mode de jeu ; clients : à la réplication). */
	void RebuildArena(bool bAnew = false); // bAnew : même si c'est déjà cet étage (caisses et décor remis à neuf)

	UFUNCTION()
	void OnRep_Floor();

	/** Hôte : envoie ses réglages des boss aux invités, au début et après chaque changement. */
	void ShareBossSettings();

	UFUNCTION()
	void OnRep_BossSettings();

	/** En ligne : les réglages des boss de l'hôte, pour que chacun voie les mêmes zones de danger. */
	UPROPERTY(ReplicatedUsing = OnRep_BossSettings)
	TArray<float> BossSettings;

	/** Points métalliques du décor (piliers) : relais de foudre. Rempli localement par l'arène. */
	TArray<FVector> MetalPoints;

	UPROPERTY()
	TObjectPtr<AArcArena> Arena = nullptr;

	UPROPERTY()
	TObjectPtr<AArcAmbience> Ambience = nullptr;

	/** Eau, feu, courant et vent au sol. */
	UPROPERTY(Replicated)
	TObjectPtr<AArcElements> Elements = nullptr;

	// ----- Effets (serveur -> tout le monde) -----
	UFUNCTION(NetMulticast, Unreliable)
	void MulticastBurst(FVector Loc, float Radius, FLinearColor Color);

	UFUNCTION(NetMulticast, Unreliable)
	void MulticastRing(FVector Loc, float Radius, FLinearColor Color);

	/** Frappe d'un héros autour de lui (AArcFx::Whirl). */
	UFUNCTION(NetMulticast, Unreliable)
	void MulticastWhirl(FVector Loc, float Radius, FLinearColor Color, bool bBlades);

	/** Coup d'arme : croissant de pâte devant l'attaquant. */
	UFUNCTION(NetMulticast, Unreliable)
	void MulticastSlash(FVector Loc, FVector_NetQuantizeNormal Dir, float Range, float AngleDeg, FLinearColor Color);

	/** Souffle ou vague devant le lanceur. */
	UFUNCTION(NetMulticast, Unreliable)
	void MulticastCone(FVector Loc, FVector_NetQuantizeNormal Dir, float Range, float AngleDeg, FLinearColor Color);

	UFUNCTION(NetMulticast, Unreliable)
	void MulticastBeam(FVector A, FVector B, FLinearColor Color, bool bZigzag);

	UFUNCTION(NetMulticast, Unreliable)
	void MulticastChain(FVector A, FVector B, FLinearColor Color);

	UFUNCTION(NetMulticast, Unreliable)
	void MulticastSurf(FVector Feet, FVector_NetQuantizeNormal Dir, float Range, float Time, float Width, FLinearColor Color);

	UFUNCTION(NetMulticast, Unreliable)
	void MulticastTelegraph(FVector Loc, float Radius, float Life, FLinearColor Color = ArcLisible::Danger);

	UFUNCTION(NetMulticast, Unreliable)
	void MulticastTelegraphLine(FVector A, FVector B, float Width, float Life);

	/** Attaque interrompue : son annonce s'efface. */
	UFUNCTION(NetMulticast, Unreliable)
	void MulticastEraseTelegraph(FVector Loc);

	UFUNCTION(NetMulticast, Unreliable)
	void MulticastSplash(FVector Loc, float Radius);

	UFUNCTION(NetMulticast, Unreliable)
	void MulticastPillar(FVector Loc, float Radius, FLinearColor Color);

	UFUNCTION(NetMulticast, Unreliable)
	void MulticastText(FVector Loc, const FString& Text, FLinearColor Color, bool bBig);

	/** Dégâts reçus : chaque écran garde ceux de ses joueurs. */
	UFUNCTION(NetMulticast, Unreliable)
	void MulticastDamage(class AArcCharacterBase* Victim, FVector Loc, float Amount, FLinearColor Color, class AArcCharacterBase* By, bool bDot);

	UFUNCTION(NetMulticast, Reliable)
	void MulticastAnnounce(const FString& Title, const FString& Sub, FLinearColor Color);

	UFUNCTION(NetMulticast, Reliable)
	void MulticastFeed(const FString& Line, FLinearColor Color);

	UFUNCTION(NetMulticast, Unreliable)
	void MulticastSound(EArcSfx Sfx, FVector Loc, float Volume, bool b2D);

	/** Un son enregistré, par son nom (Art/sons, ArcSonsTable.inl). Un nom inconnu ne fait rien. */
	UFUNCTION(NetMulticast, Unreliable)
	void MulticastCue(FName Name, FVector Loc, float Volume = 1.f);
};
