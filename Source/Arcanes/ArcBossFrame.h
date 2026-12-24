// Un grand boss au fond de la salle ne passe pas derrière sa barre de vie : la caméra se lève, et recule un peu s'il le faut.
// Aucune dépendance à Unreal, comme ArcCouchFrame.h : Outils/ApercuVorgath le vérifie avec exactement le même code.
#pragma once

#include "ArcCouchFrame.h"

namespace ArcBossFrame
{
	constexpr float BarLow = 0.56f;   // bas de la barre, de son nom et de la ligne d'état (ArcHUDBoss.cpp), de -1 à 1
	constexpr float FeetLow = 0.8f;   // les héros restent au-dessus des sorts et des panneaux
	constexpr float MaxBack = 1.3f;   // recul au plus

	constexpr float RiseTime = 1.2f;  // la caméra se lève quand il se pose
	constexpr float FallTime = 2.2f;  // et revient quand il s'envole, sans à-coup

	/** De 0 (vue ordinaire) à 1 (vue levée), sans départ ni arrêt brusques. */
	struct FLift
	{
		float Way = 0.f, Speed = 0.f;

		void Step(bool bUp, float Dt)
		{
			// ressort amorti juste ce qu'il faut : même s'il change d'avis en route, la vitesse ne saute jamais
			const float Goal = bUp ? 1.f : 0.f, W = 6.f / (bUp ? RiseTime : FallTime);
			for (float Left = std::fmin(Dt, 0.25f); Left > 0.f; Left -= 0.01f)
			{
				const float H = std::fmin(Left, 0.01f);
				Speed += (W * W * (Goal - Way) - 2.f * W * Speed) * H;
				Way += Speed * H;
			}
			if (!bUp && Way < 0.002f && std::fabs(Speed) < 0.01f) { Way = 0.f; Speed = 0.f; }
		}
		bool IsOn() const { return Way > 0.f; }
	};

	/** Entre deux cadrages de même angle qui montrent un héros, tous le montrent. */
	inline ArcCouchFrame::FFrame Mix(const ArcCouchFrame::FFrame& A, const ArcCouchFrame::FFrame& B, float K)
	{
		K = std::fmin(std::fmax(K, 0.f), 1.f);
		return { { A.Center.X + (B.Center.X - A.Center.X) * K, A.Center.Y + (B.Center.Y - A.Center.Y) * K, A.Center.Z + (B.Center.Z - A.Center.Z) * K }, A.Dist + (B.Dist - A.Dist) * K };
	}

	/** Head : le haut de sa tête. Heroes : leurs pieds. */
	inline ArcCouchFrame::FFrame UnderBar(const ArcCouchFrame::FFrame& From, const ArcCouchFrame::FPoint& Head, const ArcCouchFrame::FPoint* Heroes, int N, float Aspect, ArcCouchFrame::FAngle View = {})
	{
		using namespace ArcCouchFrame;
		const float A = Rad(View.Pitch), S = std::sin(A), C = std::cos(A), T = std::tan(Rad(FovDeg) * 0.5f) / Aspect;
		ArcCouchFrame::FFrame F = From; // Unreal a aussi un FFrame
		float Bad = 0.f, Good = 0.f; // recul par pas, puis au plus juste : par pas seulement, la caméra avance par à-coups quand le boss marche
		int Fine = 0;
		for (;;)
		{
			// place de la caméra, vers le fond : assez loin pour sa tête, pas trop pour les pieds des héros
			const float X = Turn(From.Center, View.Yaw).X, Up = Head.Z - F.Center.Z;
			const float Lo = Turn(Head, View.Yaw).X - (BarLow * T * (F.Dist - Up * S) - Up * C) / (S - BarLow * T * C);
			float Hi = 1e9f;
			for (int i = 0; i < N; ++i)
			{
				const float Foot = Heroes[i].Z - F.Center.Z;
				Hi = std::fmin(Hi, Turn(Heroes[i], View.Yaw).X + (FeetLow * T * (F.Dist - Foot * S) + Foot * C) / (S + FeetLow * T * C));
			}
			const float Move = std::fmax(0.f, std::fmin(Lo, Hi) - X);
			const FPoint D = Turn({ Move, 0.f, 0.f }, -View.Yaw);
			F.Center.X = From.Center.X + D.X;
			F.Center.Y = From.Center.Y + D.Y;
			// en avançant, un héros peut sortir par le côté
			bool bWide = true;
			for (int i = 0; i < N && Move > 0.f; ++i) for (int k = 0; k < 2; ++k)
			{
				float SX, SY;
				ToScreen({ Heroes[i].X, Heroes[i].Y, Heroes[i].Z + k * HeroHead }, F, Aspect, SX, SY, View);
				bWide &= std::fabs(SX) < MarginX;
			}
			if ((Lo <= std::fmax(X, Hi) && bWide) || F.Dist >= From.Dist * MaxBack)
			{
				if (F.Dist <= From.Dist || Fine >= 10) return F;
				Good = F.Dist;
			}
			else Bad = F.Dist;
			if (Good <= 0.f) F.Dist *= 1.02f;
			else F.Dist = ++Fine >= 10 ? Good : (Bad + Good) * 0.5f;
		}
	}
}
