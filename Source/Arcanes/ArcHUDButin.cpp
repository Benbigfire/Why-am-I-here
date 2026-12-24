// Étiquette du butin : le nom, l'effet en une ligne, et ce que l'objet remplace. Une seule par héros, rien pour le reste.
#include "ArcHUD.h"
#include "ArcAbilities.h"
#include "ArcHero.h"
#include "ArcPickup.h"
#include "ArcPlayerController.h"
#include "ArcTypes.h"
#include "Engine/Canvas.h"
#include "EngineUtils.h"

namespace
{
	const FLinearColor LootBone(1.f, 0.93f, 0.8f), LootSoft(0.72f, 0.66f, 0.6f);

	/** Assez claire pour se lire sur la plaque sombre, sans perdre sa teinte. */
	FLinearColor LootTitle(const FLinearColor& C)
	{
		const float Top = FMath::Max3(C.R, C.G, C.B);
		return FMath::Lerp(C / FMath::Max(0.01f, Top), FLinearColor::White, 0.28f);
	}
}

void AArcHUD::DrawLoot(const TArray<AArcHero*>& Heroes, bool bCouch)
{
	TArray<const AArcPickup*> Told;
	for (const AArcHero* H : Heroes)
	{
		if (!H || H->IsDead()) continue;
		const AArcPickup* Near = nullptr;
		float Best = 420.f;
		for (TActorIterator<AArcPickup> It(GetWorld()); It; ++It)
		{
			if (It->Kind != EArcPickupKind::Item) continue;
			const float D = FVector::Dist(H->GetActorLocation(), It->GetActorLocation());
			if (D < Best) { Best = D; Near = *It; }
		}
		const FArcItemDef* Def = Near ? ArcData::FindItem(Near->ItemId) : nullptr;
		if (!Def || Told.Contains(Near)) continue;
		Told.Add(Near);

		FVector S;
		if (!ToView(Near->GetActorLocation() + FVector(0, 0, Def->bBossOnly ? 180.f : 145.f), S, 90.f * U)) continue;

		// dernière ligne : sa touche et son chiffre pour un pouvoir, puis ce qu'on perdrait
		FString Last;
		if (Near->IsOwnedBy(*H)) Last = TEXT("Tu l'as déjà");
		else
		{
			if (Def->Slot == EArcItemSlot::Relic)
			{
				const AArcPlayerController* PC = Cast<AArcPlayerController>(H->GetController());
				const FArcKit K = ArcData::BuildKit(H->GetClassDef() ? H->GetClassDef()->Id : NAME_None, {}, {}, { Def->Id });
				const FString N = K.Abilities.IsValidIndex(ArcData::RelicSlot) ? ArcData::Numbers(K.Abilities[ArcData::RelicSlot], H->ShownDamageScale()) : FString();
				Last = FString::Printf(TEXT("Touche %s"), bCouch || (PC && PC->IsUsingGamepad()) ? TEXT("LB") : TEXT("D")) + (N.IsEmpty() ? FString() : TEXT(" : ") + N);
			}
			for (const FName& Id : H->GetEquipped())
			{
				const FArcItemDef* Old = ArcData::FindItem(Id);
				if (Old && Old->Slot == Def->Slot) Last += (Last.IsEmpty() ? TEXT("Remplace : ") : TEXT(". Remplace : ")) + Old->Name;
			}
		}

		const float W = 440.f * U, Hh = (Last.IsEmpty() ? 86.f : 114.f) * U;
		const float X = FMath::Clamp(float(S.X) - W * 0.5f, 10.f * U, FMath::Max(10.f * U, Canvas->ClipX - W - 10.f * U));
		const float Y = FMath::Max(10.f * U, float(S.Y) - Hh);
		const float Cx = X + W * 0.5f, Fit = W - 48.f * U;
		Piece(TEXT("fiche"), X, Y, W, Hh, FLinearColor(1, 1, 1, 0.94f));
		Say(Def->Name, Cx, Y + 29.f * U, 31.f * U, LootTitle(Def->Color), 0.5f, false, Fit);
		Say(Def->Desc, Cx, Y + 56.f * U, 22.f * U, LootBone, 0.5f, false, Fit, true);
		Say(Last, Cx, Y + 85.f * U, 18.f * U, LootSoft, 0.5f, false, Fit, true);
	}
}
