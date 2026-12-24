// Cadrage du jeu, seul ou à plusieurs, sans aucune dépendance à Unreal : se compile et se vérifie avec g++ seul
// (Outils/VerifCouch). La caméra regarde vers +X, inclinée vers le sol, et montre toute la salle : jamais d'écran coupé.
#pragma once

#include <cmath>

namespace ArcCouchFrame
{
	constexpr float PitchDeg = 56.f;
	constexpr float FovDeg = 55.f;        // horizontal
	constexpr float MarginX = 0.97f;      // part de l'image où la salle tient, de -1 à 1
	constexpr float MarginTop = 0.97f;
	constexpr float MarginLow = 0.84f;    // les sorts et les panneaux des joueurs occupent le bas
	constexpr float WallShown = 200.f;    // hauteur visible du mur du fond
	constexpr float HeroRoom = 700.f;     // place gardée autour de chaque héros quand le groupe est entre deux salles

	struct FPoint { float X, Y, Z; };
	struct FFrame { FPoint Center; float Dist; };

	inline float Rad(float Deg) { return Deg * 3.14159265f / 180.f; }

	/** Position d'un point à l'écran, de -1 à 1 (droite, haut), pour une caméra à Dist de Center. */
	inline void ToScreen(const FPoint& P, const FFrame& F, float Aspect, float& SX, float& SY)
	{
		const float A = Rad(PitchDeg), TanH = std::tan(Rad(FovDeg) * 0.5f);
		const float DX = P.X - F.Center.X, DY = P.Y - F.Center.Y, DZ = P.Z - F.Center.Z;
		const float Depth = F.Dist + DX * std::cos(A) - DZ * std::sin(A);
		SX = DY / (Depth * TanH);
		SY = (DX * std::sin(A) + DZ * std::cos(A)) / (Depth * TanH / Aspect);
	}

	/** Le cadrage le plus proche qui montre tous ces points. */
	inline FFrame Fit(const FPoint* P, int N, float Aspect)
	{
		FFrame F{ {0, 0, 0}, 2000.f };
		if (N <= 0) return F;
		float Y0 = P[0].Y, Y1 = P[0].Y, Z0 = P[0].Z;
		for (int i = 1; i < N; ++i)
		{
			Y0 = std::fmin(Y0, P[i].Y); Y1 = std::fmax(Y1, P[i].Y);
			Z0 = std::fmin(Z0, P[i].Z);
		}
		F.Center.Y = (Y0 + Y1) * 0.5f;
		F.Center.Z = Z0;
		const float A = Rad(PitchDeg), S = std::sin(A), C = std::cos(A);
		const float TanH = std::tan(Rad(FovDeg) * 0.5f), TanV = TanH / Aspect;
		// À distance donnée, chaque point borne l'avancée de la caméra des deux côtés ; on cherche la plus petite distance possible.
		auto Try = [&](float Dist)
		{
			float Lo = -1e9f, Hi = 1e9f;
			for (int i = 0; i < N; ++i)
			{
				const float DZ = P[i].Z - F.Center.Z, D0 = Dist - DZ * S, U0 = DZ * C, Top = MarginTop * TanV, Low = MarginLow * TanV;
				const float Side = std::fabs(P[i].Y - F.Center.Y) / (TanH * MarginX);
				Lo = std::fmax(Lo, P[i].X - (Top * D0 - U0) / (S - Top * C)); // sous le haut de l'image
				Hi = std::fmin(Hi, P[i].X + (Low * D0 + U0) / (S + Low * C)); // au-dessus du bas
				Hi = std::fmin(Hi, P[i].X - (Side - D0) / C);                 // entre les bords
			}
			F.Center.X = (Lo + Hi) * 0.5f;
			return Lo <= Hi;
		};
		float Near = 500.f, Far = 40000.f;
		for (int k = 0; k < 24; ++k)
		{
			const float Mid = (Near + Far) * 0.5f;
			(Try(Mid) ? Far : Near) = Mid;
		}
		Try(F.Dist = Far);
		return F;
	}
}
