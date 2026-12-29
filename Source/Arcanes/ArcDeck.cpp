#include "ArcDeck.h"
#include "Arcanes.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/GameUserSettings.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace
{
	bool GFast = false;
}

bool UArcDeck::IsFast() { return GFast; }
void UArcDeck::SetFast(bool bFast) { GFast = bFast; }

void UArcDeck::Simplify(UStaticMeshComponent* C)
{
	if (!GFast || !C || !C->GetStaticMesh()) return;
	if (C->GetStaticMesh()->GetNumLODs() > 1) C->SetForcedLodModel(2); // 1 : le modèle d'origine ; 2 : le premier allégé
}

bool UArcDeck::IsDeck()
{
	// Steam pose cette variable sur la console, et Proton la transmet au jeu Windows
	return FPlatformMisc::GetEnvironmentVariable(TEXT("SteamDeck")) == TEXT("1") || FParse::Param(FCommandLine::Get(), TEXT("Deck"));
}

void UArcDeck::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	GFast = !GIsEditor && IsDeck();
	if (!GFast) return;

	// Unreal a déjà lu les réglages du joueur : on les remplace à chaque lancement
	UGameUserSettings* S = GEngine ? GEngine->GetGameUserSettings() : nullptr;
	if (!S) return;
	S->SetResolutionScaleValueEx(60.f); // si la résolution dynamique, plus bas, n'est pas prise en charge
	S->SetViewDistanceQuality(2);
	S->SetAntiAliasingQuality(1);
	S->SetShadowQuality(1); // 0 supprimerait toutes les ombres
	S->SetGlobalIlluminationQuality(0);
	S->SetReflectionQuality(0);
	S->SetPostProcessingQuality(1);
	S->SetTextureQuality(2);
	S->SetVisualEffectQuality(0);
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
		{ TEXT("r.Shadow.CSM.MaxCascades"), 1.f }, // ombres de la lune : une seule passe sur les personnages
		{ TEXT("r.Shadow.MaxCSMResolution"), 1024.f },
		{ TEXT("r.AmbientOcclusionLevels"), 0.f },
		{ TEXT("r.BloomQuality"), 2.f },
		// L'image perd en finesse pendant les gros combats, puis la retrouve. L'ATH reste toujours net.
		{ TEXT("r.DynamicRes.MinScreenPercentage"), 50.f },
		{ TEXT("r.DynamicRes.MaxScreenPercentage"), 70.f },
		{ TEXT("r.DynamicRes.FrameTimeBudget"), 10.8f }, // en ms : vise les 90 images par seconde de l'écran OLED (11,1 ms)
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
