#include "ArcDeck.h"
#include "Arcanes.h"
#include "Engine/Engine.h"
#include "GameFramework/GameUserSettings.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

bool UArcDeck::IsDeck()
{
	// Steam pose cette variable sur la console, et Proton la transmet au jeu Windows
	return FPlatformMisc::GetEnvironmentVariable(TEXT("SteamDeck")) == TEXT("1") || FParse::Param(FCommandLine::Get(), TEXT("Deck"));
}

void UArcDeck::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	if (GIsEditor || !IsDeck()) return;

	// Unreal a déjà lu les réglages du joueur : on les remplace à chaque lancement
	UGameUserSettings* S = GEngine ? GEngine->GetGameUserSettings() : nullptr;
	if (!S) return;
	S->SetResolutionScaleValueEx(80.f);
	S->SetViewDistanceQuality(2);
	S->SetAntiAliasingQuality(1);
	S->SetShadowQuality(1); // 0 supprimerait toutes les ombres
	S->SetGlobalIlluminationQuality(0);
	S->SetReflectionQuality(0);
	S->SetPostProcessingQuality(1);
	S->SetTextureQuality(2);
	S->SetVisualEffectQuality(1);
	S->SetFoliageQuality(0);
	S->SetShadingQuality(1);
	S->ApplyNonResolutionSettings();

	// Fixés par DefaultEngine.ini, qui passe avant les niveaux de qualité : il faut les changer un par un
	const TCHAR* Off[] = {
		TEXT("r.DynamicGlobalIlluminationMethod"), TEXT("r.ReflectionMethod"),
		TEXT("r.Shadow.Virtual.Enable"), TEXT("r.VolumetricFog")
	};
	for (const TCHAR* Name : Off)
	{
		if (IConsoleVariable* V = IConsoleManager::Get().FindConsoleVariable(Name)) V->Set(0, ECVF_SetByCode);
	}
	UE_LOG(LogArcanes, Display, TEXT("Steam Deck : qualité graphique adaptée"));
}
