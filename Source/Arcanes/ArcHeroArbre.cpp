// L'arbre de compétences chez le héros : les points, les sorts qu'on y apprend, ceux qu'on met de côté.
// Les règles : ArcArbreCore.h. L'écran : ArcHUDArbre.cpp. Ce que font les passifs et les grands pouvoirs : ArcVoie.
#include "ArcArena.h"
#include "ArcAbilities.h"
#include "ArcCouch.h"
#include "ArcGameMode.h"
#include "ArcGameState.h"
#include "ArcHero.h"
#include "ArcRules.h"
#include "ArcSave.h"
#include "ArcVoie.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"

namespace
{
	const FLinearColor TreeGold(1.f, 0.85f, 0.4f);
	FName TreeId(int32 V, int32 Tile) { return FName(UTF8_TO_TCHAR(ArcArbre::Voie(V).Node[Tile].Id)); }
}

bool AArcHero::UsesTree() const
{
	if (!HasAuthority() || !bClassChosen || GetNetMode() != NM_Standalone) return false;
	const AGameStateBase* GS = GetWorld()->GetGameState();
	const UArcCouch* Couch = UArcCouch::Get(this);
	return (!GS || GS->PlayerArray.Num() <= 1) && !(Couch && Couch->IsActive()) && (AArcArena::IsOuest() || Tree.Any());
}

ArcArbre::FOwned AArcHero::GetOwned() const
{
	ArcArbre::FOwned O;
	for (int32 V = 0; V < ArcArbre::NumVoies; ++V)
	{
		for (int32 k = 0; k < 2; ++k) O.Spell[V][k] = Spells.Contains(TreeId(V, k * 2)) || Bench.Contains(TreeId(V, k * 2));
	}
	return O;
}

bool AArcHero::OpenTree()
{
	const AArcGameState* GS = ArcRules::GS(this);
	if (!UsesTree() || bTreeOpen || bDead || Offers.Num() > 0 || IsBareHanded()) return false;
	if (!GS || GS->Phase == EArcPhase::Fight || GS->Phase == EArcPhase::Boss) return false; // jamais de choix pendant un combat
	bTreeOpen = true;
	bTreeAuto = false;
	bTreeNews = false;
	SwapIn = NAME_None;
	OffersChanged();
	return true;
}

void AArcHero::CloseTree()
{
	if (!bTreeOpen) return;
	if (!SwapIn.IsNone())
	{
		SwapIn = NAME_None; // d'abord un pas en arrière : le sort reste en réserve
		if (!bTreeAuto || Tree.Points > 0) return;
	}
	bTreeOpen = false;
	OffersChanged();
}

void AArcHero::GivePoint()
{
	if (!UsesTree()) { ++PendingLevels; return; }
	++Tree.Points;
	bTreeNews = true;
}

void AArcHero::FindSpell()
{
	if (!HasAuthority()) return;
	const FString Back = WakeSpell();
	if (Back.IsEmpty()) { GivePoint(); return; }
	if (AArcGameState* GS = ArcRules::GS(this)) GS->MulticastText(GetActorLocation() + FVector(0, 0, 220.f), Back + TEXT(" revient !"), TreeGold, true);
}

void AArcHero::CampReward()
{
	if (!HasAuthority()) return;
	if (SpellsAwake >= 0) FindSpell();
	else if (++CampsDone % 2 == 1) ServerLevelUp(false);
}

bool AArcHero::OfferTree()
{
	if (!bTreeNews || !UsesTree() || bTreeOpen) return false;
	if (!Tree.AnyTake(GetOwned()))
	{
		SpendRest();
		return false;
	}
	if (!OpenTree()) return true; // un combat, ou autre chose à l'écran : plus tard
	bTreeAuto = true;
	return true;
}

void AArcHero::SpendRest()
{
	// l'arbre est fini : les points de trop redeviennent des cartes ordinaires
	bTreeNews = false;
	PendingLevels += Tree.Points;
	Tree.Points = 0;
}

void AArcHero::PutSpell(FName Id, int32 At)
{
	if (!Spells.IsValidIndex(At) || Spells.Contains(Id)) return;
	const FName Old = Spells[At];
	Spells[At] = Id;
	Bench.Remove(Id);
	Bench.AddUnique(Old);
	if (SpellsAwake >= 0 && At >= SpellsAwake)
	{
		// il prend la place d'un sort qui dormait encore : il est éveillé tout de suite, devant les autres
		Spells.Swap(At, SpellsAwake);
		At = SpellsAwake++;
		if (SpellsAwake >= Spells.Num()) SpellsAwake = -1;
	}
	if (ReadyAt.IsValidIndex(1 + At)) SetReady(1 + At, 0.0);
}

void AArcHero::ChooseNode(int32 Index)
{
	if (!bTreeOpen || Index < 0) return;
	if (Index == ArcArbre::Leave) { CloseTree(); return; }
	FString Said;
	if (!SwapIn.IsNone())
	{
		if (!Spells.IsValidIndex(Index)) return;
		const FArcAbility* A = ArcData::FindSpell(ClassId, SwapIn);
		if (A) Said = A->Name;
		PutSpell(SwapIn, Index);
		SwapIn = NAME_None;
	}
	else if (Index >= ArcArbre::NumNodes)
	{
		if (!Bench.IsValidIndex(Index - ArcArbre::NumNodes)) return;
		SwapIn = Bench[Index - ArcArbre::NumNodes]; // un sort en réserve : à la place duquel ?
		return;
	}
	else
	{
		const int32 V = Index / ArcArbre::Tiles, Tile = Index % ArcArbre::Tiles, Step = ArcArbre::StepOf(Tile);
		const ArcArbre::FNode& N = ArcArbre::Voie(V).Node[Tile];
		const FName Id = TreeId(V, Tile);
		if (N.Kind == ArcArbre::Sort && Bench.Contains(Id)) { SwapIn = Id; return; }
		if (!Tree.Take(V, Step, ArcArbre::ForkOf(Tile), GetOwned())) return;
		if (N.Kind == ArcArbre::Sort)
		{
			if (const FArcAbility* A = ArcData::FindSpell(ClassId, Id)) Said = A->Name;
			if (Spells.Num() < ArcData::MaxSpells)
			{
				FArcOffer O;
				O.Type = EArcOffer::Spell;
				O.Id = Id;
				TakeOffer(O.Pack());
			}
			else
			{
				Bench.AddUnique(Id); // sa main est pleine : il choisit quel sort laisse sa place
				SwapIn = Id;
			}
		}
		else if (N.Kind == ArcArbre::Choix)
		{
			const FArcUpgradeDef* D = ArcData::FindUpgrade(ClassId, Id);
			if (D) Said = D->Name;
			// il l'avait déjà par une carte de la tour : le sort frappe plus fort à la place
			if (D && Upgrades.Contains(Id)) Upgrades.Add(FName(*(TEXT("degats.") + D->For.ToString())));
			else if (D) Upgrades.Add(Id);
		}
		else Said = UTF8_TO_TCHAR(N.Name);
	}
	RebuildKit();
	if (AArcGameMode* GM = AArcArena::IsOuest() ? GetWorld()->GetAuthGameMode<AArcGameMode>() : nullptr) GM->TouchWest();
	if (!SwapIn.IsNone()) return;
	if (AArcGameState* GS = Said.IsEmpty() ? nullptr : ArcRules::GS(this)) GS->MulticastText(GetActorLocation() + FVector(0, 0, 220.f), Said, TreeGold, true);
	if (Tree.Points > 0 && !Tree.AnyTake(GetOwned()))
	{
		SpendRest();
		bTreeOpen = false;
		RollNext();
	}
	else if (bTreeAuto && Tree.Points == 0) bTreeOpen = false; // il s'était ouvert tout seul, il se referme tout seul
	OffersChanged();
}

void AArcHero::DebugTree(int32 Points)
{
	if (!UsesTree()) return;
	Tree.Points += Points;
	Voie->FillUp();
	OpenTree();
}

void AArcHero::ForgetTree()
{
	Tree = ArcArbre::FTree();
	Bench.Reset();
	SwapIn = NAME_None;
	bTreeOpen = bTreeNews = bTreeAuto = false;
	Voie->Reset();
}

void AArcHero::StoreTree(FArcSavedRun& Run) const
{
	Run.TreeDone.Reset();
	Run.TreeFork.Reset();
	for (int32 V = 0; V < ArcArbre::NumVoies; ++V)
	{
		Run.TreeDone.Add(Tree.Done[V]);
		Run.TreeFork.Add(Tree.Fork[V]);
	}
	Run.TreePoints = Tree.Points;
	Run.Bench = Bench;
}

void AArcHero::RestoreTree(const FArcSavedRun& Run)
{
	ForgetTree();
	for (int32 V = 0; V < ArcArbre::NumVoies; ++V)
	{
		if (Run.TreeDone.IsValidIndex(V)) Tree.Done[V] = Run.TreeDone[V];
		if (Run.TreeFork.IsValidIndex(V)) Tree.Fork[V] = Run.TreeFork[V];
	}
	Tree.Points = Run.TreePoints;
	Tree.Mend();
	for (const FName& Id : Run.Bench) if (!Spells.Contains(Id) && ArcData::FindSpell(ClassId, Id)) Bench.AddUnique(Id);
	bTreeNews = Tree.Points > 0; // il n'avait pas encore choisi
}
