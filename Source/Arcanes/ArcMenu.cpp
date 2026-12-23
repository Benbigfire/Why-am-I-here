#include "ArcMenu.h"
#include "ArcCouch.h"
#include "ArcIntro.h"
#include "ArcPlayerController.h"
#include "ArcSound.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Framework/Application/IInputProcessor.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/GameUserSettings.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformApplicationMisc.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "UnrealClient.h"

namespace
{
	const TCHAR* MenuSection = TEXT("Arc.Menu");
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

void UArcMenu::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	if (GConfig)
	{
		GConfig->GetString(MenuSection, TEXT("Adresse"), Address, GGameUserSettingsIni);
		GConfig->GetFloat(MenuSection, TEXT("Son"), Volume, GGameUserSettingsIni);
		GConfig->GetBool(MenuSection, TEXT("SortsAutomatiques"), bAutoCast, GGameUserSettingsIni);
		int32 Stop = 0;
		if (GConfig->GetInt(MenuSection, TEXT("ImageParImage"), Stop, GGameUserSettingsIni))
		{
			if (IConsoleVariable* V = StopMotionVar()) V->Set(Stop, ECVF_SetByConsole);
		}
	}
	Volume = FMath::Clamp(Volume, 0.f, 1.f);
	ArcSound::SetMaster(Volume);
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
	// espace ajoutée devant : Unreal retire le nom du projet, le paramètre peut donc venir en premier
	const bool bTest = (FString(TEXT(" ")) + FCommandLine::Get()).Contains(TEXT(" -Arc"));
	if (!bLocal || bTest)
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
	if (!UGameplayStatics::IsGamePaused(PC)) UGameplayStatics::SetGamePaused(PC, true);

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
	bOpen = false;
	if (UArcCouch* Couch = UArcCouch::Get(PC)) Couch->SetMenuOpen(false);
	UGameplayStatics::SetGamePaused(PC, false);
	AArcIntro::Start(PC, false);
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
		Items.Add({ A::Solo, TEXT("Solo"), FString(), 1 });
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
		Items.Add({ A::AutoCast, TEXT("Sorts automatiques"), bAutoCast ? TEXT("Oui") : TEXT("Non") });
		Items.Add({ A::StopMotion, TEXT("Image par image"), Stop && Stop->GetInt() != 0 ? TEXT("Oui") : TEXT("Non") });
		Items.Add({ A::Fullscreen, TEXT("Plein écran"), IsFullscreen() ? TEXT("Oui") : TEXT("Non") });
		Items.Add({ A::Back, TEXT("Retour"), FString(), 0, true });
		break;
	}
	case EArcMenuPage::Couch:
		break; // les touches sont lues par UArcCouch
	}
	Selected = Items.Num() > 0 ? FMath::Clamp(Selected, 0, Items.Num() - 1) : 0;
}

void UArcMenu::Show(EArcMenuPage NewPage)
{
	Page = NewPage;
	Selected = 0;
	Hovered = INDEX_NONE;
	Rebuild();
	Select(0);
}

void UArcMenu::Select(int32 Index)
{
	if (!Items.IsValidIndex(Index)) return;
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
	if (Page == EArcMenuPage::Root) return;
	SaveOptions();
	Notice.Reset();
	Show(EArcMenuPage::Root);
}

void UArcMenu::Activate(int32 Direction)
{
	AArcPlayerController* PC = Controller();
	if (!PC || !Items.IsValidIndex(Selected)) return;
	switch (Items[Selected].Action)
	{
	case EArcMenuAction::Solo:
		Play();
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
	case EArcMenuAction::AutoCast:
		bAutoCast = !bAutoCast;
		if (const UArcCouch* Couch = UArcCouch::Get(PC))
		{
			for (AArcPlayerController* P : Couch->Controllers()) P->SetAutoCast(bAutoCast);
		}
		Rebuild();
		break;
	case EArcMenuAction::StopMotion:
		if (IConsoleVariable* V = StopMotionVar()) V->Set(V->GetInt() == 0 ? 1 : 0, ECVF_SetByConsole);
		Rebuild();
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
	}
}

void UArcMenu::SaveOptions() const
{
	if (!GConfig) return;
	const IConsoleVariable* Stop = StopMotionVar();
	GConfig->SetString(MenuSection, TEXT("Adresse"), *Address, GGameUserSettingsIni);
	GConfig->SetFloat(MenuSection, TEXT("Son"), Volume, GGameUserSettingsIni);
	GConfig->SetBool(MenuSection, TEXT("SortsAutomatiques"), bAutoCast, GGameUserSettingsIni);
	GConfig->SetInt(MenuSection, TEXT("ImageParImage"), Stop ? Stop->GetInt() : 0, GGameUserSettingsIni);
	GConfig->Flush(false, GGameUserSettingsIni);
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
	if (!bOpen || Page == EArcMenuPage::Couch || !HasFocus() || !Items.IsValidIndex(Hovered)) return false;
	Select(Hovered);
	if (!IsTyping()) Activate(0);
	return true;
}

bool UArcMenu::HandleKey(const FKeyEvent& E)
{
	if (!bOpen || Page == EArcMenuPage::Couch || !HasFocus()) return false;
	const FKey K = E.GetKey();
	const bool bUp = K == EKeys::Up || K == EKeys::Gamepad_DPad_Up || K == EKeys::Gamepad_LeftStick_Up;
	const bool bDown = K == EKeys::Down || K == EKeys::Tab || K == EKeys::Gamepad_DPad_Down || K == EKeys::Gamepad_LeftStick_Down;
	const bool bLeft = K == EKeys::Left || K == EKeys::Gamepad_DPad_Left || K == EKeys::Gamepad_LeftStick_Left;
	const bool bRight = K == EKeys::Right || K == EKeys::Gamepad_DPad_Right || K == EKeys::Gamepad_LeftStick_Right;
	const bool bAccept = K == EKeys::Enter || (K == EKeys::SpaceBar && !IsTyping()) || K == EKeys::Gamepad_FaceButton_Bottom || K == EKeys::Gamepad_Special_Right;
	const bool bBack = K == EKeys::Escape || K == EKeys::Gamepad_FaceButton_Right;

	if (bUp || bDown)
	{
		if (Items.Num() > 0) Select((Selected + (bDown ? 1 : Items.Num() - 1)) % Items.Num());
		return true;
	}
	if (bLeft || bRight)
	{
		if (Page == EArcMenuPage::Options && Items.IsValidIndex(Selected) && Items[Selected].Action != EArcMenuAction::Back) Activate(bLeft ? -1 : 1);
		// Options et Quitter sont côte à côte
		else if (Page == EArcMenuPage::Root && Items[Selected].bSmall) Select(bLeft ? 3 : 4);
		return true;
	}
	if (bAccept)
	{
		if (!E.IsRepeat()) Activate(0);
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
