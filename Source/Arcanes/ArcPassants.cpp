#include "ArcPassants.h"
#include "ArcArena.h"
#include "Arcanes.h"
#include "ArcDeck.h"
#include "ArcFx.h"
#include "ArcGameState.h"
#include "ArcHero.h"
#include "ArcModel.h"
#include "ArcSound.h"
#include "ArcTypes.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StreamableManager.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
	constexpr float PasserWaist = 70.f, PasserLying = 36.f; // hauteur de son milieu, debout et couché : il culbute autour
	constexpr int32 PasserDeckMost = 5;               // éclairage allégé : moins de monde à la fois

	/** Ce point est-il à l'image, ou juste à côté ? */
	bool PasserOnScreen(const APlayerController* PC, const FVector& At)
	{
		FVector2D S;
		int32 Wide = 0, Tall = 0;
		PC->GetViewportSize(Wide, Tall);
		if (!PC->ProjectWorldLocationToScreen(At, S)) return false;
		return S.X > -0.08 * Wide && S.X < 1.08 * Wide && S.Y > -0.1 * Tall && S.Y < 1.15 * Tall;
	}
}

UArcPassants::UArcPassants()
{
	PrimaryComponentTick.bCanEverTick = true;
}

UArcPassants* UArcPassants::Build(AActor* Arena)
{
	if (!Arena || Arena->GetNetMode() != NM_Standalone) return nullptr;
	UArcPassants* P = NewObject<UArcPassants>(Arena);
	P->All.SetNum(ArcPassant::Strollers);
	P->Hooks.SetNum(ArcPassant::Strollers);
	P->Models.SetNum(ArcPassant::Strollers);
	for (int32 i = 0; i < ArcPassant::Strollers; ++i)
	{
		P->All[i].Me.Rng = ArcPassant::FRng(uint32(FMath::Rand()) + i * 7919u);
		P->All[i].Me.Pace = ArcPassant::Bank[i].Pace;
	}
	P->RegisterComponent();
	return P;
}

UArcPassants* UArcPassants::Get(const UWorld* W)
{
	if (!W || !AArcArena::IsOuest()) return nullptr;
	for (TActorIterator<AArcArena> It(W); It; ++It)
	{
		if (UArcPassants* P = It->IsActorBeingDestroyed() ? nullptr : It->FindComponentByClass<UArcPassants>()) return P;
	}
	return nullptr;
}

int32 UArcPassants::Num() const
{
	int32 N = 0;
	for (const FOne& O : All) N += O.bHere ? 1 : 0;
	return N;
}

const ArcPassant::FWalker* UArcPassants::Any() const
{
	for (const FOne& O : All) if (O.bHere) return &O.Me;
	return nullptr;
}

// ------------------------------------------------------------------------------------------------
// Les coups
// ------------------------------------------------------------------------------------------------

int32 UArcPassants::Strike(const UWorld* W, const FVector& At, float Radius, const FVector& Dir, float CosHalf)
{
	UArcPassants* P = Get(W);
	if (!P) return 0;
	int32 N = 0;
	for (int32 i = 0; i < P->All.Num(); ++i)
	{
		const ArcPassant::FWalker& Me = P->All[i].Me;
		if (!P->All[i].bHere || At.Z - Me.Z > 340.f || At.Z - Me.Z < -160.f) continue;
		const FVector To(Me.X - At.X, Me.Y - At.Y, 0.0);
		const double D = To.Size();
		if (D > Radius + ArcPassant::Body) continue;
		const FVector Way = D > 1.0 ? To / D : FVector::ZeroVector;
		if (!Dir.IsNearlyZero() && D > ArcPassant::Body + 45.f && FVector::DotProduct(Way, Dir.GetSafeNormal2D()) < CosHalf) continue;
		P->Hurl(i, Dir.IsNearlyZero() || CosHalf < 0.f ? Way : Dir);
		++N;
	}
	return N;
}

int32 UArcPassants::StrikeLine(const UWorld* W, const FVector& From, const FVector& To, float Radius)
{
	UArcPassants* P = Get(W);
	if (!P) return 0;
	int32 N = 0;
	for (int32 i = 0; i < P->All.Num(); ++i)
	{
		const ArcPassant::FWalker& Me = P->All[i].Me;
		const double Z = FMath::Min(From.Z, To.Z) - Me.Z;
		if (!P->All[i].bHere || Z < -160.0 || Z > 260.0) continue;
		const FVector L(Me.X, Me.Y, 0.0);
		const FVector On = FMath::ClosestPointOnSegment(L, FVector(From.X, From.Y, 0.0), FVector(To.X, To.Y, 0.0));
		if (FVector::Dist2D(On, L) > Radius + ArcPassant::Body) continue;
		P->Hurl(i, To - From);
		++N;
	}
	return N;
}

void UArcPassants::Hurl(int32 i, const FVector& Dir)
{
	ArcPassant::FWalker& Me = All[i].Me;
	if (!Me.Fling(float(Dir.X), float(Dir.Y))) return;
	const FVector At(Me.X, Me.Y, Me.Z + PasserWaist);
	ArcSound::Play(this, EArcSfx::Hit, At, 0.8f, 1.25f);
	AArcFx::Burst(GetWorld(), At, 55.f, FLinearColor(1.f, 0.95f, 0.8f), 0.25f);
}

// ------------------------------------------------------------------------------------------------
// Leur vie
// ------------------------------------------------------------------------------------------------

void UArcPassants::Show(int32 i, bool bShow)
{
	All[i].bHere = bShow;
	if (Hooks[i]) Hooks[i]->SetVisibility(bShow, true);
}

void UArcPassants::Dress(int32 i)
{
	FOne& O = All[i];
	const FString Model = ANSI_TO_TCHAR(ArcPassant::Bank[i].Model);
	if (!O.bAsked)
	{
		O.bAsked = true;
		O.Wait = UArcModel::Preload(*Model);
		return;
	}
	if (O.Wait.IsValid() && !O.Wait->HasLoadCompleted()) return;
	O.bTried = true;
	USceneComponent* H = NewObject<USceneComponent>(GetOwner());
	H->SetMobility(EComponentMobility::Movable);
	H->SetupAttachment(GetOwner()->GetRootComponent());
	H->RegisterComponent();
	UArcModel* M = UArcModel::Build(GetOwner(), H, *Model, ArcPassant::Bank[i].Size);
	if (!M)
	{
		UE_LOG(LogArcanes, Warning, TEXT("Passants : modele absent, %s"), *Model);
		H->DestroyComponent();
		return;
	}
	for (UMaterialInstanceDynamic* MID : { M->BodyMID.Get(), M->WeaponMID.Get() })
	{
		Arc::SetColor(MID, FLinearColor::White, 0.f);
		MID->SetScalarParameterValue(TEXT("Perso"), 1.f); // le même trait épais que les héros et les ennemis
	}
	Hooks[i] = H;
	Models[i] = M;
	Show(i, false);
}

bool UArcPassants::Bring(int32 i, const FVector& Hero, bool bFresh)
{
	const ArcMap::FMap& M = AArcArena::Plan();
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	for (int32 k = 0; k < 6; ++k)
	{
		ArcMap::FPt P;
		if (!ArcPassant::Somewhere(M, Rng, float(Hero.X), float(Hero.Y), bFresh ? 450.f : ArcPassant::NewNear, bFresh ? 2800.f : ArcPassant::NewFar, P)) continue;
		if (!bFresh && PC && (PasserOnScreen(PC, FVector(P.X, P.Y, M.FloorAt(P.X, P.Y))) || PasserOnScreen(PC, FVector(P.X, P.Y, M.FloorAt(P.X, P.Y) + 190.f)))) continue;
		All[i].Me.Place(M, P.X, P.Y);
		Show(i, true);
		return true;
	}
	return false;
}

void UArcPassants::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	const APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	const AArcGameState* G = GetWorld()->GetGameState<AArcGameState>();
	if (!AArcArena::IsOuest() || !Pawn || !G) return;
	const ArcMap::FMap& M = AArcArena::Plan();
	const FVector Hero = Pawn->GetActorLocation();
	const AArcHero* H = Cast<AArcHero>(Pawn);
	const float Dt = FMath::Min(DeltaTime, 0.1f);
	Time += Dt;
	if (FVector::Dist2D(Hero, Last) > 1500.0) Fresh = 4.f; // arrivé d'un coup : les rues se peuplent autour de lui
	Last = Hero;
	Fresh = FMath::Max(0.f, Fresh - Dt);

	const int32 Want = FMath::Min(ArcPassant::CrowdAt(M, float(Hero.X), float(Hero.Y)), UArcDeck::IsFast() ? PasserDeckMost : ArcPassant::Strollers);
	const bool bDanger = G->Phase == EArcPhase::Fight;
	const bool bCharges = H && !H->IsDead() && H->IsDashing();
	int32 Here = Num();
	bool bBusy = false; // un seul corps construit par image
	for (int32 i = 0; i < All.Num(); ++i)
	{
		FOne& O = All[i];
		if (!Models[i])
		{
			if (Want > 0 && !O.bTried && !bBusy) { Dress(i); bBusy = O.bTried; }
			continue;
		}
		if (!O.bHere)
		{
			if (Here < Want && Bring(i, Hero, Fresh > 0.f)) ++Here;
			continue;
		}
		const double Away = FVector::Dist2D(Hero, FVector(O.Me.X, O.Me.Y, 0.0));
		if (Away > ArcPassant::Far)
		{
			Show(i, false);
			--Here;
			continue;
		}
		if (bCharges && Away < ArcPassant::Body + H->GetSimpleCollisionRadius() + 12.f && FMath::Abs(H->GetFeetZ() - O.Me.Z) < 160.f) Hurl(i, H->GetVelocity());
		const ArcPassant::EMood Was = O.Me.Mood;
		O.Me.Step(M, Dt, float(Hero.X), float(Hero.Y), bDanger);
		if (Was == ArcPassant::EMood::Fly && O.Me.Mood == ArcPassant::EMood::Down)
		{
			const FVector At(O.Me.X, O.Me.Y, O.Me.Z + 12.f);
			ArcSound::Play(this, EArcSfx::Thump, At, 0.35f, 1.5f);
			AArcFx::Burst(GetWorld(), At, 70.f, FLinearColor(0.85f, 0.6f, 0.38f), 0.35f);
		}
		for (int32 j = 0; j < i && !bDanger; ++j) if (All[j].bHere && Rng.F() < 0.6f * Dt) ArcPassant::FWalker::Meet(O.Me, All[j].Me);
		Pose(i, Dt);
	}
}

void UArcPassants::Pose(int32 i, float Dt)
{
	const ArcPassant::FWalker& Me = All[i].Me;
	const float Size = ArcPassant::Bank[i].Size;
	// il tourne autour de sa taille, qui descend quand il est couché
	const float S = FMath::Sin(FMath::DegreesToRadians(Me.Tumble));
	const FRotator Rot(Me.Tumble, Me.Yaw, 0.f);
	const FVector Mid(Me.X, Me.Y, Me.Z + Size * FMath::Lerp(PasserWaist, PasserLying, S * S));
	Hooks[i]->SetWorldLocationAndRotation(Mid - Rot.RotateVector(FVector(0.f, 0.f, PasserWaist * Size)), Rot);

	UArcModel* Body = Models[i];
	const UStaticMeshComponent* Trunk = Body->Piece(TEXT("corps"));
	if (Trunk && !Trunk->WasRecentlyRendered(0.4f)) return; // personne ne le voit

	const bool bScared = Me.Mood == ArcPassant::EMood::Flee || Me.Mood == ArcPassant::EMood::Rise;
	const bool bWaves = Me.Wave < ArcPassant::WaveTime;
	FArcPose P;
	P.Speed = Me.OnFeet() ? Me.Speed : 0.f;
	P.Face = Me.Mood == ArcPassant::EMood::Fly || Me.Mood == ArcPassant::EMood::Down ? EArcFace::Touche : bScared ? EArcFace::Peur : bWaves || Me.Chat > 0.f ? EArcFace::Content : EArcFace::Neutre;
	Body->Animate(Dt, P);
	if (Me.Limp > 0.f)
	{
		// une poupée de chiffon : chaque membre bat à son rythme
		const float L = Me.Limp, A = Time * 19.f + i * 1.7f;
		Body->Pose(TEXT("bras_g"), FRotator(L * (75.f + 70.f * FMath::Sin(A)), 0.f, L * -(35.f + 25.f * FMath::Sin(A * 0.7f))));
		Body->Pose(TEXT("bras_d"), FRotator(L * (75.f + 70.f * FMath::Sin(A + 2.1f)), 0.f, L * (35.f + 25.f * FMath::Sin(A * 0.8f + 1.f))));
		Body->Pose(TEXT("jambe_g"), FRotator(L * 48.f * FMath::Sin(A * 0.9f + 0.6f), 0.f, 0.f));
		Body->Pose(TEXT("jambe_d"), FRotator(L * 48.f * FMath::Sin(A * 0.9f + 3.3f), 0.f, 0.f));
		Body->Pose(TEXT("tete"), FRotator(L * 16.f * FMath::Sin(A * 1.1f), 0.f, L * 14.f * FMath::Sin(A * 0.6f)));
	}
	else if (Me.Mood == ArcPassant::EMood::Flee)
	{
		// les bras en l'air
		const float A = Time * 16.f + i;
		Body->Pose(TEXT("bras_g"), FRotator(150.f, 0.f, -12.f + 16.f * FMath::Sin(A)));
		Body->Pose(TEXT("bras_d"), FRotator(110.f, 0.f, 12.f + 16.f * FMath::Sin(A + 1.f)));
	}
	else if (bWaves)
	{
		const float K = FMath::SmoothStep(0.f, 0.25f, Me.Wave) * (1.f - FMath::SmoothStep(ArcPassant::WaveTime - 0.3f, ArcPassant::WaveTime, Me.Wave));
		Body->Pose(TEXT("bras_g"), FRotator(150.f * K, 0.f, K * (-22.f + 20.f * FMath::Sin(Me.Wave * 13.f))));
	}
	else if (Me.Chat > 0.f)
	{
		// il parle avec les mains, par bouffées
		const float K = FMath::Max(0.f, FMath::Sin(Time * 1.6f + i * 2.4f));
		Body->Pose(TEXT("bras_g"), FRotator(K * (42.f + 16.f * FMath::Sin(Time * 8.f)), 0.f, -14.f * K));
		Body->Pose(TEXT("tete"), FRotator(10.f + 5.f * K * FMath::Sin(Time * 8.f), 0.f, 4.f * FMath::Sin(Time * 1.3f + i)));
	}
}
