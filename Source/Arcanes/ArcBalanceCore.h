// L'équilibre d'une partie : combien d'ennemis par manche, combien d'expérience, à quelle vitesse on monte de niveau.
// Aucune dépendance à Unreal : Outils/ApercuEquilibre joue des tours entières avec ces mêmes règles.
//
// Les valeurs de FTuning ont été choisies par hill climb (voir Outils/ApercuEquilibre/LISEZMOI.md).
#pragma once

#include <algorithm>
#include <cmath>

namespace ArcBalance
{
	/** Quatre salles qui montent, puis le maître de l'étage dans la cinquième. Une manche = une salle. */
	constexpr int RoundsPerFloor = 5;

	/** Les sorts partent 65 % moins souvent (ArcLisible::SpellRate = 0,35) : chacun frappe et soigne d'autant plus fort. Changer les deux ensemble. */
	constexpr float SpellPower = 1.f / 0.35f;

	struct FTuning
	{
		float FoesFirst = 9.f;      // ennemis à la première manche, pour un héros seul
		float FoesLast = 44.f;      // ennemis à la dernière manche avant le dragon
		float FoesCurve = 0.8f;     // 1 : montée régulière ; plus haut : débuts plus calmes, montée plus tardive
		float MateFirst = 1.75f;    // ennemis de plus par coéquipier, à la première manche
		float MateLast = 3.75f;     // et à la dernière
		float RoomShare = 0.45f;    // part d'une ancienne manche dans une salle : Benjamin veut beaucoup moins d'ennemis (0,75 avant)
		float LevelDamage = 0.01f;  // dégâts gagnés par niveau, en plus de la carte
		float LevelLife = 16.f;     // points de vie gagnés par niveau, les mêmes pour toutes les classes : les plus fragiles y gagnent le plus
		float LateHealth = 1.08f;   // vie en plus, par cran de profondeur au-delà de LateFrom : les héros ont alors beaucoup de cartes
		float LateFrom = 10.f;
		float AliveFirst = 10.f;    // ennemis debout en même temps, pour un héros seul, à la première salle
		float AliveLast = 13.f;     // et à la dernière
	};
	inline constexpr FTuning Game{};

	/**
	 * Profondeur dans la tour, sur l'échelle de réglage de toutes les courbes : l'étage F va de 4F-3 (première salle)
	 * à 4F-1 (dernière salle), et 4F est son boss. Elle ne dépend pas du nombre de salles.
	 */
	inline float Depth(int Round, int PerFloor = RoundsPerFloor)
	{
		const int Floor = (Round - 1) / PerFloor, Room = (Round - 1) % PerFloor, Rooms = PerFloor - 1;
		if (Room == Rooms) return 4.f * Floor + 4.f;
		return 4.f * Floor + 1.f + 2.f * Room / std::max(1, Rooms - 1);
	}

	/** 0 à la première salle, 1 à la dernière avant le dragon ; reste à 1 dans les tours suivantes. Les boss ne comptent pas. */
	inline float Climb(float D)
	{
		const float Floor = std::floor((D - 1.f) / 4.f);
		return std::clamp((D - 1.f - Floor) / 14.f, 0.f, 1.f);
	}

	inline float FoesAlone(float D, const FTuning& T = Game) { return T.FoesFirst + (T.FoesLast - T.FoesFirst) * std::pow(Climb(D), T.FoesCurve); }

	/** Ennemis de la salle, sans l'ogre qui ferme certaines salles. */
	inline int FoeCount(int Round, int Heroes, const FTuning& T = Game)
	{
		const float D = Depth(Round), Mate = T.MateFirst + (T.MateLast - T.MateFirst) * Climb(D);
		return int(std::lround(T.RoomShare * (FoesAlone(D, T) + Mate * std::max(0, Heroes - 1))));
	}

	/** Ennemis debout en même temps, au plus : une salle fait environ 450 m2, contre 1 150 pour l'ancien étage (qui en tenait 40). */
	inline int MaxAlive(int Round, int Heroes, const FTuning& T = Game)
	{
		const float Alone = T.AliveFirst + (T.AliveLast - T.AliveFirst) * Climb(Depth(Round));
		return std::min(20, int(std::lround(Alone)) + 2 * std::max(0, Heroes - 1)); // au-delà de 20, une salle est pleine
	}

	/** Ennemis qui arrivent d'un coup, toutes les 3 secondes. */
	inline int Burst(int Heroes) { return std::min(6, 4 + Heroes); }

	/** Un ogre ferme la dernière salle de chaque étage, et toutes les salles à partir du troisième étage. */
	inline bool HasOgre(int Round) { return Round % RoundsPerFloor == RoundsPerFloor - 1 || Round > 2 * RoundsPerFloor; }

	/** Vie en plus vers le haut de la tour. */
	inline float LateHealth(int Round, const FTuning& T = Game) { return std::pow(T.LateHealth, std::max(0.f, Depth(Round) - T.LateFrom)); }

	/** Pour un boss, deux fois moins vite : la plupart des cartes touchent plus d'ennemis à la fois, ce qui n'aide pas contre un seul. */
	inline float BossLate(int Round, const FTuning& T = Game) { return std::sqrt(LateHealth(Round, T)); }

	/** Vie et dégâts des ennemis ordinaires. */
	inline float FoeHealth(int Round, int Heroes, const FTuning& T = Game)
	{
		return (1.f + 0.16f * (Depth(Round) - 1.f)) * (1.f + 0.3f * std::max(0, Heroes - 1)) * LateHealth(Round, T);
	}
	inline float FoeDamage(int Round) { return 1.f + 0.06f * (Depth(Round) - 1.f); }
	inline float BossDamage(int Round) { return 1.f + 0.03f * (Depth(Round) - 1.f); }

	/** Vie max d'un héros, avant les améliorations. Base : la vie de sa classe au niveau 1. */
	inline float HeroLife(float Base, int Level, const FTuning& T = Game) { return Base + T.LevelLife * (Level - 1); }

	inline float LevelDamage(int Level, const FTuning& T = Game) { return 1.f + T.LevelDamage * (Level - 1); }
}
