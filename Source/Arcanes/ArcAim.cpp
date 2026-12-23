#include "ArcAim.h"
#include "HAL/IConsoleManager.h"

static TAutoConsoleVariable<float> CVarArcMeleeAngle(TEXT("arc.MeleeAngle"), 18.f,
	TEXT("Correction maximale au corps a corps, en degres (souris)."));

static TAutoConsoleVariable<int32> CVarArcAimAssist(TEXT("arc.AimAssist"), 1,
	TEXT("Visée assistée discrète : 1 = active, 0 = désactivée (pour comparer)."));

namespace
{
	/** Angle signé (degrés) pour passer de A à B, à plat. */
	float SignedDeg(const FVector& A, const FVector& B)
	{
		return FMath::RadiansToDegrees(FMath::Atan2(A.X * B.Y - A.Y * B.X, A.X * B.X + A.Y * B.Y));
	}
}

bool ArcAim::Enabled()
{
	return CVarArcAimAssist.GetValueOnGameThread() != 0;
}

FArcAimTuning ArcAim::ProjectileTuning(bool bGamepad)
{
	FArcAimTuning T;
	if (bGamepad)
	{
		T.MaxAngleDeg *= 1.8f;
		T.CatchCm *= 1.6f;
	}
	return T;
}

FArcAimTuning ArcAim::MeleeTuning(bool bGamepad)
{
	FArcAimTuning T;
	T.MaxAngleDeg = CVarArcMeleeAngle.GetValueOnGameThread() * (bGamepad ? 1.5f : 1.f);
	T.CatchCm = 160.f;
	T.Strength = 0.85f;
	T.Lead = 0.f;
	T.DistWeight = 0.5f;
	T.BendDegPerSec = 0.f;
	return T;
}

FArcAimResult ArcAim::Solve(const FArcAimQuery& Q, const TArray<FArcAimTarget>& Targets, const FArcAimTuning& T)
{
	FArcAimResult R;
	const FVector Ground = (Q.AimPoint - Q.Origin).GetSafeNormal2D();
	R.Dir = Ground.IsNearlyZero() ? FVector::ForwardVector : Ground;
	if (Ground.IsNearlyZero()) return R;

	float Best = MAX_flt;
	for (const FArcAimTarget& E : Targets)
	{
		const FVector To = E.Pos - Q.Origin;
		const float Dist = To.Size2D();
		if (Dist < 1.f || Dist > Q.Range + E.Radius) continue;

		// Ce que le joueur montre du curseur, ramené à la hauteur de cet ennemi.
		FVector Raw = Ground;
		if (Q.bHasRay && Q.RayDir.Z < -0.05f)
		{
			const float K = (E.Pos.Z - Q.RayOrigin.Z) / Q.RayDir.Z;
			const FVector P = Q.RayOrigin + Q.RayDir * K;
			const FVector D = P - Q.Origin;
			if (K > 0.f && D.Size2D() > 40.f) Raw = D.GetSafeNormal2D();
		}

		// Où sera l'ennemi quand le projectile arrivera.
		const FVector Lead = LeadPoint(Q.Origin, E.Pos, E.Vel, Q.Speed, T.Lead);
		const FVector ToLead = (Lead - Q.Origin).GetSafeNormal2D();
		if (ToLead.IsNearlyZero()) continue;

		// Le joueur vise soit l'ennemi, soit déjà devant lui : les deux comptent comme « bien visé ».
		const float NowDeg = FMath::Abs(SignedDeg(Raw, To.GetSafeNormal2D()));
		const float LeadDeg = SignedDeg(Raw, ToLead);
		const float Body = FMath::RadiansToDegrees(FMath::Atan2(E.Radius, Dist));
		const float Miss = FMath::Max(0.f, FMath::Min(NowDeg, FMath::Abs(LeadDeg)) - Body);
		const float Window = FMath::Min(T.MaxAngleDeg, FMath::RadiansToDegrees(FMath::Atan2(T.CatchCm, Dist)));
		if (Miss >= Window || Window <= 0.f) continue;

		float Score = Miss / Window + T.DistWeight * Dist / FMath::Max(1.f, Q.Range);
		if (E.Id == Q.StickyId) Score -= 0.15f;
		if (Score >= Best) continue;
		Best = Score;

		// Aide pleine quand la visée est bonne, puis de plus en plus faible : pas de saut brusque.
		const float Fade = 1.f - FMath::SmoothStep(0.6f, 1.f, Miss / Window);
		const float Fix = FMath::Clamp(LeadDeg * T.Strength * Fade, -T.MaxAngleDeg, T.MaxAngleDeg);
		R.TargetId = E.Id;
		R.Dir = Raw.RotateAngleAxis(Fix, FVector::UpVector);
		R.CorrectionDeg = FMath::Abs(Fix);
		R.AimZ = FMath::Clamp(Q.Origin.Z, E.Pos.Z - E.HalfHeight * 0.5f, E.Pos.Z + E.HalfHeight * 0.5f);
	}
	return R;
}

FVector ArcAim::LeadPoint(const FVector& From, const FVector& Pos, const FVector& Vel, float Speed, float Amount)
{
	FVector Out = Pos;
	if (Speed < 1.f) return Out;
	for (int32 i = 0; i < 2; ++i)
	{
		const float Time = FMath::Min(FVector::Dist2D(Out, From) / Speed, 1.2f);
		Out = Pos + FVector(Vel.X, Vel.Y, 0.f) * Time * Amount;
	}
	return Out;
}

FVector ArcAim::Bend(const FVector& Velocity, const FVector& From, const FVector& To, float MaxDeg)
{
	const FVector D = (To - From).GetSafeNormal2D();
	const FVector V = Velocity.GetSafeNormal2D();
	if (D.IsNearlyZero() || V.IsNearlyZero() || FVector::DotProduct(D, V) < 0.8f) return Velocity;
	const float A = FMath::Clamp(SignedDeg(V, D), -MaxDeg, MaxDeg);
	return Velocity.RotateAngleAxis(A, FVector::UpVector);
}
