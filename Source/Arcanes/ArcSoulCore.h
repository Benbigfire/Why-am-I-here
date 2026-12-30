// État « soûl » : réglages et calculs, sans Unreal (vérifiés par Outils/VerifBagarre).
// Un héros soûl : l'image tangue un peu, tout doucement, sans jamais tourner. Un ennemi soûl : il marche de travers et rate des coups.
#pragma once

#include <cmath>

namespace ArcSoul
{
	inline float HeroTime = 10.f;    // s : une bière, une bouteille reçue
	inline float HeroMax = 15.f;     // s : boire encore ne monte pas plus haut
	inline float Forever = 3600.f;   // s : un client déjà soûl, pour toute la bagarre
	inline float Sway = 12.f;        // cm vus à 20 m : environ 16 pixels en 1080p
	inline float FadeIn = 1.2f;      // s : l'image se met à tanguer peu à peu
	inline float FadeOut = 1.5f;
	inline float Miss = 0.45f;       // part des coups ratés par un ennemi
	inline float Stumble = 0.7f;     // s : il trébuche après un coup raté
	inline float Veer = 32.f;        // degrés : sa marche en zigzag
	inline float HicMin = 3.f, HicMax = 5.5f; // s entre deux « Hic ! »

	struct FSway { float X = 0.f, Y = 0.f; };

	/** Décalage de l'image, en cm vus à 20 m. K : force de 0 à 1 (fondu, option du joueur, héros). Lent et régulier, sans aucun à-coup. */
	inline FSway SwayAt(double T, float K)
	{
		return { float(std::sin(T * 6.2831853 / 3.6)) * Sway * K, float(std::sin(T * 6.2831853 / 2.6 + 0.9)) * Sway * 0.45f * K };
	}

	/** Fondu : W va vers 1 quand il est soûl, vers 0 ensuite. */
	inline float Fade(float W, bool bDrunk, float Dt)
	{
		const float N = W + Dt * (bDrunk ? 1.f / FadeIn : -1.f / FadeOut);
		return N < 0.f ? 0.f : N > 1.f ? 1.f : N;
	}

	/** Écart de sa marche, en degrés. Seed : pour que deux clients ne titubent pas ensemble. */
	inline float VeerAt(double T, float Seed, float Clumsy)
	{
		return Veer * Clumsy * float(0.65 * std::sin(T * 2.1 + Seed) + 0.35 * std::sin(T * 3.7 + Seed * 2.3));
	}

	/** Roll : un tirage de 0 à 1. */
	inline bool Misses(float Roll, float Clumsy) { return Roll < Miss * Clumsy; }

	/** Option du joueur : 0 normal, 1 léger, 2 coupé. */
	inline float ScreenChoice(int Choice) { return Choice == 2 ? 0.f : Choice == 1 ? 0.4f : 1.f; }
}
