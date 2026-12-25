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

	/** Après un étourdissement, un gel ou une danse, un boss y résiste pendant ce temps (s) : Benjamin veut 5 à 7 secondes, pour qu'on ne répète pas les mêmes sorts. */
	inline float BossSteady = 7.f;

	/**
	 * Force des coups d'un boss, selon l'étage dans la tour (0 à 4) : Benjamin veut 2 à 3 fois plus, sauf la pieuvre, le tout premier, trop forte pour lui : 30 % de moins.
	 * La forge et Vorgath frappaient déjà le plus fort : 2 fois, pour qu'aucun coup ne tue d'un seul coup un héros en pleine vie.
	 * Elle passe par DamageMul, une seule fois : ne pas la remettre dans les dégâts d'un coup, ReceiveHit l'applique déjà.
	 */
	inline float Might[5] = { 0.7f, 2.5f, 2.f, 2.5f, 2.f };
	inline float BossMight(int Kind) { return Might[std::clamp(Kind, 0, 4)]; }

	/** Vie de chaque boss pour un héros seul, étage par étage. Étage 4 : ses toiles ont la leur (Peintre, dans ArcBossCore.h), que BossLife ne fait que multiplier. */
	inline float Lives[5] = { 8400.f, 8400.f, 13600.f, 1.f, 24600.f };
	/** Augmente quand la vie, la force ou la résistance d'un boss est réglée : celui qui combat déjà se met à jour. */
	inline int BossVersion = 0;
	inline float LifePerMate = 0.45f, LifePerTower = 0.6f; // en plus par joueur, et à chaque nouvelle tour
	inline float BossLife(int Kind, int Heroes, int Tower)
	{
		return Lives[std::clamp(Kind, 0, 4)] * (1.f + LifePerMate * std::max(0, Heroes - 1)) * (1.f + LifePerTower * Tower);
	}
	inline int BossMinions = 4;            // gobelins qui l'accompagnent, plus un par héros
	inline float BossHold = 0.4f;          // un boss reste étourdi, gelé ou dansant cette part de la durée normale

	/** Part des dégâts qu'un boss ne reçoit pas ; les toiles du peintre résistent davantage. Rien pour la pieuvre. */
	inline float BossArmor[5] = { 0.f, 0.15f, 0.15f, 0.15f, 0.15f }, CanvasArmor = 0.27f;

	/**
	 * Les coups de boss qui tombent ensemble sur un héros (poing et bombes, marteau et lave) ne s'additionnent pas : pendant BlowWindow
	 * secondes après le premier, il ne perd que ce que le plus fort enlève. L'effet de chaque coup (poussée, poison) reste.
	 */
	constexpr float BlowWindow = 0.35f; // moins que les coups à répétition : tourbillon 0,4 s, lave 0,5 s
	struct FBlows
	{
		double Start = -10.0;
		float Taken = 0.f;
		float Keep(double Now, float Amount)
		{
			if (Now - Start > BlowWindow) { Start = Now; Taken = 0.f; }
			const float Rest = std::max(0.f, Amount - Taken);
			Taken += Rest;
			return Rest;
		}
	};

	struct FTuning
	{
		float FoesFirst = 9.f;      // ennemis à la première manche, pour un héros seul
		float FoesLast = 44.f;      // ennemis à la dernière manche avant le dragon
		float FoesCurve = 0.8f;     // 1 : montée régulière ; plus haut : débuts plus calmes, montée plus tardive
		float MateFirst = 1.75f;    // ennemis de plus par coéquipier, à la première manche
		float MateLast = 3.75f;     // et à la dernière
		float RoomShare = 0.45f;    // part d'une ancienne manche dans une salle : Benjamin veut beaucoup moins d'ennemis (0,75 avant)
		float LevelDamage = 0.06f;  // dégâts gagnés par niveau, en plus de la carte (qui ne vaut qu'environ 3 %)
		float LevelLife = 18.f;     // points de vie gagnés par niveau, les mêmes pour toutes les classes : les plus fragiles y gagnent le plus
		float AliveFirst = 10.f;    // ennemis debout en même temps, pour un héros seul, à la première salle
		float AliveLast = 13.f;     // et à la dernière
	};
	inline FTuning Game{}; // ArcReglages y écrit les choix de Benjamin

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

	/** Vie et dégâts des ennemis ordinaires. */
	inline float FoeHealth(int Round, int Heroes)
	{
		return (1.f + 0.16f * (Depth(Round) - 1.f)) * (1.f + 0.3f * std::max(0, Heroes - 1));
	}
	inline float FoeDamage(int Round) { return 1.f + 0.06f * (Depth(Round) - 1.f); }
	inline float BossDamage(int Round) { return 1.f + 0.03f * (Depth(Round) - 1.f); }

	/** Vie max d'un héros, avant les améliorations. Base : la vie de sa classe au niveau 1. */
	inline float HeroLife(float Base, int Level, const FTuning& T = Game) { return Base + T.LevelLife * (Level - 1); }

	inline float LevelDamage(int Level, const FTuning& T = Game) { return 1.f + T.LevelDamage * (Level - 1); }
}
