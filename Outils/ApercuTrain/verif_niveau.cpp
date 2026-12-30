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

static float Walk(const FMap& M, FNav& Nav, FPt P, FPt To, float R, float& Climb, int Steps = 6000)
{
	float Long = 0;
	FPt A;
	for (int k = 0; k < Steps; ++k)
	{
		if (std::hypot(P.X - To.X, P.Y - To.Y) < 60 && std::fabs(P.Z - To.Z) < 60) return Long;
		if (k % 4 == 0) A = Nav.Steer(P, To, R); // le jeu regarde son chemin moins souvent encore
		const float A0 = std::atan2(A.Y - P.Y, A.X - P.X);
		bool bMoved = false;
		for (float O : { 0.f, 0.35f, -0.35f, 0.7f, -0.7f, 1.05f, -1.05f, 1.4f, -1.4f })
		{
			FPt Q{ P.X + std::cos(A0 + O) * 10 * std::cos(O), P.Y + std::sin(A0 + O) * 10 * std::cos(O) };
			Q.Z = M.FloorAt(Q.X, Q.Y, P.Z);
			if (std::fabs(Q.Z - P.Z) > 45 || !M.Free(Q.X, Q.Y, R, Q.Z)) continue;
			Climb = std::fmax(Climb, std::fabs(Q.Z - P.Z));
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
	printf("train : %.0f x %.0f cm\n", 2 * M.Hx, 2 * M.Hy);
	for (const ArcTrain::FRise& R : ArcTrain::Rises) { const float A = std::atan2(R.Z1 - R.Z0, R.Long) * 57.29578f; printf("rampe %s : %.1f degres\n", R.Model, A); Check(A < 43.f, "rampe trop raide pour marcher"); Check(M.FloorAt(R.X, R.Foot() - R.Dir * 5) == R.Z0 && M.FloorAt(R.X, R.TopY + R.Dir * 5) == R.Z1, "une rampe ne tombe pas sur ses deux wagons"); }
	Check(M.Free(M.Enter[0].X, M.Enter[0].Y, 190.f), "arrivee des heros");
	for (const FPt& P : M.Spawns) Check(M.Free(P.X, P.Y, 80.f, P.Z), "arrivee d'un ennemi");
	std::vector<FPt> Goals = M.Spawns; Goals.push_back(M.Enter[0]); Goals.push_back(M.Prize[0]);
	int Walks = 0; float Worst = 0;
	for (float R : { 30.f, 42.f }) for (const FPt& A : Goals) for (const FPt& B : Goals)
	{
		if (std::hypot(A.X - B.X, A.Y - B.Y, A.Z - B.Z) < 1) continue;
		if (!M.Free(A.X, A.Y, R, A.Z) || !M.Free(B.X, B.Y, R, B.Z)) { ++Bad; continue; }
		float Climb = 0; const float L = Walk(M, Nav, A, B, R, Climb);
		++Walks; Worst = std::fmax(Worst, Climb);
		if (L < 0) { ++Bad; printf("FAUTE  rayon %.0f : (%.0f, %.0f, %.0f) -> (%.0f, %.0f, %.0f) n'arrive pas\n", R, A.X, A.Y, A.Z, B.X, B.Y, B.Z); }
	}
	Check(Worst < 40.f, "marche trop haute sur un chemin");
	printf("%d trajets, plus grande marche sur 10 cm : %.1f\n", Walks, Worst);
	// tombé n'importe où (d'un toit, projeté), chacun peut rejoindre les héros et le coffre : aucun recoin sans issue
	int Spots = 0, Lost = 0;
	for (int c = 0; c < ArcTrain::Cars; ++c) for (float Lay : { 0.f, 1e4f }) for (float X = -480; X <= 480; X += 40) for (float Y = ArcTrain::Train[c].Rear; Y <= ArcTrain::Train[c].Front(); Y += 60)
	{
		const float R = 42.f, Z = M.FloorAt(X, Y, Lay); // le plus large des bandits
		if (!M.Free(X, Y, R, Z) || (Lay > 0 && Z == M.FloorAt(X, Y, 0))) continue;
		++Spots;
		float Climb = 0;
		bool bOut = true;
		for (int d : { c - 1, c + 1 }) if (d >= 0 && d < ArcTrain::Cars)
			bOut &= Walk(M, Nav, { X, Y, Z }, { -80, ArcTrain::Train[d].Rear + ArcTrain::Train[d].Long * 0.32f, ArcTrain::Train[d].Top }, R, Climb, 900) >= 0;
		if (!bOut && ++Lost < 12) printf("FAUTE  coince en (%.0f, %.0f, %.0f)\n", X, Y, Z);
	}
	printf("%d places essayees, %d sans issue\n", Spots, Lost);
	Check(Lost == 0, "un ennemi peut rester coince");
	// panneaux : l'écart entre deux, et les deux côtés servent
	int Side[2] = {}, None = 0, Twice = 0; double Small = 1e9, Big = 0;
	for (int k = 1; k < 4000; ++k)
	{
		const ArcTrain::FSign A = ArcTrain::Sign(k, 12345), B = ArcTrain::Sign(k + 1, 12345);
		const double E = (B.At - A.At) / ArcTrain::Speed;
		Small = std::fmin(Small, E); Big = std::fmax(Big, E); ++Side[A.Side > 0]; None += !A.bThere;
		for (int c = 0; c < ArcTrain::Cars; ++c) if (ArcTrain::Warns(B, A.At - ArcTrain::Train[c].Rear, ArcTrain::Notches[3], c)) ++Twice;
	}
	printf("panneaux : %.1f a %.1f s d'ecart, %d devant, %d au fond, %d retires sur le pont\n", Small, Big, Side[0], Side[1], None);
	Check(Twice == 0, "deux bandes rouges a la fois sur un wagon");
	Check(Side[0] > 1600 && Side[1] > 1600, "panneaux toujours du meme cote");
	const float Deck = ArcTrain::Rear(9) + 500, Roof = ArcTrain::Rear(12) + 500;
	auto Hit = [](int Side, float X, float Y, float Z)
	{
		const ArcTrain::FSign S{ 1000.0, Side, 1, true };
		int H = 0; for (int k = 0; k < 400; ++k) H += ArcTrain::Hits(S, 9000.f - k * 45, 9000.f - (k + 1) * 45, X, Y, Z);
		return H;
	};
	Check(Hit(1, 150, Deck, ArcTrain::RoofZ) == 1 && Hit(1, 150, Roof, ArcTrain::RoofZ) == 1 && Hit(-1, -150, Roof, ArcTrain::RoofZ) == 1, "un panneau touche une fois et une seule");
	Check(Hit(1, 150, Deck, 0) == 0 && Hit(-1, -30, Deck, ArcTrain::RoofZ) == 0 && Hit(1, -200, Roof, ArcTrain::RoofZ) == 0, "un panneau touche ou il n'y a pas de bande rouge");
	// gares : où que l'on soit, il y en a une avant longtemps, et le train s'arrête pile devant
	float Wait = 0, Mean = 0; int Asked = 0;
	for (double N = 0; N < 2 * ArcTrain::Loop; N += 0.13) for (float Y : { -7000.f, -1000.f, 6000.f })
	{
		const float Q = ArcTrain::QuayAt(Y);
		ArcTrain::FDrive G; G.D0 = N * ArcTrain::Tile; G.V0 = ArcTrain::Speed; G.Goal = 0; G.Slow = ArcTrain::StationBrake; G.Hold = ArcTrain::HoldFor(G.D0, Q);
		const double At = G.D0 + double(ArcTrain::Speed) * G.Hold + ArcTrain::BrakeLong + Q;
		Check(ArcTrain::CanStop(At), "gare dans un virage ou au bord du canyon");
		Check(std::fabs(G.DistAt(G.Settled()) + Q - At) < 5, "le train ne s'arrete pas devant le quai");
		Check(std::fabs(Q - Y) <= ArcTrain::QuayHalf, "le quai n'est pas a la hauteur du groupe");
		Wait = std::fmax(Wait, G.Hold); Mean += G.Hold; ++Asked;
	}
	printf("gares : %.0f s de route avant de freiner en moyenne, %.0f au pire, puis %.1f s de freinage\n", Mean / Asked, Wait, ArcTrain::Speed / ArcTrain::StationBrake);
	// descendre au marchand : devant chaque wagon plat, une place libre large comme le tapis, et tout le train y mène
	for (float Door : ArcTrain::Doors)
	{
		FMap Q = M; Q.bQuay = true; Q.QuayY = Door;
		for (float Off : { -100.f, 0.f, 100.f }) Check(Q.LineFree({ 0, Door + Off, 0 }, { ArcTrain::HalfWide + 300, Door + Off, 0 }, 42.f), "on ne passe pas du wagon au quai");
		float Far = 0, Climb = 0;
		for (const FPt& S : M.Spawns) if (ArcTrain::QuayAt(S.Y) == Door) { const float L = Walk(M, Nav, S, { 0, Door, 0 }, 42.f, Climb); Check(L >= 0, "on n'arrive pas au tapis"); Far = std::fmax(Far, L); }
		printf("tapis en %.0f : au pire %.0f cm de marche, %.1f s\n", Door, Far, Far / 520);
	}
	// plus la voie tourne, plus les wagons lointains s'écartent, mais ils restent bout à bout
	for (float Way : { -1.f, -0.4f, 0.6f, 1.f }) for (float Focus : { -7000.f, 0.f, 5000.f })
	{
		float Px = 0, Py = 0;
		for (int k = 0; k <= 40; ++k)
		{
			float X = 0, Y = ArcTrain::AlongCurve(Way, -8000.f + k * 400.f, Focus, ArcTrain::BendFrom);
			ArcTrain::Curve(Way, X, Y, Focus);
			if (k) Check(std::fabs(std::hypot(X - Px, Y - Py) - 400) < 12, "les wagons s'ecartent ou se rentrent dedans dans un virage");
			Px = X; Py = Y;
		}
	}
	// marche : la distance avance toujours, sans saut, quels que soient les ordres
	ArcTrain::FDrive D; D.V0 = 0; double Was = 0, T = 0;
	for (int k = 0; k < 6000; ++k)
	{
		T += 1 / 60.0;
		if (k % 200 == 0) D = D.To(T, ArcTrain::Notches[(k / 200) * 7 % 4]);
		const double Now = D.DistAt(T);
		Check(Now >= Was - 0.01 && Now - Was < ArcTrain::Notches[3] / 60 + 1, "le train saute ou recule");
		Check(D.SpeedAt(T) >= 0, "vitesse negative");
		Was = Now;
	}
	const ArcTrain::FDrive Stop = ArcTrain::FDrive().To(10, 0); // de la croisière à l'arrêt : v^2 / 2a
	printf("freinage complet : %.0f cm\n", Stop.DistAt(60) - Stop.D0);
	Check(std::fabs(Stop.DistAt(60) - Stop.D0 - ArcTrain::Speed * ArcTrain::Speed / (2 * ArcTrain::Brake)) < 2, "distance de freinage");
	// parcours : le pont est droit et la courbe n'a pas de cassure
	float Last = 0, Jerk = 0;
	for (double N = 0; N < ArcTrain::Loop; N += 0.01)
	{
		const float B = ArcTrain::Bend(N * ArcTrain::Tile);
		if (ArcTrain::Canyon((long long)std::floor(N + 0.5))) Check(B == 0.f, "le pont tourne");
		Jerk = std::fmax(Jerk, std::fabs(B - Last)); Last = B;
	}
	double Sum = 0; float Off = 0;
	for (double N = 0; N < 2 * ArcTrain::Loop; N += 0.001)
	{
		Off = std::fmax(Off, std::fabs(std::remainder(float(Sum) - ArcTrain::Heading(N * ArcTrain::Tile), 360.f)));
		Sum += ArcTrain::Bend((N + 0.0005) * ArcTrain::Tile) * ArcTrain::HeadingTile * 0.001;
	}
	printf("cap : %.1f degres par voyage, ecart de calcul %.3f\n", Sum / 2, Off);
	Check(Off < 0.1f, "le cap ne suit pas la courbe");
	Check(ArcTrain::OnBridge((ArcTrain::CanyonAt + 2) * ArcTrain::Tile) == 1.f && ArcTrain::OnBridge(5 * ArcTrain::Tile) == 0.f, "vue du pont");
	Check(Jerk < 0.01f, "la voie se casse au lieu de tourner");
	printf(Bad ? "%d fautes\n" : "tout est bon\n", Bad);
	return Bad != 0;
}
