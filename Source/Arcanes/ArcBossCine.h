// La présentation d'un boss de la tour quand on entre dans sa salle : il se montre, il dit sa phrase, son nom et son surnom s'écrivent.
// Les textes se changent dans Content/Arc/Textes/boss.txt. Les plans : Present, dans ArcCineCore.h ; la taille et le geste de chacun : ArcBossCineCore.h.
#pragma once

#include "CoreMinimal.h"

class AArcMonster;

namespace ArcBossCine
{
	/** Serveur. Kind : AArcArena::Theme(étage).Kind. Le boss doit déjà être posé ; il attend, et les héros aussi, jusqu'à la fin. */
	void Show(AArcMonster& Boss, int32 Kind);
}
