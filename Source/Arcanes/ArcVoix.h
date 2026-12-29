// Qui fait quel bruit, et quand : les attaques des héros, celles des monstres et des boss, leurs pas et leurs voix.
// Les sons eux-mêmes sont dans Art/sons ; ArcSound les joue par leur nom.
//
// Ajouter un boss : une ligne par attaque dans ArcVoix::Act, son entrée et sa mort dans Live et DeathCue. Rien à appeler ailleurs :
// tout part de Anim->ServerPlay(action, secondes avant les dégâts), déjà répliqué chez tous les joueurs.
#pragma once

#include "CoreMinimal.h"
#include "ArcMonsterAnimCore.h"

class AArcCharacterBase;
class AArcHero;
class AArcMonster;
struct FArcAbility;
enum class EArcMonsterAct : uint8;
enum class EArcMonsterKind : uint8;

namespace ArcVoix
{
	/** Ce qu'un monstre a déjà dit (local à chaque machine). */
	struct FState
	{
		bool bMet = false;
		ArcMAnim::EBoss Mood = ArcMAnim::EBoss::Normal;
		float Walked = 0.f;
		float NextWords = 5.f;
	};

	/** Un héros lâche son sort ou son coup. */
	void Release(const AArcHero& Hero, const FArcAbility& A);

	/** Un monstre arme une attaque : un son tout de suite, un autre quand elle frappe, dans HitIn secondes. */
	void Act(const AArcMonster& M, EArcMonsterAct Which, float HitIn);

	/** À chaque pas d'animation : entrée en scène, changements de phase, pas lourds, marmonnements. */
	void Live(const AArcMonster& M, FState& S, ArcMAnim::EBoss Mood, float Dt);

	/** Quelqu'un vient de perdre de la vie (hors brûlure et poison). */
	void Hurt(const AArcCharacterBase* Victim, const FVector& At, float Amount);

	/** Le dernier son d'un monstre. */
	const TCHAR* DeathCue(EArcMonsterKind Kind);
}
