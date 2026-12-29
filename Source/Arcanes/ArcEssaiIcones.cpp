// Essai : chaque amélioration et variante sur sa vraie carte, trois par trois, avec sa propre icône.
#include "ArcEssaiAth.h"
#include "ArcAbilities.h"
#include "ArcHero.h"
#include "ArcHUD.h"
#include "ArcPlayerController.h"
#include "Engine/Texture2D.h"

void AArcEssaiAth::Icons(AArcPlayerController* PC, AArcHero* H)
{
	// les sorts communs reviennent dans chaque classe : une seule fois chacun
	struct FEntry { FName Class; const FArcUpgradeDef* Def; };
	TArray<FEntry> All;
	TSet<FName> Seen;
	for (const FArcClassDef& C : ArcData::Classes())
	{
		for (const FArcUpgradeDef& D : C.Upgrades)
		{
			bool bKnown = false;
			Seen.Add(D.Id, &bKnown);
			if (!bKnown) All.Add({ C.Id, &D });
		}
	}
	if (AArcHUD* HUD = Cast<AArcHUD>(PC->GetHUD())) HUD->ForcedCard = INDEX_NONE;
	switch (Step)
	{
	case 0:
		if (H->NeedsClassChoice()) H->ChooseClass(0);
		H->bGodMode = true;
		for (const FEntry& E : All)
		{
			const FString N = TEXT("T_Amel_") + E.Def->Id.ToString();
			if (!LoadObject<UTexture2D>(nullptr, *FString::Printf(TEXT("/Game/Arc/Icones/%s.%s"), *N, *N))) Check(false, TEXT("icone absente : ") + N);
		}
		Check(All.Num() == 51, FString::Printf(TEXT("%d ameliorations"), All.Num()));
		Next(1.0);
		break;
	case 1:
	{
		if (!All.IsValidIndex(Trio)) { Finish(); break; }
		const FName Class = All[Trio].Class;
		TArray<FName> Spells, Offers;
		for (int32 N = 0; N < 3 && All.IsValidIndex(Trio) && All[Trio].Class == Class; ++N, ++Trio) // jamais deux classes ensemble
		{
			Spells.AddUnique(All[Trio].Def->For);
			Offers.Add(All[Trio].Def->Id);
		}
		H->SetClass(Class);
		H->Kit = ArcData::BuildKit(Class, Spells, {}, {});
		H->Offers = Offers;
		H->OffersChanged();
		for (int32 i = 0; i < Offers.Num(); ++i)
		{
			const FArcCard Card = H->DescribeOffer(i);
			Check(Card.Icon == FName(*(TEXT("T_Amel_") + Offers[i].ToString())) && Card.AboutIcon != Card.Icon, TEXT("carte ") + Card.Name);
		}
		Next(0.8);
		break;
	}
	case 2:
		Photo(*FString::Printf(TEXT("%02d"), ++Shot));
		Step = 1;
		Until = FPlatformTime::Seconds() + 0.25;
		break;
	default: Finish(); break;
	}
}