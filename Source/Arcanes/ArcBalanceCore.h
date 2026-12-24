// L'équilibre d'une partie : combien d'ennemis par manche, combien d'expérience, à quelle vitesse on monte de niveau.
// Aucune dépendance à Unreal : Outils/ApercuEquilibre joue des tours entières avec ces mêmes règles.
//
// Les valeurs de FTuning ont été choisies par hill climb (voir Outils/ApercuEquilibre/LISEZMOI.md).
#pragma once

#include <algorithm>
#include <cmath>

namespace ArcBalance
{
	/** Trois manches, puis le maître de l'étage. */
	constexpr int RoundsPerFloor = 4;
	constexpr int FightsPerTower = 15;

	struct FTuning
	{
		float FoesFirst = 9.f;      // ennemis à la première manche, pour un héros seul
		float FoesLast = 44.f;      // ennemis à la dernière manche avant le dragon
		float FoesCurve = 0.8f;     // 1 : montée régulière ; plus haut : débuts plus calmes, montée plus tardive
		float MateFirst = 1.75f;    // ennemis de plus par coéquipier, à la première manche
		float MateLast = 3.75f;     // et à la dernière
		float XPFirst = 110.f;      // expérience du niveau 1 au niveau 2
		float XPStep = 80.f;        // ce que chaque niveau demande de plus que le précédent
		float LevelDamage = 0.175f; // dégâts gagnés par niveau
	};
	inline constexpr FTuning Game{};

	/** Rang de la manche parmi les combats (les boss ne comptent pas), de 0 à 1 au sommet ; reste à 1 dans les tours suivantes. */
	inline float Climb(int Round)
	{
		const int Fight = Round - 1 - (Round - 1) / RoundsPerFloor;
		return std::clamp(float(Fight) / (FightsPerTower - 1), 0.f, 1.f);
	}

	inline float FoesAlone(int Round, const FTuning& T = Game)
	{
		return T.FoesFirst + (T.FoesLast - T.FoesFirst) * std::pow(Climb(Round), T.FoesCurve);
	}

	/** Ennemis de la manche, sans l'ogre qui ferme certaines manches. */
	inline int FoeCount(int Round, int Heroes, const FTuning& T = Game)
	{
		const float Mate = T.MateFirst + (T.MateLast - T.MateFirst) * Climb(Round);
		return int(std::lround(FoesAlone(Round, T) + Mate * std::max(0, Heroes - 1)));
	}

	/** Un ogre ferme la dernière manche de chaque étage, et toutes les manches à partir de la septième. */
	inline bool HasOgre(int Round) { return Round % RoundsPerFloor == RoundsPerFloor - 1 || Round >= 7; }

	/** Expérience donnée à chaque héros : les ennemis ajoutés pour les coéquipiers ne font pas monter plus vite. */
	inline float XPFor(int BaseXP, int Round, int Heroes, const FTuning& T = Game)
	{
		return BaseXP * FoesAlone(Round, T) / std::max(1, FoeCount(Round, Heroes, T));
	}

	/** Expérience pour passer de ce niveau au suivant. */
	inline int XPToNext(int Level, const FTuning& T = Game) { return int(std::lround(T.XPFirst + T.XPStep * (Level - 1))); }

	inline float LevelDamage(int Level, const FTuning& T = Game) { return 1.f + T.LevelDamage * (Level - 1); }
}
