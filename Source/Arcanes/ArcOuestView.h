// Cadrage de la grande carte, sans dépendance à Unreal : la vue suit le héros, plongeante comme dans la tour, et recule un peu au combat.
// C'est la caméra « Ancienne » du menu Debug ; celle du jeu en solo est dans ArcSoloCore.h. Une vue plus basse montrerait l'horizon : il faudrait alors charger
// les quartiers de plus loin (ArcOuestCore.h, LoadAt et MustAt).
#pragma once

#include "ArcCouchFrame.h"

namespace ArcOuest
{
	constexpr float ViewCalm = 2300.f, ViewFight = 2600.f; // recul de la caméra
	constexpr float Ahead = 170.f;                         // le héros un peu sous le milieu : on voit mieux où l'on va

	/** Fight : de 0 (on se promène) à 1 (on se bat). */
	inline ArcCouchFrame::FFrame Frame(const ArcCouchFrame::FPoint* Heroes, int N, float Aspect, float Fight)
	{
		ArcCouchFrame::FPoint C{ 0, 0, 0 };
		for (int i = 0; i < N; ++i) { C.X += Heroes[i].X / N; C.Y += Heroes[i].Y / N; C.Z += Heroes[i].Z / N; }
		C.X += Ahead;
		return ArcCouchFrame::UnderBanner({ C, ViewCalm + (ViewFight - ViewCalm) * Fight }, Heroes, N, Aspect);
	}
}
