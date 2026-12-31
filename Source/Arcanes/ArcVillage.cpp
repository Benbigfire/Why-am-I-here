#include "ArcVillage.h"
#include "ArcRoster.h"
#include "ArcAbilities.h"
#include "ArcArena.h"
#include "ArcCharacterBase.h"
#include "ArcCine.h"
#include "ArcDeck.h"
#include "ArcFx.h"
#include "ArcGameState.h"
#include "ArcModel.h"
#include "ArcSound.h"
#include "ArcTrainCore.h"
#include "ArcTypes.h"
#include "ArcVillageCore.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
	constexpr float TrainFrom = -15000.f;   // il arrive par la gauche, le nez vers la droite
	constexpr float TrainTime = 8.f;
	constexpr float PipeCar = ArcTrain::Coach * 0.5f + ArcTrain::LocoY - ArcTrain::HalfLong; // la locomotive, depuis le milieu de la voiture à quai
	constexpr int32 VillagePuffs = 7;
	constexpr float TumbleEnd = 1700.f;     // au-delà des façades
	constexpr float BirdScare = 1500.f;
}

UArcVillage::UArcVillage()
{
	PrimaryComponentTick.bCanEverTick = true;
}

UArcVillage* UArcVillage::Build(AActor* Arena, int32 Seed)
{
	if (!Arena || Arena->GetNetMode() == NM_DedicatedServer) return nullptr;
	UArcVillage* V = NewObject<UArcVillage>(Arena);
	V->SetupAttachment(Arena->GetRootComponent());
	V->RegisterComponent();
	V->BuildTrain();
	V->BuildDoor();
	V->BuildWind(Seed);
	V->BuildGate();
	return V;
}

USceneComponent* UArcVillage::Hook(USceneComponent* Under, const FVector& At, float Yaw)
{
	USceneComponent* H = NewObject<USceneComponent>(GetOwner());
	H->SetMobility(EComponentMobility::Movable);
	H->SetupAttachment(Under);
	H->SetRelativeLocationAndRotation(At, FRotator(0.f, Yaw, 0.f));
	H->RegisterComponent();
	return H;
}

// ------------------------------------------------------------------------------------------------
// Le train entre en gare
// ------------------------------------------------------------------------------------------------

void UArcVillage::BuildTrain()
{
	using namespace ArcVillage;
	Train = Hook(this, FVector(RailX, BoardY + TrainFrom, RailZ), 0.f);
	// la voiture où l'on monte est au milieu du quai (Y = 0 ici), deux autres derrière ; devant, le tender et la locomotive du vrai train
	constexpr float Express = 1180.f, Side = -305.f; // leur flanc est à l'aplomb de celui de la locomotive
	for (int32 k = 0; k < 3; ++k)
	{
		if (UArcModel* M = UArcModel::Build(GetOwner(), Hook(Train, FVector(Side, -Express * k, 0.f), 180.f), TEXT("western_voiture_express"))) Arc::SetColor(M->BodyMID, FLinearColor::White, 0.f);
	}
	struct FCar { const TCHAR* Model; float Y; };
	const FCar Cars[] = { { TEXT("train_tender"), ArcTrain::Coach * 0.5f + ArcTrain::TenderY - ArcTrain::HalfLong }, { TEXT("train_locomotive"), PipeCar } };
	for (const FCar& C : Cars)
	{
		if (UArcModel* M = UArcModel::Build(GetOwner(), Hook(Train, FVector(0.f, C.Y, 0.f), 90.f), C.Model, ArcTrain::Size)) Arc::SetColor(M->BodyMID, FLinearColor::White, 0.f);
	}
	UStaticMesh* Puff = UArcModel::Mesh(TEXT("train_volute"), TEXT("corps"));
	for (int32 i = 0; Puff && i < VillagePuffs; ++i)
	{
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(GetOwner());
		C->SetStaticMesh(Puff);
		C->SetMobility(EComponentMobility::Movable);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCastShadow(false);
		UArcDeck::Simplify(C);
		C->SetupAttachment(Train);
		UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(UArcModel::Clay(), C);
		Arc::SetColor(MID, FLinearColor(1.5f, 1.35f, 1.3f), 0.f);
		C->SetMaterial(0, MID);
		C->RegisterComponent();
		Smoke.Add(C);
	}
	const AArcGameState* G = GetWorld()->GetGameState<AArcGameState>();
	if (G && G->VillageStep >= StepTrain) { TrainAge = TrainTime; bBraked = true; } // rejoint en cours de route
	Train->SetVisibility(TrainAge >= 0.f, true);
}

void UArcVillage::MoveTrain(float Dt)
{
	const AArcGameState* G = GetWorld()->GetGameState<AArcGameState>();
	if (!G || !Train) return;
	const bool bHere = G->VillageStep >= ArcVillage::StepTrain;
	if (!bHere) return;
	if (TrainAge < 0.f)
	{
		TrainAge = 0.f;
		Train->SetVisibility(true, true);
	}
	TrainAge += Dt;
	const float T = FMath::Clamp(TrainAge / TrainTime, 0.f, 1.f), Left = FMath::Cube(1.f - T);
	Train->SetRelativeLocation(FVector(ArcVillage::RailX, ArcVillage::BoardY + TrainFrom * Left, ArcVillage::RailZ));
	if (!bBraked && T > 0.45f)
	{
		bBraked = true;
		ArcSound::Cue(this, TEXT("train_frein"), FVector(ArcVillage::RailX, 0.f, 100.f));
	}
	// à quai, la cheminée souffle lentement ; en marche, la fumée traîne derrière
	const float Pace = Left > 0.f ? FMath::Min(1.f, 3.f * FMath::Square(1.f - T)) : 0.f;
	const float Life = FMath::Lerp(3.4f, 1.5f, Pace);
	for (int32 i = 0; i < Smoke.Num(); ++i)
	{
		const float K = FMath::Frac(Time / 3.f + float(i) / VillagePuffs);
		Smoke[i]->SetRelativeLocation(FVector(300.f * K * K + 60.f * FMath::Sin(i * 2.4f) * K, PipeCar + 1.98f * ArcTrain::LocoSize * ArcTrain::Metre - 1900.f * Pace * K, 5.f * ArcTrain::LocoSize * ArcTrain::Metre + 240.f * Life * K));
		Smoke[i]->SetRelativeRotation(FRotator(0.f, i * 77.f + 90.f * K, 0.f));
		Smoke[i]->SetRelativeScale3D(FVector(FMath::Max(0.02f, 1.7f * FMath::Sin(PI * FMath::Pow(K, 0.6f)))));
	}
}

// ------------------------------------------------------------------------------------------------
// La porte du saloon : elle bat quand on passe devant, et encore un peu après
// ------------------------------------------------------------------------------------------------

void UArcVillage::BuildDoor()
{
	const ArcMap::FPt P = AArcArena::Plan().Gates[ArcVillage::Saloon - 1].P;
	const float S = P.Y > 0.f ? 1.f : -1.f;
	for (int32 k = -1; k <= 1; k += 2)
	{
		// le battant du modèle part de sa charnière vers +X : chacun revient vers le milieu de la porte
		USceneComponent* H = Hook(this, FVector(P.X + k * 84.f, P.Y - S * 4.f, 0.f), k > 0 ? 180.f : 0.f);
		if (UArcModel* M = UArcModel::Build(GetOwner(), H, TEXT("western_battant")))
		{
			Arc::SetColor(M->BodyMID, FLinearColor::White, 0.f);
			M->SetRelativeRotation(FRotator::ZeroRotator); // sans le quart de tour des personnages : il est déjà dans le sens du mur
		}
		Leaves.Add(H);
	}
}

void UArcVillage::MoveDoor(float Dt)
{
	if (Leaves.Num() < 2) return;
	const FVector At = AArcArena::GateSpot(ArcVillage::Saloon - 1);
	float Push = 0.f;
	for (const AArcCharacterBase* It : UArcRoster::Characters(GetWorld()))
	{
		if (It->IsDead() || FVector::Dist2D(It->GetActorLocation(), At) > 260.f) continue;
		Push = FMath::Max(Push, FMath::Min(1.f, float(It->GetVelocity().Size2D()) / 500.f));
	}
	const float Step = FMath::Min(Dt, 0.033f);
	SwingV += (-46.f * Swing - 2.2f * SwingV + Push * 900.f * (0.6f + 0.4f * FMath::Sin(Time * 7.f))) * Step;
	Swing = FMath::Clamp(Swing + SwingV * Step, -70.f, 70.f);
	const float Side = At.Y > 0.f ? 1.f : -1.f;
	Leaves[0]->SetRelativeRotation(FRotator(0.f, Side * Swing, 0.f));
	Leaves[1]->SetRelativeRotation(FRotator(0.f, 180.f - Side * Swing * 0.85f, 0.f));
}

// ------------------------------------------------------------------------------------------------
// Le vent : des buissons qui roulent en travers de la rue, et un vautour qui n'aime pas la compagnie
// ------------------------------------------------------------------------------------------------

void UArcVillage::BuildWind(int32 Seed)
{
	FRandomStream R(Seed * 31 + 5);
	for (int32 i = 0; i < 3; ++i)
	{
		USceneComponent* H = Hook(this, FVector(0.f, TumbleEnd, 0.f), 0.f);
		if (UArcModel* M = UArcModel::Build(GetOwner(), H, TEXT("desert_virevoltant"), 1.1f)) Arc::SetColor(M->BodyMID, FLinearColor::White, 0.f);
		H->SetVisibility(false, true);
		TumbleHooks.Add(H);
		FTumble& T = Tumbles.AddDefaulted_GetRef();
		T.Wait = R.FRandRange(2.f, 5.f) + 6.f * i;
	}
	// perché sur une lanterne du quai, au bout de la rue
	BirdAt = FVector(ArcVillage::Platform - 60.f, ArcVillage::BoardY + (R.FRand() < 0.5f ? -420.f : 420.f), 276.f);
	Bird = Hook(this, BirdAt, 180.f);
	if (UArcModel* M = UArcModel::Build(GetOwner(), Bird, TEXT("desert_vautour"), 1.f)) Arc::SetColor(M->BodyMID, FLinearColor::White, 0.f);
}

void UArcVillage::MoveWind(float Dt)
{
	for (int32 i = 0; i < Tumbles.Num(); ++i)
	{
		FTumble& T = Tumbles[i];
		USceneComponent* H = TumbleHooks[i];
		if (T.Wait > 0.f)
		{
			T.Wait -= Dt;
			if (T.Wait > 0.f) continue;
			// il traverse sur la place, seul endroit sans façades ni trottoirs
			T.X = FMath::FRandRange(ArcVillage::Square + 200.f, ArcVillage::Platform - 350.f);
			T.Y = ArcVillage::SquareR - 100.f;
			T.Speed = FMath::FRandRange(260.f, 460.f);
			H->SetVisibility(true, true);
		}
		T.Y -= T.Speed * (0.75f + 0.25f * FMath::Sin(Time * 1.3f + i * 2.f)) * Dt;
		T.Spin += T.Speed * Dt * 1.1f;
		const float Edge = FMath::Clamp(FMath::Min(ArcVillage::SquareR - 100.f - T.Y, T.Y - ArcVillage::SquareL - 100.f) / 250.f, 0.02f, 1.f); // ni apparition ni disparition d'un coup
		H->SetRelativeLocation(FVector(T.X + 60.f * FMath::Sin(T.Y * 0.004f), T.Y, 34.f * FMath::Abs(FMath::Sin(Time * 3.1f + i))));
		H->SetRelativeScale3D(FVector(Edge));
		for (USceneComponent* C : H->GetAttachChildren()) if (UArcModel* M = Cast<UArcModel>(C)) M->Pose(TEXT("boule"), FRotator(-T.Spin, 0.f, 0.f));
		if (T.Y > ArcVillage::SquareL + 110.f) continue;
		H->SetVisibility(false, true);
		T.Wait = FMath::FRandRange(5.f, 14.f);
	}

	if (!Bird) return;
	if (BirdFly < 0.f)
	{
		for (const AArcCharacterBase* It : UArcRoster::Characters(GetWorld())) if (!It->IsDead() && FVector::Dist2D(It->GetActorLocation(), BirdAt) < BirdScare) { BirdFly = 0.f; break; }
		return;
	}
	BirdFly += Dt;
	if (BirdFly > 7.f) { Bird->SetVisibility(false, true); return; }
	const float K = BirdFly;
	Bird->SetRelativeLocation(BirdAt + FVector(420.f * K + 90.f * K * K, 500.f * FMath::Sin(K * 0.9f), 260.f * K + 60.f * FMath::Sin(K * 9.f)));
	Bird->SetRelativeRotation(FRotator(12.f, FMath::RadiansToDegrees(FMath::Atan2(450.f * FMath::Cos(K * 0.9f), 420.f + 180.f * K)), 18.f * FMath::Sin(K * 9.f)));
}

// ------------------------------------------------------------------------------------------------
// Le portail de l'entrée
// ------------------------------------------------------------------------------------------------

void UArcVillage::BuildGate()
{
	Entry = Hook(this, FVector(ArcVillage::GateX, 0.f, 0.f), 180.f);
	if (UArcModel* M = UArcModel::Build(GetOwner(), Entry, TEXT("western_entree"))) Arc::SetColor(M->BodyMID, FLinearColor::White, 0.f);
}

void UArcVillage::MoveGate(float Dt)
{
	if (!Entry) return;
	bool bHides = false;
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (PC && PC->PlayerCameraManager && !AArcCine::IsPlaying(GetWorld()))
	{
		const FVector Eye = PC->PlayerCameraManager->GetCameraLocation();
		for (TActorIterator<AArcCharacterBase> It(GetWorld()); It && !bHides; ++It)
		{
			if (It->IsDead()) continue;
			const FVector At = It->GetActorLocation();
			const double K = (ArcVillage::GateX - Eye.X) / FMath::Max(1.0, At.X - Eye.X);
			if (K <= 0.0 || K >= 1.0) continue; // le portail n'est pas entre lui et la caméra
			const double Y = FMath::Lerp(Eye.Y, At.Y, K), Z = FMath::Lerp(Eye.Z, At.Z, K);
			bHides = FMath::Abs(Y) < 480.0 && Z > ArcVillage::GateLow - 90.0 && Z < ArcVillage::GateHigh + 60.0;
		}
	}
	const float Want = bHides ? 1.f : 0.f;
	if (Flat == Want) return;
	Flat = FMath::FInterpConstantTo(Flat, Want, Dt, 4.f);
	Entry->SetRelativeScale3D(FVector(1.f, 1.f, FMath::Lerp(1.f, 0.02f, FMath::SmoothStep(0.f, 1.f, Flat))));
}

void UArcVillage::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	Time += DeltaTime;
	MoveTrain(DeltaTime);
	if (AArcArena::LockedRoom() > 0) return; // dans un bâtiment, on ne voit pas la rue
	MoveDoor(DeltaTime);
	MoveWind(DeltaTime);
	MoveGate(DeltaTime);
}

// ------------------------------------------------------------------------------------------------
// À mains nues
// ------------------------------------------------------------------------------------------------

void UArcVillage::BareHands(FArcKit& Kit)
{
	const float Force = Kit.Abilities.IsValidIndex(0) ? Kit.Abilities[0].Boost : 1.f; // un héros qui a progressé frappe aussi plus fort du poing
	const FLinearColor Dust(0.95f, 0.8f, 0.55f);

	FArcAbility Fist;
	Fist.Id = TEXT("poings"); Fist.Name = TEXT("Coups de poing"); Fist.Desc = TEXT("Gauche, droite, puis un uppercut.");
	Fist.Form = EArcForm::Melee;
	Fist.Cooldown = 0.42f; Fist.Windup = 0.13f; Fist.Damage = 23.f; Fist.Range = 210.f; Fist.AngleDeg = 110.f; Fist.Push = 160.f;
	Fist.Color = Dust;

	FArcAbility Shoulder;
	Shoulder.Id = TEXT("epaule"); Shoulder.Name = TEXT("Coup d'épaule"); Shoulder.Desc = TEXT("Fonce tête baissée et envoie valser ce qu'il percute.");
	Shoulder.Form = EArcForm::Dash;
	Shoulder.Cooldown = 4.5f; Shoulder.Windup = 0.2f; Shoulder.Damage = 30.f; Shoulder.Range = 700.f; Shoulder.Radius = 180.f; Shoulder.Stun = 1.f; Shoulder.Push = 900.f; Shoulder.bHeavy = true;
	Shoulder.Color = Dust;

	FArcAbility Spin;
	Spin.Id = TEXT("moulinet"); Spin.Name = TEXT("Moulinet"); Spin.Desc = TEXT("Tourne les bras tendus et repousse tout le monde.");
	Spin.Form = EArcForm::Nova;
	Spin.Cooldown = 7.f; Spin.Windup = 0.26f; Spin.Damage = 32.f; Spin.Radius = 330.f; Spin.Push = 1000.f; Spin.Stun = 0.5f; Spin.bHeavy = true;
	Spin.Color = Dust;

	Kit.Abilities.Reset();
	Kit.Abilities.SetNum(ArcData::NumSlots);
	Kit.Abilities[0] = Fist;
	Kit.Abilities[1] = Shoulder;
	Kit.Abilities[2] = Spin;
	for (int32 i = 0; i < 3; ++i) Kit.Abilities[i].SetBoost(Force);
}

// ------------------------------------------------------------------------------------------------
// Textes
// ------------------------------------------------------------------------------------------------

FVector UArcVillage::CellSpot(int32 Cell)
{
	const ArcMap::FPt P = ArcVillage::CellSpot(AArcArena::Plan(), Cell);
	return FVector(P.X, P.Y, 0.f);
}

int32 UArcVillage::CellNear(const AArcCharacterBase& C)
{
	const UWorld* W = C.GetWorld();
	const AArcGameState* G = W ? W->GetGameState<AArcGameState>() : nullptr;
	if (!G || C.IsDead() || !AArcArena::IsVillage() || G->Room != ArcVillage::Sheriff || G->Phase == EArcPhase::Fight || G->bPassage || (G->VillageDone & (1 << ArcVillage::Sheriff)) == 0) return -1;
	int32 Best = -1;
	double Reach = ArcVillage::CellReach;
	for (int32 k = 0; k < ArcVillage::Cells; ++k)
	{
		const double D = FVector::Dist2D(C.GetActorLocation(), CellSpot(k));
		if ((G->VillageFree & (1 << k)) != 0 || D > Reach) continue;
		Reach = D;
		Best = k;
	}
	return Best;
}

bool UArcVillage::AtBar(const AArcCharacterBase& C)
{
	const UWorld* W = C.GetWorld();
	const AArcGameState* G = W ? W->GetGameState<AArcGameState>() : nullptr;
	if (!G || C.IsDead() || !AArcArena::IsVillage() || G->Room != ArcVillage::Saloon || G->Phase == EArcPhase::Fight || G->bPassage || G->VillageScene != ArcVillage::SceneStare) return false;
	const ArcMap::FMap& M = AArcArena::Plan();
	const FVector A(M.Bar[0].X, M.Bar[0].Y, 0.f), B(M.Bar[1].X, M.Bar[1].Y, 0.f), P(C.GetActorLocation().X, C.GetActorLocation().Y, 0.f);
	return FMath::PointDistToSegment(P, A, B) < ArcVillage::BarReach;
}

const TCHAR* UArcVillage::RoomName(int32 Room)
{
	switch (Room)
	{
	case ArcVillage::Saloon: return TEXT("Le saloon");
	case ArcVillage::Sheriff: return TEXT("Le poste du shérif");
	case ArcVillage::Coffins: return TEXT("Les pompes funèbres");
	case ArcVillage::Bank: return TEXT("La banque");
	case ArcVillage::Store: return TEXT("Le magasin général");
	default: return TEXT("La rue");
	}
}

FString UArcVillage::Status(const AArcGameState& G, int32 Left)
{
	using namespace ArcVillage;
	const FString Late = Left > 0 ? FString::Printf(TEXT("  ·  %d s"), Left) : FString();
	if (G.Phase == EArcPhase::Fight)
	{
		if (G.Room == Saloon) return TEXT("Bagarre au saloon");
		if (G.Room == Bank && !G.bTreasureFound) return TEXT("Renvoyez la dynamite sur le coffre");
		return G.Room == Street ? FString(TEXT("Embuscade")) : FString(RoomName(G.Room));
	}
	if (G.OnStairs > 0 && G.VillageStep == StepBoard && G.Room == Street && G.OpenGate < 0) return FString::Printf(TEXT("%d / %d à bord"), G.OnStairs, G.NeededOnStairs) + Late;
	if (G.OnStairs > 0) return FString::Printf(TEXT("%d / %d à la porte"), G.OnStairs, G.NeededOnStairs) + Late;
	if (G.Room == Saloon && G.VillageScene == SceneStare) return TEXT("Tout le monde vous regarde  ·  le comptoir est au fond");
	if (G.Room == Sheriff && (G.VillageDone & (1 << Sheriff)) != 0 && G.VillageFree != (1 << Cells) - 1) return TEXT("Ouvrez les cellules pour libérer les prisonniers");
	if (G.Room != Street) return FString::Printf(TEXT("%s  ·  ressortez par la porte"), RoomName(G.Room));
	switch (G.VillageStep)
	{
	case StepArrive: return TEXT("La rue a l'air bien calme");
	case StepTrain: return TEXT("Le train est en gare, au bout de la rue");
	case StepBoard: return TEXT("Montez dans le train");
	default: break;
	}
	const bool bSaloon = (G.VillageDone & (1 << Saloon)) == 0, bSheriff = (G.VillageDone & (1 << Sheriff)) == 0;
	return bSaloon && bSheriff ? TEXT("Allez au saloon et chez le shérif") : bSaloon ? TEXT("Il reste le saloon") : TEXT("Il reste le poste du shérif");
}
