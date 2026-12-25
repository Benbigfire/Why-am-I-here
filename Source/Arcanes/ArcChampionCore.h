// Les champions : combien par manche, quels ennemis peuvent en être, et leur force.
// Aucune dépendance à Unreal. Les valeurs de FTuning ont été choisies par hill climb, en jouant des tours entières
// avec les cartes, les chemins et le comportement de groupe du jeu.
#pragma once

#include <algorithm>

namespace ArcChampion
{
	enum class EBreed { Gobelin, Squelette, Armure, Ogre };

	struct FTuning
	{
		// vie, en multiple de l'ennemi ordinaire : les frêles en gagnent plus, pour que chaque duel dure à peu près autant
		float Health[4] = { 4.6f, 4.9f, 2.f, 1.3f };
		float Damage = 1.4f;        // tous ses coups
		float SpecialDamage = 1.4f; // son coup spécial, en plus du précédent ; à eux deux, jamais plus du double
		float SpecialEvery = 6.5f;  // secondes entre deux coups spéciaux
		float CountFirst = 0.2f;    // champions par manche, en moyenne, à la deuxième manche
		float CountLast = 3.1f;     // et à la dernière avant le dragon
	};
	inline FTuning Game{}; // ArcReglages y écrit les choix de Benjamin

	constexpr int LastRound = 19;    // dernière manche avant le dragon
	constexpr int OgreFromRound = 9; // un ogre est déjà gros : son champion attend le troisième étage
	constexpr int Worth = 2;         // un champion prend la place de deux ennemis, et rapporte autant d'expérience

	/** Round : l'avancée dans la tour, quatre par étage (ArcBalance::Depth). Champions de la manche. Luck : hasard de 0 à 1. Jamais à la première manche. */
	inline int Count(int Round, float Luck, const FTuning& T = Game)
	{
		if (Round < 2) return 0;
		const float K = std::min(1.f, float(Round - 2) / (LastRound - 2));
		return int(T.CountFirst + (T.CountLast - T.CountFirst) * K + Luck);
	}

	inline bool CanBe(EBreed B, int Round) { return B != EBreed::Ogre || Round >= OgreFromRound; }
}
