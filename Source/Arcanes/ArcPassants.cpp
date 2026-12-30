#include "ArcPassants.h"
#include "ArcArena.h"
#include "Arcanes.h"
#include "ArcDeck.h"
#include "ArcFx.h"
#include "ArcGameState.h"
#include "ArcHero.h"
#include "ArcModel.h"
#include "ArcOuest.h"
#include "ArcParole.h"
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

	constexpr int32 PasserLaid = 6;                   // bouquets au sol, au plus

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
	P->Flowers.SetNum(ArcPassant::Strollers);
	P->Tears.SetNum(ArcPassant::Strollers * 2);
	P->Laid.SetNum(PasserLaid);
	P->Voices.SetNum(ArcPassant::Strollers);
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

int32 UArcPassants::CountAt(ArcPassant::EErrand What) const
{
	int32 N = 0;
	for (const FOne& O : All) N += O.bHere && O.Me.AtPlace() && O.Me.Errand == What ? 1 : 0;
	return N;
}

const ArcPassant::FWalker* UArcPassants::Any() const
{
	for (const FOne& O : All) if (O.bHere && O.Me.OnFeet()) return &O.Me; // de préférence quelqu'un qui marche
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
	if (!Me.Fling(Town, float(Dir.X), float(Dir.Y))) return;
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
	if (!bShow) All[i].Me.Drop(&Town); // sa place à l'église est libre pour un autre
	Track(i);
}

void UArcPassants::Track(int32 i)
{
	FOne& O = All[i];
	const ArcPassant::FWalker& Me = O.Me;
	const ArcMap::FMap& M = AArcArena::Plan();
	const int32 House = O.bHere ? ArcChemin::HouseAt(M, Me.X, Me.Y) : INDEX_NONE;
	const UArcOuest* West = UArcOuest::Get(GetWorld());
	O.bVeiled = House >= 0 && West && !West->IsInside(House);
	// caché, et non « invisible » : ses visages gardent chacun leur propre réglage
	if (Hooks[i] && Hooks[i]->bHiddenInGame == (O.bHere && !O.bVeiled)) Hooks[i]->SetHiddenInGame(!O.bHere || O.bVeiled, true);
	if (!Voices[i].IsValid() && O.bHere) Voices[i] = AArcHabitant::Voice(GetWorld(), FName(ANSI_TO_TCHAR(ArcPassant::Bank[i].Id)));
	if (AArcHabitant* V = Voices[i].Get())
	{
		const bool bGrave = Me.AtPlace() && Me.Errand == ArcPassant::EErrand::Tombe;
		const ArcParole::EPlace Where = bGrave ? ArcParole::EPlace::Tombe : House < 0 ? ArcParole::EPlace::Rue
			: FCStringAnsi::Strcmp(M.Houses[size_t(House)].Front, "western_eglise") == 0 ? ArcParole::EPlace::Eglise : ArcParole::EPlace::Maison;
		const bool bTalks = Me.Mood == ArcPassant::EMood::Stroll || Me.Mood == ArcPassant::EMood::Rest || Me.Mood == ArcPassant::EMood::Busy;
		V->Follow(FVector(Me.X, Me.Y, Me.Z), ArcPassant::Bank[i].Size, Where, O.bHere && !O.bVeiled && bTalks);
	}
}

void UArcPassants::EndPlay(const EEndPlayReason::Type Reason)
{
	for (const TWeakObjectPtr<AArcHabitant>& V : Voices) if (V.IsValid()) V->Destroy();
	Super::EndPlay(Reason);
}

void UArcPassants::LayFlowers(int32 i)
{
	TObjectPtr<UArcModel>& B = Laid[NextLaid];
	if (!B)
	{
		B = UArcModel::Build(GetOwner(), GetOwner()->GetRootComponent(), TEXT("western_bouquet"));
		if (!B) return; // pas encore importé
		Arc::SetColor(B->BodyMID, FLinearColor::White, 0.f);
	}
	NextLaid = (NextLaid + 1) % PasserLaid;
	const ArcPassant::FWalker& Me = All[i].Me;
	const FRotator Way(0.f, Me.Yaw, 0.f);
	const FVector At = FVector(Me.X, Me.Y, 0.f) + Way.RotateVector(FVector(62.f, Rng.R(-26.f, 26.f), 0.f));
	B->SetWorldLocationAndRotation(FVector(At.X, At.Y, AArcArena::Plan().FloorAt(float(At.X), float(At.Y)) + 13.f), FRotator(-78.f, Me.Yaw + Rng.R(-35.f, 35.f), 0.f));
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
	const auto Give = [this, M](const TCHAR* Part, const TCHAR* What, const FVector& At) -> UArcModel*
	{
		USceneComponent* Under = M->Piece(Part);
		UArcModel* T = Under ? UArcModel::Build(GetOwner(), Under, What) : nullptr;
		if (!T) return nullptr;
		Arc::SetColor(T->BodyMID, FLinearColor::White, 0.f);
		T->SetRelativeLocationAndRotation(At, FRotator::ZeroRotator);
		T->SetVisibility(false, true);
		return T;
	};
	Flowers[i] = Give(TEXT("bras_g"), TEXT("western_bouquet"), FVector(25.f, 18.f, -20.f));
	for (int32 k = 0; k < 2; ++k) Tears[i * 2 + k] = Give(TEXT("tete"), TEXT("western_larme"), FVector::ZeroVector);
	Show(i, false);
}

bool UArcPassants::Bring(int32 i, const FVector& Hero, bool bFresh)
{
	const ArcMap::FMap& M = AArcArena::Plan();
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	// il manque quelqu'un à l'église ou au cimetière ? Il y est déjà, si l'on n'a pas pu le voir arriver
	if (const int Seat = ArcPassant::Vacant(Town, Rng, float(Hero.X), float(Hero.Y)); Seat >= 0)
	{
		const ArcMap::FPlace& P = M.Places[size_t(Seat)];
		const FVector At(P.P.X, P.P.Y, M.FloorAt(P.P.X, P.P.Y) + P.Rise);
		const UArcOuest* West = UArcOuest::Get(GetWorld());
		const bool bBehindWalls = P.House >= 0 && West && !West->IsInside(P.House);
		if (bFresh || bBehindWalls || !PC || (!PasserOnScreen(PC, At) && !PasserOnScreen(PC, At + FVector(0.f, 0.f, 190.f))))
		{
			All[i].Me.Seat(Town, Seat);
			Show(i, true);
			return true;
		}
	}
	const bool bWild = ArcPassant::CrowdAt(M, float(Hero.X), float(Hero.Y)) <= 2; // au campement, il n'y a pas de rue
	for (int32 k = 0; k < 6; ++k)
	{
		ArcMap::FPt P;
		if (!ArcPassant::Somewhere(Town, Rng, float(Hero.X), float(Hero.Y), bFresh ? 450.f : ArcPassant::NewNear, bFresh ? 2800.f : ArcPassant::NewFar, P, bWild)) continue;
		if (!bFresh && PC && (PasserOnScreen(PC, FVector(P.X, P.Y, M.FloorAt(P.X, P.Y))) || PasserOnScreen(PC, FVector(P.X, P.Y, M.FloorAt(P.X, P.Y) + 190.f)))) continue;
		All[i].Me.Place(Town, P.X, P.Y);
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
	Town.Update(M); // refaite seulement quand un passage s'ouvre
	Town.Budget = 1;
	const UArcParole* Talk = UArcParole::Get(this);
	const bool bBelow = AArcArena::CellarAt(Pawn->GetActorLocation()) >= 0; // les rues restent peuplées au-dessus d'une cave
	const FVector Hero = AArcArena::Surface(Pawn->GetActorLocation());
	const AArcHero* H = Cast<AArcHero>(Pawn);
	const float Dt = FMath::Min(DeltaTime, 0.1f);
	Time += Dt;
	if (FVector::Dist2D(Hero, Last) > 1500.0) Fresh = 4.f; // arrivé d'un coup : les rues se peuplent autour de lui
	Last = Hero;
	Fresh = FMath::Max(0.f, Fresh - Dt);

	const int32 Want = FMath::Min(ArcPassant::CrowdAt(M, float(Hero.X), float(Hero.Y)), UArcDeck::IsFast() ? PasserDeckMost : ArcPassant::Strollers);
	const bool bDanger = G->Phase == EArcPhase::Fight;
	const bool bCharges = H && !bBelow && !H->IsDead() && H->IsDashing();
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
		const bool bFlowers = O.Me.HasFlowers();
		O.Me.bListen = Talk && Talk->IsTalking() && Voices[i].IsValid() && Talk->GetNear() == Voices[i].Get();
		O.Me.Step(Town, Dt, float(Hero.X), float(Hero.Y), bDanger);
		if (bFlowers && O.Me.Mood == ArcPassant::EMood::Busy && !O.Me.HasFlowers()) LayFlowers(i);
		Track(i);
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
	if (Flowers[i] && Flowers[i]->GetVisibleFlag() != Me.HasFlowers()) Flowers[i]->SetVisibility(Me.HasFlowers(), true);
	// on ne prie pas, et on ne fleurit pas une tombe, un outil à la main
	const bool bTool = !Me.AtPlace() && Me.Errand != ArcPassant::EErrand::Tombe;
	if (UStaticMeshComponent* Tool = Body->Piece(TEXT("arme")); Tool && Tool->GetVisibleFlag() != bTool) Tool->SetVisibility(bTool);
	const bool bCries = Me.Mood == ArcPassant::EMood::Busy && Me.Errand == ArcPassant::EErrand::Tombe && Me.T > ArcPassant::LayTime + 0.6f && !Me.bListen;
	for (int32 k = 0; k < 2; ++k) if (UArcModel* Tear = Tears[i * 2 + k]; Tear && Tear->GetVisibleFlag() != bCries) Tear->SetVisibility(bCries, true);
	if (All[i].bVeiled) return;
	const UStaticMeshComponent* Trunk = Body->Piece(TEXT("corps"));
	if (Trunk && !Trunk->WasRecentlyRendered(0.4f)) return; // personne ne le voit

	const bool bScared = Me.Mood == ArcPassant::EMood::Flee || Me.Mood == ArcPassant::EMood::Rise;
	const bool bWaves = Me.Wave < ArcPassant::WaveTime;
	FArcPose P;
	P.Speed = Me.OnFeet() ? Me.Speed : 0.f;
	P.Face = Me.Mood == ArcPassant::EMood::Fly || Me.Mood == ArcPassant::EMood::Down ? EArcFace::Touche : bScared ? EArcFace::Peur : bCries ? EArcFace::Peur : bWaves || Me.bListen || Me.Chat > 0.f ? EArcFace::Content : EArcFace::Neutre;
	Body->Animate(Dt, P);
	if (Me.AtPlace()) PoseAtPlace(i);
	else if (Me.Limp > 0.f)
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

void UArcPassants::PoseAtPlace(int32 i)
{
	const ArcPassant::FWalker& Me = All[i].Me;
	UArcModel* Body = Models[i];
	const bool bBusy = Me.Mood == ArcPassant::EMood::Busy;
	const float In = Me.Mood == ArcPassant::EMood::Leave ? 1.f - Me.Glide : bBusy ? 1.f : Me.Glide; // assis, ou penché, de plus en plus
	if (Me.Errand == ArcPassant::EErrand::Priere)
	{
		// assis, les mains jointes, la tête basse ; de temps en temps, il regarde l'étoile
		const float Up = bBusy ? FMath::Max(0.f, FMath::Sin(Time * 0.45f + i * 1.9f) - 0.75f) * 4.f : 0.f, Nod = 2.f * FMath::Sin(Time * 1.7f + i);
		for (const TCHAR* Leg : { TEXT("jambe_g"), TEXT("jambe_d") }) Body->Pose(Leg, FRotator(38.f * In, 0.f, 0.f), FVector(21.f, 0.f, 4.f) * In);
		if (Me.bListen) return;
		Body->Pose(TEXT("bras_g"), FRotator(30.f * In + Nod, 34.f * In, 0.f));
		Body->Pose(TEXT("bras_d"), FRotator(30.f * In + Nod, -34.f * In, 0.f));
		Body->Pose(TEXT("tete"), FRotator((-16.f + 30.f * Up) * In + Nod, 0.f, 0.f));
		return;
	}
	if (Me.bListen || !bBusy) return;
	if (Me.T < ArcPassant::LayTime)
	{
		// il se penche et tend le bouquet vers la tombe
		const float K = FMath::Sin(FMath::Clamp(Me.T / ArcPassant::LayTime, 0.f, 1.f) * PI * 0.5f);
		Hooks[i]->SetWorldRotation(FRotator(-20.f * K, Me.Yaw, 0.f));
		Body->Pose(TEXT("bras_g"), FRotator(FMath::Lerp(20.f, 42.f, K), 14.f * K, 0.f));
		Body->Pose(TEXT("tete"), FRotator(-14.f * K, 0.f, 0.f));
		return;
	}
	// il pleure : une main aux yeux, puis l'autre, et les épaules secouées
	const float C = Me.T - ArcPassant::LayTime, K = FMath::SmoothStep(0.f, 0.7f, C), Sob = FMath::Abs(FMath::Sin(C * 7.f)) * FMath::Max(0.f, FMath::Sin(C * 1.3f));
	const bool bLeft = FMath::Fmod(C, 6.f) < 3.f;
	Hooks[i]->SetWorldLocationAndRotation(FVector(Me.X, Me.Y, Me.Z + 2.5f * Sob), FRotator(FMath::Lerp(-20.f, -5.f, K) - 2.f * Sob, Me.Yaw, 0.f));
	Body->Pose(bLeft ? TEXT("bras_g") : TEXT("bras_d"), FRotator(K * (112.f + 7.f * Sob), K * (bLeft ? 38.f : -38.f), 0.f));
	Body->Pose(TEXT("tete"), FRotator(K * (-15.f - 5.f * Sob), 0.f, 4.f * FMath::Sin(C * 0.8f)));
	for (int32 k = 0; k < 2; ++k)
	{
		UArcModel* Tear = Tears[i * 2 + k];
		if (!Tear) continue;
		const float F = FMath::Frac(C * 0.9f + 0.5f * k), Side = k ? 1.f : -1.f; // de la joue jusque devant ses pieds
		Tear->SetRelativeLocation(FVector(40.f + 9.f * F, Side * (15.f + 10.f * F), 1.f + 16.f * F - 95.f * F * F));
		Tear->SetRelativeScale3D(FVector(FMath::Min(1.f, F * 6.f) * 1.3f));
	}
}
