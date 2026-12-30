// La sortie par une fenêtre de la voiture des voyageurs : passe-t-il l'appui sans le traverser, et finit-il suspendu au bord du toit ?
//   g++ -std=c++17 -I../../Source/Arcanes fenetre.cpp -o /tmp/fenetre && /tmp/fenetre
#include "ArcRideCore.h"
#include "ArcTrainCore.h"
#include <cstdio>
int main()
{
	using namespace ArcTrain;
	int Bad = 0;
	const float EdgeX = -HalfWide - ArcRide::HangOut, EdgeZ = RoofZ - ArcRide::HangLow, Sill = 0.72f * Metre;
	float Last = WindowX, Low = 1e9f;
	for (float T = 0.f; T <= ArcRide::High.Fly + 0.001f; T += 0.01f)
	{
		const ArcRide::FOut O = ArcRide::FromWindow(T);
		const float X = WindowX + (EdgeX - WindowX) * O.Out, Z = BenchZ + (EdgeZ - BenchZ) * O.Rise + O.Lob;
		if (X > Last + 0.01f) ++Bad;
		Last = X;
		if (X < -HalfWide + 45.f && X > -HalfWide - 15.f) Low = std::fmin(Low, Z); // au-dessus de l'appui
	}
	printf("pieds au-dessus de l'appui : %.0f cm pour un appui a %.0f\n", Low, Sill);
	if (Low < Sill - 12.f) { puts("il traverse l'appui"); ++Bad; } // le bas du manteau est souple
	if (std::fabs(Last - EdgeX) > 1.f) { puts("il n'arrive pas au bord"); ++Bad; }
	for (int i = 0; i < NumWindows; ++i)
	{
		const float Y = WindowY(i);
		if (CarAt(Y) != CoachCar - 1) { puts("une fenetre hors de la voiture"); ++Bad; }
		for (const FRise& R : Rises) if (R.X < 0.f && Y > std::fmin(R.TopY, R.Foot()) - 60.f && Y < std::fmax(R.TopY, R.Foot()) + 60.f) { puts("une rampe devant une fenetre"); ++Bad; }
	}
	const ArcRide::FStep S = ArcRide::ToWindow(ArcRide::WindowWalk);
	if (S.Walk < 1.f || S.Step < 1.f) { puts("il n'arrive pas a la fenetre"); ++Bad; }
	puts(Bad ? "DEFAUTS" : "tout est bon");
	return Bad;
}
