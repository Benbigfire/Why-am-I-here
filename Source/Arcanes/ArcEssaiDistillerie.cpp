// Essai de la distillerie (-ArcEssaiAth=distillerie) : briser la porte, entrer, battre les bandits, libérer le sorcier, manger les bonbons,
// reprendre la partie. Son fichier de sauvegarde est à part.
#include "ArcEssaiAth.h"
#include "ArcArena.h"
#include "ArcBonbon.h"
#include "ArcCasse.h"
#include "ArcDistillerie.h"
#include "ArcDistillerieCore.h"
#include "ArcGameMode.h"
#include "ArcHero.h"
#include "ArcMapCore.h"
#include "ArcMonster.h"
#include "ArcParole.h"
#include "ArcPlayerController.h"
#include "ArcSave.h"
#include "ArcTypes.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/FileManager.h"

void AArcEssaiAth::Sugar(AArcPlayerController* PC, AArcHero* H)
{
	UWorld* W = GetWorld();
	AArcGameMode* GM = W->GetAuthGameMode<AArcGameMode>();
	if (!GM) { Check(false, TEXT("pas de partie")); Finish(); return; }
	AArcDistillerie* D = nullptr;
	for (TActorIterator<AArcDistillerie> It(W); It; ++It) D = *It;
	const auto Go = [H, D](float U, float V)
	{
		if (!D) return;
		H->TeleportTo(D->GetActorTransform().TransformPosition(FVector(U, V, 150.f)), FRotator::ZeroRotator);
		H->ClientResetMove();
	};
	const auto Door = [W]
	{
		AArcCasse* Found = nullptr;
		for (TActorIterator<AArcCasse> It(W); It; ++It) if (!It->IsBroken() && It->GetKind() == EArcCasse::Savonnerie) Found = *It;
		return Found;
	};
	const auto Foes = [W, D]
	{
		TArray<AArcMonster*> In;
		if (D) for (TActorIterator<AArcMonster> It(W); It; ++It) if (!It->IsDead() && D->Holds(It->GetActorLocation())) In.Add(*It);
		return In;
	};
	const auto Clean = [] { IFileManager::Get().Delete(*UArcSave::File()); IFileManager::Get().Delete(*UArcSave::Backup()); };

	switch (Step)
	{
	case 0:
		UArcSave::bInTests = true;
		Clean();
		H->ChooseClass(1);
		H->bGodMode = true;
		Next(1.0);
		break;
	case 1:
		GM->HandleDebug(PC, TEXT("distillerie"), FString(), FVector::ZeroVector);
		Next(2.5);
		break;
	case 2:
		Check(AArcArena::IsOuest() && D != nullptr && Door() != nullptr, TEXT("la distillerie et sa porte sont la"));
		Check(Foes().Num() == 0, TEXT("personne derriere une porte fermee"));
		Photo(TEXT("1_facade"));
		Next(0.5);
		break;
	case 3:
		if (AArcCasse* C = Door()) C->Break(FVector::ForwardVector);
		Check(Door() != nullptr, TEXT("un coup ne suffit pas"));
		Next(0.6);
		break;
	case 4:
		if (AArcCasse* C = Door()) C->Break(FVector::ForwardVector);
		Next(0.6);
		break;
	case 5:
		if (AArcCasse* C = Door()) C->Break(FVector::ForwardVector);
		Check(Door() == nullptr, TEXT("au troisieme, elle cede"));
		Next(2.0);
		break;
	case 6:
		Check(Foes().Num() == 4, TEXT("quatre bandits dedans"));
		Go(150.f, 60.f);
		Next(1.0);
		break;
	case 7:
		Check(D && D->Holds(H->GetActorLocation()) && FMath::Abs(H->GetFeetZ() - D->GetActorLocation().Z) < 20.f, TEXT("on est entre, debout"));
		Photo(TEXT("2_dedans"));
		Next(0.5);
		break;
	case 8:
		Go(ArcDistillerie::Sweet[0].U, ArcDistillerie::Sweet[0].V);
		Next(0.8);
		break;
	case 9:
		Check(H->GetSucre()->IsOn() && D && (D->GetTaken() & 1), TEXT("le bonbon par terre fait son effet"));
		{
			const float Life = H->GetHealth();
			FArcHit Hit;
			Hit.Damage = 10.f;
			H->bGodMode = false;
			H->ReceiveHit(Hit, nullptr);
			Check(H->GetHealth() >= Life, TEXT("rien ne l'atteint"));
			H->bGodMode = true;
		}
		Photo(TEXT("3_multicolore"));
		Next(0.5);
		break;
	case 10:
		for (AArcMonster* F : Foes()) F->Kill(H);
		// ceux qui l'ont suivi dehors aussi
		GM->HandleDebug(PC, TEXT("tuer"), FString(), FVector::ZeroVector);
		Next(1.2);
		break;
	case 11:
		Photo(TEXT("4_libre"));
		Next(4.0);
		break;
	case 12:
	{
		bool bTalks = false;
		for (TActorIterator<AArcHabitant> It(W); It; ++It) bTalks |= It->GetId() == TEXT("sorcier_bonbon");
		Check(bTalks, TEXT("le sorcier est libre, on peut lui parler"));
		Next(5.0); // l'effet est fini
		break;
	}
	case 13:
		Check(!H->GetSucre()->IsOn(), TEXT("l'effet s'arrete"));
		Photo(TEXT("5_apres"));
		Next(0.5);
		break;
	case 14:
		Go(-520.f, 0.f);
		Next(1.5);
		break;
	case 15:
		Photo(TEXT("6_dehors"));
		Check(GM->ResumeRun(), TEXT("reprise de la partie"));
		Next(1.0);
		break;
	case 16:
		GM->HandleDebug(PC, TEXT("distillerie"), FString(), FVector::ZeroVector);
		Next(2.5);
		break;
	case 17:
		Check(D && Door() == nullptr && Foes().Num() == 0 && (D->GetTaken() & 1), TEXT("la partie s'en souvient : porte, bandits, bonbon"));
		Clean();
		Finish();
		break;
	default: break;
	}
}
