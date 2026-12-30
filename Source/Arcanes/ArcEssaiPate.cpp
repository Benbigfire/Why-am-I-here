// Essai de la pâte (-ArcEssaiAth=pate) : briser des restes, remplir le sac, le trouver plein, construire avec un tas, reprendre la partie.
// Son fichier de sauvegarde est à part : la partie du joueur n'est jamais touchée.
#include "ArcEssaiAth.h"
#include "ArcArena.h"
#include "ArcCasse.h"
#include "ArcGameMode.h"
#include "ArcHero.h"
#include "ArcMapCore.h"
#include "ArcOuest.h"
#include "ArcPate.h"
#include "ArcPlayerController.h"
#include "ArcSac.h"
#include "ArcSave.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMemory.h"

void AArcEssaiAth::Clay(AArcPlayerController* PC, AArcHero* H)
{
	UWorld* W = GetWorld();
	AArcGameMode* GM = W->GetAuthGameMode<AArcGameMode>();
	UArcSac* Sac = UArcSac::Of(H);
	if (!GM || !Sac) { Check(false, TEXT("pas de sac")); Finish(); return; }
	const auto Go = [H](float X, float Y) { H->TeleportTo(FVector(X, Y, AArcArena::FloorHeight(FVector(X, Y, 0.f)) + 150.f), FRotator::ZeroRotator); H->ClientResetMove(); };
	const auto Lumps = [W]()
	{
		int32 Num = 0;
		for (TActorIterator<AArcCasse> It(W); It; ++It) if (It->IsClay() && !It->IsBroken() && !It->IsActorBeingDestroyed()) ++Num;
		return Num;
	};
	const auto Work = [W]() { AArcOuvrage* O = nullptr; for (TActorIterator<AArcOuvrage> It(W); It; ++It) if (!It->IsActorBeingDestroyed()) O = *It; return O; };
	const ArcPate::FResteSpot& First = ArcPate::Restes[0];
	const ArcPate::FWorkSpot& Spot = ArcPate::Works[0];
	const ArcMap::FPassage* Bridge = nullptr;
	for (const ArcMap::FPassage& P : AArcArena::Plan().Passages) if (P.Kind == ArcMap::EPassage::Pont && P.Id == Spot.Id && P.Quarter == UArcOuest::QuarterOf(FName(ANSI_TO_TCHAR(Spot.Quarter)))) Bridge = &P;
	const auto Mem = []() { return double(FPlatformMemory::GetStats().UsedPhysical) / 1048576.0; };

	switch (Step)
	{
	case 0:
		UArcSave::bInTests = true;
		IFileManager::Get().Delete(*UArcSave::File());
		IFileManager::Get().Delete(*UArcSave::Backup());
		H->ChooseClass(1);
		H->bGodMode = true;
		Check(Sac->Total() == 0 && Sac->GetMax() == ArcPate::BagStart, TEXT("sac vide au depart"));
		Next(1.0);
		break;
	case 1:
		GM->HandleDebug(PC, TEXT("ouest"), TEXT("0"), FVector::ZeroVector);
		Next(2.5);
		break;
	case 2:
		Check(Lumps() > 0, TEXT("les restes de pate de la grand-place sont la"));
		Go(First.X - 210.f, First.Y);
		Next(1.0);
		break;
	case 3:
		Photo(TEXT("1_restes"));
		Next(0.5);
		break;
	case 4:
		Check(AArcCasse::Smash(W, H->GetActorLocation(), 260.f) >= 1 && AArcPate::Loose(W) == First.Num, TEXT("un coup : ses boules sautent"));
		Next(0.35);
		break;
	case 5:
		Photo(TEXT("2_boules"));
		Next(2.5);
		break;
	case 6:
	{
		int32 Want[ArcPate::Colors] = {};
		for (int32 i = 0; i < First.Num; ++i) ++Want[First.Balls[i]];
		bool bSame = true;
		for (int32 c = 0; c < ArcPate::Colors; ++c) bSame &= Sac->Count(c) == Want[c];
		Check(bSame && AArcPate::Loose(W) == 0, TEXT("elles sont dans le sac, de la bonne couleur"));
		const int32 Dear[ArcPate::Colors] = { 0, 0, ArcPate::BagMost, 0 };
		const int32 Had = Sac->Total();
		Check(!Sac->Pay(Dear) && Sac->Total() == Had, TEXT("un prix trop cher ne prend rien"));
		AArcPate::Drop(W, H->GetActorLocation(), ArcPate::Bleue, ArcPate::BagStart);
		Next(3.0);
		break;
	}
	case 7:
		Check(Sac->Room() == 0 && AArcPate::Loose(W) == First.Num, TEXT("sac plein : le reste attend par terre"));
		Photo(TEXT("3_sac_plein"));
		Next(0.5);
		break;
	case 8:
		Sac->Take(ArcPate::Bleue, 6);
		Next(2.0);
		break;
	case 9:
		Check(AArcPate::Loose(W) == 0 && Sac->Room() == 6 - First.Num, TEXT("de la place : elles y vont"));
		Go(Spot.X - 60.f, Spot.Y - 190.f); // devant le tas du ravin
		Next(4.0);
		break;
	case 10:
		Check(Work() && !Work()->IsBuilt() && AArcOuvrage::Near(*H), TEXT("le tas du ravin est la, on peut construire"));
		Check(Bridge && !Bridge->bOpen, TEXT("sans pont, on ne passe pas"));
		UE_LOG(LogTemp, Display, TEXT("ESSAI MESURE avant : %.2f ms par image, %.0f Mo"), W->GetDeltaSeconds() * 1000.f, Mem());
		Photo(TEXT("4_tas"));
		Next(0.5);
		break;
	case 11:
		Check(AArcOuvrage::Press(*H), TEXT("le bouton construit au lieu de rouler"));
		Next(0.7);
		break;
	case 12:
		AArcOuvrage::Release(W);
		Next(1.5);
		break;
	case 13:
		Check(Work() && !Work()->IsBuilt() && Work()->GetPart() <= 0.f, TEXT("relache trop tot : le tas se refait"));
		AArcOuvrage::Press(*H);
		Next(1.5);
		break;
	case 14:
		Photo(TEXT("5_construction"));
		Next(3.0);
		break;
	case 15:
		Check(Work() && Work()->IsBuilt() && !AArcOuvrage::Near(*H) && Sac->Room() == 6 - First.Num, TEXT("c'est construit, le sac n'a pas bouge"));
		UE_LOG(LogTemp, Display, TEXT("ESSAI MESURE apres : %.2f ms par image, %.0f Mo"), W->GetDeltaSeconds() * 1000.f, Mem());
		Check(Bridge && Bridge->bOpen, TEXT("le passage est ouvert"));
		if (Bridge) Go((Bridge->A.X + Bridge->B.X) * 0.5f, (Bridge->A.Y + Bridge->B.Y) * 0.5f);
		Next(1.5);
		break;
	case 16:
		Check(FMath::Abs(H->GetFeetZ() - AArcArena::FloorHeight(H->GetActorLocation())) < 25.f && !H->IsDead(), TEXT("on tient debout dessus"));
		Photo(TEXT("6_pont"));
		Next(0.5);
		break;
	case 17:
		Crates = Sac->Total();
		GM->HandleDebug(PC, TEXT("etage"), FString(), FVector::ZeroVector); // changer d'endroit sauvegarde
		Next(2.0);
		break;
	case 18:
		Check(Lumps() == 0 && AArcPate::Loose(W) == 0, TEXT("dans la tour, plus de restes"));
		Check(UArcSave::Read(Kept) && Kept.Clay.Num() == ArcPate::Colors && Kept.Quarters.ContainsByPredicate([&First](const FArcSavedQuarter& Q) { return Q.Id == FName(ANSI_TO_TCHAR(First.Quarter)) && Q.Clay.Contains(First.Id); }), TEXT("le sac et le reste brise sont sauvegardes"));
		Sac->Clear();
		Check(GM->ResumeRun(), TEXT("reprise"));
		Next(2.0);
		break;
	case 19:
		H->bGodMode = true; // un heros neuf
		Check(Sac->Total() == Crates, TEXT("le sac est revenu"));
		GM->HandleDebug(PC, TEXT("ouest"), TEXT("0"), FVector::ZeroVector);
		Next(2.5);
		break;
	case 20:
	{
		bool bBack = false;
		for (TActorIterator<AArcCasse> It(W); It; ++It) bBack |= It->IsClay() && FVector::Dist2D(It->GetActorLocation(), FVector(First.X, First.Y, 0.f)) < 50.f;
		Check(!bBack && Lumps() > 0, TEXT("le reste brise ne revient pas, les autres sont la"));
		Go(Spot.X, Spot.Y - 200.f);
		Next(4.0);
		break;
	}
	case 21:
		Check(Work() && Work()->IsBuilt() && Bridge && Bridge->bOpen, TEXT("le pont est toujours construit"));
		Photo(TEXT("7_retour_au_pont"));
		Next(0.5);
		break;
	case 22:
		IFileManager::Get().Delete(*UArcSave::File());
		IFileManager::Get().Delete(*UArcSave::Backup());
		Finish();
		break;
	default: break;
	}
}
