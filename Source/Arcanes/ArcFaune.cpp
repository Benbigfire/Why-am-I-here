#include "ArcFaune.h"
#include "ArcArena.h"
#include "ArcDeck.h"
#include "ArcModel.h"
#include "ArcTypes.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
	constexpr int32 NumVultures = 3, NumBeetles = 7, NumLizards = 4;
	constexpr float VultureSize = 1.15f, BeetleSize = 1.25f, LizardSize = 1.2f; // un peu plus gros que nature : la caméra est loin
	constexpr float VultureLegs = 32.f; // du milieu du corps aux pattes, redressé
}

UArcFaune::UArcFaune()
{
	PrimaryComponentTick.bCanEverTick = true;
}

UArcFaune* UArcFaune::Build(AActor* Arena)
{
	if (!Arena || Arena->GetNetMode() != NM_Standalone || !UArcModel::Clay()) return nullptr;
	UArcFaune* F = NewObject<UArcFaune>(Arena);
	F->RegisterComponent();
	F->AddVultures();
	F->AddCritters();
	return F;
}

void UArcFaune::AddVultures()
{
	for (int32 i = 0; i < NumVultures; ++i)
	{
		USceneComponent* H = NewObject<USceneComponent>(GetOwner());
		H->SetMobility(EComponentMobility::Movable);
		H->SetupAttachment(GetOwner()->GetRootComponent());
		H->RegisterComponent();
		UArcModel* M = UArcModel::Build(GetOwner(), H, TEXT("faune_vautour"), VultureSize);
		if (!M) // pas encore importé
		{
			H->DestroyComponent();
			return;
		}
		Arc::SetColor(M->BodyMID, FLinearColor::White, 0.f);
		H->SetVisibility(false, true);
		Hooks.Add(H);
		Birds.Add(M);
		ArcPassant::FVulture V;
		V.Rng = ArcPassant::FRng(uint32(FMath::Rand()) + i * 131u);
		Vultures.Add(V);
	}
}

void UArcFaune::AddCritters()
{
	const auto Herd = [this](const TCHAR* Model, int32 Num) -> UInstancedStaticMeshComponent*
	{
		UStaticMesh* Mesh = UArcModel::Mesh(Model, TEXT("corps"));
		if (!Mesh) return nullptr;
		UInstancedStaticMeshComponent* I = NewObject<UInstancedStaticMeshComponent>(GetOwner());
		I->SetStaticMesh(Mesh);
		I->SetMobility(EComponentMobility::Movable);
		I->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		I->SetGenerateOverlapEvents(false);
		I->SetCanEverAffectNavigation(false);
		I->SetCastShadow(false);
		I->SetReceivesDecals(false);
		UArcDeck::Simplify(I);
		I->SetupAttachment(GetOwner()->GetRootComponent());
		UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(UArcModel::Clay(), I);
		Arc::SetColor(MID, FLinearColor::White, 0.f);
		I->SetMaterial(0, MID);
		I->RegisterComponent();
		for (int32 k = 0; k < Num; ++k) I->AddInstance(FTransform(FRotator::ZeroRotator, FVector::ZeroVector, FVector(0.001f)), true);
		return I;
	};
	Beetles = Herd(TEXT("faune_scarabee"), NumBeetles);
	Lizards = Herd(TEXT("faune_lezard"), NumLizards);
	Critters.SetNum(NumBeetles + NumLizards);
	for (int32 i = 0; i < Critters.Num(); ++i)
	{
		Critters[i].Rng = ArcPassant::FRng(uint32(FMath::Rand()) + i * 37u);
		Critters[i].bLizard = i >= NumBeetles;
	}
}

bool UArcFaune::FindPerch(const FVector& Hero, float D0, float D1, ArcMap::FPt& Out)
{
	int32 Seen = 0;
	const ArcMap::FMap& M = AArcArena::Plan();
	ArcPassant::Perches(M, float(Hero.X), float(Hero.Y), D0, D1, [&](const ArcMap::FPt& P)
	{
		for (const ArcPassant::FVulture& V : Vultures) if ((V.bPerched || V.bLanding) && FMath::Square(V.Perch.X - P.X) + FMath::Square(V.Perch.Y - P.Y) < 250.f * 250.f) return;
		if (Rng.F() * float(++Seen) < 1.f) Out = P; // un tirage égal entre tous, sans les ranger
	});
	return Seen > 0;
}

void UArcFaune::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	const APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	if (!AArcArena::IsOuest() || !Pawn) return;
	const FVector Hero = AArcArena::Surface(Pawn->GetActorLocation());
	const bool bFresh = FVector::Dist2D(Hero, Last) > 1500.0;
	const float Dt = FMath::Min(DeltaTime, 0.1f);
	Last = Hero;
	Time += Dt;
	MoveVultures(Dt, Hero, bFresh);
	MoveCritters(Dt, Hero, bFresh);
}

void UArcFaune::MoveVultures(float Dt, const FVector& Hero, bool bFresh)
{
	const ArcMap::FMap& M = AArcArena::Plan();
	for (int32 i = 0; i < Vultures.Num(); ++i)
	{
		ArcPassant::FVulture& V = Vultures[i];
		ArcMap::FPt P;
		if (bFresh)
		{
			V.bPerched = V.bLanding = false;
			if (FindPerch(Hero, 700.f, 2400.f, P)) V.Settle(P);
			else // rien où se poser : il tourne déjà
			{
				V.X = float(Hero.X) + 1600.f; V.Y = float(Hero.Y) + 500.f * float(i - 1);
				V.Z = M.FloorAt(V.X, V.Y) + ArcPassant::SkyOver;
				V.T = V.Fold = 0.f;
			}
			Hooks[i]->SetVisibility(true, true);
		}
		else if (V.bPerched && FVector::Dist2D(Hero, FVector(V.X, V.Y, 0.0)) > 5000.0) V.Leave(V.X - 1.f, V.Y); // il rejoint le héros
		if (V.WantsPerch())
		{
			if (FindPerch(Hero, 900.f, 2600.f, P)) V.Land(P);
			else V.T = 0.f;
		}
		V.Step(M, Dt, float(Hero.X), float(Hero.Y), i);

		// posé, il se redresse et ses pattes touchent le perchoir
		const float Up = 52.f * V.Fold, Rad = FMath::DegreesToRadians(Up);
		const float Climb = V.bPerched ? 0.f : FMath::Clamp(V.VZ * 0.05f, -16.f, 18.f);
		Hooks[i]->SetWorldLocationAndRotation(FVector(V.X, V.Y, V.Z + VultureSize * VultureLegs * V.Fold), FRotator(Up + Climb * (1.f - V.Fold), V.Yaw, V.Lean * (1.f - V.Fold)));
		UArcModel* B = Birds[i];
		const UStaticMeshComponent* Trunk = B->Piece(TEXT("corps"));
		if (Trunk && !Trunk->WasRecentlyRendered(0.4f)) continue;
		const float Beat = FMath::Sin(V.Flap), Late = FMath::Sin(V.Flap - 0.9f), Open = 1.f - V.Fold;
		const float Wing = Open * (9.f + 38.f * V.Beat * Beat), Tip = Open * (7.f + 34.f * V.Beat * Late), Back = 80.f * V.Fold;
		const FVector Small(1.f - 0.34f * V.Fold);
		B->Pose(TEXT("aile_g"), FRotator(0.f, -Back, Wing), FVector::ZeroVector, Small);
		B->Pose(TEXT("aile_d"), FRotator(0.f, Back, -Wing), FVector::ZeroVector, Small);
		B->Pose(TEXT("aile_g_bout"), FRotator(0.f, 0.f, Tip));
		B->Pose(TEXT("aile_d_bout"), FRotator(0.f, 0.f, -Tip));
		// perché, la tête reste droite et surveille, par petits coups
		const float Look = 38.f * FMath::Sin(FMath::FloorToFloat(Time * 0.8f + i * 0.37f) * 2.4f + i);
		B->Pose(TEXT("tete"), (FRotator(-Up + 4.f * FMath::Sin(Time * 1.4f + i), 0.f, 0.f).Quaternion() * FRotator(0.f, Look * V.Fold, 0.f).Quaternion()).Rotator());
	}
}

void UArcFaune::MoveCritters(float Dt, const FVector& Hero, bool bFresh)
{
	const ArcMap::FMap& M = AArcArena::Plan();
	for (int32 i = 0; i < Critters.Num(); ++i)
	{
		ArcPassant::FCritter& C = Critters[i];
		UInstancedStaticMeshComponent* Herd = C.bLizard ? Lizards.Get() : Beetles.Get();
		if (!Herd) continue;
		const int32 k = C.bLizard ? i - NumBeetles : i;
		if (C.bGone || bFresh)
		{
			// il sort du sable quelque part autour
			const float A = Rng.R(-PI, PI), D = Rng.R(420.f, 1700.f), X = float(Hero.X) + D * FMath::Cos(A), Y = float(Hero.Y) + D * FMath::Sin(A);
			if (M.Free(X, Y, 40.f)) C.Place(X, Y);
		}
		C.Step(M, Dt, float(Hero.X), float(Hero.Y));
		const float Big = FMath::Max(0.001f, C.bGone ? 0.f : C.Size * (C.bLizard ? LizardSize : BeetleSize));
		// il se dandine en marchant : son corps entier ondule, c'est une seule pièce
		const float Moves = FMath::Min(1.f, C.Speed / (C.bLizard ? 200.f : 40.f)), Wag = FMath::Sin(Time * (C.bLizard ? 26.f : 17.f) + i * 1.3f) * Moves;
		const FRotator Rot(0.f, C.Yaw - 90.f + (C.bLizard ? 13.f : 6.f) * Wag, 0.f); // les modèles regardent vers +Y
		Herd->UpdateInstanceTransform(k, FTransform(Rot, FVector(C.X, C.Y, M.FloorAt(C.X, C.Y) - 14.f * (1.f - C.Size) + 1.5f * FMath::Abs(Wag)), FVector(Big)), true, false, true);
	}
	if (Beetles) Beetles->MarkRenderStateDirty();
	if (Lizards) Lizards->MarkRenderStateDirty();
}
