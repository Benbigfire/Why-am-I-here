// Vérifie sans Unreal les règles de la dynamite, le coffre-fort et le galop (ArcDynamiteCore.h).
// g++ -std=c++20 -Wall -Wextra -I../../Source/Arcanes verif.cpp -o /tmp/dyna && /tmp/dyna
#include "ArcDynamiteCore.h"
#include <cstdio>
using namespace ArcDyna;
static int Bad = 0;
static void Ok(bool B, const char* What) { if (!B) ++Bad; std::printf("%s  %s\n", B ? "ok   " : "RATÉ ", What); }

int main()
{
	const FPt Me{ 0, 0 }, Safe{ 900, 0 };
	Ok(WantsSafe(Me, { 400, 100 }, Safe, false, false), "souris vers le coffre : il part sur le coffre");
	Ok(!WantsSafe(Me, { 0, 600 }, Safe, false, false), "souris de côté : il ne part pas sur le coffre");
	Ok(WantsSafe(Me, { 0, 600 }, Safe, true, false), "manette, stick au repos : le coffre");
	Ok(!WantsSafe(Me, { -600, 0 }, Safe, true, true), "manette, stick à l'opposé : pas le coffre");
	Ok(!WantsSafe(Me, { 400, 0 }, { 2500, 0 }, false, false), "coffre trop loin");
	Ok(Dist(Me, Clip(Me, { 5000, 0 })) <= Range + 1.f && Dist(Me, Clip(Me, { 10, 0 })) >= 299.f, "portée d'un renvoi");
	Ok(FlightTime(200) >= 0.3f && FlightTime(1600) <= 0.75f, "durée du vol");
	Ok(Lob(0, 100) == 0.f && Lob(1, 100) == 0.f && Lob(.5f, 100) == 100.f, "le vol part du sol et y revient");
	float Most = 0.f, End = 0.f;
	for (float T = 0.f; T < 5.f; T += 0.01f) { End = Open(T).Door; Most = std::max(Most, End); }
	std::printf("       porte : au plus %.0f, à la fin %.0f degrés\n", Most, End);
	Ok(Most < 135.f && std::fabs(End - 101.f) < 2.f, "la porte s'ouvre en grand sans traverser le coffre");
	Ok(std::fabs(Shut(0.f, 100.f).Door) < 0.01f, "coffre neuf : porte fermée");
	float Jump = 0.f, Low = 1e6f, High = -1e6f;
	ArcGalop::FPose Was = ArcGalop::At(0.f);
	for (int I = 1; I <= 200; ++I)
	{
		const ArcGalop::FPose P = ArcGalop::At(I / 200.f);
		for (int L = 0; L < 4; ++L) Jump = std::max({ Jump, std::fabs(P.Legs[L].Hip - Was.Legs[L].Hip), std::fabs(P.Legs[L].Knee - Was.Legs[L].Knee) });
		Low = std::min(Low, P.Rise); High = std::max(High, P.Rise);
		Was = P;
	}
	std::printf("       dos du cheval : de %.0f à %.0f cm du repos\n", Low, High);
	Ok(Jump < 5.f, "galop sans à-coup, boucle comprise");
	Ok(Low > -60.f && High < 40.f, "le dos reste près de sa hauteur de repos");
	std::printf(Bad ? "%d raté(s)\n" : "Tout est bon.\n", Bad);
	return Bad;
}
