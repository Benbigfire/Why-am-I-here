// Essai des dialogues (-ArcEssaiAth=paroles) : approcher, parler, avancer bulle par bulle, partir, se battre, reprendre la partie.
// Il ne vérifie pas les phrases elles-mêmes : Benjamin les change quand il veut. Son fichier de sauvegarde est à part.
#include "ArcEssaiAth.h"
#include "ArcArena.h"
#include "ArcGameMode.h"
#include "ArcHero.h"
#include "ArcMapCore.h"
#include "ArcParole.h"
#include "ArcPassants.h"
#include "ArcPlayerController.h"
#include "ArcSave.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/FileManager.h"

void AArcEssaiAth::Talks(AArcPlayerController* PC, AArcHero* H)
{
	UWorld* W = GetWorld();
	AArcGameMode* GM = W->GetAuthGameMode<AArcGameMode>();
	UArcParole* Talk = UArcParole::Get(W);
	if (!GM || !Talk) { Check(false, TEXT("pas de dialogues")); Finish(); return; }
	// sur ses pieds, a la place libre la plus proche
	const auto Go = [H](float X, float Y) { FVector P = AArcArena::Safe(FVector(X, Y, 0.f), 45.f); P.Z = AArcArena::FloorHeight(P) + 150.f; H->TeleportTo(P, FRotator::ZeroRotator); H->ClientResetMove(); };
	// a cote de quelqu'un ; Dx : 150 derriere lui, -150 devant
	const auto Join = [Go](const char* Id, float Dx)
	{
		for (const ArcMap::FFolk& F : AArcArena::Plan().Folks) if (FCStringAnsi::Strcmp(F.Id, Id) == 0) Go(F.P.X + Dx, F.P.Y);
	};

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
	{
		int32 Num = 0;
		for (TActorIterator<AArcHabitant> It(W); It; ++It) ++Num;
		Check(Num >= 2, TEXT("les habitants de la grand-place sont la"));
		Check(!Talk->GetNear() && !Talk->Press(*H), TEXT("loin d'eux, le bouton reste la roulade"));
		Join("sherif", -150.f);
		Next(1.0);
		break;
	}
	case 3:
		Check(Talk->GetNear() && !Talk->GetSpeakerName().IsEmpty() && !Talk->IsTalking(), TEXT("a cote : son nom et la touche"));
		Photo(TEXT("1_approche"));
		Next(0.5);
		break;
	case 4:
		Check(Talk->Press(*H) && Talk->IsTalking() && !Talk->GetLine().IsEmpty(), TEXT("il parle"));
		Next(0.8);
		break;
	case 5:
		Photo(TEXT("2_bulle"));
		Next(0.5);
		break;
	case 6:
		Check(Talk->Stop() && !Talk->IsTalking(), TEXT("on peut le quitter"));
		Check(Talk->IsLastLine() || !(UArcSave::Read(Kept) && Kept.Heard.Num() > 0), TEXT("interrompu, ce n'est pas entendu"));
		Next(1.0);
		break;
	case 7:
	{
		// jusqu'au bout, une bulle par appui
		if (!Talk->IsTalking() && Shot == 0) { Talk->Press(*H); ++Shot; Until = FPlatformTime::Seconds() + 0.35; break; }
		if (Talk->IsTalking() && Shot < 20) { Talk->Press(*H); ++Shot; Until = FPlatformTime::Seconds() + 0.35; break; }
		Check(Shot >= 2 && Shot < 20, TEXT("la conversation finit"));
		Talk->Press(*H);
		Check(!Talk->IsTalking(), TEXT("le dernier appui ne la recommence pas"));
		Next(1.5);
		break;
	}
	case 8:
		Check(UArcSave::Read(Kept) && Kept.Heard.Num() == 1, TEXT("elle est dans la sauvegarde"));
		Talk->Stop();
		Join("barman", -150.f); // devant lui : derriere, c'est le mur du saloon
		Next(1.0);
		break;
	case 9:
		Check(Talk->Press(*H) && Talk->IsTalking(), TEXT("le barman parle aussi"));
		Next(0.8);
		break;
	case 10:
		Photo(TEXT("3_heros_derriere"));
		Next(0.5);
		break;
	case 11:
		Go(-1700.f, 100.f);
		Next(0.5);
		break;
	case 12:
		Check(!Talk->IsTalking(), TEXT("partir ferme la bulle"));
		Check(GM->ResumeRun(), TEXT("reprise de la partie"));
		Next(2.0);
		break;
	case 13:
		H->bGodMode = true; // un heros neuf
		Check(AArcArena::IsOuest() && Kept.Heard.Num() == 1 && GM->HasHeard(Kept.Heard[0]), TEXT("la partie reprise s'en souvient"));
		Go(8050.f, 1500.f); // chez les bandits
		Next(3.0);
		break;
	case 14:
		Join("sherif", -150.f);
		Next(0.6);
		break;
	case 15:
		// poursuivi, le bouton redevient la roulade ; sinon ils l'ont perdu de vue
		Check(Talk->GetNear() == nullptr || !Talk->IsTalking(), TEXT("pas de bulle pendant un combat"));
		GM->HandleDebug(PC, TEXT("oublier"), FString(), FVector::ZeroVector);
		Check(Kept.Heard.Num() == 1 && !GM->HasHeard(Kept.Heard[0]), TEXT("le menu Debug fait tout oublier"));
		IFileManager::Get().Delete(*UArcSave::File());
		IFileManager::Get().Delete(*UArcSave::Backup());
		Join("pretre", -1800.f); // devant l'eglise : les fideles se posent avant qu'on arrive
		Shot = 0;
		Next(3.0);
		break;
	case 16:
	{
		// la vie de la ville : le pretre et les fideles, le pianiste, le cimetiere
		const UArcPassants* P = UArcPassants::Get(W);
		if (Shot == 0)
		{
			Check(P && P->CountAt(ArcPassant::EErrand::Priere) >= 1, TEXT("quelqu'un prie a l'eglise"));
			Shot = 1;
			Join("pretre", -330.f); // dedans, pour la photo
			Until = FPlatformTime::Seconds() + 1.5;
			return;
		}
		Photo(TEXT("4_eglise"));
		Next(0.5);
		break;
	}
	case 17:
		for (const ArcMap::FPlace& P : AArcArena::Plan().Places) if (P.Kind == ArcMap::EPlace::Tombe) { Go(P.From.X - 500.f, P.From.Y); break; }
		Next(1.0);
		break;
	case 18:
	{
		const UArcPassants* P = UArcPassants::Get(W);
		static const double End = FPlatformTime::Seconds() + 12.0; // il vient, il fleurit, il repart
		if ((!P || P->CountAt(ArcPassant::EErrand::Tombe) < 1) && FPlatformTime::Seconds() < End) return;
		Check(P && P->CountAt(ArcPassant::EErrand::Tombe) >= 1, TEXT("quelqu'un fleurit une tombe"));
		Photo(TEXT("5_cimetiere"));
		Next(0.5);
		break;
	}
	case 19:
		Join("pianiste", -190.f);
		Next(3.0);
		break;
	case 20:
		Check(Talk->GetNear() && Talk->GetNear()->GetId() == FName(TEXT("pianiste")), TEXT("le pianiste est la"));
		Photo(TEXT("6_pianiste"));
		Next(0.5);
		break;
	case 21:
		Finish();
		break;
	default: break;
	}
}
