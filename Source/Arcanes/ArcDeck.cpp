#include "ArcDeck.h"
#include "Arcanes.h"
#include "Engine/Engine.h"
#include "GameFramework/GameUserSettings.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Parse.h"

namespace
{
	const TCHAR* QualitySection = TEXT("Arc.Graphismes");
	const TCHAR* QualityKey = TEXT("Qualite");
	EArcQuality GQuality = EArcQuality::Beau;
}

bool UArcDeck::IsDeck()
{
	// Steam pose cette variable sur la console, et Proton la transmet au jeu Windows
	static const bool bDeck = FPlatformMisc::GetEnvironmentVariable(TEXT("SteamDeck")) == TEXT("1") || FParse::Param(FCommandLine::Get(), TEXT("Deck"));
	return bDeck;
}

EArcQuality UArcDeck::Quality()
{
	return GQuality;
}

void UArcDeck::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	GQuality = EArcQuality::Beau;
	if (GIsEditor) return;

	// « -Deck » sert aux essais : il passe avant le choix enregistré
	int32 Saved = -1;
	const bool bTest = FParse::Param(FCommandLine::Get(), TEXT("Deck"));
	const bool bChosen = !bTest && GConfig && GConfig->GetInt(QualitySection, QualityKey, Saved, GGameUserSettingsIni) && Saved >= 0 && Saved <= 2;
	if (bChosen) Apply(EArcQuality(Saved));
	else if (IsDeck()) Apply(EArcQuality::Rapide);
}

void UArcDeck::SetQuality(EArcQuality Q)
{
	if (GIsEditor) return;
	Apply(Q);
	if (!GConfig) return;
	GConfig->SetInt(QualitySection, QualityKey, int32(Q), GGameUserSettingsIni);
	GConfig->Flush(false, GGameUserSettingsIni);
}

void UArcDeck::Apply(EArcQuality Q)
{
	GQuality = Q;
	const int32 L = int32(Q);

	if (UGameUserSettings* S = GEngine ? GEngine->GetGameUserSettings() : nullptr)
	{
		// { Rapide, Équilibré, Beau }
		const float Resolution[] = { 60.f, 80.f, 100.f }; // si la résolution dynamique, plus bas, n'est pas prise en charge
		const int32 Distance[] = { 2, 2, 3 }, Edges[] = { 1, 2, 3 }, Shadows[] = { 1, 2, 3 }; // ombres à 0 : il n'y en aurait plus aucune
		const int32 Bounce[] = { 0, 1, 3 }, Post[] = { 1, 2, 3 }, Textures[] = { 2, 3, 3 }, Effects[] = { 0, 2, 3 }, Shading[] = { 1, 2, 3 };
		S->SetResolutionScaleValueEx(Resolution[L]);
		S->SetViewDistanceQuality(Distance[L]);
		S->SetAntiAliasingQuality(Edges[L]);
		S->SetShadowQuality(Shadows[L]);
		S->SetGlobalIlluminationQuality(Bounce[L]);
		S->SetReflectionQuality(Bounce[L]);
		S->SetPostProcessingQuality(Post[L]);
		S->SetTextureQuality(Textures[L]);
		S->SetVisualEffectQuality(Effects[L]);
		S->SetFoliageQuality(Bounce[L]);
		S->SetShadingQuality(Shading[L]);
		S->ApplyNonResolutionSettings();
	}

	// Fixés par DefaultEngine.ini ou plus précis que les niveaux d'Unreal : il faut les changer un par un
	struct FSetting { const TCHAR* Name; float Value[3]; };
	const FSetting Settings[] = {
		{ TEXT("r.DynamicGlobalIlluminationMethod"), { 0.f, 0.f, 1.f } },
		{ TEXT("r.ReflectionMethod"), { 0.f, 0.f, 1.f } },
		{ TEXT("r.Shadow.Virtual.Enable"), { 0.f, 0.f, 1.f } },
		{ TEXT("r.VolumetricFog"), { 0.f, 0.f, 1.f } },
		{ TEXT("r.AntiAliasingMethod"), { 2.f, 2.f, 4.f } }, // TAA : plus léger que TSR
		{ TEXT("r.Shadow.CSM.MaxCascades"), { 1.f, 2.f, 10.f } }, // ombres de la lune : une seule passe sur les personnages
		{ TEXT("r.Shadow.MaxCSMResolution"), { 1024.f, 2048.f, 2048.f } },
		{ TEXT("r.AmbientOcclusionLevels"), { 0.f, -1.f, -1.f } },
		{ TEXT("r.BloomQuality"), { 2.f, 4.f, 5.f } },
		// L'image perd en finesse pendant les gros combats, puis la retrouve. L'ATH reste toujours net.
		{ TEXT("r.DynamicRes.MinScreenPercentage"), { 50.f, 60.f, 50.f } },
		{ TEXT("r.DynamicRes.MaxScreenPercentage"), { 70.f, 100.f, 100.f } },
		// en ms. Rapide : vise les 90 images par seconde de l'écran OLED (11,1 ms) ; Équilibré : 60 (16,6 ms)
		{ TEXT("r.DynamicRes.FrameTimeBudget"), { 10.8f, 15.5f, 33.3f } },
		{ TEXT("r.DynamicRes.OperationMode"), { 2.f, 2.f, 0.f } }
	};
	for (const FSetting& X : Settings)
	{
		IConsoleVariable* V = IConsoleManager::Get().FindConsoleVariable(X.Name);
		if (V) V->Set(X.Value[L], ECVF_SetByCode);
		// relu dans le journal : un réglage refusé par Unreal se voit tout de suite
		UE_LOG(LogArcanes, Display, TEXT("Qualité : %s = %s"), X.Name, V ? *V->GetString() : TEXT("introuvable"));
	}
	UE_LOG(LogArcanes, Display, TEXT("Qualité graphique : niveau %d (0 rapide, 1 équilibré, 2 beau)%s"), L, IsDeck() ? TEXT(", Steam Deck") : TEXT(""));
}
