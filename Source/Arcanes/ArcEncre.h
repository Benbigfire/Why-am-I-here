#pragma once

#include "CoreMinimal.h"

class UPostProcessComponent;

/**
 * Style « BD avec empreintes » : trait noir, tons francs et ombres hachurées, dessinés sur l'image (Art/source/encre.hlsl, installé par Art/importer_bd.py).
 * arc.BD 1 = ce style, arc.BD 0 = l'ancienne pâte texturée. Le trait et le grain changent tout de suite, les modèles à la prochaine salle construite :
 * pour comparer proprement, lancer le jeu avec -SansBD.
 */
namespace ArcEncre
{
	bool On();
	/** Pose le dessin sur ce réglage d'image. Sans les fichiers importés, ne fait rien. */
	void Attach(UPostProcessComponent* PP);
	/** À chaque image : suit arc.BD et les réglages changés à la console. */
	void Update(UPostProcessComponent* PP);
}
