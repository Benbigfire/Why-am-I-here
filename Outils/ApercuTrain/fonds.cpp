// L'arrière-plan et ce que le train soulève : aucun saut d'une image à l'autre, chaque couche moins vite que celle de devant, rien qui cache un combat.
//   g++ -O2 -std=c++17 -I../../Source/Arcanes fonds.cpp -o /tmp/fonds && /tmp/fonds
#include "ArcTrainCore.h"
#include <cstdio>
#include <initializer_list>
#include <vector>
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
		if (i && i != NumRings && ((i < NumRings ? Rings[i].At >= Rings[i - 1].At : Fonds[i].X >= Fonds[i - 1].X) || Fonds[i].Rate <= Fonds[i - 1].Rate)) { ++Bad; puts("  ordre des couches"); }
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
	// les bouts du paysage : la brume est pleine avant le dernier morceau de terre, où que l'on soit sur une dalle, et nulle dans un combat
	for (const FReach& R : { ReachFar, ReachLight })
	{
		const float Front = R.Front() - VeilEdge, Rear = R.Rear() - VeilEdge;
		float Least = 1.f;
		for (double At = 0; At < 3 * Tile; At += 7.0)
		{
			const double First = std::floor(At / Tile + 0.5) - R.Behind;
			Least = std::fmin(Least, std::fmin(Veil(float((First - 0.5) * Tile - At), Front, Rear), Veil(float((First + R.Slots - 0.5) * Tile - At), Front, Rear)));
		}
		printf("%d dalles : terre jusqu'a %.0f m devant, %.0f m derriere ; brume au bout %.2f, a 120 m %.2f\n", R.Slots, R.Front() / 100.f, R.Rear() / 100.f, Least, Veil(12000.f, Front, Rear));
		if (Least < 1.f || Veil(12000.f, Front, Rear) > 0.f || Veil(-12000.f, Front, Rear) > 0.f || R.Slots > MaxSlots) ++Bad;
	}
	// rien ne naît ni ne meurt d'un coup dans les rangées : d'une image à l'autre, la taille change à peine
	float Jump = 0.f;
	for (int k = 0; k < 4; ++k)
	{
		const int Num = k == 0 ? NumPlumeWide : k == 1 ? NumPlume : k == 2 ? NumDust : NumGrit, Lane = k == 2 ? 2 : 1; // la poussière a deux rangées mêlées
		const double Rate = k < 2 ? 1.0 : k == 2 ? 0.85 : 0.93, Gone = Speed / 60.0;
		std::vector<FPuff> Was, Now(Num);
		for (double D = 0; D < 6 * Tile; D += Gone, Was = Now)
		{
			for (int i = 0; i < Num; ++i) Now[i] = k < 2 ? Plume(i, D, 0.f, 1.f, Num) : k == 2 ? Dust(i, D, 0.f, 1.f) : Grit(i, D, 0.f, 1.f);
			for (int i = 0; i < Num && !Was.empty(); ++i) // la même bouffée, une image plus tard, a reculé ; elle a pu changer de rang. Absente : sa taille compte pour zéro
			{
				float S = 0.f;
				for (int j : { i - Lane, i }) if (j >= 0 && std::fabs(Now[j].Y + Rate * Gone - Was[i].Y) < 2.0) S = Now[j].Scale;
				Jump = std::fmax(Jump, std::fabs(S - Was[i].Scale));
			}
		}
	}
	printf("plus grand saut de taille d'une image a l'autre : %.2f\n", Jump);
	if (Jump > 0.3f) ++Bad; // la plus vive : une bouffée qui sort de la cheminée, en 11 images
	printf("%d defaut(s)\n", Bad);
	return Bad;
}
