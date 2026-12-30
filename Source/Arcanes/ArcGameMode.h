// Boucle de jeu coop : une manche par salle. Salle nettoyée, un niveau, la grille s'ouvre et l'on monte à la suivante ;
// le boss attend en haut de l'étage, puis l'escalier mène à l'étage du dessus. Sans fin.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "ArcCarteCore.h"
#include "ArcMonster.h"
#include "ArcSave.h"
#include "ArcGameMode.generated.h"

class AArcCharacterBase;
class AArcHero;
class AArcPlayerController;
class AArcStairs;
namespace ArcMap { struct FCamp; }

UCLASS()
class ARCANES_API AArcGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AArcGameMode();

	virtual void StartPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void PostLogin(APlayerController* NewPlayer) override;
	virtual void RestartPlayer(AController* NewPlayer) override;

	void NotifyDeath(AArcCharacterBase* Victim, AArcCharacterBase* Killer);
	/** Le jeu s'arrête pour tout le groupe tant qu'un joueur choisit sa capacité. */
	void UpdateChoicePause();
	/** « Recommencer » sur l'écran de défaite. */
	void AskRestart() { bRestartAsked = true; }
	/** Reprend la partie sauvegardée, au début de son étage. Faux : rien à reprendre, rien n'a changé. */
	bool ResumeRun();
	/** Étage où cette partie solo reprendrait (0 : elle n'est pas sauvegardée). */
	int32 SavedFloor() const { return IsSolo() ? KeptFloor : 0; }
	/** Elle reprendrait sur la grande carte, pas dans la tour. */
	bool SavedInWest() const { return SavedFloor() > 0 && bKeptWest; }
	/** Ou entre la tour et le désert. */
	bool SavedBetween() const { return SavedFloor() > 0 && bKeptBetween; }
	/** La carte de l'Ouest : ce que le héros a vu, et les lieux secrets qu'il a trouvés. */
	const ArcCarte::FSeen& SeenInWest() const { return WestSeen; }
	const std::vector<std::string>& SecretsFound() const { return WestFound; }
	/** Conversations déjà entendues dans cette partie (ArcParole.h). */
	bool HasHeard(FName Talk) const { return Heard.Contains(Talk); }
	/** Celle-ci l'est : la partie s'en souvient, et se sauvegarde si l'on est sur la grande carte. */
	void Hear(FName Talk);
	/** Ce camp de la grande carte (« desert.1 ») est-il nettoyé ? Et : il revient, pour une quête. */
	bool IsCampCleared(const FString& Id) const;
	/** Ce reste de pâte (sa place dans ArcPate::Restes) est-il déjà brisé ? */
	bool IsClayGone(int32 Spot);
	void ReopenCamp(const FString& Id);
	/** Quelque chose a changé sur la grande carte : à sauvegarder tout de suite. */
	void KeepWest();
	/** Un ennemi de quête, de la force des autres. */
	AArcMonster* SpawnQuestFoe(EArcMonsterKind Kind, const FVector& At, bool bHunts);
	/** Un seul joueur, hors ligne : la seule partie qui se sauvegarde, et la seule où l'on parle aux gens. */
	bool IsSolo() const;
	void HandleDebug(AArcPlayerController* PC, const FString& Cmd, const FString& Arg, const FVector& Aim);

	/** Une cellule du shérif s'ouvre, ses prisonniers sortent (AArcHero::ServerOpenCell). */
	void OpenCell(int32 Cell);
	/** Au saloon, avant la bagarre : Who a bousculé, frappé ou cassé quelque chose. Sans effet si elle est déjà lancée. */
	void StartBrawl(AArcHero* Who);
	/** Il demande une bière au comptoir, et le voisin prend un coup de coude (AArcHero::ServerVillageAct). */
	void OrderBeer(AArcHero* Who);

private:
	void StartRound(int32 N);
	/** Le maître de l'étage : la Matriarche au fond, Vorgath au sommet, un gardien entre les deux. */
	void StartBoss();
	void EndRound();
	/** Porte ouverte : on attend le groupe devant elle. */
	void UpdateDoor();
	/** Le groupe passe la porte : noir, salle suivante, choix des améliorations, puis le combat reprend. */
	void StartPassage();
	void UpdatePassage();
	/** Place dans la salle en cours les héros qui n'y sont pas, ou tous. */
	void GatherHeroes(bool bAll = false);
	void Defeat();
	/** Nouvelle partie, ou From : celle qu'on reprend. */
	void ResetRun(const FArcSavedRun* From = nullptr);
	/** Au début d'un étage de la tour, dès que le héros est prêt. */
	void AutoSave();
	/** Écrit la partie telle qu'elle est. Faux : pas maintenant (un choix est ouvert, le héros est tombé, ou ce n'est pas du solo). */
	bool StoreRun(bool bTell);
	/** Boss vaincu : la porte vers la dernière salle s'ouvre. */
	void OpenLastDoor();
	/** La dernière salle : le marchand, puis le grand escalier. */
	void OpenStairs();
	void UpdateDescent(float DeltaSeconds);
	void GoToFloor(int32 NewFloor);
	void SpawnTreasure();
	void ClearFloor();
	void SpawnFromQueue();
	/** Quand il ne reste que le monstre caché : un indice sur la carte, puis il vient. La manche ne reste jamais bloquée. */
	void HurryLurker(float DeltaSeconds);
	void RefreshOil();
	float HealthScale() const;
	float DamageScale() const;
	int32 NumHeroes(bool bAliveOnly) const;
	TArray<AArcHero*> Heroes() const;
	/** Où un héros (re)vient : son point de départ, ou à côté d'un allié debout en couch coop. */
	FVector ReturnPoint(int32 Slot, const AArcHero* Self) const;
	// ----- L'attaque du train (ArcTrain.h) : six vagues, une gare toutes les deux, et le coffre-fort à ouvrir à la dynamite -----
	void GoToTrain();
	void StartTrainWave();
	/** Appelé pendant le combat : cavaliers, dynamiteur de secours, coffre ouvert. Renvoie les ennemis encore à venir. */
	int32 UpdateTrain(float DeltaSeconds);
	void EndTrainWave();
	/** Retour dans la tour, au début de l'étage quitté. */
	void LeaveTrain();
	void ClearTrain();
	/** Un cavalier, ou un chariot plein, à la hauteur du groupe. Late : il part de plus loin, tant de secondes plus tard. Nul s'il n'y a pas de place. */
	AActor* SpawnTrainRider(bool bCart, float Late = 0.f);
	/** Les premiers cavaliers de la première vague, et la cinématique qui les suit. */
	void ShowTrainRiders();
	/** Entre deux vagues : le train freine, le marchand ouvre sur le quai, puis on repart. */
	void UpdateStation();
	/** Ramène à bord tout ce qui est resté sur le quai. */
	void BoardTrain();
	/** Une fois hors de vue : le marchand et les caisses du quai. */
	void CloseQuay();
	/** Le milieu du groupe, le long du train. */
	float TrainGroupY() const;

	// ----- Le village western (ArcVillageCore.h), avant le train : ArcGameModeVillage.cpp -----
	void GoToVillage();
	/** Entre deux combats : on se promène, on choisit une porte, on embarque. */
	void UpdateVillage(float DeltaSeconds);
	/** Tout le groupe passe une porte : noir, puis l'autre côté. To : une salle, ou -1 pour monter dans le train. */
	void CrossVillage(int32 To);
	void UpdateVillagePassage();
	/** On vient d'arriver dans la rue ou dans un bâtiment. */
	void ArriveInVillage();
	void StartVillageFight();
	/** On entre dans un bâtiment plein de monde : la petite cinématique, puis ce qui suit. Faux s'il n'y a rien à montrer. */
	bool StartVillageScene();
	/** Ils nous ont vus. */
	void NoticeHeroes();
	/** Vrai : la mise en scène tient encore tout le monde, rien d'autre à faire. */
	bool UpdateVillageScene();
	/** Les ennemis prennent la place de ceux qu'on a surpris, chacun la sienne. Rend le nombre de ceux qui attendent encore la leur. */
	int32 RiseFromCast(int32& Alive);
	void EndVillageFight();
	/** La banque : tant que le coffre est fermé, il faut quelqu'un qui apporte de la dynamite. */
	int32 UpdateBank(float DeltaSeconds);
	/** Essais, et « Salle suivante » du menu de test : passe tout de suite à la suite. */
	void SkipVillage();
	TArray<FVector> CoffinSpawns() const;
	/** Des objets à briser le long des murs (ArcCasse.h). */
	void FillVillage();

	// ----- La grande carte de l'Ouest (ArcOuestCore.h), seul seulement : ArcGameModeOuest.cpp -----
	/** Y va, ou change de quartier (menu Debug). */
	void GoToOuest(int32 Quarter);
	void UpdateOuest(float DeltaSeconds);
	/** Fait apparaître les caisses et les camps proches, retire les lointains. bAll : tout de suite. */
	void StreamOuest(const FVector& At, bool bAll);
	/** Retient les caisses qui viennent d'être brisées. */
	void NoteCrates();
	/** Restes et tas de pâte (ArcGameModePate.cpp). Left : ce qui peut encore apparaître à cette image. */
	void StreamPate(const FVector& At, int32& Left);
	void NotePate();
	void ClearPate();
	/** Les distilleries proches ; retient les bonbons mangés. bLeave : on s'en va, elles disparaissent toutes. */
	void StreamDistils(const FVector& At, bool bLeave = false);
	/** Les cellules proches (ArcPrison.h). */
	void StreamJails(const FVector& At, bool bLeave = false);
	/** Les trappes proches (ArcTrappe.h). */
	void StreamTraps(const FVector& At, bool bLeave = false);
	void CampCleared(const ArcMap::FCamp& Camp);
public:
	/** Quelque chose a changé chez le héros (un choix dans l'arbre) : à sauvegarder dès que c'est calme. */
	void TouchWest() { bWestDirty = true; }
	/** Grande carte : ce pont vient d'être construit (sa place dans FMap::Passages). On y passe, et la sauvegarde le retient. */
	void OpenWestPassage(int32 Index);
	/** Grande carte : le héros vient d'ouvrir cette cellule (sa place dans FMap::Jails). */
	void OpenJail(int32 Index);
	/** Grande carte : le héros a trouvé cette trappe (sa place dans FMap::Cellars). */
	void KeepTrap(int32 Index);
	/** Grande carte : le héros prend la route du village. Le village mène au train, et le train ramène ici. */
	void TakeTrail();
private:
	struct FArcWestCamp;
	/** Le suivant de ce camp apparaît. */
	void AddFoe(FArcWestCamp& Camp);
	void ForgetCamps();
	/** En partant : à appeler avant que les caisses et les ennemis soient enlevés. */
	void ClearOuest();
	/** Où l'on se relève : à l'arrivée du quartier. */
	FVector WestHome(int32 Slot) const;
	FArcSavedQuarter& WestMemory(int32 Quarter);

	// ----- L'entremonde, entre la tour et le désert (ArcEntremonde.h), seul seulement : ArcGameModeEntremonde.cpp -----
	friend class AArcEntremonde;
	/** Lance le passage. bInside : sans l'aspiration (reprise d'une partie). Faux : pas possible maintenant, et c'est dit à l'écran. */
	bool StartEntremonde(bool bInside);
	/** Le héros a quitté la tour : l'étage devient l'entremonde, et la partie s'y sauvegarde. */
	void EnterEntremonde();
	/** Il tombe dans le désert, sans ses sorts. */
	void LeaveEntremonde();

	void DropRandomItem(const FVector& At, bool bBoss);
	EArcMonsterKind RollKind() const;
	class AArcGameState* GS() const;

	TArray<EArcMonsterKind> Queue;
	float SpawnCd = 0.f;
	int32 ChampionsLeft = 0;  // champions encore à venir dans cette manche
	int32 RoomFoes = 0; // ennemis de la salle en cours
	bool bWantLurker = false; // très rare : un monstre de cette manche ira se cacher
	float LurkerAlone = 0.f;
	double NextPhase = 0.0;
	double DoorEnd = 0.0; // les retardataires passent avec les autres (0 : personne n'est encore à la porte)
	double PassageAt = 0.0;
	bool bCrossed = false; // porte passée, le groupe est déjà dans la salle suivante
	bool bWaitingNext = true;
	bool bRestartAsked = false;
	bool bSavePending = false; // l'étage vient de commencer : à sauvegarder
	int32 KeptFloor = 0;
	TMap<TWeakObjectPtr<AController>, double> RespawnAt;
	int32 BossesBeaten = 0;
	float DescendHold = 0.f;
	bool bChoicePause = false;
	double ChoiceEnd = 0.0; // heure réelle : le temps du jeu est arrêté

	int32 TrainWave = 0;
	int32 TrainRiders = 0;      // cavaliers encore à venir dans cette vague
	bool bTrainCards = false;   // à cet arrêt, chacun a déjà choisi sa carte
	int32 TrainCarts = 0;       // et chariots
	int32 TrainStop = 0;        // gare : 0 aucune, 1 demandée, 2 le train freine, 3 à quai
	double TrainShut = 0.0;     // quand ranger le marchand laissé derrière
	int32 TrainReturn = 1;      // étage de la tour d'où l'on vient
	float TrainRiderCd = 0.f;
	float TrainShow = 0.f;      // combien de temps encore on attend le bon moment pour filmer les premiers cavaliers
	float TrainNoLane = 0.f;    // depuis quand il n'y a plus de place à côté du train (pont)
	float TrainDynamiteCd = 0.f;
	bool bTrainOver = false;

	int32 VillageTo = 0;         // où mène le passage en cours
	int32 VillageDoor = 0;       // bâtiment dont on vient de sortir, ou où l'on vient d'entrer
	bool bVillageLeft = true;    // on s'est éloigné de cette porte : elle sert de nouveau
	/** L'arrivée au village : les habitants se sauvent, la caméra passe sur eux. */
	void StartVillageArrival();
	double ArriveAt = 0.0; // quand cette scène commence ; 0 : déjà jouée
	double SceneSeenAt = 0.0, SceneEnd = 0.0; // mise en scène d'un bâtiment : quand ils nous remarquent, quand on reprend la main
	uint8 ScenesShown = 0;       // un bit par salle : la cinématique n'est montrée qu'une fois
	double BeerAt = 0.0;         // la bière commandée se renverse à cette heure ; 0 : aucune
	TWeakObjectPtr<AArcHero> BeerHero;
	bool bVillageLevel = false;  // un niveau à donner à la sortie
	float VillageHold = 0.f;     // depuis quand tout le groupe attend devant la porte
	float VillageBomberCd = 0.f;

	struct FArcWestCamp
	{
		int32 Camp = 0; // sa place dans FMap::Camps
		TArray<TWeakObjectPtr<AArcMonster>> Foes;
		TArray<EArcMonsterKind> ToCome; // pas encore apparus : un seul à la fois, cinq d'un coup se voyaient (50 ms)
		int32 Size = 0;
		bool bLost = false;
	};
	TArray<FArcWestCamp> WestCamps;
	TMap<int32, TWeakObjectPtr<class AArcCasse>> WestCrates; // par leur place dans FMap::Stashes
	TWeakObjectPtr<class AArcEtabli> WestBench; // l'établi de la grand-place (ArcTable.h)
	TMap<int32, TWeakObjectPtr<class AArcCasse>> WestClay; // restes de pâte, par leur place dans FMap::Clays (ArcGameModePate.cpp)
	TMap<int32, TWeakObjectPtr<class AArcOuvrage>> WestWorks; // tas et ponts, par leur place dans ArcPate::Works
	TArray<TSharedPtr<struct FStreamableHandle>> WestModels; // les ennemis de la carte, chargés à l'avance et gardés tant qu'on y est
	TArray<FArcSavedQuarter> WestKept; // aussi quand on est dans la tour
	TMap<int32, TWeakObjectPtr<class AArcHabitant>> WestFolks; // par leur place dans FMap::Folks
	TMap<int32, TWeakObjectPtr<class AArcPrison>> WestJails; // par leur place dans FMap::Jails
	TMap<int32, TWeakObjectPtr<class AArcTrappe>> WestTraps; // par leur place dans FMap::Cellars
	TMap<int32, TWeakObjectPtr<class AArcDistillerie>> WestDistils; // par leur place dans FMap::Distils
	TArray<FName> Heard; // aussi quand on est dans la tour
	ArcCarte::FSeen WestSeen;           // sa carte de l'Ouest, aussi quand on est dans la tour
	std::vector<std::string> WestFound; // lieux secrets trouvés
	bool bByTrail = false;             // parti de la grande carte par la route : après le train, on y revient
	int32 WestQuarter = INDEX_NONE;    // INDEX_NONE : pas sur la grande carte
	float WestCalm = 0.f;              // depuis quand plus personne ne poursuit le héros
	bool bWestDirty = false;           // quelque chose à sauvegarder
	bool bWestTell = false;            // et à le dire à l'écran : à l'arrivée dans un quartier, pas pour une caisse
	double WestSaveAt = 0.0;
	bool bKeptWest = false;
	bool bKeptBetween = false;

	UPROPERTY()
	TObjectPtr<class AArcCoffreFort> Vault = nullptr;

	UPROPERTY()
	TObjectPtr<AArcStairs> Stairs = nullptr;
};
