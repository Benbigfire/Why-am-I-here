// Contrôle et dessin de l'entremonde, avec le code même du jeu (ArcEntremondeCore.h).
//   g++ -std=c++17 -O2 -I../../Source/Arcanes verif_entremonde.cpp -o /tmp/verif_entremonde
//   /tmp/verif_entremonde                     vérifie : rien ne saute, le héros reste dans l'image, les vagues ne passent pas sur le plateau
//   /tmp/verif_entremonde json vagues 4.5     écrit une image du moment demandé, pour image.py
#include "ArcEntremondeCore.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
using namespace ArcEntremonde;
static int Bad = 0;
static void Check(bool Ok, const char* What, const char* Where = "", float V = 0) { if (!Ok) ++Bad; if (!Ok) std::printf("NON  %s  %s (%.2f)\n", What, Where, V); }
static float FlowAt(EStep S, float T)
{
	float F = 0; for (int I = 0; I <= int(S); ++I) { const EStep Q = EStep(I); const float L = Q == S ? T : (Length(Q) > 0 ? Length(Q) : 8); for (float t = 0; t < L; t += 1 / 60.f) F += FlowSpeed(Q, t) / 60; } return F;
}
/** Angle entre l'axe de la caméra et un point, en degrés. */
static float Off(const FView& V, FVec P)
{
	const FVec D = V.Look + V.Eye * -1, E = P + V.Eye * -1; const float A = std::sqrt(D.X * D.X + D.Y * D.Y + D.Z * D.Z), B = std::sqrt(E.X * E.X + E.Y * E.Y + E.Z * E.Z);
	return std::acos(std::clamp((D.X * E.X + D.Y * E.Y + D.Z * E.Z) / (A * B), -1.f, 1.f)) * 180 / Pi;
}
int main(int N, char** A)
{
	if (N > 3 && !std::strcmp(A[1], "json"))
	{
		int K = 0; while (K < int(EStep::Done) && std::strcmp(Name(EStep(K)), A[2])) ++K;
		const EStep S = EStep(K); const float T = float(std::atof(A[3])); const FView V = View(S, T, false); const FBodyPose B = Body(S, T); const FMouth M = Mouth(S, T); const float Fl = FlowAt(S, T);
		std::printf("{\"moment\":\"%s\",\"t\":%g,\"oeil\":[%g,%g,%g],\"vise\":[%g,%g,%g],\"roulis\":%g,\"fov\":%g,\"flou\":%g,\"yeux\":%g,\"blanc\":%g,", Name(S), T, V.Eye.X, V.Eye.Y, V.Eye.Z, V.Look.X, V.Look.Y, V.Look.Z, V.Roll, V.Fov, V.Blur, Eyes(S, T), White(S, T));
		std::printf("\"heros\":[%g,%g,%g,%g,%g,%g,%g],\"trou\":[%d,%g,%g,%g,%g,%g],\"vitesse\":%g,\"lumiere\":%g,\"rangs\":[", B.Off.X, B.Off.Y, B.Off.Z, B.Yaw, B.Pitch, B.Roll, B.Lying, int(M.bShown), M.Place.X, M.Place.Y, M.Place.Z, M.Scale, M.Turn, FlowSpeed(S, T), Light(S, T));
		for (int I = 0; I < Rows; ++I) { const FRow R = Row(I, Fl, Fl / 1500 + T, Wild(S, T)); const FRgb C = WaveColor(I); std::printf("%s[%g,%g,%g,%g,%d,%d,%d]", I ? "," : "", R.X, R.Y, R.Z, R.Scale, C.R, C.G, C.B); }
		std::printf("],\"boules\":["); bool F = true;
		auto Put = [&](FBall P, FRgb C) { if (P.R > 0.5f) { std::printf("%s[%g,%g,%g,%g,%d,%d,%d]", F ? "" : ",", P.P.X, P.P.Y, P.P.Z, P.R, C.R, C.G, C.B); F = false; } };
		if (S == EStep::Aspire || S == EStep::Lift) for (int I = 0; I < Spiral; ++I) Put(Sucked(I, T, 2600, V.Eye), WaveColor(I));
		if (S == EStep::Dream) for (int I = 0; I < Dreams; ++I) { const FBall D = Dream(I, T); Put(D, ClayColor(D.Color)); }
		if (S == EStep::Gather) for (int I = 0; I < PickCount; ++I) Put({ PickPlace(I) + FVec{ 0, 0, 34 }, 34, 0 }, ClayColor(PickColor(I)));
		std::printf("],\"nuages\":["); for (int I = 0; I < Puffs; ++I) { const FPuff P = Puff(I); std::printf("%s[%g,%g,%g,%g,%g]", I ? "," : "", P.P.X, P.P.Y, P.P.Z, P.R, P.Tall); }
		std::printf("]}\n"); return 0;
	}
	for (bool Calm : { false, true }) for (int K = 0; K < int(EStep::Done); ++K)
	{
		const EStep S = EStep(K); const float L = Length(S) > 0 ? Length(S) : 5, Dt = 1 / 60.f; FView P = View(S, 0, Calm); FBodyPose Q = Body(S, 0);
		float Roll = 0, Worst = 0;
		for (float T = Dt; T <= L; T += Dt)
		{
			const FView V = View(S, T, Calm); const FBodyPose B = Body(S, T); const FVec D = V.Eye + P.Eye * -1, H = B.Off + Q.Off * -1;
			Check(std::sqrt(D.X * D.X + D.Y * D.Y + D.Z * D.Z) < 45, "la camera saute", Name(S), T);
			Check(std::sqrt(H.X * H.X + H.Y * H.Y + H.Z * H.Z) < 45, "le heros saute", Name(S), T);
			Roll = std::max(Roll, std::abs(V.Roll - P.Roll) * 60);
			const float O = Off(V, B.Off + FVec{ 0, 0, 80 }); if (O > Worst) Worst = O;
			Check(O < V.Fov / 2, "le heros sort de l'image", Name(S), T);
			Check(V.Eye.Z > 40, "la camera est sous le sol", Name(S), T); Check(Eyes(S, T) >= 0 && Eyes(S, T) <= 1, "paupieres", Name(S), T);
			P = V; Q = B;
		}
		std::printf("%-8s %s  %4.1f s, heros a %2.0f degres du milieu au pire, roulis %3.0f degres/s\n", Name(S), Calm ? "calme" : "vif  ", L, Worst, Roll);
		if (Calm) Check(Roll < 15, "trop de roulis en mode calme", Name(S), Roll);
	}
	// d'un moment à l'autre, la caméra ne saute que derrière un voile ou des paupières fermées
	for (int K = 0; K + 1 < int(EStep::Fall); ++K)
	{
		const EStep S = EStep(K), Z = EStep(K + 1); if (Playable(S) || Playable(Z)) continue;
		const FVec D = View(S, Length(S), false).Eye + View(Z, 0, false).Eye * -1; const bool Hidden = Eyes(S, Length(S)) < 0.05f || White(S, Length(S)) > 0.95f;
		Check(Hidden || std::hypot(D.X, D.Y, D.Z) < 5, "coupure visible apres", Name(S));
	}
	for (EStep S : { EStep::Wake, EStep::Sleep, EStep::Rise, EStep::Lift }) { const FVec D = View(S, S == EStep::Sleep || S == EStep::Lift ? 0 : Length(S), false).Eye + GameView().Eye * -1; Check(std::hypot(D.X, D.Y, D.Z) < 5, "ne rejoint pas la vue de jeu", Name(S)); }
	float High = -1e9f; for (float C = 0; C < 40; C += 0.05f) for (int I = 0; I < Rows; ++I) { const FRow R = Row(I, C * 150, C, 0); if (std::abs(R.X) < IslandR + 400) High = std::max(High, R.Z + 215 * R.Scale); }
	std::printf("calme : le haut des vagues reste a %.0f cm du plateau\n", High); Check(High < -30, "une vague passe sur le plateau", "", High);
	for (int I = 0; I < PickCount; ++I)
	{
		const FVec P = PickPlace(I); Check(std::hypot(P.X, P.Y) < IslandR - 60, "boule hors du plateau"); Check(std::hypot(P.X - TablePlace.X, P.Y - TablePlace.Y) > 130, "boule sous la table");
		Check(std::hypot(P.X, P.Y) > 250, "boule sous le heros"); for (int J = 0; J < I; ++J) { const FVec O = PickPlace(J); Check(std::hypot(P.X - O.X, P.Y - O.Y) > 150, "boules trop proches"); }
	}
	for (int I = 0; I < Dreams; ++I) { FBall P = Dream(I, 0.41f); for (float T = 0.41f; T < 16.9f; T += 1 / 60.f) { const FBall B = Dream(I, T); const float D = std::hypot(B.P.X - P.P.X, B.P.Y - P.P.Y, B.P.Z - P.P.Z); Check(D < 60, "une boule du reve saute", "", T); Check(B.P.Z > 60, "boule du reve trop basse", "", T); P = B; } }
	std::printf(Bad ? "%d ERREURS\n" : "TOUT EST BON\n", Bad); return Bad ? 1 : 0;
}
