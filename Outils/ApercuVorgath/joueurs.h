// Joueurs simulés de l'aperçu de Vorgath : ils voient l'annonce, mettent un temps à réagir, puis prennent la meilleure sortie.
#pragma once
#include "ArcVorgathCore.h"
#include <algorithm>
#include <cmath>
using namespace ArcMap;
using namespace ArcVorgath;

constexpr float Dt = 1.f / 30.f, Rad = 3.14159265f / 180.f, HeroSpeed = 570.f, HeroR = 34.f;
inline float Gap(FPt A, FPt B) { return std::hypot(A.X - B.X, A.Y - B.Y); }

/** Un coup annoncé depuis T secondes. */
struct FThreat
{
	EMove M = EMove::Rien; FBreath B; FPt At; float Yaw = 0, T = 0; bool bHit = false, bOld = false;
	bool IsJet() const { return IsBreath(M) || B.bSky; }
	bool Exists() const { return M != EMove::Rien || B.bSky; }
	float Warn() const { return IsJet() ? B.Warn() : WarnOf(M); }
};

/** Le coup touche-t-il ce joueur s'il part tout de suite dans cette direction ? Rend l'instant du coup, ou -1. */
inline float HitAlong(const FMap& M, const FThreat& Th, FPt P, float Dir, float Speed)
{
	float Prev = Th.T;
	for (float T = Th.T; T < 4.f; T += Dt)
	{
		const FPt Q{ P.X + std::cos(Dir) * Speed * Dt, P.Y + std::sin(Dir) * Speed * Dt };
		if (Speed > 0 && M.Free(Q.X, Q.Y, HeroR)) P = Q;
		if (Th.IsJet()) { const float A = Prev - Th.B.Warn(), B = T - Th.B.Warn(); if (B > 0 && Th.B.Touches(std::max(0.f, A), B, P, HeroR)) return T; if (A > Th.B.Sweep()) break; }
		else if (T >= WarnOf(Th.M)) return Reaches(Th.M, Th.At, Th.Yaw, P, HeroR) ? T : -1.f;
		Prev = T;
	}
	return -1.f;
}

/** La meilleure des 16 directions, ou -1 s'il n'a rien à craindre. */
template <typename FRandom>
int Escape(const FMap& M, const FThreat& Th, FPt P, FRandom&& Rnd)
{
	if (HitAlong(M, Th, P, 0, 0) < 0) return -1;
	int Dir = 0; float Best = -2;
	for (int k = 0; k < 16; ++k) { const float H = HitAlong(M, Th, P, k * 22.5f * Rad, HeroSpeed), V = H < 0 ? 100 + Rnd() : H; if (V > Best) { Best = V; Dir = k; } }
	return Dir;
}

/** Avance d'un pas dans cette direction, en glissant le long des murs. */
inline FPt Run(const FMap& M, FPt P, FPt Go, float Speed)
{
	if (std::hypot(Go.X, Go.Y) < 0.1f) return P;
	for (float Slide : { 0.f, 50.f, -50.f, 90.f, -90.f })
	{
		const float C = std::cos(Slide * Rad), S = std::sin(Slide * Rad);
		const FPt Q{ P.X + (Go.X * C - Go.Y * S) * Speed * Dt, P.Y + (Go.X * S + Go.Y * C) * Speed * Dt };
		if (M.Free(Q.X, Q.Y, HeroR) && M.RoomAt(Q.X, Q.Y) == BossRoom) return Q;
	}
	return P;
}
