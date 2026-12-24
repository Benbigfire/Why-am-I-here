#include "ArcGuardCore.h"

namespace ArcGuard
{
	void FGuard::Press(double T, const FTuning& R)
	{
		bHeld = true;
		if (R.Window > 0.f && T - LastTry >= R.Retry) PerfectUntil = T + R.Window;
		LastTry = T;
	}

	EResult FGuard::Receive(double T, float AngleDeg, float Share, float& Rage, float MaxRage, const FTuning& R)
	{
		if (!bHeld || AngleDeg > R.ArcDeg * 0.5f || AngleDeg < -R.ArcDeg * 0.5f) return EResult::Passe;
		if (IsPerfect(T))
		{
			if (T > ChainUntil) Rage = Rage + R.ParryRage < MaxRage ? Rage + R.ParryRage : MaxRage; // une fois par parade, pas par ennemi
			ChainUntil = T + R.Chain;
			LastTry = -10.0; // réussie : la suivante est possible tout de suite
			return EResult::Pare;
		}
		Rage -= Share * R.RageCost;
		if (Rage > 0.f) return EResult::Bloque;
		Rage = 0.f;
		bHeld = false; // il faudra rappuyer
		return EResult::Brise;
	}
}
