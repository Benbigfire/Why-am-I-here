#include "ArcTrain.h"
#include "ArcCharacterBase.h"
#include "ArcDeck.h"
#include "ArcFx.h"
#include "ArcGameState.h"
#include "ArcModel.h"
#include "ArcSound.h"
#include "ArcTrainCore.h"
#include "ArcTypes.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
	constexpr float SignHero = 0.22f;  // part de sa vie qu'un héros laisse sur un panneau
	constexpr float SignFoe = 0.6f;    // un ennemi y laisse bien plus : c'est une arme pour les joueurs
	constexpr float SignBoss = 0.03f;
	constexpr float SignFling = 1500.f;
	constexpr int32 SmokePuffs = 9;
	constexpr double SmokeLife = 1.5;
}

UArcTrain::UArcTrain()
{
	PrimaryComponentTick.bCanEverTick = true;
}

UArcTrain* UArcTrain::Build(AActor* Arena, int32 Seed)
{
	if (!Arena) return nullptr;
	UArcTrain* T = NewObject<UArcTrain>(Arena);
	T->SetupAttachment(Arena->GetRootComponent());
	T->RegisterComponent();
	T->Plan = Seed;
	T->Last = Arc::Now(Arena);
	if (Arena->GetNetMode() == NM_DedicatedServer) return T; // les coups seulement
	T->Land = T->Hook(T, FVector(0, 0, ArcTrain::RailZ), 0.f);
	T->Props = T->Hook(T, FVector(0, 0, ArcTrain::RailZ), 0.f);
	T->BuildCars();
	T->BuildDesert(Seed);
	return T;
}

USceneComponent* UArcTrain::Hook(USceneComponent* Under, const FVector& At, float Yaw)
{
	USceneComponent* H = NewObject<USceneComponent>(GetOwner());
	H->SetMobility(EComponentMobility::Movable);
	H->SetupAttachment(Under);
	H->SetRelativeLocationAndRotation(At, FRotator(0.f, Yaw, 0.f));
	H->RegisterComponent();
	return H;
}

UArcModel* UArcTrain::Car(const TCHAR* Model, float Y)
{
	UArcModel* M = UArcModel::Build(GetOwner(), Hook(this, FVector(0, Y, ArcTrain::RailZ), 90.f), Model, ArcTrain::Size);
	if (M)
	{
		Arc::SetColor(M->BodyMID, FLinearColor::White, 0.f);
		Cars.Add(M);
	}
	return M;
}

void UArcTrain::BuildCars()
{
	using namespace ArcTrain;
	for (const float Rear : { FlatA, FlatB, FlatC, FlatD })
	{
		if (!Car(TEXT("train_wagon_plat"), Rear + Flat * 0.5f)) // pas encore importé : un plancher nu
			Arc::AddPart(GetOwner(), this, TEXT("Cube"), FVector(0, Rear + Flat * 0.5f, -15), FVector(HalfWide / 50.f, Flat / 100.f, 0.3f), FRotator::ZeroRotator, FLinearColor(0.25f, 0.15f, 0.08f));
	}
	for (const float Rear : { Coach1, Coach2 })
	{
		if (!Car(TEXT("train_voiture_fermee"), Rear + Coach * 0.5f))
			Arc::AddPart(GetOwner(), this, TEXT("Cube"), FVector(0, Rear + Coach * 0.5f, RoofZ * 0.5f), FVector(HalfWide / 50.f, Coach / 100.f, RoofZ / 100.f), FRotator::ZeroRotator, FLinearColor(0.2f, 0.06f, 0.05f));
	}
	Car(TEXT("train_tender"), TenderY);
	Loco = Car(TEXT("train_locomotive"), LocoY);

	AActor* Own = GetOwner();
	for (const FRise& R : Rises)
	{
		UArcModel* M = UArcModel::Build(Own, Hook(this, FVector(RampX, R.FootY + R.Dir * RampLong * 0.5f, 0.f), R.Dir * 90.f), TEXT("train_rampe"), Size);
		if (!M) Arc::AddPart(Own, this, TEXT("Cube"), FVector(RampX, R.FootY + R.Dir * RampLong * 0.5f, RoofZ * 0.5f), FVector(RampHalf / 50.f, FMath::Sqrt(RampLong * RampLong + RoofZ * RoofZ) / 100.f, 0.1f),
			FRotator(0.f, 0.f, -R.Dir * FMath::RadiansToDegrees(FMath::Atan2(RoofZ, RampLong))), FLinearColor(0.3f, 0.2f, 0.12f));
	}
	// entre deux wagons plats, on marche ; au pied d'une voiture aussi
	for (const float Rear : { FlatB, Coach1, FlatC, FlatD, Coach2 })
	{
		UArcModel::Build(Own, Hook(this, FVector(0, Rear - Gap * 0.5f, 0.f), 90.f), TEXT("train_passerelle"), Size);
	}
	UArcModel::Build(Own, Hook(this, FVector(255, FlatA + 90, 0), 180.f), TEXT("train_dynamite"), 1.f);

	for (int32 i = 0; i < MaxBoards; ++i)
	{
		USceneComponent* H = Hook(this, FVector(0, SignFar, RailZ), 90.f);
		SignHooks.Add(H);
		for (const TCHAR* Name : { TEXT("train_panneau_1"), TEXT("train_panneau_2") }) Signs.Add(UArcModel::Build(Own, H, Name, Size));
		H->SetHiddenInGame(true, true);
	}

	// la fumée de la cheminée : des boules de pâte qui grossissent, partent vers le fond et ne passent pas devant les toits
	UStaticMesh* Puff = UArcModel::Mesh(TEXT("train_volute"), TEXT("corps"));
	for (int32 i = 0; Puff && i < SmokePuffs; ++i)
	{
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(Own);
		C->SetStaticMesh(Puff);
		C->SetMobility(EComponentMobility::Movable);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCastShadow(false);
		UArcDeck::Simplify(C);
		C->SetupAttachment(this);
		UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(UArcModel::Clay(), C);
		Arc::SetColor(MID, FLinearColor(1.5f, 1.35f, 1.3f), 0.f);
		C->SetMaterial(0, MID);
		C->RegisterComponent();
		Smoke.Add(C);
	}
}

void UArcTrain::Scatter(USceneComponent* Mover, const TCHAR* Model, const FVector& At, float Yaw, float Scale, bool bShadow)
{
	TObjectPtr<UInstancedStaticMeshComponent>& I = Lots.FindOrAdd(FName(Model));
	if (!I)
	{
		UStaticMesh* Mesh = UArcModel::Mesh(Model, TEXT("corps"));
		if (!Mesh) return;
		I = NewObject<UInstancedStaticMeshComponent>(GetOwner());
		I->SetStaticMesh(Mesh);
		I->SetMobility(EComponentMobility::Movable);
		I->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		I->SetCastShadow(bShadow && !UArcDeck::IsFast());
		UArcDeck::Simplify(I);
		I->SetupAttachment(Mover);
		UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(UArcModel::Clay(), I);
		Arc::SetColor(MID, FLinearColor::White, 0.f);
		I->SetMaterial(0, MID);
		I->RegisterComponent();
	}
	I->AddInstance(FTransform(FRotator(0.f, Yaw - 90.f, 0.f), At, FVector(Scale))); // les modèles regardent vers +Y
}

void UArcTrain::BuildDesert(int32 Seed)
{
	using namespace ArcTrain;
	// La terre et la voie se répètent tous les 28 m ; de quoi couvrir l'image quand la caméra est à un bout du train
	for (int32 k = -3; k <= 4; ++k)
	{
		Scatter(Land, TEXT("desert_sol"), FVector(0, k * Tile, 0), 90.f, Size, false);
		for (int32 j = 0; j < 7; ++j) Scatter(Land, TEXT("train_voie"), FVector(0, k * Tile + (j - 3) * 4.f * Metre, 0), 90.f, Size, false);
	}
	if (!Lots.Contains(TEXT("desert_sol"))) Arc::AddPart(GetOwner(), this, TEXT("Cube"), FVector(2000, 0, RailZ - 60), FVector(90.f, 260.f, 0.6f), FRotator::ZeroRotator, FLinearColor(0.3f, 0.12f, 0.06f));

	FRandomStream R(Seed * 31 + 5);
	// Away et Along en mètres de modèle ; chaque chose revient à chaque tour du monde
	auto Put = [&](const TCHAR* Name, float Along, float Away, float Yaw, float Scale, bool bShadow, float Up = 0.f)
	{
		const float Mid = Along - 28.f * FMath::RoundToFloat(Along / 28.f);
		const float Z = (Ground(Mid, Away) + Up) * Metre;
		for (int32 k = -1; k <= 1; ++k) Scatter(Props, Name, FVector(Away * Metre, Along * Metre + k * Period, Z), Yaw, Size * Scale, bShadow);
	};
	const TCHAR* Cactus[] = { TEXT("desert_cactus_1"), TEXT("desert_cactus_2"), TEXT("desert_cactus_3") };
	const TCHAR* Butte[] = { TEXT("desert_butte_1"), TEXT("desert_butte_2"), TEXT("desert_butte_3") };
	const TCHAR* Rock[] = { TEXT("desert_rocher_1"), TEXT("desert_rocher_2"), TEXT("desert_rocher_3") };
	// la caméra est à une douzaine de mètres devant la voie : rien de haut de ce côté
	for (int32 i = 0; i < 6; ++i)
	{
		const float Along = -42.f + 14.f * i;
		Put(TEXT("desert_poteau"), Along, 10.f, 90.f + R.FRandRange(-5.f, 5.f), 1.f, true);
		if (i % 3 == 1) Put(TEXT("desert_vautour"), Along, 10.f, 180.f + R.FRandRange(-30.f, 30.f), 1.3f, true, 5.27f);
	}
	for (int32 i = 0; i < 17; ++i) Put(Cactus[i % 3], -42.f + (i + R.FRand()) * 84.f / 17.f, R.FRandRange(7.f, 24.f), R.FRandRange(90.f, 270.f), R.FRandRange(0.8f, 1.25f), true);
	for (int32 i = 0; i < 5; ++i) Put(Cactus[2], -42.f + (i + R.FRand()) * 84.f / 5.f, R.FRandRange(-8.5f, -6.5f), R.FRandRange(0.f, 360.f), R.FRandRange(0.7f, 1.f), true);
	for (int32 i = 0; i < 26; ++i) Put(Rock[R.RandRange(0, 2)], -42.f + (i + R.FRand()) * 84.f / 26.f, i % 4 ? R.FRandRange(5.5f, 30.f) : R.FRandRange(-9.5f, -5.f), R.FRandRange(0.f, 360.f), R.FRandRange(0.35f, 1.1f), false);
	for (int32 i = 0; i < 8; ++i) Put(Butte[i % 3], -42.f + (i + R.FRandRange(0.2f, 0.8f)) * 84.f / 8.f, i % 2 ? R.FRandRange(40.f, 48.f) : R.FRandRange(29.f, 34.f), R.FRandRange(0.f, 360.f), i % 2 ? R.FRandRange(1.1f, 1.5f) : R.FRandRange(0.55f, 0.85f), false);
	Put(TEXT("desert_crane_vache"), 12.f, -6.6f, 200.f, 1.2f, false);
	Put(TEXT("desert_virevoltant"), -25.f, -7.f, 40.f, 1.1f, true);
	Put(TEXT("desert_virevoltant"), 31.f, 8.f, 120.f, 1.f, true);
}

void UArcTrain::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	const double Now = Arc::Now(this);
	if (Land) Land->SetRelativeLocation(FVector(0, -ArcTrain::Back(Now, ArcTrain::Tile), ArcTrain::RailZ));
	// une dalle en avant : le décor couvre l'image des deux côtés, et reste posé sur la même terre
	if (Props) Props->SetRelativeLocation(FVector(0, ArcTrain::Tile - ArcTrain::Back(Now, ArcTrain::Period), ArcTrain::RailZ));
	MoveWheels(Now);
	MoveSmoke(Now);
	MoveSigns(Now);
	Last = Now;
}

void UArcTrain::MoveWheels(double Now)
{
	auto Turn = [Now](float Radius) { return float(FMath::Fmod(Now * ArcTrain::Speed / (Radius * ArcTrain::Metre), 2.0 * PI)); };
	// les roues du fond ne se voient pas : seules celles de devant tournent (roue_1, 3, 5, 7 : côté caméra)
	const float Small = Turn(0.44f);
	static const TCHAR* Wheels[] = { TEXT("roue_1"), TEXT("roue_3"), TEXT("roue_5"), TEXT("roue_7") };
	for (UArcModel* C : Cars)
	{
		if (!C || C == Loco) continue;
		for (const TCHAR* W : Wheels) C->Pose(W, FRotator(-FMath::RadiansToDegrees(Small), 0.f, 0.f));
	}
	if (!Loco) return;
	const float Big = Turn(0.82f);
	const FRotator Drive(-FMath::RadiansToDegrees(Big), 0.f, 0.f);
	Loco->Pose(TEXT("motrice_d1"), Drive);
	Loco->Pose(TEXT("motrice_d2"), Drive);
	Loco->Pose(TEXT("porteuse_d"), FRotator(-FMath::RadiansToDegrees(Turn(0.42f)), 0.f, 0.f));
	Loco->Pose(TEXT("bielle_d"), FRotator::ZeroRotator, FVector(22.f * FMath::Cos(Big), 0.f, 22.f - 22.f * FMath::Sin(Big)));
	Loco->Pose(TEXT("cloche"), FRotator(26.f * FMath::Sin(float(FMath::Fmod(Now, 600.0)) * 9.4f), 0.f, 0.f));
}

void UArcTrain::MoveSmoke(double Now)
{
	const FVector Pipe(0.f, ArcTrain::LocoY + 1.98f * ArcTrain::Metre, ArcTrain::RailZ + 5.f * ArcTrain::Metre);
	for (int32 i = 0; i < Smoke.Num(); ++i)
	{
		const double Age = FMath::Fmod(Now + i * SmokeLife / SmokePuffs, SmokeLife);
		const float T = float(Age / SmokeLife);
		const float Side = 60.f * FMath::Sin(i * 2.4f);
		Smoke[i]->SetRelativeLocation(Pipe + FVector(1500.f * T * T + 250.f * T + Side * T, -1900.f * T, 420.f * T));
		Smoke[i]->SetRelativeRotation(FRotator(0.f, i * 77.f + 90.f * T, 0.f));
		Smoke[i]->SetRelativeScale3D(FVector(FMath::Max(0.02f, 2.f * FMath::Sin(PI * FMath::Pow(T, 0.6f)))));
	}
}

void UArcTrain::MoveSigns(double Now)
{
	using namespace ArcTrain;
	const AArcGameState* G = GetWorld()->GetGameState<AArcGameState>();
	const int64 First = int64(FMath::FloorToDouble((Now - SignFar / Speed) / SignEvery));
	for (int64 K = First; K <= First + 2; ++K)
	{
		const FSign S = Sign(K, uint32(Plan));
		const float Y = SignY(S, Now);
		FBoard& B = Boards[K & 1];
		if (Now < FMath::Min(WarnAt(S), S.Cross - SignFar / Speed) || Y < -SignFar) continue;
		if (B.K != K)
		{
			B = FBoard();
			B.K = K;
			B.LastY = Y;
		}
		if (!B.bWarned && Now >= WarnAt(S))
		{
			B.bWarned = true;
			// arrivé en retard, ou aucun combat : celui-ci passera sans rien faire
			B.bArmed = Now < WarnAt(S) + 0.5 && G && (G->Phase == EArcPhase::Fight || G->Phase == EArcPhase::Boss);
			if (B.bArmed && GetOwner()->GetNetMode() != NM_DedicatedServer)
			{
				for (const float Rear : { Coach1, Coach2 })
				{
					const float Life = float(S.Cross - Now) - Rear / Speed;
					AArcFx::TelegraphLine(GetWorld(), FVector(S.Side * SignX, Rear + Coach, RoofZ + 6.f), FVector(S.Side * SignX, Rear, RoofZ + 6.f), 2.f * SignHalf - 40.f, Life);
				}
				ArcSound::Play2D(this, EArcSfx::Warn, 0.8f);
			}
		}
		const int32 Slot = int32(K & 1);
		if (SignHooks.IsValidIndex(Slot))
		{
			const bool bShow = B.bArmed;
			USceneComponent* H = SignHooks[Slot];
			H->SetRelativeLocation(FVector(0, Y, RailZ));
			for (int32 Look = 0; Look < 2; ++Look)
			{
				UArcModel* M = Signs[Slot * 2 + Look];
				if (!M) continue;
				M->SetHiddenInGame(!bShow || Look + 1 != S.Look, true);
				// l'enseigne glisse le long de son bras, au-dessus du côté qu'elle balaie ; elle se balance quand elle a frappé
				const float Since = float(Now - B.HitAt);
				const float Swing = Since < 2.f ? 38.f * FMath::Exp(-2.2f * Since) * FMath::Cos(9.f * Since) : 3.f * FMath::Sin(float(FMath::Fmod(Now, 600.0)) * 5.f);
				M->Pose(TEXT("enseigne"), FRotator(Swing, 0.f, 0.f), FVector(0.f, -S.Side * SignX / Size, 0.f));
			}
			H->SetHiddenInGame(!bShow, false);
		}
		if (B.bArmed && GetWorld()->GetNetMode() != NM_Client)
		{
			for (TActorIterator<AArcCharacterBase> It(GetWorld()); It; ++It)
			{
				if (It->IsDead()) continue;
				const FVector L = It->GetActorLocation();
				if (!Hits(S, B.LastY, Y, float(L.X), float(L.Y), It->GetFeetZ())) continue;
				const double* Before = Struck.Find(*It);
				if (Before && Now - *Before < 2.0) continue; // projeté vers l'arrière, il ne doit pas être repris par le même
				Struck.Add(*It, Now);
				Strike(S.Side, **It);
				B.HitAt = Now;
			}
		}
		B.LastY = Y;
	}
}

void UArcTrain::Strike(int32 Side, AArcCharacterBase& C)
{
	const FVector L = C.GetActorLocation();
	const bool bHero = C.GetTeam() == EArcTeam::Heroes;
	FArcHit H;
	H.Damage = C.GetMaxHealth() * (bHero ? SignHero : C.bBoss ? SignBoss : SignFoe);
	H.bHeavy = true;
	H.From = L + FVector(Side * 60.f, 300.f, 0.f); // vers l'arrière du train, et un peu vers le côté libre du toit
	if (!bHero) H.Blast = SignFling;
	if (C.ReceiveHit(H, nullptr) <= 0.f && bHero) return; // une roulade au bon moment : le panneau passe au-dessus
	if (bHero && !C.IsDead()) C.LaunchCharacter(FVector(-Side * 200.f, -900.f, 260.f), true, true);
	if (AArcGameState* G = GetWorld()->GetGameState<AArcGameState>())
	{
		G->MulticastSound(EArcSfx::HitHeavy, L, 1.f, false);
		G->MulticastText(L + FVector(0, 0, 150), bHero ? TEXT("Bong !") : TEXT("BONG !"), FLinearColor(1.f, 0.82f, 0.4f), !bHero);
	}
}
