// Essai de la fiche du personnage et de l'écran en plein combat (-ArcEssaiAth=fiche1, fiche3, fiche4 : nombre de joueurs).
// Seul : les six classes, ouvertes avec la vraie touche. À plusieurs : chacun sa page. Le jeu est en pause tant qu'une fiche est ouverte.
#include "ArcEssaiAth.h"
#include "ArcAbilities.h"
#include "ArcCouch.h"
#include "ArcGameState.h"
#include "ArcHero.h"
#include "ArcHUD.h"
#include "ArcMenu.h"
#include "ArcMonster.h"
#include "ArcPickup.h"
#include "ArcPlayerController.h"
#include "ArcRelics.h"
#include "EngineUtils.h"
#include "HAL/PlatformTime.h"

void AArcEssaiAth::Sheets(AArcPlayerController* PC, AArcHero* H)
{
	UWorld* W = GetWorld();
	AArcHUD* HUD = Cast<AArcHUD>(PC->GetHUD());
	TArray<AArcHero*> All;
	for (TActorIterator<AArcHero> It(W); It; ++It) All.Add(*It);
	All.Sort([](const AArcHero& A, const AArcHero& B) { return A.PlayerSlot < B.PlayerSlot; });
	const int32 Wanted = FMath::Max(1, FCString::Atoi(*ClassName.RightChop(5)));
	const TArray<FArcClassDef>& Classes = ArcData::Classes();
	if (UArcCouch* Couch = UArcCouch::Get(this)) Couch->bBotsChoose = false;

	const auto Press = [PC](const FKey& K)
	{
		PC->InputKey(FInputKeyEventArgs::CreateSimulated(K, IE_Pressed, 1.f));
		PC->InputKey(FInputKeyEventArgs::CreateSimulated(K, IE_Released, 0.f));
	};
	const auto Grow = [](AArcHero* A, int32 Levels)
	{
		for (int32 n = 0; n < Levels; ++n)
		{
			A->ServerLevelUp();
			for (int32 k = 0; k < 4 && A->GetOffers().Num() > 0; ++k) A->ChooseOffer(n % A->GetOffers().Num());
		}
	};
	const auto CheckLines = [this](const AArcHero* A)
	{
		int32 Spells = 0;
		for (const FArcAbility& S : A->GetKit().Abilities) Spells += S.IsValid() ? 1 : 0;
		const TArray<FArcSheetLine> Lines = AArcHUD::SheetLines(*A, true);
		bool bFull = Lines.Num() >= Spells;
		for (const FArcSheetLine& L : Lines) bFull &= !L.Name.IsEmpty() && !L.Desc.IsEmpty() && !L.Key.IsEmpty();
		Check(bFull, FString::Printf(TEXT("%s : %d lignes, toutes expliquees"), *A->GetClassDef()->Name, Lines.Num()));
	};
	const auto Fight = [W](AArcHero* A)
	{
		for (int32 i = 0; i < 4; ++i) AArcMonster::SpawnMonster(W, EArcMonsterKind::Gobelin, A->GetActorLocation() + FRotator(0, i * 90.f, 0).Vector() * 260.f, 6.f);
		A->SetAttackHeld(true);
	};

	const auto Gather = [&All]()
	{
		for (int32 i = 1; i < All.Num(); ++i) All[i]->SetActorLocation(All[0]->GetActorLocation() + FRotator(0, i * 120.f, 0).Vector() * 380.f, false, nullptr, ETeleportType::TeleportPhysics);
	};

	switch (Step)
	{
	case 0:
		if (H->NeedsClassChoice()) H->ChooseClass(0);
		if (Players < Wanted) { ++Players; PC->Arc_CouchTest(); Until = FPlatformTime::Seconds() + 0.6; return; }
		Next(1.0);
		break;
	case 1:
		Check(All.Num() == Wanted, TEXT("tous les joueurs sont la"));
		for (int32 i = 0; i < All.Num(); ++i)
		{
			if (i > 0) All[i]->ChooseClass(i % Classes.Num());
			All[i]->bGodMode = true;
		}
		PC->Arc_Manche(2);
		Next(1.5);
		if (Wanted > 1) Step = 21;
		break;

	// ----- seul : une photo par classe -----
	case 2:
		if (Shot >= Classes.Num()) { Step = 6; break; }
		H->SetClass(Classes[Shot].Id);
		Grow(H, 7);
		if (Shot == 0) { H->Equip(TEXT("relique_tonnerre")); Fight(H); }
		Next(1.2);
		break;
	case 3:
		if (Shot == 0) Photo(TEXT("0_combat"));
		CheckLines(H);
		Next(0.3);
		break;
	case 4:
		Press(Shot % 2 == 0 ? EKeys::Gamepad_DPad_Right : EKeys::C);
		Next(0.8);
		break;
	case 5:
		Check(HUD->IsSheetOpen(H), Shot % 2 == 0 ? TEXT("la croix droite ouvre la fiche") : TEXT("C ouvre la fiche"));
		Check(W->IsPaused(), TEXT("la fiche met le jeu en pause"));
		Photo(*FString::Printf(TEXT("%d_%s"), Shot + 1, *Classes[Shot].Id.ToString()));
		Next(0.4);
		break;
	case 6:
		if (Shot >= Classes.Num()) { Step = 8; break; }
		Press(EKeys::Gamepad_DPad_Right);
		Next(0.3);
		break;
	case 7:
		Check(!HUD->IsSheetOpen(H) && !W->IsPaused(), TEXT("le meme bouton la ferme, le jeu reprend"));
		++Shot;
		Step = 2;
		break;

	// recycler un objet en double sans refermer sa fiche
	case 8:
		W->GetGameState<AArcGameState>()->Phase = EArcPhase::Intermission;
		H->SetAttackHeld(false);
		H->Equip(TEXT("ecailles"));
		AArcPickup::Toss(W, H->GetActorLocation(), H->GetActorLocation() + FVector(60.f, 60.f, 0.f), EArcPickupKind::Item, TEXT("ecailles"));
		Next(1.6);
		break;
	case 9: // les gobelins l'ont poussé : il revient dessus
		if (const AArcPickup* Near = AArcPickup::NearestItem(*H, 3000.f)) H->SetActorLocation(Near->GetActorLocation() + FVector(-90.f, 0.f, 60.f), false, nullptr, ETeleportType::TeleportPhysics);
		Press(EKeys::C);
		Next(0.6);
		break;
	case 10:
		Check(W->IsPaused() && H->GetRelics()->Recyclable(), TEXT("en pause devant un objet deja porte"));
		Check(!PC->IsUsingGamepad(), TEXT("ouverte au clavier, elle montre les touches du clavier"));
		Trio = H->GetRelics()->GetGold();
		PC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::Gamepad_FaceButton_Bottom, IE_Pressed, 1.f));
		Next(0.35);
		break;
	case 11: Photo(TEXT("7_recycler")); Next(1.0); break;
	case 12:
		PC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::Gamepad_FaceButton_Bottom, IE_Released, 0.f));
		Check(H->GetRelics()->GetGold() > Trio && !H->GetRelics()->Recyclable(), TEXT("recycle pendant la pause"));
		Check(W->IsPaused() && HUD->IsSheetOpen(H), TEXT("la fiche reste ouverte"));
		Press(EKeys::Escape);
		Next(0.4);
		break;
	case 13:
		Check(!HUD->IsSheetOpen(H) && !UArcMenu::IsOpen(this) && !W->IsPaused(), TEXT("Echap ferme la fiche, sans ouvrir le menu"));
		Press(EKeys::Right);
		Next(0.4);
		break;
	case 14:
		Check(HUD->IsSheetOpen(H) && W->IsPaused(), TEXT("la fleche droite du clavier l'ouvre"));
		Press(EKeys::Gamepad_FaceButton_Right);
		Next(0.4);
		break;
	case 15:
		Check(!HUD->IsSheetOpen(H) && !W->IsPaused(), TEXT("B la ferme"));
		Step = 40;
		break;

	// ----- à plusieurs -----
	case 21: Gather(); for (AArcHero* A : All) { Grow(A, 6); CheckLines(A); Fight(A); } Next(2.0); break;
	case 22: Photo(TEXT("0_combat")); Gather(); Next(1.6); break;
	case 23: // le premier lit son attaque, le deuxième un sort, le troisième ses stats, le quatrième attend
		HUD->TurnSheet(All[0], 1);
		for (int32 i = 0; i < 3 && All.Num() > 1; ++i) HUD->TurnSheet(All[1], 1);
		if (All.Num() > 2) for (int32 i = 0; i <= AArcHUD::SheetLines(*All[2], true).Num(); ++i) HUD->TurnSheet(All[2], 1);
		Next(0.9);
		break;
	case 24:
		Check(HUD->IsSheetOpen(All[0]) && HUD->IsSheetOpen(All[1]) && (All.Num() < 3 || HUD->IsSheetOpen(All[2])), TEXT("chacun lit la sienne"));
		Check(All.Num() < 4 || !HUD->IsSheetOpen(All[3]), TEXT("le quatrieme n'a rien devant lui"));
		Check(W->IsPaused(), TEXT("le jeu attend les lecteurs"));
		if (const UArcCouch* Couch = UArcCouch::Get(this)) Check(!Couch->IsSplit(), TEXT("les fiches sur l'image commune"));
		Photo(TEXT("1_fiches"));
		Next(0.4);
		break;
	case 25:
		for (int32 i = 0; i <= AArcHUD::SheetLines(*All[0], true).Num(); ++i) HUD->TurnSheet(All[0], 1);
		Check(!HUD->IsSheetOpen(All[0]) && HUD->IsSheetOpen(All[1]), TEXT("la derniere page ferme la fiche, sans toucher celle des autres"));
		Check(W->IsPaused(), TEXT("le jeu attend encore les autres"));
		for (int32 i = 1; i < All.Num(); ++i) HUD->CloseSheet(All[i]);
		Check(!W->IsPaused(), TEXT("le jeu reprend quand toutes les fiches sont fermees"));
		HUD->TurnSheet(All[1], 1);
		All[1]->ServerLevelUp();
		Next(0.8);
		break;
	case 26:
		Check(!HUD->IsSheetOpen(All[1]), TEXT("un choix de carte ferme les fiches"));
		Photo(TEXT("2_choix"));
		Next(0.4);
		break;
	case 27: All[1]->ChooseOffer(0); Next(0.4); break;
	case 28: Check(!W->IsPaused(), TEXT("le jeu reprend apres la carte")); Next(0.1); break;
	default: Finish(); break;
	}
}
