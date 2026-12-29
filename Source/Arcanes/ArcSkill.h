// La compétence de classe : LT à la manette, S, clic molette ou bouton latéral à la souris.
// Pour en donner une à une classe : une ligne dans la table d'ArcSkill.cpp. Une classe sans compétence garde sa relique sur LT.
#pragma once

#include "CoreMinimal.h"

class AArcHero;

namespace ArcSkill
{
	bool Has(const AArcHero& H);
	/** Chez le joueur : la touche est enfoncée, puis relâchée. */
	void Press(AArcHero& H);
	void Release(AArcHero& H);
}
