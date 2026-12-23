// Cadrage du couch coop, sans aucune dépendance à Unreal : se compile et se vérifie avec g++ seul
// (Outils/VerifCouch). La caméra regarde vers +X, inclinée vers le sol, comme celle des héros.
#pragma once

#include <cmath>

namespace ArcCouchFrame
{
	constexpr float PitchDeg = 56.f;
	constexpr float FovDeg = 55.f;        // horizontal, comme la caméra des héros
	constexpr float MinDist = 1900.f;     // groupe serré : un peu plus près que la caméra solo
	constexpr float SplitDist = 2700.f;   // au-delà, les héros deviendraient trop petits : on coupe l'écran
	constexpr float MergeDist = 2350.f;   // on recolle nettement plus tôt, pour ne pas clignoter à la limite
	constexpr float MergeDelay = 0.35f;
	constexpr float MarginX = 0.86f;      // part de l'image où les héros restent
	constexpr float MarginY = 0.70f;
	constexpr float Lift = 0.12f;         // tout le groupe est remonté : les panneaux des joueurs occupent le bas

	constexpr float HeroArm = 2000.f;     // recul de la caméra propre à chaque héros, zoom par défaut

	/**
	 * Champ horizontal d'une vue d'écran coupé, large de Share (1 = tout l'écran). À deux ou trois colonnes, les héros
	 * gardent exactement la taille qu'ils avaient au moment de la coupure. En quarts d'écran, deux fois moins hauts,
	 * on montre un peu plus large pour garder les ennemis en vue.
	 */
	inline float SplitFov(int Players)
	{
		const float Share = Players == 3 ? 1.f / 3.f : 0.5f;
		const float Wider = Players >= 4 ? 1.2f : 1.f;
		const float Tan = std::tan(FovDeg * 0.5f * 3.14159265f / 180.f) * Share * Wider * SplitDist / HeroArm;
		return 2.f * std::atan(Tan) * 180.f / 3.14159265f;
	}

	struct FPoint { float X, Y, Z; };
	struct FFrame { FPoint Center; float Dist; };

	/** Position d'un point à l'écran, de -1 à 1 (droite, haut), pour une caméra à Dist de Center. */
	inline void ToScreen(const FPoint& P, const FFrame& F, float Aspect, float& SX, float& SY)
	{
		const float A = PitchDeg * 3.14159265f / 180.f;
		const float TanH = std::tan(FovDeg * 0.5f * 3.14159265f / 180.f);
		const float DX = P.X - F.Center.X, DY = P.Y - F.Center.Y, DZ = P.Z - F.Center.Z;
		const float Depth = F.Dist + DX * std::cos(A) - DZ * std::sin(A);
		SX = DY / (Depth * TanH);
		SY = (DX * std::sin(A) + DZ * std::cos(A)) / (Depth * TanH / Aspect);
	}

	/** Plus petit cadrage qui montre tous les points. */
	inline FFrame Fit(const FPoint* P, int N, float Aspect)
	{
		FFrame F{ {0, 0, 0}, MinDist };
		if (N <= 0) return F;
		FPoint Lo = P[0], Hi = P[0];
		for (int i = 1; i < N; ++i)
		{
			Lo.X = std::fmin(Lo.X, P[i].X); Hi.X = std::fmax(Hi.X, P[i].X);
			Lo.Y = std::fmin(Lo.Y, P[i].Y); Hi.Y = std::fmax(Hi.Y, P[i].Y);
			Lo.Z = std::fmin(Lo.Z, P[i].Z); Hi.Z = std::fmax(Hi.Z, P[i].Z);
		}
		F.Center = { (Lo.X + Hi.X) * 0.5f, (Lo.Y + Hi.Y) * 0.5f, (Lo.Z + Hi.Z) * 0.5f };
		const float A = PitchDeg * 3.14159265f / 180.f;
		const float TanH = std::tan(FovDeg * 0.5f * 3.14159265f / 180.f);
		const float TanV = TanH / Aspect;
		for (int i = 0; i < N; ++i)
		{
			const float DX = P[i].X - F.Center.X, DY = P[i].Y - F.Center.Y, DZ = P[i].Z - F.Center.Z;
			const float Along = DX * std::cos(A) - DZ * std::sin(A);
			const float Up = DX * std::sin(A) + DZ * std::cos(A);
			F.Dist = std::fmax(F.Dist, std::fabs(DY) / (TanH * MarginX) - Along);
			F.Dist = std::fmax(F.Dist, std::fabs(Up) / (TanV * MarginY) - Along);
		}
		F.Center.X -= Lift * F.Dist * TanV / std::sin(A);
		return F;
	}

	/** Même image ou écran coupé, avec un seuil différent dans chaque sens. */
	struct FSplitter
	{
		bool bSplit = false;
		float Close = 0.f; // temps passé assez près pour recoller

		bool Update(float NeededDist, float Dt)
		{
			if (!bSplit)
			{
				bSplit = NeededDist > SplitDist;
				Close = 0.f;
			}
			else
			{
				Close = NeededDist < MergeDist ? Close + Dt : 0.f;
				if (Close >= MergeDelay) bSplit = false;
			}
			return bSplit;
		}
	};
}
