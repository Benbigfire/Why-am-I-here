#include "ArcDeblocage.h"
#include "ArcAbilities.h"
#include "ArcGameState.h"
#include "ArcMenu.h"
#include "ArcRules.h"
#include "ArcSave.h"
#include "HAL/FileManager.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/Crc.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace
{
	struct FLockedClass { const TCHAR* Id; const TCHAR* How; };
	const FLockedClass LockedClasses[] =
	{
		{ TEXT("pistolero"), TEXT("Fin de la zone 2") },
	};

	const FLockedClass* FindLock(FName Class)
	{
		for (const FLockedClass& L : LockedClasses) if (Class == L.Id) return &L;
		return nullptr;
	}

	FString ProgressFile() { return FPaths::GetPath(UArcSave::File()) / TEXT("progres.sav"); }

	bool ReadProgress(const FString& Path, TArray<FName>& Out)
	{
		// comme la partie : 4 octets de contrôle, puis la sauvegarde d'Unreal
		constexpr int32 SumBytes = 4;
		TArray<uint8> Raw;
		if (!IFileManager::Get().FileExists(*Path) || !FFileHelper::LoadFileToArray(Raw, *Path) || Raw.Num() <= SumBytes) return false;
		uint32 Sum = 0;
		FMemory::Memcpy(&Sum, Raw.GetData(), SumBytes);
		const TArray<uint8> Body(Raw.GetData() + SumBytes, Raw.Num() - SumBytes);
		if (Sum != FCrc::MemCrc32(Body.GetData(), Body.Num())) return false;
		const UArcProgres* S = Cast<UArcProgres>(UGameplayStatics::LoadGameFromMemory(Body));
		if (!S || S->Version < 1) return false;
		Out = S->Classes;
		return true;
	}

	bool WriteProgress(const TArray<FName>& Classes)
	{
		UArcProgres* S = NewObject<UArcProgres>();
		S->Version = UArcProgres::Current;
		S->Classes = Classes;
		TArray<uint8> Body;
		if (!UGameplayStatics::SaveGameToMemory(S, Body)) return false;
		const uint32 Sum = FCrc::MemCrc32(Body.GetData(), Body.Num());
		TArray<uint8> Raw;
		Raw.Append(reinterpret_cast<const uint8*>(&Sum), sizeof(Sum));
		Raw.Append(Body);
		// d'abord à côté, en entier : une coupure ne perd pas ce qui était gagné
		const FString Path = ProgressFile(), Fresh = Path + TEXT(".neuf");
		return FFileHelper::SaveArrayToFile(Raw, *Fresh) && IFileManager::Get().Move(*Path, *Fresh, true, true);
	}
}

namespace ArcDeblocage
{
	bool IsLockedAtFirst(FName Class) { return FindLock(Class) != nullptr; }

	const TCHAR* How(FName Class)
	{
		const FLockedClass* L = FindLock(Class);
		return L ? L->How : TEXT("");
	}

	bool IsOpen(const UWorld* W, FName Class)
	{
		if (!FindLock(Class) || UArcMenu::IsTestRun()) return true;
		const AArcGameState* G = W ? W->GetGameState<AArcGameState>() : nullptr;
		return G && G->OpenClasses.Contains(Class);
	}

	int32 NumOpen(const UWorld* W)
	{
		int32 N = 0;
		for (const FArcClassDef& C : ArcData::Classes()) if (IsOpen(W, C.Id)) ++N;
		return N;
	}

	TArray<FName> Read()
	{
		TArray<FName> Out;
		if (!UArcMenu::IsTestRun() && !ReadProgress(ProgressFile(), Out)) ReadProgress(ProgressFile() + TEXT(".neuf"), Out);
		return Out;
	}

	void Set(UWorld* W, FName Class, bool bOpen)
	{
		AArcGameState* G = W ? W->GetGameState<AArcGameState>() : nullptr;
		if (!G || !G->HasAuthority() || !FindLock(Class) || G->OpenClasses.Contains(Class) == bOpen) return;
		if (bOpen) G->OpenClasses.Add(Class);
		else G->OpenClasses.Remove(Class);
		G->ForceNetUpdate();
		if (!UArcMenu::IsTestRun() && !WriteProgress(G->OpenClasses)) UE_LOG(LogTemp, Warning, TEXT("Classes débloquées : rien n'a pu être écrit dans %s"), *ProgressFile());
	}

	void EndOfZone2(UWorld* W)
	{
		const FName Class = TEXT("pistolero");
		if (IsOpen(W, Class)) return;
		Set(W, Class, true);
		const FArcClassDef* C = ArcData::FindClass(Class);
		AArcGameState* G = W ? W->GetGameState<AArcGameState>() : nullptr;
		if (G && C) G->MulticastAnnounce(TEXT("Nouvelle classe"), C->Name + TEXT(" : choisis-le à ta prochaine partie"), C->Color);
	}
}
