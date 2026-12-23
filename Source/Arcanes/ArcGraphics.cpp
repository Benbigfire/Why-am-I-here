#include "ArcGraphics.h"
#include "Arcanes.h"
#include "ArcDeck.h"
#include "Engine/Engine.h"
#include "GameFramework/GameUserSettings.h"
#include "HAL/IConsoleManager.h"
#include "Misc/ConfigCacheIni.h"

namespace
{
	const TCHAR* GraphicsSection = TEXT("Arc.Graphismes");

	void SetVar(const TCHAR* Name, float Value)
	{
		// DefaultEngine.ini et ArcDeck passent avant les niveaux de qualité : ces réglages se changent un par un
		IConsoleVariable* V = IConsoleManager::Get().FindConsoleVariable(Name);
		if (V) V->Set(Value, ECVF_SetByCode);
		else UE_LOG(LogArcanes, Warning, TEXT("Graphismes : %s introuvable"), Name);
	}
}

FString FArcGraphics::QualityName(int32 Level)
{
	const TCHAR* Names[] = { TEXT("Légère"), TEXT("Moyenne"), TEXT("Haute"), TEXT("Maximale") };
	return Names[FMath::Clamp(Level, 0, 3)];
}

FString FArcGraphics::ShadowName(int32 Level)
{
	const TCHAR* Names[] = { TEXT("Aucune"), TEXT("Simples"), TEXT("Belles"), TEXT("Maximales") };
	return Names[FMath::Clamp(Level, 0, 3)];
}

void FArcGraphics::SetQuality(int32 NewQuality)
{
	Quality = FMath::Clamp(NewQuality, 0, 3);
	Resolution = Quality < 2 ? 0 : 100;
	Shadows = FMath::Max(1, Quality);
	bRichLight = Quality >= 2;
}

void FArcGraphics::Load()
{
	// ce que le joueur voit avant d'avoir touché à quoi que ce soit
	SetQuality(UArcDeck::IsDeck() ? 0 : 3);
	if (!GConfig) return;
	GConfig->GetBool(GraphicsSection, TEXT("Compteur"), bShowFps, GGameUserSettingsIni);
	int32 Saved = 0;
	if (!GConfig->GetInt(GraphicsSection, TEXT("Qualite"), Saved, GGameUserSettingsIni)) return;
	SetQuality(Saved);
	GConfig->GetInt(GraphicsSection, TEXT("Resolution"), Resolution, GGameUserSettingsIni);
	GConfig->GetInt(GraphicsSection, TEXT("Ombres"), Shadows, GGameUserSettingsIni);
	GConfig->GetBool(GraphicsSection, TEXT("LumiereRiche"), bRichLight, GGameUserSettingsIni);
	GConfig->GetInt(GraphicsSection, TEXT("ImagesMax"), MaxFps, GGameUserSettingsIni);
	GConfig->GetBool(GraphicsSection, TEXT("SynchroVerticale"), bVSync, GGameUserSettingsIni);
	Resolution = Resolution <= 0 ? 0 : FMath::Clamp(Resolution, 50, 100);
	Shadows = FMath::Clamp(Shadows, 0, 3);
	MaxFps = FMath::Max(0, MaxFps);
	Apply();
}

void FArcGraphics::Commit() const
{
	Apply();
	if (!GConfig) return;
	GConfig->SetInt(GraphicsSection, TEXT("Qualite"), Quality, GGameUserSettingsIni);
	GConfig->SetInt(GraphicsSection, TEXT("Resolution"), Resolution, GGameUserSettingsIni);
	GConfig->SetInt(GraphicsSection, TEXT("Ombres"), Shadows, GGameUserSettingsIni);
	GConfig->SetBool(GraphicsSection, TEXT("LumiereRiche"), bRichLight, GGameUserSettingsIni);
	GConfig->SetInt(GraphicsSection, TEXT("ImagesMax"), MaxFps, GGameUserSettingsIni);
	GConfig->SetBool(GraphicsSection, TEXT("SynchroVerticale"), bVSync, GGameUserSettingsIni);
	GConfig->Flush(false, GGameUserSettingsIni);
}

void FArcGraphics::Apply() const
{
	UGameUserSettings* S = GEngine && !GIsEditor ? GEngine->GetGameUserSettings() : nullptr;
	if (!S) return;
	const int32 Q = Quality;
	S->SetViewDistanceQuality(FMath::Max(2, Q));
	S->SetAntiAliasingQuality(FMath::Max(1, Q));
	S->SetShadowQuality(Shadows);
	S->SetGlobalIlluminationQuality(bRichLight ? FMath::Max(2, Q) : 0); // sous 2, Unreal coupe Lumen
	S->SetReflectionQuality(bRichLight ? FMath::Max(2, Q) : 0);
	S->SetPostProcessingQuality(FMath::Max(1, Q));
	S->SetTextureQuality(FMath::Max(2, Q));
	S->SetVisualEffectQuality(FMath::Max(1, Q));
	S->SetFoliageQuality(Q);
	S->SetShadingQuality(FMath::Max(1, Q));
	S->SetResolutionScaleValueEx(Resolution > 0 ? float(Resolution) : UArcDeck::IsDeck() ? 65.f : 100.f);
	S->SetFrameRateLimit(float(MaxFps));
	S->SetVSyncEnabled(bVSync);
	S->ApplyNonResolutionSettings();

	SetVar(TEXT("r.DynamicGlobalIlluminationMethod"), bRichLight ? 1.f : 0.f);
	SetVar(TEXT("r.ReflectionMethod"), bRichLight ? 1.f : 0.f);
	SetVar(TEXT("r.Shadow.Virtual.Enable"), Shadows >= 2 ? 1.f : 0.f);
	SetVar(TEXT("r.Shadow.CSM.MaxCascades"), Shadows >= 2 ? 4.f : 1.f);
	SetVar(TEXT("r.Shadow.MaxCSMResolution"), Shadows >= 2 ? 2048.f : 1024.f);
	SetVar(TEXT("r.VolumetricFog"), Q >= 2 ? 1.f : 0.f);
	SetVar(TEXT("r.AntiAliasingMethod"), Q >= 1 ? 4.f : 2.f); // TSR, ou TAA plus léger
	SetVar(TEXT("r.AmbientOcclusionLevels"), Q >= 1 ? -1.f : 0.f);

	// automatique : l'image perd en finesse pendant les gros combats, puis la retrouve. L'ATH reste toujours net.
	SetVar(TEXT("r.DynamicRes.MinScreenPercentage"), 50.f);
	SetVar(TEXT("r.DynamicRes.MaxScreenPercentage"), UArcDeck::IsDeck() ? 80.f : 100.f);
	SetVar(TEXT("r.DynamicRes.FrameTimeBudget"), 930.f / (MaxFps > 0 ? MaxFps : 60)); // en ms, avec un peu de marge
	SetVar(TEXT("r.DynamicRes.OperationMode"), Resolution > 0 ? 0.f : 2.f);
	UE_LOG(LogArcanes, Display, TEXT("Graphismes : qualité %d, résolution %d, ombres %d, lumière %d, limite %d"), Q, Resolution, Shadows, bRichLight ? 1 : 0, MaxFps);
}
