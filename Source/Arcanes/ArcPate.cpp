#include "ArcPate.h"
#include "ArcArena.h"
#include "ArcClay.h"
#include "ArcDeck.h"
#include "ArcGameState.h"
#include "ArcHero.h"
#include "ArcModel.h"
#include "ArcSac.h"
#include "ArcSound.h"
#include "ArcTypes.h"
#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
	const FLinearColor PateWord(1.f, 0.82f, 0.4f);
	FVector PateToWorld(const ArcPate::FVec& V) { return FVector(V.X, V.Y, V.Z); }
	ArcPate::FVec PateToCore(const FVector& V) { return { float(V.X), float(V.Y), float(V.Z) }; }
	bool PateAlone(const UWorld* W) { return W && W->GetNetMode() == NM_Standalone; }
}

// ------------------------------------------------------------------------------------------------
// Dessin en groupe
// ------------------------------------------------------------------------------------------------

UInstancedStaticMeshComponent* ArcPate::Group(AActor* Owner, USceneComponent* Parent, int32 C, bool bShadow)
{
	UInstancedStaticMeshComponent* I = NewObject<UInstancedStaticMeshComponent>(Owner);
	I->SetStaticMesh(ArcClay::Mesh(TEXT("boule")));
	I->SetMobility(EComponentMobility::Movable);
	I->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	I->SetGenerateOverlapEvents(false);
	I->SetCanEverAffectNavigation(false);
	I->SetCastShadow(bShadow);
	UArcDeck::Simplify(I);
	I->SetupAttachment(Parent);
	I->RegisterComponent();
	Owner->AddInstanceComponent(I);
	UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(ArcClay::Material(), I);
	Arc::SetColor(MID, Color(C), 0.f);
	I->SetMaterial(0, MID);
	return I;
}

FTransform ArcPate::Place(const FLump& L)
{
	return FTransform(FRotator(0.f, L.Yaw, 0.f), FVector(L.P.X, L.P.Y, L.P.Z), FVector(L.R.X, L.R.Y, L.R.Z) / 50.f); // la boule du kit fait 1 m
}

void ArcPate::Show(UInstancedStaticMeshComponent* Group, const TArray<FTransform>& At)
{
	if (!Group) return;
	if (Group->GetInstanceCount() != At.Num())
	{
		Group->ClearInstances();
		if (At.Num() > 0) Group->AddInstances(At, false);
		return;
	}
	if (At.Num() > 0) Group->BatchUpdateInstancesTransforms(0, At, false, true, true);
}

// ------------------------------------------------------------------------------------------------
// Les boules au sol
// ------------------------------------------------------------------------------------------------

AArcPate::AArcPate()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Racine"));
}

AArcPate* AArcPate::Of(const UWorld* W)
{
	if (W) for (TActorIterator<AArcPate> It(W); It; ++It) if (!It->IsActorBeingDestroyed()) return *It;
	return nullptr;
}

int32 AArcPate::Loose(const UWorld* W)
{
	const AArcPate* P = Of(W);
	return P ? P->Balls.Num() : 0;
}

bool AArcPate::NearestBall(const UWorld* W, const FVector& At, float Range, FVector& Out)
{
	const AArcPate* P = Of(W);
	bool bFound = false;
	if (P) for (const ArcPate::FBall& B : P->Balls)
	{
		const FVector Here = PateToWorld(B.P);
		const float D = float(FVector::Dist2D(Here, At));
		if (!B.bStill || B.Flight >= 0.f || D >= Range || FMath::Abs(Here.Z - At.Z) > 260.f) continue;
		Range = D;
		Out = Here;
		bFound = true;
	}
	return bFound;
}

void AArcPate::Fetch(const UWorld* W, const FVector& At)
{
	AArcPate* P = Of(W);
	UArcSac* Sac = nullptr;
	if (P) for (TActorIterator<AArcHero> It(W); It && !Sac; ++It) if (!It->IsDead()) Sac = UArcSac::Of(*It);
	if (!Sac) return;
	int32 Coming = 0;
	for (const ArcPate::FBall& B : P->Balls) Coming += B.Flight >= 0.f;
	if (Sac->Room() <= Coming) return;
	for (ArcPate::FBall& B : P->Balls)
	{
		if (!B.bStill || B.Flight >= 0.f || FVector::Dist2D(PateToWorld(B.P), At) > 40.f) continue;
		B.Flight = 0.f;
		B.From = B.P;
		return;
	}
}

void AArcPate::Clear(const UWorld* W)
{
	if (AArcPate* P = Of(W)) P->Destroy();
}

void AArcPate::Drop(UWorld* W, const FVector& At, int32 Color, int32 Num, const FVector& Dir)
{
	if (!PateAlone(W) || Color < 0 || Color >= ArcPate::Colors || Num <= 0) return;
	AArcPate* P = Of(W);
	if (!P) P = W->SpawnActor<AArcPate>();
	if (!P) return;
	const FVector D = Dir.GetSafeNormal2D();
	for (int32 i = 0; i < Num && P->Balls.Num() < ArcPate::MostLoose; ++i)
	{
		P->Balls.Add(ArcPate::Throw(PateToCore(At), Color, P->Balls.Num(), FMath::Max(3, Num), float(D.X), float(D.Y)));
	}
}

void AArcPate::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (Balls.Num() == 0) return;
	const float Dt = FMath::Min(DeltaSeconds, 0.05f);
	AArcHero* H = nullptr;
	for (TActorIterator<AArcHero> It(GetWorld()); It && !H; ++It) if (!It->IsDead() && UArcSac::Of(*It)) H = *It;
	UArcSac* Sac = UArcSac::Of(H);
	const FVector Me = H ? H->GetActorLocation() : FVector::ZeroVector;
	int32 Coming = 0;
	for (const ArcPate::FBall& B : Balls) Coming += B.Flight >= 0.f;
	bool bMoved = false, bWaits = false;
	for (int32 i = Balls.Num() - 1; i >= 0; --i)
	{
		ArcPate::FBall& B = Balls[i];
		if (B.Flight >= 0.f)
		{
			bMoved = true;
			if (!H || !Sac)
			{
				B.Flight = -1.f; // il est tombé entre-temps : elle retombe
				B.V = {};
				B.bStill = false;
				--Coming;
			}
			else if (ArcPate::Home(B, Dt, PateToCore(Me + FVector(0, 0, 20.f))))
			{
				--Coming;
				if (Sac->Add(B.Color, 1) == 1) Balls.RemoveAt(i);
				else { B.Flight = -1.f; B.V = {}; B.bStill = false; }
			}
			continue;
		}
		if (!B.bStill)
		{
			bMoved = true;
			const ArcPate::FVec Was = B.P;
			ArcPate::Fall(B, Dt, AArcArena::FloorHeight(PateToWorld(B.P)));
			if (!AArcArena::IsInside(PateToWorld(B.P)))
			{
				// jamais dans un trou ni hors de la carte
				B.P.X = Was.X;
				B.P.Y = Was.Y;
				B.V.X *= -0.5f;
				B.V.Y *= -0.5f;
			}
		}
		else B.Age += Dt;
		if (!Sac || B.Age < ArcPate::Pause) continue;
		const float Far = float(FVector::Dist2D(Me, PateToWorld(B.P)));
		if (Far > ArcPate::Pull || FMath::Abs(Me.Z - B.P.Z) > 260.f) continue;
		if (Sac->Room() > Coming)
		{
			B.Flight = 0.f;
			B.From = B.P;
			++Coming;
			bMoved = true;
		}
		else bWaits = true;
	}
	if (bWaits && Sac && Sac->Room() == 0 && !bFull)
	{
		bFull = true;
		if (AArcGameState* G = GetWorld()->GetGameState<AArcGameState>()) G->MulticastFeed(TEXT("Sac plein : la pâte t'attend par terre"), PateWord);
	}
	if (Sac && Sac->Room() > 0) bFull = false;
	if (bMoved) Draw();
}

void AArcPate::Draw()
{
	if (Groups.Num() == 0) for (int32 c = 0; c < ArcPate::Colors; ++c) Groups.Add(ArcPate::Group(this, RootComponent, c, false));
	TArray<FTransform> At[ArcPate::Colors];
	for (const ArcPate::FBall& B : Balls)
	{
		const float R = ArcPate::BallR * (B.Flight >= 0.f ? 1.f - 0.45f * B.Flight : 1.f);
		At[B.Color].Add(ArcPate::Place({ B.P, { R, R, B.bStill ? R * 0.86f : R }, B.Color }));
	}
	for (int32 c = 0; c < ArcPate::Colors; ++c) ArcPate::Show(Groups[c], At[c]);
}

// ------------------------------------------------------------------------------------------------
// Le tas qui devient un pont
// ------------------------------------------------------------------------------------------------

AArcOuvrage::AArcOuvrage()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Racine"));
	Deck = CreateDefaultSubobject<UBoxComponent>(TEXT("Tablier"));
	Deck->SetupAttachment(RootComponent);
	Deck->SetCollisionProfileName(TEXT("BlockAll"));
	Deck->SetCollisionObjectType(ECC_WorldStatic); // comme le sol : on marche, on vise et on tire dessus
	Deck->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Deck->SetGenerateOverlapEvents(false);
	Deck->SetCanEverAffectNavigation(false);
}

AArcOuvrage* AArcOuvrage::Spawn(UWorld* W, const ArcPate::FWork& InPlan, bool bBuilt)
{
	if (!PateAlone(W)) return nullptr;
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AArcOuvrage* O = W->SpawnActor<AArcOuvrage>(StaticClass(), FTransform::Identity, P);
	if (!O) return nullptr;
	O->Plan = InPlan;
	O->Plan.Num = FMath::Clamp(InPlan.Num, 1, ArcPate::MostBalls);
	const FVector A = PateToWorld(InPlan.A), B = PateToWorld(InPlan.B);
	constexpr float Thick = 40.f;
	const FRotator Tilt = (B - A).Rotation();
	O->Deck->SetBoxExtent(FVector(FVector::Dist(A, B) * 0.5f + 8.f, InPlan.Half, Thick * 0.5f)); // un peu sur chaque bord : pas de fente
	O->Deck->SetWorldLocationAndRotation((A + B) * 0.5f - Tilt.RotateVector(FVector::UpVector) * Thick * 0.5f, Tilt);
	if (bBuilt)
	{
		O->Build.Finish(O->Plan.Num);
		O->Deck->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	}
	O->Draw();
	return O;
}

AArcOuvrage* AArcOuvrage::Near(const AArcHero& H)
{
	const UWorld* W = H.GetWorld();
	const AArcGameState* G = W ? W->GetGameState<AArcGameState>() : nullptr;
	if (!PateAlone(W) || !G || H.IsDead() || H.IsChoosing() || (G->Phase != EArcPhase::Intermission && G->Phase != EArcPhase::Descent)) return nullptr;
	AArcOuvrage* Best = nullptr;
	float Closest = ArcPate::Reach;
	for (TActorIterator<AArcOuvrage> It(W); It; ++It)
	{
		if (It->Build.bDone) continue;
		// du tas ou d'un bout du pont : arriver de l'autre côté ne bloque pas
		for (const ArcPate::FVec& P : { It->Plan.Pile, It->Plan.A, It->Plan.B })
		{
			const float D = float(FVector::Dist2D(H.GetActorLocation(), PateToWorld(P)));
			if (D < Closest && FMath::Abs(H.GetFeetZ() - P.Z) < 200.f) { Closest = D; Best = *It; }
		}
	}
	return Best;
}

bool AArcOuvrage::Press(const AArcHero& H)
{
	AArcOuvrage* O = Near(H);
	if (!O) return false;
	O->Build.bHeld = true;
	return true;
}

void AArcOuvrage::Release(const UWorld* W)
{
	if (W) for (TActorIterator<AArcOuvrage> It(W); It; ++It) It->Build.bHeld = false;
}

void AArcOuvrage::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (Build.bDone) return;
	Age += DeltaSeconds;
	if (Build.bHeld)
	{
		bool bHere = false;
		for (TActorIterator<AArcHero> It(GetWorld()); It; ++It) bHere |= Near(**It) == this;
		Build.bHeld = bHere; // parti, tombé, ou un combat commence : le tas se refait
	}
	const int32 Was = Build.Sent;
	const bool bDone = Build.Step(FMath::Min(DeltaSeconds, 0.05f), Plan.Num);
	if (Build.Sent > Was) ArcSound::Cue(this, TEXT("casse_pot"), GetTop(), 0.35f, 1.35f + 0.1f * Build.Sent);
	if (bDone)
	{
		Deck->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		if (AArcGameState* G = GetWorld()->GetGameState<AArcGameState>()) G->MulticastFeed(TEXT("Le pont est prêt"), PateWord);
	}
	Draw();
}

void AArcOuvrage::Draw()
{
	if (Groups.Num() == 0) for (int32 c = 0; c < ArcPate::Colors; ++c) Groups.Add(ArcPate::Group(this, RootComponent, c, true));
	TArray<FTransform> At[ArcPate::Colors];
	// le tas frissonne une seconde sur trois
	const float Beat = FMath::Fmod(Age, 3.f), Shy = Build.Sent == 0 && Beat < 1.f ? FMath::Sin(PI * Beat) : 0.f;
	for (int32 i = 0; i < Plan.Num; ++i) for (int32 j = 0; j < ArcPate::Bits; ++j)
	{
		const ArcPate::FLump L = ArcPate::Bit(Plan, i, j, Build.K[i], Shy);
		At[L.Color].Add(ArcPate::Place(L));
	}
	for (int32 c = 0; c < ArcPate::Colors; ++c) ArcPate::Show(Groups[c], At[c]);

	if (Build.bDone)
	{
		if (Dots) Dots->ClearInstances();
		return;
	}
	if (!Dots) Dots = ArcPate::Group(this, RootComponent, ArcPate::Grise, false);
	TArray<FTransform> Way;
	const FVector A = PateToWorld(Plan.A), B = PateToWorld(Plan.B), Side = FVector::CrossProduct(FVector::UpVector, (B - A).GetSafeNormal()) * Plan.Half;
	const int32 Num = FMath::Max(2, FMath::RoundToInt32(FVector::Dist(A, B) / 70.f));
	for (int32 s = -1; s <= 1; s += 2) for (int32 k = 0; k <= Num; ++k)
	{
		const float R = 7.f + 2.5f * FMath::Sin(Age * 4.f - k * 0.7f);
		const FVector P = FMath::Lerp(A, B, float(k) / Num) + Side * float(s);
		Way.Add(ArcPate::Place({ PateToCore(P), { R, R, R * 0.5f }, 0 }));
	}
	ArcPate::Show(Dots, Way);
}
