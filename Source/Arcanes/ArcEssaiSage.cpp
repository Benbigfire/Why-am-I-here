// Essai de la quête du sage caché (-ArcEssaiAth=sage) : la rencontre, les six moitiés, le tapis, les trois socles, la bouche qui s'ouvre, l'antre, le lit,
// le dernier socle, la reprise de la partie. Les règles seules, sans Unreal : Outils/VerifSage. Sauvegarde à part.
#include "ArcEssaiAth.h"
#include "ArcArena.h"
#include "ArcForge.h"
#include "ArcGameMode.h"
#include "ArcHero.h"
#include "ArcMapCore.h"
#include "ArcMonster.h"
#include "ArcOuest.h"
#include "ArcOuestCore.h"
#include "ArcParole.h"
#include "ArcPlayerController.h"
#include "ArcQuetes.h"
#include "ArcSage.h"
#include "ArcSave.h"
#include "ArcTable.h"
#include "ArcTelephone.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/FileManager.h"

void AArcEssaiAth::Sage(AArcPlayerController* PC, AArcHero* H)
{
	UWorld* W = GetWorld();
	AArcGameMode* GM = W->GetAuthGameMode<AArcGameMode>();
	UArcSage* Quest = UArcSage::Get(W);
	UArcQuetes* Quests = UArcQuetes::Get(W);
	UArcParole* Talk = UArcParole::Get(W);
	if (!GM || !Quest || !Quests || !Talk) { Check(false, TEXT("pas de sage")); Finish(); return; }
	const auto Go = [W, H](float X, float Y)
	{
		FVector P = AArcArena::Safe(FVector(X, Y, 0.f), 45.f);
		P.Z = AArcArena::FloorHeight(P) + 150.f;
		H->TeleportTo(P, FRotator::ZeroRotator);
		H->ClientResetMove();
		for (TActorIterator<AArcMonster> It(W); It; ++It) if (!It->IsDead() && FVector::Dist2D(It->GetActorLocation(), P) < 2500.f) It->Kill(H);
	};
	const auto Knows = [Quests](const std::string& S) { return Quests->HasSignal(FName(UTF8_TO_TCHAR(S.c_str()))); };
	const auto Who = [W](const char* Id) -> AArcHabitant*
	{
		for (TActorIterator<AArcHabitant> It(W); It; ++It) if (It->GetId() == FName(Id)) return *It;
		return nullptr;
	};
	const auto Hint = [Quest, H](bool& bKey) { FVector At; FString Verb; bKey = false; return Quest->Prompt(*H, At, Verb, bKey) ? Verb : FString(); };
	const ArcMap::FSage* S = AArcArena::Plan().Sages.empty() ? nullptr : &AArcArena::Plan().Sages[0];
	if (Step > 1 && !S) { Check(false, TEXT("le sage n'est pas sur la carte")); Finish(); return; }
	bool bKey = false;

	switch (Step)
	{
	case 0:
		UArcSave::bInTests = true;
		IFileManager::Get().Delete(*UArcSave::File());
		IFileManager::Get().Delete(*UArcSave::Backup());
		H->ChooseClass(1);
		H->bGodMode = true;
		GM->HandleDebug(PC, TEXT("ouest"), TEXT("0"), FVector::ZeroVector);
		Next(2.0);
		break;
	case 1: Lap = 0; Next(0.1); break;
	case 2:
		Go(S->Meet.X - 220.f, S->Meet.Y);
		Next(3.0);
		break;
	case 3:
		Check(Who(ArcSageQuete::InDesert) != nullptr, TEXT("il est dans le desert"));
		Check(Quests->MarkOf(FName(ArcSageQuete::InDesert)) == UArcQuetes::EMark::None, TEXT("aucun signe au-dessus de lui"));
		Photo(TEXT("1_rencontre"));
		Next(0.5);
		break;
	case 4: // les bulles, l'une après l'autre
		Talk->Press(*H);
		if (!GM->HasHeard(FName(ArcSageQuete::Met)) && ++Lap < 12) { Next(0.7); --Step; break; }
		Check(GM->HasHeard(FName(ArcSageQuete::Met)), TEXT("la rencontre est retenue"));
		Talk->Stop();
		Go(S->Home.X - 220.f, S->Home.Y);
		Lap = 0;
		Next(3.0);
		break;
	case 5:
		Check(!Who(ArcSageQuete::InDesert) && Who(ArcSageQuete::AtHome), TEXT("il a change de place"));
		Check(Quests->MarkOf(FName(ArcSageQuete::AtHome)) == UArcQuetes::EMark::None, TEXT("sa quete ne se montre pas"));
		Photo(TEXT("2_tete_fermee"));
		Next(0.5);
		break;
	case 6: // une moitié à chaque passage
	{
		const ArcMap::FPt& P = S->Halves[Lap / 2][Lap % 2];
		Go(P.X, P.Y);
		Next(2.0);
		break;
	}
	case 7:
		Check(Knows(ArcSageQuete::HalfOf(Lap / 2, Lap % 2)), *FString::Printf(TEXT("moitie %d ramassee"), Lap + 1));
		if (++Lap < 6) { Next(0.1); Step = 6; break; }
		Go(S->Stands[0].X - 150.f, S->Stands[0].Y);
		Next(2.0);
		break;
	case 8:
		Check(!Hint(bKey).IsEmpty() && !bKey && !Quest->Press(*H), TEXT("devant le socle : il faut d'abord assembler"));
		Photo(TEXT("3_socle_vide"));
		if (UArcTable* Table = UArcTable::Get(W)) Table->Open(PC);
		Next(0.6);
		break;
	case 9: Photo(TEXT("4_tapis")); Next(0.5); break;
	case 10:
	{
		UArcTable* Table = UArcTable::Get(W);
		if (Table) for (int32 p = 0; p < 3; ++p) Table->Answer(Table->Edit().Do(ArcTable::EAct::Relic, p));
		Check(Table && Knows(ArcSageQuete::GluedOf(0)) && Knows(ArcSageQuete::GluedOf(1)) && Knows(ArcSageQuete::GluedOf(2)), TEXT("les trois morceaux sont assembles"));
		if (Table) Table->Answer(Table->Edit().Do(ArcTable::EAct::Leave));
		Lap = 0;
		Next(0.5);
		break;
	}
	case 11: Go(S->Stands[Lap].X - 150.f, S->Stands[Lap].Y); Next(2.0); break;
	case 12:
		Check(Quest->Press(*H) && Knows(ArcSageQuete::PlacedOf(Lap)), *FString::Printf(TEXT("morceau %d pose"), Lap + 1));
		Check(Knows(ArcSageQuete::Open) == (Lap == 2), TEXT("la bouche attend les trois"));
		Next(0.6);
		break;
	case 13:
		if (Lap == 0) Photo(TEXT("5_socle_plein"));
		Next(0.4);
		if (++Lap < 3) Step = 11;
		break;
	case 14: Go(S->Home.X - 300.f, S->Home.Y - 300.f); Next(4.0); break;
	case 15:
	{
		const ArcMap::FHouse& Head = AArcArena::Plan().Houses[size_t(S->House)];
		Check(AArcArena::Plan().Passages[size_t(Head.Passage)].bOpen, TEXT("on peut entrer"));
		Photo(TEXT("6_tete_ouverte"));
		GM->HandleDebug(PC, TEXT("fabriquer"), TEXT("guitare"), FVector::ZeroVector);
		const ArcMap::FPt P = ArcOuest::At(Head, 190.f, 310.f);
		Go(P.X, P.Y);
		Next(2.5);
		break;
	}
	case 16:
		Check(Knows(ArcSageQuete::Entered), TEXT("il est entre"));
		Check(UArcTelephone::Get(W) && UArcTelephone::Get(W)->Has(), TEXT("il a recu le telephone"));
		Photo(TEXT("7_antre"));
		Check(Quest->Press(*H), TEXT("il se repose"));
		Next(0.5);
		break;
	case 17:
	{
		const ArcMap::FPt P = ArcOuest::At(AArcArena::Plan().Houses[size_t(S->House)], ArcSageQuete::LastStand.U, ArcSageQuete::LastStand.D - 140.f);
		Go(P.X, P.Y);
		Next(1.0);
		break;
	}
	case 18:
	{
		const int32 Had = H->GetForge() ? H->GetForge()->Num() : 0;
		Check(Had > 0 && Quest->Press(*H) && Knows(ArcSageQuete::Given), TEXT("son arme est sur le dernier socle"));
		Check(H->GetForge() && H->GetForge()->Num() == Had, TEXT("et il l'a toujours"));
		Next(1.2);
		break;
	}
	case 19: Photo(TEXT("8_dernier_socle")); Next(0.5); break;
	case 20:
		Check(UArcSave::Read(Kept) && (Kept.SageGift.Pieces.Num() > 0 || Kept.SageGift.Pull.Num() > 0), TEXT("elle est dans la sauvegarde"));
		Check(GM->ResumeRun(), TEXT("reprise de la partie"));
		Next(3.0);
		break;
	case 21:
	{
		const ArcMap::FHouse& Head = AArcArena::Plan().Houses[size_t(S->House)];
		Check(Knows(ArcSageQuete::Given) && AArcArena::Plan().Passages[size_t(Head.Passage)].bOpen, TEXT("la partie reprise s'en souvient, la bouche est ouverte"));
		IFileManager::Get().Delete(*UArcSave::File());
		IFileManager::Get().Delete(*UArcSave::Backup());
		Finish();
		break;
	}
	default: break;
	}
}
