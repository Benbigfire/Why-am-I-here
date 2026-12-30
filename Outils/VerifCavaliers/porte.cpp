// La petite porte du wagon-prison : on en sort de plain-pied, sur un endroit libre, sans saut brusque.
//   g++ -std=c++17 -I../../Source/Arcanes porte.cpp ../../Source/Arcanes/ArcMapCore.cpp -o /tmp/porte && /tmp/porte
#include "ArcMapCore.h"
#include "ArcRideCore.h"
#include "ArcTrainCore.h"
#include <cstdio>
using namespace ArcTrain;
int main()
{
	ArcMap::FMap M; ArcMap::Generate(M, 1, ArcMap::TrainFloor); int Bad = 0;
	const bool bIn = CarAt(ExitIn) == ExitCar - 1 && ExitIn < Front(ExitCar), bFree = M.Free(ExitX, ExitOut, 42, 0.f), bFlat = std::fabs(M.FloorAt(ExitX, ExitOut, 0.f)) < 1.f;
	bool bRamp = false; for (const FRise& R : Rises) bRamp |= std::fabs(R.X - ExitX) < RampHalf + 60.f && ExitOut > std::fmin(R.TopY, R.Foot()) - 40.f && ExitOut < std::fmax(R.TopY, R.Foot()) + 40.f;
	float Was = ExitIn, Fast = 0.f;
	for (float T = 0.f; T <= ArcRide::DoorTime + 0.01f; T += 1 / 60.f) { const float Y = ExitIn + (ExitOut - ExitIn) * ArcRide::FromDoor(T); Fast = std::fmax(Fast, (Y - Was) * 60.f); if (Y < Was - .01f || (T < ArcRide::DoorSwing * .9f && Y > Front(ExitCar) - 40.f)) ++Bad; Was = Y; }
	Bad += !bIn + !bFree + !bFlat + bRamp + (std::fabs(Was - ExitOut) > 2.f) + (Fast > 900.f);
	printf("depart dedans %d, arrivee libre %d, a plat %d, rampe devant %d, vitesse max %.0f cm/s : %d defaut(s)\n", bIn, bFree, bFlat, bRamp, Fast, Bad); return Bad;
}
