#include "ArcVorgathCore.h"
#include <algorithm>
#include <cmath>
#include <utility>

namespace ArcVorgath
{
	namespace
	{
		constexpr float Deg = 3.14159265f / 180.f;
		constexpr float JetNear = 70.f, JetFar = 195.f; // demi-largeur du jet, à la gueule et au bout
		constexpr float JetRate = 95.f;                 // morceaux par seconde : assez serrés pour ne faire qu'un seul jet

		float Dist(FPt A, FPt B) { return std::hypot(A.X - B.X, A.Y - B.Y); }
		float YawTo(FPt A, FPt B) { return std::atan2(B.Y - A.Y, B.X - A.X) / Deg; }
		FPt Ahead(FPt P, float Yaw, float D) { return { P.X + std::cos(Yaw * Deg) * D, P.Y + std::sin(Yaw * Deg) * D }; }
		float Clamp(float V, float A, float B) { return V < A ? A : V > B ? B : V; }
		float Mix(float A, float B, float K) { return A + (B - A) * K; }
		/** Hasard fixe pour un numéro, entre 0 et 1 : tous les joueurs voient le même jet. */
		float Hash(int N, float Salt) { const float V = std::sin(N * 12.9898f + Salt * 78.233f) * 43758.547f; return V - std::floor(V); }

		float SegmentGap(FPt P, FPt A, FPt B, float& K)
		{
			const float X = B.X - A.X, Y = B.Y - A.Y, L = X * X + Y * Y;
			K = L < 1.f ? 0.f : Clamp(((P.X - A.X) * X + (P.Y - A.Y) * Y) / L, 0.f, 1.f);
			return Dist(P, { A.X + X * K, A.Y + Y * K });
		}

		/** Distance au premier mur de la salle dans cette direction, Most au plus. */
		float ToWall(const ArcMap::FMap& Map, int Room, FPt P, float Yaw, float Most)
		{
			for (float D = 0.f; D < Most; D += 6.f)
			{
				const FPt Q = Ahead(P, Yaw, D + 6.f);
				if (Map.RoomAt(Q.X, Q.Y) != Room || Map.WallGap(Q.X, Q.Y) < 0.f) return D;
			}
			return Most;
		}

		float Read(const float* V, float K)
		{
			const float F = Clamp(K, 0.f, 1.f) * FBreath::Rays;
			const int I = std::min(int(F), FBreath::Rays - 1);
			return Mix(V[I], V[I + 1], F - I);
		}
	}

	float Turn(float From, float To) { return std::remainder(To - From, 360.f); }

	float WarnOf(EMove M)
	{
		switch (M)
		{
		case EMove::Morsure: return BiteWarn;
		case EMove::GriffeG: case EMove::GriffeD: return ClawWarn;
		case EMove::Queue: return TailWarn;
		case EMove::BalaieG: case EMove::BalaieD: return BreathWarn;
		default: return 0.f;
		}
	}

	bool Reaches(EMove M, FPt Here, float Yaw, FPt P, float R)
	{
		const float D = Dist(Here, P);
		switch (M)
		{
		case EMove::Morsure: return Dist(Ahead(Here, Yaw, BiteAhead), P) <= BiteRadius + R * 0.5f;
		case EMove::Queue: return D <= TailRadius + R * 0.5f;
		case EMove::GriffeG: case EMove::GriffeD:
		{
			if (D > ClawRange + R * 0.5f) return false;
			const float Off = std::fabs(Turn(Yaw + (M == EMove::GriffeD ? ClawSide : -ClawSide), YawTo(Here, P)));
			return Off <= ClawAngle * 0.5f + std::atan2(R * 0.5f, std::max(40.f, D)) / Deg;
		}
		default: return false;
		}
	}

	// ----- Souffles -----

	float FBreath::ReachAt(float Toward) const { return Read(Reach, Turn(Yaw, Toward) / BreathAngle + 0.5f); }
	float FBreath::SideAt(float K, float S) const { return Read(S < 0.f ? SideG : SideD, K); }

	void Fence(FBreath& B, const ArcMap::FMap& Map)
	{
		const float Way = YawTo(B.A, B.B);
		// milieu de la bande : ses bouts touchent parfois un mur
		const FPt Mid{ (B.A.X + B.B.X) * 0.5f, (B.A.Y + B.B.Y) * 0.5f };
		const int Room = B.bSky ? Map.RoomAt(Mid.X, Mid.Y) : Map.RoomAt(B.From.X, B.From.Y);
		for (int i = 0; i <= FBreath::Rays; ++i)
		{
			const float K = float(i) / FBreath::Rays;
			const FPt P{ Mix(B.A.X, B.B.X, K), Mix(B.A.Y, B.B.Y, K) };
			B.Reach[i] = B.bSky ? 0.f : ToWall(Map, Room, B.From, B.Yaw + (K - 0.5f) * BreathAngle, BreathRange);
			B.SideG[i] = B.bSky ? ToWall(Map, Room, P, Way - 90.f, SkyWidth * 0.5f) : 0.f;
			B.SideD[i] = B.bSky ? ToWall(Map, Room, P, Way + 90.f, SkyWidth * 0.5f) : 0.f;
		}
	}

	FPt FBreath::End(float T) const
	{
		const float K = Clamp(T / Sweep(), 0.f, 1.f);
		// le long d'un mur, il vise le milieu de ce qui reste de la bande
		if (bSky) return Ahead({ Mix(A.X, B.X, K), Mix(A.Y, B.Y, K) }, YawTo(A, B) + 90.f, (SideAt(K, 1.f) - SideAt(K, -1.f)) * 0.5f);
		const float Aim = Yaw + Side * ArcMAnim::BreathHalf * (2.f * K - 1.f);
		return Ahead(From, Aim, std::max(BreathNear, ReachAt(Aim) - JetFar * 0.5f));
	}

	bool FBreath::Touches(float T0, float T1, FPt P, float R) const
	{
		if (T1 < 0.f || T0 > Sweep()) return false;
		const FPt E0 = End(T0), E1 = End(T1);
		float K;
		if (bSky)
		{
			if (SegmentGap(P, E0, E1, K) > SkyWidth * 0.5f + R * 0.5f) return false;
			// dans la bande annoncée, pas au-delà
			const float Long = std::max(1.f, Dist(A, B)), Ux = (B.X - A.X) / Long, Uy = (B.Y - A.Y) / Long;
			const float X = (P.X - A.X) * Ux + (P.Y - A.Y) * Uy, Y = (P.Y - A.Y) * Ux - (P.X - A.X) * Uy;
			return X > -R * 0.5f && X < Long + R * 0.5f && std::fabs(Y) <= SideAt(X / Long, Y) + R * 0.5f;
		}
		const float D = Dist(From, P);
		if (D < BreathNear || D > ReachAt(YawTo(From, P)) + R * 0.5f) return false;
		// l'instant où l'axe du jet passe au plus près du héros
		const float Y0 = YawTo(From, E0), Span = Turn(Y0, YawTo(From, E1));
		const float To = Turn(Y0, YawTo(From, P));
		const float Best = Y0 + (Span >= 0.f ? Clamp(To, 0.f, Span) : Clamp(To, Span, 0.f));
		const float Gap = SegmentGap(P, Ahead(From, Best, BreathNear), Ahead(From, Best, BreathRange), K);
		return Gap <= Mix(JetNear, JetFar, K) + R * 0.5f;
	}

	FBreath GroundBreath(const ArcMap::FMap& Map, FPt Here, float Yaw, EMove Side, float Ground)
	{
		FBreath B;
		B.From = Here; B.Yaw = Yaw; B.Side = Side == EMove::BalaieG ? -1.f : 1.f; B.Ground = Ground;
		Fence(B, Map);
		return B;
	}

	FBreath SkyBreath(const ArcMap::FMap& Map, FPt Here, float Yaw, FPt Hero, float Ground)
	{
		FBreath B;
		B.bSky = true; B.Ground = Ground;
		const float D = Dist(Here, Hero);
		const float Way = D > 60.f ? YawTo(Here, Hero) : Yaw; // il vole juste au-dessus : tout droit
		// du héros vers chaque bout, jusqu'au mur ; ce qui manque d'un côté s'ajoute de l'autre
		const int Room = Map.RoomAt(Hero.X, Hero.Y);
		const float Front = ToWall(Map, Room, Hero, Way, SkyLength), Back = std::min(D, ToWall(Map, Room, Hero, Way + 180.f, SkyLength));
		const float E = D + std::min(Front, std::max(SkyLength * 0.5f, SkyLength - Back)), S = std::max(D - Back, E - SkyLength);
		B.A = Ahead(Here, Way, S);
		B.B = Ahead(Here, Way, E);
		Fence(B, Map);
		return B;
	}

	void Embers(const FBreath& B, const ArcMap::FMap& Map, std::vector<FEmber>& Out)
	{
		Out.clear();
		constexpr int Count = 7;
		constexpr float Size = 150.f;
		for (int i = 0; i < Count; ++i)
		{
			const float At = B.Sweep() * (i + 0.5f) / Count;
			FEmber E;
			E.At = At + 0.12f; // derrière le jet, jamais devant
			E.P = B.End(At);
			// au sol, une fois près du bout, une fois à mi-chemin
			if (!B.bSky) E.P = Ahead(B.From, YawTo(B.From, E.P), Dist(B.From, E.P) * (i % 2 ? 0.63f : 0.93f));
			E.R = std::min(Size, Map.WallGap(E.P.X, E.P.Y));
			if (B.bSky) E.R = std::min({ E.R, Dist(E.P, B.A), Dist(E.P, B.B) });
			if (E.R > 45.f) Out.push_back(E);
		}
	}

	void Marks(const FBreath& B, std::vector<FMark>& Out)
	{
		Out.clear();
		const float Warn = B.Warn(), Sweep = B.Sweep();
		constexpr int Chevrons = 6;
		if (B.bSky)
		{
			constexpr int N = 10;
			const float Yaw = YawTo(B.A, B.B), Long = Dist(B.A, B.B), Step = Long / N;
			for (int i = 0; i < N; ++i)
			{
				const float K0 = float(i) / N, K1 = float(i + 1) / N;
				const FPt P = Ahead(B.A, Yaw, Step * i), P1 = Ahead(B.A, Yaw, Step * (i + 1));
				const float Life = Warn + Sweep * K1;
				// le long d'un mur, la bande se rétrécit d'un côté
				const float G = std::min(B.SideAt(K0, -1.f), B.SideAt(K1, -1.f)), D = std::min(B.SideAt(K0, 1.f), B.SideAt(K1, 1.f));
				const FPt M = Ahead(P, Yaw + 90.f, (D - G) * 0.5f);
				if (G + D > 20.f) Out.push_back({ false, true, M.X, M.Y, Yaw, G + D, Step, 0.f, Life });
				for (float C : { -1.f, 1.f })
				{
					const FPt Q = Ahead(P, Yaw + 90.f, C * B.SideAt(K0, C)), Q1 = Ahead(P1, Yaw + 90.f, C * B.SideAt(K1, C));
					Out.push_back({ false, false, Q.X, Q.Y, YawTo(Q, Q1), 12.f, Dist(Q, Q1), 0.f, Life });
				}
			}
			for (int i = 0; i < 2; ++i)
			{
				const float G = B.SideAt(float(i), -1.f), D = B.SideAt(float(i), 1.f);
				const FPt Q = Ahead(i ? B.B : B.A, Yaw - 90.f, G);
				Out.push_back({ false, false, Q.X, Q.Y, Yaw + 90.f, 12.f, G + D, 0.f, i ? Warn + Sweep : Warn });
			}
			for (int i = 0; i < Chevrons; ++i)
			{
				const float K = (i + 0.5f) / Chevrons, Delay = Warn * 0.85f * i / Chevrons;
				const float G = B.SideAt(K, -1.f), D = B.SideAt(K, 1.f);
				const FPt P = Ahead(Ahead(B.A, Yaw, Long * K), Yaw + 90.f, (D - G) * 0.5f);
				if (G + D < 120.f || Long < 150.f * Chevrons * 0.6f) continue;
				Out.push_back({ true, false, P.X, P.Y, Yaw, (G + D) * 0.6f, 150.f, Delay, Warn + Sweep * K - Delay });
			}
			return;
		}
		constexpr int N = 14;
		const float Step = BreathAngle / N, First = B.Yaw - B.Side * BreathAngle * 0.5f;
		for (int i = 0; i < N; ++i)
		{
			const float Life = Warn + Sweep * (i + 1) / N;
			const float Mid = First + B.Side * Step * (i + 0.5f), Edge = First + B.Side * Step * i, Next = Edge + B.Side * Step;
			const float Far = std::min({ B.ReachAt(Edge), B.ReachAt(Mid), B.ReachAt(Next) }), Chord = 2.f * Far * std::sin(Step * 0.5f * Deg);
			// les bandes du fond s'élargissent vers le bord : deux longueurs par part, sinon la pointe serait un gros tas
			const FPt P = Ahead(B.From, Mid, Far * 0.55f), Q = Ahead(B.From, Mid, Far * 0.24f);
			const FPt E = Ahead(B.From, Edge, B.ReachAt(Edge)), E1 = Ahead(B.From, Next, B.ReachAt(Next));
			Out.push_back({ false, true, P.X, P.Y, Mid, Chord * 0.86f, Far * 0.44f, 0.f, Life });
			Out.push_back({ false, true, Q.X, Q.Y, Mid, Chord * 0.46f, Far * 0.32f, 0.f, Life });
			Out.push_back({ false, false, E.X, E.Y, YawTo(E, E1), 12.f, Dist(E, E1), 0.f, Life });
		}
		for (int i = 0; i < 2; ++i)
		{
			const float Edge = First + (i ? B.Side * BreathAngle : 0.f);
			const FPt P = Ahead(B.From, Edge, BreathNear);
			Out.push_back({ false, false, P.X, P.Y, Edge, 12.f, std::max(10.f, B.ReachAt(Edge) - BreathNear), 0.f, i ? Warn + Sweep : Warn });
		}
		// les chevrons courent dans le sens du balayage
		for (int i = 0; i < Chevrons; ++i)
		{
			const float K = (i + 0.5f) / Chevrons, Delay = Warn * 0.85f * i / Chevrons;
			const float At = First + B.Side * BreathAngle * K;
			const float Far = B.ReachAt(At);
			const FPt P = Ahead(B.From, At, Far * 0.7f);
			Out.push_back({ true, false, P.X, P.Y, At + B.Side * 90.f, 230.f * Far / BreathRange, 150.f, Delay, Warn + Sweep * K - Delay });
		}
	}

	namespace
	{
		/** Des parts autour de Here, de Near(lacet) à Far(lacet), chacune arrêtée au premier mur. Vrai si un mur en coupe une. */
		template <class FNear, class FFar>
		bool Fan(const ArcMap::FMap& Map, FPt Here, float First, float Angle, int N, int Arrows, float Life, FNear Near, FFar Far, std::vector<FMark>& Out)
		{
			const int Room = Map.RoomAt(Here.X, Here.Y);
			const float Step = Angle / N;
			auto Line = [&](FPt P, FPt Q) { if (Dist(P, Q) > 3.f) Out.push_back({ false, false, P.X, P.Y, YawTo(P, Q), 12.f, Dist(P, Q), 0.f, Life }); };
			auto To = [&](float Yaw) { return ToWall(Map, Room, Here, Yaw, Far(Yaw)); };
			bool bCut = false;
			for (int i = 0; i < N; ++i)
			{
				const float A = First + Step * i, B = A + Step, M = A + Step * 0.5f;
				const float FarA = To(A), FarB = To(B), NearA = Near(A), NearB = Near(B);
				bCut |= FarA < Far(A) - 1.f;
				const float F = std::min({ FarA, FarB, To(M) }), Start = std::max(Near(M), F * 0.12f);
				// les parts s'élargissent vers le bord : deux longueurs, sinon la pointe serait un gros tas
				const float Chord = 2.f * F * std::sin(Step * 0.5f * Deg), Cut = std::max(Start, F * 0.55f);
				const FPt P = Ahead(Here, M, Cut), Q = Ahead(Here, M, Start);
				if (F - Cut > 10.f) Out.push_back({ false, true, P.X, P.Y, M, Chord * 0.86f, (F - Cut) * 0.97f, 0.f, Life });
				if (Cut - Start > 10.f) Out.push_back({ false, true, Q.X, Q.Y, M, Chord * 0.46f, Cut - Start, 0.f, Life });
				if (FarA > NearA && FarB > NearB)
				{
					// un coin de la salle entre les deux : le bord va jusqu'au fond
					float Yaws[5] = { A, A + Step * 0.25f, M, A + Step * 0.75f, B }, Fars[5];
					for (int k = 0; k < 5; ++k) Fars[k] = To(Yaws[k]);
					int From = 0;
					for (int k = 1; k < 5; ++k)
					{
						const float Flat = Mix(FarA, FarB, k * 0.25f);
						if (k < 4 && std::fabs(Fars[k] - Flat) < 5.f && std::fabs(Fars[k] - Fars[k - 1]) < 25.f) continue;
						FPt Start0 = Ahead(Here, Yaws[From], Fars[From]);
						if (std::fabs(Fars[k] - Fars[k - 1]) >= 25.f)
						{
							// l'angle d'un mur : on cherche où la vue passe d'un côté à l'autre
							float Y0 = Yaws[k - 1], F0 = Fars[k - 1], Y1 = Yaws[k], F1 = Fars[k];
							for (int n = 0; n < 5; ++n)
							{
								const float Y = (Y0 + Y1) * 0.5f, V = To(Y);
								if (std::fabs(V - F0) < std::fabs(V - F1)) { Y0 = Y; F0 = V; } else { Y1 = Y; F1 = V; }
							}
							const FPt P0 = Ahead(Here, Y0, F0), P1 = Ahead(Here, Y1, F1);
							Line(Start0, P0);
							Line(P0, P1);
							Start0 = P1;
						}
						Line(Start0, Ahead(Here, Yaws[k], Fars[k]));
						From = k;
					}
					if (NearA > 1.f || NearB > 1.f) Line(Ahead(Here, A, NearA), Ahead(Here, B, NearB));
				}
			}
			// les chevrons gagnent le bord : ils disent quand le coup arrive
			for (int i = 0; i < Arrows; ++i) for (int k = 0; k < 2; ++k)
			{
				const float A = First + Angle * (i + 0.5f) / Arrows, F = To(A), Delay = Life * (0.2f + 0.35f * k);
				const FPt P = Ahead(Here, A, Mix(Near(A), F, k ? 0.8f : 0.5f));
				if (F - Near(A) > 180.f) Out.push_back({ true, false, P.X, P.Y, A, 110.f, 80.f, Delay, Life - Delay });
			}
			return bCut;
		}
	}

	bool StrikeMarks(const ArcMap::FMap& Map, EMove M, FPt Here, float Yaw, std::vector<FMark>& Out)
	{
		Out.clear();
		const float Life = WarnOf(M);
		if (M == EMove::Queue) return RoundMarks(Map, Here, TailRadius, Life, Out);
		auto None = [](float) { return 0.f; };
		if (M == EMove::GriffeG || M == EMove::GriffeD)
		{
			const float Mid = Yaw + (M == EMove::GriffeD ? ClawSide : -ClawSide), First = Mid - ClawAngle * 0.5f;
			const bool bCut = Fan(Map, Here, First, ClawAngle, 9, 3, Life, None, [](float) { return ClawRange; }, Out);
			const int Room = Map.RoomAt(Here.X, Here.Y);
			for (float Edge : { First, First + ClawAngle }) Out.push_back({ false, false, Here.X, Here.Y, Edge, 12.f, ToWall(Map, Room, Here, Edge, ClawRange), 0.f, Life });
			return bCut;
		}
		// Morsure : un rond devant lui, vu de lui, pour que rien ne se dessine derrière un mur
		const float Open = std::asin(BiteRadius / BiteAhead) / Deg - 0.1f;
		auto Half = [=](float A) { const float S = BiteAhead * std::sin(Turn(Yaw, A) * Deg); return std::sqrt(std::max(0.f, BiteRadius * BiteRadius - S * S)); };
		auto Mid = [=](float A) { return BiteAhead * std::cos(Turn(Yaw, A) * Deg); };
		return Fan(Map, Here, Yaw - Open, 2.f * Open, 14, 3, Life, [=](float A) { return Mid(A) - Half(A); }, [=](float A) { return Mid(A) + Half(A); }, Out);
	}

	bool RoundMarks(const ArcMap::FMap& Map, FPt Here, float Radius, float Life, std::vector<FMark>& Out)
	{
		Out.clear();
		return Fan(Map, Here, 0.f, 360.f, 22, 6, Life, [](float) { return 0.f; }, [=](float) { return Radius; }, Out);
	}

	bool SliceMarks(const ArcMap::FMap& Map, FPt Here, float Yaw, float Range, float Angle, float Life, std::vector<FMark>& Out)
	{
		Out.clear();
		const float First = Yaw - Angle * 0.5f;
		const bool bCut = Fan(Map, Here, First, Angle, std::max(6, int(std::ceil(Angle / 11.f))), 3, Life, [](float) { return 0.f; }, [=](float) { return Range; }, Out);
		const int Room = Map.RoomAt(Here.X, Here.Y);
		for (float Edge : { First, First + Angle }) Out.push_back({ false, false, Here.X, Here.Y, Edge, 12.f, ToWall(Map, Room, Here, Edge, Range), 0.f, Life });
		return bCut;
	}

	void Jet(const FBreath& B, float T, float MouthX, float MouthY, float MouthZ, std::vector<FPuff>& Out)
	{
		Out.clear();
		const float Sweep = B.Sweep();
		const int From = std::max(0, int(std::ceil((T - JetFly - JetFade) * JetRate))), To = int(std::floor(std::min(T, Sweep) * JetRate));
		for (int n = From; n <= To; ++n)
		{
			// Chaque morceau vise l'endroit que la gueule visait quand il est parti : le jet se courbe comme celui d'une lance à eau.
			const float Age = T - n / JetRate;
			const FPt E = B.End(n / JetRate);
			const float X = E.X - MouthX, Y = E.Y - MouthY, L = std::max(1.f, std::hypot(X, Y));
			// la bande du ciel est plus large que le bout du jet au sol, sauf contre un mur
			const float Aim = n / JetRate / Sweep, Far = B.bSky ? 1.35f * std::max(0.5f, (B.SideAt(Aim, 1.f) + B.SideAt(Aim, -1.f)) / SkyWidth) : 1.f;
			const float K = std::min(1.f, Age / JetFly), U = Clamp((Age - JetFly) / JetFade, 0.f, 1.f);
			// contre un mur, des boules plus petites et plus basses : elles ne passent pas par-dessus
			const bool bWall = !B.bSky && B.ReachAt(YawTo(B.From, E)) < BreathRange - 20.f;
			const float Wide = Mix(0.6f, 3.5f * Far * (bWall ? 0.54f : 1.f), std::pow(K, 0.8f)), Rise = bWall ? 15.f : 110.f;
			const float Loose = std::min(1.f, K * 1.6f); // serré et lisse à la gueule, bouillonnant au bout
			const float Size = Wide * (1.f + (0.36f * Hash(n, 1.f) - 0.18f) * Loose) * (1.f + 0.15f * U) * (1.f - U * U);
			if (Size < 0.05f) continue;
			const float Low = B.Ground + Wide * 32.f;
			// au sol, il descend vite puis rase les dalles ; du ciel, il tombe tout droit
			const float Fall = B.bSky ? K : 1.f - std::pow(1.f - K, 2.2f);
			const float Off = (Hash(n, 2.f) - 0.5f) * Wide * 34.f * Loose;
			const float Run = K + (B.bSky ? 0.f : 0.05f * U);
			FPuff P;
			P.X = MouthX + X * Run - Y / L * Off;
			P.Y = MouthY + Y * Run + X / L * Off;
			P.Z = Mix(MouthZ, Low, Fall) + (Hash(n, 3.f) - 0.5f) * Wide * 22.f * Loose + Rise * U;
			P.Size = Size;
			P.Yaw = std::atan2(Y, X) / Deg + 40.f * (Hash(n, 4.f) - 0.5f);
			P.Pitch = -(300.f * Age + 360.f * Hash(n, 5.f)); // il roule vers l'avant
			const float Heat = K + 0.35f * U + 0.25f * (Hash(n, 6.f) - 0.5f);
			P.Kind = Heat < 0.45f ? EPuff::Vif : Heat < 0.95f ? EPuff::Orange : EPuff::Rouge;
			P.Long = 1.f;
			const float Along = std::atan2(Y, X) / Deg, Dive = std::atan2(Low - MouthZ, L) / Deg;
			if (P.Kind == EPuff::Vif)
			{
				P.Yaw = Along; P.Pitch = B.bSky ? Dive : Dive * 2.2f * (1.f - K); P.Long = 1.9f;
			}
			Out.push_back(P);
			if (n % 3 == 0 && K < 1.f)
			{
				// langues sur les bords, couchées dans le sens du jet
				const float C = n % 2 ? 1.f : -1.f;
				FPuff Q = P;
				Q.Kind = EPuff::Langue;
				Q.X += -Y / L * C * Wide * 34.f;
				Q.Y += X / L * C * Wide * 34.f;
				Q.Size = Wide * 0.75f;
				Q.Yaw = Along + C * 12.f;
				Q.Pitch = B.bSky ? Dive : Dive * 2.2f * (1.f - K) + 10.f;
				Q.Long = 1.5f;
				Out.push_back(Q);
			}
			if (n % 6 == 0 && U > 0.f)
			{
				FPuff S = P;
				S.Kind = EPuff::Fumee;
				S.Z += bWall ? 40.f : 90.f + 160.f * U;
				S.Size = 1.5f * std::sin(U * 3.14159f);
				if (S.Size > 0.05f) Out.push_back(S);
			}
		}
	}

	// ----- Au sol -----

	float FBrain::Random()
	{
		Rng = Rng * 1664525u + 1013904223u;
		return float(Rng >> 8) / 16777216.f;
	}

	void FBrain::Land(unsigned Seed)
	{
		Rng = Seed * 2654435761u + 7u;
		Last = EMove::Rien;
		Busy = 0.f; Pace = 0.f; GoalCd = 0.f; Idle = 0.f; Row = 0;
		Wait = LandPause;
		BreathCd = LandPause + 2.5f; // d'abord il marche
		bWalking = true;
		Ground.Spots.clear();
	}

	void FBrain::Cancel()
	{
		Busy = 0.f; Pace = 0.f; Row = 0;
		Wait = std::max(Wait, 0.5f);
	}

	EMove FBrain::Choose(FPt Here, float Yaw, FPt Prey, const std::vector<FPt>& Heroes, const ArcMap::FMap& Map)
	{
		const float D = Dist(Here, Prey), Off = Turn(Yaw, YawTo(Here, Prey));
		// quelqu'un le tape dans le dos
		if (Last != EMove::Queue)
		{
			for (const FPt& H : Heroes) if (Dist(Here, H) < TailRadius - 40.f && std::fabs(Turn(Yaw, YawTo(Here, H))) > 95.f) return EMove::Queue;
		}
		const bool bStuck = Idle > BreathIdle;
		if ((BreathCd <= 0.f || bStuck) && D > 340.f && D < BreathRange - 80.f && std::fabs(Off) < 40.f && (bStuck || ToWall(Map, Map.RoomAt(Here.X, Here.Y), Here, Yaw, BreathRoom) >= BreathRoom)) return Random() < 0.5f ? EMove::BalaieG : EMove::BalaieD;
		const bool bClaw = D < ClawRange - 40.f && std::fabs(Off) < ClawSide + ClawAngle * 0.5f - 12.f;
		if (D < BiteAhead + BiteRadius - 60.f && std::fabs(Off) < 30.f && (Last != EMove::Morsure || !bClaw)) return EMove::Morsure;
		if (bClaw)
		{
			// une patte puis l'autre quand la proie est bien en face
			if (std::fabs(Off) < 20.f) return Last == EMove::GriffeD ? EMove::GriffeG : Last == EMove::GriffeG ? EMove::GriffeD : Random() < 0.5f ? EMove::GriffeG : EMove::GriffeD;
			return Off > 0.f ? EMove::GriffeD : EMove::GriffeG;
		}
		return EMove::Rien;
	}

	namespace
	{
		constexpr float SpotCell = 60.f;
		constexpr int SpotSide = int(2.f * ArcMap::Half / SpotCell) + 1;
	}

	void FGround::Build(const ArcMap::FMap& Map, int Room)
	{
		Spots.clear();
		Grid.assign(SpotSide * SpotSide, -1);
		for (int i = 0; i < SpotSide; ++i) for (int j = 0; j < SpotSide; ++j)
		{
			const FPt P{ i * SpotCell - ArcMap::Half, j * SpotCell - ArcMap::Half };
			if (Map.RoomAt(P.X, P.Y) != Room || !Map.Free(P.X, P.Y, Body + 12.f)) continue;
			Grid[i * SpotSide + j] = int(Spots.size());
			Spots.push_back(P);
		}
	}

	void FGround::Spread(FPt P)
	{
		From.assign(Spots.size(), -1);
		Queue.clear();
		if (Spots.empty()) return;
		int First = 0;
		for (int i = 1; i < int(Spots.size()); ++i) if (Dist(Spots[i], P) < Dist(Spots[First], P)) First = i;
		From[First] = First;
		Queue.push_back(First);
		for (size_t n = 0; n < Queue.size(); ++n)
		{
			const int At = Queue[n];
			const int I = int(std::lround((Spots[At].X + ArcMap::Half) / SpotCell)), J = int(std::lround((Spots[At].Y + ArcMap::Half) / SpotCell));
			for (const auto& Way : { std::pair<int, int>{ 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 }, { 1, 1 }, { 1, -1 }, { -1, 1 }, { -1, -1 } })
			{
				const int X = I + Way.first, Y = J + Way.second;
				if (X < 0 || Y < 0 || X >= SpotSide || Y >= SpotSide) continue;
				const int To = Grid[X * SpotSide + Y];
				if (To < 0 || From[To] >= 0) continue;
				From[To] = At;
				Queue.push_back(To);
			}
		}
	}

	FPt Landing(const ArcMap::FMap& Map, FPt P)
	{
		FGround G;
		G.Build(Map, ArcMap::BossRoom);
		G.Spread(Map.Boss);
		FPt Best = Map.Boss;
		float BestD = 1e9f;
		for (const int i : G.Queue)
		{
			const float D = Dist(G.Spots[i], P);
			if (D < BestD && Map.Free(G.Spots[i].X, G.Spots[i].Y, Body + 30.f)) { BestD = D; Best = G.Spots[i]; }
		}
		return Best;
	}

	FPt FBrain::Route(FPt Here, FPt Prey, const ArcMap::FMap& Map)
	{
		if (Ground.Spots.empty()) Ground.Build(Map, Map.RoomAt(Here.X, Here.Y));
		Ground.Spread(Here);
		if (Ground.Queue.empty()) return Here;
		const std::vector<FPt>& Spots = Ground.Spots;
		const int First = Ground.Queue[0];
		int Best = First;
		for (const int i : Ground.Queue) if (Dist(Spots[i], Prey) < Dist(Spots[Best], Prey)) Best = i;
		if (Dist(Spots[Best], Prey) > Dist(Here, Prey) - 30.f) return Here;
		// le point le plus loin de ce chemin où il va tout droit
		for (int At = Best; At != First; At = Ground.From[At]) if (Map.LineFree(Here, Spots[At], Body - 5.f)) return Spots[At];
		return Spots[First];
	}

	FOrder FBrain::Step(float Dt, FPt Here, float Yaw, FPt Prey, const std::vector<FPt>& Heroes, float Health, float SpeedMul, const ArcMap::FMap& Map)
	{
		FOrder O;
		O.Yaw = Yaw;
		BreathCd -= Dt;
		if (Busy > 0.f)
		{
			Busy -= Dt; // planté sur ses pattes tant que le coup n'est pas fini : on peut l'esquiver et répliquer
			Pace = 0.f;
			return O;
		}
		Wait -= Dt;
		const bool bHurt = Health < 0.5f;
		if (Wait <= 0.f)
		{
			O.Start = Choose(Here, Yaw, Prey, Heroes, Map);
			if (O.Start != EMove::Rien)
			{
				Last = O.Start;
				const bool bBreath = IsBreath(O.Start);
				Busy = WarnOf(O.Start) + (bBreath ? ArcMAnim::BreathTime + BreathRest : O.Start == EMove::Morsure ? BiteRest : O.Start == EMove::Queue ? TailRest : ClawRest);
				Row = bBreath ? 0 : Row + 1;
				const bool bMore = !bBreath && Row < BlowsInRow;
				Wait = bMore ? RowPause : bHurt ? PauseHurt : Pause;
				if (!bMore) Row = 0;
				if (bBreath) BreathCd = Busy + (bHurt ? BreathEveryHurt : BreathEvery);
				Pace = 0.f;
				return O;
			}
		}

		// Il s'arrête gueule contre proie et ne repart que si elle s'éloigne vraiment : pas de petits pas nerveux.
		const float D = Dist(Here, Prey);
		if (D < Close) bWalking = false;
		else if (D > Close + 110.f) bWalking = true;
		GoalCd -= Dt;
		if (GoalCd <= 0.f)
		{
			GoalCd = 0.2f;
			Goal = Route(Here, Prey, Map);
		}
		const bool bGo = bWalking && Dist(Here, Goal) > 25.f;
		const float Heading = bGo ? YawTo(Here, Goal) : YawTo(Here, Prey);
		const float Err = Turn(Yaw, D < 700.f ? YawTo(Here, Prey) : Heading);
		O.Yaw = Yaw + Clamp(Err * 6.f, -TurnRate, TurnRate) * std::min(1.f, SpeedMul) * Dt;
		// il avance dans le sens où il regarde ; de travers, il pivote d'abord
		const float Straight = std::max(0.f, std::cos(Turn(O.Yaw, Heading) * Deg));
		const float Want = bGo ? (D > TrotFrom ? TrotSpeed : WalkSpeed) * Straight * Straight : 0.f;
		// arrivé au plus près sans rien pouvoir frapper
		Idle = !bGo && Wait <= 0.f && std::fabs(Err) < 10.f ? Idle + Dt : 0.f;
		Pace += Clamp(Want - Pace, -1400.f * Dt, 600.f * Dt); // lourd à lancer, vite arrêté
		O.Speed = Pace * SpeedMul;
		if (O.Speed > 5.f && bGo) O.Dir = Ahead({ 0.f, 0.f }, Heading, 1.f);
		return O;
	}
}
