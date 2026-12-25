#include "ArcForgeCore.h"
#include "ArcMonsterAnimCore.h"
#include <algorithm>
#include <cmath>

namespace ArcForge
{
	namespace
	{
		constexpr float Rad = 3.14159265f / 180.f;
		float Gap(FPt A, FPt B) { return std::hypot(A.X - B.X, A.Y - B.Y); }
		float Heading(FPt A, FPt B) { return std::atan2(B.Y - A.Y, B.X - A.X) / Rad; }
		FPt Ahead(FPt A, float Yaw, float L) { return { A.X + std::cos(Yaw * Rad) * L, A.Y + std::sin(Yaw * Rad) * L }; }
		/** Le point visé, ramené dans la salle si un mur est plus près : ni le coup ni son annonce ne partent de l'autre côté. */
		FPt Before(const ArcMap::FMap& M, FPt Here, float Yaw, float L)
		{
			const int Room = M.RoomAt(Here.X, Here.Y);
			float D = 0.f;
			while (D < L)
			{
				const FPt Q = Ahead(Here, Yaw, std::min(L, D + 15.f));
				if (M.RoomAt(Q.X, Q.Y) != Room || M.WallGap(Q.X, Q.Y) < 45.f) break;
				D = std::min(L, D + 15.f);
			}
			return Ahead(Here, Yaw, D);
		}
		float Smooth(float T) { T = std::clamp(T, 0.f, 1.f); return T * T * (3.f - 2.f * T); }
	}

	float Turn(float From, float To)
	{
		float D = std::fmod(To - From, 360.f);
		return D > 180.f ? D - 360.f : D < -180.f ? D + 360.f : D;
	}

	float WarnOf(EMove M, bool bFire)
	{
		const float K = bFire ? FireHaste() : 1.f;
		return IsSweep(M) ? SweepWarn * K : M == EMove::Ecrase ? SlamWarn * K : M == EMove::Pied ? KickWarn / (bFire ? FireRate : 1.f) : M == EMove::Enclume ? BlowWarn : M == EMove::Colere ? RageWarn : 0.f;
	}

	bool Reaches(const FStrike& S, FPt P, float R)
	{
		if (S.M == EMove::Ecrase) return Gap(S.At, P) < SlamRadius + R;
		if (S.M == EMove::Pied) return Gap(S.At, P) < KickReach + R;
		if (!IsSweep(S.M)) return false;
		const float D = Gap(S.Here, P);
		return D < SweepRange + R && (D < Body + R || std::fabs(Turn(S.Yaw, Heading(S.Here, P))) < SweepHalf + std::asin(std::min(1.f, R / std::max(D, 1.f))) / Rad);
	}

	bool WaveTouches(FPt At, float A, float B, FPt P, float R)
	{
		if (B <= 0.f || A >= WaveTime()) return false;
		const float D = Gap(At, P), In = WaveRadius(std::max(0.f, A)) - WaveThick, Out = WaveRadius(std::min(B, WaveTime()));
		return D + R > In && D - R < Out;
	}

	float PoolSize(float Age, float Life)
	{
		if (Age < 0.f || Age > Life) return 0.f;
		return (0.45f + 0.55f * Smooth(Age / 0.35f)) * (1.f - 0.12f * Smooth((Age - Life + 1.f) / 1.f)); // elle s'étale, et se resserre avant de figer
	}

	float VatLevel(float Age, float SinceErupt)
	{
		if (Age < 0.4f) return 0.f;
		const float Jump = SinceErupt >= 0.f && SinceErupt < 1.5f ? 0.35f * std::sin(SinceErupt * 14.f) * std::exp(-SinceErupt * 3.f) : 0.f;
		return Smooth((Age - 0.4f) / 2.6f) * (1.f + Jump);
	}

	float StreamWidth(float Age, float SinceErupt)
	{
		if (Age < 0.f) return 0.f;
		const float First = 1.f - 0.45f * Smooth((Age - 3.f) / 1.5f), Again = SinceErupt >= 0.f ? 0.5f * (1.f - Smooth(SinceErupt / 2.5f)) : 0.f;
		return Smooth(Age / 0.3f) * (First + Again);
	}

	FPt AnvilSpot(const ArcMap::FMap& M) { return M.Safe({ M.Anvil.X + 255.f, M.Anvil.Y }, Body); }

	std::vector<FDrop> Spray(const ArcMap::FMap& M, const std::vector<FPt>& Heroes, float (*Rnd)())
	{
		std::vector<FDrop> Out;
		const ArcMap::FRect& B = M.Box[ArcMap::BossRoom];
		auto Fits = [&](FPt P, float R)
		{
			if (!M.Free(P.X, P.Y, R * 0.6f) || M.RoomAt(P.X, P.Y) != ArcMap::BossRoom || M.At(P.X, P.Y) != ArcMap::ECell::Sol) return false;
			if (P.X < B.X0 + R + 60.f || P.Y < B.Y0 + R + 60.f) return false; // jamais dans un passage
			if (Gap(P, M.Pool) < 330.f) return false; // les abords de la fontaine restent sûrs : c'est là qu'on se mouille
			for (const FDrop& D : Out) if (Gap(P, D.To) < R + D.R + 90.f) return false; // on passe toujours entre deux flaques
			return true;
		};
		for (int n = 0; n < DropsPerVat; ++n) for (int k = 0; k < 4; ++k)
		{
			const FPt V = M.Vats[k];
			const float R = PoolMin + (PoolMax - PoolMin) * Rnd();
			for (int t = 0; t < 30; ++t)
			{
				// la première goutte de chaque bassin vise un héros, un peu à côté
				FPt P{ B.X0 + (B.X1 - B.X0) * Rnd(), B.Y0 + (B.Y1 - B.Y0) * Rnd() };
				if (n == 0 && t < 10 && !Heroes.empty()) { const FPt H = Heroes[std::min(int(Heroes.size()) - 1, int(Rnd() * Heroes.size()))]; P = Ahead(H, 360.f * Rnd(), 160.f * Rnd()); }
				const float D = Gap(P, V);
				if ((n > 0 && t < 20 && (D < 330.f || D > 1500.f)) || !Fits(P, R)) continue;
				Out.push_back({ V, P, R, DropFlight + 0.5f * Rnd(), k });
				break;
			}
		}
		return Out;
	}

	std::vector<FDrop> Trail(const ArcMap::FMap& M, const FStrike& S)
	{
		std::vector<FDrop> Out;
		auto Add = [&](FPt P) { if (M.Free(P.X, P.Y, TrailR * 0.75f) && M.At(P.X, P.Y) == ArcMap::ECell::Sol) Out.push_back({ P, P, TrailR, 0.f, -1 }); };
		if (IsSweep(S.M)) for (float A : { -48.f, 0.f, 48.f }) Add(Ahead(S.Here, S.Yaw + A, SweepRange * 0.8f));
		else if (S.M == EMove::Ecrase) { Add(S.At); for (float A : { -60.f, 60.f, 180.f }) Add(Ahead(S.At, S.Yaw + A, 235.f)); }
		else if (S.M == EMove::Pied) Add(S.At);
		return Out;
	}

	// ---------------------------------------------------------------------------------------------

	void FBrain::Reset(unsigned Seed) { *this = FBrain(); S = Seed * 2654435761u + 0x9E3779B9u; if (!S) S = 1; for (int i = 0; i < 4; ++i) Rnd(); }
	float FBrain::Rnd() { S ^= S << 13; S ^= S >> 17; S ^= S << 5; return (S >> 8) / 16777216.f; }

	void FBrain::Begin(EMove M, float InWarn, FOrder& O)
	{
		Move = M; Age = 0.f; Warn = InWarn; bHit = false;
		O.Start = M; O.Warn = InWarn;
	}

	void FBrain::Interrupt()
	{
		if (Changing() || Move == EMove::Marche) return;
		Move = EMove::Marche;
		Wait = Pause * 0.5f;
		Combo = 0;
	}

	void FBrain::Follow(float Dt, FPt Here, FPt Prey, const ArcMap::FMap& M)
	{
		if (Age >= Warn * (Move == EMove::Pied ? ArcMAnim::ForgeLeapFrom : FollowPart)) return;
		const float Slide = FollowSlide * Dt;
		if (Move == EMove::Pied)
		{
			// pas encore en l'air : il déplace son point de chute avec sa cible
			const float D = Gap(Strike.At, Prey);
			if (D < 1.f) return;
			const float K = std::min(1.f, Slide / D), X = (Prey.X - Strike.At.X) * K, Y = (Prey.Y - Strike.At.Y) * K;
			const FPt To{ LeapTo.X + X, LeapTo.Y + Y }, At{ Strike.At.X + X, Strike.At.Y + Y };
			if (!M.Free(To.X, To.Y, Body) || M.RoomAt(To.X, To.Y) != M.RoomAt(Here.X, Here.Y) || M.WallGap(At.X, At.Y) < 45.f) return;
			LeapTo = Strike.Here = To; Strike.At = At;
			return;
		}
		Strike.Yaw += std::clamp(Turn(Strike.Yaw, Heading(Here, Prey)), -FollowTurn * Dt, FollowTurn * Dt);
		if (Move != EMove::Ecrase) return;
		const float L = Gap(Here, Strike.At), Want = std::clamp(Gap(Here, Prey), 220.f, SlamAhead);
		Strike.At = Before(M, Here, Strike.Yaw, L + std::clamp(Want - L, -Slide, Slide));
	}

	void FBrain::Choose(float Dist, FPt Here, FPt Prey, const ArcMap::FMap& M, FOrder& O)
	{
		const bool bFire = OnFire();
		const float Aim = Heading(Here, Prey);
		Strike = {}; Strike.Here = Here; Strike.Yaw = Aim;
		if (KickCd <= 0.f && Dist > KickNear && Dist < KickFar)
		{
			const bool bKick = Rnd() < KickChance; // le plus souvent il y renonce, et on ne s'y attend jamais
			KickCd = bKick ? KickEvery : 5.f;
			if (bKick)
			{
				const FPt To = M.Safe(Ahead(Prey, Aim + 180.f, 150.f), Body);
				LeapFrom = Here; LeapTo = To;
				Strike.M = EMove::Pied; Strike.Here = To; Strike.Yaw = Heading(To, Prey); Strike.At = Before(M, To, Strike.Yaw, 130.f);
				Begin(EMove::Pied, WarnOf(EMove::Pied, bFire), O);
				Rest = KickRest / (bFire ? FireRate : 1.f);
				return;
			}
		}
		if (SlamCd <= 0.f && Dist < SlamAhead + SlamRadius + 160.f)
		{
			SlamCd = SlamEvery * (bFire ? 0.8f / FireRate : 1.f);
			Strike.M = EMove::Ecrase; Strike.At = Before(M, Here, Aim, std::clamp(Dist, 220.f, SlamAhead));
			Begin(EMove::Ecrase, WarnOf(EMove::Ecrase, bFire), O);
			Rest = SlamRest * (bFire ? 0.8f / FireRate : 1.f);
			return;
		}
		if (Dist < SweepRange - 30.f)
		{
			// un côté, puis l'autre : le deuxième coup suit de près
			Strike.M = bLastG ? EMove::BalaieD : EMove::BalaieG; bLastG = !bLastG;
			Begin(Strike.M, WarnOf(Strike.M, bFire), O);
			Rest = SweepRest * (bFire ? 0.6f / FireRate : 1.f);
			++Combo;
		}
	}

	FOrder FBrain::Step(float Dt, FPt Here, float Yaw, bool bPrey, FPt Prey, float Health, const ArcMap::FMap& M)
	{
		FOrder O; O.Yaw = Yaw; O.Goal = Here;
		const bool bFire = OnFire();
		Age += Dt; Wait -= Dt; SlamCd -= Dt; KickCd -= Dt;
		const float Face = (bFire ? 300.f : 200.f) * Dt;
		auto Look = [&](float To) { O.Yaw = Yaw + std::clamp(Turn(Yaw, To), -Face, Face); };

		// les bassins vivent leur vie dès le deuxième changement
		if (Phase >= 2 && (ErupCd -= Dt) <= 0.f) { ErupCd = LavaEvery; O.bErupt = true; }

		if (Move == EMove::Marche)
		{
			if (Phase < Changes && Health <= PhaseAt[Phase]) { Begin(EMove::VersEnclume, 0.f, O); Combo = 0; return O; }
			if (!bPrey) return O;
			const float Dist = Gap(Here, Prey);
			Look(Heading(Here, Prey));
			if (Dist > Close) { O.Goal = Prey; O.Speed = bFire ? FireSpeed : WalkSpeed; }
			if (Wait <= 0.f && std::fabs(Turn(O.Yaw, Heading(Here, Prey))) < 35.f)
			{
				Choose(Dist, Here, Prey, M, O);
				if (O.Start != EMove::Marche) { O.Speed = 0.f; O.Yaw = Strike.M == EMove::Pied ? Heading(Here, LeapTo) : Strike.Yaw; }
			}
			return O;
		}

		if (Move == EMove::VersEnclume)
		{
			const FPt Spot = AnvilSpot(M);
			O.Goal = Spot; O.Speed = (bFire ? FireSpeed : WalkSpeed) * 1.5f;
			Look(Heading(Here, Spot));
			if (Gap(Here, Spot) < 45.f || Age > WalkMax)
			{
				Blows = 0;
				Begin(EMove::Enclume, WarnOf(EMove::Enclume, false), O);
				O.Speed = 0.f; O.Yaw = Heading(Here, M.Anvil);
			}
			return O;
		}

		if (Move == EMove::Enclume)
		{
			O.Yaw = Heading(Here, M.Anvil);
			if (!bHit && Age >= Warn)
			{
				bHit = true; O.Blow = ++Blows; O.Change = Phase;
				if (Blows >= BlowsAt[Phase] && Phase == 1) { ErupCd = LavaEvery; O.bErupt = true; }
			}
			if (bHit && Age >= Warn + (Blows < BlowsAt[Phase] ? 0.12f : 0.75f))
			{
				if (Blows < BlowsAt[Phase]) Begin(EMove::Enclume, NextBlow, O);
				else if (Phase == Changes - 1) Begin(EMove::Colere, WarnOf(EMove::Colere, false), O);
				else { ++Phase; Move = EMove::Marche; Wait = 0.6f; }
			}
			return O;
		}

		if (Move == EMove::Colere)
		{
			Look(180.f);
			if (!bHit && Age >= Warn) { bHit = true; O.bIgnite = true; }
			if (Age >= Warn + 0.9f) { ++Phase; Move = EMove::Marche; Wait = 0.2f; SlamCd = 1.5f; KickCd = std::min(KickCd, 10.f); ErupCd = std::min(ErupCd, 4.f); }
			return O;
		}

		// un coup : il arme, il frappe, il se remet
		if (!bHit && bPrey) Follow(Dt, Here, Prey, M);
		if (Move != EMove::Pied) O.Yaw = Strike.Yaw;
		if (Move == EMove::Pied)
		{
			const float K = (Age / Warn - ArcMAnim::ForgeLeapFrom) / (ArcMAnim::ForgeLeapTo - ArcMAnim::ForgeLeapFrom), T = std::clamp(K, 0.f, 1.f);
			O.bLeap = !bHit; O.Put = { LeapFrom.X + (LeapTo.X - LeapFrom.X) * T, LeapFrom.Y + (LeapTo.Y - LeapFrom.Y) * T };
			O.Yaw = T < 1.f ? Heading(LeapFrom, LeapTo) : Strike.Yaw;
		}
		if (!bHit && Age >= Warn) { bHit = true; O.bHit = true; }
		const bool bMore = Combo > 0 && Combo < SweepsInRow && IsSweep(Move);
		if (Age >= Warn + Rest || (bMore && Age >= Warn + 0.35f / (bFire ? FireRate : 1.f)))
		{
			const bool bAgain = bMore && bPrey && Gap(Here, Prey) < SweepRange - 30.f;
			Move = EMove::Marche;
			Wait = bAgain ? 0.f : bFire ? FirePause / FireRate : Pause;
			if (!bAgain) Combo = 0;
		}
		return O;
	}
}
