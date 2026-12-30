#include "ArcEncre.h"
#include "Components/PostProcessComponent.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/KismetMaterialLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialParameterCollection.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

static TAutoConsoleVariable<int32> CVarArcBD(TEXT("arc.BD"), 1,
	TEXT("Style « BD avec empreintes » : 1 = trait noir, tons francs et hachures, 0 = ancienne pâte texturée."));

namespace
{
	/** Valeurs changées à la console, gardées d'un étage à l'autre. */
	TMap<FName, float> GTuned;

	FAutoConsoleCommand CmdArcBDTune(TEXT("arc.BDRegle"),
		TEXT("Règle le style BD : arc.BDRegle Nom Valeur (Expo, Pas, Contraste, Clarte, Franc, Ombre, Froid, Hachure, Lueur, Loin, Encre)."),
		FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& Args)
		{
			if (Args.Num() < 2) return;
			GTuned.Add(FName(*Args[0]), FCString::Atof(*Args[1]));
		}));

	UMaterialInstanceDynamic* DrawnInk(UPostProcessComponent* PP)
	{
		for (const FWeightedBlendable& B : PP->Settings.WeightedBlendables.Array)
		{
			if (UMaterialInstanceDynamic* M = Cast<UMaterialInstanceDynamic>(B.Object)) return M;
		}
		return nullptr;
	}
}

bool ArcEncre::On()
{
	static const bool bRefused = FParse::Param(FCommandLine::Get(), TEXT("SansBD"));
	return !bRefused && CVarArcBD.GetValueOnGameThread() != 0;
}

void ArcEncre::Attach(UPostProcessComponent* PP)
{
	UMaterialInterface* M = PP ? LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Arc/BD/M_Encre.M_Encre"), nullptr, LOAD_NoWarn | LOAD_Quiet) : nullptr;
	if (!M) return;
	PP->Settings.AddBlendable(UMaterialInstanceDynamic::Create(M, PP), 0.f); // Update l'allume
	Update(PP);
}

void ArcEncre::Update(UPostProcessComponent* PP)
{
	UMaterialInstanceDynamic* M = PP ? DrawnInk(PP) : nullptr;
	if (!M) return;
	for (const TPair<FName, float>& T : GTuned) M->SetScalarParameterValue(T.Key, T.Value);
	const float Want = On() ? 1.f : 0.f;
	for (FWeightedBlendable& B : PP->Settings.WeightedBlendables.Array)
	{
		if (B.Object == M) B.Weight = Want;
	}
	static const TCHAR* Path = TEXT("/Game/Arc/BD/S_Style.S_Style");
	UMaterialParameterCollection* Style = FindObject<UMaterialParameterCollection>(nullptr, Path);
	if (!Style) Style = LoadObject<UMaterialParameterCollection>(nullptr, Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
	if (Style && UKismetMaterialLibrary::GetScalarParameterValue(PP, Style, TEXT("BD")) != Want)
	{
		UKismetMaterialLibrary::SetScalarParameterValue(PP, Style, TEXT("BD"), Want);
	}
}
