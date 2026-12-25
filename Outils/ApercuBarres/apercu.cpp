// Joue un faux combat par boss et écrit les images à dessiner. Usage : apercu <boss 1-5> <images par seconde>
#include "ArcBossBarCore.h"
#include <cstdio>
#include <cstdlib>
#include <cmath>
using namespace ArcBossBar;
int main(int N, char** V)
{
	const int T = N > 1 ? std::atoi(V[1]) : 1; const float Fps = N > 2 ? float(std::atof(V[2])) : 30.f;
	FBar B; FInput In; In.Theme = ETheme(T);
	const float Fight = 9.f, End = 11.4f;
	int Most = 0;
	for (int f = 0; f < int(End * Fps); ++f)
	{
		const float S = f / Fps;
		if (S < Fight)
		{
			// des coups par paquets, un long répit au milieu
			float P = 1.f;
			for (int h = 0; h < 40; ++h) { const float At = 1.2f + h * 0.195f; if (S > At) P -= (h % 5 == 0 ? 0.052f : h % 5 < 3 ? 0.02f : 0.012f); }
			In.Pct = P < 0.04f ? 0.04f : P;
			In.bExposed = T == 1 || T == 5 ? std::fmod(S + 1.5f, 4.4f) > 2.2f : true;
			In.bFury = In.Pct < (T == 2 ? 0.5f : T == 3 ? 0.25f : 0.f);
			B.Update(In, 1.f / Fps);
		}
		else { B.Die(); B.UpdateDeath(1.f / Fps); }
		B.Draw();
		if (B.Num > Most) Most = B.Num;
		std::printf("[%.3f,%d,%.3f,[", B.Alpha() * (B.IsVisible() ? 1 : 0), In.bExposed + 2 * In.bFury, In.Pct);
		for (int i = 0; i < B.Num; ++i)
		{
			const FQuad& Q = B.Quads[i];
			std::printf("%s[\"%s\",%.2f,%.2f,%.2f,%.2f,%.4f,%.4f,%.4f,%.4f,%.2f,%.3f,%.3f,%.3f,%.3f]", i ? "," : "", ImageName(Q.Image), Q.X, Q.Y, Q.W, Q.H, Q.U0, Q.V0, Q.U1, Q.V1, Q.Angle, Q.Px, Q.Py, Q.R, Q.A);
		}
		std::printf("]]\n");
	}
	std::fprintf(stderr, "au plus %d images a la fois\n", Most);
}
