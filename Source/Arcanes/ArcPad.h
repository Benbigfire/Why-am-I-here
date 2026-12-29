// Boutons à l'écran selon la manette : A B X Y pour une Xbox, croix, rond, carré et triangle pour une PlayStation.
// Chaque manette est reconnue à part : en couch coop, chacun voit les siens. Si la détection se trompe, deux façons de choisir :
// menu Options, « Boutons de manette » (arc.Boutons), ou Y / triangle sur l'écran « Qui joue ? » pour sa seule manette.
#pragma once

#include "CoreMinimal.h"

class AArcPlayerController;

namespace ArcPad
{
	/** Une manette vient de servir. À appeler pendant l'entrée : c'est là qu'Unreal sait d'où elle vient. */
	void Seen(FInputDeviceId Pad);

	bool IsPlayStation(FInputDeviceId Pad);
	/** Pour ce qui s'adresse à tout le monde : la dernière manette utilisée, ou à défaut celle qui est branchée. */
	bool IsLastPlayStation();
	/** Ce joueur, d'après sa manette. */
	bool IsPlayStation(const AArcPlayerController* PC);

	/** L'autre jeu de boutons pour cette manette, jusqu'à la fin de la partie. */
	void Flip(FInputDeviceId Pad);

	/** Réglage du menu : 0 automatique, 1 Xbox, 2 PlayStation. */
	int32 GetChoice();
	void SetChoice(int32 Choice);
	const TCHAR* ChoiceName(int32 Choice);

	/** Pour AArcHUD::Key. Les noms sont ceux de la Xbox : A, B, X, Y, LB, RB, LT, RT, Start, Vue. */
	FString Key(bool bPlayStation, const TCHAR* Xbox);
	FString Key(const AArcPlayerController* PC, const TCHAR* Xbox);
	/** Pour une phrase : « Croix », « L1 », « Options »... */
	FString Word(bool bPlayStation, const TCHAR* Xbox);

	/** Si Key a rendu un bouton dessiné : son image (T_Ath_...) et son nom. */
	bool Symbol(const FString& Label, const TCHAR*& OutPiece, const TCHAR*& OutName);
}
