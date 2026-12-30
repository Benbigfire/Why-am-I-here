// Vérifie sans Unreal l'état soûl (ArcSoulCore.h).
// g++ -std=c++20 -Wall -Wextra -I../../Source/Arcanes verif.cpp -o /tmp/bagarre && /tmp/bagarre
#include "ArcSoulCore.h"
#include <algorithm>
#include <cstdio>
#include <random>
static int Bad = 0;
static void Ok(bool B, const char* What) { if (!B) ++Bad; std::printf("%s  %s\n", B ? "ok   " : "RATÉ ", What); }

static void Soul()
{
	using namespace ArcSoul;
	// 1080p, caméra à 20 m : environ 1,35 pixel par cm
	const float Px = 1.35f, Dt = 1.f / 60.f;
	float W = 0.f, Most = 0.f, Fast = 0.f, Jerk = 0.f, Vx = 0.f, Vy = 0.f;
	FSway Was;
	for (int I = 0; I < 60 * 40; ++I)
	{
		W = Fade(W, I > 60 && I < 60 * 30, Dt);
		const FSway S = SwayAt(1000.0 + I * Dt, W);
		const float Nx = (S.X - Was.X) / Dt, Ny = (S.Y - Was.Y) / Dt;
		if (I) { Fast = std::max(Fast, std::hypot(Nx, Ny)); Jerk = std::max(Jerk, std::hypot(Nx - Vx, Ny - Vy)); }
		Vx = Nx; Vy = Ny; Was = S;
		Most = std::max(Most, std::hypot(S.X, S.Y));
	}
	std::printf("       image : au plus %.0f pixels, %.0f pixels/s\n", Most * Px, Fast * Px);
	Ok(Most * Px < 20.f, "l'image se déplace de moins de 20 pixels");
	Ok(Fast * Px < 45.f, "et lentement");
	Ok(Jerk * Px < 12.f, "sans à-coup, au début et à la fin aussi");
	Ok(W == 0.f && Was.X == 0.f, "sobre : l'image ne bouge plus du tout");
	Ok(ScreenChoice(0) == 1.f && ScreenChoice(1) < 0.5f && ScreenChoice(2) == 0.f, "option : normal, léger, coupé");
	std::mt19937 R(3); std::uniform_real_distribution<float> U(0.f, 1.f);
	int N = 0, Zero = 0;
	for (int I = 0; I < 20000; ++I) { N += Misses(U(R), 1.f); Zero += Misses(U(R), 0.f); }
	std::printf("       coups ratés par un ennemi soûl : %.0f %%\n", N / 200.f);
	Ok(N > 8000 && N < 10000 && Zero == 0, "il rate un peu moins d'un coup sur deux ; jamais avec DrunkClumsy 0");
	float V = 0.f, Mean = 0.f;
	for (int I = 0; I < 6000; ++I) { const float A = VeerAt(I * 0.02, 2.f, 1.f); V = std::max(V, std::fabs(A)); Mean += A / 6000; }
	Ok(V <= Veer && V > 20.f && std::fabs(Mean) < 3.f, "il zigzague, mais arrive quand même");
}

int main()
{
	Soul();
	std::printf(Bad ? "%d RATÉ(S)\n" : "Tout est bon.\n", Bad);
	return Bad;
}
