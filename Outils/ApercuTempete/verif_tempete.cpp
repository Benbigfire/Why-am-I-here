// Contrôle les tempêtes sans Unreal (Source/Arcanes/ArcTempeteCore.h), et les écrit pour l'aperçu.
//   g++ -O2 -std=c++17 -Wall -Wextra -I../../Source/Arcanes verif_tempete.cpp -o /tmp/verif_tempete && /tmp/verif_tempete
//   /tmp/verif_tempete suite genre duree combat images_par_seconde     une ligne par image, pour video.py
#include "ArcTempeteCore.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>

using namespace ArcTempete;
static int Bad = 0;
static void Check(bool bOk, const char* What) { std::printf("%s  %s\n", bOk ? "ok    " : "DEFAUT", What); Bad += !bOk; }

int main(int N, char** V)
{
	if (N > 5 && !std::strcmp(V[1], "suite"))
	{
		const int Kind = std::atoi(V[2]); const float Long = float(std::atof(V[3])), Fight = float(std::atof(V[4])), Fps = float(std::atof(V[5]));
		double S[3] = {};
		for (int i = 0; i < int(Long * Fps); ++i)
		{
			const float T = i / Fps, G = Gust(T + 3.0);
			const FLook L = At(Kind, Ramp(Kind, T, Long, false), Fight);
			for (int k = 0; k < 3; ++k) S[k] = std::fmod(S[k] + L.Speed * (0.55 + 0.45 * G) * Pace[k] / Fps / Tile[k], 1.0);
			std::printf("%g %g %g %g %g %g %g %g %g %g %g %g %g %g\n", L.Force, L.Near, L.Far * (1.12f - 0.12f * G), L.Full, L.Low * G, L.Grains * G, L.Speed, L.Wind * G, L.Sand * G * G, L.Hit, G, S[0], S[1], S[2]);
		}
		return 0;
	}
	bool bSmooth = true, bOrder = true, bEnds = true;
	for (int K = Mild; K < Kinds; ++K) for (int q = 0; q < 2; ++q)
	{
		const float Long = q ? TestLife : Life(K, 0.f);
		float Last = 0;
		for (float T = 0; T <= Long + 1; T += 1 / 60.f)
		{
			const float R = Ramp(K, T, Long, q);
			bSmooth &= std::fabs(R - Last) < 0.012f;
			Last = R;
			for (float F : { 0.f, 0.5f, 1.f }) { const FLook L = At(K, R, F); bOrder &= L.Far > L.Near * 1.3f && L.Near > 1.f && L.Full <= 0.95f && L.Force <= 1.f; }
		}
		bEnds &= Ramp(K, 0, Long, q) == 0 && Ramp(K, Long, Long, q) == 0 && Ramp(K, Long / 2, Long, q) == 1;
	}
	Check(bSmooth, "une tempete arrive et repart sans saut");
	Check(bEnds, "elle part de rien, atteint son plein et finit a rien");
	Check(bOrder, "le sable commence toujours derriere le heros");
	Check(At(Big, 1, 0).Far < At(Mild, 1, 0).Far * 0.7f && At(Big, 1, 0).Full > At(Mild, 1, 0).Full, "la grosse cache nettement plus que la moderee");
	// la même courbe que le shader, sans les volutes : ce qui reste d'un ennemi à 10 et 15 m derrière le héros, caméra de combat à 25 m
	for (int K = Mild; K < Kinds; ++K) for (float D : { 1000.f, 1500.f })
	{
		const FLook L = At(K, 1, 1);
		const float Hidden = Smooth((2500 + D - L.Near * 2500) / ((L.Far - L.Near) * 2500)) * L.Full * L.Force;
		std::printf("        %s, ennemi %2.0f m plus loin que le heros : cache a %2.0f %%\n", K == Big ? "grosse  " : "moderee ", D / 100, Hidden * 100);
		Check(Hidden < (D < 1200 ? 0.2f : 0.35f), "il se voit encore");
	}
	float Lo = 2, Hi = 0, Jump = 0, G0 = Gust(0);
	for (double T = 0; T < 3600; T += 0.05) { const float G = Gust(T); Lo = std::min(Lo, G); Hi = std::max(Hi, G); Jump = std::max(Jump, std::fabs(G - G0)); G0 = G; }
	Check(Lo > 0.5f && Hi <= 1.f && Hi > 0.95f && Jump < 0.05f, "les rafales varient sans a-coup");
	std::mt19937 R(5); std::uniform_real_distribution<float> U(0, 1);
	int Last = None, Num[Kinds] = {}; bool bTwice = false; double Blow = 0, All = 0;
	for (int i = 0; i < 20000; ++i) { const int K = Next(Last, U(R)); bTwice |= K == Big && Last == Big; ++Num[K]; Last = K; const float L = Life(K, U(R)); Blow += L; All += L + Calm(U(R)); }
	Check(!bTwice, "jamais deux grosses de suite");
	std::printf("        grosses : %d %%, sable en l'air : %d %% du temps, une tempete toutes les %.1f min\n", Num[Big] / 200, int(100 * Blow / All), All / 20000 / 60);
	Check(Blow / All < 0.4, "le beau temps reste la regle");
	std::printf(Bad ? "%d defauts\n" : "tout est bon\n", Bad);
	return Bad;
}
