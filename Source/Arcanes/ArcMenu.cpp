#include "ArcMenu.h"
#include "ArcConfort.h"
#include "ArcDeblocage.h"
#include "ArcCine.h"
#include "ArcCouch.h"
#include "ArcDeck.h"
#include "ArcGameMode.h"
#include "ArcGameState.h"
#include "ArcHero.h"
#include "ArcEntremonde.h"
#include "ArcIntro.h"
#include "ArcPad.h"
#include "ArcPlayerController.h"
#include "ArcArena.h"
#include "ArcMapCore.h"
#include "ArcReglagesEnJeu.h"
#include "ArcRelics.h"
#include "ArcSoulCore.h"
#include "ArcSound.h"
#include "ArcTypes.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Framework/Application/IInputProcessor.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/GameUserSettings.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformApplicationMisc.h"
#include "HAL/PlatformTime.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "UnrealClient.h"

namespace
{
	const TCHAR* MenuSection = TEXT("Arc.Menu");
	const TCHAR* LayoutSection = TEXT("Arc.Interface");
	// noms gardés dans le fichier de réglages : ne pas les changer
	const TCHAR* LayoutKeys[] = { TEXT("Heros"), TEXT("Sorts"), TEXT("Panneaux"), TEXT("Boss"), TEXT("Carte"), TEXT("Etage"), TEXT("Annonce"), TEXT("Journal") };
	static_assert(UE_ARRAY_COUNT(LayoutKeys) == ArcAth::NumPieces, "un nom par élément");
	constexpr int32 MaxAddress = 60;

	IConsoleVariable* StopMotionVar()
	{
		return IConsoleManager::Get().FindConsoleVariable(TEXT("arc.StopMotion"));
	}

	bool IsFullscreen()
	{
		const UGameUserSettings* S = GEngine ? GEngine->GetGameUserSettings() : nullptr;
		return S && S->GetFullscreenMode() != EWindowMode::Windowed;
	}
}

/** Voit passer les entrées avant le jeu : elles marchent aussi pendant la pause. */
class FArcMenuInput : public IInputProcessor
{
public:
	explicit FArcMenuInput(UArcMenu* InOwner) : Owner(InOwner) {}

	virtual void Tick(const float DeltaTime, FSlateApplication& SlateApp, TSharedRef<ICursor> Cursor) override {}
	virtual bool HandleKeyDownEvent(FSlateApplication& SlateApp, const FKeyEvent& E) override { return Owner.IsValid() && Owner->HandleKey(E); }
	virtual bool HandleMouseButtonDownEvent(FSlateApplication& SlateApp, const FPointerEvent& E) override
	{
		return E.GetEffectingButton() == EKeys::LeftMouseButton && Owner.IsValid() && Owner->HandleClick();
	}
	virtual bool HandleMouseButtonUpEvent(FSlateApplication& SlateApp, const FPointerEvent& E) override
	{
		return E.GetEffectingButton() == EKeys::LeftMouseButton && Owner.IsValid() && Owner->HandleRelease();
	}
	virtual bool HandleMouseWheelOrGestureEvent(FSlateApplication& SlateApp, const FPointerEvent& E, const FPointerEvent* Gesture) override
	{
		return Owner.IsValid() && Owner->HandleWheel(E.GetWheelDelta());
	}
	virtual const TCHAR* GetDebugName() const override { return TEXT("ArcMenu"); }

private:
	TWeakObjectPtr<UArcMenu> Owner;
};

// ------------------------------------------------------------------------------------------------
// Ouverture et fermeture
// ------------------------------------------------------------------------------------------------

UArcMenu* UArcMenu::Get(const UObject* Context)
{
	const UWorld* W = Context ? Context->GetWorld() : nullptr;
	UGameInstance* GI = W ? W->GetGameInstance() : nullptr;
	return GI ? GI->GetSubsystem<UArcMenu>() : nullptr;
}

bool UArcMenu::IsOpen(const UObject* Context)
{
	const UArcMenu* M = Get(Context);
	return M && M->bOpen;
}

bool UArcMenu::IsTestRun()
{
	// espace ajoutée devant : Unreal retire le nom du projet, le paramètre peut donc venir en premier
	return (FString(TEXT(" ")) + FCommandLine::Get()).Contains(TEXT(" -Arc"));
}

void UArcMenu::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Collection.InitializeDependency(UArcDeck::StaticClass()); // les choix du joueur passent après les réglages de la console
	Graphics.Load();
	ArcConfort::Load();
	LoadLayout();
	if (GConfig)
	{
		GConfig->GetString(MenuSection, TEXT("Adresse"), Address, GGameUserSettingsIni);
		GConfig->GetFloat(MenuSection, TEXT("Son"), Volume, GGameUserSettingsIni);
		GConfig->GetFloat(MenuSection, TEXT("Musique"), MusicVolume, GGameUserSettingsIni);
		int32 Steps = ArcSound::GetStepStyle();
		if (GConfig->GetInt(MenuSection, TEXT("Pas"), Steps, GGameUserSettingsIni)) ArcSound::SetStepStyle(Steps);
		GConfig->GetBool(MenuSection, TEXT("SortsAutomatiques"), bAutoCast, GGameUserSettingsIni);
		int32 Buttons = 0;
		if (GConfig->GetInt(MenuSection, TEXT("Boutons"), Buttons, GGameUserSettingsIni)) ArcPad::SetChoice(Buttons);
		GConfig->GetBool(MenuSection, TEXT("FlashTelephone"), bPhoneFlash, GGameUserSettingsIni);
		if (GConfig->GetInt(MenuSection, TEXT("EffetSoul"), DrunkChoice, GGameUserSettingsIni)) DrunkChoice = FMath::Clamp(DrunkChoice, 0, 2);
		int32 Stop = 0;
		if (GConfig->GetInt(MenuSection, TEXT("ImageParImage"), Stop, GGameUserSettingsIni))
		{
			if (IConsoleVariable* V = StopMotionVar()) V->Set(Stop, ECVF_SetByConsole);
		}
	}
	Volume = FMath::Clamp(Volume, 0.f, 1.f);
	ArcSound::SetMaster(Volume);
	MusicVolume = FMath::Clamp(MusicVolume, 0.f, 1.f);
	ArcSound::SetMusicVolume(MusicVolume);
	if (FSlateApplication::IsInitialized())
	{
		Input = MakeShared<FArcMenuInput>(this);
		FSlateApplication::Get().RegisterInputPreProcessor(Input);
	}
}

void UArcMenu::Deinitialize()
{
	if (Input.IsValid() && FSlateApplication::IsInitialized()) FSlateApplication::Get().UnregisterInputPreProcessor(Input);
	Input.Reset();
	Super::Deinitialize();
}

AArcPlayerController* UArcMenu::Controller() const
{
	const UGameInstance* GI = GetGameInstance();
	return GI ? Cast<AArcPlayerController>(GI->GetFirstLocalPlayerController()) : nullptr;
}

bool UArcMenu::OpenAtStart(AArcPlayerController* PC)
{
	const UWorld* W = PC ? PC->GetWorld() : nullptr;
	const bool bLocal = W && W->GetNetMode() == NM_Standalone;
	const bool bAsked = bToFront;
	bToFront = false;
	bRestarting = false;
	Home = EArcMenuPage::Root;
	if (!bLocal || (IsTestRun() && !bAsked))
	{
		// partie en ligne en route : on ne revient au menu que si elle s'arrête
		bOpen = false;
		bJoining = false;
		if (UArcCouch* Couch = UArcCouch::Get(PC)) Couch->SetMenuOpen(false);
		return false;
	}
	bOpen = true;
	Notice.Reset();
	Show(EArcMenuPage::Root);
	if (bJoining)
	{
		// l'ami n'a pas répondu : Unreal nous a ramenés à une partie locale
		bJoining = false;
		Show(EArcMenuPage::Online);
		Notice = TEXT("Impossible de rejoindre cette partie. Vérifie l'adresse.");
	}
	Refresh();
	return true;
}

void UArcMenu::Refresh()
{
	AArcPlayerController* PC = Controller();
	if (!bOpen || !PC) return;
	UArcCouch* Couch = UArcCouch::Get(PC);
	if (Couch) Couch->SetMenuOpen(true);
	// en ligne, la partie continue pour les autres
	const bool bAlone = PC->GetNetMode() == NM_Standalone;
	if (bAlone && !UGameplayStatics::IsGamePaused(PC)) UGameplayStatics::SetGamePaused(PC, true);

	if (Page == EArcMenuPage::Couch)
	{
		if (Couch && Couch->IsLobbyOpen()) Awake = FMath::Clamp(Couch->GetLobbySeats().Num(), 1, 4);
		else if (Couch && Couch->IsActive()) Play(); // tout le monde a pris sa place
		else Show(EArcMenuPage::Root);
	}
}

void UArcMenu::Play()
{
	AArcPlayerController* PC = Controller();
	if (!bOpen || !PC) return;
	Close();
	AArcIntro::Start(PC, false); // déjà vue, elle ne repart pas
}

void UArcMenu::Close()
{
	AArcPlayerController* PC = Controller();
	ArcBossPage::Garder();
	bOpen = false;
	bConfirm = false;
	if (!PC) return;
	if (UArcCouch* Couch = UArcCouch::Get(PC)) Couch->SetMenuOpen(false);
	if (PC->GetNetMode() == NM_Standalone) UGameplayStatics::SetGamePaused(PC, false);
}

// ------------------------------------------------------------------------------------------------
// En partie : pause et défaite
// ------------------------------------------------------------------------------------------------

void UArcMenu::Open(EArcMenuPage NewHome)
{
	bOpen = true;
	Home = NewHome;
	OpenedAt = FPlatformTime::Seconds();
	Notice.Reset();
	Show(Home);
	Refresh();
}

bool UArcMenu::CanOpen() const
{
	const AArcPlayerController* PC = Controller();
	const UArcCouch* Couch = UArcCouch::Get(PC);
	if (bOpen || !PC || AArcIntro::IsPlaying(PC->GetWorld()) || AArcEntremonde::IsWatching(PC->GetWorld()) || AArcCine::IsPlaying(PC->GetWorld()) || (Couch && Couch->IsLobbyOpen())) return false;
	const AArcGameState* G = PC->GetWorld()->GetGameState<AArcGameState>();
	return !G || G->Phase != EArcPhase::Defeat; // l'écran de défaite arrive
}

void UArcMenu::OpenPause()
{
	if (CanOpen()) Open(EArcMenuPage::Pause);
}

void UArcMenu::OpenInterface()
{
	OpenPause();
	if (bOpen) Show(EArcMenuPage::Interface);
}

// ------------------------------------------------------------------------------------------------
// Menu debug
// ------------------------------------------------------------------------------------------------

bool UArcMenu::CanDebug() const
{
	const AArcPlayerController* PC = Controller();
	return bWithDebug && PC && PC->GetNetMode() != NM_Client;
}

void UArcMenu::OpenDebug()
{
	if (bOpen && (Page == EArcMenuPage::Debug || Page == EArcMenuPage::Bosses)) Close(); // la commande Arc_Debug referme aussi, comme F2
	else if (CanDebug() && CanOpen()) Open(EArcMenuPage::Debug);
}

void UArcMenu::RunDebug(const FArcMenuItem& It)
{
	AArcPlayerController* PC = Controller();
	AArcGameMode* GM = PC ? PC->GetWorld()->GetAuthGameMode<AArcGameMode>() : nullptr;
	if (!GM || !It.Cmd) return;
	const FString Cmd = It.Cmd;
	FString Arg = It.Arg;
	const AArcHero* H = PC->GetHero();
	if (Cmd == TEXT("classe"))
	{
		// la classe suivante que personne d'autre ne joue
		const TArray<FArcClassDef>& All = ArcData::Classes();
		const FArcClassDef* Now = H && !H->NeedsClassChoice() ? H->GetClassDef() : nullptr;
		const int32 At = Now ? All.IndexOfByPredicate([Now](const FArcClassDef& C) { return C.Id == Now->Id; }) : INDEX_NONE;
		Arg = All[AArcHero::FreeClass(PC->GetWorld(), At + 1, H)].Id.ToString();
	}
	// les réglages du héros gardent le menu ouvert, pour enchaîner avec un boss ; le reste se passe dans la salle
	const bool bStay = Cmd == TEXT("stuff") || Cmd == TEXT("classe") || Cmd == TEXT("dieu") || Cmd == TEXT("pistolero");
	if (!bStay) Close();
	GM->HandleDebug(PC, Cmd, Arg, H ? H->GetAimPoint() : FVector::ZeroVector);
	if (!bStay) return;
	Notice.Reset();
	const FArcClassDef* C = H ? H->GetClassDef() : nullptr;
	if (Cmd == TEXT("stuff") && C)
	{
		TArray<FString> Names;
		for (const FName& Id : H->GetEquipped()) if (const FArcItemDef* D = ArcData::FindItem(Id)) Names.Add(D->Name);
		for (const FName& Id : H->GetRelics()->GetOwned()) if (const FArcRelicDef* D = ArcRelics::Find(Id)) Names.Add(D->Name);
		Notice = FString::Printf(TEXT("%s niveau %d : %s, et %d améliorations"), *C->Name, H->GetLevel(), *FString::Join(Names, TEXT(", ")), H->GetUpgrades().Num());
	}
	Rebuild();
}

void UArcMenu::WatchDefeat()
{
	const AArcPlayerController* PC = Controller();
	const AArcGameState* G = PC ? PC->GetWorld()->GetGameState<AArcGameState>() : nullptr;
	if (!G || bToFront) return;
	if (G->Phase != EArcPhase::Defeat)
	{
		bRestarting = false;
		if (bOpen && Home == EArcMenuPage::Defeat) Close(); // l'hôte a relancé la partie
		return;
	}
	if (bRestarting || IsTestRun() || (bOpen && Home != EArcMenuPage::Pause)) return;
	const UArcCouch* Couch = UArcCouch::Get(PC);
	if (Couch && Couch->IsLobbyOpen()) return;
	// PhaseEnd : le temps de voir le héros tomber
	if (Arc::Now(PC) >= G->PhaseEnd) Open(EArcMenuPage::Defeat);
}

void UArcMenu::Restart()
{
	AArcPlayerController* PC = Controller();
	AArcGameMode* GM = PC ? PC->GetWorld()->GetAuthGameMode<AArcGameMode>() : nullptr;
	if (!GM) return;
	bRestarting = true;
	Close();
	GM->AskRestart();
}

void UArcMenu::Continue()
{
	AArcPlayerController* PC = Controller();
	AArcGameMode* GM = PC ? PC->GetWorld()->GetAuthGameMode<AArcGameMode>() : nullptr;
	if (!GM) return;
	Close(); // aucune image n'est dessinée entre les deux
	if (GM->ResumeRun()) return;
	// le fichier vient de disparaître : on revient où l'on était
	if (IsInGame()) { Open(Home); return; }
	bOpen = true;
	Show(EArcMenuPage::Root);
	Refresh();
}

FString UArcMenu::GetSavedNote() const
{
	if (!bKept || !Items.IsValidIndex(Selected)) return FString();
	if (bConfirm) return FString::Printf(TEXT("Ta partie sauvegardée sera remplacée (%s)."), *UArcSave::Describe(Kept));
	return Items[Selected].Action == EArcMenuAction::Continue ? UArcSave::Describe(Kept) : FString();
}

void UArcMenu::ToFront()
{
	AArcPlayerController* PC = Controller();
	if (!PC) return;
	SaveOptions();
	bToFront = true;
	Home = EArcMenuPage::Root;
	Show(EArcMenuPage::Root);
	// une seule place : le menu principal redemande qui joue
	if (UArcCouch* Couch = UArcCouch::Get(PC)) Couch->Reset();
	// recharge la carte en local ; en ligne, cela quitte aussi la partie
	const FString Map = UWorld::RemovePIEPrefix(PC->GetWorld()->GetOutermost()->GetName());
	PC->ClientTravel(Map, TRAVEL_Absolute);
}

bool UArcMenu::IsFresh() const
{
	// on tapait encore sur les boutons quand le groupe est tombé : ça ne choisit rien
	return Home == EArcMenuPage::Defeat && FPlatformTime::Seconds() - OpenedAt < 0.8;
}

void UArcMenu::Join()
{
	AArcPlayerController* PC = Controller();
	Address.TrimStartAndEndInline();
	if (!PC) return;
	if (Address.IsEmpty())
	{
		Notice = TEXT("Écris d'abord l'adresse de ton ami.");
		return;
	}
	SaveOptions();
	Notice = TEXT("Connexion en cours...");
	bJoining = true;
	PC->Arc_Rejoindre(Address);
}

// ------------------------------------------------------------------------------------------------
// Pages
// ------------------------------------------------------------------------------------------------

void UArcMenu::Rebuild()
{
	using A = EArcMenuAction;
	Items.Reset();
	switch (Page)
	{
	case EArcMenuPage::Root:
		if (bKept) Items.Add({ A::Continue, TEXT("Continuer"), FString(), 1 });
		Items.Add({ A::Solo, bConfirm ? TEXT("Oui, nouvelle partie") : TEXT("Solo"), FString(), 1 });
		Items.Add({ A::Couch, TEXT("Même écran"), FString(), 2 });
		Items.Add({ A::Online, TEXT("En ligne"), FString(), 4 });
		Items.Add({ A::Options, TEXT("Options"), FString(), 0, true });
		Items.Add({ A::Quit, TEXT("Quitter"), FString(), 0, true });
		break;
	case EArcMenuPage::Online:
		Items.Add({ A::Host, TEXT("Héberger"), FString(), 4 });
		Items.Add({ A::Address, FString(), FString(), 4 });
		Items.Add({ A::Join, TEXT("Rejoindre"), FString(), 4 });
		Items.Add({ A::Back, TEXT("Retour"), FString(), 0, true });
		break;
	case EArcMenuPage::Options:
	{
		const IConsoleVariable* Stop = StopMotionVar();
		Items.Add({ A::Volume, TEXT("Son"), FString::Printf(TEXT("%d %%"), FMath::RoundToInt32(Volume * 100.f)) });
		Items.Add({ A::Music, TEXT("Musique"), FString::Printf(TEXT("%d %%"), FMath::RoundToInt32(MusicVolume * 100.f)) });
		Items.Add({ A::Steps, TEXT("Bruits de pas"), ArcSound::StepStyleName(ArcSound::GetStepStyle()) });
		Items.Add({ A::PadButtons, TEXT("Boutons de manette"), ArcPad::ChoiceName(ArcPad::GetChoice()) });
		Items.Add({ A::StopMotion, TEXT("Image par image"), Stop && Stop->GetInt() != 0 ? TEXT("Oui") : TEXT("Non") });
		Items.Add({ A::PhoneFlash, TEXT("Flash du téléphone"), bPhoneFlash ? TEXT("Oui") : TEXT("Non") });
		Items.Add({ A::Comfort, TEXT("Confort") });
		Items.Add({ A::Graphics, TEXT("Graphismes") });
		Items.Add({ A::Interface, TEXT("Interface") });
		Items.Add({ A::Back, TEXT("Retour"), FString(), 0, true });
		break;
	}
	case EArcMenuPage::Comfort:
	{
		const ArcConfort::FSet& S = ArcConfort::Now();
		const auto Part = [](int32 Quarters) { return Quarters > 0 ? FString::Printf(TEXT("%d %%"), Quarters * 25) : FString(TEXT("Coupé")); };
		Items.Add({ A::Help, TEXT("Dégâts reçus"), S.Help == 4 ? TEXT("Moitié plus") : S.Help == 3 ? TEXT("Un quart de plus") : S.Help == 2 ? TEXT("Moitié moins") : S.Help == 1 ? TEXT("Un quart de moins") : TEXT("Normaux") });
		Items.Add({ A::AutoCast, TEXT("Sorts automatiques"), bAutoCast ? TEXT("Oui") : TEXT("Non") });
		Items.Add({ A::Toggle, TEXT("Attaque"), S.bToggle ? TEXT("Un appui") : TEXT("Maintenir") });
		Items.Add({ A::Keyboard, TEXT("Clavier"), S.Keys == ArcConfort::Mouse ? TEXT("Clic droit") : S.Keys == ArcConfort::Wasd ? TEXT("W A S D") : TEXT("Z Q S D") });
		Items.Add({ A::Rumble, TEXT("Vibration"), Part(S.Rumble) });
		Items.Add({ A::Shake, TEXT("Secousses"), Part(S.Shake) });
		Items.Add({ A::Drunk, TEXT("Effet soûl"), DrunkChoice == 2 ? TEXT("Coupé") : DrunkChoice == 1 ? TEXT("Léger") : TEXT("Normal") });
		Items.Add({ A::Calm, TEXT("Éclairs"), S.bCalm ? TEXT("Adoucis") : TEXT("Normaux") });
		Items.Add({ A::TextSize, TEXT("Petits textes"), S.Text == 2 ? TEXT("Très grands") : S.Text == 1 ? TEXT("Grands") : TEXT("Normaux") });
		Items.Add({ A::Colors, TEXT("Couleurs"), S.Vision == ArcConfort::RedGreen ? TEXT("Daltonien") : TEXT("Habituelles") });
		Items.Add({ A::Guide, TEXT("Repères"), S.bGuide ? TEXT("Oui") : TEXT("Non") });
		Items.Add({ A::Back, TEXT("Retour"), FString(), 0, true });
		break;
	}
	case EArcMenuPage::Graphics:
	{
		const FArcGraphics& G = Graphics;
		Items.Add({ A::Quality, TEXT("Qualité"), FArcGraphics::QualityName(G.Quality) });
		Items.Add({ A::Resolution, TEXT("Résolution"), G.Resolution > 0 ? FString::Printf(TEXT("%d %%"), G.Resolution) : FString(TEXT("Automatique")) });
		Items.Add({ A::Shadows, TEXT("Ombres"), FArcGraphics::ShadowName(G.Shadows) });
		Items.Add({ A::Light, TEXT("Lumière"), G.bRichLight ? TEXT("Réaliste") : TEXT("Simple") });
		Items.Add({ A::MaxFps, TEXT("Limite d'images"), G.MaxFps > 0 ? FString::Printf(TEXT("%d / s"), G.MaxFps) : FString(TEXT("Aucune")) });
		Items.Add({ A::VSync, TEXT("Synchro verticale"), G.bVSync ? TEXT("Oui") : TEXT("Non") });
		Items.Add({ A::ShowFps, TEXT("Compteur d'images"), G.bShowFps ? TEXT("Oui") : TEXT("Non") });
		Items.Add({ A::Fullscreen, TEXT("Plein écran"), IsFullscreen() ? TEXT("Oui") : TEXT("Non") });
		Items.Add({ A::Back, TEXT("Retour"), FString(), 0, true });
		break;
	}
	case EArcMenuPage::Interface:
		Items.Add({ A::LayoutReset, bCanUndo ? TEXT("Annuler") : TEXT("Tout par défaut") });
		Items.Add({ A::Back, TEXT("Terminé") });
		break;
	case EArcMenuPage::Pause:
		Items.Add({ A::Resume, TEXT("Reprendre") });
		Items.Add({ A::Options, TEXT("Options") });
		if (CanDebug())
		{
			Items.Add({ A::Bosses, TEXT("Régler les boss") });
			Items.Add({ A::Debug, TEXT("Debug") });
		}
		Items.Add({ A::ToFront, bConfirm ? TEXT("Oui, quitter") : TEXT("Menu principal") });
		break;
	case EArcMenuPage::Defeat:
	{
		// en ligne, seul l'hôte peut relancer la partie
		const AArcPlayerController* PC = Controller();
		const AArcGameMode* GM = PC ? PC->GetWorld()->GetAuthGameMode<AArcGameMode>() : nullptr;
		const int32 Saved = GM ? GM->SavedFloor() : 0;
		if (Saved > 0) Items.Add({ A::Continue, GM->SavedBetween() ? FString(TEXT("Reprendre après la tour")) : GM->SavedInWest() ? FString(TEXT("Reprendre dans l'Ouest")) : FString::Printf(TEXT("Reprendre à l'étage %d"), Saved) });
		if (PC && PC->GetNetMode() != NM_Client) Items.Add({ A::Restart, Saved > 0 ? TEXT("Recommencer la tour") : TEXT("Recommencer") });
		Items.Add({ A::ToFront, TEXT("Menu principal") });
		if (CanDebug()) Items.Add({ A::Debug, TEXT("Debug"), FString(), 0, true }); // réessayer un boss tout de suite
		break;
	}
	case EArcMenuPage::Debug:
	{
		const AArcPlayerController* PC = Controller();
		const AArcHero* H = PC ? PC->GetHero() : nullptr;
		const FArcClassDef* C = H && !H->NeedsClassChoice() ? H->GetClassDef() : nullptr;
		auto Add = [this](const TCHAR* Label, const FString& Value, const TCHAR* Cmd, const TCHAR* Arg)
		{
			Items.Add({ A::DebugRun, Label, Value, 0, false, Cmd, Arg });
		};
		// onze par colonne (DebugRows) : boss, héros, donjon
		Add(TEXT("Matriarche"), TEXT("Étage 1"), TEXT("boss"), TEXT("pieuvre"));
		Add(TEXT("Micacaël"), TEXT("Étage 2"), TEXT("boss"), TEXT("micacael"));
		Add(TEXT("Maître de forge"), TEXT("Étage 3"), TEXT("boss"), TEXT("forge"));
		Add(TEXT("Le Peintre"), TEXT("Étage 4"), TEXT("boss"), TEXT("peintre"));
		Add(TEXT("Vorgath"), TEXT("Étage 5"), TEXT("boss"), TEXT("dragon"));
		Items.Add({ A::Bosses, TEXT("Régler les boss") });
		Add(TEXT("Refaire dialogues et quêtes"), FString(), TEXT("oublier"), TEXT(""));
		Add(TEXT("Tempête de sable"), UArcTempete::DebugNext(PC ? PC->GetWorld() : nullptr), TEXT("tempete"), TEXT(""));
		Add(TEXT("Téléphone du sage"), TEXT("Hors combat, seul"), TEXT("telephone"), TEXT(""));
		Add(TEXT("Téléphone du sage"), TEXT("Le carré noir, sans attendre"), TEXT("telephone"), TEXT("noir"));
		Items.Add({ A::Title, FString() }); // place vide

		Add(TEXT("Stuff au hasard"), TEXT("Niveau 10"), TEXT("stuff"), TEXT("10"));
		Add(TEXT("Stuff au hasard"), TEXT("Niveau 20"), TEXT("stuff"), TEXT("20"));
		Add(TEXT("Un niveau de plus"), H ? FString::Printf(TEXT("Niveau %d"), H->GetLevel()) : FString(), TEXT("niveau"), TEXT("tous"));
		Add(TEXT("Héros"), C ? C->Name : FString(TEXT("À choisir")), TEXT("classe"), TEXT(""));
		Add(TEXT("Invincible"), H && H->bGodMode ? TEXT("Oui") : TEXT("Non"), TEXT("dieu"), TEXT("tous"));
		Add(TEXT("Magasin"), TEXT("+1000 pièces"), TEXT("magasin"), TEXT(""));
		Add(TEXT("Caméra solo"), FArcRoomView::SoloName(), TEXT("camera"), TEXT("")); // sur la grande carte
		Add(TEXT("Fabriquer une pioche"), TEXT("Pour les quêtes"), TEXT("fabriquer"), TEXT("pioche"));
		Add(TEXT("Bonbon magique"), TEXT("Devant le héros"), TEXT("bonbon"), TEXT(""));
		Add(TEXT("Pistolero"), ArcDeblocage::IsOpen(PC ? PC->GetWorld() : nullptr, TEXT("pistolero")) ? TEXT("Débloqué") : TEXT("Verrouillé"), TEXT("pistolero"), TEXT(""));
		Add(TEXT("Arbre de compétences"), TEXT("+9 points, dans l'Ouest"), TEXT("arbre"), TEXT(""));

		Add(TEXT("Salle suivante"), FString(), TEXT("manche"), TEXT(""));
		Add(TEXT("Étage suivant"), FString(), TEXT("etage"), TEXT(""));
		Add(TEXT("Tuer les ennemis"), FString(), TEXT("tuer"), TEXT(""));
		Add(TEXT("Village western"), TEXT("Puis le train"), TEXT("village"), TEXT(""));
		Add(TEXT("Attaque du train"), FString(), TEXT("train"), TEXT(""));
		Add(TEXT("La grande carte"), TEXT("Essai, seul"), TEXT("ouest"), TEXT("0"));
		Add(TEXT("L'entremonde"), TEXT("Après la tour, seul"), TEXT("entremonde"), TEXT(""));
		Add(TEXT("Table de fabrication"), TEXT("4 boules de chaque"), TEXT("table"), TEXT(""));
		Add(TEXT("La distillerie"), TEXT("Devant la porte"), TEXT("distillerie"), TEXT(""));
		Items.Add({ A::Title, FString() }); // place vide
		Items.Add({ A::Back, Home == EArcMenuPage::Debug ? TEXT("Fermer") : TEXT("Retour") });
		// une entrée de trop tomberait dans une colonne hors de l'écran : augmenter DebugRows, et combler les places vides avec A::Title
		ensureMsgf(Items.Num() == 3 * DebugRows, TEXT("Menu debug : %d entrées pour 3 colonnes de %d"), Items.Num(), DebugRows);
		break;
	}
	case EArcMenuPage::Bosses:
	{
		if (BossPage > 0) Items.Add({ A::DebugRun, TEXT("Affronter ce boss maintenant"), FString(), 0, false, TEXT("boss"), ArcBossPage::Commande(BossPage) });
		const TArray<ArcBossPage::FLigne>& Lines = ArcBossPage::Lignes();
		FString Before;
		for (int32 i = 0; i < Lines.Num(); ++i)
		{
			if (Lines[i].Page != BossPage) continue;
			if (Before != Lines[i].Section) Items.Add({ A::Title, Lines[i].Section });
			Before = Lines[i].Section;
			FArcMenuItem It{ A::BossValue, Lines[i].Nom, ArcBossPage::Affiche(i, ArcBossPage::Lire(i)) };
			It.Line = i;
			Items.Add(It);
		}
		Items.Add({ A::BossReset, bConfirm ? TEXT("Oui, effacer mes changements de cette page") : TEXT("Tout remettre comme au départ") });
		Items.Add({ A::Back, TEXT("Retour") });
		break;
	}
	case EArcMenuPage::Couch:
		break; // les touches sont lues par UArcCouch
	}
	Selected = Items.Num() > 0 ? FMath::Clamp(Selected, 0, Items.Num() - 1) : 0;
}

void UArcMenu::Show(EArcMenuPage NewPage)
{
	ArcBossPage::Garder(); // la page des boss, quand on la quitte ou qu'on change d'onglet
	Page = NewPage;
	if (NewPage == EArcMenuPage::Root) bKept = UArcSave::Read(Kept);
	bConfirm = false;
	bDragging = false;
	bCanUndo = false;
	Selected = 0;
	Hovered = INDEX_NONE;
	Scroll = 0;
	Rebuild();
	Select(Items.IsValidIndex(0) && Items[0].Action == EArcMenuAction::Title ? NextRow(0, 1) : 0);
}

void UArcMenu::Select(int32 Index)
{
	if (!Items.IsValidIndex(Index)) return;
	if (bConfirm && Index != Selected)
	{
		bConfirm = false;
		Rebuild();
	}
	if (Page == EArcMenuPage::Bosses)
	{
		if (Index != Selected) Notice.Reset();
		const bool bUnderTitle = Index > 0 && Items[Index - 1].Action == EArcMenuAction::Title;
		Scroll = FMath::Clamp(Scroll, Index - BossRows + 1, bUnderTitle ? Index - 1 : Index);
		Scroll = FMath::Clamp(Scroll, 0, FMath::Max(0, Items.Num() - BossRows));
	}
	Selected = Index;
	if (Items[Index].Awake > 0) Awake = Items[Index].Awake;
}

void UArcMenu::SetHovered(int32 Index, bool bMoved)
{
	Hovered = Index;
	if (bMoved && Items.IsValidIndex(Index) && Index != Selected) Select(Index);
}

bool UArcMenu::IsTyping() const
{
	return bOpen && Items.IsValidIndex(Selected) && Items[Selected].Action == EArcMenuAction::Address;
}

void UArcMenu::Back()
{
	if (Page == EArcMenuPage::Pause || (Page == EArcMenuPage::Debug && Home == EArcMenuPage::Debug)) Close();
	if (Page == Home) return;
	SaveOptions();
	Notice.Reset();
	Show(Page == EArcMenuPage::Bosses ? BossFrom : Page == EArcMenuPage::Graphics || Page == EArcMenuPage::Comfort || Page == EArcMenuPage::Interface ? EArcMenuPage::Options : Home);
}

void UArcMenu::Activate(int32 Direction)
{
	AArcPlayerController* PC = Controller();
	if (!PC || !Items.IsValidIndex(Selected)) return;
	switch (Items[Selected].Action)
	{
	case EArcMenuAction::Continue:
		Continue();
		break;
	case EArcMenuAction::Solo:
		if (bKept && !bConfirm)
		{
			bConfirm = true; // la nouvelle partie remplacera celle qui est gardée : on demande une fois
			Rebuild();
		}
		else Play();
		break;
	case EArcMenuAction::Couch:
		if (UArcCouch* Couch = UArcCouch::Get(PC))
		{
			Show(EArcMenuPage::Couch);
			Couch->OpenLobby();
		}
		break;
	case EArcMenuAction::Online:
		Notice.Reset();
		Show(EArcMenuPage::Online);
		break;
	case EArcMenuAction::Options:
		Show(EArcMenuPage::Options);
		break;
	case EArcMenuAction::Debug:
		Notice.Reset();
		Show(EArcMenuPage::Debug);
		break;
	case EArcMenuAction::Bosses:
	{
		// tout de suite celui de l'étage : c'est sans doute lui qu'on vient d'affronter
		const AArcGameState* G = PC->GetWorld()->GetGameState<AArcGameState>();
		BossFrom = Page;
		ShowBoss(G && G->Floor < ArcMap::TrainFloor ? AArcArena::Theme(G->Floor).Kind + 1 : 0);
		break;
	}
	case EArcMenuAction::BossValue:
		if (Direction != 0) ChangeBoss(Items[Selected].Line, ArcBossPage::Suivante(Items[Selected].Line, Direction));
		break;
	case EArcMenuAction::BossReset:
		if (bConfirm) ResetBoss();
		bConfirm = !bConfirm;
		Rebuild();
		break;
	case EArcMenuAction::Title:
		break;
	case EArcMenuAction::DebugRun:
		RunDebug(FArcMenuItem(Items[Selected])); // copie : la liste est refaite en route
		break;
	case EArcMenuAction::Quit:
		UKismetSystemLibrary::QuitGame(PC, PC, EQuitPreference::Quit, false);
		break;
	case EArcMenuAction::Host:
		Notice = TEXT("Ouverture de ta partie...");
		PC->Arc_Heberger();
		break;
	case EArcMenuAction::Address:
	case EArcMenuAction::Join:
		Join();
		break;
	case EArcMenuAction::Volume:
	{
		// par quarts ; après 100 %, un clic repart de zéro
		int32 Step = FMath::RoundToInt32(Volume * 4.f) + (Direction < 0 ? -1 : 1);
		if (Direction == 0) Step %= 5;
		Volume = FMath::Clamp(Step, 0, 4) * 0.25f;
		ArcSound::SetMaster(Volume);
		ArcSound::Play2D(PC, EArcSfx::Hit, 0.8f);
		Rebuild();
		break;
	}
	case EArcMenuAction::Music:
	{
		int32 Step = FMath::RoundToInt32(MusicVolume * 4.f) + (Direction < 0 ? -1 : 1);
		if (Direction == 0) Step %= 5;
		MusicVolume = FMath::Clamp(Step, 0, 4) * 0.25f;
		ArcSound::SetMusicVolume(MusicVolume);
		Rebuild();
		break;
	}
	case EArcMenuAction::Steps:
	{
		ArcSound::SetStepStyle(ArcSound::GetStepStyle() + (Direction < 0 ? -1 : 1));
		ArcSound::Cue2D(PC, ArcSound::StepCue(), 2.f); // le nouveau pas s'entend tout de suite
		Rebuild();
		break;
	}
	case EArcMenuAction::AutoCast:
		bAutoCast = !bAutoCast;
		if (const UArcCouch* Couch = UArcCouch::Get(PC))
		{
			for (AArcPlayerController* P : Couch->Controllers()) P->SetAutoCast(bAutoCast);
		}
		Rebuild();
		break;
	case EArcMenuAction::PadButtons:
		ArcPad::SetChoice(ArcPad::GetChoice() + (Direction < 0 ? -1 : 1));
		Rebuild();
		break;
	case EArcMenuAction::StopMotion:
		if (IConsoleVariable* V = StopMotionVar()) V->Set(V->GetInt() == 0 ? 1 : 0, ECVF_SetByConsole);
		Rebuild();
		break;
	case EArcMenuAction::PhoneFlash:
		bPhoneFlash = !bPhoneFlash;
		Rebuild();
		break;
	case EArcMenuAction::Drunk:
		DrunkChoice = (DrunkChoice + (Direction < 0 ? 2 : 1)) % 3;
		Rebuild();
		break;
	case EArcMenuAction::Graphics:
		Show(EArcMenuPage::Graphics);
		break;
	case EArcMenuAction::Interface:
		Show(EArcMenuPage::Interface);
		break;
	case EArcMenuAction::Comfort:
		Show(EArcMenuPage::Comfort);
		break;
	case EArcMenuAction::Help:
	case EArcMenuAction::Toggle:
	case EArcMenuAction::Keyboard:
	case EArcMenuAction::Rumble:
	case EArcMenuAction::Shake:
	case EArcMenuAction::Calm:
	case EArcMenuAction::TextSize:
	case EArcMenuAction::Colors:
	case EArcMenuAction::Guide:
		ChangeComfort(Items[Selected].Action, Direction);
		break;
	case EArcMenuAction::LayoutReset:
		ResetLayout();
		break;
	case EArcMenuAction::Quality:
	case EArcMenuAction::Resolution:
	case EArcMenuAction::Shadows:
	case EArcMenuAction::Light:
	case EArcMenuAction::MaxFps:
	case EArcMenuAction::VSync:
	case EArcMenuAction::ShowFps:
		ChangeGraphics(Items[Selected].Action, Direction);
		break;
	case EArcMenuAction::Fullscreen:
		// dans l'éditeur, la fenêtre de jeu appartient à Unreal : le réglage ne vaut que pour le jeu lancé seul
		if (UGameUserSettings* S = GEngine && !GIsEditor ? GEngine->GetGameUserSettings() : nullptr)
		{
			S->SetFullscreenMode(IsFullscreen() ? EWindowMode::Windowed : EWindowMode::WindowedFullscreen);
			S->ApplySettings(false);
		}
		Rebuild();
		break;
	case EArcMenuAction::Back:
		Back();
		break;
	case EArcMenuAction::Resume:
		Close();
		break;
	case EArcMenuAction::Restart:
		Restart();
		break;
	case EArcMenuAction::ToFront:
		if (Page == EArcMenuPage::Pause && !bConfirm)
		{
			bConfirm = true; // la partie sera perdue : on demande une fois
			Rebuild();
		}
		else ToFront();
		break;
	}
}

void UArcMenu::ChangeComfort(EArcMenuAction Action, int32 Direction)
{
	// gauche et droite s'arrêtent au bout de la liste ; un clic ou A repart au début
	const auto Step = [Direction](int32 At, int32 Num) { return Direction == 0 ? (At + 1) % Num : FMath::Clamp(At + Direction, 0, Num - 1); };
	ArcConfort::FSet& S = ArcConfort::Now();
	AArcPlayerController* PC = Controller();
	switch (Action)
	{
	case EArcMenuAction::Help:
	{
		constexpr int32 Order[] = { 2, 1, 0, 3, 4 }; // du plus facile au plus dur ; les nombres enregistrés, eux, ne changent pas
		int32 At = 0;
		while (Order[At] != S.Help) ++At;
		S.Help = Order[Step(At, 5)];
		break;
	}
	case EArcMenuAction::Toggle:
		S.bToggle = !S.bToggle;
		if (AArcHero* H = PC ? PC->GetHero() : nullptr) H->SetAttackHeld(false); // elle ne reste pas enclenchée
		break;
	case EArcMenuAction::Keyboard:
		S.Keys = Step(S.Keys, ArcConfort::NumKeys);
		if (const UArcCouch* Couch = UArcCouch::Get(PC)) for (AArcPlayerController* P : Couch->Controllers()) P->MapKeyboard();
		else if (PC) PC->MapKeyboard();
		break;
	case EArcMenuAction::Rumble:
		S.Rumble = Step(S.Rumble, 5);
		ArcConfort::Buzz(PC, ArcConfort::BuzzHurt); // on la sent tout de suite
		break;
	case EArcMenuAction::Shake: S.Shake = Step(S.Shake, 5); break;
	case EArcMenuAction::Calm: S.bCalm = !S.bCalm; break;
	case EArcMenuAction::TextSize: S.Text = Step(S.Text, 3); break;
	case EArcMenuAction::Colors: S.Vision = Step(S.Vision, ArcConfort::NumVisions); break;
	case EArcMenuAction::Guide:
		S.bGuide = !S.bGuide;
		if (S.bGuide) ArcConfort::Lessons() = ArcConfort::FLessons(); // les remettre, c'est vouloir les revoir
		break;
	default: return;
	}
	S.Settle();
	ArcConfort::Apply();
	Rebuild();
}

void UArcMenu::ChangeGraphics(EArcMenuAction Action, int32 Direction)
{
	// gauche et droite s'arrêtent au bout de la liste ; un clic ou A repart au début
	auto Step = [Direction](int32 At, int32 Num)
	{
		return Direction == 0 ? (At + 1) % Num : FMath::Clamp(At + Direction, 0, Num - 1);
	};
	auto Next = [&Step](const TArray<int32>& Choices, int32 Now)
	{
		return Choices[Step(FMath::Max(0, Choices.Find(Now)), Choices.Num())];
	};
	switch (Action)
	{
	case EArcMenuAction::Quality: Graphics.SetQuality(Step(Graphics.Quality, 4)); break;
	case EArcMenuAction::Resolution: Graphics.Resolution = Next({ 0, 50, 60, 70, 80, 90, 100 }, Graphics.Resolution); break;
	case EArcMenuAction::Shadows: Graphics.Shadows = Step(Graphics.Shadows, 4); break;
	case EArcMenuAction::Light: Graphics.bRichLight = !Graphics.bRichLight; break;
	case EArcMenuAction::MaxFps:
	case EArcMenuAction::VSync:
		// « Aucune » tout à droite, après la plus haute : pousser à droite pour plus d'images n'en retire plus
		if (Action == EArcMenuAction::MaxFps) Graphics.MaxFps = Next({ 30, 40, 60, 90, 120, 144, 165, 180, 240, 0 }, Graphics.MaxFps);
		else Graphics.bVSync = !Graphics.bVSync;
		Graphics.CommitPace();
		Rebuild();
		return;
	case EArcMenuAction::ShowFps:
		// le compteur seul ne remplace pas les réglages automatiques
		Graphics.bShowFps = !Graphics.bShowFps;
		Rebuild();
		return;
	default: return;
	}
	Graphics.Commit();
	Rebuild();
}

// ------------------------------------------------------------------------------------------------
// Page « Régler les boss » (valeurs : ArcReglagesEnJeu, dessin : ArcHUDReglages.cpp)
// ------------------------------------------------------------------------------------------------

void UArcMenu::ShowBoss(int32 Which)
{
	BossPage = (Which + ArcBossPage::NumPages) % ArcBossPage::NumPages;
	Notice.Reset();
	Show(EArcMenuPage::Bosses);
}

void UArcMenu::ChangeBoss(int32 Line, float Value)
{
	if (Line == INDEX_NONE || !CanDebug()) return;
	ArcBossPage::Ecrire(Line, Value);
	if (AArcGameState* G = Controller()->GetWorld()->GetGameState<AArcGameState>()) G->ShareBossSettings();
	Notice.Reset();
	Rebuild();
}

void UArcMenu::ResetBoss()
{
	for (int32 i = 0; i < ArcBossPage::Lignes().Num(); ++i)
	{
		if (ArcBossPage::Lignes()[i].Page == BossPage && ArcBossPage::EstChange(i)) ChangeBoss(i, ArcBossPage::Lignes()[i].Depart);
	}
}

int32 UArcMenu::NextRow(int32 From, int32 Way) const
{
	int32 At = From;
	for (int32 i = 0; i < Items.Num(); ++i)
	{
		At = (At + Way + Items.Num()) % Items.Num();
		if (Items[At].Action != EArcMenuAction::Title) return At;
	}
	return From;
}

bool UArcMenu::HandleBossKey(const FKeyEvent& E)
{
	const FKey K = E.GetKey();
	const bool bFirst = !E.IsRepeat();
	Repeats = bFirst ? 0 : Repeats + 1;
	const int32 Fast = Repeats > 24 ? 10 : Repeats > 10 ? 4 : 1; // touche gardée enfoncée : de plus en plus vite
	const int32 Line = Items.IsValidIndex(Selected) ? Items[Selected].Line : INDEX_NONE;
	if (K == EKeys::F2) { if (bFirst) Close(); }
	else if (K == EKeys::PageDown || K == EKeys::Gamepad_RightShoulder || (K == EKeys::Tab && !E.IsShiftDown())) { if (bFirst) ShowBoss(BossPage + 1); }
	else if (K == EKeys::PageUp || K == EKeys::Gamepad_LeftShoulder || K == EKeys::Tab) { if (bFirst) ShowBoss(BossPage - 1); }
	else if (K == EKeys::Up || K == EKeys::Gamepad_DPad_Up || K == EKeys::Gamepad_LeftStick_Up) Select(NextRow(Selected, -1));
	else if (K == EKeys::Down || K == EKeys::Gamepad_DPad_Down || K == EKeys::Gamepad_LeftStick_Down) Select(NextRow(Selected, 1));
	else if (K == EKeys::Left || K == EKeys::Gamepad_DPad_Left || K == EKeys::Gamepad_LeftStick_Left) { if (Line != INDEX_NONE) Activate(-Fast); }
	else if (K == EKeys::Right || K == EKeys::Gamepad_DPad_Right || K == EKeys::Gamepad_LeftStick_Right) { if (Line != INDEX_NONE) Activate(Fast); }
	else if (K == EKeys::R || K == EKeys::Gamepad_FaceButton_Top) { if (bFirst && Line != INDEX_NONE) ChangeBoss(Line, ArcBossPage::Lignes()[Line].Depart); }
	else if (K == EKeys::C || K == EKeys::Gamepad_FaceButton_Left)
	{
		if (!bFirst) return true;
		ArcBossPage::Garder();
		FPlatformApplicationMisc::ClipboardCopy(*ArcBossPage::Texte());
		Notice = TEXT("Copié. Colle-le dans la conversation avec Claude (Ctrl + V) : ces valeurs iront dans la version suivante.");
	}
	else return false;
	return true;
}

float UArcMenu::DrunkScale() const
{
	return ArcSoul::ScreenChoice(DrunkChoice);
}

void UArcMenu::SaveOptions() const
{
	if (!GConfig) return;
	const IConsoleVariable* Stop = StopMotionVar();
	GConfig->SetString(MenuSection, TEXT("Adresse"), *Address, GGameUserSettingsIni);
	GConfig->SetFloat(MenuSection, TEXT("Son"), Volume, GGameUserSettingsIni);
	GConfig->SetFloat(MenuSection, TEXT("Musique"), MusicVolume, GGameUserSettingsIni);
	GConfig->SetInt(MenuSection, TEXT("Pas"), ArcSound::GetStepStyle(), GGameUserSettingsIni);
	GConfig->SetBool(MenuSection, TEXT("SortsAutomatiques"), bAutoCast, GGameUserSettingsIni);
	GConfig->SetInt(MenuSection, TEXT("Boutons"), ArcPad::GetChoice(), GGameUserSettingsIni);
	GConfig->SetBool(MenuSection, TEXT("FlashTelephone"), bPhoneFlash, GGameUserSettingsIni);
	GConfig->SetInt(MenuSection, TEXT("EffetSoul"), DrunkChoice, GGameUserSettingsIni);
	GConfig->SetBool(TEXT("Arc.Graphismes"), TEXT("Compteur"), Graphics.bShowFps, GGameUserSettingsIni);
	GConfig->SetInt(MenuSection, TEXT("ImageParImage"), Stop ? Stop->GetInt() : 0, GGameUserSettingsIni);
	ArcConfort::Save();
	SaveLayout();
	GConfig->Flush(false, GGameUserSettingsIni);
}

// ------------------------------------------------------------------------------------------------
// Page « Interface » : déplacer et redimensionner les éléments (calcul : ArcAthCore.h, dessin : ArcHUDInterface.cpp)
// ------------------------------------------------------------------------------------------------

const TCHAR* UArcMenu::PieceName(int32 Which)
{
	switch (Which)
	{
	case ArcAth::Heros: return TEXT("Ton héros");
	case ArcAth::Sorts: return TEXT("Tes sorts");
	case ArcAth::Panneaux: return TEXT("Panneaux des joueurs");
	case ArcAth::Boss: return TEXT("Barre de vie du boss");
	case ArcAth::Carte: return TEXT("Ennemis restants");
	case ArcAth::Etage: return TEXT("Étage et salle");
	case ArcAth::Annonce: return TEXT("Annonces");
	default: return TEXT("Événements");
	}
}

void UArcMenu::LoadLayout() const
{
	ArcAth::Layout() = ArcAth::FLayout();
	if (!GConfig) return;
	for (int32 i = 0; i < ArcAth::NumPieces; ++i)
	{
		// « gauche-droite haut-bas taille » ; une ligne abîmée à la main laisse l'élément à sa place
		FString Line;
		TArray<FString> Parts;
		if (!GConfig->GetString(LayoutSection, LayoutKeys[i], Line, GGameUserSettingsIni) || Line.ParseIntoArrayWS(Parts) != 3) continue;
		ArcAth::FSet Set;
		Set.Dx = FMath::Clamp(FCString::Atof(*Parts[0]), -4000.f, 4000.f);
		Set.Dy = FMath::Clamp(FCString::Atof(*Parts[1]), -4000.f, 4000.f);
		Set.Size = FCString::Atof(*Parts[2]);
		if (Set.Size <= 0.f) continue;
		Set.Size = FMath::Clamp(Set.Size, ArcAth::MinSize, ArcAth::MaxSize);
		ArcAth::Layout().Of[i] = Set;
	}
}

void UArcMenu::SaveLayout() const
{
	for (int32 i = 0; i < ArcAth::NumPieces; ++i)
	{
		const ArcAth::FSet& Set = ArcAth::Layout().Of[i];
		// rien d'écrit pour un élément jamais touché : il suivra la place de départ si elle change dans une mise à jour
		if (Set.IsDefault()) GConfig->RemoveKey(LayoutSection, LayoutKeys[i], GGameUserSettingsIni);
		else GConfig->SetString(LayoutSection, LayoutKeys[i], *FString::Printf(TEXT("%.1f %.1f %.2f"), Set.Dx, Set.Dy, Set.Size), GGameUserSettingsIni);
	}
}

void UArcMenu::PointLayout(const ArcAth::FScreen& Screen, float X, float Y, int32 Over)
{
	LayoutScreen = Screen;
	LayoutMouse = FVector2D(X, Y);
	HoveredPiece = Over;
	if (!ArcAth::IsUsed(Piece, Screen.bCouch)) Piece = ArcAth::Boss;
	if (!bDragging) return;
	if (!HasFocus()) { bDragging = false; return; } // bouton relâché dans une autre fenêtre
	ArcAth::FSet Set = DragFrom;
	Set.Dx += float(LayoutMouse.X - DragMouse.X);
	Set.Dy += float(LayoutMouse.Y - DragMouse.Y);
	// près de sa place de départ, il s'y remet tout seul
	if (FMath::Abs(Set.Dx) < 7.f) Set.Dx = 0.f;
	if (FMath::Abs(Set.Dy) < 7.f) Set.Dy = 0.f;
	if (Set.Dx != DragFrom.Dx || Set.Dy != DragFrom.Dy) SetPiece(Set);
}

void UArcMenu::SetPiece(const ArcAth::FSet& Set)
{
	ArcAth::Layout().Of[Piece] = ArcAth::Settle(Piece, Set, LayoutScreen);
	if (!bCanUndo) return;
	bCanUndo = false;
	Rebuild();
}

void UArcMenu::NextPiece(int32 Way)
{
	for (int32 i = 0; i < ArcAth::NumPieces; ++i)
	{
		Piece = (Piece + Way + ArcAth::NumPieces) % ArcAth::NumPieces;
		if (ArcAth::IsUsed(Piece, LayoutScreen.bCouch)) return;
	}
}

void UArcMenu::MovePiece(float Dx, float Dy)
{
	ArcAth::FSet Set = ArcAth::Layout().Of[Piece];
	Set.Dx += Dx;
	Set.Dy += Dy;
	SetPiece(Set);
}

void UArcMenu::SizePiece(int32 Steps)
{
	ArcAth::FSet Set = ArcAth::Layout().Of[Piece];
	Set.Size = FMath::RoundToFloat(Set.Size * 20.f + Steps) / 20.f; // par 5 %
	SetPiece(Set);
	if (bDragging) { DragFrom = ArcAth::Layout().Of[Piece]; DragMouse = LayoutMouse; }
}

void UArcMenu::ResetLayout()
{
	bDragging = false;
	if (bCanUndo) ArcAth::Layout() = LayoutBefore;
	else
	{
		LayoutBefore = ArcAth::Layout();
		ArcAth::Layout() = ArcAth::FLayout();
	}
	bCanUndo = !bCanUndo;
	Rebuild();
}

bool UArcMenu::HandleRelease()
{
	if (!bDragging) return false;
	bDragging = false;
	return true;
}

bool UArcMenu::HandleWheel(float Delta)
{
	if (bOpen && Page == EArcMenuPage::Bosses && HasFocus() && Delta != 0.f)
	{
		// la sélection reste dans ce qu'on voit
		Scroll = FMath::Clamp(Scroll + (Delta > 0.f ? -3 : 3), 0, FMath::Max(0, Items.Num() - BossRows));
		int32 At = FMath::Clamp(Selected, Scroll, FMath::Min(Scroll + BossRows, Items.Num()) - 1);
		if (Items[At].Action == EArcMenuAction::Title) At = NextRow(At, At > Scroll ? -1 : 1);
		if (At != Selected) Select(At);
		return true;
	}
	if (!bOpen || Page != EArcMenuPage::Interface || !HasFocus() || Delta == 0.f) return false;
	if (!bDragging && HoveredPiece != INDEX_NONE) Piece = HoveredPiece;
	SizePiece(Delta > 0.f ? 1 : -1);
	return true;
}

bool UArcMenu::HandleLayoutKey(const FKeyEvent& E)
{
	const FKey K = E.GetKey();
	const bool bFirst = !E.IsRepeat();
	Repeats = bFirst ? 0 : Repeats + 1;
	const float Step = Repeats > 6 ? 30.f : Repeats > 0 ? 15.f : 6.f; // une touche brève : au plus juste
	if (K == EKeys::Up || K == EKeys::Gamepad_DPad_Up || K == EKeys::Gamepad_LeftStick_Up) MovePiece(0.f, -Step);
	else if (K == EKeys::Down || K == EKeys::Gamepad_DPad_Down || K == EKeys::Gamepad_LeftStick_Down) MovePiece(0.f, Step);
	else if (K == EKeys::Left || K == EKeys::Gamepad_DPad_Left || K == EKeys::Gamepad_LeftStick_Left) MovePiece(-Step, 0.f);
	else if (K == EKeys::Right || K == EKeys::Gamepad_DPad_Right || K == EKeys::Gamepad_LeftStick_Right) MovePiece(Step, 0.f);
	else if (K == EKeys::PageUp || K == EKeys::Add || K == EKeys::Gamepad_RightTrigger) SizePiece(1);
	else if (K == EKeys::PageDown || K == EKeys::Subtract || K == EKeys::Gamepad_LeftTrigger) SizePiece(-1);
	else if (K == EKeys::Tab || K == EKeys::Gamepad_RightShoulder) NextPiece(K == EKeys::Tab && E.IsShiftDown() ? -1 : 1);
	else if (K == EKeys::Gamepad_LeftShoulder) NextPiece(-1);
	else if (K == EKeys::R || K == EKeys::Gamepad_FaceButton_Top) { if (bFirst) SetPiece(ArcAth::FSet()); }
	else if (K == EKeys::Delete || K == EKeys::Gamepad_FaceButton_Left) { if (bFirst) ResetLayout(); }
	else if (K == EKeys::Enter || K == EKeys::Escape || K == EKeys::Gamepad_FaceButton_Bottom || K == EKeys::Gamepad_FaceButton_Right || K == EKeys::Gamepad_Special_Right) { if (bFirst) Back(); }
	else return false;
	return true;
}

// ------------------------------------------------------------------------------------------------
// Entrées
// ------------------------------------------------------------------------------------------------

bool UArcMenu::HasFocus() const
{
	const UGameViewportClient* VC = GetGameInstance() ? GetGameInstance()->GetGameViewportClient() : nullptr;
	return VC && VC->Viewport && VC->Viewport->HasFocus();
}

bool UArcMenu::HandleClick()
{
	if (!bOpen || Page == EArcMenuPage::Couch || !HasFocus()) return false;
	if (Page == EArcMenuPage::Interface && !Items.IsValidIndex(Hovered))
	{
		if (HoveredPiece == INDEX_NONE) return false;
		// attrapé : il suit la souris jusqu'à ce qu'on relâche
		Piece = HoveredPiece;
		DragFrom = ArcAth::Settle(Piece, ArcAth::Layout().Of[Piece], LayoutScreen);
		DragMouse = LayoutMouse;
		bDragging = true;
		return true;
	}
	if (Page == EArcMenuPage::Bosses && HoveredTab != INDEX_NONE)
	{
		ShowBoss(HoveredTab);
		return true;
	}
	if (!Items.IsValidIndex(Hovered)) return false;
	if (IsFresh()) return true;
	Select(Hovered);
	if (!IsTyping()) Activate(Page == EArcMenuPage::Bosses ? HoverSide : 0);
	return true;
}

bool UArcMenu::HandleKey(const FKeyEvent& E)
{
	if (!bOpen || Page == EArcMenuPage::Couch || !HasFocus()) return false;
	const FKey K = E.GetKey();
	if (K.IsGamepadKey()) ArcPad::Seen(E.GetInputDeviceId()); // le menu garde ces touches pour lui, UArcCouch ne les voit pas
	if (Page == EArcMenuPage::Interface) return HandleLayoutKey(E);
	if (Page == EArcMenuPage::Bosses && HandleBossKey(E)) return true; // sinon : valider et revenir, comme partout
	const bool bUp = K == EKeys::Up || K == EKeys::Gamepad_DPad_Up || K == EKeys::Gamepad_LeftStick_Up;
	const bool bDown = K == EKeys::Down || K == EKeys::Tab || K == EKeys::Gamepad_DPad_Down || K == EKeys::Gamepad_LeftStick_Down;
	const bool bLeft = K == EKeys::Left || K == EKeys::Gamepad_DPad_Left || K == EKeys::Gamepad_LeftStick_Left;
	const bool bRight = K == EKeys::Right || K == EKeys::Gamepad_DPad_Right || K == EKeys::Gamepad_LeftStick_Right;
	const bool bAccept = K == EKeys::Enter || (K == EKeys::SpaceBar && !IsTyping()) || K == EKeys::Gamepad_FaceButton_Bottom || K == EKeys::Gamepad_Special_Right;
	const bool bBack = K == EKeys::Escape || K == EKeys::Gamepad_FaceButton_Right;

	if (Page == EArcMenuPage::Pause && K == EKeys::Gamepad_Special_Right)
	{
		if (!E.IsRepeat()) Close(); // Start ouvre et referme
		return true;
	}
	if (Page == EArcMenuPage::Debug)
	{
		if (K == EKeys::F2)
		{
			if (!E.IsRepeat()) Close();
			return true;
		}
		if (bUp || bDown || bLeft || bRight)
		{
			// haut et bas dans la colonne, gauche et droite d'une colonne à l'autre
			const int32 Cols = FMath::Max(1, Items.Num() / DebugRows);
			int32 Row = Selected % DebugRows, Col = Selected / DebugRows;
			do
			{
				Row = (Row + (bDown ? 1 : bUp ? DebugRows - 1 : 0)) % DebugRows;
				Col = (Col + (bRight ? 1 : bLeft ? Cols - 1 : 0)) % Cols;
			}
			while (Items[Col * DebugRows + Row].Action == EArcMenuAction::Title); // on saute les vides
			Select(Col * DebugRows + Row);
			return true;
		}
	}
	if (bUp || bDown)
	{
		if (Items.Num() > 0) Select((Selected + (bDown ? 1 : Items.Num() - 1)) % Items.Num());
		return true;
	}
	if (bLeft || bRight)
	{
		// seules les lignes qui affichent un réglage se changent à gauche et à droite
		const bool bSetting = Items.IsValidIndex(Selected) && !Items[Selected].Value.IsEmpty();
		if (bSetting) Activate(bLeft ? -1 : 1);
		// Options et Quitter sont côte à côte
		else if (Page == EArcMenuPage::Root && Items[Selected].bSmall) Select(Items.Num() - (bLeft ? 2 : 1));
		return true;
	}
	if (bAccept)
	{
		if (!E.IsRepeat() && !IsFresh()) Activate(0);
		return true;
	}
	if (bBack)
	{
		if (Page == EArcMenuPage::Root) return false; // dans l'éditeur, Échap arrête la partie
		if (!E.IsRepeat()) Back();
		return true;
	}
	if (IsTyping() && !K.IsGamepadKey())
	{
		Type(E);
		return true;
	}
	return false; // la console et les raccourcis d'Unreal restent accessibles
}

void UArcMenu::Type(const FKeyEvent& E)
{
	const FKey K = E.GetKey();
	if (K == EKeys::BackSpace)
	{
		Address.LeftChopInline(1);
		return;
	}
	if (E.IsControlDown())
	{
		if (K != EKeys::V) return;
		FString Clip;
		FPlatformApplicationMisc::ClipboardPaste(Clip);
		Clip.TrimStartAndEndInline();
		if (!Clip.Contains(TEXT(" ")) && !Clip.Contains(TEXT("\n"))) Address = Clip.Left(MaxAddress);
		return;
	}
	TCHAR C = TCHAR(E.GetCharacter());
	static const FKey Pad[] = { EKeys::NumPadZero, EKeys::NumPadOne, EKeys::NumPadTwo, EKeys::NumPadThree, EKeys::NumPadFour,
		EKeys::NumPadFive, EKeys::NumPadSix, EKeys::NumPadSeven, EKeys::NumPadEight, EKeys::NumPadNine };
	for (int32 i = 0; i < 10; ++i) if (K == Pad[i]) C = TCHAR('0' + i);
	// rangée du haut d'un clavier AZERTY : le chiffre, avec ou sans Maj
	static const FString Azerty = TEXT("à&é\"'(-è_ç");
	int32 At = INDEX_NONE;
	if (C != 0 && C != '-' && Azerty.FindChar(C, At)) C = TCHAR('0' + At);
	if (K == EKeys::Decimal || C == ',' || (C == ';' && !E.IsShiftDown())) C = '.';
	else if (C == ';') C = ':'; // port, sur un clavier QWERTY
	const bool bOk = (C >= '0' && C <= '9') || (C >= 'a' && C <= 'z') || (C >= 'A' && C <= 'Z') || C == '.' || C == ':' || C == '-';
	if (bOk && Address.Len() < MaxAddress) Address.AppendChar(FChar::ToLower(C));
}
