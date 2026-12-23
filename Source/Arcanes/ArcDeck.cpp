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
	S->SetResolutionScaleValueEx(70.f); // si la résolution dynamique, plus bas, n'est pas prise en charge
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
	struct FSetting { const TCHAR* Name; float Value; };
	const FSetting Settings[] = {
		{ TEXT("r.DynamicGlobalIlluminationMethod"), 0.f },
		{ TEXT("r.ReflectionMethod"), 0.f },
		{ TEXT("r.Shadow.Virtual.Enable"), 0.f },
		{ TEXT("r.VolumetricFog"), 0.f },
		{ TEXT("r.AntiAliasingMethod"), 2.f }, // TAA : plus léger que TSR
		// L'image perd en finesse pendant les gros combats, puis la retrouve. L'ATH reste toujours net.
		{ TEXT("r.DynamicRes.MinScreenPercentage"), 60.f },
		{ TEXT("r.DynamicRes.MaxScreenPercentage"), 80.f },
		{ TEXT("r.DynamicRes.FrameTimeBudget"), 20.f }, // en ms : vise 50 images par seconde
		{ TEXT("r.DynamicRes.OperationMode"), 2.f }
	};
	for (const FSetting& X : Settings)
	{
		IConsoleVariable* V = IConsoleManager::Get().FindConsoleVariable(X.Name);
		if (V) V->Set(X.Value, ECVF_SetByCode);
		// relu dans le journal : un réglage refusé par Unreal se voit tout de suite
		UE_LOG(LogArcanes, Display, TEXT("Steam Deck : %s = %s"), X.Name, V ? *V->GetString() : TEXT("introuvable"));
	}
	UE_LOG(LogArcanes, Display, TEXT("Steam Deck : qualité graphique adaptée"));
}
