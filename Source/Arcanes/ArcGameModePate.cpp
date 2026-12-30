// La pâte de la grande carte : les restes à briser et les tas à construire (ArcPateCore.h), qui n'existent que près du héros.
// Même règle que les caisses d'ArcGameModeOuest.cpp : ce qui est brisé ou construit est noté dans WestKept et ne revient plus.
#include "ArcGameMode.h"
#include "ArcArena.h"
#include "ArcCasse.h"
#include "ArcMapCore.h"
#include "ArcOuest.h"
#include "ArcOuestCore.h"
#include "ArcPate.h"

void AArcGameMode::NotePate()
{
	for (auto It = WestClay.CreateIterator(); It; ++It)
	{
		const AArcCasse* C = It.Value().Get(); // brisé, il reste deux secondes : on le voit toujours passer
		if (C && !C->IsBroken()) continue;
		if (C)
		{
			const ArcPate::FResteSpot& S = ArcPate::Restes[It.Key()];
			WestMemory(UArcOuest::QuarterOf(FName(ANSI_TO_TCHAR(S.Quarter)))).Clay.AddUnique(S.Id);
			bWestDirty = true;
		}
		It.RemoveCurrent();
	}
}

void AArcGameMode::StreamPate(const FVector& At, int32& Left)
{
	NotePate();
	for (int32 i = 0; i < int32(UE_ARRAY_COUNT(ArcPate::Restes)); ++i)
	{
		const ArcPate::FResteSpot& S = ArcPate::Restes[i];
		const float D = float(FVector::Dist2D(FVector(S.X, S.Y, 0.f), At));
		const TWeakObjectPtr<AArcCasse>* Have = WestClay.Find(i);
		if (Have)
		{
			if (D <= ArcOuest::DropAt) continue;
			if (Have->IsValid()) (*Have)->Destroy();
			WestClay.Remove(i);
			continue;
		}
		if (D > ArcOuest::LoadAt || Left <= 0) continue;
		const int32 Quarter = UArcOuest::QuarterOf(FName(ANSI_TO_TCHAR(S.Quarter)));
		if (Quarter == INDEX_NONE || WestMemory(Quarter).Clay.Contains(S.Id)) continue;
		TArray<int32> Balls;
		for (int32 b = 0; b < S.Num; ++b) Balls.Add(S.Balls[b]);
		const FVector Spot(S.X, S.Y, 0.f);
		WestClay.Add(i, AArcCasse::SpawnClay(GetWorld(), FVector(S.X, S.Y, AArcArena::FloorHeight(Spot)), Balls, S.bBig));
		--Left;
	}
}

void AArcGameMode::ClearPate()
{
	NotePate();
	for (const TPair<int32, TWeakObjectPtr<AArcCasse>>& C : WestClay) if (C.Value.IsValid()) C.Value->Destroy();
	WestClay.Reset();
	AArcPate::Clear(GetWorld());
}
