// Donne à voyage.py les mesures d'ArcTrainCore.h, pour ne rien recopier.  g++ -std=c++17 -I../../Source/Arcanes mesures.cpp -o /tmp/mesures ; /tmp/mesures distance(dalles) focus(cm)
#include "ArcTrainCore.h"
#include <cstdio>
#include <cstdlib>
int main(int C, char** V)
{
	using namespace ArcTrain;
	const double N0 = C > 1 ? atof(V[1]) : 0; const float F = C > 2 ? float(atof(V[2])) : 0.f, W = Bend(N0 * Tile);
	printf("moi %f %f %f %f %f %f %f %f\n", HalfLong, HalfWide, W, Heading(N0 * Tile), TenderY, LocoY, BendFrom, VaultY);
	printf("levier %f %f %f %f\n", LeverX, LeverY, LeverZ, VaultX);
	for (const FCar& K : Train) printf("wagon %s %f %f %f %d %f\n", K.Model, K.Rear, K.Long, K.Top, K.bDeck, AlongCurve(W, K.Rear + K.Long / 2, F, BendFrom));
	for (const FRise& R : Rises) printf("rampe %s %f %f %f %f %f\n", R.Model, R.X, R.TopY - R.Dir * R.Long / 2, R.Z0, R.Dir, R.TopY);
	const long long A = (long long)std::floor(N0 + F / Tile + 0.5);
	for (long long N = A - 5; N < A + 6; ++N) printf("dalle %lld %d %d %d\n", N, Canyon(N), Ledge(N), int(ZoneOf(N)));
	for (const FLandmark& L : Landmarks) printf("repere %d %s %f %f %f %f %f %f %f %d\n", L.Tile, L.Model, L.Along, L.Away, L.Up, L.Pitch, L.Yaw, L.Roll, L.Scale, L.bOnGround);
	printf("oeil %f %f %f %f %f\n", OpenX, OpenY, OpenZ, OpenYaw, OpenPitch);
}
