// Vérifie le saut hors du train sans Unreal : quand il part, et que la chute se suit sans à-coup.
//   g++ -O2 -std=c++17 -I../../Source/Arcanes chute.cpp -o /tmp/chute && /tmp/chute
#include "ArcChuteCore.h"
#include <cstdio>
#include <initializer_list>
using namespace ArcChute;
static int Bad = 0;
static void Ask(bool bOk, const char* What) { if (!bOk) { ++Bad; printf("RATE : %s\n", What); } }
struct FPt3 { float X, Y, Sx, Sy; };
int main()
{
	const float E = ArcTrain::HalfWide - 38.f, Tail = -ArcTrain::HalfLong + 38.f;
	Ask(Leaves(E, 0, 1, 0, false).X > 0 && Leaves(-E, 0, -1, 0, false).X < 0, "au bord, vers le vide : il saute");
	Ask(!Leaves(E, 0, 1, 0, true).Any() && Leaves(-E, 0, -1, 0, true).Any(), "en gare : pas du cote du quai");
	Ask(!Leaves(E, 0, 0, 0, false).Any(), "stick au repos : une roulade");
	Ask(!Leaves(E, 0, 0.6f, 0.8f, false).Any() && !Leaves(E, 0, -1, 0, false).Any(), "le long du bord ou vers le centre : une roulade");
	Ask(!Leaves(300, 0, 1, 0, false).Any(), "loin du bord : une roulade");
	Ask(Leaves(0, Tail, 0, -1, false).Y < 0 && !Leaves(0, -Tail, 0, 1, false).Any(), "a la queue oui, vers le tender non");
	Ask(!Leaves(900, 0, 1, 0, true).Any(), "deja sur le quai");
	for (float Feet : { 0.f, 130.f, 215.f, 380.f }) for (bool bDeep : { false, true })
	{
		const float Floor = bDeep ? Sand - 3380.f : Sand;
		float Step = 0, Low = 1e9f; FPose Was = At(0, Feet, 38, Floor);
		Ask(std::fabs(Was.Away) < 1 && std::fabs(Was.Z - Feet) < 1, "il part de ses pieds");
		for (float T = 0; T < Total; T += 1 / 60.f)
		{
			const FPose P = At(T, Feet, 38, Floor);
			if (P.bShown && Was.bShown) Step = std::fmax(Step, std::hypot(P.Away - Was.Away, P.Z - Was.Z));
			if (P.bShown && T < Gone) Low = std::fmin(Low, P.Z);
			Was = P;
		}
		const FPose End = At(Total, Feet, 38, Floor);
		Ask(std::fabs(End.Away) < 1 && std::fabs(End.Z - Feet) < 1, "il revient sur ses pieds");
		Ask(bDeep || LandAt(Feet, Floor) < Gone - 0.2f, "on le voit rouler dans le sable");
		Ask(bDeep ? Low < Sand - 200 : Low >= Sand - 1, "sable ou vide");
		Ask(Step < 45, "un a-coup");
		printf("depart a %3.0f cm%s : au sol en %.2f s, plus grand pas %.0f cm par image\n", Feet, bDeep ? " (pont)" : "", LandAt(Feet, Floor), Step);
	}
	// partout sur la voie, à l'arrêt et en marche : ce qu'il touche est bien le sol dessiné là, et jamais le vide sur du sable
	int Sable = 0, Terrasse = 0, Vide = 0;
	for (float V : { 0.f, ArcTrain::Speed }) for (float D = 40.f; D < 52.f; D += 0.02f) for (FPt3 H : { FPt3{ E, 0, 1, 0 }, FPt3{ -E, 3000, -1, 0 }, FPt3{ 0, Tail, 0, -1 } }) for (float Feet : { 0.f, 380.f })
	{
		ArcTrain::FDrive Dr; Dr.D0 = D * ArcTrain::Tile; Dr.V0 = Dr.Goal = V;
		const float Floor = FloorFor(Dr, 0.0, H.X, H.Y, Feet, { H.Sx, H.Sy }), Land = LandAt(Feet, Floor);
		if (Land > Gone) { ++Vide; continue; }
		const FPose P = At(Land, Feet, 0, Floor);
		const double Dist = Dr.DistAt(Land), Where = Dist - (Dist - Dr.D0) * P.Behind + H.Y + H.Sy * P.Away;
		const float Real = Sand - ArcTrain::GorgeAt(Where, H.X + H.Sx * P.Away);
		if (Floor < Real - 5.f || Floor > Real + 110.f) { if (Bad < 5) printf("dalle %.2f vitesse %.0f : sol %.0f, dessine %.0f\n", D, V, Floor, Real); Ask(false, "le sol n'est pas la"); }
		++(Floor > Sand - 1.f ? Sable : Terrasse);
	}
	printf("autour du canyon : %d fois du sable, %d une terrasse, %d le vide\n", Sable, Terrasse, Vide);
	Ask(ArcTrain::GorgeAt((ArcTrain::CanyonAt - 0.4) * ArcTrain::Tile, 700.f) == 0.f && ArcTrain::GorgeAt((ArcTrain::CanyonAt + 2) * ArcTrain::Tile, 700.f) > 3000.f, "le bord est en sable, le milieu est profond");
	printf("chute : %d erreur(s)\n", Bad);
	return Bad;
}
