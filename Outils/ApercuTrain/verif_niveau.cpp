// Vérifie le niveau du train sans Unreal : place pour chaque taille d'ennemi, chemins, pentes, panneaux.
//   g++ -O2 -std=c++17 -I../../Source/Arcanes verif_niveau.cpp ../../Source/Arcanes/ArcMapCore.cpp -o /tmp/verif_niveau && /tmp/verif_niveau
#include "ArcMapCore.h"
#include "ArcTrainCore.h"
#include <cmath>
#include <cstdio>
#include <vector>
using namespace ArcMap;
static int Bad = 0;
static void Check(bool bOk, const char* What) { if (!bOk) { ++Bad; printf("FAUTE  %s\n", What); } }

static float Walk(const FMap& M, FNav& Nav, FPt P, FPt To, float R, float& Climb)
{
	float Long = 0;
	for (int k = 0; k < 4000; ++k)
	{
		if (std::hypot(P.X - To.X, P.Y - To.Y) < 60) return Long;
		const FPt A = Nav.Steer(P, To, R);
		const float A0 = std::atan2(A.Y - P.Y, A.X - P.X);
		bool bMoved = false;
		for (float O : { 0.f, 0.35f, -0.35f, 0.7f, -0.7f, 1.05f, -1.05f, 1.4f, -1.4f })
		{
			const FPt Q{ P.X + std::cos(A0 + O) * 10 * std::cos(O), P.Y + std::sin(A0 + O) * 10 * std::cos(O) };
			if (!M.Free(Q.X, Q.Y, R)) continue;
			Climb = std::fmax(Climb, std::fabs(M.FloorAt(Q.X, Q.Y) - M.FloorAt(P.X, P.Y)));
			P = Q; Long += 10; bMoved = true;
			break;
		}
		if (!bMoved) return -1;
	}
	return -1;
}

int main()
{
	FMap M; Generate(M, 7, TrainFloor);
	FNav Nav; Nav.Build(M);
	printf("train : %.0f x %.0f cm, toits a %.0f, pente %.1f degres\n", 2 * M.Hx, 2 * M.Hy, ArcTrain::RoofZ, std::atan2(ArcTrain::RoofZ, ArcTrain::RampLong) * 57.29578f);
	Check(std::atan2(ArcTrain::RoofZ, ArcTrain::RampLong) * 57.29578f < 43.f, "rampe trop raide pour marcher");
	Check(M.Free(M.Enter[0].X, M.Enter[0].Y, 190.f), "arrivee des heros");
	for (const FPt& P : M.Spawns) Check(M.Free(P.X, P.Y, 80.f), "arrivee d'un ennemi");
	std::vector<FPt> Goals = M.Spawns; Goals.push_back(M.Enter[0]); Goals.push_back(M.Prize[0]); Goals.push_back({ 150, ArcTrain::FlatD + 60 });
	int Walks = 0; float Worst = 0;
	for (float R : { 30.f, 45.f, 75.f }) for (const FPt& A : Goals) for (const FPt& B : Goals)
	{
		if (std::hypot(A.X - B.X, A.Y - B.Y) < 1) continue;
		if (!M.Free(A.X, A.Y, R) || !M.Free(B.X, B.Y, R)) continue;
		float Climb = 0; const float L = Walk(M, Nav, A, B, R, Climb);
		++Walks; Worst = std::fmax(Worst, Climb);
		if (L < 0) { ++Bad; printf("FAUTE  rayon %.0f : (%.0f, %.0f) -> (%.0f, %.0f) n'arrive pas\n", R, A.X, A.Y, B.X, B.Y); }
	}
	Check(Worst < 20.f, "marche trop haute sur un chemin");
	printf("%d trajets, plus grande marche sur 10 cm : %.1f\n", Walks, Worst);
	for (int k = -300; k <= 300; ++k)
	{
		const float Y = k * 10.f, Z = M.FloorAt(-200, Y);
		Check(Z == 0.f || Z == ArcTrain::RoofZ, "hauteur devant");
	}
	// panneaux : l'écart entre deux, et les deux côtés servent
	int Side[2] = {}; double Small = 1e9, Big = 0;
	for (int k = 1; k < 4000; ++k)
	{
		const ArcTrain::FSign A = ArcTrain::Sign(k, 12345), B = ArcTrain::Sign(k + 1, 12345);
		Small = std::fmin(Small, B.Cross - A.Cross); Big = std::fmax(Big, B.Cross - A.Cross); ++Side[A.Side > 0];
		if (k > 1) Check(ArcTrain::WarnAt(B) > A.Cross + ArcTrain::HalfLong / ArcTrain::Speed, "deux bandes rouges a la fois");
	}
	printf("panneaux : %.1f a %.1f s d'ecart, %d devant, %d au fond\n", Small, Big, Side[0], Side[1]);
	Check(Side[0] > 1600 && Side[1] > 1600, "panneaux toujours du meme cote");
	Check(M.Hx - (ArcTrain::SignHalf - ArcTrain::SignX) > 150.f, "pas la place de passer a cote d'un panneau");
	const ArcTrain::FSign S{ 100.0, 1, 1 };
	int Hit = 0; double T = 98; for (; T < 102; T += 1 / 30.0) Hit += ArcTrain::Hits(S, ArcTrain::SignY(S, T - 1 / 30.0), ArcTrain::SignY(S, T), 150, 2500, ArcTrain::RoofZ);
	Check(Hit == 1, "un panneau touche une fois et une seule");
	printf(Bad ? "%d fautes\n" : "tout est bon\n", Bad);
	return Bad != 0;
}
