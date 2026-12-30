// Entre la tour et le désert (ArcEntremonde.h) : le début, le changement d'étage, et l'arrivée dans l'Ouest.
#include "ArcGameMode.h"
#include "ArcArena.h"
#include "ArcEntremonde.h"
#include "ArcGameState.h"
#include "ArcHero.h"
#include "ArcMapCore.h"
#include "ArcOuestCore.h"
#include "ArcTypes.h"

bool AArcGameMode::StartEntremonde(bool bInside)
{
	AArcGameState* G = GS();
	const TArray<AArcHero*> All = Heroes();
	const FLinearColor Pink(1.f, 0.6f, 0.78f);
	if (!G || AArcEntremonde::Get(GetWorld())) return false;
	if (!IsSolo() || All.Num() != 1)
	{
		G->MulticastFeed(TEXT("Ce passage se joue seul, hors ligne"), Pink);
		return false;
	}
	if (All[0]->NeedsClassChoice())
	{
		G->MulticastFeed(TEXT("Choisissez d'abord votre héros"), Pink);
		return false;
	}
	if (All[0]->IsDead()) return false;
	if (!All[0]->IsSettled())
	{
		G->MulticastFeed(TEXT("Choisissez d'abord votre carte"), Pink); // ici, rien d'autre ne s'affiche que le passage
		return false;
	}
	return AArcEntremonde::Begin(All[0], bInside ? AArcEntremonde::EStep::Waves : AArcEntremonde::EStep::Aspire) != nullptr;
}

void AArcGameMode::EnterEntremonde()
{
	AArcGameState* G = GS();
	if (!G) return;
	if (G->Floor < ArcMap::TrainFloor) TrainReturn = G->Floor;
	GoToFloor(ArcMap::EntremondeFloor);
	bSavePending = false; // la partie s'écrit d'ici même (StoreRun, avec le nom de ce lieu)
	NextPhase = 0.0;
	G->PhaseEnd = 0.0;
	for (AArcHero* H : Heroes()) H->SetSpellsAwake(0); // Benjamin, 30 décembre : ils reviennent peu à peu, dans l'Ouest
}

void AArcGameMode::LeaveEntremonde()
{
	GoToOuest(ArcOuest::Desert);
}
