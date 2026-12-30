#pragma once

#include "CoreMinimal.h"

class UPostProcessComponent;

/**
 * Style « BD avec empreintes » : trait noir, tons francs et ombres hachurées, dessinés sur l'image (Art/source/encre.hlsl, installé par Art/importer_bd.py).
 * Lancer le jeu avec -SansBD = l'ancienne pâte texturée. À la console, arc.BD 0 enlève le trait tout de suite, mais les modèles et leur matière ne changent
 * qu'à la prochaine salle construite : pour comparer proprement, prendre -SansBD.
 */
namespace ArcEncre
{
	bool On();
	/** Pose le dessin sur ce réglage d'image. Sans les fichiers importés, ne fait rien. */
	void Attach(UPostProcessComponent* PP);
	/** À chaque image : suit arc.BD et les réglages changés à la console. */
	void Update(UPostProcessComponent* PP);
}
