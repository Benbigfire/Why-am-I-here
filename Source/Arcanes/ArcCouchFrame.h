// Cadrage du jeu, seul ou à plusieurs, sans aucune dépendance à Unreal : se compile et se vérifie avec g++ seul
// (Outils/VerifCouch). La caméra regarde vers +X, inclinée vers le sol, et montre toute la salle : jamais d'écran coupé.
#pragma once

#include <cmath>

namespace ArcCouchFrame
{
	constexpr float PitchDeg = 42.f;
	constexpr float YawDeg = 20.f;
	constexpr float FovDeg = 55.f;        // horizontal
	constexpr float MarginX = 0.97f;      // part de l'image où la salle tient, de -1 à 1
	constexpr float MarginTop = 0.97f;
	constexpr float MarginLow = 0.84f;    // les sorts et les panneaux des joueurs occupent le bas
	constexpr float Lowered = 0.4f;       // place de la salle quand l'image est plus haute qu'elle : 0 en haut, 1 en bas
	constexpr float WallShown = 200.f;    // hauteur visible du mur du fond
	constexpr float HeroRoom = 700.f;     // place gardée autour de chaque héros quand le groupe est entre deux salles

	struct FPoint { float X, Y, Z; };
	struct FFrame { FPoint Center; float Dist; };

	inline float Rad(float Deg) { return Deg * 3.14159265f / 180.f; }

	/** Angle de vue : Pitch, au-dessus de l'horizon ; Yaw, tourné vers la droite. */
	struct FAngle { float Pitch = PitchDeg, Yaw = YawDeg; };

	/** Un point dans l'axe de la caméra : X devant elle, au sol ; Y à sa droite. */
	inline FPoint Turn(const FPoint& P, float Yaw)
	{
		const float C = std::cos(Rad(Yaw)), S = std::sin(Rad(Yaw));
		return { P.X * C + P.Y * S, P.Y * C - P.X * S, P.Z };
	}

	/** Position d'un point à l'écran, de -1 à 1 (droite, haut), pour une caméra à Dist de Center. */
	inline void ToScreen(const FPoint& P, const FFrame& F, float Aspect, float& SX, float& SY, FAngle View = {})
	{
		const float A = Rad(View.Pitch), TanH = std::tan(Rad(FovDeg) * 0.5f);
		const FPoint D = Turn({ P.X - F.Center.X, P.Y - F.Center.Y, P.Z - F.Center.Z }, View.Yaw);
		const float Depth = F.Dist + D.X * std::cos(A) - D.Z * std::sin(A);
		SX = D.Y / (Depth * TanH);
		SY = (D.X * std::sin(A) + D.Z * std::cos(A)) / (Depth * TanH / Aspect);
	}

	/** Le cadrage le plus proche qui montre tous ces points. */
	inline FFrame Fit(const FPoint* P, int N, float Aspect, FAngle View = {})
	{
		FFrame F{ {0, 0, 0}, 2000.f };
		if (N <= 0) return F;
		for (int i = 0; i < N; ++i) F.Center.Z = i ? std::fmin(F.Center.Z, P[i].Z) : P[i].Z;
		const float A = Rad(View.Pitch), S = std::sin(A), C = std::cos(A);
		const float TanH = std::tan(Rad(FovDeg) * 0.5f), Top = MarginTop * TanH / Aspect, Low = MarginLow * TanH / Aspect;
		float X = 0.f, Y = 0.f;
		// À distance donnée, chaque point borne la place de la caméra ; on cherche la plus petite distance où il en reste une.
		auto Try = [&](float Dist)
		{
			float Lo = -1e9f, Hi = 1e9f;
			for (int i = 0; i < N; ++i)
			{
				const FPoint Q = Turn(P[i], View.Yaw);
				const float DZ = Q.Z - F.Center.Z, D0 = Dist - DZ * S, U0 = DZ * C;
				Lo = std::fmax(Lo, Q.X - (Top * D0 - U0) / (S - Top * C)); // sous le haut de l'image
				Hi = std::fmin(Hi, Q.X + (Low * D0 + U0) / (S + Low * C)); // au-dessus du bas
			}
			X = Lo + (Hi - Lo) * Lowered; // Lo : la salle en haut de l'image ; Hi : en bas
			float Y0 = -1e9f, Y1 = 1e9f;
			for (int i = 0; i < N; ++i)
			{
				const FPoint Q = Turn(P[i], View.Yaw);
				const float Wide = TanH * MarginX * (Dist - (Q.Z - F.Center.Z) * S + (Q.X - X) * C);
				Y0 = std::fmax(Y0, Q.Y - Wide);
				Y1 = std::fmin(Y1, Q.Y + Wide);
			}
			Y = (Y0 + Y1) * 0.5f;
			return Lo <= Hi && Y0 <= Y1;
		};
		float Near = 500.f, Far = 40000.f;
		for (int k = 0; k < 24; ++k)
		{
			const float Mid = (Near + Far) * 0.5f;
			(Try(Mid) ? Far : Near) = Mid;
		}
		Try(F.Dist = Far);
		const FPoint Back = Turn({ X, Y, F.Center.Z }, -View.Yaw);
		F.Center.X = Back.X; F.Center.Y = Back.Y;
		return F;
	}
}
