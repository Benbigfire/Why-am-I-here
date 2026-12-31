#include "ArcEssaiAth.h"
#include "ArcMenu.h"
#include "ArcAbilities.h"
#include "ArcGameState.h"
#include "ArcHero.h"
#include "ArcHUD.h"
#include "ArcIntro.h"
#include "ArcMonster.h"
#include "ArcPlayerState.h"
#include "ArcPlayerController.h"
#include "ArcStatusComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "ArcCouch.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#if WITH_EDITOR
#include "ShaderCompiler.h"
#endif

AArcEssaiAth::AArcEssaiAth()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bTickEvenWhenPaused = true;
}

void AArcEssaiAth::StartIfAsked(UWorld* W)
{
	FString Name;
	if (!W || !FParse::Value(FCommandLine::Get(), TEXT("ArcEssaiAth="), Name)) return;
	AArcEssaiAth* E = W->SpawnActor<AArcEssaiAth>();
	if (!E) return;
	E->ClassName = Name;
	E->bCoop = FParse::Param(FCommandLine::Get(), TEXT("ArcEssaiCoop"));
	E->Folder = FPaths::ProjectSavedDir() / TEXT("EssaiAth");
	E->Since = FPlatformTime::Seconds();
}

void AArcEssaiAth::Check(bool bOk, const FString& What)
{
	if (!bOk) ++Failures;
	UE_LOG(LogTemp, Display, TEXT("ESSAI %s : %s"), bOk ? TEXT("ok") : TEXT("ECHEC"), *What);
}

void AArcEssaiAth::Photo(const TCHAR* Name)
{
	FScreenshotRequest::RequestScreenshot(Folder / FString::Printf(TEXT("%s_%s.png"), *ClassName, Name), false, false);
}

void AArcEssaiAth::Next(double Wait)
{
	++Step;
	Until = FPlatformTime::Seconds() + Wait;
}

void AArcEssaiAth::Finish()
{
	UE_LOG(LogTemp, Display, TEXT("ESSAI TERMINE : %d echec(s)"), Failures);
	Step = 1000;
	FPlatformMisc::RequestExit(false);
}

void AArcEssaiAth::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const double Real = FPlatformTime::Seconds();
	if (Step >= 1000) return;
	if (Real - Since > 240.0) { Check(false, FString::Printf(TEXT("bloque a l'etape %d"), Step)); Finish(); return; }
	AArcPlayerController* PC = Cast<AArcPlayerController>(GetWorld()->GetFirstPlayerController());
	AArcHero* H = PC ? PC->GetHero() : nullptr;
	if (!H) return;
	if (AArcIntro* I = AArcIntro::Get(GetWorld())) { I->Skip(); return; }
#if WITH_EDITOR
	if (GShaderCompilingManager && GShaderCompilingManager->IsCompiling()) return;
#endif
	if (Real < Until) return;
	if (ClassName == TEXT("boss")) Bosses(PC, H);
	else if (ClassName == TEXT("interface")) Interface(PC, H);
	else if (ClassName == TEXT("parade")) Parade(PC, H);
	else if (ClassName == TEXT("icones")) Icons(PC, H);
	else if (ClassName == TEXT("sauvegarde")) Saves(PC, H);
	else if (ClassName == TEXT("ouest")) West(PC, H);
	else if (ClassName == TEXT("distillerie")) Sugar(PC, H);
	else if (ClassName == TEXT("entremonde")) Between(PC, H);
	else if (ClassName == TEXT("paroles")) Talks(PC, H);
	else if (ClassName == TEXT("pate")) Clay(PC, H);
	else if (ClassName == TEXT("table")) Craft(PC, H);
	else if (ClassName == TEXT("quetes")) Quests(PC, H);
	else if (ClassName == TEXT("telephone")) Phone(PC, H);
	else if (ClassName == TEXT("sage")) Sage(PC, H);
	else if (ClassName.StartsWith(TEXT("choix"))) Choices(PC, H);
	else if (ClassName.StartsWith(TEXT("heros"))) Picks(PC, H);
	else if (ClassName.StartsWith(TEXT("fiche"))) Sheets(PC, H);
	else if (!bCoop) Solo(PC, H);
	else if (HasAuthority() && GetNetMode() != NM_Client) Host(PC, H);
	else Guest(PC, H);
}

void AArcEssaiAth::Solo(AArcPlayerController* PC, AArcHero* H)
{
	UWorld* W = GetWorld();
	AArcHUD* HUD = Cast<AArcHUD>(PC->GetHUD());
	const FArcKit& K = H->GetKit();
	switch (Step)
	{
	case 0: Next(2.0); break;
	case 1: HUD->ForcedCard = 1; Next(0.6); break;
	case 2: Photo(TEXT("1_choix_heros")); Next(0.4); break;
	case 3:
	{
		HUD->ForcedCard = INDEX_NONE;
		const int32 I = ArcData::Classes().IndexOfByPredicate([this](const FArcClassDef& C) { return C.Id == FName(*ClassName); });
		H->ChooseClass(FMath::Max(0, I));
		H->bGodMode = true;
		Check(H->NumSpells() == 2, TEXT("2 sorts au depart"));
		Check(K.Abilities.Num() == ArcData::NumSlots && K.Abilities[0].IsValid() && K.Abilities[1].IsValid() && K.Abilities[2].IsValid() && !K.Abilities[3].IsValid(), TEXT("Q et W remplis, E verrouille"));
		Check(!W->IsPaused(), TEXT("pas de pause sans carte"));
		PC->Arc_Manche(1);
		H->AddStatus(EArcStatus::Burning, 4.f);
		H->AddStatus(EArcStatus::Poisoned, 5.f);
		H->AddStatus(EArcStatus::Stunned, 0.2f);
		Next(1.0);
		break;
	}
	case 4:
		for (int32 i = 0; i < 5; ++i) AArcMonster::SpawnMonster(W, EArcMonsterKind::Gobelin, H->GetActorLocation() + FRotator(0, i * 72.f, 0).Vector() * 420.f, 3.f);
		H->RequestCast(1);
		Next(1.2);
		break;
	case 5: Photo(TEXT("2_ath")); Next(0.3); break;
	case 6: H->ServerLevelUp(); Next(0.3); break;
	case 7:
		Check(H->GetOffers().Num() == 3, TEXT("3 cartes au niveau 2"));
		Check(W->IsPaused(), TEXT("le jeu est en pause pendant le choix"));
		Frozen = W->GetTimeSeconds();
		HUD->ForcedCard = 0;
		Next(1.0);
		break;
	case 8:
		Check(FMath::IsNearlyEqual(Frozen, W->GetTimeSeconds(), 0.001), TEXT("le temps du jeu est arrete"));
		Photo(TEXT("3_choix"));
		Next(0.4);
		break;
	case 9:
		HUD->ForcedCard = INDEX_NONE;
		H->ChooseOffer(0);
		Check(!W->IsPaused() && H->GetOffers().Num() == 0, TEXT("le jeu reprend apres le choix"));
		Next(0.2);
		break;
	case 10: // jusqu'au niveau 5
		if (H->GetLevel() < ArcData::ThirdSpellLevel) H->ServerLevelUp();
		if (H->GetLevel() < ArcData::ThirdSpellLevel)
		{
			Check(H->NumSpells() == 2, FString::Printf(TEXT("toujours 2 sorts au niveau %d"), H->GetLevel()));
			H->ChooseOffer(0);
			break;
		}
		Next(1.2);
		break;
	case 11:
	{
		int32 New = 0;
		for (const FName& O : H->GetOffers()) if (FArcOffer::Unpack(O).Type == EArcOffer::Spell && FArcOffer::Unpack(O).Replaces.IsNone()) ++New;
		Check(New == 3, TEXT("niveau 5 : trois nouveaux sorts proposes"));
		Photo(TEXT("4_niveau5"));
		Next(0.4);
		break;
	}
	case 12:
		H->ChooseOffer(0);
		Check(H->NumSpells() == 3 && K.Abilities[3].IsValid(), TEXT("3e sort appris sur E"));
		Next(0.8);
		break;
	case 13: Photo(TEXT("5_ath_3sorts")); Next(0.3); break;
	case 14: // beaucoup de niveaux : les règles tiennent toujours, et on photographie les cartes rares
	{
		const EArcForm Form = K.Abilities[0].Form;
		const float Range = K.Abilities[0].Range;
		for (int32 n = 0; n < 60; ++n)
		{
			if (H->GetOffers().Num() == 0) H->ServerLevelUp();
			int32 Special = INDEX_NONE;
			bool bElement = false;
			for (int32 i = 0; i < H->GetOffers().Num(); ++i)
			{
				const FArcOffer O = FArcOffer::Unpack(H->GetOffers()[i]);
				if (O.Type == EArcOffer::Element && !bSawElement) { Special = i; bElement = true; }
				if (O.Type == EArcOffer::Spell && !bSawSwap) Special = i;
				if (H->DescribeOffer(i).Name.IsEmpty()) Check(false, TEXT("carte vide : ") + H->GetOffers()[i].ToString());
			}
			if (Special != INDEX_NONE)
			{
				(bElement ? bSawElement : bSawSwap) = true;
				HUD->ForcedCard = Special;
				Step = bElement ? 20 : 30;
				Until = FPlatformTime::Seconds() + 1.0;
				return;
			}
			if (H->GetOffers().Num() != 3 || H->NumSpells() != 3) { Check(false, FString::Printf(TEXT("%d cartes, %d sorts au niveau %d"), H->GetOffers().Num(), H->NumSpells(), H->GetLevel())); break; }
			H->ChooseOffer(FMath::RandRange(0, 2));
		}
		Check(H->NumSpells() == 3, FString::Printf(TEXT("jamais plus de 3 sorts (niveau %d)"), H->GetLevel()));
		Check(K.Abilities[0].Form == Form && K.Abilities[0].Range == Range, TEXT("l'attaque de base garde sa forme et sa portee"));
		Check(bSawElement && bSawSwap, TEXT("cartes d'element et d'echange vues"));
		Next(0.1);
		break;
	}
	case 20: Photo(TEXT("6_element")); Step = 21; Until = FPlatformTime::Seconds() + 0.4; break;
	case 21:
	{
		const FArcOffer O = FArcOffer::Unpack(H->GetOffers()[HUD->ForcedCard]);
		H->ChooseOffer(HUD->ForcedCard);
		HUD->ForcedCard = INDEX_NONE;
		Check(K.Abilities[0].Element == O.Element, TEXT("l'attaque de base prend l'element choisi"));
		Step = 14;
		break;
	}
	case 30: Photo(TEXT("7_echange")); Step = 31; Until = FPlatformTime::Seconds() + 0.4; break;
	case 31:
	{
		const FArcOffer O = FArcOffer::Unpack(H->GetOffers()[HUD->ForcedCard]);
		H->ChooseOffer(HUD->ForcedCard);
		HUD->ForcedCard = INDEX_NONE;
		const bool bNew = K.Abilities.ContainsByPredicate([&](const FArcAbility& A) { return A.Id == O.Id; });
		const bool bOld = K.Abilities.ContainsByPredicate([&](const FArcAbility& A) { return A.Id == O.Replaces; });
		Check(bNew && !bOld && H->NumSpells() == 3, TEXT("le sort echange remplace l'ancien"));
		Step = 14;
		break;
	}
	case 15: H->Equip(TEXT("relique_tonnerre")); H->Equip(TEXT("trident")); Next(0.8); break;
	case 16: Check(K.Abilities[ArcData::RelicSlot].IsValid(), TEXT("relique sur D")); Photo(TEXT("8_relique")); Next(0.6); break;
	case 17: // score : la vie vraiment perdue + le bonus d'élimination, puis une chute à la défaite
	{
		PC->Arc_Manche(1);
		const AArcPlayerState* S = AArcPlayerState::Of(H);
		Check(S != nullptr, TEXT("le joueur a un score"));
		AArcMonster* M = AArcMonster::SpawnMonster(W, EArcMonsterKind::Gobelin, H->GetActorLocation() + FVector(300, 0, 0));
		if (S && M)
		{
			const int32 Before = S->GetPoints(), Want = FMath::RoundToInt32(M->GetHealth()) + AArcPlayerState::KillPoints;
			FArcHit Hit;
			Hit.Damage = 100000.f;
			M->ReceiveHit(Hit, H);
			Check(M->IsDead() && FMath::Abs(S->GetPoints() - Before - Want) <= 1, FString::Printf(TEXT("score : +%d pour un gobelin (attendu %d)"), S->GetPoints() - Before, Want));
		}
		H->Kill(nullptr);
		Next(1.5);
		break;
	}
	case 18:
	{
		const AArcGameState* G = W->GetGameState<AArcGameState>();
		const AArcPlayerState* S = AArcPlayerState::Of(H);
		Check(G && G->Phase == EArcPhase::Defeat && S && S->GetFalls() == 1, TEXT("defaite : une chute comptee, classement affiche"));
		Photo(TEXT("9_score"));
		Next(0.6);
		break;
	}
	default: Finish(); break;
	}
}

void AArcEssaiAth::Choices(AArcPlayerController* PC, AArcHero* H)
{
	UWorld* W = GetWorld();
	AArcHUD* HUD = Cast<AArcHUD>(PC->GetHUD());
	TArray<AArcHero*> All;
	for (TActorIterator<AArcHero> It(W); It; ++It) All.Add(*It);
	All.Sort([](const AArcHero& A, const AArcHero& B) { return A.PlayerSlot < B.PlayerSlot; });
	const int32 Wanted = FCString::Atoi(*ClassName.RightChop(5));
	if (UArcCouch* Couch = UArcCouch::Get(this)) Couch->bBotsChoose = false;
	switch (Step)
	{
	case 0:
		if (H->NeedsClassChoice()) H->ChooseClass(3);
		if (Players < Wanted) { ++Players; PC->Arc_CouchTest(); Until = FPlatformTime::Seconds() + 0.6; return; }
		Next(1.0);
		break;
	case 1:
		for (int32 i = 0; i < All.Num(); ++i) { if (i > 0) All[i]->ChooseClass((i - 1) % 3); All[i]->bGodMode = true; }
		Check(All.Num() == FMath::Max(1, Wanted), TEXT("tous les joueurs sont la"));
		PC->Arc_Manche(2);
		Next(5.0);
		break;
	case 2: Photo(TEXT("0_compteur")); Next(0.3); break;
	case 3: // a deux : meme loin l'un de l'autre, une seule image les montre
		if (Wanted == 2 && All.Num() == 2 && !bApart)
		{
			bApart = true;
			All[1]->SetActorLocation(All[0]->GetActorLocation() + FVector(0, 1500, 0), false, nullptr, ETeleportType::TeleportPhysics);
			Until = FPlatformTime::Seconds() + 2.5;
			return;
		}
		if (bApart)
		{
			int32 W2 = 0, H2 = 0, Seen = 0;
			PC->GetViewportSize(W2, H2);
			for (const AArcHero* A : All)
			{
				FVector2D S;
				Seen += PC->ProjectWorldLocationToScreen(A->GetActorLocation(), S) && S.X > 0 && S.Y > 0 && S.X < W2 && S.Y < H2;
			}
			Check(Seen == All.Num(), TEXT("une seule image montre tous les joueurs"));
			Photo(TEXT("0_loin"));
		}
		Next(0.3);
		break;
	case 4:
		for (AArcHero* A : All) A->ServerLevelUp();
		HUD->ForcedCard = 0;
		Step = 9;
		Until = FPlatformTime::Seconds() + 1.2;
		break;
	case 8: // puis chacun son tour
	{
		AArcHero* Turn = nullptr;
		for (AArcHero* A : All) if (!Turn && A->GetOffers().Num() > 0) Turn = A;
		if (!Turn) { Check(!W->IsPaused(), TEXT("le jeu reprend quand tous ont choisi")); Step = 50; break; }
		Check(All.Num() == 1 || HUD->MenuIsFor(Turn), FString::Printf(TEXT("les cartes sont celles du joueur %d"), Turn->PlayerSlot + 1));
		Turn->ChooseOffer(0);
		Next(0.9);
		break;
	}
	case 9:
		Photo(*FString::Printf(TEXT("tour%d"), ++Shot)); Step = 8; Until = FPlatformTime::Seconds() + 0.3; break;
	default: Finish(); break;
	}
}

// Chacun son héros, sur le canapé : verrou, choix refusé, changement d'avis, deux choix au même instant.
void AArcEssaiAth::Picks(AArcPlayerController* PC, AArcHero* H)
{
	UWorld* W = GetWorld();
	AArcHUD* HUD = Cast<AArcHUD>(PC->GetHUD());
	TArray<AArcHero*> All;
	for (TActorIterator<AArcHero> It(W); It; ++It) All.Add(*It);
	All.Sort([](const AArcHero& A, const AArcHero& B) { return A.PlayerSlot < B.PlayerSlot; });
	const int32 Wanted = FMath::Clamp(FCString::Atoi(*ClassName.RightChop(5)), 2, 4);
	if (UArcCouch* Couch = UArcCouch::Get(this)) Couch->bBotsPickHero = Couch->bBotsChoose = false;
	const auto Id = [](const AArcHero* A) { return A->NeedsClassChoice() || !A->GetClassDef() ? FName() : A->GetClassDef()->Id; };
	const TArray<FArcClassDef>& Classes = ArcData::Classes();
	switch (Step)
	{
	case 0:
		if (Players < Wanted) { ++Players; PC->Arc_CouchTest(); Until = FPlatformTime::Seconds() + 0.6; return; }
		Next(1.5);
		break;
	case 1:
		Check(All.Num() == Wanted, TEXT("tous les joueurs sont la"));
		if (All.Num() < 2) { Finish(); return; }
		All[0]->ChooseClass(0);
		Next(1.0);
		break;
	case 2:
		Check(HUD->MenuIsFor(All[1]) && HUD->CardTakenBy(0) == All[0], TEXT("la carte du joueur 1 est verrouillee pour le joueur 2"));
		All[1]->ChooseClass(0);
		Check(All[1]->NeedsClassChoice(), TEXT("un heros deja pris est refuse"));
		Photo(TEXT("verrou"));
		Next(0.4);
		break;
	case 3:
		All[0]->ReleaseClass();
		Next(1.0);
		break;
	case 4:
		Check(All[0]->NeedsClassChoice() && HUD->MenuIsFor(All[0]) && !HUD->CardTakenBy(0), TEXT("changer d'avis libere le heros et redonne la main"));
		All[0]->ChooseClass(1);
		All[1]->ChooseClass(1); // la meme image : un seul l'obtient
		Check(Id(All[0]) == Classes[1].Id && All[1]->NeedsClassChoice(), TEXT("au meme instant, le premier l'obtient"));
		for (int32 i = 1; i < All.Num() - 1; ++i) All[i]->ChooseClass(AArcHero::FreeClass(W, 0, All[i]));
		Next(1.2);
		break;
	case 5: Photo(TEXT("dernier")); Next(0.4); break;
	case 6:
	{
		All.Last()->ChooseClass(AArcHero::FreeClass(W, 0, All.Last()));
		TSet<FName> Seen;
		for (const AArcHero* A : All) Seen.Add(Id(A));
		Check(Seen.Num() == All.Num() && !Seen.Contains(FName()), TEXT("tous les heros sont differents"));
		Next(0.6);
		break;
	}
	case 7:
		Check(!W->IsPaused(), TEXT("le jeu commence quand tous ont choisi"));
		Check(!All[0]->CanReleaseClass(), TEXT("plus de changement une fois tous prets"));
		Next(0.1);
		break;
	default: Finish(); break;
	}
}

// Les barres de vie des boss (-ArcEssaiAth=boss) : pour chacun, une photo à l'arrivée, blessé, presque mort, vaincu.
void AArcEssaiAth::Bosses(AArcPlayerController* PC, AArcHero* H)
{
	static const TCHAR* Names[] = { TEXT("pieuvre"), TEXT("micacael"), TEXT("forge"), TEXT("peintre"), TEXT("dragon") };
	if (H->NeedsClassChoice()) { H->ChooseClass(1); H->bGodMode = true; Next(1.0); Step = 0; return; }
	if (H->GetOffers().Num() > 0) { H->ChooseOffer(0); return; } // les niveaux gagnés mettent le jeu en pause
	const int32 Which = Step / 5;
	if (Which >= int32(UE_ARRAY_COUNT(Names))) { Finish(); return; }
	const FString Name = Names[Which];
	const AArcGameState* G = GetWorld()->GetGameState<AArcGameState>();
	AArcCharacterBase* Boss = G ? G->Boss.Get() : nullptr;
	const auto WoundTo = [&](float Pct)
	{
		for (int32 i = 0; i < 200 && Boss && !Boss->IsDead() && Boss->GetHealthPct() > Pct; ++i)
		{
			FArcHit Hit;
			Hit.Damage = Boss->GetMaxHealth() * 0.03f;
			Boss->ReceiveHit(Hit, H);
		}
	};
	switch (Step % 5)
	{
	case 0: PC->Arc_Boss(Name); Next(6.0); break;
	case 1: Check(Boss != nullptr, Name + TEXT(" : le boss est la")); Photo(*(Name + TEXT("_1"))); Next(0.3); break;
	case 2: WoundTo(0.45f); Next(3.0); break;
	case 3: Photo(*(Name + TEXT("_2"))); WoundTo(0.12f); Next(0.9); break;
	default: if (Boss) Boss->Kill(H); Photo(*(Name + TEXT("_3"))); Next(3.0); break;
	}
}

// La page « Interface » et un écran réglé autrement (-ArcEssaiAth=interface). Le fichier de réglages n'est pas touché.
void AArcEssaiAth::Interface(AArcPlayerController* PC, AArcHero* H)
{
	UArcMenu* Menu = UArcMenu::Get(PC);
	if (!Menu) return;
	if (H->NeedsClassChoice()) { ArcAth::Layout() = ArcAth::FLayout(); H->ChooseClass(1); H->bGodMode = true; Next(1.0); Step = 0; return; }
	if (H->GetOffers().Num() > 0) { H->ChooseOffer(0); return; }
	ArcAth::FLayout& L = ArcAth::Layout();
	switch (Step)
	{
	case 0: Menu->OpenInterface(); Next(2.0); break;
	case 1:
		Check(UArcMenu::IsOpen(PC) && Menu->GetPage() == EArcMenuPage::Interface, TEXT("la page Interface s'ouvre"));
		Photo(TEXT("1_page"));
		Next(0.5);
		break;
	case 2:
		// le héros en bas à gauche, les sorts réduits à droite, la carte agrandie, la barre du boss en haut
		L.Of[ArcAth::Heros] = { 0.f, 4000.f, 0.8f };
		L.Of[ArcAth::Sorts] = { 4000.f, 0.f, 0.75f };
		L.Of[ArcAth::Carte] = { 0.f, 0.f, 1.3f };
		L.Of[ArcAth::Boss] = { 0.f, -720.f, 1.2f };
		Next(0.5);
		break;
	case 3: Photo(TEXT("2_page_reglee")); Next(0.5); break;
	case 4: Menu->CloseForTest(); PC->Arc_Boss(TEXT("forge")); Next(6.0); break;
	case 5: Check(!UArcMenu::IsOpen(PC), TEXT("la page se ferme")); Photo(TEXT("3_jeu_regle")); Next(0.5); break;
	case 6: L = ArcAth::FLayout(); Next(3.0); break;
	case 7: Photo(TEXT("4_jeu_par_defaut")); Next(0.5); break;
	default: Finish(); break;
	}
}

// Deux joueurs : l'hôte fait monter l'invité, vérifie la pause, puis choisit lui-même pendant que l'invité attend.
void AArcEssaiAth::Host(AArcPlayerController* PC, AArcHero* H)
{
	UWorld* W = GetWorld();
	AArcHero* Other = nullptr;
	for (TActorIterator<AArcHero> It(W); It; ++It) if (*It != H) Other = *It;
	if (Step > 0 && Step < 5 && !Other) { Check(false, TEXT("invite parti")); Finish(); return; }
	switch (Step)
	{
	case 0:
		if (H->NeedsClassChoice()) H->ChooseClass(0);
		H->bGodMode = true;
		if (Other && !Other->NeedsClassChoice()) Next(1.0);
		break;
	case 1: Other->ServerLevelUp(); Check(W->IsPaused(), TEXT("hote : pause quand l'invite choisit")); Next(1.0); break;
	case 2: Photo(TEXT("coop_hote_attend")); Next(0.1); break;
	case 3:
		if (W->IsPaused()) break;
		Check(!Other->IsChoosing(), TEXT("hote : le jeu reprend quand l'invite a choisi"));
		H->ServerLevelUp();
		Next(5.0);
		break;
	case 4: Check(W->IsPaused(), TEXT("hote : pause pendant son propre choix")); H->ChooseOffer(0); Next(3.0); break;
	case 5: Check(!W->IsPaused(), TEXT("hote : reprise")); Next(0.1); break;
	// la fiche : l'invité la laisse ouverte jusqu'à la limite de temps, puis l'hôte ouvre la sienne et la referme
	case 6: if (!Other || !Other->IsReading()) break; Next(1.0); break;
	case 7: Check(W->IsPaused(), TEXT("hote : pause quand l'invite lit sa fiche")); Photo(TEXT("coop_hote_attend_fiche")); Next(0.1); break;
	case 8:
		if (Frozen == 0.0) Frozen = FPlatformTime::Seconds();
		if (W->IsPaused()) break;
		Check(FPlatformTime::Seconds() - Frozen > 35.0, TEXT("hote : pas avant la limite"));
		Check(!Other->IsReading(), TEXT("hote : le temps ecoule referme la fiche de l'invite"));
		Next(2.0);
		break;
	case 9: Cast<AArcHUD>(PC->GetHUD())->TurnSheet(H, 1); Next(4.0); break;
	case 10: Check(W->IsPaused(), TEXT("hote : pause pendant sa fiche")); Cast<AArcHUD>(PC->GetHUD())->CloseSheet(H); Next(4.0); break;
	case 11: Check(!W->IsPaused(), TEXT("hote : reprise apres sa fiche")); Next(0.1); break;
	default: Finish(); break;
	}
}

void AArcEssaiAth::Guest(AArcPlayerController* PC, AArcHero* H)
{
	UWorld* W = GetWorld();
	bool bOtherChoosing = false, bOtherReading = false;
	for (TActorIterator<AArcHero> It(W); It; ++It)
	{
		if (*It == H) continue;
		bOtherChoosing |= It->IsChoosing();
		bOtherReading |= It->IsReading();
	}
	switch (Step)
	{
	case 0:
		if (Shot == 0)
		{
			if (!AArcHero::ClassTakenBy(W, ArcData::Classes()[0].Id, H)) break; // l'hôte n'a pas encore choisi
			H->ChooseClass(0);
			Shot = 1;
			Until = FPlatformTime::Seconds() + 1.0;
			break;
		}
		Check(H->NeedsClassChoice(), TEXT("invite : le heros de l'hote est refuse"));
		H->ChooseClass(1);
		Next(0.5);
		break;
	case 1: if (H->GetOffers().Num() == 0) break; Next(2.5); break;
	case 2: Check(W->IsPaused(), TEXT("invite : en pause pendant son choix")); Photo(TEXT("coop_invite_choisit")); Next(0.5); break;
	case 3: H->ChooseOffer(0); Next(0.1); break;
	case 4: if (!bOtherChoosing) break; Next(1.5); break;
	case 5: Check(W->IsPaused(), TEXT("invite : en pause pendant le choix de l'hote")); Photo(TEXT("coop_invite_attend")); Next(0.1); break;
	case 6: if (W->IsPaused()) break; Check(!bOtherChoosing, TEXT("invite : reprise")); Next(4.5); break;
	case 7: Cast<AArcHUD>(PC->GetHUD())->TurnSheet(H, 1); Next(3.0); break;
	case 8: Check(W->IsPaused() && H->IsReading(), TEXT("invite : en pause pendant sa fiche")); Photo(TEXT("coop_invite_fiche")); Next(0.1); break;
	case 9:
		if (Cast<AArcHUD>(PC->GetHUD())->IsSheetOpen(H)) break;
		Next(1.0);
		break;
	case 10: Check(!W->IsPaused() && !H->IsReading(), TEXT("invite : sa fiche s'est refermee toute seule, le jeu reprend")); Next(0.1); break;
	case 11: if (!bOtherReading) break; Next(1.0); break;
	case 12: Check(W->IsPaused(), TEXT("invite : en pause pendant la fiche de l'hote")); Photo(TEXT("coop_invite_attend_fiche")); Next(0.1); break;
	case 13: if (W->IsPaused()) break; Check(!bOtherReading, TEXT("invite : reprise apres la fiche de l'hote")); Next(0.2); break;
	default: Finish(); break;
	}
}
