// Sauvegarde d'une partie solo : ce qu'il faut pour reprendre la tour au début d'un étage.
// AArcGameMode décide quand (AutoSave, ResumeRun) ; ici, ce qui est gardé et le fichier.
//
// Ajouter quelque chose plus tard (sac de pâte, armes fabriquées, quêtes, quartiers brisés) : un champ UPROPERTY de plus.
// Une vieille sauvegarde lui laisse sa valeur de départ, sans rien casser. RÈGLES :
// - ne pas renommer un champ, et ne pas changer sa valeur de départ (une valeur égale au départ n'est pas écrite) ;
// - si un champ change de sens, augmenter UArcSave::Current et convertir les anciennes parties dans UArcSave::Read ;
// - sorts, objets et reliques sont gardés par leur nom : un nom retiré du jeu est ignoré à la reprise.
#pragma once

#include "CoreMinimal.h"
#include "ArcTypes.h"
#include "GameFramework/SaveGame.h"
#include "ArcSave.generated.h"

/** Ce que le héros a changé pour de bon dans un quartier de la grande carte. Les numéros sont ceux d'ArcOuestCore.h. */
USTRUCT()
struct FArcSavedQuarter
{
	GENERATED_BODY()

	UPROPERTY() FName Id;
	UPROPERTY() TArray<int32> Broken;  // caisses brisées
	UPROPERTY() TArray<int32> Cleared; // camps nettoyés
	UPROPERTY() TArray<int32> Opened;  // ponts construits ; une porte brisée est dans Broken
	UPROPERTY() TArray<int32> Clay;    // restes de pâte brisés (ArcPateCore.h)
};

/** Où en est une quête (ArcQueteCore.h, FState). */
USTRUCT()
struct FArcSavedQuest
{
	GENERATED_BODY()

	UPROPERTY() FName Id;
	UPROPERTY() int32 Stage = 0;
	UPROPERTY() int32 Way = 0;
	UPROPERTY() bool bTold = false;
	UPROPERTY() TArray<FName> Dead; // groupes battus, « étape.solution »
};

/** Un morceau d'une arme fabriquée (ArcTableCore.h, FPiece). */
USTRUCT()
struct FArcForgedPiece
{
	GENERATED_BODY()

	UPROPERTY() uint8 Kind = 0;
	UPROPERTY() uint8 Size = 0;
	UPROPERTY() uint8 Color = 0;
	UPROPERTY() float X = 0.f;
	UPROPERTY() float Y = 0.f;
	UPROPERTY() float R = 0.f;
	/** Un trait dessiné : ses points autour de (X, Y), et s'il est rempli. Vides pour un morceau d'avant. */
	UPROPERTY() TArray<FVector2f> Points;
	UPROPERTY() bool bFull = false;
	/** Une forme étalée avec peu de pâte ; 1 : toute sa pâte. */
	UPROPERTY() float Thin = 1.f;
};

USTRUCT()
struct FArcForged
{
	GENERATED_BODY()

	UPROPERTY() FName Form; // epee, pioche...
	UPROPERTY() TArray<FArcForgedPiece> Pieces;
	/** Une vraie arme, trouvée : sa forme suffit, Pieces est vide. */
	UPROPERTY() bool bFound = false;
	/** Étirée (ArcTable::FPull, sept nombres) ou moulée sur un objet : elles se refont, Pieces est vide. */
	UPROPERTY() TArray<float> Pull;
	UPROPERTY() FName Mold;
	UPROPERTY() uint8 Color = 0;
};

USTRUCT()
struct FArcSavedRun
{
	GENERATED_BODY()

	// ----- La tour -----
	UPROPERTY() int32 Floor = 0;
	/** Graine des étages : la même map et le même marchand, tant que la génération ne change pas. */
	UPROPERTY() int32 Seed = 0;

	// ----- Le héros -----
	UPROPERTY() FName ClassId;
	/** Ce que le joueur a posé sur le dernier socle du sage (ArcSage.h) ; vide : rien. */
	UPROPERTY() FArcForged SageGift;
	UPROPERTY() int32 Level = 0;
	UPROPERTY() TArray<FName> Spells;
	UPROPERTY() EArcElement Element = EArcElement::None;
	UPROPERTY() TArray<FName> Upgrades;
	UPROPERTY() TArray<FName> Equipped;

	// ----- Sa bourse et ses reliques -----
	UPROPERTY() TArray<FName> Relics;
	UPROPERTY() int32 Gold = 0;
	UPROPERTY() int32 Earned = 0;
	UPROPERTY() float Change = 0.f;

	// ----- Son sac de pâte (ArcSac.h) -----
	UPROPERTY() TArray<int32> Clay; // boules par couleur, dans l'ordre d'ArcPate::EColor
	UPROPERTY() int32 ClayMax = 0;  // 0 : partie d'avant le sac

	// ----- Ses armes fabriquées (ArcForge.h) -----
	UPROPERTY() TArray<FArcForged> Forged;
	UPROPERTY() int32 ForgedInHand = INDEX_NONE;
	/** Les vraies armes déjà prises dans les bâtiments, par leur forme : elles n'y sont plus. */
	UPROPERTY() TArray<FName> FoundArms;

	// ----- Son score -----
	UPROPERTY() float Damage = 0.f;
	UPROPERTY() float Healing = 0.f;
	UPROPERTY() int32 Kills = 0;
	UPROPERTY() int32 Falls = 0;

	// ----- La grande carte -----
	/** Quartier où l'on reprend. Vide : dans la tour. Floor reste l'étage où la tour reprendrait. */
	UPROPERTY() FName Place;
	UPROPERTY() TArray<FArcSavedQuarter> Quarters;
	/** Sa carte : les cases déjà vues, et les lieux secrets trouvés (ArcCarteCore.h). */
	UPROPERTY() TArray<int32> Seen;
	UPROPERTY() TArray<FName> Secrets;

	/** Sorts déjà revenus depuis l'entremonde ; -1 : il n'y est pas passé, il les a tous. Place « entremonde » : on y reprend. */
	UPROPERTY() int32 Awake = -1;
	/** Camps nettoyés depuis qu'il a tous ses sorts : un sur deux donne un niveau. */
	UPROPERTY() int32 Camps = 0;

	// ----- L'arbre de compétences (ArcArbreCore.h) : une case par voie, dans l'ordre d'ArcArbre::EVoie -----
	UPROPERTY() TArray<int32> TreeDone;
	UPROPERTY() TArray<int32> TreeFork;
	UPROPERTY() int32 TreePoints = 0;
	/** Sorts appris mais pas en main. */
	UPROPERTY() TArray<FName> Bench;

	// ----- Les dialogues -----
	/** Conversations déjà entendues, « personnage.conversation » (Content/Arc/Textes/dialogues.txt). */
	UPROPERTY() TArray<FName> Heard;

	// ----- Les quêtes (Content/Arc/Textes/quetes.txt) -----
	UPROPERTY() TArray<FArcSavedQuest> Quests;
	/** Celle que la flèche suit. */
	UPROPERTY() FName Followed;
	/** Ce que le jeu a signalé aux quêtes (UArcQuetes::Signal), même avant qu'on les ait. */
	UPROPERTY() TArray<FName> Signals;

	// ----- Le téléphone du sage (ArcTelephone.h) -----
	UPROPERTY() bool bPhone = false;
	/** Publications aimées, par leur nom dans Content/Arc/Textes/telephone.txt. */
	UPROPERTY() TArray<FName> PhoneLiked;
	/** Combien de fois le carré noir est venu dans le fil. */
	UPROPERTY() int32 PhoneDark = 0;
};

UCLASS()
class ARCANES_API UArcSave : public USaveGame
{
	GENERATED_BODY()

public:
	/** Version du format écrite par ce jeu. */
	static constexpr int32 Current = 1;

	/** La partie gardée, ou celle d'avant si le fichier est abîmé. Faux : rien à reprendre. */
	static bool Read(FArcSavedRun& Out);
	/** Remplace la partie gardée ; l'ancienne reste en secours. Faux : rien n'a pu être écrit. */
	static bool Write(const FArcSavedRun& Run);
	/** « Guerrier niveau 12, étage 3 : Forge noyée », ou « Guerrier niveau 12, dans l'Ouest : Le désert ». */
	static FString Describe(const FArcSavedRun& Run);
	/** Le fichier de la partie. Les essais automatiques ont le leur : ils ne touchent jamais à celle du joueur. */
	static FString File();
	static FString Backup() { return File() + TEXT(".avant"); }

	/** Essais automatiques : ils ne sauvegardent que si l'un d'eux le demande. */
	static bool bInTests;

	/** Reste à 0 ici : c'est Write qui met la version. */
	UPROPERTY() int32 Version = 0;
	UPROPERTY() FArcSavedRun Saved;
};
