// Un grand boss au fond de la salle ne passe pas derrière sa barre de vie : la caméra se lève, et recule un peu s'il le faut.
// Aucune dépendance à Unreal, comme ArcCouchFrame.h : Outils/ApercuVorgath le vérifie avec exactement le même code.
#pragma once

#include "ArcCouchFrame.h"

namespace ArcBossFrame
{
	constexpr float BarLow = 0.56f;   // bas de la barre, de son nom et de la ligne d'état (ArcHUDBoss.cpp), de -1 à 1
	constexpr float FeetLow = 0.8f;   // les héros restent au-dessus des sorts et des panneaux
	constexpr float MaxBack = 1.3f;   // recul au plus

	/** Head : le haut de sa tête. Heroes : leurs pieds. */
	inline ArcCouchFrame::FFrame UnderBar(const ArcCouchFrame::FFrame& From, const ArcCouchFrame::FPoint& Head, const ArcCouchFrame::FPoint* Heroes, int N, float Aspect, ArcCouchFrame::FAngle View = {})
	{
		using namespace ArcCouchFrame;
		const float A = Rad(View.Pitch), S = std::sin(A), C = std::cos(A), T = std::tan(Rad(FovDeg) * 0.5f) / Aspect;
		ArcCouchFrame::FFrame F = From; // Unreal a aussi un FFrame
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
			if ((Lo <= std::fmax(X, Hi) && bWide) || F.Dist >= From.Dist * MaxBack) return F;
			F.Dist *= 1.02f;
		}
	}
}
