#include "ArcVorgathCore.h"
#include <algorithm>
#include <cmath>

namespace ArcVorgath
{
	namespace
	{
		constexpr float Deg = 3.14159265f / 180.f;
		constexpr float JetNear = 70.f, JetFar = 150.f; // demi-largeur du jet, à la gueule et au bout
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

	FPt FBreath::End(float T) const
	{
		const float K = Clamp(T / Sweep(), 0.f, 1.f);
		if (bSky) return { Mix(A.X, B.X, K), Mix(A.Y, B.Y, K) };
		return Ahead(From, Yaw + Side * ArcMAnim::BreathHalf * (2.f * K - 1.f), BreathRange - JetFar * 0.5f);
	}

	bool FBreath::Touches(float T0, float T1, FPt P, float R) const
	{
		if (T1 < 0.f || T0 > Sweep()) return false;
		const FPt E0 = End(T0), E1 = End(T1);
		float K;
		if (bSky) return SegmentGap(P, E0, E1, K) <= SkyWidth * 0.5f + R * 0.5f;
		const float D = Dist(From, P);
		if (D < BreathNear || D > BreathRange + R * 0.5f) return false;
		// l'instant où l'axe du jet passe au plus près du héros
		const float Y0 = YawTo(From, E0), Span = Turn(Y0, YawTo(From, E1));
		const float To = Turn(Y0, YawTo(From, P));
		const float Best = Y0 + (Span >= 0.f ? Clamp(To, 0.f, Span) : Clamp(To, Span, 0.f));
		const float Gap = SegmentGap(P, Ahead(From, Best, BreathNear), Ahead(From, Best, BreathRange), K);
		return Gap <= Mix(JetNear, JetFar, K) + R * 0.5f;
	}

	FBreath GroundBreath(FPt Here, float Yaw, EMove Side, float Ground)
	{
		FBreath B;
		B.From = Here; B.Yaw = Yaw; B.Side = Side == EMove::BalaieG ? -1.f : 1.f; B.Ground = Ground;
		return B;
	}

	FBreath SkyBreath(const ArcMap::FMap& Map, FPt Here, float Yaw, FPt Hero, float Ground)
	{
		FBreath B;
		B.bSky = true; B.Ground = Ground;
		const float D = Dist(Here, Hero);
		const float Way = D > 60.f ? YawTo(Here, Hero) : Yaw; // il vole juste au-dessus : tout droit
		float S = std::max(0.f, D - SkyLength * 0.5f), E = S + SkyLength;
		// pas de feu annoncé derrière la palissade
		const int Room = Map.RoomAt(Hero.X, Hero.Y);
		auto In = [&](float At) { const FPt P = Ahead(Here, Way, At); return Map.RoomAt(P.X, P.Y) == Room && Map.Walkable(P.X, P.Y); };
		while (E > D + 100.f && !In(E)) E -= 50.f;
		while (S < D - 100.f && !In(S)) S += 50.f;
		B.A = Ahead(Here, Way, S);
		B.B = Ahead(Here, Way, E);
		return B;
	}

	void Marks(const FBreath& B, std::vector<FMark>& Out)
	{
		Out.clear();
		const float Warn = B.Warn(), Sweep = B.Sweep();
		constexpr int Chevrons = 6;
		if (B.bSky)
		{
			constexpr int N = 8;
			const float Yaw = YawTo(B.A, B.B), Long = Dist(B.A, B.B), Step = Long / N;
			for (int i = 0; i < N; ++i)
			{
				const FPt P = Ahead(B.A, Yaw, Step * i);
				const float Life = Warn + Sweep * (i + 1) / N;
				Out.push_back({ false, true, P.X, P.Y, Yaw, SkyWidth, Step, 0.f, Life });
				for (float C : { -0.5f, 0.5f })
				{
					const FPt Q = Ahead(P, Yaw + 90.f, C * SkyWidth);
					Out.push_back({ false, false, Q.X, Q.Y, Yaw, 12.f, Step, 0.f, Life });
				}
			}
			for (int i = 0; i < 2; ++i)
			{
				const FPt Q = Ahead(i ? B.B : B.A, Yaw - 90.f, SkyWidth * 0.5f);
				Out.push_back({ false, false, Q.X, Q.Y, Yaw + 90.f, 12.f, SkyWidth, 0.f, i ? Warn + Sweep : Warn });
			}
			for (int i = 0; i < Chevrons; ++i)
			{
				const float K = (i + 0.5f) / Chevrons, Delay = Warn * 0.85f * i / Chevrons;
				const FPt P = Ahead(B.A, Yaw, Long * K);
				Out.push_back({ true, false, P.X, P.Y, Yaw, SkyWidth * 0.6f, 150.f, Delay, Warn + Sweep * K - Delay });
			}
			return;
		}
		constexpr int N = 10;
		const float Step = BreathAngle / N, First = B.Yaw - B.Side * BreathAngle * 0.5f;
		const float Chord = 2.f * BreathRange * std::sin(Step * 0.5f * Deg);
		for (int i = 0; i < N; ++i)
		{
			const float Life = Warn + Sweep * (i + 1) / N;
			const float Mid = First + B.Side * Step * (i + 0.5f), Edge = First + B.Side * Step * i;
			// les bandes du fond s'élargissent vers le bord : deux longueurs par part, sinon la pointe serait un gros tas
			const FPt P = Ahead(B.From, Mid, BreathRange * 0.55f), Q = Ahead(B.From, Mid, BreathRange * 0.24f), E = Ahead(B.From, Edge, BreathRange);
			Out.push_back({ false, true, P.X, P.Y, Mid, Chord * 0.86f, BreathRange * 0.44f, 0.f, Life });
			Out.push_back({ false, true, Q.X, Q.Y, Mid, Chord * 0.46f, BreathRange * 0.32f, 0.f, Life });
			Out.push_back({ false, false, E.X, E.Y, Edge + B.Side * (90.f + Step * 0.5f), 12.f, Chord, 0.f, Life });
		}
		for (int i = 0; i < 2; ++i)
		{
			const float Edge = First + (i ? B.Side * BreathAngle : 0.f);
			const FPt P = Ahead(B.From, Edge, BreathNear);
			Out.push_back({ false, false, P.X, P.Y, Edge, 12.f, BreathRange - BreathNear, 0.f, i ? Warn + Sweep : Warn });
		}
		// les chevrons courent dans le sens du balayage
		for (int i = 0; i < Chevrons; ++i)
		{
			const float K = (i + 0.5f) / Chevrons, Delay = Warn * 0.85f * i / Chevrons;
			const float At = First + B.Side * BreathAngle * K;
			const FPt P = Ahead(B.From, At, BreathRange * 0.7f);
			Out.push_back({ true, false, P.X, P.Y, At + B.Side * 90.f, 230.f, 150.f, Delay, Warn + Sweep * K - Delay });
		}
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
			const float Far = B.bSky ? 1.35f : 1.f; // la bande du ciel est plus large que le bout du jet au sol
			const float K = std::min(1.f, Age / JetFly), U = Clamp((Age - JetFly) / JetFade, 0.f, 1.f);
			const float Wide = Mix(0.6f, 2.7f * Far, std::pow(K, 0.8f));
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
			P.Z = Mix(MouthZ, Low, Fall) + (Hash(n, 3.f) - 0.5f) * Wide * 22.f * Loose + 110.f * U;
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
				S.Z += 90.f + 160.f * U;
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
		Busy = 0.f; Pace = 0.f; GoalCd = 0.f;
		Wait = LandPause;
		BreathCd = LandPause + 2.5f; // d'abord il marche
		bWalking = true;
		Spots.clear();
	}

	void FBrain::Cancel()
	{
		Busy = 0.f; Pace = 0.f;
		Wait = std::max(Wait, 0.5f);
	}

	EMove FBrain::Choose(FPt Here, float Yaw, FPt Prey, const std::vector<FPt>& Heroes)
	{
		const float D = Dist(Here, Prey), Off = Turn(Yaw, YawTo(Here, Prey));
		// quelqu'un le tape dans le dos
		if (Last != EMove::Queue)
		{
			for (const FPt& H : Heroes) if (Dist(Here, H) < TailRadius - 40.f && std::fabs(Turn(Yaw, YawTo(Here, H))) > 95.f) return EMove::Queue;
		}
		if (BreathCd <= 0.f && D > 340.f && D < BreathRange - 80.f && std::fabs(Off) < 40.f) return Random() < 0.5f ? EMove::BalaieG : EMove::BalaieD;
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
			O.Start = Choose(Here, Yaw, Prey, Heroes);
			if (O.Start != EMove::Rien)
			{
				Last = O.Start;
				const bool bBreath = IsBreath(O.Start);
				Busy = WarnOf(O.Start) + (bBreath ? ArcMAnim::BreathTime + BreathRest : O.Start == EMove::Morsure ? BiteRest : O.Start == EMove::Queue ? TailRest : ClawRest);
				Wait = bHurt ? PauseHurt : Pause;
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
			// La salle est vide au milieu : l'endroit le plus proche de sa proie où il va tout droit suffit, et il ne se coince jamais.
			if (Spots.empty())
			{
				const int Room = Map.RoomAt(Here.X, Here.Y);
				for (float X = -ArcMap::Half; X < ArcMap::Half; X += 60.f) for (float Y = -ArcMap::Half; Y < ArcMap::Half; Y += 60.f)
				{
					if (Map.RoomAt(X, Y) == Room && Map.Free(X, Y, Body + 12.f)) Spots.push_back({ X, Y });
				}
			}
			float Best = Dist(Here, Prey) - 30.f;
			Goal = Here;
			for (const FPt& S : Spots)
			{
				const float D2 = Dist(S, Prey);
				if (D2 < Best && Map.LineFree(Here, S, Body - 5.f)) { Best = D2; Goal = S; }
			}
		}
		const bool bGo = bWalking && Dist(Here, Goal) > 25.f;
		const float Heading = bGo ? YawTo(Here, Goal) : YawTo(Here, Prey);
		const float Err = Turn(Yaw, D < 700.f ? YawTo(Here, Prey) : Heading);
		O.Yaw = Yaw + Clamp(Err * 6.f, -TurnRate, TurnRate) * std::min(1.f, SpeedMul) * Dt;
		// il avance dans le sens où il regarde ; de travers, il pivote d'abord
		const float Straight = std::max(0.f, std::cos(Turn(O.Yaw, Heading) * Deg));
		const float Want = bGo ? (D > TrotFrom ? TrotSpeed : WalkSpeed) * Straight * Straight : 0.f;
		Pace += Clamp(Want - Pace, -1400.f * Dt, 600.f * Dt); // lourd à lancer, vite arrêté
		O.Speed = Pace * SpeedMul;
		if (O.Speed > 5.f && bGo) O.Dir = Ahead({ 0.f, 0.f }, Heading, 1.f);
		return O;
	}
}
