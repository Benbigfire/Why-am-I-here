// Donne à voyage.py les mesures d'ArcTrainCore.h, pour ne rien recopier.  g++ -std=c++17 -I../../Source/Arcanes mesures.cpp ../../Source/Arcanes/ArcMapCore.cpp ../../Source/Arcanes/ArcShopCore.cpp -o /tmp/mesures ; /tmp/mesures distance(dalles) focus(cm)
#include "ArcTrainCore.h"
#include "ArcShopCore.h"
#include <cstdio>
#include <cstdlib>
int main(int C, char** V)
{
	using namespace ArcTrain;
	if (C > 1 && V[1][0] == 'm') // le magasin d'un quai
	{
		const ArcMap::FPt M = ArcShop::MerchantAt(); printf("marchand %f %f\n", M.X, M.Y);
		for (int i = 0; i < ArcShop::Stands; ++i) { const ArcMap::FPt P = ArcShop::StandAt(i); printf("etal %f %f\n", P.X, P.Y); }
		return 0;
	}
	const double N0 = C > 1 ? atof(V[1]) : 0; const float F = C > 2 ? float(atof(V[2])) : 0.f, W = Bend(N0 * Tile + F); // comme UArcTrain::MoveLand
	printf("moi %f %f %f %f %f %f %f %f\n", HalfLong, HalfWide, W, Heading(N0 * Tile + F), TenderY, LocoY, BendFrom, VaultY);
	printf("levier %f %f %f %f\n", LeverX, LeverY, LeverZ, VaultX);
	for (const FCar& K : Train) printf("wagon %s %f %f %f %d %f\n", K.Model, K.Rear, K.Long, K.Top, K.bDeck, AlongCurve(W, K.Rear + K.Long / 2, F, BendFrom));
	for (const FRise& R : Rises) printf("rampe %s %f %f %f %f %f\n", R.Model, R.X, R.TopY - R.Dir * R.Long / 2, R.Z0, R.Dir, R.TopY);
	const long long A = (long long)std::floor(N0 + F / Tile + 0.5);
	const char* Loin = std::getenv("PORTEE"); // PORTEE=avant : l'ancienne ; legere : petite machine ; sinon : bonne machine
	const bool bOld = Loin && Loin[0] == 'a'; const FReach Go = bOld ? FReach{ 4, 12, 1e9f } : Loin && Loin[0] == 'l' ? ReachLight : ReachFar;
	printf("pres %f\n", bOld || std::getenv("SANS_LOIN") ? 1e9f : Go.Near); // SANS_LOIN=1 : tout en version détaillée
	printf("voile %f %f %d\n", Go.Front() - VeilEdge, Go.Rear() - VeilEdge, int(!bOld));
	for (long long N = A - Go.Behind; N < A - Go.Behind + Go.Slots; ++N) { printf("dalle %lld %d 0 %d\n", N, Canyon(N), int(ZoneOf(N))); Decor(N, 0, [N](const FProp& P) { printf("decor %lld %s %f %f %f %f %f\n", N, P.Model, P.Along, P.Away, P.Up, P.Yaw, P.Scale); }); }
	for (const FLandmark& L : Landmarks) printf("repere %d %s %f %f %f %f %f %f %f %d\n", L.Tile, L.Model, L.Along, L.Away, L.Up, L.Pitch, L.Yaw, L.Roll, L.Scale, L.bOnGround);
	printf("soleil %f %f %f %f %f %f %f\n", SunSide - SunSlide * Bend(N0 * Tile + F), SunUp, SunSize, KeyYaw, KeyPitch, GlowYaw, GlowPitch);
	for (int i = 0; i < NumFonds; ++i) { const bool bRing = i < NumRings; printf("fond %s %f %f %f %f %f %f\n", Fonds[i].Image, Fonds[i].X, bRing ? RingZ(i, Fonds[i].High) : Fonds[i].High, bRing ? RingZ(i, Fonds[i].Low) : Fonds[i].Low, Fonds[i].Long, FondAt(i, N0 * Tile, F), bRing ? Rings[i].At : 0.f); if (bRing) printf("anneau %d %f %f %f\n", Rings[i].Turns, Rings[i].FootHigh, Rings[i].FootLow, Rings[i].Haze); }
	printf("plaine %f\n", PlainRate * (N0 * Tile));
	printf("pied 0 0 0 %f 0\n", BendLong);
	auto Puff = [W, F](const char* K, FPuff P) { Curve(W, P.X, P.Y, F); if (P.Scale > 0.02f) printf("%s %f %f %f %f %f\n", K, P.X, P.Y, P.Z, P.Scale, P.Yaw); };
	const float Pace = C > 3 ? float(atof(V[3])) : 1.f;
	for (int i = 0; i < (std::getenv("LOIN") && !bOld ? NumPlumeWide : NumPlume); ++i) Puff("fumee", Plume(i, N0 * Tile, F, Pace, std::getenv("LOIN") && !bOld ? NumPlumeWide : NumPlume, AlongCurve(W, PipeY, F, BendFrom)));
	for (int i = 0; i < NumDust; ++i) Puff("poussiere", Dust(i, N0 * Tile, F, Pace));
	for (int i = 0; i < NumGrit; ++i) Puff("caillou", Grit(i, N0 * Tile, F, Pace));
	printf("oeil %f %f %f %f %f\n", OpenX, OpenY, OpenZ, OpenYaw, OpenPitch);
}
