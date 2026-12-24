// Coups qui arrêtent un geste (stagger) et corps projetés par une explosion (ragdoll simple).
// Aucune dépendance à Unreal : Outils/ApercuChoc vérifie ces règles. Tous les réglages sont ici.
//
//   - un petit ennemi perd son geste au premier coup ; un gros, quand il a encaissé assez, ou sur un coup lourd ;
//   - un héros aussi perd son geste, un instant : la recharge et le coût du sort lui sont rendus ;
//   - un boss a une jauge d'équilibre, sous son nom : la remplir le sonne. Elle se vide si on le laisse souffler, et il partage
//     avec l'étourdissement les 7 secondes d'insensibilité (ArcBalance::BossSteady) ;
//   - personne ne peut être tenu en boucle : après chaque arrêt, Steady secondes de répit.
#pragma once

#include <algorithm>

namespace ArcChoc
{
	struct FRule
	{
		float Need;    // part de la vie à perdre pour perdre l'équilibre (0 : n'importe quel coup)
		float Time;    // durée de l'arrêt (s)
		float Steady;  // répit ensuite (s)
		float Heavy;   // un coup lourd compte autant de fois plus
		float Arming;  // un coup reçu pendant qu'il arme une attaque aussi
		float Hold;    // la jauge attend ce temps sans coup reçu avant de se vider (s)
		float Decay;   // puis perd cette part de la vie par seconde
	};

	constexpr FRule Small{ 0.f, 0.40f, 1.1f, 1.f, 1.f, 1.f, 1.f };
	constexpr FRule Big{ 0.12f, 0.55f, 1.8f, 2.f, 1.5f, 1.5f, 0.10f };
	constexpr FRule Hero{ 0.04f, 0.25f, 2.5f, 1.f, 1.f, 0.6f, 0.20f };
	constexpr FRule Boss{ 0.12f, 1.60f, 7.f, 1.5f, 2.f, 4.f, 0.02f }; // Steady : la valeur de ArcBalance::BossSteady

	constexpr float BigRadius = 42.f;     // à partir de cette carrure, un ennemi est « gros » (armure, ogre, champions)
	constexpr float ParryShare = 0.03f;   // une parade parfaite contre un boss : le quart de sa jauge

	/** L'équilibre d'un personnage. */
	class FPosture
	{
	public:
		/** Un coup direct qui enlève Share de sa vie. Vrai si la jauge est pleine : il ne perd l'équilibre que si l'appelant le peut (Break). */
		bool Hit(double T, float Share, bool bHeavy, bool bArming, const FRule& R)
		{
			Gauge = std::min(R.Need, Left(T, R) + Share * (bHeavy ? R.Heavy : 1.f) * (bArming ? R.Arming : 1.f));
			LastHit = T;
			return Gauge >= R.Need;
		}
		/** Ce qui reste dans la jauge à cet instant. */
		float Left(double T, const FRule& R) const { return std::max(0.f, Gauge - R.Decay * std::max(0.f, float(T - LastHit) - R.Hold)); }
		float Pct(double T, const FRule& R) const { return R.Need > 0.f ? Left(T, R) / R.Need : 0.f; }
		void Empty() { Gauge = 0.f; }

	private:
		float Gauge = 0.f;
		double LastHit = -100.0;
	};

	// ----- Projection -----
	constexpr float BlastMinRadius = 150.f;             // les petits éclats ne soulèvent personne
	constexpr float WallSpeed = 300.f;                  // plus lent que cela, un mur arrête sans faire mal
	constexpr float WallShareMin = 0.04f, WallShareMax = 0.12f; // part de la vie perdue contre un mur
	constexpr float WallBounce = 0.35f, WallSlide = 0.6f, WallHop = 160.f;
	constexpr float DownTime = 0.55f, RiseTime = 0.35f; // au sol, puis il se relève
	constexpr float FlingMax = 3.f;                     // garde-fou : jamais en l'air plus longtemps
	constexpr float FlingSteady = 2.f;                  // debout, il ne peut pas être projeté de nouveau avant ce temps
	constexpr float SlideFriction = 1.2f, SlideBrake = 700.f; // il glisse un peu en retombant

	/** Vitesse horizontale donnée par une explosion : les plus larges poussent plus fort, le centre plus que le bord. */
	inline float BlastSpeed(float Radius, float Dist)
	{
		if (Radius < BlastMinRadius) return 0.f;
		return std::clamp(520.f + 1.1f * Radius, 650.f, 1000.f) * (1.f - 0.35f * std::clamp(Dist / Radius, 0.f, 1.f));
	}
	/** Les gros volent moins loin. */
	inline float Weight(float BodyRadius) { return std::clamp(36.f / std::max(1.f, BodyRadius), 0.5f, 1.1f); }
	inline float Lift(float Speed) { return std::min(420.f, 0.45f * Speed); }
	inline float WallShare(float Speed) { return std::clamp(WallShareMax * Speed / 900.f, WallShareMin, WallShareMax); }
}
