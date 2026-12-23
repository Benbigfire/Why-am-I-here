// Menu principal : solo, même écran (couch coop), en ligne, options, quitter.
// UArcMenu garde l'état et reçoit clavier, souris et manette ; le dessin est dans ArcHUDMenu.cpp.
// S'ouvre à chaque début de partie locale, jeu en pause. Tout paramètre de lancement « -Arc... » (essais, démos) le saute,
// et « -ArcSansMenu » ne fait que ça.
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "ArcMenu.generated.h"

class AArcPlayerController;
struct FKeyEvent;

enum class EArcMenuPage : uint8
{
	Root,
	Couch,   // « Qui joue ? » : les places viennent de UArcCouch
	Online,
	Options
};

enum class EArcMenuAction : uint8
{
	Solo,
	Couch,
	Online,
	Options,
	Quit,
	Host,
	Address,
	Join,
	Volume,
	StopMotion,
	AutoCast,
	Fullscreen,
	Back
};

struct FArcMenuItem
{
	EArcMenuAction Action;
	FString Label;
	FString Value;     // réglage affiché à droite
	int32 Awake = 0;   // héros éveillés quand l'entrée est choisie (0 : on ne change rien)
	bool bSmall = false;
};

UCLASS()
class ARCANES_API UArcMenu : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static UArcMenu* Get(const UObject* Context);
	static bool IsOpen(const UObject* Context);

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Début de partie du premier joueur. Vrai si le menu s'est ouvert : la cinématique attend alors le choix. */
	bool OpenAtStart(AArcPlayerController* PC);

	/** Appelé par l'ATH à chaque image tant que le menu est ouvert. */
	void Refresh();

	EArcMenuPage GetPage() const { return Page; }
	const TArray<FArcMenuItem>& GetItems() const { return Items; }
	int32 GetSelected() const { return Selected; }
	int32 GetAwake() const { return Awake; }
	const FString& GetAddress() const { return Address; }
	const FString& GetNotice() const { return Notice; }
	bool IsTyping() const;
	/** Réglage de départ des sorts automatiques à la manette ; chacun peut le changer en jeu (croix vers le haut). */
	bool WantsAutoCast() const { return bAutoCast; }

	/** Entrée sous la souris (INDEX_NONE : aucune). bMoved : la souris vient de bouger et prend la main sur la sélection. */
	void SetHovered(int32 Index, bool bMoved);

	// ----- Appelé par le préprocesseur d'entrées -----
	bool HandleKey(const FKeyEvent& E);
	bool HandleClick();

private:
	void Show(EArcMenuPage NewPage);
	void Select(int32 Index);
	void Activate(int32 Direction);
	void Back();
	void Play();
	void Join();
	void Type(const FKeyEvent& E);
	void Rebuild();
	void SaveOptions() const;
	bool HasFocus() const;
	AArcPlayerController* Controller() const;

	TSharedPtr<class FArcMenuInput> Input;
	TArray<FArcMenuItem> Items;
	EArcMenuPage Page = EArcMenuPage::Root;
	FString Address;
	FString Notice;
	int32 Selected = 0;
	int32 Hovered = INDEX_NONE;
	int32 Awake = 1;
	float Volume = 1.f;
	bool bOpen = false;
	bool bJoining = false;
	bool bAutoCast = false;
};
