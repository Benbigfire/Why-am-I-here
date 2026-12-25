#include "ArcPad.h"
#include "ArcCouch.h"
#include "ArcPadCore.h"
#include "ArcPlayerController.h"
#include "Engine/LocalPlayer.h"
#include "GenericPlatform/GenericApplicationMessageHandler.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformTime.h"
#include "Misc/FileHelper.h"

#if PLATFORM_WINDOWS
#define Arc ArcDeWindows // Windows a une fonction Arc, qui heurte notre espace de noms
#include "Windows/AllowWindowsPlatformTypes.h"
#include <windows.h>
#undef Arc
#include "Windows/HideWindowsPlatformTypes.h"
#undef GetEnvironmentVariable // windows.h en fait une macro, qui casserait FPlatformMisc
#endif

static TAutoConsoleVariable<int32> CVarArcBoutons(
	TEXT("arc.Boutons"), 0,
	TEXT("Boutons de manette affichés. 0 : selon la manette, 1 : Xbox, 2 : PlayStation, 3 : essai, une place sur deux en PlayStation."));

namespace
{
	using ArcPadCore::EPadKind;

	struct FPadSeen
	{
		EPadKind Kind = EPadKind::Unknown;
		EPadKind Forced = EPadKind::Unknown; // choisi à la main sur l'écran « Qui joue ? »
		double At = -100.0;
	};

	constexpr double PadRefresh = 3.0; // secondes : une autre manette peut prendre la place
	TMap<int32, FPadSeen> PadsSeen;
	FInputDeviceId LastPadSeen = INPUTDEVICEID_NONE;
	FPadSeen PluggedPad; // avant le premier bouton

	ArcPadCore::FSteamInfo ReadSteam()
	{
		const FString Path = FPlatformMisc::GetEnvironmentVariable(TEXT("SteamVirtualGamepadInfo"));
		if (Path.IsEmpty()) return {};
		TArray<uint8> Bytes;
		// Steam Deck : ce peut être un chemin Linux, que Proton range sous Z:
		if (!FFileHelper::LoadFileToArray(Bytes, *Path, FILEREAD_Silent)
			&& !(Path.StartsWith(TEXT("/")) && FFileHelper::LoadFileToArray(Bytes, *(TEXT("Z:") + Path), FILEREAD_Silent))) return {};
		return ArcPadCore::ParseSteam(reinterpret_cast<const char*>(Bytes.GetData()), size_t(Bytes.Num()));
	}

	/** Ce que Windows et Steam disent de la manette à cette place (0 à 3). */
	EPadKind AskWindows(int32 Index)
	{
#if PLATFORM_WINDOWS
		// XInputGetCapabilitiesEx n'a pas de nom public, seulement le numéro 108 ; SDL s'en sert de la même façon
		struct FCapsEx
		{
			uint8 Capabilities[20]; // XINPUT_CAPABILITIES
			uint16 Vendor, Product, Version, Unknown;
			uint32 SteamSlot;
		};
		static_assert(sizeof(FCapsEx) == 32, "taille attendue par Windows");
		using FGetCapsEx = ::DWORD(WINAPI*)(::DWORD, ::DWORD, ::DWORD, FCapsEx*);
		static const FGetCapsEx GetCapsEx = []() -> FGetCapsEx
		{
			HMODULE Dll = ::LoadLibraryW(L"XInput1_4.dll");
			if (!Dll) Dll = ::LoadLibraryW(L"XInput1_3.dll");
			return Dll ? reinterpret_cast<FGetCapsEx>(reinterpret_cast<void*>(::GetProcAddress(Dll, reinterpret_cast<const char*>(UPTRINT(108))))) : nullptr;
		}();
		FCapsEx Caps = {};
		if (GetCapsEx && Index >= 0 && Index < 4 && GetCapsEx(1, ::DWORD(Index), 0, &Caps) == 0)
		{
			return ArcPadCore::FromWindows(Caps.Vendor, Caps.Product, Caps.SteamSlot, ReadSteam());
		}
#endif
		return EPadKind::Unknown;
	}

	EPadKind ForcedByMenu()
	{
		const int32 Choice = CVarArcBoutons.GetValueOnGameThread();
		return Choice == 1 ? EPadKind::Xbox : Choice == 2 ? EPadKind::PlayStation : EPadKind::Unknown;
	}
}

void ArcPad::Seen(FInputDeviceId Pad)
{
	LastPadSeen = Pad;
	FPadSeen& P = PadsSeen.FindOrAdd(Pad.GetId());
	const double Now = FPlatformTime::Seconds();
	if (Now - P.At < PadRefresh) return;
	P.At = Now;

	// un module d'Unreal pour les manettes PlayStation donnerait leur nom ; celui des Xbox donne le numéro de place
	int32 Index = Pad.GetId();
	EPadKind Kind = EPadKind::Unknown;
	if (const FInputDeviceScope* Scope = FInputDeviceScope::GetCurrent())
	{
		Kind = ArcPadCore::FromName(TCHAR_TO_UTF8(*(Scope->InputDeviceName.ToString() + TEXT(" ") + Scope->HardwareDeviceIdentifier)));
		if (Scope->HardwareDeviceHandle >= 0) Index = Scope->HardwareDeviceHandle;
	}
	if (Kind == EPadKind::Unknown) Kind = AskWindows(Index);
	if (Kind != P.Kind)
	{
		UE_LOG(LogTemp, Display, TEXT("ARCMANETTE manette %d (place %d) : %s"), Pad.GetId(), Index,
			Kind == EPadKind::PlayStation ? TEXT("PlayStation") : Kind == EPadKind::Xbox ? TEXT("Xbox") : TEXT("inconnue, boutons Xbox"));
	}
	P.Kind = Kind;
}

bool ArcPad::IsPlayStation(FInputDeviceId Pad)
{
	const FPadSeen* P = PadsSeen.Find(Pad.GetId());
	if (P && P->Forced != EPadKind::Unknown) return P->Forced == EPadKind::PlayStation;
	const EPadKind Menu = ForcedByMenu();
	if (Menu != EPadKind::Unknown) return Menu == EPadKind::PlayStation;
	return P ? P->Kind == EPadKind::PlayStation : IsLastPlayStation();
}

bool ArcPad::IsLastPlayStation()
{
	if (PadsSeen.Contains(LastPadSeen.GetId())) return IsPlayStation(LastPadSeen);
	const EPadKind Menu = ForcedByMenu();
	if (Menu != EPadKind::Unknown) return Menu == EPadKind::PlayStation;
	const double Now = FPlatformTime::Seconds();
	if (Now - PluggedPad.At > PadRefresh)
	{
		PluggedPad.At = Now;
		PluggedPad.Kind = AskWindows(0);
	}
	return PluggedPad.Kind == EPadKind::PlayStation;
}

bool ArcPad::IsPlayStation(const AArcPlayerController* PC)
{
	const UArcCouch* Couch = PC ? UArcCouch::Get(PC) : nullptr;
	if (!Couch) return false;
	if (CVarArcBoutons.GetValueOnGameThread() == 3) return Couch->Controllers().IndexOfByKey(PC) % 2 != 0;
	const FInputDeviceId Pad = Couch->PadOf(PC->GetLocalPlayer());
	return Pad.IsValid() ? IsPlayStation(Pad) : IsLastPlayStation();
}

void ArcPad::Flip(FInputDeviceId Pad)
{
	const bool bNow = IsPlayStation(Pad);
	PadsSeen.FindOrAdd(Pad.GetId()).Forced = bNow ? EPadKind::Xbox : EPadKind::PlayStation;
}

int32 ArcPad::GetChoice()
{
	const int32 Choice = CVarArcBoutons.GetValueOnGameThread();
	return Choice == 1 || Choice == 2 ? Choice : 0;
}

void ArcPad::SetChoice(int32 Choice)
{
	CVarArcBoutons->Set((Choice % 3 + 3) % 3, ECVF_SetByConsole);
	for (TPair<int32, FPadSeen>& P : PadsSeen) P.Value.Forced = EPadKind::Unknown; // le dernier choix fait compte
}

const TCHAR* ArcPad::ChoiceName(int32 Choice)
{
	return Choice == 1 ? TEXT("Xbox") : Choice == 2 ? TEXT("PlayStation") : TEXT("Automatique");
}

namespace
{
	struct FPadButton
	{
		const TCHAR* Xbox;
		const TCHAR* PlayStation;
		const TCHAR* Piece; // image du bouton PlayStation ; sans image, on écrit son nom
	};
	const FPadButton PadButtons[] =
	{
		{ TEXT("A"), TEXT("Croix"), TEXT("touche_ps_croix") },
		{ TEXT("B"), TEXT("Rond"), TEXT("touche_ps_rond") },
		{ TEXT("X"), TEXT("Carré"), TEXT("touche_ps_carre") },
		{ TEXT("Y"), TEXT("Triangle"), TEXT("touche_ps_triangle") },
		{ TEXT("LB"), TEXT("L1"), nullptr },
		{ TEXT("RB"), TEXT("R1"), nullptr },
		{ TEXT("LT"), TEXT("L2"), nullptr },
		{ TEXT("RT"), TEXT("R2"), nullptr },
		{ TEXT("Start"), TEXT("Options"), nullptr },
		{ TEXT("Vue"), TEXT("Create"), nullptr }
	};
	constexpr TCHAR FirstSymbol = TCHAR(0xE000); // zone privée : ces caractères ne servent qu'à désigner un dessin
}

FString ArcPad::Word(bool bPlayStation, const TCHAR* Xbox)
{
	if (bPlayStation)
	{
		for (const FPadButton& B : PadButtons) if (FCString::Strcmp(B.Xbox, Xbox) == 0) return B.PlayStation;
	}
	return Xbox;
}

FString ArcPad::Key(bool bPlayStation, const TCHAR* Xbox)
{
	if (bPlayStation)
	{
		for (int32 i = 0; i < int32(UE_ARRAY_COUNT(PadButtons)); ++i)
		{
			if (PadButtons[i].Piece && FCString::Strcmp(PadButtons[i].Xbox, Xbox) == 0) return FString::Chr(TCHAR(FirstSymbol + i));
		}
	}
	return Word(bPlayStation, Xbox);
}

FString ArcPad::Key(const AArcPlayerController* PC, const TCHAR* Xbox)
{
	return Key(IsPlayStation(PC), Xbox);
}

bool ArcPad::Symbol(const FString& Label, const TCHAR*& OutPiece, const TCHAR*& OutName)
{
	const int32 At = Label.Len() == 1 ? int32(Label[0]) - int32(FirstSymbol) : INDEX_NONE;
	if (At < 0 || At >= int32(UE_ARRAY_COUNT(PadButtons)) || !PadButtons[At].Piece) return false;
	OutPiece = PadButtons[At].Piece;
	OutName = PadButtons[At].PlayStation;
	return true;
}
