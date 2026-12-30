// La pâte de la grande carte : les restes à briser et les tas à construire (ArcPateCore.h), qui n'existent que près du héros.
// Même règle que les caisses d'ArcGameModeOuest.cpp : ce qui est brisé ou construit est noté dans WestKept et ne revient plus.
#include "ArcGameMode.h"
#include "ArcArena.h"
#include "ArcCasse.h"
#include "ArcMapCore.h"
#include "ArcOuest.h"
#include "ArcOuestCore.h"
#include "ArcPate.h"
#include "ArcQuetes.h"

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
			// une quête peut l'attendre : « - signal : pate_eglise_2, cimetiere »
			if (UArcQuetes* Quests = UArcQuetes::Get(this)) Quests->Signal(FName(*FString::Printf(TEXT("pate_%s_%d"), ANSI_TO_TCHAR(S.Quarter), S.Id)));
		}
		It.RemoveCurrent();
	}
}

bool AArcGameMode::IsClayGone(int32 Spot)
{
	if (Spot < 0 || Spot >= int32(UE_ARRAY_COUNT(ArcPate::Restes))) return true;
	const ArcPate::FResteSpot& S = ArcPate::Restes[Spot];
	const int32 Quarter = UArcOuest::QuarterOf(FName(ANSI_TO_TCHAR(S.Quarter)));
	return Quarter == INDEX_NONE || WestMemory(Quarter).Clay.Contains(S.Id);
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

	// ----- Les tas, et ce qu'on en a construit -----
	const ArcMap::FMap& M = AArcArena::Plan();
	for (int32 i = 0; i < int32(UE_ARRAY_COUNT(ArcPate::Works)); ++i)
	{
		const ArcPate::FWorkSpot& S = ArcPate::Works[i];
		const int32 Quarter = UArcOuest::QuarterOf(FName(ANSI_TO_TCHAR(S.Quarter)));
		int32 Index = INDEX_NONE;
		for (int32 k = 0; k < int32(M.Passages.size()); ++k) if (M.Passages[k].Kind == ArcMap::EPassage::Pont && M.Passages[k].Quarter == Quarter && M.Passages[k].Id == S.Id) Index = k;
		if (Index == INDEX_NONE) continue;
		const float D = float(FVector::Dist2D(FVector(S.X, S.Y, 0.f), At));
		if (const TWeakObjectPtr<AArcOuvrage>* Have = WestWorks.Find(i))
		{
			AArcOuvrage* O = Have->Get();
			if (O && O->IsBuilt() && !M.Passages[Index].bOpen) OpenWestPassage(Index); // il vient d'être fini : on passe, et c'est sauvegardé
			if (O && D <= ArcOuest::DropAt && O->IsBuilt() == M.Passages[Index].bOpen) continue;
			if (O) O->Destroy(); // trop loin, ou ouvert autrement (essais)
			WestWorks.Remove(i);
		}
		if (D > ArcOuest::LoadAt) continue;
		const ArcMap::FPassage& P = M.Passages[Index];
		const auto Ground = [](float X, float Y, float Up) { return ArcPate::FVec{ X, Y, AArcArena::FloorHeight(FVector(X, Y, 0.f)) + Up }; };
		ArcPate::FWork Plan;
		Plan.A = Ground(P.A.X, P.A.Y, 8.f); // un peu au-dessus des rives, qui ne sont pas plates
		Plan.B = Ground(P.B.X, P.B.Y, 8.f);
		Plan.Pile = Ground(S.X, S.Y, 0.f);
		Plan.Half = P.Half;
		Plan.Num = S.Num;
		for (int32 b = 0; b < S.Num; ++b) Plan.Balls[b] = S.Balls[b];
		WestWorks.Add(i, AArcOuvrage::Spawn(GetWorld(), Plan, P.bOpen));
	}
}

void AArcGameMode::ClearPate()
{
	NotePate();
	for (const TPair<int32, TWeakObjectPtr<AArcCasse>>& C : WestClay) if (C.Value.IsValid()) C.Value->Destroy();
	WestClay.Reset();
	for (const TPair<int32, TWeakObjectPtr<AArcOuvrage>>& O : WestWorks) if (O.Value.IsValid()) O.Value->Destroy();
	WestWorks.Reset();
	AArcPate::Clear(GetWorld());
}
