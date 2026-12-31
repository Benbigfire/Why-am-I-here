// Menu principal : solo, même écran (couch coop), en ligne, options, quitter.
// UArcMenu garde l'état et reçoit clavier, souris et manette ; le dessin est dans ArcHUDMenu.cpp.
// En partie : menu pause (Start ou Échap), écran de défaite et menu debug (F2, ou depuis la pause), par-dessus le jeu.
// S'ouvre à chaque début de partie locale, jeu en pause. Tout paramètre de lancement « -Arc... » (essais, démos) le saute,
// et « -ArcSansMenu » ne fait que ça.
#pragma once

#include "CoreMinimal.h"
#include "ArcAthCore.h"
#include "ArcGraphics.h"
#include "ArcSave.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "ArcMenu.generated.h"

class AArcPlayerController;
struct FKeyEvent;

enum class EArcMenuPage : uint8
{
	Root,
	Couch,   // « Qui joue ? » : les places viennent de UArcCouch
	Online,
	Options,
	Graphics, // sous-page des options
	Comfort,  // sous-page des options : aide, touches, vibration, texte, couleurs (ArcConfort.h)
	Interface, // sous-page des options : déplacer et redimensionner les éléments
	Pause,   // en pleine partie
	Defeat,  // tout le groupe est tombé
	Bosses,  // régler les boss en pleine partie : ArcReglagesEnJeu.h
	Debug    // essais : aller à un boss, stuff au hasard...
};

enum class EArcMenuAction : uint8
{
	Continue, // reprendre la partie solo sauvegardée
	Solo,
	Couch,
	Online,
	Options,
	Quit,
	Host,
	Address,
	Join,
	Volume,
	Music,
	Steps,
	StopMotion,
	Drunk, // force du tangage de l'image quand on est soûl
	PhoneFlash, // le petit flash du téléphone du sage
	AutoCast,
	PadButtons, // Xbox ou PlayStation à l'écran
	Fullscreen,
	Graphics,
	Comfort,
	Help,     // dégâts reçus
	Toggle,   // attaque : maintenir, ou un appui pour commencer et un pour arrêter
	Keyboard, // bouger à la souris ou aux touches
	Rumble,
	Shake,
	Calm,     // éclairs et clignotements
	TextSize,
	Colors,
	Guide,    // sorts qui brillent, flèches, conseils
	Interface,
	LayoutReset, // tout remettre à sa place de départ, ou revenir sur ce choix
	Quality,
	Resolution,
	Shadows,
	Light,
	MaxFps,
	VSync,
	ShowFps,
	Back,
	Resume,
	Restart,
	ToFront, // retour au menu principal
	Debug,
	Bosses,
	BossValue, // un réglage de boss : FArcMenuItem::Line
	BossReset, // tout ce boss comme au départ
	Title,     // un titre, ou un vide : ne se choisit pas
	DebugRun // une commande d'essai : FArcMenuItem::Cmd
};

struct FArcMenuItem
{
	EArcMenuAction Action;
	FString Label;
	FString Value;     // réglage affiché à droite
	int32 Awake = 0;   // héros éveillés quand l'entrée est choisie (0 : on ne change rien)
	bool bSmall = false;
	const TCHAR* Cmd = nullptr; // menu debug : commande de AArcGameMode::HandleDebug
	const TCHAR* Arg = TEXT("");
	int32 Line = INDEX_NONE;    // réglage de boss : ArcBossPage::Lignes
};

UCLASS()
class ARCANES_API UArcMenu : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/** À passer à false pour une sortie publique : plus de menu debug, ni par F2 ni dans la pause. */
	static constexpr bool bWithDebug = true;
	/** Menu debug : trois colonnes de sept entrées. */
	static constexpr int32 DebugRows = 11;
	/** « Régler les boss » : lignes visibles à la fois. */
	static constexpr int32 BossRows = 11;

	static UArcMenu* Get(const UObject* Context);
	static bool IsOpen(const UObject* Context);
	/** Lancé avec un paramètre « -Arc... » : essais et démos, sans personne pour répondre aux menus. */
	static bool IsTestRun();

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Début de partie du premier joueur. Vrai si le menu s'est ouvert : la cinématique attend alors le choix. */
	bool OpenAtStart(AArcPlayerController* PC);

	/** Menu pause. Hors réseau, le jeu s'arrête ; en ligne, il continue pour les autres. */
	void OpenPause();
	/** Essais automatiques : la pause, directement sur la page « Interface ». */
	void OpenInterface();
	void CloseForTest() { if (bOpen) Close(); }
	/** Ouvre ou referme le menu debug (F2, Arc_Debug). Rien pour un invité en ligne : c'est l'hôte qui décide. */
	void OpenDebug();
	/** Appelé par l'ATH à chaque image de jeu : ouvre l'écran de défaite, et le ferme quand une nouvelle partie commence. */
	void WatchDefeat();

	/** Appelé par l'ATH à chaque image tant que le menu est ouvert. */
	void Refresh();

	EArcMenuPage GetPage() const { return Page; }
	/** Par-dessus une partie en cours (pause, défaite et leurs options), et non le menu principal. */
	bool IsInGame() const { return Home != EArcMenuPage::Root; }
	/** « Menu principal » a été choisi une fois : il faut confirmer, la partie sera perdue. */
	bool IsConfirming() const { return bConfirm; }
	const TArray<FArcMenuItem>& GetItems() const { return Items; }
	int32 GetSelected() const { return Selected; }
	int32 GetAwake() const { return Awake; }
	const FString& GetAddress() const { return Address; }
	const FString& GetNotice() const { return Notice; }
	/** Accueil : ce que « Continuer » va reprendre, ou ce qu'une nouvelle partie va remplacer. */
	FString GetSavedNote() const;
	bool IsTyping() const;
	/** Réglage de départ des sorts automatiques à la manette ; chacun peut le changer en jeu (croix vers le haut). */
	bool WantsPhoneFlash() const { return bPhoneFlash; }
	bool WantsAutoCast() const { return bAutoCast; }

	/** Tangage de l'image quand le héros est soûl : 1 normal, moins s'il est réduit, 0 s'il est coupé. */
	float DrunkScale() const;

	bool WantsFpsCounter() const { return Graphics.bShowFps; }

	/** Entrée sous la souris (INDEX_NONE : aucune). bMoved : la souris vient de bouger et prend la main sur la sélection. */
	void SetHovered(int32 Index, bool bMoved);

	// ----- Page « Interface » -----
	int32 GetPiece() const { return Piece; }
	int32 GetHoveredPiece() const { return HoveredPiece; }
	bool IsDragging() const { return bDragging; }
	/** Appelé par l'ATH à chaque image de cette page : l'écran, la souris (en unités d'ArcAthCore) et l'élément qui est dessous. */
	void PointLayout(const ArcAth::FScreen& Screen, float X, float Y, int32 Over);
	static const TCHAR* PieceName(int32 Which);

	// ----- Page « Régler les boss » -----
	int32 GetBossPage() const { return BossPage; }
	int32 GetScroll() const { return Scroll; }
	/** Appelé par l'ATH à chaque image de cette page : l'onglet sous la souris, et le bouton - ou + (-1, 0 ou 1). */
	void PointBoss(int32 Tab, int32 Side) { HoveredTab = Tab; HoverSide = Side; }

	// ----- Appelé par le préprocesseur d'entrées -----
	bool HandleKey(const FKeyEvent& E);
	bool HandleClick();
	bool HandleRelease();
	bool HandleWheel(float Delta);

private:
	void Show(EArcMenuPage NewPage);
	void Select(int32 Index);
	void Activate(int32 Direction);
	bool HandleLayoutKey(const FKeyEvent& E);
	void NextPiece(int32 Way);
	void MovePiece(float Dx, float Dy);
	void SizePiece(int32 Steps);
	void SetPiece(const ArcAth::FSet& Set);
	void ResetLayout();
	void LoadLayout() const;
	void SaveLayout() const;
	void ShowBoss(int32 Which);
	void ChangeBoss(int32 Line, float Value);
	void ResetBoss();
	bool HandleBossKey(const FKeyEvent& E);
	/** La prochaine entrée qui se choisit, en sautant les titres. */
	int32 NextRow(int32 From, int32 Way) const;
	void ChangeComfort(EArcMenuAction Action, int32 Direction);
	void ChangeGraphics(EArcMenuAction Action, int32 Direction);
	void Back();
	void Play();
	void Open(EArcMenuPage NewHome);
	void Close();
	void Restart();
	void Continue();
	bool CanOpen() const;
	bool CanDebug() const;
	void RunDebug(const FArcMenuItem& It);
	void ToFront();
	bool IsFresh() const;
	void Join();
	void Type(const FKeyEvent& E);
	void Rebuild();
	void SaveOptions() const;
	bool HasFocus() const;
	AArcPlayerController* Controller() const;

	TSharedPtr<class FArcMenuInput> Input;
	TArray<FArcMenuItem> Items;
	FArcGraphics Graphics;
	ArcAth::FScreen LayoutScreen;
	ArcAth::FLayout LayoutBefore;   // ce que « Tout par défaut » a effacé
	ArcAth::FSet DragFrom;
	FVector2D DragMouse = FVector2D::ZeroVector, LayoutMouse = FVector2D::ZeroVector;
	int32 Piece = ArcAth::Boss;
	int32 HoveredPiece = INDEX_NONE;
	int32 BossPage = 0;
	int32 Scroll = 0;
	int32 HoveredTab = INDEX_NONE;
	int32 HoverSide = 0;
	EArcMenuPage BossFrom = EArcMenuPage::Pause; // la page qui a ouvert celle des boss
	int32 Repeats = 0;              // touche gardée enfoncée : l'élément accélère
	bool bDragging = false;
	bool bCanUndo = false;
	EArcMenuPage Page = EArcMenuPage::Root;
	EArcMenuPage Home = EArcMenuPage::Root; // page où ramène Retour
	double OpenedAt = 0.0;                  // heure réelle
	FString Address;
	FString Notice;
	FArcSavedRun Kept;              // la partie sauvegardée, lue à l'ouverture de l'accueil
	bool bKept = false;
	int32 Selected = 0;
	int32 Hovered = INDEX_NONE;
	int32 Awake = 1;
	float MusicVolume = 0.75f;
	float Volume = 1.f;
	bool bOpen = false;
	bool bJoining = false;
	bool bToFront = false;    // on a demandé le menu principal : la partie rechargée doit l'ouvrir
	bool bRestarting = false; // « Recommencer » choisi, la nouvelle partie arrive
	bool bConfirm = false;
	int32 DrunkChoice = 0; // ArcSoul::ScreenChoice
	bool bAutoCast = false;
	bool bPhoneFlash = true; // le petit flash du carré noir
};
