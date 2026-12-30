#include "ArcSave.h"
#include "ArcAbilities.h"
#include "ArcArena.h"
#include "ArcMapCore.h"
#include "ArcMenu.h"
#include "ArcEntremonde.h"
#include "ArcOuest.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/Crc.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

bool UArcSave::bInTests = false;

FString UArcSave::File()
{
#if WITH_EDITOR
	const FString Folder = FPaths::ProjectSavedDir() / TEXT("Partie");
#else
	// hors du dossier du jeu : installer une nouvelle version à côté de l'ancienne garde la partie
	const FString Folder = FString(FPlatformProcess::UserSettingsDir()) / TEXT("WhyAmIHere");
#endif
	return Folder / (UArcMenu::IsTestRun() ? TEXT("essai.sav") : TEXT("partie.sav"));
}

namespace
{
	// Le fichier : 4 octets de contrôle, puis la sauvegarde d'Unreal. Un fichier coupé (console éteinte) est reconnu avant d'être lu.
	constexpr int32 SumSize = 4;

	bool ReadFrom(const FString& Path, FArcSavedRun& Out)
	{
		TArray<uint8> Raw;
		if (!IFileManager::Get().FileExists(*Path) || !FFileHelper::LoadFileToArray(Raw, *Path) || Raw.Num() <= SumSize) return false;
		uint32 Sum = 0;
		FMemory::Memcpy(&Sum, Raw.GetData(), SumSize);
		const TArray<uint8> Body(Raw.GetData() + SumSize, Raw.Num() - SumSize);
		if (Sum != FCrc::MemCrc32(Body.GetData(), Body.Num())) return false;
		const UArcSave* S = Cast<UArcSave>(UGameplayStatics::LoadGameFromMemory(Body));
		// écrite par un jeu plus récent : on ne sait pas la lire
		if (!S || S->Version < 1 || S->Version > UArcSave::Current) return false;
		// (les conversions d'anciennes versions viendront ici)
		if (S->Saved.Floor < 1 || S->Saved.Floor >= ArcMap::TrainFloor || !ArcData::FindClass(S->Saved.ClassId)) return false;
		Out = S->Saved;
		return true;
	}
}

bool UArcSave::Read(FArcSavedRun& Out)
{
	return ReadFrom(File(), Out) || ReadFrom(Backup(), Out);
}

bool UArcSave::Write(const FArcSavedRun& Run)
{
	UArcSave* S = NewObject<UArcSave>();
	S->Version = Current;
	S->Saved = Run;
	TArray<uint8> Body;
	if (!UGameplayStatics::SaveGameToMemory(S, Body)) return false;
	const uint32 Sum = FCrc::MemCrc32(Body.GetData(), Body.Num());
	TArray<uint8> Raw;
	Raw.Append(reinterpret_cast<const uint8*>(&Sum), SumSize);
	Raw.Append(Body);

	// d'abord à côté, en entier ; ensuite seulement il prend la place de l'ancien
	IFileManager& Files = IFileManager::Get();
	const FString Path = File(), Fresh = Path + TEXT(".neuf");
	if (!FFileHelper::SaveArrayToFile(Raw, *Fresh)) return false;
	FArcSavedRun Old;
	if (ReadFrom(Path, Old)) Files.Move(*Backup(), *Path, true, true); // un fichier abîmé ne remplace pas une bonne copie de secours
	return Files.Move(*Path, *Fresh, true, true);
}

FString UArcSave::Describe(const FArcSavedRun& Run)
{
	const FArcClassDef* C = ArcData::FindClass(Run.ClassId);
	if (const int32 Quarter = UArcOuest::QuarterOf(Run.Place); Quarter != INDEX_NONE) return FString::Printf(TEXT("%s niveau %d, dans l'Ouest : %s"), C ? *C->Name : TEXT("Héros"), Run.Level, UArcOuest::QuarterName(Quarter));
	if (Run.Place == AArcEntremonde::Place()) return FString::Printf(TEXT("%s niveau %d, quelque part après la tour"), C ? *C->Name : TEXT("Héros"), Run.Level);
	return FString::Printf(TEXT("%s niveau %d, étage %d : %s"), C ? *C->Name : TEXT("Héros"), Run.Level, Run.Floor, *AArcArena::FloorName(Run.Floor));
}
