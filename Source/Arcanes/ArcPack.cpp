#include "ArcPack.h"
#include "ArcArena.h"
#include "ArcHero.h"
#include "ArcMonster.h"
#include "ArcPackCore.h"
#include "ArcPinata.h"
#include "EngineUtils.h"
#include "Engine/World.h"

void UArcPack::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UWorld* W = GetWorld();
	if (!W || W->GetNetMode() == NM_Client) return;
	Since += DeltaTime;
	if (Since < 0.1f) return;
	const float Step = Since;
	Since = 0.f;

	TArray<AArcMonster*> Monsters;
	TArray<AArcCharacterBase*> Heroes;
	std::vector<ArcPack::FBody*> Pack;
	std::vector<ArcPack::FPrey> Preys;
	for (TActorIterator<AArcCharacterBase> It(W); It; ++It)
	{
		AArcCharacterBase* C = *It;
		if (C->IsDead() || C->IsOverboard()) continue;
		if (C->GetTeam() == EArcTeam::Heroes)
		{
			const FVector L = C->GetActorLocation();
			const AArcHero* Lured = Cast<AArcHero>(C); // Défi du guerrier
			// Shy : un héros d'abord, à distance presque égale ; Lure : la piñata avant tout le monde
			Preys.push_back({ int(C->GetUniqueID()), AArcArena::Foot(L), C->IsServant() ? 180.f : 0.f, C->IsA<AArcPinata>() ? AArcPinata::LureRange : Lured ? Lured->GetLure() : 0.f });
			Heroes.Add(C);
		}
		else if (AArcMonster* M = Cast<AArcMonster>(C))
		{
			if (!M->FillPack()) continue; // pieuvre, tentacules, dragon : ils ont leur propre façon de faire
			Pack.push_back(&M->Pack);
			Monsters.Add(M);
		}
	}
	if (Pack.empty()) return;

	ArcPack::Plan(Pack, Preys, AArcArena::Plan(), float(W->GetTimeSeconds()), Step);
	for (AArcMonster* M : Monsters)
	{
		AArcCharacterBase* const* Hero = Heroes.FindByPredicate([M](const AArcCharacterBase* H) { return int(H->GetUniqueID()) == M->Pack.Prey; });
		M->ReadPack(Hero ? *Hero : nullptr);
	}
}

TStatId UArcPack::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UArcPack, STATGROUP_Tickables);
}
