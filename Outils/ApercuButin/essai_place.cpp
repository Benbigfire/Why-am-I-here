// Essaie la place de l'étiquette (ArcLootPlace.h) sur des scènes tirées au hasard, écran de 1920 x 1080.
#include "ArcLootPlace.h"
#include <cstdio>
#include <random>
using namespace ArcLootPlace;
int main()
{
	std::mt19937 R(4);
	auto F = [&](float A, float B) { return std::uniform_real_distribution<float>(A, B)(R); };
	const float W = 440, H = 114, Gap = 10;
	for (int Heroes : { 1, 2, 4 })
	{
		int Covered = 0, Before = 0, Out = 0;
		const int Tries = 20000;
		for (int k = 0; k < Tries; ++k)
		{
			const float X = F(80, 1840), Y = F(100, 980);
			const FBoxF Item = { X - 62, Y - 60, X + 62, Y + 60 };
			std::vector<FBoxF> B;
			for (int h = 0; h < Heroes; ++h) { const float Hx = X + F(-260, 260), Hy = Y + F(-200, 200); B.push_back({ Hx - 40, Hy - 75, Hx + 40, Hy + 60 }); } // serrés contre l'objet
			const float Cx = X + F(-200, 200), Cy = Y + F(-190, -60);
			B.push_back({ Cx - 65, Cy - 60, Cx + 65, Cy + 45 });
			const FBoxF C = Spot(Choose(-1, Item, W, H, Gap, 1920, 1080, B), Item, W, H, Gap, 1920, 1080);
			Covered += Hidden(C, B) > 0.08f * W * H;
			Before += Hidden(Spot(0, Item, W, H, Gap, 1920, 1080), B) > 0.08f * W * H;
			Out += C.X0 < 0 || C.Y0 < 0 || C.X1 > 1920 || C.Y1 > 1080;
		}
		std::printf("%d heros : cache quelque chose %.1f %% (avant %.1f %%), hors ecran %d\n", Heroes, 100.f * Covered / Tries, 100.f * Before / Tries, Out);
	}
}
