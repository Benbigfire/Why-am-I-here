// Améliorations et variantes des sorts, et tirage des trois cartes de niveau.
// Amélioration : le même sort, avec un pouvoir de plus ; elles se cumulent.
// Variante (bVariant) : le sort marche autrement ; une seule par sort.
#pragma once

#include "CoreMinimal.h"
#include "ArcAbilities.h"

namespace ArcUpgrades
{
	/** Améliorations d'une classe, sorts communs compris. */
	TArray<FArcUpgradeDef> For(FName ClassId);

	/** Vrai si cette amélioration peut être proposée à ce héros maintenant. */
	bool CanOffer(const FArcUpgradeDef& U, const TArray<FArcUpgradeDef>& All, const TArray<FName>& Spells, const TArray<FName>& Owned, bool bCoop);

	/** Les cartes d'un niveau ordinaire. New = sorts que le héros ne connaît pas. */
	TArray<FName> Roll(const FArcClassDef& C, const TArray<FName>& Spells, const TArray<FName>& Owned, EArcElement BaseElement, TArray<FName> New, bool bCoop, int32 NumCards = 3);
}
