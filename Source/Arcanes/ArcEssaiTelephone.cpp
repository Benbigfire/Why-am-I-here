// Essai du téléphone du sage (-ArcEssaiAth=telephone) : le recevoir, le sortir, défiler, aimer, le ranger, reprendre la partie.
// Il ne vérifie pas les textes eux-mêmes : Benjamin les change quand il veut. Son fichier de sauvegarde est à part.
#include "ArcEssaiAth.h"
#include "ArcArena.h"
#include "ArcGameMode.h"
#include "ArcHero.h"
#include "ArcPlayerController.h"
#include "ArcSave.h"
#include "ArcTelephone.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"

void AArcEssaiAth::Phone(AArcPlayerController* PC, AArcHero* H)
{
	UWorld* W = GetWorld();
	AArcGameMode* GM = W->GetAuthGameMode<AArcGameMode>();
	UArcTelephone* Phone = UArcTelephone::Get(W);
	if (!GM || !Phone) { Check(false, TEXT("pas de telephone")); Finish(); return; }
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
	case 10:
		Check(UArcSave::Read(Kept) && Kept.bPhone && Kept.PhoneLiked.Num() == 1, TEXT("il est dans la sauvegarde, avec ce qu'on a aime"));
		Phone->Restore(nullptr);
		Check(!Phone->Has(), TEXT("partie neuve : pas de telephone"));
		Check(GM->ResumeRun(), TEXT("reprise de la partie"));
		Next(2.0);
		break;
	case 11:
		Check(Phone->Has(), TEXT("la partie reprise s'en souvient"));
		IFileManager::Get().Delete(*UArcSave::File());
		IFileManager::Get().Delete(*UArcSave::Backup());
		Finish();
		break;
	default: break;
	}
}
