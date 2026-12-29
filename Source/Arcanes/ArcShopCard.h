// Où dessiner la fiche d'une relique pour qu'elle ne cache aucun héros, sans aucune dépendance à Unreal :
// se compile et se vérifie avec g++ seul (Outils/ApercuMagasin/fiches.cpp).
#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

namespace ArcShopCard
{
	constexpr float W = 440.f, H = 156.f; // pour un écran de 1080 de haut
	constexpr float Slide = 300.f;        // au plus loin de la place habituelle, au-dessus des sorts du joueur
	constexpr float Gap = 14.f;           // entre la fiche et ce qu'elle évite
	constexpr float Clear = 0.3f;         // opacité du fond quand un héros est tout de même dessous ; le texte reste plein

	struct FSpan { float A, B; };         // de gauche à droite

	/** Longueur cachée par une fiche centrée en X. */
	inline float Hidden(float X, float Half, const std::vector<FSpan>& Busy)
	{
		float Sum = 0.f;
		for (const FSpan& S : Busy) Sum += std::max(0.f, std::min(X + Half, S.B) - std::max(X - Half, S.A));
		return Sum;
	}

	/**
	 * Centre voulu pour la fiche. Home : place habituelle ; Now : place actuelle ; Heroes : ce qu'il ne faut pas cacher ;
	 * Cards : les autres fiches, qu'on ne chevauche jamais. U : échelle de l'écran.
	 * Elle ne bouge que si elle gêne, et ne revient que lorsque sa place est franchement libre : pas de va-et-vient.
	 */
	inline float Place(float Home, float Now, float ScreenW, float U, const std::vector<FSpan>& Heroes, const std::vector<FSpan>& Cards)
	{
		const float Half = W * 0.5f * U, G = Gap * U;
		const float Lo = std::max(Half + G, Home - Slide * U), Hi = std::min(ScreenW - Half - G, Home + Slide * U);
		if (Lo >= Hi) return Home; // vue trop étroite : pas la place de bouger
		auto Fits = [&](float X) { return X >= Lo - 0.5f && X <= Hi + 0.5f && Hidden(X, Half + G * 0.5f, Cards) <= 0.f; };
		if (Hidden(Home, Half + 3.f * G, Heroes) <= 0.f && Fits(Home)) return Home;
		if (Hidden(Now, Half, Heroes) <= 0.f && Fits(Now)) return Now;
		std::vector<float> Tries{ Home, Lo, Hi };
		for (const FSpan& S : Heroes) { Tries.push_back(S.A - Half - G); Tries.push_back(S.B + Half + G); }
		for (const FSpan& S : Cards) { Tries.push_back(S.A - Half - G); Tries.push_back(S.B + Half + G); }
		float Best = Home, Cost = 1e9f;
		for (const float X : Tries)
		{
			if (!Fits(X)) continue;
			const float C = Hidden(X, Half, Heroes) * 10.f + std::fabs(X - Home) + 0.2f * std::fabs(X - Now);
			if (C < Cost) { Cost = C; Best = X; }
		}
		return Best;
	}
}
