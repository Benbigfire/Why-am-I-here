// Essai de la sauvegarde (-ArcEssaiAth=sauvegarde) : monter à l'étage 3, tomber, reprendre, puis lire un fichier abîmé.
// Il a son propre fichier (UArcSave::File) : la partie du joueur n'est jamais touchée.
#include "ArcEssaiAth.h"
#include "ArcAbilities.h"
#include "ArcCasse.h"
#include "ArcGameMode.h"
#include "ArcGameState.h"
#include "ArcHero.h"
#include "ArcPlayerController.h"
#include "ArcPlayerState.h"
#include "ArcRelics.h"
#include "ArcSave.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "UObject/PropertyPortFlags.h"

void AArcEssaiAth::Saves(AArcPlayerController* PC, AArcHero* H)
{
	UWorld* W = GetWorld();
	AArcGameMode* GM = W->GetAuthGameMode<AArcGameMode>();
	const AArcGameState* G = W->GetGameState<AArcGameState>();
	if (!GM || !G) return;
	const auto CountCrates = [W]()
	{
		int32 Num = 0;
		for (TActorIterator<AArcCasse> It(W); It; ++It) if (!It->IsActorBeingDestroyed()) ++Num;
		return Num;
	};
	const auto IsKept = [this, H, G]() // la partie en cours est exactement celle qui est gardée
	{
		FArcSavedRun Now;
		Now.Floor = G->Floor;
		Now.Seed = G->MapSeed;
		H->StoreTo(Now);
		if (const AArcPlayerState* S = H->GetPlayerState<AArcPlayerState>()) S->StoreTo(Now);
		return FArcSavedRun::StaticStruct()->CompareScriptStruct(&Now, &Kept, PPF_None);
	};

	switch (Step)
	{
	case 0:
		UArcSave::bInTests = true;
		IFileManager::Get().Delete(*UArcSave::File());
		IFileManager::Get().Delete(*UArcSave::Backup());
		Check(!UArcSave::Read(Kept), TEXT("rien a reprendre au depart"));
		Check(!GM->ResumeRun(), TEXT("reprendre sans sauvegarde ne fait rien"));
		H->ChooseClass(1);
		Next(1.0);
		break;
	case 1:
		Check(UArcSave::Read(Kept) && Kept.Floor == 1 && Kept.Level == 1 && IsKept(), TEXT("etage 1 sauvegarde des que le heros est choisi"));
		GM->HandleDebug(PC, TEXT("stuff"), TEXT("10"), FVector::ZeroVector);
		UArcRelicBag::PayAll(W, 333);
		GM->HandleDebug(PC, TEXT("etage"), FString(), FVector::ZeroVector);
		GM->HandleDebug(PC, TEXT("etage"), FString(), FVector::ZeroVector);
		Next(1.5);
		break;
	case 2:
		Check(UArcSave::Read(Kept) && Kept.Floor == 3 && Kept.Level == 10 && Kept.Relics.Num() == 3 && Kept.Gold >= 333, TEXT("etage 3 sauvegarde, niveau, reliques et pieces compris"));
		Check(IsKept(), TEXT("la sauvegarde est la partie en cours"));
		Check(GM->SavedFloor() == 3, TEXT("la partie sait ou elle reprendrait"));
		// tout change ensuite : rien de cela ne doit rester apres la reprise
		Crates = CountCrates();
		for (TActorIterator<AArcCasse> It(W); It; ++It) { It->Destroy(); break; }
		Check(Crates > 0 && CountCrates() == Crates - 1, TEXT("une caisse en moins"));
		GM->HandleDebug(PC, TEXT("stuff"), TEXT("20"), FVector::ZeroVector);
		GM->HandleDebug(PC, TEXT("manche"), TEXT("12"), FVector::ZeroVector);
		Next(1.0);
		break;
	case 3:
		Check(!IsKept(), TEXT("la partie a change depuis"));
		H->bGodMode = false;
		H->Kill(nullptr);
		if (!H->IsDead()) H->Kill(nullptr); // le coeur de rechange l'a releve une fois
		Next(1.0);
		break;
	case 4:
		Check(G->Phase == EArcPhase::Defeat, TEXT("defaite"));
		Check(GM->SavedFloor() == 3 && GM->ResumeRun(), TEXT("reprise apres la defaite"));
		Next(1.0);
		break;
	case 5:
		Check(IsKept(), TEXT("etage, map, heros, bourse et score sont revenus"));
		Check(!H->IsDead() && !H->NeedsClassChoice() && !H->IsChoosing() && H->GetHealth() >= H->GetMaxHealth() - 0.5f, TEXT("heros debout, en pleine vie, sans choix a refaire"));
		Check(G->Phase == EArcPhase::Intermission && G->Room == 0 && G->Round == 10, TEXT("premiere salle de l'etage, avant le combat"));
		Check(CountCrates() == Crates, TEXT("les caisses sont remises"));
		Photo(TEXT("reprise"));
		Next(1.0);
		break;
	case 6:
	{
		// console eteinte pendant l'ecriture : le fichier est coupe en deux
		TArray<uint8> Raw;
		FArcSavedRun Old;
		FFileHelper::LoadFileToArray(Raw, *UArcSave::File());
		Raw.SetNum(Raw.Num() / 2);
		FFileHelper::SaveArrayToFile(Raw, *UArcSave::File());
		Check(UArcSave::Read(Old) && Old.Floor == 1, TEXT("fichier abime : la copie de secours est lue"));
		Check(UArcSave::Write(Kept) && UArcSave::Read(Old) && Old.Floor == 3, TEXT("on peut sauvegarder par-dessus un fichier abime"));
		IFileManager::Get().Delete(*UArcSave::File());
		IFileManager::Get().Delete(*UArcSave::Backup());
		Finish();
		break;
	}
	default: break;
	}
}
