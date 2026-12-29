// Ouverture du coffre au trésor : une pose pour chaque instant, sans Unreal, pour que l'aperçu (Outils/ApercuButin) montre
// exactement les gestes du jeu. Il s'écrase, se retient un instant, puis le couvercle saute et l'or déborde.
#pragma once

#include <algorithm>
#include <cmath>

namespace ArcCoffre
{
	constexpr float Pop = 0.24f;      // le couvercle part : bruit de bois, lumière
	constexpr float Loot = 0.42f;     // les objets sortent
	constexpr float Leave = 5.5f;     // vide, il commence à s'effacer
	constexpr float Gone = 6.f;       // il n'est plus là
	constexpr float Flight = 0.72f;   // vol d'un objet, du coffre jusqu'au sol
	constexpr float Jump = 1800.f * Flight / 2.f; // vitesse verticale au départ, pour la gravité de AArcPickup

	struct FPose
	{
		float Lid = 0.f;    // degrés, 0 = fermé
		float Hop = 0.f;    // cm au-dessus du sol
		float Wide = 1.f;   // largeur
		float High = 1.f;   // hauteur
		float Roll = 0.f;   // degrés
		float Glow = 0.f;   // 0 à 1 : éclat de l'or
	};

	inline float Sat(float X) { return std::min(1.f, std::max(0.f, X)); }
	inline float Smooth(float X) { X = Sat(X); return X * X * (3.f - 2.f * X); }

	/** Fermé : un petit sursaut toutes les 4 secondes, le temps que quelqu'un vienne. */
	inline FPose Closed(float Age)
	{
		FPose P;
		const float T = std::fmod(Age + 2.f, 4.f);
		if (T > 0.5f) return P;
		const float K = std::sin(T / 0.5f * 3.14159f);
		P.Roll = 2.5f * K * std::sin(T * 50.f);
		P.Lid = 5.f * K * std::fabs(std::sin(T * 25.f));
		P.Glow = 0.4f * K;
		return P;
	}

	/** T : secondes depuis l'ouverture. */
	inline FPose Opening(float T)
	{
		FPose P;
		if (T < Pop)
		{
			const float K = Smooth(T / Pop);
			P.High = 1.f - 0.2f * K;
			P.Wide = 1.f + 0.1f * K;
			P.Roll = 2.f * K * std::sin(T * 70.f);
			return P;
		}
		const float A = T - Pop;
		const float Spring = std::exp(-A * 10.f) * std::cos(A * 22.f); // il dépasse, revient, se pose
		P.Lid = 108.f * (1.f - Spring);
		P.High = 1.f - 0.2f * Spring;
		P.Wide = 1.f + 0.1f * Spring;
		P.Hop = A < 0.3f ? 24.f * std::sin(A / 0.3f * 3.14159f) : 0.f;
		P.Glow = 0.25f + 0.75f * std::exp(-A * 2.2f);
		if (T > Leave)
		{
			const float K = Smooth((T - Leave) / (Gone - Leave));
			P.High *= 1.f - K;
			P.Wide *= 1.f - 0.6f * K;
			P.Glow *= 1.f - K;
		}
		return P;
	}
}
