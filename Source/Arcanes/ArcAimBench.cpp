#include "ArcAimBench.h"
#include "ArcAim.h"

DEFINE_LOG_CATEGORY_STATIC(LogArcBench, Display, All);

namespace ArcBench
{
	struct FShot { float Speed; float Radius; float Life; };
	// flèche, trait arcanique, marteau, boule de feu (valeurs d'ArcAbilities)
	const FShot Shots[] = { { 4200.f, 11.f, 1.2f }, { 2800.f, 19.f, 2.5f }, { 2200.f, 36.f, 2.5f }, { 1800.f, 56.f, 2.5f } };

	struct FStats
	{
		float Hit = 0.f;       // % de tirs qui touchent l'ennemi voulu
		float Wrong = 0.f;     // % de tirs aidés vers un autre ennemi
		float P95 = 0.f;       // correction au départ, 95e centile (degrés)
		float BendP95 = 0.f;   // courbure totale en vol, 95e centile (degrés)
		float Empty = 0.f;     // % de tirs volontairement à côté qui sont déviés
		float Score = 0.f;
	};

	float Gauss(FRandomStream& R)
	{
		return FMath::Sqrt(-2.f * FMath::Loge(FMath::Max(1e-6f, R.FRand()))) * FMath::Cos(2.f * PI * R.FRand());
	}

	float Percentile(TArray<float>& V, float P)
	{
		if (V.Num() == 0) return 0.f;
		V.Sort();
		return V[FMath::Clamp(int32(P * V.Num()), 0, V.Num() - 1)];
	}

	FStats Run(const FArcAimTuning& T, bool bAssist, int32 Seed, int32 N)
	{
		FRandomStream R(Seed);
		int32 Hits = 0, Aimed = 0, Wrong = 0, Empties = 0, Moved = 0;
		TArray<float> Fix, Bends;
		const FVector Hero(0, 0, 92.f);
		const FVector Cam = Hero + FVector(-1118.f, 0.f, 1658.f); // bras de 20 m incliné à 56°
		constexpr float Dt = 1.f / 60.f;

		for (int32 s = 0; s < N; ++s)
		{
			const FShot& Shot = Shots[s % UE_ARRAY_COUNT(Shots)];
			TArray<FArcAimTarget> E;
			const int32 Num = R.RandRange(1, 8);
			for (int32 i = 0; i < Num; ++i)
			{
				FArcAimTarget M;
				M.Id = i;
				const float A = R.FRand() * 2.f * PI;
				const float D = R.FRandRange(300.f, 1600.f);
				M.Radius = R.FRandRange(30.f, 42.f);
				M.HalfHeight = R.FRandRange(62.f, 95.f);
				M.Pos = FVector(FMath::Cos(A) * D, FMath::Sin(A) * D, M.HalfHeight);
				// un peu plus de la moitié foncent sur le héros, les autres passent en travers (alliés, contournement)
				FVector Go = R.FRand() < 0.55f ? -M.Pos.GetSafeNormal2D() : FVector(1, 0, 0).RotateAngleAxis(R.FRand() * 360.f, FVector::UpVector);
				M.Vel = Go * R.FRandRange(330.f, 520.f);
				E.Add(M);
			}

			// un tir sur cinq vise volontairement le vide (huile, eau, piliers)
			const bool bEmpty = (s % 5) == 4;
			const int32 Want = R.RandRange(0, Num - 1);
			FVector Look;
			if (bEmpty)
			{
				const float A = R.FRand() * 2.f * PI;
				Look = FVector(FMath::Cos(A), FMath::Sin(A), 0) * R.FRandRange(400.f, 1400.f);
				bool bClear = true;
				for (const FArcAimTarget& M : E)
				{
					const FVector D = Look.GetSafeNormal();
					const float Along = FVector::DotProduct(M.Pos, D);
					if (Along > 0.f && (M.Pos - D * Along).Size2D() < 250.f) bClear = false;
				}
				if (!bClear) continue;
			}
			else
			{
				// l'œil et la main ont ~150 ms de retard, et la souris n'est jamais pile dessus
				const float Err = 42.f;
				Look = E[Want].Pos - E[Want].Vel * 0.15f + FVector(Gauss(R) * Err, Gauss(R) * Err, 0.f);
			}

			FArcAimQuery Q;
			Q.Origin = Hero + FVector(0, 0, 25.f);
			Q.RayOrigin = Cam;
			Q.RayDir = (Look - Cam).GetSafeNormal();
			Q.AimPoint = Cam + Q.RayDir * (Cam.Z / -Q.RayDir.Z);
			Q.bHasRay = true;
			Q.Speed = Shot.Speed;
			Q.Range = FMath::Min(2500.f, Shot.Speed * Shot.Life);

			FVector Dir = (Q.AimPoint - Hero).GetSafeNormal2D();
			int32 Lock = INDEX_NONE;
			if (bAssist)
			{
				const FArcAimResult A = ArcAim::Solve(Q, E, T);
				Dir = A.Dir;
				Lock = A.TargetId;
				if (!bEmpty) Fix.Add(A.CorrectionDeg);
				if (bEmpty) { ++Empties; if (Lock != INDEX_NONE) ++Moved; }
				else if (Lock != INDEX_NONE && Lock != Want) ++Wrong;
			}
			if (bEmpty) continue;
			++Aimed;

			FVector P = Q.Origin + Dir * 50.f;
			FVector V = Dir * Shot.Speed;
			float Turned = 0.f;
			float NextTurn = R.FRandRange(0.2f, 0.7f);
			bool bDone = false;
			for (float Time = 0.f; Time < Shot.Life && !bDone && P.Size2D() < 2600.f; Time += Dt)
			{
				if (Lock != INDEX_NONE && T.BendDegPerSec > 0.f)
				{
					const FVector Old = V;
					V = ArcAim::Bend(V, P, ArcAim::LeadPoint(P, E[Lock].Pos, E[Lock].Vel, Shot.Speed, T.Lead), T.BendDegPerSec * Dt);
					Turned += FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(Old.GetSafeNormal(), V.GetSafeNormal()), -1.f, 1.f)));
				}
				const FVector Next = P + V * Dt;
				if (Time > NextTurn)
				{
					NextTurn = Time + 0.5f;
					for (FArcAimTarget& M : E) M.Vel = M.Vel.RotateAngleAxis(R.FRandRange(-30.f, 30.f), FVector::UpVector);
				}
				float First = MAX_flt;
				int32 Who = INDEX_NONE;
				for (FArcAimTarget& M : E)
				{
					M.Pos += M.Vel * Dt;
					const FVector C = FMath::ClosestPointOnSegment(FVector(M.Pos.X, M.Pos.Y, P.Z), P, Next);
					if (FVector::Dist2D(C, M.Pos) < M.Radius + Shot.Radius)
					{
						const float D = FVector::Dist2D(C, P);
						if (D < First) { First = D; Who = M.Id; }
					}
				}
				if (Who != INDEX_NONE)
				{
					bDone = true;
					if (Who == Want) ++Hits;
				}
				P = Next;
			}
			Bends.Add(Turned);
		}

		FStats S;
		S.Hit = 100.f * Hits / FMath::Max(1, Aimed);
		S.Wrong = 100.f * Wrong / FMath::Max(1, Aimed);
		S.Empty = 100.f * Moved / FMath::Max(1, Empties);
		S.P95 = Percentile(Fix, 0.95f);
		S.BendP95 = Percentile(Bends, 0.95f);
		// Toucher rapporte ; se faire remarquer coûte cher.
		S.Score = S.Hit - 1.5f * S.Wrong - 1.f * S.Empty - 5.f * FMath::Max(0.f, S.P95 - 6.f) - 5.f * FMath::Max(0.f, S.BendP95 - 3.f);
		return S;
	}

	void Print(const TCHAR* Name, const FStats& S)
	{
		UE_LOG(LogArcBench, Display, TEXT("%-22s score %6.1f | touche %5.1f%% | mauvaise cible %4.1f%% | vide devie %4.1f%% | correction p95 %4.1f deg | courbe p95 %4.1f deg"),
			Name, S.Score, S.Hit, S.Wrong, S.Empty, S.P95, S.BendP95);
	}
}

int32 UArcAimBenchCommandlet::Main(const FString& Params)
{
	using namespace ArcBench;
	constexpr int32 N = 4000;
	const int32 Train = 101, Check = 90210;

	FArcAimTuning Best = ArcAim::ProjectileTuning(false);
	Print(TEXT("avant (sans aide)"), Run(Best, false, Check, N * 4));
	Print(TEXT("reglages du jeu"), Run(Best, true, Check, N * 4));

	FRandomStream R(5);
	FStats BestS = Run(Best, true, Train, N);
	int32 Kept = 0;
	float Step = 0.35f;
	for (int32 i = 0; i < 300; ++i)
	{
		FArcAimTuning T = Best;
		float* P[] = { &T.MaxAngleDeg, &T.CatchCm, &T.Strength, &T.Lead, &T.DistWeight, &T.BendDegPerSec };
		const float Lo[] = { 2.f, 20.f, 0.2f, 0.f, 0.f, 0.f };
		const float Hi[] = { 14.f, 220.f, 1.f, 1.f, 1.f, 60.f };
		for (int32 k = 0; k < UE_ARRAY_COUNT(P); ++k)
		{
			if (R.FRand() < 0.5f) *P[k] = FMath::Clamp(*P[k] + Gauss(R) * Step * 0.3f * (Hi[k] - Lo[k]), Lo[k], Hi[k]);
		}
		const FStats S = Run(T, true, Train, N);
		if (S.Score > BestS.Score)
		{
			Best = T;
			BestS = S;
			++Kept;
			Print(*FString::Printf(TEXT("essai %d garde"), i), S);
		}
		Step = FMath::Max(0.08f, Step * 0.992f);
	}
	UE_LOG(LogArcBench, Display, TEXT("300 essais, %d ameliorations gardees"), Kept);
	UE_LOG(LogArcBench, Display, TEXT("MEILLEUR MaxAngleDeg=%.2f CatchCm=%.1f Strength=%.3f Lead=%.3f DistWeight=%.3f BendDegPerSec=%.1f"),
		Best.MaxAngleDeg, Best.CatchCm, Best.Strength, Best.Lead, Best.DistWeight, Best.BendDegPerSec);
	// Contrôle sur des tirs jamais vus pendant la recherche.
	Print(TEXT("meilleur (controle)"), Run(Best, true, Check, N * 4));
	return 0;
}
