// Vérifie le saut hors du train sans Unreal : quand il part, et que la chute se suit sans à-coup.
//   g++ -O2 -std=c++17 -I../../Source/Arcanes chute.cpp -o /tmp/chute && /tmp/chute
#include "ArcChuteCore.h"
#include <cstdio>
#include <initializer_list>
using namespace ArcChute;
static int Bad = 0;
static void Ask(bool bOk, const char* What) { if (!bOk) { ++Bad; printf("RATE : %s\n", What); } }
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
		float Step = 0, Low = 1e9f; FPose Was = At(0, Feet, 38, bDeep);
		Ask(std::fabs(Was.Away) < 1 && std::fabs(Was.Z - Feet) < 1, "il part de ses pieds");
		for (float T = 0; T < Total; T += 1 / 60.f)
		{
			const FPose P = At(T, Feet, 38, bDeep);
			if (P.bShown && Was.bShown) Step = std::fmax(Step, std::hypot(P.Away - Was.Away, P.Z - Was.Z));
			if (P.bShown && T < Gone) Low = std::fmin(Low, P.Z);
			Was = P;
		}
		const FPose End = At(Total, Feet, 38, bDeep);
		Ask(std::fabs(End.Away) < 1 && std::fabs(End.Z - Feet) < 1, "il revient sur ses pieds");
		Ask(LandAt(Feet) < Gone - 0.2f, "on le voit rouler dans le sable");
		Ask(bDeep ? Low < Sand - 200 : Low >= Sand - 1, "sable ou vide");
		Ask(Step < 45, "un a-coup");
		printf("depart a %3.0f cm%s : au sol en %.2f s, plus grand pas %.0f cm par image\n", Feet, bDeep ? " (pont)" : "", LandAt(Feet), Step);
	}
	printf("chute : %d erreur(s)\n", Bad);
	return Bad;
}
