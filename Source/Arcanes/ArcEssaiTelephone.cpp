// Essai du téléphone du sage (-ArcEssaiAth=telephone) : le recevoir, le sortir, défiler, aimer, le ranger, reprendre la partie.
// Il ne vérifie pas les textes eux-mêmes : Benjamin les change quand il veut. Son fichier de sauvegarde est à part.
#include "ArcEssaiAth.h"
#include "ArcArena.h"
#include "ArcGameMode.h"
#include "ArcHero.h"
#include "ArcHUD.h"
#include "ArcMapCore.h"
#include "ArcPlayerController.h"
#include "ArcQuetes.h"
#include "ArcSave.h"
#include "ArcTelephone.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"

void AArcEssaiAth::Phone(AArcPlayerController* PC, AArcHero* H)
{
	UWorld* W = GetWorld();
	AArcGameMode* GM = W->GetAuthGameMode<AArcGameMode>();
	UArcTelephone* Phone = UArcTelephone::Get(W);
	UArcQuetes* Quests = UArcQuetes::Get(W);
	AArcHUD* HUD = Cast<AArcHUD>(PC->GetHUD());
	static int32 Seen = 0;
	if (!GM || !Phone || !Quests) { Check(false, TEXT("pas de telephone")); Finish(); return; }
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
		Check(!Phone->Has() && !Phone->Open(PC), TEXT("avant le sage, pas de telephone"));
		Phone->Give();
		Check(Phone->Open(PC) && W->IsPaused(), TEXT("il s'ouvre, le jeu est en pause"));
		Next(1.5);
		break;
	case 3:
		Check(!Phone->Edit().IsEmpty() && Phone->NumPictures() > 4, TEXT("les publications et leurs images sont la"));
		Photo(TEXT("1_ouvert"));
		Next(0.5);
		break;
	case 4:
		Check(Phone->Edit().Like(Phone->Edit().Looked()), TEXT("aimer"));
		Phone->Edit().Step(1);
		Next(1.0);
		break;
	case 5:
		Check(Phone->Edit().GetAt() > 100.0, TEXT("la suivante"));
		Photo(TEXT("2_suivante"));
		Next(0.5);
		break;
	case 6:
		// deux cents crans de molette, d'un coup
		for (int32 i = 0; i < 200; ++i) Phone->Edit().Wheel(1.f);
		Next(2.5);
		break;
	case 7:
		Check(Phone->Edit().GetAt() > 30000.0 && Phone->Edit().NumShown() > 30, TEXT("ca ne finit pas"));
		Check(Phone->NumPictures() < 20, FString::Printf(TEXT("peu d'images en memoire (%d)"), Phone->NumPictures()));
		Photo(TEXT("3_plus_loin"));
		// le dernier degré du carré noir : les premières publications sont déjà rangées, le noir arrive juste après
		Phone->Edit().Haunt(ArcTel::DarkStages - 1);
		for (int32 i = 0; i < 9; ++i) Phone->Edit().Wheel(1.f);
		Next(2.5);
		break;
	case 8:
	{
		bool bDark = false;
		for (int32 i = 0; i < Phone->Edit().NumShown(); ++i) bDark |= Phone->Edit().IsDark(i);
		Check(bDark, TEXT("le carre noir est dans le fil"));
		Photo(TEXT("4_noir"));
		Next(0.5);
		break;
	}
	case 9:
		Phone->Close();
		Check(!W->IsPaused() && !UArcTelephone::IsOpen(W) && Phone->NumPictures() == 0, TEXT("range : le jeu reprend, les images sont rendues"));
		Next(2.0);
		break;
	// ----- Une publication mène à une quête : la suivre, trouver le X, creuser -----
	case 10:
		Phone->Open(PC);
		Seen = 0;
		Next(1.5);
		break;
	case 11:
		if (!Phone->Edit().IsTrailOpen(Phone->Edit().Looked()) && ++Seen < 25)
		{
			Phone->Edit().Step(1);
			Next(0.5);
			Step = 11; // encore
			break;
		}
		Check(Phone->Edit().IsTrailOpen(Phone->Edit().Looked()), FString::Printf(TEXT("une piste dans le fil, apres %d publications"), Seen));
		Next(0.6);
		break;
	case 12:
		Photo(TEXT("5_piste"));
		Next(0.5);
		break;
	case 13:
		Phone->Trail(Phone->Edit().Looked());
		Check(Quests->GetFollowed() && Quests->GetFollowed()->ByPhone() && Quests->GetCrosses().Num() == 1, TEXT("suivie : la quete commence, un X est sur la carte"));
		Phone->Close();
		Quests->Start(FName(TEXT("selfie_bob"))); // celle ou l'on creuse, si c'en etait une autre
		Next(1.5);
		break;
	case 14:
		if (HUD) HUD->ToggleMap(H);
		Next(1.0);
		break;
	case 15:
		Photo(TEXT("6_x_sur_la_carte"));
		Next(0.5);
		break;
	case 16:
	{
		if (HUD) HUD->CloseMap(H);
		const ArcMap::FLieu* L = ArcQuete::PlaceOf(AArcArena::Plan(), "eolienne");
		FVector P = L ? AArcArena::Safe(FVector(L->P.X - 130.f, L->P.Y, 0.f), 45.f) : H->GetActorLocation();
		P.Z = AArcArena::FloorHeight(P) + 150.f;
		H->TeleportTo(P, FRotator::ZeroRotator);
		H->ClientResetMove();
		Next(2.0);
		break;
	}
	case 17:
		Check(AArcQueteObjet::Near(*H) != nullptr, TEXT("le X est au sol, on peut creuser"));
		Photo(TEXT("7_x_au_sol"));
		Next(0.5);
		break;
	case 18:
		Check(H->TryVillageAct(), TEXT("le bouton creuse"));
		Next(1.5);
		break;
	case 19:
		Photo(TEXT("8_sorti_de_terre"));
		Next(1.0);
		break;
	case 20:
		if (const ArcMap::FLieu* L = ArcQuete::PlaceOf(AArcArena::Plan(), "eolienne"))
		{
			FVector P = AArcArena::Safe(FVector(L->P.X, L->P.Y, 0.f), 45.f);
			P.Z = AArcArena::FloorHeight(P) + 150.f;
			H->TeleportTo(P, FRotator::ZeroRotator);
		}
		Next(1.5);
		break;
	case 21:
		Check(Quests->GetBoard().IsDone("selfie_bob") && !Quests->CanStart(FName(TEXT("selfie_bob"))), TEXT("ramasse : la quete est finie, sa publication ne passe plus"));
		Next(0.5);
		break;
	case 22:
		Check(UArcSave::Read(Kept) && Kept.bPhone && Kept.PhoneLiked.Num() == 1, TEXT("il est dans la sauvegarde, avec ce qu'on a aime"));
		Phone->Restore(nullptr);
		Check(!Phone->Has(), TEXT("partie neuve : pas de telephone"));
		Check(GM->ResumeRun(), TEXT("reprise de la partie"));
		Next(2.0);
		break;
	case 23:
		Check(Quests->GetBoard().IsDone("selfie_bob"), TEXT("la quete finie est dans la sauvegarde"));
		Check(Phone->Has(), TEXT("la partie reprise s'en souvient"));
		IFileManager::Get().Delete(*UArcSave::File());
		IFileManager::Get().Delete(*UArcSave::Backup());
		Finish();
		break;
	default: break;
	}
}
