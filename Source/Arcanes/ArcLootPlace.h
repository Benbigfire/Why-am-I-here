// Où poser l'étiquette d'un objet au sol sans cacher les héros ni le coffre. Sans Unreal : essai dans Outils/ApercuButin/essai_place.cpp.
#pragma once

#include <algorithm>
#include <vector>

namespace ArcLootPlace
{
	struct FBoxF { float X0, Y0, X1, Y1; }; // pixels de l'écran

	inline float Overlap(const FBoxF& A, const FBoxF& B)
	{
		return std::max(0.f, std::min(A.X1, B.X1) - std::max(A.X0, B.X0)) * std::max(0.f, std::min(A.Y1, B.Y1) - std::max(A.Y0, B.Y0));
	}

	inline float Hidden(const FBoxF& Card, const std::vector<FBoxF>& Bodies)
	{
		float Sum = 0.f;
		for (const FBoxF& B : Bodies) Sum += Overlap(Card, B);
		return Sum;
	}

	constexpr int Sides = 7;

	/** Les places possibles autour de l'objet : au-dessus, en haut à droite, en haut à gauche, à droite, à gauche, dessous, plus haut. */
	inline FBoxF Spot(int Side, const FBoxF& Item, float W, float H, float Gap, float ScreenW, float ScreenH)
	{
		const float Mx = (Item.X0 + Item.X1) * 0.5f, My = (Item.Y0 + Item.Y1) * 0.5f;
		float X = Mx - W * 0.5f, Y = Item.Y0 - Gap - H;
		if (Side == 1) X = Mx;
		if (Side == 2) X = Mx - W;
		if (Side == 3) { X = Item.X1 + Gap; Y = My - H * 0.5f; }
		if (Side == 4) { X = Item.X0 - Gap - W; Y = My - H * 0.5f; }
		if (Side == 5) Y = Item.Y1 + Gap;
		if (Side == 6) Y -= H * 1.5f;
		X = std::min(std::max(X, Gap), std::max(Gap, ScreenW - W - Gap));
		Y = std::min(std::max(Y, Gap), std::max(Gap, ScreenH - H - Gap));
		return { X, Y, X + W, Y + H };
	}

	/** La place qui cache le moins. Was : celle d'avant, gardée tant qu'une autre n'est pas nettement meilleure (-1 : aucune). */
	inline int Choose(int Was, const FBoxF& Item, float W, float H, float Gap, float ScreenW, float ScreenH, const std::vector<FBoxF>& Bodies)
	{
		int Best = 0;
		float Least = 1e30f;
		for (int i = 0; i < Sides; ++i)
		{
			const FBoxF C = Spot(i, Item, W, H, Gap, ScreenW, ScreenH);
			const float Cost = Hidden(C, Bodies) + 0.7f * Overlap(C, Item) + W * H * (0.012f * i - (i == Was ? 0.08f : 0.f));
			if (Cost < Least) { Least = Cost; Best = i; }
		}
		return Best;
	}
}
