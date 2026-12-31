// Confort de jeu, côté Unreal : garder les réglages du joueur, faire vibrer sa manette, récompenser les combos.
// Les règles et les valeurs sont dans ArcConfortCore.h ; la page du menu dans ArcMenu.cpp (Options, Confort).
#pragma once

#include "CoreMinimal.h"
#include "ArcConfortCore.h"
#include "ArcTypes.h"

class AArcCharacterBase;
class AArcPlayerController;

namespace ArcConfort
{
	/** Fichier de réglages du joueur, section Arc.Confort. */
	void Load();
	void Save();
	/** Après un changement : la couleur du danger suit. */
	void Apply();

	inline FLinearColor Color(const FRgb& C) { return FLinearColor(C.R, C.G, C.B); }

	EEl Of(EArcElement E);
	/** Vibration chez ce joueur, s'il tient une manette. */
	void Buzz(AArcPlayerController* PC, EBuzz What);

	/** La touche du clavier de cet emplacement (0 : attaque, 1 à 3 : sorts, 4 : relique), et celle de la compétence de classe. */
	const TCHAR* KeyOf(int32 Slot);
	const TCHAR* GuardKey();

	/** Storm : foudre sur un ennemi mouillé. Oil : huile et feu. Ice : gel. Shatter : un ennemi gelé brisé. */
	enum class ECombo : uint8 { Storm, Oil, Ice, Shatter };
	/** Serveur : ce coup vient de déclencher un combo. Ne compte que si c'est un sort d'un héros. */
	void Combo(AArcCharacterBase* Source, ECombo Kind);
}
