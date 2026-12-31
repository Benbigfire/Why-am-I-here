// Essai du passage entre la tour et le désert (-ArcEssaiAth=entremonde) : aspiré, sans rien, première arme, désert, reprise, sorts rendus.
// Il a son propre fichier de sauvegarde (UArcSave::File) : la partie du joueur n'est jamais touchée.
#include "ArcEssaiAth.h"
#include "ArcAbilities.h"
#include "ArcArena.h"
#include "ArcEntremonde.h"
#include "ArcForge.h"
#include "ArcGameMode.h"
#include "ArcGameState.h"
#include "ArcHero.h"
#include "ArcOuest.h"
#include "ArcOuestCore.h"
#include "ArcPlayerController.h"
#include "ArcSave.h"
#include "ArcTable.h"
#include "ArcVoie.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"

void AArcEssaiAth::Between(AArcPlayerController* PC, AArcHero* H)
{
	using ArcEntremonde::EStep;
	UWorld* W = GetWorld();
	AArcGameMode* GM = W->GetAuthGameMode<AArcGameMode>();
	if (!GM) return;
	AArcEntremonde* E = AArcEntremonde::Get(W);
	const auto At = [E](EStep S) { return E && E->GetStep() == S; };
	const auto Spells = [H]() { int32 N = 0; for (int32 i = 1; i <= ArcData::MaxSpells; ++i) if (H->Kit.Abilities.IsValidIndex(i) && !H->Kit.Abilities[i].Id.IsNone()) ++N; return N; };
	const auto Seen = [PC, H]()
	{
		int32 Wide = 0, Tall = 0;
		FVector2D S;
		PC->GetViewportSize(Wide, Tall);
		return PC->ProjectWorldLocationToScreen(H->GetActorLocation(), S) && S.X > 0 && S.Y > 0 && S.X < Wide && S.Y < Tall;
	};
	const auto Put = [H](const ArcEntremonde::FVec& P) { H->TeleportTo(FVector(P.X, P.Y, H->GetActorLocation().Z), H->GetActorRotation()); };

	switch (Step)
	{
	case 0:
		UArcSave::bInTests = true;
		IFileManager::Get().Delete(*UArcSave::File());
		IFileManager::Get().Delete(*UArcSave::Backup());
		H->ChooseClass(0);
		H->bGodMode = true;
		Next(1.5);
		break;
	case 1:
		Trio = Spells();
		GM->HandleDebug(PC, TEXT("entremonde"), FString(), FVector::ZeroVector);
		Next(3.4);
		break;
	case 2:
		Check(At(EStep::Aspire) && AArcEntremonde::IsWatching(W) && Seen(), TEXT("aspire : la scene joue, le heros est a l'image"));
		Photo(TEXT("1_aspire"));
		Next(6.0);
		break;
	case 3:
		// trois passages : la spirale, puis la nuit au bout, puis la riviere
		if (Shot == 0)
		{
			Check(At(EStep::Waves) && AArcArena::IsEntremonde() && Seen(), TEXT("dans la spirale"));
			Check(H->bRaw && H->bBare && Spells() == 0, TEXT("a nu : ni arme ni sort"));
			Photo(TEXT("2_spirale"));
			Shot = 1;
			Until = FPlatformTime::Seconds() + 5.5;
			return;
		}
		Shot = 0;
		Photo(TEXT("2_spirale_fin"));
		Next(0.5);
		break;
	case 4:
		if (Shot == 0)
		{
			if (At(EStep::Waves)) E->Skip();
			Shot = 1;
			Until = FPlatformTime::Seconds() + 4.0;
			return;
		}
		if (Shot == 1)
		{
			Check(At(EStep::Drift) && Seen(), TEXT("il flotte au-dessus de la riviere de nuit"));
			Photo(TEXT("3_nuit"));
			Shot = 2;
			Until = FPlatformTime::Seconds() + 0.5;
			return;
		}
		Shot = 0;
		Check(UArcSave::Read(Kept) && Kept.Place == AArcEntremonde::Place() && Kept.Floor == 1 && Kept.Awake == 0, TEXT("le passage est sauvegarde"));
		if (E) E->Skip();
		Next(2.2);
		break;
	case 5:
		// il s'endort en flottant et reve couche : le joueur ne commande pas encore
		Check(At(EStep::Dream) && AArcEntremonde::IsWatching(W) && Seen(), TEXT("couche sur le galet, le joueur ne commande pas"));
		Photo(TEXT("4_couche"));
		Next(2.0);
		break;
	case 6: Next(0.02); break;
	case 7: Next(0.02); break;
	case 8:
		Check(At(EStep::Dream) && Seen(), TEXT("le reve"));
		Photo(TEXT("5_reve_vase"));
		Next(9.0);
		break;
	case 9:
		Photo(TEXT("5_reve_pont"));
		Next(4.2);
		break;
	case 10:
		Photo(TEXT("5_reve_arme"));
		Next(0.5);
		break;
	case 11:
		// les paupieres a mi-course, puis il se leve : une seule fois
		if (At(EStep::Dream) && E->GetEyes() > 0.6f) { Until = FPlatformTime::Seconds() + 0.02; return; }
		if (Shot == 0) { Photo(TEXT("5_paupieres")); Shot = 1; Until = FPlatformTime::Seconds() + 2.4; return; }
		if (Shot == 1) { Check(At(EStep::Rise) && AArcEntremonde::IsWatching(W) && Seen(), TEXT("il se leve")); Photo(TEXT("6_lever")); Shot = 2; Until = FPlatformTime::Seconds() + 3.0; return; }
		Shot = 0;
		Check(At(EStep::Gather) && !AArcEntremonde::IsWatching(W) && FMath::Abs(H->GetFeetZ()) < 20.f, TEXT("il est debout, le joueur commande"));
		Next(0.1);
		break;
	case 12:
		Check(At(EStep::Gather), TEXT("la pate est la"));
		Photo(TEXT("6_recolte"));
		Crates = 0;
		Next(0.5);
		break;
	case 13:
		// d'une boule a l'autre
		if (At(EStep::Gather) && Crates < ArcEntremonde::PickCount) { Put(ArcEntremonde::PickPlace(Crates++)); Until = FPlatformTime::Seconds() + 0.5; return; }
		Check(At(EStep::Table) && E->GetPicked() == ArcEntremonde::PickCount, TEXT("cinq boules ramassees, la table arrive"));
		Photo(TEXT("7_table"));
		Next(0.5);
		break;
	case 14:
		Put(ArcEntremonde::FVec{ ArcEntremonde::TablePlace.X - 150.f, 0.f, 0.f });
		Next(1.0);
		break;
	case 15:
	{
		// trois passages : il compose, il presse, on regarde sa main
		UArcTable* Table = UArcTable::Get(this);
		if (Shot == 0)
		{
			Check(UArcTable::IsOpen(W) && W->IsPaused(), TEXT("la table s'ouvre d'elle-meme, le jeu attend"));
			// une épée, étirée
			Check(Table->Edit().Shape(ArcTable::Epee, ArcTable::Orange), TEXT("une epee reconnue"));
			Shot = 1;
			Until = FPlatformTime::Seconds() + 0.8;
			return;
		}
		if (Shot == 1)
		{
			Photo(TEXT("8_table_ouverte"));
			Shot = 2;
			Until = FPlatformTime::Seconds() + 0.5;
			return;
		}
		if (Shot == 2)
		{
			Table->Answer(Table->Edit().Do(ArcTable::EAct::Press));
			Check(!UArcTable::IsOpen(W) && !W->IsPaused(), TEXT("pressee : le jeu reprend"));
			Shot = 3;
			Until = FPlatformTime::Seconds() + 0.7;
			return;
		}
		Shot = 0;
		Check(E && H->bRaw && !H->bBare && H->GetForge()->IsWorn(), TEXT("il a sa premiere arme"));
		Photo(TEXT("8_arme"));
		Next(3.0);
		break;
	}
	case 16:
	{
		// l'envol : une photo par etape, au temps meme du moment ; puis l'arrivee
		static const float When[] = { 3.5f, 5.5f, 8.f, 10.5f, 13.f };
		if (Shot < 5)
		{
			if (!At(EStep::Lift) || E->GetTime() < When[Shot]) { if (!E || At(EStep::Fall)) Shot = 5; Until = FPlatformTime::Seconds() + 0.05; return; }
			if (Shot == 0) Check(Seen(), TEXT("il flotte, les couleurs arrivent"));
			Photo(*FString::Printf(TEXT("9_couleurs_%d"), Shot + 1));
			++Shot;
			Until = FPlatformTime::Seconds() + 0.3;
			return;
		}
		if (Shot == 5)
		{
			if (!At(EStep::Fall) || E->GetTime() < 5.4f) { if (!E) { Check(false, TEXT("l'arrivee n'a pas eu lieu")); Shot = 6; } Until = FPlatformTime::Seconds() + 0.05; return; }
			Check(AArcArena::IsOuest(), TEXT("le vrai desert, le pot dans les nuages"));
			Photo(TEXT("10_pot"));
			Shot = 6;
			Until = FPlatformTime::Seconds() + 5.0;
			return;
		}
		Shot = 0;
		Next(0.5);
		break;
	}
	case 17:
		Check(!E && AArcArena::IsOuest() && ArcOuest::Gap(AArcArena::Plan().Quarters[ArcOuest::Desert].Box, float(H->GetActorLocation().X), float(H->GetActorLocation().Y)) <= 0.f, TEXT("il est dans le desert"));
		Check(FMath::Abs(H->GetFeetZ() - AArcArena::FloorHeight(H->GetActorLocation())) < 20.f && !H->bRaw && !H->bBare && H->GetForge()->IsWorn() && Spells() == 0, TEXT("debout, arme, sans aucun sort"));
		Photo(TEXT("11_desert"));
		Next(1.0);
		break;
	case 18:
		Check(UArcSave::Read(Kept) && UArcOuest::QuarterOf(Kept.Place) == ArcOuest::Desert && Kept.Awake == 0, TEXT("le desert est sauvegarde, sans les sorts"));
		Check(!H->WakeSpell().IsEmpty() && (Trio <= 1 || Spells() == 1), TEXT("un sort revient"));
		if (Trio > 1)
		{
			H->CampReward();
			Check(Spells() == 2, TEXT("un camp nettoye rend un sort"));
		}
		for (int32 i = 0; i < ArcData::MaxSpells; ++i) H->WakeSpell();
		Check(H->GetSpellsAwake() == -1 && Spells() == Trio, TEXT("puis tous"));
		{
			// l'arbre : un point gagné l'ouvre, on le finit, et le grand pouvoir part
			H->CampReward();
			H->OfferPending();
			Check(H->IsTreeOpen() && H->GetTree().Points == 1 && H->GetOffers().Num() == 0, TEXT("un niveau dans l'Ouest ouvre l'arbre"));
			H->DebugTree(8);
			for (int32 i = 0; i < 40 && H->GetTree().Main() != ArcArbre::Brasier; ++i)
			{
				if (!H->GetSwapIn().IsNone()) H->ChooseNode(i % ArcData::MaxSpells);
				else for (int32 k = 0; k < ArcArbre::Tiles; ++k) if (k != 4) H->ChooseNode(ArcArbre::Brasier * ArcArbre::Tiles + k);
			}
			for (int32 k = 0; k < ArcArbre::Tiles; ++k) H->ChooseNode(ArcArbre::Brasier * ArcArbre::Tiles + k);
			Check(H->GetTree().Done[ArcArbre::Brasier] == ArcArbre::Steps && H->GetTree().Fork[ArcArbre::Brasier] == 0, TEXT("le brasier est fini"));
			Check(H->GetUpgrades().Contains(FName(TEXT("eclats_feu"))) && !H->GetUpgrades().Contains(FName(TEXT("sol_ardent"))), TEXT("une seule des deux ameliorations"));
			H->ChooseForMe();
			Check(!H->IsTreeOpen() && Spells() == ArcData::MaxSpells, TEXT("trois sorts en main, l'arbre se referme"));
			Trio = Spells(); // l'arbre a pu en donner un de plus : c'est ce compte qu'il doit retrouver
			Check(H->GetVoie()->IsFull() && H->GetVoie()->Unleash() && H->GetVoie()->IsOn(), TEXT("le volcan part"));
		}
		GM->HandleDebug(PC, TEXT("entremonde"), FString(), FVector::ZeroVector);
		Next(8.0);
		break;
	case 19:
		Check(At(EStep::Waves) && UArcSave::Read(Kept) && Kept.Place == AArcEntremonde::Place(), TEXT("on y retourne par le menu Debug"));
		Kept.TreePoints = FMath::Max(1, Kept.TreePoints); // un point pas encore place : la reprise ne doit pas l'attendre
		Check(UArcSave::Write(Kept) && GM->ResumeRun(), TEXT("la partie se reprend au milieu du passage, avec un point d'arbre a placer"));
		Next(2.0);
		break;
	case 20:
		Check(At(EStep::Waves) && AArcArena::IsEntremonde() && !H->NeedsClassChoice() && H->bRaw && Spells() == 0, TEXT("il recommence a la spirale, avec le meme heros"));
		GM->HandleDebug(PC, TEXT("etage"), FString(), FVector::ZeroVector);
		Next(2.0);
		break;
	case 21:
		Check(!E && !AArcArena::IsEntremonde() && !H->bRaw && !H->bBare && Spells() == Trio, TEXT("retour a la tour : tout est rendu"));
		IFileManager::Get().Delete(*UArcSave::File());
		IFileManager::Get().Delete(*UArcSave::Backup());
		Finish();
		break;
	default: break;
	}
}
