// Étiquette du butin : le nom, l'effet en une ligne, et ce que l'objet remplace. Une seule par héros, rien pour le reste.
#include "ArcHUD.h"
#include "ArcAbilities.h"
#include "ArcHero.h"
#include "ArcLootPlace.h"
#include "ArcPickup.h"
#include "ArcPlayerController.h"
#include "ArcTypes.h"
#include "Engine/Canvas.h"
#include "EngineUtils.h"
#include <vector>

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
	// tout ce qu'une étiquette ne doit pas cacher
	std::vector<ArcLootPlace::FBoxF> Bodies;
	const auto Body = [&](const FVector& At, float Up, float Down, float Wide)
	{
		const FVector Low = Project(At - FVector(0, 0, Down)), High = Project(At + FVector(0, 0, Up)), Side = Project(At + FVector(0, Wide, 0));
		if (Low.Z <= 0 || High.Z <= 0) return;
		const float Mx = float(Low.X), Half = FMath::Abs(float(Side.X) - Mx);
		Bodies.push_back({ Mx - Half, float(High.Y), Mx + Half, float(Low.Y) });
	};
	for (TActorIterator<AArcHero> It(GetWorld()); It; ++It) if (!It->IsDead()) Body(It->GetActorLocation(), 105.f, 95.f, 60.f);
	for (TActorIterator<AArcPickup> It(GetWorld()); It; ++It) if (It->Kind == EArcPickupKind::Chest) Body(It->GetActorLocation(), It->bOpen ? 130.f : 60.f, 60.f, 90.f);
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
		FLootTag& Tag = LootTags.FindOrAdd(H);
		if (Tag.Item.Get() != Near) { Tag = FLootTag(); Tag.Item = Near; }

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
		// à côté plutôt que sur un héros ou un coffre ; elle glisse d'une place à l'autre
		const ArcLootPlace::FBoxF Item = { float(S.X) - 62.f * U, float(S.Y), float(S.X) + 62.f * U, FMath::Max(float(S.Y) + 40.f * U, float(Project(Near->GetActorLocation() - FVector(0, 0, 55)).Y)) };
		const float Gap = 10.f * U;
		const int32 Was = Tag.Side;
		Tag.Side = ArcLootPlace::Choose(Was, Item, W, Hh, Gap, Canvas->ClipX, Canvas->ClipY, Bodies);
		const ArcLootPlace::FBoxF Up = ArcLootPlace::Spot(0, Item, W, Hh, Gap, Canvas->ClipX, Canvas->ClipY), To = ArcLootPlace::Spot(Tag.Side, Item, W, Hh, Gap, Canvas->ClipX, Canvas->ClipY);
		const FVector2D Goal(To.X0 - Up.X0, To.Y0 - Up.Y0);
		const float Dt = GetWorld()->GetDeltaSeconds();
		Tag.Shift = Was < 0 ? Goal : FMath::Vector2DInterpTo(Tag.Shift, Goal, Dt, 10.f);
		const float Clear = ArcLootPlace::Hidden(To, Bodies) > 0.08f * W * Hh ? 0.55f : 0.94f; // aucune place libre : on voit au travers
		Tag.Fade = Was < 0 ? Clear : FMath::FInterpTo(Tag.Fade, Clear, Dt, 10.f);
		const float X = Up.X0 + float(Tag.Shift.X), Y = Up.Y0 + float(Tag.Shift.Y);
		const float Cx = X + W * 0.5f, Fit = W - 48.f * U;
		Piece(TEXT("fiche"), X, Y, W, Hh, FLinearColor(1, 1, 1, Tag.Fade));
		Say(Def->Name, Cx, Y + 29.f * U, 31.f * U, LootTitle(Def->Color), 0.5f, false, Fit);
		Say(Def->Desc, Cx, Y + 56.f * U, 22.f * U, LootBone, 0.5f, false, Fit, true);
		Say(Last, Cx, Y + 85.f * U, 18.f * U, LootSoft, 0.5f, false, Fit, true);
	}
}
