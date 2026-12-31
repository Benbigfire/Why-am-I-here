// Les quêtes, dans le jeu : lit Content/Arc/Textes/quetes.txt (relu dès qu'il change), pose sur la grande carte ceux qui les donnent, les objets
// à retrouver et leurs ennemis, et retient où on en est. Seulement seul et hors ligne, comme les dialogues. Les règles sont dans
// ArcQueteCore.h, les paroles passent par ArcParole, le journal et la flèche sont dans ArcHUDSac.cpp, la sauvegarde dans FArcSavedRun.
//
// Quelque chose de spécial doit faire avancer une quête (une porte brisée, un prisonnier libéré) : UArcQuetes::Get(this)->Signal(TEXT("porte_brisee")),
// et la quête l'attend avec « - signal : porte_brisee ». Un signal reste acquis, même envoyé avant la quête.
//
// La table de fabrication se branche avec Craft, plus bas. Tant qu'elle ne l'a pas fait, Made() suffit.
#pragma once

#include "CoreMinimal.h"
#include "ArcMonster.h"
#include "ArcParoleCore.h"
#include "ArcQueteCore.h"
#include "GameFramework/Actor.h"
#include "Subsystems/WorldSubsystem.h"
#include "ArcQuetes.generated.h"

class AArcGameMode;
class AArcHabitant;
class AArcHero;
class AArcPlayerController;
class UArcModel;
struct FArcSavedRun;
struct FStreamableHandle;

/** Un objet à retrouver : il flotte un peu et tourne, on passe dessus pour le prendre. Enterré : un X au sol, où il faut d'abord creuser. */
UCLASS()
class ARCANES_API AArcQueteObjet : public AActor
{
	GENERATED_BODY()

public:
	AArcQueteObjet();
	static AArcQueteObjet* Spawn(UWorld* W, const ArcQuete::FThing& What, const FVector& Ground, bool bBuried = false);
	/** Le X où ce héros peut creuser d'où il est ; nullptr : aucun. */
	static AArcQueteObjet* Near(const AArcHero& H);
	/** Le bouton. Faux s'il n'y a rien à creuser ici. */
	static bool Press(AArcHero& H);
	/** Sorti de terre, et on a eu le temps de le voir. */
	bool IsOut() const { return Dig < 0.f && Age > 0.7f; }
	virtual void Tick(float DeltaSeconds) override;

private:
	UPROPERTY()
	TObjectPtr<USceneComponent> Turning;

	UPROPERTY()
	TObjectPtr<UArcModel> Body;

	UPROPERTY()
	TObjectPtr<UArcModel> Base;

	UPROPERTY()
	TObjectPtr<UArcModel> Cross;

	void Surface(bool bOut);

	float Age = 0.f;
	float Dig = -1.f; // enterré : ce qu'il reste à creuser (s) ; négatif : sorti
	float NextThump = 0.f;
	bool bDigging = false;
};

/** Ce que la table de fabrication sait faire pour les quêtes et le sac. Form : le nom d'une forme (epee, pioche...). */
struct FArcCraft
{
	TFunction<bool(const UObject* Context, FName Form)> Has;
	TFunction<void(const UObject* Context, FName Form)> Take;
};

UCLASS()
class ARCANES_API UArcQuetes : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static UArcQuetes* Get(const UObject* Context);
	/** Rempli une fois pour toutes par la table de fabrication. */
	static FArcCraft& Craft();
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	// ----- Ce que le reste du jeu lui dit -----
	void Signal(FName What);
	bool HasSignal(FName What) const { return Signals.Contains(What); }
	/** Cet objet vient d'être fabriqué. */
	void Made(FName Form);
	void CampCleared(const FString& Camp);
	/** Le héros est tombé : les ennemis des quêtes repartent, et les vagues recommenceront. */
	void ForgetFoes();
	/** On quitte la grande carte. */
	void Leave();
	void StoreTo(FArcSavedRun& Run) const;
	/** Nul : une partie neuve. */
	void Restore(const FArcSavedRun* From);

	// ----- Pour les dialogues (ArcParole) -----
	/** A-t-il quelque chose à dire d'une quête ? */
	bool HasWords(FName Who) const;
	ArcQuete::FCue CueFor(FName Who, bool bUrgent) const;
	/** Le nom affiché de quelqu'un, des quêtes ou des dialogues ; vide : personne ne s'appelle ainsi. */
	FString NameOf(FName Who) const;
	void Told(FName Quest, ArcQuete::EMoment Moment, FName Who);

	// ----- Pour le téléphone du sage (ArcTelephone) : une publication mène à une quête « donnée par : téléphone » -----
	/** Elle attend qu'on suive sa piste. */
	bool CanStart(FName Quest) const;
	/** On suit la piste : la quête commence, et la flèche y mène. */
	void Start(FName Quest);
	// ----- Pour l'écran -----
	const ArcQuete::FBook& GetBook() const { return Book; }
	const ArcQuete::FBoard& GetBoard() const { return Board; }
	/** La quête que la flèche suit ; nul : aucune. */
	const ArcQuete::FQuest* GetFollowed() const;
	void Follow(FName Quest);
	/** Où elle mène, au sol. Faux : nulle part en particulier. */
	bool GetAim(FVector& Out) const;
	/** Les X de la carte : où mènent les quêtes en cours venues du téléphone. */
	TArray<FVector> GetCrosses() const;
	/** Lit le fichier s'il a changé : le journal s'ouvre aussi dans la tour. */
	void Load();
	enum class EMark : uint8 { None, Offers, Waits };
	/** Le signe au-dessus de quelqu'un : il a une quête à donner, ou il attend le héros pour la suite. */
	EMark MarkOf(FName Who) const;
	/** Ce qu'il reste à faire, en une phrase. */
	FString TaskOf(const ArcQuete::FQuest& Q) const;
	/** Les façons d'y arriver, une par ligne. */
	TArray<FString> WaysOf(const ArcQuete::FQuest& Q) const;
	FString RewardOf(const ArcQuete::FQuest& Q) const;

	// ----- Pour le mode de jeu -----
	/** Ennemis de quête réveillés et assez près du héros. */
	int32 CountAwake(const FVector& At) const;

	/** Pour l'essai automatique : un autre texte que celui du fichier. */
	void SetTextForTests(const FString& Text);

private:
	/** Un groupe d'ennemis posé, ou une vague. */
	struct FGang
	{
		std::string Quest;
		int32 Step = 0, Way = 0, Wave = 0, Size = 0;
		bool bWaves = false;
		bool bLost = false; // l'un d'eux a disparu sans qu'on l'ait vu mourir : ce n'est pas gagné
		FVector Mid = FVector::ZeroVector;
		TArray<EArcMonsterKind> ToCome;
		TArray<TWeakObjectPtr<AArcMonster>> Foes;
	};

	AArcGameMode* Mode() const;
	void SetBook(const std::string& Text);
	void Pose(const FVector& At);
	void PoseFoes(const FVector& At);
	void FillGang(FGang& G, const ArcQuete::FWay& W);
	void DropGang(FGang& G);
	void Watch(const FVector& At);
	/** Une quête a changé : le dire, donner la récompense, sauvegarder. */
	void Changed(const ArcQuete::FQuest& Q, ArcQuete::FBoard::EChange What);
	void Did(ArcQuete::EWay Do, const std::string& What);
	void Reward(const ArcQuete::FQuest& Q);
	bool Locate(const std::string& Id, FVector& Out) const;

	ArcQuete::FBook Book;
	ArcQuete::FBoard Board;
	TSet<FName> Signals;
	FName Followed;
	TArray<FGang> Gangs;
	TMap<FString, TWeakObjectPtr<AArcHabitant>> People;
	TMap<FString, TWeakObjectPtr<AArcQueteObjet>> Items;
	TArray<TSharedPtr<FStreamableHandle>> Models; // gardés tant qu'on est sur la grande carte
	FDateTime Stamp = FDateTime::MinValue();
	bool bLoaded = false;
	bool bChecked = false; // lieux et personnages vérifiés, ce qui demande la grande carte
	bool bForTests = false;
	bool bPosed = false;
	float NextLook = 0.f;
	float NextLoad = 0.f;
};
