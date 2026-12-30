// Essai des quêtes et du sac (-ArcEssaiAth=quetes), avec son propre texte : celui de Benjamin change quand il veut. Sauvegarde à part.
// Une quête à deux façons, un groupe battu trop tôt, des vagues, le journal, la reprise de la partie.
#include "ArcEssaiAth.h"
#include "ArcArena.h"
#include "ArcGameMode.h"
#include "ArcHero.h"
#include "ArcHUD.h"
#include "ArcMapCore.h"
#include "ArcMonster.h"
#include "ArcOuestCore.h"
#include "ArcParole.h"
#include "ArcPlayerController.h"
#include "ArcQuetes.h"
#include "ArcSave.h"
#include "ArcTable.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/FileManager.h"

namespace
{
	const TCHAR* const QuestTrial = TEXT(
		"[essai_pioche] Une pioche pour Lili\n"
		"donnée par : essai_lili\n"
		"personnage : essai_lili, vachere, grand_place, Lili\n"
		"étape : Trouver une pioche\n"
		"- ramasser : pioche, chateau_eau\n"
		"- fabriquer : pioche\n"
		"étape : Tenir bon près de l'enclos\n"
		"- vagues : enclos, 1 bandit / 1 gobelin\n"
		"récompense : 20 pièces\n"
		"> proposer\nIl me faut une pioche.\nTrouve-la ou fabrique-la.\n"
		"> rappel\nEt cette pioche ?\n"
		"> fini\nMerci !\n"
		"[essai_groupe] Les bandits de la ruelle\n"
		"donnée par : essai_lili\n"
		"après : essai_pioche\n"
		"étape : Chasser les bandits\n"
		"- groupe : ruelle, 1 bandit\n"
		"> proposer\nChasse-les.\n> fini\nBravo.\n> trop tard\nTu les as déjà eus ? Alors je n'ai rien pour toi.\n");
}

void AArcEssaiAth::Quests(AArcPlayerController* PC, AArcHero* H)
{
	UWorld* W = GetWorld();
	AArcGameMode* GM = W->GetAuthGameMode<AArcGameMode>();
	UArcParole* Talk = UArcParole::Get(W);
	UArcQuetes* Quests = UArcQuetes::Get(W);
	AArcHUD* HUD = Cast<AArcHUD>(PC->GetHUD());
	if (!GM || !Talk || !Quests || !HUD) { Check(false, TEXT("pas de quetes")); Finish(); return; }
	const auto Go = [H](const FVector& To) { FVector P = AArcArena::Safe(FVector(To.X, To.Y, 0.f), 45.f); P.Z = AArcArena::FloorHeight(P) + 150.f; H->TeleportTo(P, FRotator::ZeroRotator); H->ClientResetMove(); };
	const auto Place = [](const char* Id) { const ArcMap::FLieu* L = ArcQuete::PlaceOf(AArcArena::Plan(), Id); return L ? FVector(L->P.X, L->P.Y, AArcArena::Plan().FloorAt(L->P.X, L->P.Y)) : FVector::ZeroVector; };
	const auto Lili = [W]() -> AArcHabitant*
	{
		for (TActorIterator<AArcHabitant> It(W); It; ++It) if (It->GetId() == FName(TEXT("essai_lili"))) return *It;
		return nullptr;
	};
	const auto StageOf = [Quests](const char* Id) { const ArcQuete::FState* S = Quests->GetBoard().Find(Id); return S ? S->Stage : 0; };
	const auto Kill = [W, H](const FVector& Near, float Within = 1500.f)
	{
		int32 Num = 0;
		for (TActorIterator<AArcMonster> It(W); It; ++It) if (!It->IsDead() && FVector::Dist2D(It->GetActorLocation(), Near) < Within) { It->Kill(H); ++Num; }
		return Num;
	};

	/** Referme le tapis. */
	const auto Shut = [W]()
	{
		UArcTable* Table = UArcTable::Get(W);
		if (!Table) return false;
		Table->Answer(Table->Edit().Do(ArcTable::EAct::Leave));
		return true;
	};

	switch (Step)
	{
	case 0:
		UArcSave::bInTests = true;
		IFileManager::Get().Delete(*UArcSave::File());
		IFileManager::Get().Delete(*UArcSave::Backup());
		Check(!HUD->ToggleBag(H), TEXT("pas de sac avant d'avoir un heros"));
		H->ChooseClass(1);
		H->bGodMode = true;
		Next(1.0);
		break;
	case 1:
		Check(HUD->ToggleBag(H) && UArcTable::IsOpen(W) && W->IsPaused(), TEXT("le tapis s'ouvre dans la tour et arrete le jeu"));
		Next(0.5);
		break;
	case 2:
		Check(Shut() && !UArcTable::IsOpen(W) && !W->IsPaused(), TEXT("il se referme et le jeu reprend"));
		GM->HandleDebug(PC, TEXT("ouest"), TEXT("0"), FVector::ZeroVector);
		Next(2.0);
		break;
	case 3:
		Quests->SetTextForTests(QuestTrial);
		for (const std::string& N : Quests->GetBook().Notes) UE_LOG(LogTemp, Display, TEXT("remarque : %s"), UTF8_TO_TCHAR(N.c_str()));
		Check(Quests->GetBook().Notes.empty() && Quests->GetBook().Quests.size() == 2, TEXT("le texte d'essai est lu sans remarque"));
		Go(Place("grand_place") + FVector(-200.f, 0.f, 0.f));
		Next(1.5);
		break;
	case 4:
	{
		const AArcHabitant* Who = Lili();
		Check(Who != nullptr, TEXT("le personnage de la quete est pose"));
		if (!Who) { Finish(); return; }
		Check(Quests->MarkOf(Who->GetId()) == UArcQuetes::EMark::Offers, TEXT("elle a une quete a donner"));
		Photo(TEXT("1_point_exclamation"));
		Go(Who->GetActorLocation() + FVector(-150.f, 0.f, 0.f));
		Next(1.0);
		break;
	}
	case 5:
		Check(Talk->Press(*H) && Talk->IsTalking() && StageOf("essai_pioche") == 0, TEXT("elle en parle ; pas encore recue"));
		Next(0.6);
		break;
	case 6:
		Talk->Press(*H);
		Check(StageOf("essai_pioche") == 1, TEXT("a la derniere bulle, la quete est recue"));
		Next(0.6);
		break;
	case 7:
	{
		FVector Aim;
		Check(Quests->GetFollowed() && Quests->GetAim(Aim) && FVector::Dist2D(Aim, Place("chateau_eau")) < 10.f, TEXT("la fleche mene au chateau d'eau"));
		Talk->Press(*H);
		Talk->Stop();
		Go(Place("grand_place") + FVector(-1500.f, 0.f, 0.f));
		Next(4.0); // le bandeau est passe
		break;
	}
	case 8:
		Photo(TEXT("2_fleche"));
		Next(0.5);
		break;
	case 9:
		HUD->ToggleBag(H);
		HUD->OpenBook(H);
		Next(0.8);
		break;
	case 10:
		Check(HUD->IsBagOpen(), TEXT("le carnet est ouvert, par-dessus le tapis"));
		Photo(TEXT("3_journal"));
		Next(0.5);
		break;
	case 11:
		HUD->UseBag();
		Check(!Quests->GetFollowed(), TEXT("A : ne plus suivre"));
		HUD->UseBag();
		Check(Quests->GetFollowed() != nullptr, TEXT("A : suivre de nouveau"));
		HUD->MoveBag(1, 0);
		Next(0.4);
		break;
	case 12: Photo(TEXT("4_paroles")); Next(0.5); break;
	case 13: HUD->MoveBag(1, 0); Next(1.0); break;
	case 14: Photo(TEXT("4b_carte_carnet")); Next(0.5); break;
	case 15: HUD->CloseBag(); Next(0.4); break;
	case 16: Photo(TEXT("5_tapis")); Next(0.5); break;
	case 17:
		Check(!HUD->IsBagOpen() && Shut() && !W->IsPaused(), TEXT("ferme, le jeu reprend"));
		Go(Place("chateau_eau") + FVector(-500.f, 0.f, 0.f));
		Next(1.5);
		break;
	case 18: HUD->ToggleMap(H); Next(1.0); break;
	case 19:
		Check(HUD->bBigMap && W->IsPaused(), TEXT("la carte s'ouvre, le jeu attend"));
		Photo(TEXT("5b_carte"));
		Next(0.5);
		break;
	case 20:
		Check(HUD->CloseMap(H) && !W->IsPaused(), TEXT("la carte se ferme, le jeu reprend"));
		Check(GM->SeenInWest().Has(float(H->GetActorLocation().X), float(H->GetActorLocation().Y)), TEXT("l'endroit ou il est se colorie"));
		Next(0.5);
		break;
	case 21:
	{
		int32 Num = 0;
		FVector At = FVector::ZeroVector;
		for (TActorIterator<AArcQueteObjet> It(W); It; ++It) if (FVector::Dist2D(It->GetActorLocation(), Place("chateau_eau")) < 900.0) { ++Num; At = It->GetActorLocation(); } // plus loin : les morceaux du sage
		Check(Num == 1, TEXT("la pioche est la"));
		Photo(TEXT("6_objet"));
		Go(At);
		Next(1.0);
		break;
	}
	case 22:
	{
		int32 Num = 0;
		for (TActorIterator<AArcQueteObjet> It(W); It; ++It) if (FVector::Dist2D(It->GetActorLocation(), Place("chateau_eau")) < 900.0) ++Num;
		Check(StageOf("essai_pioche") == 2 && Num == 0, TEXT("ramassee, l'etape suivante commence"));
		Go(Place("enclos"));
		Next(2.5);
		break;
	}
	case 23:
		Check(Kill(Place("enclos")) == 1, TEXT("premiere vague : un bandit"));
		Next(4.0);
		break;
	case 24:
		Check(StageOf("essai_pioche") == 2 && Kill(Place("enclos")) == 1, TEXT("deuxieme vague : un gobelin"));
		Next(4.0);
		break;
	case 25:
		Check(StageOf("essai_pioche") == 3, TEXT("les vagues finies, il reste a la revoir"));
		Go(Place("ruelle") + FVector(-400.f, 0.f, 0.f));
		Next(2.5);
		break;
	case 26:
		Check(Kill(Place("ruelle"), 400.f) == 1, TEXT("le groupe etait la avant sa quete")); // un camp est juste a cote
		Next(4.0);
		break;
	case 27:
		if (!Lili()) { Go(Place("grand_place")); Next(2.5); --Step; break; } // trop loin, elle n'existe pas encore
		if (const AArcHabitant* Who = Lili()) Go(Who->GetActorLocation() + FVector(-150.f, 0.f, 0.f));
		Next(3.0); // le calme revient
		break;
	case 28:
		Check(Talk->Press(*H) && Talk->IsTalking(), TEXT("elle dit merci"));
		Check(StageOf("essai_pioche") == ArcQuete::Done, TEXT("la quete est finie"));
		Next(1.0);
		break;
	case 29:
		Talk->Press(*H);
		Next(1.2);
		break;
	case 30:
		Check(Talk->Press(*H) && Talk->GetLine().StartsWith(TEXT("Tu les as")), TEXT("trop tard : elle n'a rien a donner"));
		Check(StageOf("essai_groupe") == 0, TEXT("et la quete n'est pas recue"));
		Next(1.0);
		break;
	case 31:
		Check(UArcSave::Read(Kept) && Kept.Quests.Num() == 2, TEXT("tout est dans la sauvegarde"));
		Check(GM->ResumeRun(), TEXT("reprise de la partie"));
		Next(2.0);
		break;
	case 32:
	{
		const ArcQuete::FState* S = Quests->GetBoard().Find("essai_groupe");
		Check(StageOf("essai_pioche") == ArcQuete::Done && S && S->bTold && S->Dead.size() == 1, TEXT("la partie reprise s'en souvient"));
		IFileManager::Get().Delete(*UArcSave::File());
		IFileManager::Get().Delete(*UArcSave::Backup());
		Finish();
		break;
	}
	default: break;
	}
}
