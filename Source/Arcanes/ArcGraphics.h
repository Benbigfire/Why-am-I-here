// Réglages graphiques choisis par le joueur (menu Options, Graphismes). Tant qu'il n'a rien changé, rien n'est touché :
// Unreal garde sa qualité sur PC, et ArcDeck règle la console. Dès qu'il change un réglage, ses choix passent en dernier.
// Dans l'éditeur, rien n'est appliqué : la qualité y appartient à Unreal.
#pragma once

#include "CoreMinimal.h"

struct FArcGraphics
{
	int32 Quality = 3;     // 0 légère, 1 moyenne, 2 haute, 3 maximale
	int32 Resolution = 0;  // 0 automatique : sur PC, celle qu'Unreal choisit selon l'écran ; sur la Deck, elle baisse quand le jeu ralentit. Sinon pourcentage de l'écran
	int32 Shadows = 3;     // 0 aucune, 1 simples, 2 belles, 3 maximales
	bool bRichLight = true; // la lumière rebondit sur les murs (Lumen), coûteux
	int32 MaxFps = 0;      // 0 sans limite
	bool bVSync = false;
	bool bShowFps = false;

	/** Relit les choix enregistrés et les applique. À appeler après ArcDeck. */
	void Load();
	/** Ajuste les autres réglages à une qualité d'ensemble. Sur PC, la résolution reste au joueur. */
	void SetQuality(int32 NewQuality);
	/** Applique et enregistre tout. */
	void Commit() const;
	/** Applique et enregistre la limite d'images et la synchro seules : la qualité et la résolution ne bougent pas. */
	void CommitPace() const;

	static FString QualityName(int32 Level);
	static FString ShadowName(int32 Level);

private:
	void Apply() const;
	void ApplyPace() const;
	void SavePace() const;
	void LogState() const;
};
