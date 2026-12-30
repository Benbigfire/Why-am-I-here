// Essai de la grande carte (-ArcEssaiAth=ouest) : y aller, briser, nettoyer, changer de quartier, reprendre, revenir à la tour.
// Il a son propre fichier de sauvegarde (UArcSave::File) : la partie du joueur n'est jamais touchée.
#include "ArcEssaiAth.h"
#include "ArcArena.h"
#include "ArcCasse.h"
#include "ArcGameMode.h"
#include "ArcGameState.h"
#include "ArcHero.h"
#include "ArcMapCore.h"
#include "ArcMonster.h"
#include "ArcOuest.h"
#include "ArcOuestCore.h"
#include "ArcPassants.h"
#include "ArcPlayerController.h"
#include "ArcSave.h"
#include "Camera/PlayerCameraManager.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"

void AArcEssaiAth::West(AArcPlayerController* PC, AArcHero* H)
{
	UWorld* W = GetWorld();
	AArcGameMode* GM = W->GetAuthGameMode<AArcGameMode>();
	const AArcGameState* G = W->GetGameState<AArcGameState>();
	if (!GM || !G) return;
	const auto In = [](const FVector& P, int32 Quarter) { return ArcOuest::Gap(AArcArena::Plan().Quarters[Quarter].Box, float(P.X), float(P.Y)) <= 0.f; };
	// seulement celles qui doivent être là : plus loin, elles n'existent pas encore
	const auto Near = [H](const FVector& P) { return FVector::Dist2D(P, H->GetActorLocation()) < ArcOuest::LoadAt; };
	const auto CountCrates = [W, In, Near](int32 Quarter)
	{
		int32 Num = 0;
		for (TActorIterator<AArcCasse> It(W); It; ++It) if (!It->IsActorBeingDestroyed() && !It->IsClay() && !It->IsBroken() && Near(It->GetActorLocation()) && In(It->GetActorLocation(), Quarter)) ++Num;
		return Num;
	};
	const auto CountFoes = [W, In](int32 Quarter)
	{
		int32 Num = 0;
		for (TActorIterator<AArcMonster> It(W); It; ++It) if (!It->IsDead() && !It->IsServant() && In(It->GetActorLocation(), Quarter)) ++Num;
		return Num;
	};
	const auto Saved = [this](int32 Quarter) { return Kept.Quarters.FindByPredicate([Quarter](const FArcSavedQuarter& Q) { return UArcOuest::QuarterOf(Q.Id) == Quarter; }); };
	const auto Planned = [Near, Saved](int32 Quarter)
	{
		const FArcSavedQuarter* Q = Saved(Quarter);
		int32 Num = 0;
		for (const ArcMap::FStash& S : AArcArena::Plan().Stashes) if (S.Quarter == Quarter && Near(FVector(S.P.X, S.P.Y, 0.f)) && (!Q || !Q->Broken.Contains(S.Id))) ++Num;
		return Num;
	};
	const auto Go = [H](float X, float Y) { H->TeleportTo(FVector(X, Y, 150.f), FRotator::ZeroRotator); H->ClientResetMove(); };
	// hauteur de la camera, et le heros est-il a l'image
	const auto High = [PC]() { return PC->PlayerCameraManager ? float(PC->PlayerCameraManager->GetCameraLocation().Z) : 0.f; };
	const auto Seen = [PC, H]()
	{
		int32 Wide = 0, Tall = 0;
		FVector2D S;
		PC->GetViewportSize(Wide, Tall);
		return PC->ProjectWorldLocationToScreen(H->GetActorLocation(), S) && S.X > 0 && S.Y > 0 && S.X < Wide && S.Y < Tall;
	};
	const UArcOuest* O = UArcOuest::Get(W);

	switch (Step)
	{
	case 0:
		UArcSave::bInTests = true;
		IFileManager::Get().Delete(*UArcSave::File());
		IFileManager::Get().Delete(*UArcSave::Backup());
		H->ChooseClass(1);
		H->bGodMode = true;
		Next(1.0);
		break;
	case 1:
		GM->HandleDebug(PC, TEXT("ouest"), TEXT("0"), FVector::ZeroVector);
		Next(2.0);
		break;
	case 2:
		Check(AArcArena::IsOuest() && O != nullptr, TEXT("on est sur la grande carte"));
		if (!O) { Finish(); return; }
		Check(In(H->GetActorLocation(), ArcOuest::Place) && FMath::Abs(H->GetFeetZ()) < 20.f, TEXT("le heros est debout sur la grand-place"));
		Check(O->IsUp(ArcOuest::Place) && !O->IsUp(ArcOuest::Desert), TEXT("la grand-place est la, le desert pas encore"));
		Check(CountCrates(ArcOuest::Place) == Planned(ArcOuest::Place) && CountFoes(ArcOuest::Place) > 0, TEXT("ses caisses et ses camps aussi"));
		Check(UArcSave::Read(Kept) && Kept.Floor == 1 && UArcOuest::QuarterOf(Kept.Place) == ArcOuest::Place, TEXT("quartier sauvegarde, etage de la tour garde"));
		Photo(TEXT("1_place"));
		for (TActorIterator<AArcCasse> It(W); It; ++It) if (!It->IsClay() && In(It->GetActorLocation(), ArcOuest::Place)) { It->Break(FVector::ForwardVector); break; }
		Check(Seen() && High() < 950.f, TEXT("camera solo proche"));
		Next(0.5);
		break;
	case 3:
	{
		// les passants : du monde dans la rue, et un coup en envoie un rouler
		const UArcPassants* P = UArcPassants::Get(W);
		const ArcPassant::FWalker* One = P ? P->Any() : nullptr;
		Check(P && P->Num() >= 3 && One, TEXT("des passants autour du heros"));
		Check(One && UArcPassants::Strike(W, FVector(One->X, One->Y, One->Z + 60.f), 20.f) >= 1, TEXT("un coup touche un passant"));
		Check(One && One->Mood == ArcPassant::EMood::Fly, TEXT("il s'envole"));
		GM->HandleDebug(PC, TEXT("camera"), TEXT("0"), FVector::ZeroVector);
		Next(3.5);
		break;
	}
	case 4:
		Check(UArcPassants::Get(W) && UArcPassants::Get(W)->Any() && UArcPassants::Get(W)->Any()->OnFeet(), TEXT("le passant s'est releve"));
		Check(Seen() && High() > 1100.f, TEXT("l'ancienne camera est toujours la"));
		Photo(TEXT("1_ancienne_camera"));
		Next(0.5);
		break;
	case 5:
		GM->HandleDebug(PC, TEXT("camera"), TEXT("1"), FVector::ZeroVector);
		Go(-2520.f, -6560.f); // assez pres pour etre entendu
		Next(4.0);
		break;
	case 6:
		Check(G->Phase == EArcPhase::Fight && Seen() && High() > 1000.f, TEXT("on se bat : la camera a recule, le heros est a l'image"));
		Photo(TEXT("1_combat"));
		Next(0.5);
		break;
	case 7:
		GM->HandleDebug(PC, TEXT("tuer"), FString(), FVector::ZeroVector);
		Next(1.5);
		break;
	case 8:
	{
		UArcSave::Read(Kept);
		const FArcSavedQuarter* Q = Saved(ArcOuest::Place);
		Check(Q && Q->Broken.Num() >= 1 && Q->Cleared.Num() == 2, TEXT("une caisse brisee et deux camps nettoyes, gardes dans la sauvegarde"));
		Go(1500.f, -ArcOuest::PassY); // au bout du passage : le desert arrive, la place est encore visible
		Next(4.0);
		break;
	}
	case 9:
		Check(O && O->IsUp(ArcOuest::Desert) && O->IsUp(ArcOuest::Place), TEXT("dans le passage, les deux quartiers sont la"));
		Photo(TEXT("2_passage"));
		Go(7500.f, -400.f);
		Next(3.0);
		break;
	case 10:
		Check(O && O->IsUp(ArcOuest::Desert) && !O->IsUp(ArcOuest::Place) && !O->IsUp(ArcOuest::Camp), TEXT("au fond du desert, les deux autres sont partis"));
		Check(CountCrates(ArcOuest::Place) == 0 && CountCrates(ArcOuest::Desert) == Planned(ArcOuest::Desert), TEXT("leurs caisses aussi"));
		Check(UArcSave::Read(Kept) && UArcOuest::QuarterOf(Kept.Place) == ArcOuest::Desert, TEXT("le desert est sauvegarde"));
		Photo(TEXT("3_desert"));
		Next(0.5); // la photo se prend a la fin de l'image : reprendre tout de suite la rendait noire
		break;
	case 11:
		Check(GM->SavedInWest() && GM->ResumeRun(), TEXT("reprise dans l'Ouest"));
		Next(2.0);
		break;
	case 12:
		H->bGodMode = true; // un heros neuf
		Check(AArcArena::IsOuest() && In(H->GetActorLocation(), ArcOuest::Desert) && !H->NeedsClassChoice() && !H->IsDead(), TEXT("on reprend a l'entree du desert, avec le meme heros"));
		Go(-5000.f, -3700.f);
		Next(4.0);
		break;
	case 13:
		Check(O && O->IsUp(ArcOuest::Place), TEXT("la grand-place est revenue"));
		Check(Saved(ArcOuest::Place) && CountCrates(ArcOuest::Place) == Planned(ArcOuest::Place) && CountFoes(ArcOuest::Place) == 0, TEXT("la caisse reste brisee, les camps restent vides"));
		Photo(TEXT("4_retour"));
		H->bGodMode = false;
		H->Kill(nullptr);
		if (!H->IsDead()) H->Kill(nullptr);
		Next(15.0);
		break;
	case 14:
		Check(!H->IsDead() && G->Phase != EArcPhase::Defeat && In(H->GetActorLocation(), ArcOuest::Place), TEXT("tombe, on se releve dans le quartier"));
		GM->HandleDebug(PC, TEXT("etage"), FString(), FVector::ZeroVector);
		Next(2.0);
		break;
	case 15:
		Check(!AArcArena::IsOuest() && G->Floor == 1 && G->Round == 0, TEXT("retour a la tour, au meme etage"));
		Check(UArcSave::Read(Kept) && Kept.Place.IsNone() && Kept.Floor == 1 && Saved(ArcOuest::Place), TEXT("la tour est sauvegardee, l'Ouest n'est pas oublie"));
		IFileManager::Get().Delete(*UArcSave::File());
		IFileManager::Get().Delete(*UArcSave::Backup());
		Finish();
		break;
	default: break;
	}
}
