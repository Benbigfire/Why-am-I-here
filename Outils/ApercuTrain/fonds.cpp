// L'arrière-plan et ce que le train soulève : aucun saut d'une image à l'autre, chaque couche moins vite que celle de devant, rien qui cache un combat.
//   g++ -O2 -std=c++17 -I../../Source/Arcanes fonds.cpp -o /tmp/fonds && /tmp/fonds
#include "ArcTrainCore.h"
#include <cstdio>
#include <initializer_list>
using namespace ArcTrain;
int main()
{
	int Bad = 0;
	const double Dt = Speed * 1.5 / 60.0;
	for (int i = 0; i < NumFonds; ++i)
	{
		double Worst = 0, Low = 1e9, High = -1e9;
		float Was = FondAt(i, 0.0, 0.f);
		for (double D = Dt; D < 2.2 * Loop * Tile; D += Dt)
		{
			const float U = FondAt(i, D, 300.f * float(std::sin(D / 9000.0)));
			double Step = U - Was; Step -= std::floor(Step + 0.5); Was = U;
			const double V = Step * Fonds[i].Long * 60.0 / 100.0; // m/s à l'endroit de l'image
			Worst = std::fmax(Worst, std::fabs(V)); Low = std::fmin(Low, V); High = std::fmax(High, V);
		}
		const double Far = (Fonds[i].X + 2100.0) / 100.0, Turn = Worst / Far * 57.3;
		printf("%-14s %5.1f a %5.1f m/s, au plus %4.1f degres/s a l'image\n", Fonds[i].Image, Low, High, Turn);
		if (i && (Fonds[i].X >= Fonds[i - 1].X || Fonds[i].Rate <= Fonds[i - 1].Rate)) { ++Bad; puts("  ordre des couches"); }
		if (Turn > 30.0) { ++Bad; puts("  saut"); }
	}
	float Top = -1e9f, Near = 1e9f, Under = 1e9f;
	for (double D = 0; D < 40 * Tile; D += 137.0) for (float F : { -HalfLong, -1200.f, 2700.f, HalfLong })
	{
		for (int i = 0; i < NumDust; ++i) { const FPuff P = Dust(i, D, F, 1.5f); Top = std::fmax(Top, P.Z + 90.f * P.Scale); if (std::fabs(P.X) < HalfWide) ++Bad; }
		for (int i = 0; i < NumGrit; ++i) { const FPuff P = Grit(i, D, F, 1.5f); Top = std::fmax(Top, P.Z + 45.f * P.Scale); if (std::fabs(P.X) < HalfWide) ++Bad; }
		for (int i = 0; i < NumPlume; ++i) { const FPuff P = Plume(i, D, F, 1.f); if (P.Scale > 0.3f && PipeY - P.Y > 3000.f) { Near = std::fmin(Near, P.X - 90.f * P.Scale); Under = std::fmin(Under, P.Z - 90.f * P.Scale); } }
	}
	printf("poussiere et cailloux : au plus haut %.0f cm (plancher a 0) ; fumee : a %.0f cm du milieu au plus pres, %.0f cm au plus bas\n", Top, Near, Under);
	if (Top > 25.f || Near < HalfWide + 40.f) ++Bad;
	printf("%d defaut(s)\n", Bad);
	return Bad;
}
