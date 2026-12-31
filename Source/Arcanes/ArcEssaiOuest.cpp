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
#include "ArcPrison.h"
#include "ArcOuestCore.h"
#include "ArcPassants.h"
#include "ArcPlayerController.h"
#include "ArcSave.h"
#include "ArcTrappe.h"
#include "Camera/PlayerCameraManager.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "TimerManager.h"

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
	// sur ses pieds, a la place libre la plus proche
	const auto Go = [H](float X, float Y) { FVector P = AArcArena::Safe(FVector(X, Y, 0.f), 45.f); P.Z = AArcArena::FloorHeight(P) + 150.f; H->TeleportTo(P, FRotator::ZeroRotator); H->ClientResetMove(); };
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
	if (Step > 2 && Step < 21 && !O) { Check(false, TEXT("plus de grande carte")); Finish(); return; }
	const ArcMap::FMap& M = AArcArena::Plan();
	const auto HouseOf = [&M](const char* Id) { for (int32 i = 0; i < int32(M.Houses.size()); ++i) if (FCStringAnsi::Strcmp(M.Houses[i].Id, Id) == 0) return i; return 0; };
	const int32 Jail = HouseOf("sherif"), Saloon = HouseOf("saloon"), Bank = HouseOf("banque");
	int32 Bridge = 0;
	for (int32 i = 0; i < int32(M.Passages.size()); ++i) if (M.Passages[i].Kind == ArcMap::EPassage::Pont) Bridge = i;
	ArcMap::FPt DoorOut{}, DoorIn{};
	if (!M.Houses.empty())
	{
		DoorOut = ArcOuest::At(M.Houses[Jail], M.Houses[Jail].DoorU, -150.f);
		DoorIn = ArcOuest::At(M.Houses[Jail], M.Houses[Jail].DoorU, 130.f);
	}

	// un camp nettoye donne un point : l'arbre s'ouvre tout seul, et tout attendrait qu'il se referme
	if (H->IsTreeOpen()) H->ChooseForMe();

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
		Lap = 0;
		Next(2.0);
		break;
	case 2:
		Check(AArcArena::IsOuest() && O != nullptr, TEXT("on est sur la grande carte"));
		if (!O) { Finish(); return; }
		Check(In(H->GetActorLocation(), ArcOuest::Place) && FMath::Abs(H->GetFeetZ() - AArcArena::FloorHeight(H->GetActorLocation())) < 25.f, TEXT("le heros est debout sur la grand-place"));
		Check(O->IsUp(ArcOuest::Place) && O->IsUp(ArcOuest::Desert), TEXT("la grand-place et le quartier voisin sont la"));
		Check(CountCrates(ArcOuest::Place) == Planned(ArcOuest::Place) && CountFoes(ArcOuest::Place) > 0, TEXT("ses caisses et ses camps aussi"));
		Check(UArcSave::Read(Kept) && Kept.Floor == 1 && UArcOuest::QuarterOf(Kept.Place) == ArcOuest::Place, TEXT("quartier sauvegarde, etage de la tour garde"));
		Photo(TEXT("1_place"));
		for (TActorIterator<AArcCasse> It(W); It; ++It) if (!It->IsClay() && !It->IsDoor() && In(It->GetActorLocation(), ArcOuest::Place)) { It->Break(FVector::ForwardVector); break; }
		Check(Seen() && High() < 950.f, TEXT("camera solo proche"));
		Next(0.5);
		break;
	case 3:
	{
		// les passants : du monde dans la rue, et un coup en envoie un rouler
		const UArcPassants* P = UArcPassants::Get(W);
		const ArcPassant::FWalker* One = P ? P->Any() : nullptr;
		if ((!P || P->Num() < 3 || !One) && Lap++ < 20) { Until = FPlatformTime::Seconds() + 0.5; break; } // ils arrivent un par un, au hasard des rues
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
		Go(DoorOut.X, DoorOut.Y); // devant le bureau du sherif, tenu par les bandits
		Next(1.5);
		break;
	case 6:
		Check(!O->IsInside(Jail) && !M.Passages[M.Houses[Jail].Passage].bOpen && FMath::Abs(H->GetFeetZ() - AArcArena::FloorHeight(H->GetActorLocation())) < 25.f, TEXT("devant une porte barree"));
		Photo(TEXT("1_porte_barree"));
		Next(0.5);
		break;
	case 7:
		Check(AArcCasse::Smash(W, H->GetActorLocation(), 260.f) >= 1 && M.Passages[M.Houses[Jail].Passage].bOpen, TEXT("un coup la brise et ouvre le passage"));
		Go(DoorIn.X, DoorIn.Y);
		Next(2.0);
		break;
	case 8:
		Check(O->IsInside(Jail) && G->Phase == EArcPhase::Fight && Seen(), TEXT("dedans, les bandits attaquent et le heros est a l'image"));
		Photo(TEXT("1_sherif_dedans"));
		GM->HandleDebug(PC, TEXT("tuer"), FString(), FVector::ZeroVector);
		Next(2.5);
		break;
	case 9:
	{
		const ArcMap::FPt Cell = M.Jails[0].Gate, By = ArcOuest::At(M.Houses[Jail], 352.f - M.Houses[Jail].Wide / 2.f, M.Houses[Jail].Deep - 28.f - ArcOuest::JailD - 110.f);
		Go(By.X, By.Y);
		Check(FVector::Dist2D(FVector(Cell.X, Cell.Y, 0.f), FVector(By.X, By.Y, 0.f)) < ArcOuest::JailReach, TEXT("devant la cellule"));
		Next(1.0);
		break;
	}
	case 10:
		Check(AArcPrison::Near(*H) != nullptr, TEXT("les bandits battus, la cellule peut s'ouvrir"));
		Photo(TEXT("1_cellule_fermee"));
		Check(H->TryVillageAct() && AArcPrison::Near(*H) == nullptr, TEXT("le heros l'ouvre lui-meme, une seule fois"));
		Next(8.0);
		break;
	case 11:
	{
		for (TActorIterator<AArcPrison> It(W); It; ++It) Check(It->IsEmpty(), TEXT("les prisonniers sont sortis"));
		Photo(TEXT("1_prisonniers_libres"));
		UArcSave::Read(Kept);
		const FArcSavedQuarter* Q = Saved(ArcOuest::Place);
		Check(Q && Q->Broken.Contains(21) && Q->Cleared.Contains(3) && Q->Opened.Contains(M.Jails[0].Id), TEXT("la porte, le camp et la cellule sont dans la sauvegarde"));
		Check(!M.Cellars.empty(), TEXT("la ville a des caves"));
		if (M.Cellars.empty()) { Finish(); return; }
		Go(M.Cellars[0].Up.X, M.Cellars[0].Up.Y); // dans le saloon, a cote de la trappe
		Step = 39;
		Next(2.0);
		break;
	}
	// ----- La cave du saloon, puis retour a l'etape 12 -----
	case 40:
	{
		const AArcTrappe* T = AArcTrappe::Near(*H);
		Check(O && O->IsInside(Saloon) && T && !T->IsKnown(), TEXT("pres de la trappe cachee, on peut l'ouvrir"));
		Photo(TEXT("6_trappe_cachee"));
		Next(0.5);
		break;
	}
	case 41:
		Check(H->TryVillageAct() && AArcTrappe::Near(*H) == nullptr, TEXT("le bouton l'ouvre"));
		Next(2.5);
		break;
	case 42:
	{
		const AArcTrappe* T = AArcTrappe::Near(*H);
		Check(O && AArcArena::CellarAt(H->GetActorLocation()) == 0 && O->IsInside(M.Cellars[0].House) && !O->IsInside(Saloon) && Seen(), TEXT("en bas, dans la cave, et a l'image"));
		Check(FMath::Abs(H->GetFeetZ() - M.Houses[M.Cellars[0].House].Z) < 25.f, TEXT("debout sur le sol de la cave"));
		Check(O && O->IsUp(ArcOuest::Place) && T && T->IsKnown(), TEXT("la place reste chargee, et l'echelle est la"));
		int32 Finds = 0;
		for (TActorIterator<AArcCasse> It(W); It; ++It) if (AArcArena::CellarAt(It->GetActorLocation()) == 0 && !It->IsHidden()) ++Finds;
		Check(Finds == 3, TEXT("deux caisses et un tas de pate visibles en bas"));
		Photo(TEXT("6_cave"));
		Next(0.5);
		break;
	}
	case 43:
		Check(H->TryVillageAct(), TEXT("on remonte par l'echelle"));
		Next(2.5);
		break;
	case 44:
	{
		Check(O && AArcArena::CellarAt(H->GetActorLocation()) < 0 && O->IsInside(Saloon) && FVector::Dist2D(H->GetActorLocation(), FVector(M.Cellars[0].Trap.X, M.Cellars[0].Trap.Y, 0.f)) < 220.f, TEXT("de retour dans le saloon, a cote de la trappe"));
		UArcSave::Read(Kept);
		Check(Saved(ArcOuest::Place) && Saved(ArcOuest::Place)->Opened.Contains(M.Cellars[0].Id), TEXT("la trappe trouvee est sauvegardee"));
		static bool bShot = false; // la photo se prend a la fin de l'image : on attend avant de repartir
		if (!bShot) { bShot = true; Photo(TEXT("6_retour_saloon")); Until = FPlatformTime::Seconds() + 0.5; return; }
		const ArcMap::FPt Back = ArcOuest::At(M.Houses[Saloon], 0.f, M.Houses[Saloon].Deep + 170.f);
		if (Seen()) UE_LOG(LogTemp, Display, TEXT("ESSAI MESURE heros a l'image"));
		Go(Back.X, Back.Y); // derriere le saloon : il s'aplatit
		FTimerHandle Wait;
		W->GetTimerManager().SetTimer(Wait, FTimerDelegate::CreateWeakLambda(this, [this]() { Photo(TEXT("1_saloon_aplati")); }), 1.6f, false); // avant de repartir : la photo se prend a la fin de l'image
		Step = 11;
		Next(2.0);
		break;
	}
	case 12:
		Check(O->IsCovering(Saloon) && !O->IsInside(Jail), TEXT("derriere le saloon, un rond s'ouvre"));
		Go(M.Passages[Bridge].A.X - 120.f, M.Passages[Bridge].A.Y);
		Next(3.0);
		break;
	case 13:
	{
		Check(O->IsUp(ArcOuest::Ravine), TEXT("le ravin est la"));
		const ArcMap::FPassage P = M.Passages[Bridge];
		Check(!M.Free((P.A.X + P.B.X) * 0.5f, (P.A.Y + P.B.Y) * 0.5f, 45.f), TEXT("sans pont, on ne passe pas"));
		GM->OpenWestPassage(Bridge);
		Check(M.Free((P.A.X + P.B.X) * 0.5f, (P.A.Y + P.B.Y) * 0.5f, 45.f), TEXT("pont ouvert, on passe"));
		Photo(TEXT("2_ravin"));
		Go(8900.f, -400.f);
		Next(3.5);
		break;
	}
	case 14:
		Check(O->IsUp(ArcOuest::Desert) && !O->IsUp(ArcOuest::Suburb) && !O->IsUp(ArcOuest::LowStreet), TEXT("au fond du desert, le bas de la ville est parti"));
		Check(CountCrates(ArcOuest::LowStreet) == 0 && CountCrates(ArcOuest::Desert) == Planned(ArcOuest::Desert), TEXT("ses caisses aussi"));
		Check(UArcSave::Read(Kept) && UArcOuest::QuarterOf(Kept.Place) == ArcOuest::Desert && Saved(ArcOuest::Ravine) && Saved(ArcOuest::Ravine)->Opened.Contains(M.Passages[Bridge].Id), TEXT("le desert et le pont sont sauvegardes"));
		Photo(TEXT("3_desert"));
		Next(0.5); // la photo se prend a la fin de l'image : reprendre tout de suite la rendait noire
		break;
	case 15:
		Check(GM->SavedInWest() && GM->ResumeRun(), TEXT("reprise dans l'Ouest"));
		Next(2.0);
		break;
	case 16:
		H->bGodMode = true; // un heros neuf
		Check(AArcArena::IsOuest() && In(H->GetActorLocation(), ArcOuest::Desert) && !H->NeedsClassChoice() && !H->IsDead(), TEXT("on reprend a l'entree du desert, avec le meme heros"));
		Check(M.Passages[Bridge].bOpen && M.Passages[M.Houses[Jail].Passage].bOpen && !M.Passages[M.Houses[Bank].Passage].bOpen, TEXT("ce qui etait ouvert l'est encore, le reste est ferme"));
		Go(-1200.f, 300.f);
		Next(4.0);
		break;
	case 17:
	{
		Check(O->IsUp(ArcOuest::Place), TEXT("la grand-place est revenue"));
		bool bDoor = false;
		for (TActorIterator<AArcCasse> It(W); It; ++It) bDoor |= It->IsDoor() && FVector::Dist2D(It->GetActorLocation(), FVector(DoorOut.X, DoorOut.Y, 0.f)) < 400.f;
		Check(Saved(ArcOuest::Place) && CountCrates(ArcOuest::Place) == Planned(ArcOuest::Place) && !bDoor, TEXT("la caisse et la porte restent brisees"));
		Photo(TEXT("4_retour"));
		H->bGodMode = false;
		H->Kill(nullptr);
		if (!H->IsDead()) H->Kill(nullptr);
		Next(15.0);
		break;
	}
	case 18:
		Check(!H->IsDead() && G->Phase != EArcPhase::Defeat && In(H->GetActorLocation(), ArcOuest::Place), TEXT("tombe, on se releve dans le quartier"));
		Go(ArcOuest::Trail.X, ArcOuest::Trail.Y);
		Next(4.0);
		break;
	case 19:
		Check(UArcOuest::AtTrail(*H), TEXT("au bout de la rue de l'eglise, la route du village"));
		Photo(TEXT("5_route_du_village"));
		Next(0.5);
		break;
	case 20:
		Check(H->TryVillageAct() && G->bPassage, TEXT("on prend la route"));
		Next(3.0);
		break;
	case 21:
		Check(AArcArena::IsVillage() && !G->bPassage && !H->IsDead() && !H->NeedsClassChoice(), TEXT("arrive dans la rue du village, avec le meme heros"));
		Check(UArcSave::Read(Kept) && UArcOuest::QuarterOf(Kept.Place) == ArcOuest::Church, TEXT("Continuer reprendrait a l'eglise"));
		GM->HandleDebug(PC, TEXT("etage"), FString(), FVector::ZeroVector);
		Next(2.0);
		break;
	case 22:
		Check(!AArcArena::IsOuest() && G->Floor == 1 && G->Round == 0, TEXT("retour a la tour, au meme etage"));
		Check(UArcSave::Read(Kept) && Kept.Place.IsNone() && Kept.Floor == 1 && Saved(ArcOuest::Place), TEXT("la tour est sauvegardee, l'Ouest n'est pas oublie"));
		IFileManager::Get().Delete(*UArcSave::File());
		IFileManager::Get().Delete(*UArcSave::Backup());
		Finish();
		break;
	default: break;
	}
}
