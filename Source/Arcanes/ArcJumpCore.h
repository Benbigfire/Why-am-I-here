// Le petit saut, sur la touche de la roulade : devant un canal ou un obstacle bas, on le passe d'un bond au lieu de rouler.
// Sans Unreal : essai dans Outils/VerifSaut. Le mouvement est dans AArcHero (StartJump, Tick).
#pragma once

#include "ArcMapCore.h"

#include <algorithm>
#include <cmath>

namespace ArcJump
{
	constexpr float Time = 0.55f;      // en l'air
	constexpr float High = 130.f;      // au sommet, à la moitié du saut
	constexpr float HoldMax = 0.2f;    // suspendu au sommet, au plus, pour une attaque en l'air
	constexpr float Shortest = 300.f, Longest = 640.f; // un canal de 3 m passé en biais
	constexpr float Look = 230.f;      // l'eau ou l'obstacle est à moins que cela devant le héros
	constexpr float Body = 45.f;       // un peu plus que le rayon d'un héros

	/** Un obstacle à cet endroit ? Bas : on saute par-dessus. */
	inline bool Blocked(const ArcMap::FMap& M, float X, float Y, bool bLow)
	{
		for (const ArcMap::FPost& P : M.Posts) if ((P.H <= ArcMap::ShotH) == bLow && std::hypot(P.X - X, P.Y - Y) < P.R + Body) return true;
		return false;
	}

	/** Peut-on se poser ici, au sec et sans rien toucher ? */
	inline bool Dry(const ArcMap::FMap& M, float X, float Y)
	{
		const ArcMap::ECell C = M.At(X, Y);
		return (C == ArcMap::ECell::Sol || C == ArcMap::ECell::Pont) && M.Free(X, Y, Body);
	}

	/** Longueur du saut depuis ce point, dans cette direction unitaire ; 0 : rien à sauter, ou pas la place de se poser, donc une roulade. */
	inline float Reach(const ArcMap::FMap& M, ArcMap::FPt From, ArcMap::FPt Dir)
	{
		constexpr float Step = 20.f;
		const int Room = M.RoomAt(From.X, From.Y);
		const bool bWet = M.At(From.X, From.Y) == ArcMap::ECell::Eau;
		float First = bWet ? 0.f : -1.f; // où commence ce qu'on saute
		for (float S = Step; S <= Longest; S += Step)
		{
			const float X = From.X + Dir.X * S, Y = From.Y + Dir.Y * S;
			if (M.RoomAt(X, Y) != Room || M.WallGap(X, Y) < Body || Blocked(M, X, Y, false)) return 0.f; // un mur ou un pilier
			if (First < 0.f)
			{
				if (S > Look) return 0.f;
				if (M.At(X, Y) == ArcMap::ECell::Eau || Blocked(M, X, Y, true)) First = S;
				continue;
			}
			// se poser un pas après le bord, pas dessus
			if (S >= Shortest && Dry(M, X, Y) && Dry(M, X - Dir.X * Step * 1.5f, Y - Dir.Y * Step * 1.5f)) return S;
		}
		return 0.f;
	}

	/** Vitesse verticale, Left : temps qui reste (Time au départ, 0 à l'arrivée). */
	inline float Rise(float Left) { return 4.f * High / Time * (2.f * std::min(1.f, std::max(0.f, Left / Time)) - 1.f); }
}
