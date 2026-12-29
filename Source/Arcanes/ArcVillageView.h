// Cadrage de la rue du village, sans dépendance à Unreal. La rue est bien plus longue que l'image : la vue suit le groupe et
// garde la place devant lui, vers le bout du village. Dans les bâtiments, c'est le cadrage ordinaire des salles.
// ArcCouchFrame::Fit ne sert pas ici : il cherche à cadrer un sol, et la vue calme montre l'horizon.
#pragma once

#include "ArcCouchFrame.h"
#include "ArcVillageCore.h"

namespace ArcVillage
{
	/** La vue d'une rue. Fight : de 0 (on se promène) à 1 (on se bat). View.Pitch est rempli ici. */
	inline ArcCouchFrame::FFrame StreetFrame(const ArcCouchFrame::FPoint* Heroes, int N, float Aspect, float Fight, ArcCouchFrame::FAngle& View)
	{
		View = {};
		View.Pitch = PitchCalm + (PitchFight - PitchCalm) * Fight;
		float Y0 = 1e9f, Y1 = -1e9f;
		for (int i = 0; i < N; ++i) { Y0 = std::fmin(Y0, Heroes[i].Y); Y1 = std::fmax(Y1, Heroes[i].Y); }
		// au milieu de la rue, elle regarde le bout du village ; elle ne suit un héros au bord qu'en partie
		const float Follow = 0.6f + 0.2f * Fight, Feet = FeetCalm + (FeetFight - FeetCalm) * Fight;
		ArcCouchFrame::FFrame F{ { 0, (Y0 + Y1) * 0.5f * Follow, 0 }, ViewCalm + (ViewFight - ViewCalm) * Fight };
		for (int Step = 0; Step < 40; ++Step, F.Dist *= 1.04f)
		{
			F = ArcCouchFrame::Lower(F, Heroes, N, Aspect, Feet, View);
			bool bAll = true;
			for (int i = 0; i < N && bAll; ++i) for (int k = 0; k < 4 && bAll; ++k)
			{
				const ArcCouchFrame::FPoint P{ Heroes[i].X, Heroes[i].Y + (k & 1 ? 1.f : -1.f) * ArcCouchFrame::HeroSide, Heroes[i].Z + (k & 2 ? ArcCouchFrame::HeroHead : 0.f) };
				float SX, SY;
				ArcCouchFrame::ToScreen(P, F, Aspect, SX, SY, View);
				bAll = std::fabs(SX) < ArcCouchFrame::MarginX && SY < ArcCouchFrame::BannerLow && SY > -ArcCouchFrame::MarginLow;
			}
			if (bAll) break;
		}
		return F;
	}
}
