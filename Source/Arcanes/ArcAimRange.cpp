#include "ArcAimRange.h"
#include "ArcPlayerController.h"
#include "ArcHero.h"
#include "ArcMonster.h"
#include "ArcIntro.h"
#include "ArcRules.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

DEFINE_LOG_CATEGORY_STATIC(LogArcRange, Display, All);

namespace
{
	struct FRangePhase { const TCHAR* Class; int32 Slot; int32 Assist; };
	const FRangePhase Phases[] = {
		{ TEXT("archer"), 0, 0 }, { TEXT("archer"), 0, 1 },
		{ TEXT("mage"), 0, 0 }, { TEXT("mage"), 0, 1 },
		{ TEXT("guerrier"), 0, 0 }, { TEXT("guerrier"), 0, 1 },
	};
	constexpr float PhaseLen = 45.f;
	float HandError = 42.f; // cm, comme dans ArcAimBench ; -ArcMain=80 pour une main plus maladroite
}

AArcAimRange::AArcAimRange()
{
	PrimaryActorTick.bCanEverTick = true;
	int32 Seed = 1234;
	FParse::Value(FCommandLine::Get(), TEXT("ArcGraine="), Seed);
	R.Initialize(Seed);
	// -ArcMelee : seulement le corps a corps
	if (FParse::Param(FCommandLine::Get(), TEXT("ArcMelee"))) Phase = 3;
	FParse::Value(FCommandLine::Get(), TEXT("ArcMain="), HandError);
}

void AArcAimRange::Finish()
{
	AArcHero* H = PC ? PC->GetHero() : nullptr;
	if (H && Phase >= 0 && Shots > 0)
	{
		Corrections.Sort();
		const float P95 = Corrections.Num() ? Corrections[FMath::Min(Corrections.Num() - 1, int32(Corrections.Num() * 0.95f))] : 0.f;
		const int32 Hits = H->ShotsLanded - StartLanded;
		UE_LOG(LogArcRange, Display, TEXT("%-9s aide=%d | attaques %3d | au but %3d (%.0f%%) | correction p95 %.1f deg"),
			Phases[Phase].Class, Phases[Phase].Assist, Shots, Hits, 100.f * Hits / FMath::Max(1, Shots), P95);
	}
}

void AArcAimRange::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	AArcHero* H = PC ? PC->GetHero() : nullptr;
	if (!H) return;
	if (AArcIntro* I = AArcIntro::Get(GetWorld())) { I->Skip(); return; }
	Warmup += DeltaSeconds;
	if (Warmup < 2.f) return;

	// les armures repoussent le heros : on le ramene, sinon on mesure la noyade et pas la visee
	if (Home.IsZero()) Home = H->GetActorLocation();
	if (H->IsInWater() || FVector::Dist2D(H->GetActorLocation(), Home) > 500.f)
	{
		H->TeleportTo(Home, H->GetActorRotation());
		return;
	}

	PhaseTime -= DeltaSeconds;
	if (PhaseTime <= 0.f)
	{
		Finish();
		if (++Phase >= UE_ARRAY_COUNT(Phases))
		{
			UE_LOG(LogArcRange, Display, TEXT("BANC TERMINE"));
			FPlatformMisc::RequestExit(false);
			Destroy();
			return;
		}
		PhaseTime = PhaseLen;
		H->bBotAim = true;
		H->bGodMode = true;
		H->SetClass(Phases[Phase].Class);
		if (IConsoleVariable* V = IConsoleManager::Get().FindConsoleVariable(TEXT("arc.AimAssist"))) V->Set(Phases[Phase].Assist, ECVF_SetByCode);
		for (TActorIterator<AArcMonster> It(GetWorld()); It; ++It) It->Destroy();
		Want.Reset();
		Shots = 0;
		StartLanded = H->ShotsLanded;
		Corrections.Reset();
	}

	const bool bMelee = FCString::Strcmp(Phases[Phase].Class, TEXT("guerrier")) == 0;
	const FVector Me = H->GetActorLocation();
	TArray<AArcCharacterBase*> Alive;
	for (TActorIterator<AArcMonster> It(GetWorld()); It; ++It)
	{
		if (It->IsDead()) continue;
		// un monstre arrivé au contact ne teste plus la visée à distance : on le remplace
		if (!bMelee && FVector::Dist2D(It->GetActorLocation(), Me) < 330.f) { It->Destroy(); continue; }
		Alive.Add(*It);
	}
	while (Alive.Num() < 5)
	{
		const EArcMonsterKind Kinds[] = { EArcMonsterKind::Gobelin, EArcMonsterKind::Squelette, EArcMonsterKind::Armure };
		const FVector Dir = FVector(1, 0, 0).RotateAngleAxis(R.FRand() * 360.f, FVector::UpVector);
		const FVector At = ArcRules::GroundPoint(GetWorld(), Me + Dir * R.FRandRange(700.f, 1400.f) + FVector(0, 0, 200.f));
		AArcMonster* M = AArcMonster::SpawnMonster(GetWorld(), Kinds[bMelee ? R.RandRange(0, 1) * 2 : R.RandRange(0, 2)], At, 100.f, 0.f);
		if (!M) break;
		Alive.Add(M);
	}

	if (!Want.IsValid() || Want->IsDead())
	{
		// un joueur vise ce qu'il voit et peut atteindre
		AArcCharacterBase* Pick = Alive[R.RandRange(0, Alive.Num() - 1)];
		FHitResult Hit;
		FCollisionQueryParams Q(SCENE_QUERY_STAT(ArcRange), false, H);
		if (GetWorld()->LineTraceSingleByObjectType(Hit, Me, Pick->GetActorLocation(), FCollisionObjectQueryParams(ECC_WorldStatic), Q))
		{
			Pick->Destroy();
			return;
		}
		Want = Pick;
		Trace.Reset();
	}

	const double T = GetWorld()->GetTimeSeconds();
	Trace.Add(TPair<double, FVector>(T, Want->GetActorLocation()));
	while (Trace.Num() > 1 && Trace[1].Key <= T - 0.15) Trace.RemoveAt(0);

	const FVector Look = Trace[0].Value + Error;
	const FVector Cam = Me + FVector(-1118.f, 0.f, 1658.f);
	const FVector Ray = (Look - Cam).GetSafeNormal();
	const float FloorZ = Me.Z - 92.f;
	H->SetAimRay(Cam + Ray * ((FloorZ - Cam.Z) / Ray.Z), Cam, Ray);

	if (T - Trace[0].Key < 0.1) return; // le temps de regarder la nouvelle cible
	if (bMelee && FVector::Dist2D(Want->GetActorLocation(), Me) > 420.f)
	{
		// personne ne frappe a l'epee un ennemi a dix metres : on prend le plus proche
		for (AArcCharacterBase* C : Alive)
		{
			if (FVector::Dist2D(C->GetActorLocation(), Me) < 420.f) { Want = C; Trace.Reset(); break; }
		}
		return;
	}
	const int32 LandedBefore = H->ShotsLanded;
	if (H->GetCooldownLeft(0) <= 0.f && H->TryCast(Phases[Phase].Slot))
	{
		if (bMelee && H->ShotsLanded > LandedBefore) H->ShotsLanded = LandedBefore + 1; // un coup large compte une fois
		if (bMelee && H->ShotsLanded == LandedBefore)
		{
			UE_LOG(LogArcRange, Display, TEXT("rate : cible a %.0f cm (dz %.0f), corrige %.1f deg, heros %s eau=%d"),
				FVector::Dist2D(Want->GetActorLocation(), Me), Want->GetActorLocation().Z - Me.Z, H->LastCorrectionDeg, *Me.ToCompactString(), H->IsInWater() ? 1 : 0);
		}
		++Shots;
		Corrections.Add(H->LastCorrectionDeg);
		const float A = R.FRand() * 2.f * PI;
		const float G = HandError * FMath::Sqrt(-2.f * FMath::Loge(FMath::Max(1e-6f, R.FRand())));
		Error = FVector(FMath::Cos(A) * G, FMath::Sin(A) * G, 0.f);
		if (R.FRand() < 0.35f) Want.Reset(); // change de cible de temps en temps
	}
}
